#include <doctest/doctest.h>

#include "Aiuti.h"
#include "Motore.h"
#include "Testo.h"

using namespace prove;

namespace {

struct Banco {
    Cartella cartella;
    Configurazione conf;
    FonteFinta fonte;
    IaFinta ia;
    CanaleFinto canale;
    std::unique_ptr<Archivio> db;

    Banco() {
        conf.canale = "@prova";
        riapri();
    }
    // Chiude e riapre il database, come dopo lo spegnimento del PC.
    void riapri() {
        db.reset();
        db = std::make_unique<Archivio>(cartella.percorso / "prova.db");
    }
    Resoconto avvia(const char* oggi) { return Motore(conf, fonte, *db, ia, canale).esegui(giorno(oggi)); }
    std::string ultima() const { return date::iso(*db->ultimaDataCompletata()); }
};

// Simula l'interruzione improvvisa del programma: nessun modulo la intercetta.
struct Spegnimento {};

}  // namespace

TEST_CASE("duplicati: lo stesso atto si salva e si invia una volta sola") {
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-20"), atto("26G00001", "2026-12-20")};
    CHECK(b.avvia("2026-12-21").nuovi == 1);
    b.riapri();
    const auto r = b.avvia("2026-12-21");  // gli ultimi 3 giorni si rileggono
    CHECK(r.nuovi == 0);
    CHECK(b.canale.messaggi.size() == 1);
    CHECK_FALSE(b.db->aggiungi(atto("26G00001", "2026-12-20")));
    CHECK(b.db->leggi("26G00001")->parti.size() == 1);
}

TEST_CASE("primo avvio: ultimi 7 giorni, poi si riprende dall'ultima data completata") {
    Banco b;
    b.avvia("2026-12-21");
    REQUIRE(b.fonte.periodi.size() == 1);
    CHECK(b.fonte.periodi[0] == std::pair<std::string, std::string>("2026-12-14", "2026-12-21"));
    CHECK(b.ultima() == "2026-12-20");  // oggi resta aperto

    b.fonte.periodi.clear();
    b.avvia("2026-12-22");  // ricontrollo degli ultimi 3 giorni
    CHECK(b.fonte.periodi[0].first == "2026-12-19");

    b.fonte.periodi.clear();
    b.avvia("2027-01-30");  // PC spento a lungo: periodi consecutivi, dal più vecchio
    REQUIRE(b.fonte.periodi.size() == 3);
    CHECK(b.fonte.periodi[0].first == "2026-12-22");
    CHECK(b.fonte.periodi[1].first == "2027-01-06");
    CHECK(b.fonte.periodi[2].second == "2027-01-30");
}

TEST_CASE("ripresa: spegnimento durante la sintesi") {
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-18"), atto("26G00002", "2026-12-19"), atto("26G00003", "2026-12-20")};
    b.ia.guasto = [](const Atto& a) {
        if (a.codice == "26G00002") throw Spegnimento{};
    };
    CHECK_THROWS_AS(b.avvia("2026-12-21"), Spegnimento);
    CHECK(b.canale.messaggi.size() == 1);

    b.riapri();
    b.ia.guasto = nullptr;
    b.avvia("2026-12-21");
    CHECK(b.ia.riassunti == std::vector<std::string>{"26G00001", "26G00002", "26G00003"});
    CHECK(b.canale.messaggi.size() == 3);
    CHECK(b.db->inSospeso().empty());
    CHECK(b.ultima() == "2026-12-20");
}

TEST_CASE("ripresa: spegnimento durante l'invio, la sintesi non si rifà") {
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-18")};
    b.canale.guasto = [](const std::string&) { throw Spegnimento{}; };
    CHECK_THROWS_AS(b.avvia("2026-12-21"), Spegnimento);
    CHECK(b.db->stato("26G00001").stato == Stato::Riassunto);

    b.riapri();
    b.canale.guasto = nullptr;
    b.avvia("2026-12-21");
    CHECK(b.ia.riassunti.size() == 1);
    CHECK(b.canale.messaggi.size() == 1);
    CHECK(b.db->stato("26G00001").stato == Stato::Inviato);
}

TEST_CASE("la data avanza solo quando tutti gli atti del giorno sono inviati") {
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-17"), atto("26G00002", "2026-12-18"), atto("26G00003", "2026-12-19")};
    b.ia.guasto = [](const Atto& a) {
        if (a.codice == "26G00002") throw ErroreDati("risposta non valida");
    };
    CHECK(b.avvia("2026-12-21").problemi);
    CHECK(b.ultima() == "2026-12-17");
    CHECK(b.canale.messaggi.size() == 2);  // l'errore non ferma gli atti successivi
    CHECK(b.db->stato("26G00002").faseErrore == Fase::Sintesi);

    b.ia.guasto = nullptr;
    b.avvia("2026-12-21");
    CHECK(b.ultima() == "2026-12-20");
    CHECK(b.canale.messaggi.size() == 3);
}

TEST_CASE("raccolta fallita o incompleta: nessun giorno viene saltato") {
    Banco b;
    b.fonte.rotta = true;
    CHECK(b.avvia("2026-12-21").problemi);
    CHECK(b.ultima() == "2026-12-13");

    b.fonte.rotta = false;
    b.fonte.mancanti = {{"26G00009", "2026-12-16"}};
    b.avvia("2026-12-22");
    CHECK(b.fonte.periodi.back().first == "2026-12-14");
    CHECK(b.ultima() == "2026-12-15");

    b.fonte.mancanti.clear();
    b.fonte.atti = {atto("26G00009", "2026-12-16")};
    b.avvia("2026-12-23");
    CHECK(b.canale.messaggi.size() == 1);
    CHECK(b.ultima() == "2026-12-22");
}

TEST_CASE("più di 10 arretrati: un riepilogo al posto dei singoli messaggi") {
    Banco b;
    for (int i = 10; i < 20; ++i) b.fonte.atti.push_back(atto("26G000" + std::to_string(i), "2026-12-19"));
    b.canale.diProva = true;
    b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.size() == 10);  // 10 esatti: ancora messaggi singoli

    b.canale.diProva = false;
    b.canale.messaggi.clear();
    b.ia.riassunti.clear();
    b.fonte.atti.push_back(atto("26G00020", "2026-12-20"));
    CHECK(b.avvia("2026-12-21").inviati == 11);
    REQUIRE(b.canale.messaggi.size() == 1);
    CHECK(testo::contiene(b.canale.messaggi[0], "Riepilogo: 11 nuovi atti"));
    CHECK(b.ia.riassunti.empty());
    CHECK(b.db->inSospeso().empty());
}

TEST_CASE("modalità di prova: niente risulta inviato e la data non avanza") {
    Banco b;
    b.canale.diProva = true;
    b.fonte.atti = {atto("26G00001", "2026-12-18")};
    b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.size() == 1);
    CHECK(b.db->stato("26G00001").stato == Stato::Riassunto);
    CHECK(b.ultima() == "2026-12-13");
}

TEST_CASE("IA spenta: nessun tentativo consumato, si riprende dopo") {
    Banco b;
    b.ia.accesa = false;
    b.fonte.atti = {atto("26G00001", "2026-12-18")};
    for (int i = 0; i < 8; ++i) b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.empty());
    CHECK(b.db->stato("26G00001").tentativi == 0);
    b.ia.accesa = true;
    b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.size() == 1);
}

TEST_CASE("IA che fallisce sempre: dopo 5 tentativi escono titolo e link") {
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-18")};
    b.ia.guasto = [](const Atto&) { throw ErroreDati("risposta non valida"); };
    for (int i = 0; i < 4; ++i) b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.empty());
    b.avvia("2026-12-21");
    REQUIRE(b.canale.messaggi.size() == 1);
    CHECK(testo::contiene(b.canale.messaggi[0], "Sintesi non disponibile"));
    CHECK(b.ultima() == "2026-12-20");
}

TEST_CASE("Telegram fermo: le sintesi restano salvate, il messaggio rifiutato non blocca gli altri") {
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-18"), atto("26G00002", "2026-12-19")};
    int chiamate = 0;
    b.canale.guasto = [&](const std::string&) {
        ++chiamate;
        throw ErroreTemporaneo("telegram giù");
    };
    b.avvia("2026-12-21");
    CHECK(chiamate == 1);
    CHECK(b.ia.riassunti.size() == 2);

    b.canale.guasto = [](const std::string& m) {
        if (testo::contiene(m, "26G00001")) throw ErroreDati("messaggio rifiutato");
    };
    b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.size() == 1);
    CHECK(b.db->stato("26G00001").faseErrore == Fase::Invio);
    b.canale.guasto = nullptr;
    b.avvia("2026-12-21");
    CHECK(b.canale.messaggi.size() == 2);
    CHECK(b.ia.riassunti.size() == 2);
}

TEST_CASE("archivio: il contatore segnala le modifiche fatte da un altro programma")
{
    Cartella c;
    const auto file = c.percorso / "l.db";
    CHECK(Archivio::contatoreModifiche(file) == 0);
    Archivio db(file);
    const auto prima = Archivio::contatoreModifiche(file);
    CHECK(prima > 0);
    CHECK(Archivio(file).elenco(10).empty());  // leggere non conta come modifica
    CHECK(Archivio::contatoreModifiche(file) == prima);
    Archivio(file).aggiungi(atto("26G00001", "2026-12-20"));
    CHECK(Archivio::contatoreModifiche(file) != prima);
}

TEST_CASE("Telegram rifiuta sempre un atto: dopo 3 volte si rinuncia e la data avanza")
{
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-18"), atto("26G00002", "2026-12-19")};
    std::vector<std::string> rifiutati;
    b.canale.guasto = [&](const std::string& m)
    {
        if(testo::contiene(m, "26G00001"))
        {
            rifiutati.push_back(m);
            throw ErroreDati("messaggio rifiutato");
        }
    };
    b.avvia("2026-12-21");
    b.avvia("2026-12-21");
    CHECK(b.ultima() == "2026-12-17");
    CHECK(b.db->conteggi().errori == 1);
    b.avvia("2026-12-21");
    REQUIRE(rifiutati.size() == 3);
    CHECK(testo::contiene(rifiutati[1], "Cambia una regola."));
    CHECK(testo::contiene(rifiutati[2], "Sintesi non disponibile"));
    CHECK(b.ultima() == "2026-12-20");
    CHECK(b.db->inSospeso().empty());
    CHECK(b.db->rifiutati() == std::vector<std::string>{"26G00001"});
    CHECK(b.db->conteggi().errori == 0);
    CHECK(b.db->conteggi().rifiutati == 1);
    CHECK(b.db->leggiSintesi("26G00001")->disponibile);  // il riassunto resta leggibile

    b.riapri();
    CHECK_FALSE(b.avvia("2026-12-21").problemi);
    CHECK(rifiutati.size() == 3);
    CHECK(b.canale.messaggi.size() == 1);
}

TEST_CASE("Telegram rifiuta la sintesi: al terzo tentativo escono titolo e link, anche dopo un guasto di rete")
{
    Banco b;
    b.fonte.atti = {atto("26G00001", "2026-12-18")};
    b.canale.guasto = [](const std::string& m)
    {
        if(testo::contiene(m, "Cambia una regola."))
        {
            throw ErroreDati("messaggio rifiutato");
        }
    };
    b.avvia("2026-12-21");
    b.avvia("2026-12-21");
    const auto rifiuto = b.canale.guasto;
    b.canale.guasto = [](const std::string&) { throw ErroreTemporaneo("telegram giù"); };
    b.avvia("2026-12-21");
    CHECK(b.db->stato("26G00001").tentativi == 2);  // la rete non conta come rifiuto
    b.canale.guasto = rifiuto;
    b.avvia("2026-12-21");
    REQUIRE(b.canale.messaggi.size() == 1);
    CHECK(testo::contiene(b.canale.messaggi[0], "Sintesi non disponibile"));
    CHECK(b.ultima() == "2026-12-20");
}

TEST_CASE("riepilogo rifiutato: gli altri atti partono uno per uno")
{
    Banco b;
    b.conf.sogliaRiepilogo = 2;
    b.fonte.atti = {atto("26G00001", "2026-12-18"), atto("26G00002", "2026-12-18"), atto("26G00003", "2026-12-19")};
    b.canale.guasto = [](const std::string& m)
    {
        if(testo::contiene(m, "26G00002"))
        {
            throw ErroreDati("messaggio rifiutato");
        }
    };
    CHECK(b.avvia("2026-12-21").inviati == 2);
    CHECK(b.canale.messaggi.size() == 2);
    CHECK(b.db->inSospeso() == std::vector<std::string>{"26G00002"});
    CHECK(b.db->stato("26G00002").tentativi == 1);
}

TEST_CASE("archivio: i fallimenti dell'IA non contano come rifiuti di Telegram")
{
    Banco b;
    b.db->aggiungi(atto("26G00001", "2026-12-18"));
    for(int i = 0; i < 4; ++i)
    {
        b.db->registraErrore("26G00001", Fase::Sintesi, "prova");
    }
    CHECK(b.db->stato("26G00001").tentativi == 4);
    b.db->registraErrore("26G00001", Fase::Invio, "prova");
    CHECK(b.db->stato("26G00001").tentativi == 1);
    CHECK(b.db->inSospeso().size() == 1);
}
