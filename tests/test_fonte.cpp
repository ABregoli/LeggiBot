#include <doctest/doctest.h>

#include <Poco/Base64Encoder.h>
#include <Poco/Checksum.h>
#include <Poco/DeflatingStream.h>

#include <sstream>

#include "Aiuti.h"
#include "ArchivioZip.h"
#include "FonteNormattiva.h"
#include "Testo.h"

using namespace prove;

namespace {

std::string le(std::uint32_t v, int byte) {
    std::string r;
    for (int i = 0; i < byte; ++i) r += static_cast<char>((v >> (8 * i)) & 0xFF);
    return r;
}

// Crea uno ZIP come quelli di Normattiva: dimensioni a zero nelle intestazioni locali.
std::string zip(const std::vector<std::pair<std::string, std::string>>& file) {
    std::string corpo, indice;
    for (const auto& [nome, testo] : file) {
        std::ostringstream o;
        Poco::DeflatingOutputStream d(o, -15, 6);
        d << testo;
        d.close();
        const auto c = o.str();
        Poco::Checksum crc(Poco::Checksum::TYPE_CRC32);
        crc.update(testo);
        const auto somma = le(crc.checksum(), 4), n1 = le(static_cast<std::uint32_t>(c.size()), 4),
                   n2 = le(static_cast<std::uint32_t>(testo.size()), 4), ln = le(static_cast<std::uint32_t>(nome.size()), 2);
        const auto posizione = le(static_cast<std::uint32_t>(corpo.size()), 4);
        corpo += "PK\x03\x04" + le(20, 2) + le(0x0808, 2) + le(8, 2) + le(0, 4) + le(0, 12) + ln + le(0, 2) + nome + c +
                 "PK\x07\x08" + somma + n1 + n2;
        indice += "PK\x01\x02" + le(20, 2) + le(20, 2) + le(0x0808, 2) + le(8, 2) + le(0, 4) + somma + n1 + n2 + ln +
                  le(0, 2) + le(0, 2) + le(0, 2) + le(0, 2) + le(0, 4) + posizione + nome;
    }
    const auto n = le(static_cast<std::uint32_t>(file.size()), 2);
    return corpo + indice + "PK\x05\x06" + le(0, 4) + n + n + le(static_cast<std::uint32_t>(indice.size()), 4) +
           le(static_cast<std::uint32_t>(corpo.size()), 4) + le(0, 2);
}

// Stessa struttura dei file reali, con testo inventato.
std::string attoJson(const std::string& codice, const std::string& tipo = "LEGGE", const std::string& nota = "Entrata in vigore del provvedimento: 22/12/2026") {
    return R"({"metadati":{"urn":"urn:nir:stato:legge:2026-12-21;)" + codice + R"(","numDoc":"235","tipoDoc":")" + tipo +
           R"(","titoloDoc":"Disposizioni  di\n prova. ()" + codice + R"() \n","noteDoc":")" + nota +
           R"(","dataDoc":"2026-12-21","dataPubblicazione":"2026-12-21","redazione":")" + codice +
           R"("},"articolato":{"elementi":[{"numNir":"Titolo I","testo":null,"elementi":[)"
           R"({"numNir":"1","rubricaNir":"Oggetto","testo":" \n Art. 1 \n 1. Primo comma.","elementi":[]},)"
           R"({"numNir":"2-bis","rubricaNir":null,"testo":"2. Altro.","elementi":[]}]}]},)"
           R"("annessi":{"elementi":[{"testo":null,"elementi":[{"numNir":"Allegato","testo":" Modifiche ","elementi":[]}]}]}})";
}

std::string base64(const std::string& t) {
    std::ostringstream o;
    Poco::Base64Encoder e(o);
    e << t;
    e.close();
    return o.str();
}

std::string elenco(const std::vector<std::pair<std::string, std::string>>& atti) {
    std::string l;
    for (const auto& [codice, tipo] : atti)
        l += (l.empty() ? "" : ",") + std::string(R"({"codiceRedazionale":")") + codice + R"(","dataGU":"2026-12-21","denominazioneAtto":")" + tipo + "\"}";
    return R"({"listaAtti":[)" + l + R"(],"numeroPagine":)" + (atti.empty() ? "0" : "1") + R"(,"numeroAttiTrovati":)" + std::to_string(atti.size()) + "}";
}

}  // namespace

TEST_CASE("normattiva: lettura di un atto, anche in Base64") {
    for (const auto& t : {attoJson("26G00253"), base64(attoJson("26G00253"))}) {
        const auto a = FonteNormattiva::interpreta(t);
        CHECK(a.codice == "26G00253");
        CHECK(a.titolo == "Disposizioni di prova.");
        CHECK(a.dataVigore == std::optional<std::string>("2026-12-22"));
        CHECK(a.linkUfficiale == "https://www.gazzettaufficiale.it/eli/id/2026/12/21/26G00253/sg");
        REQUIRE(a.parti.size() == 3);
        CHECK(a.parti[0].etichetta == "Art. 1");
        CHECK(a.parti[0].rubrica == "Oggetto");
        CHECK(a.parti[1].etichetta == "Art. 2-bis");
        CHECK(a.parti[2].genere == "allegato");
    }
    CHECK_FALSE(FonteNormattiva::interpreta(attoJson("26G00253", "LEGGE", "")).dataVigore.has_value());
    CHECK_THROWS_AS(FonteNormattiva::interpreta("{}"), ErroreDati);
    CHECK_THROWS_AS(FonteNormattiva::interpreta("non è un json"), ErroreDati);
}

TEST_CASE("zip: contenuto corretto e archivi danneggiati rifiutati") {
    const std::string lungo(100000, 'k');
    auto z = zip({{"a/1.json", "uno"}, {"a/2.json", lungo}});
    const auto f = leggiZip(z);
    REQUIRE(f.size() == 2);
    CHECK(f[0].second == "uno");
    CHECK(f[1].second == lungo);
    CHECK_THROWS_AS(leggiZip("<html>errore</html>"), ErroreDati);
    CHECK_THROWS(leggiZip(z.substr(40)));
}

TEST_CASE("normattiva: esportazione completa, filtro dei tipi e atti mancanti") {
    HttpFinto h;
    int controlli = 0;
    h.risposta = [&](const RichiestaHttp& r) -> RispostaHttp {
        const auto fine = [&](const char* s) { return r.url.find(s) != std::string::npos; };
        if (fine("/ricerca/avanzata"))
            return {200, elenco({{"26G00253", "LEGGE"}, {"26G00254", "DECRETO"}, {"26G00255", "DECRETO-LEGGE"}, {"26G00256", "LEGGE"}}), {}};
        if (fine("nuova-ricerca")) return {202, "cfe6ca71-3191-44e4-b81c-e8a953f86477", {}};
        if (fine("conferma-ricerca")) return {200, R"({"stato":1})", {}};
        if (fine("check-status")) return ++controlli < 3 ? RispostaHttp{200, R"({"stato":2})", {}} : RispostaHttp{303, "", {}};
        return {200, zip({{"x/26G00253.json", attoJson("26G00253")}, {"x/26G00254.json", attoJson("26G00254", "DECRETO")},
                          {"x/26G00255.json", base64(attoJson("26G00255", "DECRETO-LEGGE"))}, {"x/26G00256.json", "rovinato"}}), {}};
    };
    int pause = 0;
    FonteNormattiva f(h, {}, [&](std::chrono::seconds) { ++pause; }, std::chrono::seconds(60));
    const auto e = f.scarica(giorno("2026-12-20"), giorno("2026-12-21"));
    REQUIRE(e.atti.size() == 2);
    CHECK(e.atti[0].codice == "26G00253");
    CHECK(e.atti[1].codice == "26G00255");
    REQUIRE(e.mancanti.size() == 1);
    CHECK(e.mancanti[0].codice == "26G00256");
    CHECK(pause == 2);
}

TEST_CASE("normattiva: nessuna esportazione se non ci sono atti, errore se il servizio è giù") {
    HttpFinto h;
    h.risposta = [](const RichiestaHttp&) { return RispostaHttp{200, elenco({}), {}}; };
    PoliticaTentativi p;
    p.massimo = 2;
    FonteNormattiva f(h, p, [](std::chrono::seconds) {}, std::chrono::seconds(60));
    CHECK(f.scarica(giorno("2026-12-25"), giorno("2026-12-25")).atti.empty());
    CHECK(h.richieste.size() == 1);
    h.risposta = [](const RichiestaHttp&) { return RispostaHttp{500, "{}", {}}; };
    CHECK_THROWS_AS(f.scarica(giorno("2026-12-25"), giorno("2026-12-25")), ErroreTemporaneo);
}
