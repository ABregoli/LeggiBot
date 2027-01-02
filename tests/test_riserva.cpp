#include <doctest/doctest.h>

#include "Aiuti.h"
#include "FonteNormattiva.h"
#include "Messaggi.h"
#include "Motore.h"
#include "RiservaGazzetta.h"
#include "Testo.h"

using namespace prove;

namespace
{

// Stessa struttura delle pagine reali, con testo inventato.
const std::string SCHEDA = R"(<html><head>
<meta about="gu:id/2026/12/30/26G00901/sg" property="eli:id_local" content="26G00901" />
<meta about="gu:id/2026/12/30/26G00901/sg" property="eli:date_document" content="2026-12-28" datatype="xsd:date" />
<meta about="gu:id/2026/12/30/26G00901/sg" property="eli:date_publication" content="2026-12-30" datatype="xsd:date" />
</head><body><h2 class="consultazione">
	DECRETO LEGISLATIVO <span>

	28 dicembre 2026, n. 901&nbsp;
	</span></h2><h3 class="consultazione" style="border: none;">
<span about="gu:id/2026/12/30/26G00901/sg/ita" property="eli:title">Disposizioni  di
prova &amp; altro. (26G00901)
</span></h3><h4 class="note"><span>note:</span>
<span class="rosso"> Entrata in vigore del provvedimento: 31/12/2026 </span></h4></body></html>)";

const std::string MODULO = R"(<form id="menuExportForm" action="/atto/stampa/serie_generale/originario" method="post">
<input type="checkbox"  value="1" name="noteSelected" class="cbselected"> Includi Note
<input type="hidden" value="1" name="_noteSelected" >
<input name="articoliSelected" type="checkbox" value="art.versione=1&art.idArticolo=1&" checked="checked"/>
<input name="articoliSelected" type="checkbox" value="art.versione=1&art.idArticolo=2&" checked="checked"/>
<input name="articoliSelected" type="checkbox" value="art.flagTipoArticolo=1&" checked="checked"/>
<input type="hidden"
  name="annoVigenza"
  value="2026" />
<input type="submit" name="creaHTML"  value="Visualizza"  /></form>)";

const std::string TESTO = R"(<pre>Titolo</pre><div class="wrapper_pre"><PRE>
           IL PRESIDENTE DELLA REPUBBLICA
  Emana il seguente decreto legislativo:
                               Art. 1
  1. L'imposta &egrave; ridotta se il reddito &lt; 1000 euro.
</PRE><PRE>                           Art. 2-bis
  1. Altro <span>comma</span>.
</PRE><PRE>   Allegato
   Art. 9
   Tabella.
</PRE></div>)";

/**
 * @brief Simula Normattiva in ritardo o spenta e la Gazzetta funzionante.
 * @param normattivaElenca false se Normattiva non risponde nemmeno all'elenco.
 * @param esportazioni Conta le esportazioni chieste.
 * @return Client finto.
 */
HttpFinto sito(bool normattivaElenca, int& esportazioni)
{
    HttpFinto h;
    h.risposta = [normattivaElenca, &esportazioni](const RichiestaHttp& r) -> RispostaHttp
    {
        const auto ha = [&](const char* s) { return r.url.find(s) != std::string::npos; };
        if(ha("/ricerca/avanzata"))
        {
            if(!normattivaElenca)
            {
                return {500, "", {}};
            }
            return {
                200,
                R"({"listaAtti":[{"codiceRedazionale":"26G00901","dataGU":"2026-12-30","denominazioneAtto":"DECRETO LEGISLATIVO"}],"numeroPagine":1,"numeroAttiTrovati":1})",
                {}};
        }
        if(ha("nuova-ricerca"))
        {
            ++esportazioni;
            return {202, "aaaa", {}};
        }
        if(ha("conferma-ricerca"))
        {
            return {200, "{}", {}};
        }
        if(ha("check-status"))
        {
            return {200, R"({"stato":1,"descrizioneStato":"In attesa"})", {}};
        }
        if(ha("/rss/SG"))
        {
            return {
                200,
                R"(<rss xmlns:content="http://purl.org/rss/1.0/modules/content/"><channel><link>http://www.gazzettaufficiale.it/eli/gu/2026/12/30/302/SG/html</link><item><title>DECRETO LEGISLATIVO 28 dicembre 2026, n. 901</title><link>http://www.gazzettaufficiale.it/eli/id/2026/12/30/26G00901/SG</link><content:encoded>Prova. (26G00901)</content:encoded></item></channel></rss>)",
                {}};
        }
        if(ha("/eli/id/2026/12/30/26G00901/sg"))
        {
            return {200, SCHEDA, {}};
        }
        if(ha("/atto/vediMenuHTML"))
        {
            return {200, MODULO, {}};
        }
        if(ha("/atto/stampa/"))
        {
            return {200, TESTO, {}};
        }
        return {404, "", {}};
    };
    return h;
}

}  // namespace

TEST_CASE("riserva: scheda, modulo e testo della Gazzetta")
{
    const AttoMancante m{"26G00901", "2026-12-30"};
    const auto a = RiservaGazzetta::leggiScheda(m, SCHEDA);
    CHECK(a.tipo == "DECRETO LEGISLATIVO");
    CHECK(a.numero == "901");
    CHECK(a.dataAtto == "2026-12-28");
    CHECK(a.titolo == "Disposizioni di prova & altro.");
    CHECK(a.dataVigore == "2026-12-31");
    CHECK(a.urn == "urn:nir:stato:decreto.legislativo:2026-12-28;901");
    CHECK(a.fonte == "Gazzetta Ufficiale");
    CHECK_THROWS_AS(RiservaGazzetta::leggiScheda({"26G00902", "2026-12-30"}, SCHEDA), ErroreDati);

    const auto f = RiservaGazzetta::leggiModulo(MODULO);
    CHECK(f.azione == "/atto/stampa/serie_generale/originario");
    CHECK(f.elementi == 3);
    CHECK(f.corpo.rfind("_noteSelected=1&articoliSelected=art.versione%3D1%26art.idArticolo%3D1%26&", 0) == 0);
    CHECK(testo::contiene(f.corpo, "&annoVigenza=2026&creaHTML=Visualizza"));
    CHECK_THROWS_AS(RiservaGazzetta::leggiModulo("<html>"), ErroreDati);

    const auto p = RiservaGazzetta::leggiTesto(TESTO, 3);
    REQUIRE(p.size() == 3);
    CHECK(p[0].etichetta == "Art. 1");
    CHECK(testo::contiene(p[0].testo, "L'imposta è ridotta se il reddito < 1000 euro."));
    CHECK(p[1].etichetta == "Art. 2-bis");
    CHECK(testo::contiene(p[1].testo, "1. Altro comma."));
    CHECK(p[2].genere == "allegato");
    CHECK_THROWS_AS(RiservaGazzetta::leggiTesto(TESTO, 4), ErroreDati);  // manca un articolo
    // La legge di bilancio è così: il testo vero sta solo nel PDF.
    CHECK_THROWS_AS(RiservaGazzetta::leggiTesto(
                        testo::sostituisci(TESTO, "Tabella.", "Parte di provvedimento in  formato\n grafico"), 3),
                    ErroreDati);
}

TEST_CASE("riserva: con Normattiva in ritardo il testo viene dalla Gazzetta, una volta sola")
{
    Cartella c;
    Archivio db(c.percorso / "l.db");
    int esportazioni = 0;
    auto h = sito(true, esportazioni);
    const auto scarica = [&]
    {
        FonteNormattiva f(h, {}, [](std::chrono::seconds) {}, std::chrono::seconds(600));
        RiservaGazzetta r(h, {}, [](std::chrono::seconds) {});
        f.ricorda(db);
        f.riserva(r);
        return f.scarica(giorno("2026-12-28"), giorno("2026-12-31"));
    };
    const auto e = scarica();
    REQUIRE(e.atti.size() == 1);
    CHECK(e.mancanti.empty());
    CHECK_FALSE(e.interrotto);
    CHECK_FALSE(db.esportazioneSospesa());
    REQUIRE(db.aggiungi(e.atti[0]));
    CHECK(db.leggi("26G00901")->fonte == "Gazzetta Ufficiale");
    CHECK(testo::contiene(messaggi::singolo(*db.leggi("26G00901"), sintesi()), "Fonte: Gazzetta Ufficiale, testo non"));
    CHECK(testo::contiene(messaggi::riepiloghi({*db.leggi("26G00901"), atto("26G00001", "2026-12-20")}).at(0).html,
                          "Fonte: Gazzetta Ufficiale e Normattiva"));

    // Quando arriva anche da Normattiva è lo stesso atto: non si riscarica e non si ripete.
    CHECK(scarica().atti.empty());
    CHECK(esportazioni == 1);
    CHECK_FALSE(db.aggiungi(atto("26G00901", "2026-12-30")));
}

TEST_CASE("riserva: testo solo nel PDF, l'atto resta in attesa di Normattiva")
{
    Cartella c;
    Archivio db(c.percorso / "l.db");
    int esportazioni = 0;
    auto h = sito(true, esportazioni);
    const auto normale = h.risposta;
    h.risposta = [&](const RichiestaHttp& r)
    {
        auto p = normale(r);
        p.corpo = testo::sostituisci(p.corpo, "Tabella.", "Parte in formato grafico");
        return p;
    };
    FonteNormattiva f(h, {}, [](std::chrono::seconds) {}, std::chrono::seconds(600));
    RiservaGazzetta r(h, {}, [](std::chrono::seconds) {});
    f.ricorda(db);
    f.riserva(r);
    const auto e = f.scarica(giorno("2026-12-28"), giorno("2026-12-31"));
    CHECK(e.atti.empty());
    CHECK(e.mancanti.size() == 1);
    CHECK(db.esportazioneSospesa());  // si ritira al prossimo avvio
}

TEST_CASE("riserva: Normattiva spenta, si usa l'ultima Gazzetta ma il periodo resta aperto")
{
    Cartella c;
    Archivio db(c.percorso / "l.db");
    int esportazioni = 0;
    auto h = sito(false, esportazioni);
    Configurazione conf;
    FonteNormattiva f(h, {}, [](std::chrono::seconds) {}, std::chrono::seconds(600));
    RiservaGazzetta r(h, {}, [](std::chrono::seconds) {});
    f.ricorda(db);
    f.riserva(r);
    IaFinta ia;
    CanaleFinto canale;
    Motore m(conf, f, db, ia, canale);
    db.impostaUltimaDataCompletata(giorno("2026-12-28"));
    const auto e = m.esegui(giorno("2027-01-02"));
    CHECK(e.nuovi == 1);
    CHECK(e.inviati == 1);
    CHECK(e.problemi);
    CHECK(db.ultimaDataCompletata() == giorno("2026-12-28"));
    CHECK(m.esegui(giorno("2027-01-02")).inviati == 0);
    CHECK(canale.messaggi.size() == 1);
}
