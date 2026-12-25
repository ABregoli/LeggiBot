#include <doctest/doctest.h>

#include <condition_variable>
#include <fstream>
#include <mutex>

#include "Aiuti.h"
#include "Processo.h"
#include "ServerLlama.h"
#include "Testo.h"

using namespace prove;

namespace {
void scrivi(const std::filesystem::path& f, const std::string& t) { std::ofstream(f, std::ios::binary) << t; }
std::string leggiFile(const std::filesystem::path& f) {
    std::ifstream in(f, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
}  // namespace

TEST_CASE("argomenti di llama-server ricavati dalla configurazione") {
    Cartella d;
    Configurazione c;
    c.urlModello = "http://localhost:9090";
    c.contestoServer = 4096;
    CHECK_THROWS_AS(llama::argomenti(c), ErroreConfigurazione);

    c.programmaServer = d.percorso / "llama-server.exe";
    c.fileModello = d.percorso / daUtf8("modello di più parole.gguf");
    scrivi(c.programmaServer, "x");
    CHECK_THROWS_AS(llama::argomenti(c), ErroreConfigurazione);  // il modello non c'è
    scrivi(c.fileModello, "version https://git-lfs");
    CHECK_THROWS_AS(llama::argomenti(c), ErroreConfigurazione);  // non è un GGUF
    scrivi(c.fileModello, "GGUF....");

    const std::vector<std::string> attesi{"-m",     versoUtf8(c.fileModello), "-c",     "4096", "-b", "512",
                                          "--host", "127.0.0.1",              "--port", "9090"};
    CHECK(llama::argomenti(c) == attesi);

    c.urlModello = "http://192.168.1.5:8080";
    CHECK_THROWS_AS(llama::argomenti(c), ErroreConfigurazione);

    c.programmaServer = d.percorso / "llama.exe";
    scrivi(c.programmaServer, "x");
    CHECK_THROWS_WITH_AS(llama::argomenti(c), doctest::Contains("serve llama-server"), ErroreConfigurazione);
}

TEST_CASE("gli errori di llama-server diventano consigli") {
    CHECK(testo::contiene(llama::spiega("E llama_model_load_from_file_impl: no backends are loaded. hint: use ggml"),
                          "GGML_CPU"));
    CHECK(testo::contiene(llama::spiega("tensor 'blk.3' data is not within the file bounds, model is corrupted or incomplete"),
                          "incompleto"));
    CHECK(testo::contiene(llama::spiega("error: unknown command '-m'"), "non è llama-server"));
    CHECK(llama::spiega("srv load_model: loading model").empty());
}

TEST_CASE("le impostazioni si salvano senza perdere gli altri campi") {
    Cartella d;
    const auto f = d.percorso / "config.json";
    scrivi(f, R"({"canale":"@vecchio","temi":["fisco"],"modello":{"url":"http://127.0.0.1:1234","nome":"mio"},"soglia_riepilogo":4})");
    Impostazioni i;
    i.canale = "@nuovo";
    i.programmaServer = "C:\\Programmi\\è\\llama-server.exe";
    i.fileModello = "modello.gguf";
    i.contestoServer = 16384;
    i.attesaModelloSecondi = 3600;
    salvaImpostazioni(f, i);

    const auto c = leggiConfigurazione(f);
    CHECK(c.canale == "@nuovo");
    CHECK(c.sogliaRiepilogo == 4);
    CHECK(c.urlModello == "http://127.0.0.1:1234");
    CHECK(c.modello == "mio");
    CHECK(c.contestoServer == 16384);
    CHECK(c.attesaModelloSecondi == 3600);
    CHECK(c.fileModello == std::filesystem::absolute(d.percorso) / "modello.gguf");
    CHECK(testo::contiene(versoUtf8(c.programmaServer), "llama-server.exe"));
    const auto t = leggiFile(f);
    CHECK(t.find("canale") < t.find("temi"));
    CHECK(t.find("temi") < t.find("soglia_riepilogo"));

    // Senza file ne crea uno valido.
    const auto g = d.percorso / "nuovo.json";
    salvaImpostazioni(g, i);
    CHECK(leggiConfigurazione(g).canale == "@nuovo");
}

TEST_CASE("processo: righe, codice di uscita e arresto") {
    std::mutex m;
    std::condition_variable cambiato;
    std::vector<std::string> righe;
    int codice = -99;
    bool finito = false;
    const auto suRiga = [&](const std::string& r) {
        std::lock_guard l(m);
        righe.push_back(r);
    };
    const auto suFine = [&](int c) {
        std::lock_guard l(m);
        codice = c;
        finito = true;
        cambiato.notify_all();
    };
    const auto aspetta = [&] {
        std::unique_lock l(m);
        return cambiato.wait_for(l, std::chrono::seconds(20), [&] { return finito; });
    };
#ifdef _WIN32
    const std::filesystem::path guscio = "C:\\Windows\\System32\\cmd.exe";
    const std::vector<std::string> breve{"/c", "echo uno& echo due 1>&2& exit 3"};
    const std::filesystem::path lungo = "C:\\Windows\\System32\\ping.exe";
    const std::vector<std::string> argLungo{"-n", "60", "127.0.0.1"};
#else
    const std::filesystem::path guscio = "/bin/sh";
    const std::vector<std::string> breve{"-c", "echo uno; echo due 1>&2; exit 3"};
    const std::filesystem::path lungo = "/bin/sleep";
    const std::vector<std::string> argLungo{"60"};
#endif
    Processo p;
    p.avvia(guscio, breve, suRiga, suFine);
    REQUIRE(aspetta());
    CHECK(codice == 3);
    REQUIRE(righe.size() == 2);
    CHECK(testo::ripulisci(righe[0]) == "uno");
    CHECK(testo::ripulisci(righe[1]) == "due");

    finito = false;
    p.avvia(lungo, argLungo, suRiga, suFine);
    CHECK(p.attivo());
    const auto inizio = std::chrono::steady_clock::now();
    p.ferma();
    CHECK(std::chrono::steady_clock::now() - inizio < std::chrono::seconds(10));
    CHECK_FALSE(p.attivo());
    CHECK(finito);
}

TEST_CASE("motore dell'IA: locale se non detto, clusterAI con indirizzo, mai la chiave nel file") {
    Cartella d;
    const auto f = d.percorso / "config.json";
    scrivi(f, "{}");
    CHECK_FALSE(leggiConfigurazione(f).usaCluster);
    Impostazioni i;
    i.usaCluster = true;
    i.urlCluster = "https://ia.esempio.it/v1/";
    i.modelloCluster = "grande";
    salvaImpostazioni(f, i);
    const auto c = leggiConfigurazione(f);
    CHECK(c.usaCluster);
    CHECK(c.urlCluster == "https://ia.esempio.it");
    CHECK(c.modelloCluster == "grande");
    scrivi(f, R"({"modello":{"motore":"altro"}})");
    CHECK_THROWS_AS(leggiConfigurazione(f), ErroreConfigurazione);
    scrivi(f, R"({"modello":{"clusterai":{"chiave":"x"}}})");
    CHECK_THROWS_AS(leggiConfigurazione(f), ErroreConfigurazione);
}

TEST_CASE("clusterAI: indirizzi, traffico in chiaro e porta in comune") {
    CHECK(indirizzoCluster(" http://127.0.0.1:8080/v1/ ") == "http://127.0.0.1:8080");
    for (const char* u : {"", "127.0.0.1:8080", "ftp://a", "http://", "http://utente:chiave@pc:8080", "http://pc/?key=1"})
        CHECK_THROWS_AS(indirizzoCluster(u), ErroreConfigurazione);
    CHECK_FALSE(viaggiaInChiaro("http://127.0.0.1:8080"));
    CHECK_FALSE(viaggiaInChiaro("http://localhost:8080"));
    CHECK_FALSE(viaggiaInChiaro("https://pc:8080"));
    CHECK(viaggiaInChiaro("http://192.168.1.20:8080"));
    Configurazione c;
    CHECK(stessaPorta(c));
    c.urlCluster = "http://127.0.0.1:8081";
    CHECK_FALSE(stessaPorta(c));
    c.urlCluster = "http://192.168.1.20:8080";
    CHECK_FALSE(stessaPorta(c));
}

TEST_CASE("elenco: gli atti più recenti per primi") {
    Cartella d;
    Archivio a(d.percorso / "x.db");
    a.aggiungi(atto("26G00001", "2026-12-01"));
    a.aggiungi(atto("26G00003", "2026-12-20"));
    a.aggiungi(atto("26G00002", "2026-12-20"));
    CHECK(a.elenco(10) == std::vector<std::string>{"26G00003", "26G00002", "26G00001"});
    CHECK(a.elenco(1).size() == 1);
}
