#include <doctest/doctest.h>

#include <fstream>

#include "Aiuti.h"
#include "Configurazione.h"
#include "DivisoreTesto.h"
#include "IstanzaUnica.h"
#include "Messaggi.h"
#include "Regioni.h"
#include "Testo.h"

using namespace prove;

TEST_CASE("divisione: gli articoli corti restano interi e nell'ordine") {
    std::vector<Parte> p;
    for (int i = 1; i <= 6; ++i) p.push_back({"articolo", "Art. " + std::to_string(i), "", std::string(300, 'a')});
    const auto b = dividiPerArticoli(p, 1000);
    REQUIRE(b.size() == 2);
    CHECK(testo::contiene(b[0], "[Art. 1]"));
    CHECK(testo::contiene(b[0], "[Art. 3]"));
    CHECK(testo::contiene(b[1], "[Art. 4]"));
    for (const auto& x : b) CHECK(x.size() <= 1000);
}

TEST_CASE("divisione: un articolo lungo si taglia all'inizio di un comma") {
    std::string t;
    for (int i = 1; i <= 20; ++i) t += "\n" + std::to_string(i) + ". " + std::string(150, 'b') + " fine.";
    const auto b = dividiPerArticoli({{"articolo", "Art. 9", "Norme", t}}, 700);
    REQUIRE(b.size() > 1);
    for (const auto& x : b) {
        CHECK(x.size() <= 700);
        CHECK(x.rfind("[Art. 9, continua]\n", 0) == 0);
    }
    const auto secondo = b[1].substr(std::string("[Art. 9, continua]\n").size());
    CHECK(secondo[0] >= '1');
    CHECK(secondo[0] <= '9');
}

TEST_CASE("divisione: nessun carattere perso, nessun carattere UTF-8 spezzato") {
    std::string t;
    for (int i = 0; i < 500; ++i) t += "è€😀";
    std::string unito;
    for (const auto& x : spezza(t, 101)) {
        CHECK(x.size() <= 101);
        CHECK((static_cast<unsigned char>(x[0]) & 0xC0) != 0x80);
        unito += x;
    }
    CHECK(unito == t);
    CHECK(spezza("", 100).empty());
}

TEST_CASE("divisione: le premesse si tolgono solo se c'è la formula") {
    CHECK(senzaPremesse("Visto l'articolo 76;\nEmana\nil seguente decreto legislativo:\nArt. 1\n1. Testo") ==
          "Art. 1\n1. Testo");
    CHECK(senzaPremesse("Art. 2\n1. Testo") == "Art. 2\n1. Testo");
}

TEST_CASE("testo: accorciare rispetta il limite in unità UTF-16") {
    CHECK(testo::lunghezzaUtf16("aè€😀") == 5);
    CHECK(testo::accorcia("breve", 10) == "breve");
    const auto r = testo::accorcia("una frase abbastanza lunga da tagliare", 20);
    CHECK(testo::lunghezzaUtf16(r) <= 20);
    CHECK(r == "una frase…");
    CHECK(testo::accorcia("prima seconda terza", 15) == "prima seconda…");
}

TEST_CASE("messaggio singolo: contenuto, HTML protetto e limite di Telegram") {
    auto a = atto("26G00235", "2026-12-21");
    a.titolo = "Titolo con <b>tag</b> & simboli";
    a.dataVigore.reset();
    auto s = sintesi();
    s.valoriNonTrovati = {"50%"};
    const auto m = messaggi::singolo(a, s);
    CHECK(testo::contiene(m, "#fisco"));
    CHECK(testo::contiene(m, "&lt;b&gt;tag&lt;/b&gt; &amp; simboli"));
    CHECK(testo::contiene(m, "In vigore dal:</b> non indicato"));
    CHECK(testo::contiene(m, a.linkUfficiale));
    CHECK(testo::contiene(m, "Da verificare"));
    CHECK(testo::contiene(m, "Sintesi automatica senza valore legale"));

    a.titolo = std::string(9000, 'x');
    s.cosaCambia = {std::string(300, 'y'), std::string(300, 'y'), std::string(300, 'y')};
    s.perChi = s.daQuando = std::string(300, 'z');
    s.attiModificati = std::vector<std::string>(5, std::string(150, 'w'));
    s.valoriNonTrovati = std::vector<std::string>(50, "123.456");
    CHECK(messaggi::lunghezzaVisibile(messaggi::singolo(a, s)) <= messaggi::LIMITE_TELEGRAM);
}

TEST_CASE("hashtag: tema, tipo di atto e regione nominata nel titolo") {
    auto a = atto("26G00235", "2026-12-21");
    a.tipo = "DECRETO-LEGGE";
    a.titolo = "Interventi urgenti nella Regione Emilia-Romagna";
    auto s = sintesi();
    CHECK(messaggi::singolo(a, s).rfind("#fisco #DecretoLegge #EmiliaRomagna\n", 0) == 0);
    s.tema = "previdenza e sanità";
    a.tipo = "DECRETO LEGISLATIVO";
    a.titolo = "Norme per il vino Lazio";  // non dice che riguarda la regione
    CHECK(messaggi::singolo(a, s).rfind("#previdenza_e_sanità #DecretoLegislativo\n", 0) == 0);
    a.titolo = "Modifiche allo statuto della Regione autonoma Valle d'Aosta";
    CHECK(messaggi::hashtagAtto(a) == std::vector<std::string>{"#DecretoLegislativo", "#ValleDAosta"});
    CHECK(testo::contiene(messaggi::riepiloghi({a}).at(0).html, "#DecretoLegislativo #ValleDAosta"));

    // Ogni hashtag usato nei messaggi è nell'elenco da fissare, che sta in un messaggio.
    const auto elenco = messaggi::elencoHashtag({"fisco", "altro"});
    for (const char* h : {"#fisco", "#Legge ", "#DecretoLegge", "#ValleDAosta", "#EmiliaRomagna"})
        CHECK(testo::contiene(elenco, h));
    CHECK(messaggi::lunghezzaVisibile(elenco) <= messaggi::LIMITE_TELEGRAM);

    // Anche con tutte le regioni nel titolo il messaggio resta nel limite.
    a.titolo = "Regioni";
    for (const auto& r : regioni::elenco()) a.titolo += " " + r;
    a.titolo += " " + std::string(900, 'x');
    s.cosaCambia = {std::string(300, 'y'), std::string(300, 'y'), std::string(300, 'y')};
    s.perChi = s.daQuando = std::string(300, 'z');
    s.attiModificati = std::vector<std::string>(5, std::string(150, 'w'));
    s.valoriNonTrovati = std::vector<std::string>(50, "123.456");
    CHECK(messaggi::lunghezzaVisibile(messaggi::singolo(a, s)) <= messaggi::LIMITE_TELEGRAM);
}

TEST_CASE("riepilogo: più messaggi entro il limite, ogni atto una sola volta") {
    std::vector<Atto> atti;
    for (int i = 100; i < 160; ++i) {
        atti.push_back(atto("26G00" + std::to_string(i), "2026-12-01"));
        atti.back().titolo = std::string(400, 't');
    }
    const auto r = messaggi::riepiloghi(atti);
    REQUIRE(r.size() > 1);
    std::vector<std::string> codici;
    for (const auto& x : r) {
        CHECK(messaggi::lunghezzaVisibile(x.html) <= messaggi::LIMITE_TELEGRAM);
        codici.insert(codici.end(), x.codici.begin(), x.codici.end());
    }
    REQUIRE(codici.size() == atti.size());
    for (std::size_t i = 0; i < atti.size(); ++i) CHECK(codici[i] == atti[i].codice);
}

TEST_CASE("configurazione: valori letti, percorsi relativi e token rifiutato") {
    Cartella c;
    const auto f = c.percorso / "config.json";
    const auto scrivi = [&](const std::string& t) { std::ofstream(f, std::ios::binary) << t; };
    scrivi("\xEF\xBB\xBF{\"canale\":\"@x\",\"temi\":[\"Fisco\"],\"giorni\":{\"primo_avvio\":14}}");
    const auto k = leggiConfigurazione(f);
    CHECK(k.canale == "@x");
    CHECK(k.temi == std::vector<std::string>{"fisco", "altro"});
    CHECK(k.giorniPrimoAvvio == 14);
    CHECK(k.database == c.percorso / "dati/leggibot.db");
    scrivi("{\"token\":\"123\"}");
    CHECK_THROWS_AS(leggiConfigurazione(f), ErroreConfigurazione);
    scrivi("{\"soglia_riepilogo\":\"molti\"}");
    CHECK_THROWS_AS(leggiConfigurazione(f), ErroreConfigurazione);
    scrivi("{rotto");
    CHECK_THROWS_AS(leggiConfigurazione(f), ErroreConfigurazione);
}

TEST_CASE("la configurazione di esempio è valida") {
    CHECK(leggiConfigurazione(daUtf8(LEGGIBOT_CARTELLA) / "config.esempio.json").sogliaRiepilogo == 10);
}

TEST_CASE("istanza unica: la seconda non parte, poi il blocco si libera") {
    Cartella c;
    const auto f = c.percorso / "x.lock";
    {
        IstanzaUnica prima(f);
        CHECK(prima.ottenuta());
        IstanzaUnica seconda(f);
        CHECK_FALSE(seconda.ottenuta());
    }
    CHECK(IstanzaUnica(f).ottenuta());
}
