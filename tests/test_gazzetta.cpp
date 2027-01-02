#include <doctest/doctest.h>
#include <sqlite3.h>

#include <fstream>

#include "Aiuti.h"
#include "Configurazione.h"
#include "FonteGazzetta.h"
#include "InvioGazzetta.h"
#include "Messaggi.h"
#include "Testo.h"

using namespace prove;

namespace {

std::string voce(const std::string& titolo, const std::string& oggetto, const std::string& codice,
                 const std::string& serie) {
    return "<item><title>" + titolo + "</title><link>http://www.gazzettaufficiale.it/eli/id/2026/12/19/" + codice +
           "/" + serie + "</link><content:encoded>" + oggetto + "\r\n(" + codice +
           ")</content:encoded><pubDate>Fri, 18 Dec 2026 23:00:00 GMT</pubDate></item>";
}

std::string feed(const std::string& serie, const std::string& voci, const std::string& numero = "49") {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n"
           "<rss xmlns:content=\"http://purl.org/rss/1.0/modules/content/\" version=\"2.0\"><channel>"
           "<title>Gazzetta Ufficiale</title><link>http://www.gazzettaufficiale.it/eli/gu/2026/12/19/" +
           numero + "/" + serie + "/html</link>" + voci + "</channel></rss>\r\n";
}

VoceGazzetta una(const std::string& serie, const std::string& titolo, const std::string& oggetto = "Oggetto.") {
    return FonteGazzetta::interpreta(serie, feed(serie, voce(titolo, oggetto, "26X00001", serie))).voci.at(0);
}

}  // namespace

TEST_CASE("gazzetta: sommario delle Regioni") {
    const auto n = FonteGazzetta::interpreta(
        "S3", feed("S3", voce("REGIONE PIEMONTE - LEGGE REGIONALE 11 giugno 2026, n. 13",
                              "Disposizioni  urgenti in\r\nmateria di prova.", "26R00221", "S3")));
    CHECK(n.data == "2026-12-19");  // dal link: pubDate è la sera prima
    CHECK(n.numero == 49);
    REQUIRE(n.voci.size() == 1);
    const auto& v = n.voci[0];
    CHECK(v.codice == "26R00221");
    CHECK(v.ente == "REGIONE PIEMONTE");
    CHECK(v.tipo == "LEGGE REGIONALE");
    CHECK(v.oggetto == "Disposizioni urgenti in materia di prova.");
    CHECK(v.link == "https://www.gazzettaufficiale.it/eli/id/2026/12/19/26R00221/S3");
    CHECK(v.regione.regioni == std::vector<std::string>{"Piemonte"});
    CHECK(v.regione.origine == regioni::Origine::Ente);
}

TEST_CASE("gazzetta: ente e tipo nelle diverse serie") {
    auto v = una("S4", "CONSIGLIO NAZIONALE - ISTITUTO DI PROVA DI PARMA - CONCORSO (scad. 6 gennaio 2027)");
    CHECK(v.ente == "CONSIGLIO NAZIONALE - ISTITUTO DI PROVA DI PARMA");
    CHECK(v.tipo == "CONCORSO");
    v = una("S1", "n. 218 SENTENZA 4 novembre - 17 dicembre 2026");
    CHECK(v.ente.empty());
    CHECK(v.tipo == "SENTENZA");
    CHECK(una("S1", "n. 12 ORDINANZA (Atto di promovimento) 1 ottobre 2026").tipo == "ATTO DI PROMOVIMENTO");
    CHECK(una("S2", "DECISIONE PESC 1 ottobre 2026, n. 2360").tipo == "DECISIONE PESC");
    CHECK(una("SG", "LEGGE 18 dicembre 2026, n. 234").tipo == "LEGGE");
    v = una("S5", "COMUNE DI TERNI", "Bando di gara - Servizi");
    CHECK(v.ente == "COMUNE DI TERNI");
    CHECK(v.tipo == "BANDO DI GARA");
    CHECK(una("P2", "ROSSI &amp;amp; BIANCHI S.P.A.").ente == "ROSSI & BIANCHI S.P.A.");
    v = una("SG", "");  // capita davvero
    CHECK(v.tipo.empty());
    CHECK(v.oggetto == "Oggetto.");
}

TEST_CASE("gazzetta: sommari non validi") {
    CHECK_THROWS_AS(FonteGazzetta::interpreta("SG", "<html>manutenzione"), ErroreDati);
    CHECK_THROWS_AS(FonteGazzetta::interpreta("SG", "<rss><channel><link>altro</link></channel></rss>"), ErroreDati);
    // Un link verso un altro sito non viene conservato.
    auto x = feed("SG", voce("DECRETO", "Oggetto.", "26A00001", "SG"));
    x = testo::sostituisci(x, "http://www.gazzettaufficiale.it/eli/id", "http://www.gazzettaufficiale.it.example/id");
    CHECK(FonteGazzetta::interpreta("SG", x).voci.at(0).link.empty());
    // Le entità esterne non vengono lette.
    Cartella c;
    std::ofstream(c.percorso / "segreto.txt") << "SEGRETO";
    x = feed("SG", voce("DECRETO", "a &amp; b &e;", "26A00001", "SG"));
    x.insert(x.find("<rss"), "<!DOCTYPE rss [<!ENTITY e SYSTEM \"" + versoUtf8(c.percorso / "segreto.txt") + "\">]>");
    CHECK_THROWS_AS(FonteGazzetta::interpreta("SG", x), ErroreDati);
}

TEST_CASE("gazzetta: una sola richiesta per serie, in HTTPS") {
    HttpFinto http;
    http.risposta = [](const RichiestaHttp&) { return RispostaHttp{200, feed("S3", ""), {}}; };
    FonteGazzetta f(http, {}, [](std::chrono::milliseconds) {});
    CHECK(f.scarica("S3").voci.empty());
    REQUIRE(http.richieste.size() == 1);
    CHECK(http.richieste[0].url == "https://www.gazzettaufficiale.it/rss/S3");
}

TEST_CASE("regioni: da dove si ricavano") {
    using regioni::Origine;
    using regioni::riconosci;
    const auto prova = [](const char* ente, const char* oggetto, std::vector<std::string> attese, Origine o) {
        CAPTURE(ente);
        CAPTURE(oggetto);
        const auto e = riconosci(ente, oggetto);
        CHECK(e.regioni == attese);
        CHECK(e.origine == o);
    };
    prova("REGIONE SICILIANA", "", {"Sicilia"}, Origine::Ente);
    prova("REGIONE AUTONOMA FRIULI VENEZIA GIULIA", "", {"Friuli-Venezia Giulia"}, Origine::Ente);
    prova("REGIONE AUTONOMA VALLE D'AOSTA", "", {"Valle d'Aosta"}, Origine::Ente);
    prova("PROVINCIA AUTONOMA DI BOLZANO", "", {"Trentino-Alto Adige"}, Origine::Ente);
    prova("COMUNE DI FORLI'", "", {"Emilia-Romagna"}, Origine::Sede);
    prova("UNIVERSITA' DELL'AQUILA", "", {"Abruzzo"}, Origine::Sede);
    prova("UNIVERSITA' DI MODENA E REGGIO EMILIA", "", {"Emilia-Romagna"}, Origine::Sede);
    prova("COMUNE DI CASTRO", "", {}, Origine::Nessuna);  // ce ne sono in più regioni
    prova("MINISTERO DELLA SALUTE", "Tutela del vino «Lazio»", {}, Origine::Nessuna);
    prova("", "Norme della Regione Sardegna in materia di prova", {"Sardegna"}, Origine::Oggetto);
    prova("", "Stato di emergenza nelle Regioni Marche e Umbria", {"Marche", "Umbria"}, Origine::Oggetto);
}

TEST_CASE("gazzetta: archivio, filtri e numeri saltati") {
    Cartella c;
    Archivio db(c.percorso / "l.db");
    const auto voci = voce("REGIONE PIEMONTE - LEGGE REGIONALE 11 giugno 2026, n. 13", "Uno.", "26R00001", "S3") +
                      voce("REGIONE LAZIO - REGOLAMENTO REGIONALE 1 aprile 2026, n. 3", "Due.", "26R00002", "S3");
    auto e = db.aggiungiGazzetta(FonteGazzetta::interpreta("S3", feed("S3", voci)));
    CHECK(e.nuove == 2);
    CHECK(e.numeriSaltati == 0);
    CHECK(db.aggiungiGazzetta(FonteGazzetta::interpreta("S3", feed("S3", voci))).nuove == 0);
    db.aggiungiGazzetta(FonteGazzetta::interpreta(
        "S4", feed("S4", voce("COMUNE DI TORINO - CONCORSO (scad. 6 gennaio 2027)", "Tre.", "26E00001", "S4") +
                             voce("MINISTERO DI PROVA - AVVISO", "Quattro.", "26E00002", "S4"))));

    CHECK(db.gazzetta({}, 100).size() == 4);
    CHECK(db.gazzetta({}, 1).size() == 1);
    CHECK(db.gazzetta({"S3", "", ""}, 100).size() == 2);
    CHECK(db.gazzetta({"", "CONCORSO", ""}, 100).size() == 1);
    const auto piemonte = db.gazzetta({"", "", "Piemonte"}, 100);
    REQUIRE(piemonte.size() == 2);
    CHECK(piemonte[0].regione.regioni == std::vector<std::string>{"Piemonte"});
    CHECK(db.gazzetta({"S4", "", "Piemonte"}, 100).at(0).regione.origine == regioni::Origine::Sede);
    CHECK(db.gazzetta({"", "", "?"}, 100).at(0).codice == "26E00002");
    CHECK(db.tipiGazzetta("S3") == std::vector<std::string>{"LEGGE REGIONALE", "REGOLAMENTO REGIONALE"});

    CHECK(db.aggiungiGazzetta(FonteGazzetta::interpreta("S3", feed("S3", "", "52"))).numeriSaltati == 2);
    // I sommari non entrano tra le leggi: niente riassunti né invii.
    CHECK(db.conteggi().totale() == 0);
    CHECK(db.elenco(10).empty());
}

TEST_CASE("gazzetta: un database della versione precedente si aggiorna senza perdere nulla") {
    Cartella c;
    const auto file = c.percorso / "l.db";
    {
        Archivio db(file);
        db.aggiungi(atto("26G00001", "2026-12-20"));
        db.salvaSintesi("26G00001", sintesi());
    }
    sqlite3* s = nullptr;
    REQUIRE(sqlite3_open(versoUtf8(file).c_str(), &s) == SQLITE_OK);
    REQUIRE(sqlite3_exec(s, "ALTER TABLE atto DROP COLUMN fonte; DROP TABLE coda_gazzetta; DROP TABLE regione_gazzetta; DROP TABLE voce_gazzetta; DROP TABLE numero_gazzetta;"
                            "PRAGMA user_version=1", nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(s);

    Archivio db(file);
    CHECK(db.conteggi().riassunti == 1);
    CHECK(db.leggi("26G00001")->titolo == "Titolo di 26G00001");
    CHECK(db.leggiSintesi("26G00001"));
    CHECK(db.gazzetta({}, 10).empty());
    CHECK(std::filesystem::exists(c.percorso / "l.db.prima-della-gazzetta"));
}

TEST_CASE("gazzetta: serie scelte in config.json") {
    Cartella c;
    const auto file = c.percorso / "config.json";
    std::ofstream(file) << R"({"canale":"@prova","altro":7})";
    CHECK(leggiConfigurazione(file).serieGazzetta.empty());
    salvaSerieGazzetta(file, {"SG", "S3"}, {"S3", "S4"});
    const auto conf = leggiConfigurazione(file);
    CHECK(conf.serieGazzetta == std::vector<std::string>{"SG", "S3"});
    CHECK(conf.gazzettaSuTelegram == std::vector<std::string>{"S3"});  // S4 non viene letta
    CHECK(conf.canale == "@prova");
    std::ofstream(file) << R"({"canale":"@prova","gazzetta":{"serie":["XX"]}})";
    CHECK_THROWS_AS(leggiConfigurazione(file), ErroreConfigurazione);
}

TEST_CASE("gazzetta: su Telegram l'ultimo numero delle serie scelte, una volta sola") {
    Cartella c;
    Archivio db(c.percorso / "l.db");
    Configurazione conf;
    CanaleFinto canale;
    const auto numero = [](const std::string& serie, const std::string& voci, const char* n) {
        return FonteGazzetta::interpreta(serie, feed(serie, voci, n));
    };
    const auto quanti = [&](const char* serie) { return db.gazzettaDaInviare(serie).size(); };
    // Scaricati quando la serie non era scelta: parte solo l'ultimo numero.
    const auto lazio = voce("REGIONE LAZIO - LEGGE REGIONALE 1 aprile 2026, n. 3", "Vecchia.", "26R00001", "S3");
    auto vecchio = numero("S3", lazio, "48");
    vecchio.data = vecchio.voci[0].data = "2026-12-12";
    vecchio.voci[0].numero = 48;
    db.aggiungiGazzetta(vecchio);
    db.aggiungiGazzetta(numero("S3", voce("REGIONE PIEMONTE - LEGGE REGIONALE 2 aprile 2026, n. 4", "A &amp; b.",
                                          "26R00002", "S3"), "49"));
    conf.gazzettaSuTelegram = {"S3", "SG"};
    CHECK(quanti("S3") == 1);
    // Le leggi dello Stato arrivano già da Normattiva, comunque siano state scaricate.
    db.aggiungiGazzetta(numero("SG", voce("LEGGE 18 dicembre 2026, n. 234", "Legge.", "26G00001", "SG"), "299"), true);
    db.aggiungiGazzetta(numero("SG", voce("DECRETO-LEGGE 18 dicembre 2026, n. 235", "Dl.", "26G00002", "SG"), "299"));
    CHECK(quanti("SG") == 0);

    canale.diProva = true;
    CHECK(inviaGazzetta(conf, db, canale).inviati == 0);
    CHECK(canale.messaggi.size() == 1);
    CHECK(quanti("S3") == 1);  // la prova non consuma nulla
    canale.messaggi.clear();
    canale.diProva = false;

    canale.guasto = [](const std::string&) { throw ErroreTemporaneo("rete"); };
    CHECK(inviaGazzetta(conf, db, canale).problemi);
    CHECK(quanti("S3") == 1);
    canale.guasto = nullptr;
    CHECK(inviaGazzetta(conf, db, canale).inviati == 1);
    REQUIRE(canale.messaggi.size() == 1);
    CHECK(canale.messaggi[0].rfind("#Regioni #LeggeRegionale #Piemonte\n", 0) == 0);
    CHECK(testo::contiene(canale.messaggi[0], "A &amp; b."));
    CHECK(testo::contiene(canale.messaggi[0], "senza riassunto"));
    CHECK(inviaGazzetta(conf, db, canale).inviati == 0);

    // Serie tolta e rimessa: ciò che è già partito non si ripete e gli arretrati non partono.
    conf.gazzettaSuTelegram = {};
    inviaGazzetta(conf, db, canale);
    conf.gazzettaSuTelegram = {"S3"};
    CHECK(inviaGazzetta(conf, db, canale).inviati == 0);
    CHECK(canale.messaggi.size() == 1);
}

TEST_CASE("gazzetta: molti atti in pochi messaggi, un rifiuto non blocca gli altri") {
    Cartella c;
    Archivio db(c.percorso / "l.db");
    Configurazione conf;
    conf.gazzettaSuTelegram = {"S4"};
    std::string voci;
    for (int i = 100; i < 174; ++i)
        voci += voce(std::string(i % 2 ? "COMUNE DI TORINO" : "COMUNE DI TERNI") + " - CONCORSO (scad. 6 gennaio 2027)",
                     std::string(300, 'x'), "26E00" + std::to_string(i), "S4");
    db.aggiungiGazzetta(FonteGazzetta::interpreta("S4", feed("S4", voci)), true);
    CanaleFinto canale;
    int n = 0;
    canale.guasto = [&](const std::string&) {
        if (++n == 2) throw ErroreDati("rifiutato");
    };
    const auto e = inviaGazzetta(conf, db, canale);
    CHECK(e.problemi);
    CHECK(e.inviati < 74);
    CHECK(canale.messaggi.size() < 10);
    for (const auto& m : canale.messaggi) {
        CHECK(messaggi::lunghezzaVisibile(m) <= messaggi::LIMITE_TELEGRAM);
        CHECK(testo::contiene(m, "#Concorsi\n<b>Gazzetta Ufficiale, Concorsi ed Esami n. 49 del 19/12/2026: 74 atti</b>"));
    }
    CHECK(testo::contiene(canale.messaggi.front(), "#Concorso #Piemonte"));
    CHECK(db.gazzettaDaInviare("S4").empty());
}

TEST_CASE("gazzetta: nelle inserzioni niente nomi di persone") {
    auto v = una("P2", "TRIBUNALE DI ROMA", "Nomina curatore eredita' giacente di Mario Esempio");
    auto m = messaggi::voceGazzetta(v);
    CHECK_FALSE(testo::contiene(m, "Mario"));
    CHECK(testo::contiene(m, "TRIBUNALE DI ROMA - EREDITA' GIACENTE"));
    CHECK(testo::contiene(m, v.link));
    v = una("P2", "EREDITA' DI ESEMPIO MARIO", "Avviso per Mario Esempio");
    CHECK_FALSE(testo::contiene(messaggi::voceGazzetta(v), "ESEMPIO"));
    NumeroGazzetta n{"P2", v.data, v.numero, {v}};
    CHECK_FALSE(testo::contiene(messaggi::riepiloghiGazzetta(n).at(0).html, "ESEMPIO"));

    // Voci corte: entrerebbero in un messaggio, ma Telegram ignorerebbe i link oltre il centesimo.
    n.voci.assign(80, una("P2", "TRIBUNALE DI ROMA", "Ammortamento"));
    CHECK(messaggi::riepiloghiGazzetta(n).size() == 2);
}
