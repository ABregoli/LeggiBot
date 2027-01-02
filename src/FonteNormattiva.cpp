#include "FonteNormattiva.h"

#include <algorithm>
#include <chrono>
#include <tuple>

#include "ArchivioZip.h"
#include "Errori.h"
#include "Json.h"
#include "Registro.h"
#include "Testo.h"

namespace leggibot {

namespace {

using json::Lista;
using json::Oggetto;

// Percorre l'albero di titoli e capi e raccoglie le foglie che hanno un testo.
void raccogliParti(const Oggetto::Ptr& nodo, const std::string& genere, std::vector<Parte>& parti, int livello = 0) {
    if (!nodo || livello > 30) return;
    const auto testoParte = json::stringa(nodo, "testo");
    if (!testo::ripulisci(testoParte).empty()) {
        Parte p;
        p.genere = genere;
        p.etichetta = testo::compatta(json::stringa(nodo, "numNir"));
        if (genere == "articolo" && !p.etichetta.empty() && p.etichetta[0] >= '0' && p.etichetta[0] <= '9')
            p.etichetta = "Art. " + p.etichetta;
        if (p.etichetta.empty()) p.etichetta = genere == "articolo" ? "Articolo" : "Allegato";
        p.rubrica = testo::compatta(json::stringa(nodo, "rubricaNir"));
        p.testo = testo::ripulisci(testoParte);
        parti.push_back(std::move(p));
    }
    if (const auto figli = nodo->getArray("elementi"))
        for (std::size_t i = 0; i < figli->size(); ++i)
            raccogliParti(figli->getObject(static_cast<unsigned>(i)), genere, parti, livello + 1);
}

std::string pulisciTitolo(std::string t, const std::string& codice) {
    t = testo::compatta(testo::sostituisci(std::move(t), "(" + codice + ")", ""));
    return t;
}

}  // namespace

namespace {

// Gli errori che riguardano il gettone: gli altri, come un blocco del sito, possono passare da soli.
bool gettonePerso(int stato) { return stato == 400 || stato == 404 || stato == 410; }

// Le parole di Normattiva, es. "Ricerca confermata in attesa di elaborazione".
std::string descrizione(const Oggetto::Ptr& o) {
    const auto d = testo::compatta(json::stringa(o, "descrizioneStato"));
    return d.empty() ? "" : ": " + testo::accorcia(d, 120);
}

[[noreturn]] void rifiutata(const std::string& cosa, int stato) {
    throw ErroreTemporaneo("Normattiva, " + cosa + ": risposta HTTP " + std::to_string(stato) +
                           (stato == 403 || stato == 409 ? ", richiesta bloccata dal sito: riprovo al prossimo avvio" : ""));
}

}  // namespace

FonteNormattiva::FonteNormattiva(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa,
                                 std::chrono::seconds attesaEsportazione, std::string indirizzo)
    : http_(http),
      tentativi_(tentativi),
      pausa_(std::move(pausa)),
      attesaEsportazione_(attesaEsportazione),
      indirizzo_(std::move(indirizzo)) {}

std::optional<std::string> FonteNormattiva::leggiVigore(const std::string& nota) {
    const std::string chiave = "entrata in vigore del provvedimento:";
    const auto n = testo::minuscolo(testo::compatta(nota));
    const auto p = n.find(chiave);
    if (p == std::string::npos) return std::nullopt;
    const auto d = testo::ripulisci(std::string_view(n).substr(p + chiave.size())).substr(0, 10);
    if (d.size() != 10) return std::nullopt;
    const std::string iso = d.substr(6, 4) + "-" + d.substr(3, 2) + "-" + d.substr(0, 2);
    if (!date::leggi(iso)) return std::nullopt;
    return iso;
}

bool FonteNormattiva::tipoAmmesso(const std::string& t) {
    return t == "LEGGE" || t == "DECRETO-LEGGE" || t == "DECRETO LEGISLATIVO";
}

RispostaHttp FonteNormattiva::chiama(const std::string& metodo, const std::string& percorso, const std::string& corpo) {
    RichiestaHttp r;
    r.metodo = metodo;
    r.url = indirizzo_ + percorso;
    r.corpo = corpo;
    r.attesa = std::chrono::seconds(120);
    return eseguiConTentativi(http_, r, tentativi_, pausa_);
}

std::vector<AttoMancante> FonteNormattiva::elenca(const std::string& da, const std::string& a) {
    std::vector<AttoMancante> r;
    int trovati = 0;
    for (int pagina = 1, pagine = 1; pagina <= pagine; ++pagina) {
        Oggetto::Ptr impaginazione = new Oggetto;
        impaginazione->set("paginaCorrente", pagina);
        impaginazione->set("numeroElementiPerPagina", 50);
        Oggetto::Ptr q = new Oggetto;
        q->set("dataInizioPubProvvedimento", da);
        q->set("dataFinePubProvvedimento", a);
        q->set("orderType", "vecchio");
        q->set("paginazione", impaginazione);

        const auto risposta = chiama("POST", "/ricerca/avanzata", json::scrivi(q));
        if (risposta.stato != 200)
            throw ErroreTemporaneo("Normattiva, elenco atti: risposta HTTP " + std::to_string(risposta.stato));
        const auto o = json::oggetto(risposta.corpo);
        const auto lista = o->getArray("listaAtti");
        if (!lista) throw ErroreDati("Normattiva, elenco atti: risposta senza listaAtti");
        pagine = std::min(json::intero(o, "numeroPagine", 0), 1000);
        trovati = json::intero(o, "numeroAttiTrovati", 0);
        for (std::size_t i = 0; i < lista->size(); ++i) {
            const auto atto = lista->getObject(static_cast<unsigned>(i));
            if (!tipoAmmesso(json::stringa(atto, "denominazioneAtto"))) continue;
            AttoMancante m{json::stringa(atto, "codiceRedazionale"), json::stringa(atto, "dataGU").substr(0, 10)};
            if (m.codice.empty() || !date::leggi(m.dataPubblicazione))
                throw ErroreDati("Normattiva, elenco atti: dati incompleti");
            const bool presente = std::any_of(r.begin(), r.end(), [&](const auto& x) { return x.codice == m.codice; });
            if (!presente) r.push_back(std::move(m));
        }
        if (pagine > 0 && lista->size() == 0 && trovati > 0)
            throw ErroreTemporaneo("Normattiva, elenco atti: pagina vuota inattesa");
    }
    return r;
}

std::string FonteNormattiva::chiediEsportazione(const std::string& da, const std::string& a) {
    // Versione ORIGINARIA ("O"): il dettaglio del singolo atto non dà il testo
    // finché l'atto non è in vigore.
    Oggetto::Ptr filtro = new Oggetto;
    filtro->set("dataInizioPubblicazione", da + "T00:00:00.000Z");
    filtro->set("dataFinePubblicazione", a + "T00:00:00.000Z");
    filtro->set("orderType", "vecchio");
    Oggetto::Ptr q = new Oggetto;
    q->set("formato", "JSON");
    q->set("tipoRicerca", "A");
    q->set("modalita", "C");
    q->set("richiestaExport", "O");
    q->set("parametriRicerca", filtro);

    const auto nuova = chiama("POST", "/ricerca-asincrona/nuova-ricerca", json::scrivi(q));
    const auto gettone = testo::sostituisci(testo::ripulisci(nuova.corpo), "\"", "");
    const bool gettoneValido = !gettone.empty() && gettone.size() <= 64 &&
                               gettone.find_first_not_of("0123456789abcdefABCDEF-") == std::string::npos;
    if (nuova.stato / 100 != 2 || !gettoneValido)
        throw ErroreTemporaneo("Normattiva, richiesta esportazione: risposta HTTP " + std::to_string(nuova.stato));

    const auto conferma =
        chiama("PUT", "/ricerca-asincrona/conferma-ricerca", "{\"token\":\"" + gettone + "\"}");
    if (conferma.stato != 200 && conferma.stato != 202)
        throw ErroreTemporaneo("Normattiva, conferma esportazione: risposta HTTP " + std::to_string(conferma.stato));

    return gettone;
}

std::optional<std::string> FonteNormattiva::ritira(const std::string& gettone) {
    const std::chrono::seconds passo(5);
    for (std::chrono::seconds trascorso(0);; trascorso += passo) {
        const auto stato = chiama("GET", "/ricerca-asincrona/check-status/" + gettone);
        if (stato.stato == 303) break;
        if (stato.stato != 200 && stato.stato != 202) {
            if (!gettonePerso(stato.stato)) rifiutata("stato esportazione", stato.stato);
            registro::avviso("Normattiva, stato esportazione: risposta HTTP " + std::to_string(stato.stato));
            return std::nullopt;
        }
        const auto o = json::oggetto(stato.corpo);
        const int s = json::intero(o, "stato", -1);
        if (s == 3) break;
        if (s == 4 || s == 5) {
            registro::avviso("Normattiva non è riuscita a preparare l'esportazione (stato " + std::to_string(s) + ")");
            return std::nullopt;
        }
        if (trascorso >= attesaEsportazione_)
            throw ErroreTemporaneo("Normattiva non ha ancora preparato i testi dopo " +
                                   std::to_string(attesaEsportazione_.count() / 60) + " minuti (stato " +
                                   std::to_string(s) + descrizione(o) + ")" +
                                   (memoria_ ? ": li ritiro al prossimo avvio, senza richiederli da capo" : ""));
        pausa_(passo);
    }

    auto file = chiama("GET", "/collections/download/collection-asincrona/" + gettone);
    if (file.stato != 200) {
        if (!gettonePerso(file.stato)) rifiutata("scaricamento", file.stato);
        registro::avviso("Normattiva, scaricamento: risposta HTTP " + std::to_string(file.stato));
        return std::nullopt;
    }
    return std::move(file.corpo);
}

std::string FonteNormattiva::esporta(const std::string& da, const std::string& a) {
    const auto adesso = std::chrono::duration_cast<std::chrono::seconds>(
                            std::chrono::system_clock::now().time_since_epoch()).count();
    const auto dimentica = [&] {
        if (memoria_) memoria_->salvaEsportazione(std::nullopt);
    };
    // Prima si prova a ritirare quella lasciata in sospeso: una richiesta nuova tornerebbe in fondo alla coda.
    if (const auto s = memoria_ ? memoria_->esportazioneSospesa() : std::nullopt) {
        constexpr long long UN_GIORNO = 24 * 3600;
        // Basta che copra una parte del periodo: gli altri atti restano mancanti e si chiedono dopo.
        if (adesso - s->chiesta < UN_GIORNO && s->da <= a && s->a >= da) {
            registro::info("Normattiva: riprendo l'esportazione già richiesta");
            const auto file = ritira(s->gettone);
            dimentica();
            if (file) return *file;
        } else {
            dimentica();
        }
    }
    const auto gettone = chiediEsportazione(da, a);
    if (memoria_) memoria_->salvaEsportazione(EsportazioneSospesa{gettone, da, a, adesso});
    const auto file = ritira(gettone);
    dimentica();
    if (!file) throw ErroreTemporaneo("Normattiva: esportazione non riuscita");
    return *file;
}

Atto FonteNormattiva::interpreta(const std::string& contenuto) {
    std::string t = testo::ripulisci(contenuto);
    if (t.rfind("\xEF\xBB\xBF", 0) == 0) t = testo::ripulisci(std::string_view(t).substr(3));
    // A volte Normattiva consegna il JSON codificato in Base64.
    if (!t.empty() && t[0] != '{') t = testo::ripulisci(testo::decodificaBase64(t));

    const auto radice = json::oggetto(t);
    const auto m = radice->getObject("metadati");
    if (!m) throw ErroreDati("atto senza metadati");

    Atto a;
    a.codice = testo::ripulisci(json::stringa(m, "redazione"));
    a.tipo = testo::compatta(json::stringa(m, "tipoDoc"));
    a.numero = testo::ripulisci(json::stringa(m, "numDoc"));
    a.dataAtto = json::stringa(m, "dataDoc").substr(0, 10);
    a.dataPubblicazione = json::stringa(m, "dataPubblicazione").substr(0, 10);
    a.titolo = pulisciTitolo(json::stringa(m, "titoloDoc"), a.codice);
    a.dataVigore = leggiVigore(json::stringa(m, "noteDoc"));
    a.urn = testo::ripulisci(json::stringa(m, "urn"));

    const bool codiceValido = !a.codice.empty() && a.codice.size() <= 20 &&
                              std::all_of(a.codice.begin(), a.codice.end(), [](char c) {
                                  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
                              });
    if (!codiceValido || !date::leggi(a.dataPubblicazione) || a.titolo.empty() || a.urn.empty())
        throw ErroreDati("atto con metadati incompleti: " + a.codice);

    // Collegamento permanente descritto nelle FAQ della Gazzetta Ufficiale.
    a.linkUfficiale = "https://www.gazzettaufficiale.it/eli/id/" +
                      testo::sostituisci(a.dataPubblicazione, "-", "/") + "/" + a.codice + "/sg";
    a.linkNormattiva = "https://www.normattiva.it/uri-res/N2Ls?" + a.urn;

    raccogliParti(radice->getObject("articolato"), "articolo", a.parti);
    raccogliParti(radice->getObject("annessi"), "allegato", a.parti);
    if (a.parti.empty()) throw ErroreDati("atto senza testo: " + a.codice);
    return a;
}

void FonteNormattiva::leggiEsportazione(EsitoRaccolta& esito)
{
    // Si chiedono solo i giorni con atti nuovi: l'esportazione è più piccola.
    const auto [primo, ultimo] =
        std::minmax_element(esito.mancanti.begin(), esito.mancanti.end(),
                            [](const auto& x, const auto& y) { return x.dataPubblicazione < y.dataPubblicazione; });
    const auto inizio = primo->dataPubblicazione, fine = ultimo->dataPubblicazione;
    registro::info("Normattiva: chiedo il testo di " + std::to_string(esito.mancanti.size()) + " atti nuovi");

    for(const auto& [nome, contenuto] : leggiZip(esporta(inizio, fine)))
    {
        if(!testo::minuscolo(nome).ends_with(".json"))
        {
            continue;
        }
        try
        {
            auto atto = interpreta(contenuto);
            if(!tipoAmmesso(atto.tipo))
            {
                continue;
            }
            std::erase_if(esito.mancanti, [&](const auto& m) { return m.codice == atto.codice; });
            esito.atti.push_back(std::move(atto));
        }
        catch(const std::exception& e)
        {
            // Un file illeggibile non blocca gli altri: l'atto resta tra i mancanti.
            registro::errore("Normattiva, " + nome + ": " + e.what());
        }
    }
}

void FonteNormattiva::chiediAllaRiserva(EsitoRaccolta& esito)
{
    for(const auto& m : std::vector<AttoMancante>(esito.mancanti))
    {
        try
        {
            esito.atti.push_back(riserva_->scaricaAtto(m));
            std::erase_if(esito.mancanti, [&](const auto& x) { return x.codice == m.codice; });
            registro::info(m.codice + ": testo preso dalla Gazzetta Ufficiale");
        }
        catch(const std::exception& e)
        {
            registro::avviso(m.codice + ", riserva non riuscita: " + e.what());
        }
    }
}

EsitoRaccolta FonteNormattiva::scarica(date::Giorno da, date::Giorno a)
{
    EsitoRaccolta esito;
    const auto dal = date::iso(da), al = date::iso(a);
    // L'elenco serve anche a controllare che l'esportazione sia completa.
    try
    {
        esito.mancanti = elenca(dal, al);
    }
    catch(const std::exception& e)
    {
        if(!riserva_)
        {
            throw;
        }
        registro::avviso(std::string("Normattiva non dà l'elenco, guardo l'ultima Gazzetta Ufficiale: ") + e.what());
        esito.interrotto = e.what();
        esito.mancanti = riserva_->elencoRecente();
        std::erase_if(esito.mancanti,
                      [&](const auto& m) { return m.dataPubblicazione < dal || m.dataPubblicazione > al; });
    }
    // Gli ultimi giorni si ricontrollano sempre: se non c'è nulla di nuovo basta l'elenco.
    if(memoria_)
    {
        std::erase_if(esito.mancanti, [&](const auto& m) { return memoria_->conosce(m.codice); });
    }
    if(esito.mancanti.empty())
    {
        return esito;
    }

    if(!esito.interrotto)
    {
        try
        {
            leggiEsportazione(esito);
        }
        catch(const std::exception& e)
        {
            if(!riserva_)
            {
                throw;
            }
            registro::avviso(e.what());
        }
    }
    if(riserva_ && !esito.mancanti.empty())
    {
        chiediAllaRiserva(esito);
        // Con tutti i testi in mano l'esportazione lasciata in sospeso non serve più.
        if(memoria_ && esito.mancanti.empty())
        {
            memoria_->salvaEsportazione(std::nullopt);
        }
    }
    std::sort(esito.atti.begin(), esito.atti.end(), [](const Atto& x, const Atto& y)
              { return std::tie(x.dataPubblicazione, x.codice) < std::tie(y.dataPubblicazione, y.codice); });
    return esito;
}

}  // namespace leggibot
