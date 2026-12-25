#include "FonteNormattiva.h"

#include <algorithm>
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

// "Entrata in vigore del provvedimento: 29/12/2026" -> "2026-12-29"
std::optional<std::string> leggiVigore(const std::string& nota) {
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

std::string pulisciTitolo(std::string t, const std::string& codice) {
    t = testo::compatta(testo::sostituisci(std::move(t), "(" + codice + ")", ""));
    return t;
}

}  // namespace

FonteNormattiva::FonteNormattiva(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa,
                                 std::chrono::seconds attesaEsportazione, std::string indirizzo)
    : http_(http),
      tentativi_(tentativi),
      pausa_(std::move(pausa)),
      attesaEsportazione_(attesaEsportazione),
      indirizzo_(std::move(indirizzo)) {}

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

std::string FonteNormattiva::esporta(const std::string& da, const std::string& a) {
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

    const std::chrono::seconds passo(5);
    for (std::chrono::seconds trascorso(0);; trascorso += passo) {
        const auto stato = chiama("GET", "/ricerca-asincrona/check-status/" + gettone);
        if (stato.stato == 303) break;
        if (stato.stato != 200 && stato.stato != 202)
            throw ErroreTemporaneo("Normattiva, stato esportazione: risposta HTTP " + std::to_string(stato.stato));
        const int s = json::intero(json::oggetto(stato.corpo), "stato", -1);
        if (s == 3) break;
        if (s == 4 || s == 5) throw ErroreTemporaneo("Normattiva non è riuscita a preparare l'esportazione");
        if (trascorso >= attesaEsportazione_) throw ErroreTemporaneo("Normattiva: esportazione non pronta in tempo");
        pausa_(passo);
    }

    auto file = chiama("GET", "/collections/download/collection-asincrona/" + gettone);
    if (file.stato != 200)
        throw ErroreTemporaneo("Normattiva, scaricamento: risposta HTTP " + std::to_string(file.stato));
    return std::move(file.corpo);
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

EsitoRaccolta FonteNormattiva::scarica(date::Giorno da, date::Giorno a) {
    EsitoRaccolta esito;
    const auto dal = date::iso(da), al = date::iso(a);
    // L'elenco serve anche a controllare che l'esportazione sia completa.
    esito.mancanti = elenca(dal, al);
    if (esito.mancanti.empty()) return esito;

    for (const auto& [nome, contenuto] : leggiZip(esporta(dal, al))) {
        if (!testo::minuscolo(nome).ends_with(".json")) continue;
        try {
            auto atto = interpreta(contenuto);
            if (!tipoAmmesso(atto.tipo)) continue;
            std::erase_if(esito.mancanti, [&](const auto& m) { return m.codice == atto.codice; });
            esito.atti.push_back(std::move(atto));
        } catch (const std::exception& e) {
            // Un file illeggibile non blocca gli altri: l'atto resta tra i mancanti.
            registro::errore("Normattiva, " + nome + ": " + e.what());
        }
    }
    std::sort(esito.atti.begin(), esito.atti.end(), [](const Atto& x, const Atto& y) {
        return std::tie(x.dataPubblicazione, x.codice) < std::tie(y.dataPubblicazione, y.codice);
    });
    return esito;
}

}  // namespace leggibot
