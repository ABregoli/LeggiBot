#include "FonteGazzetta.h"

#include <Poco/AutoPtr.h>
#include <Poco/DOM/DOMParser.h>
#include <Poco/DOM/Document.h>
#include <Poco/DOM/Element.h>
#include <Poco/DOM/NodeList.h>
#include <Poco/SAX/XMLReader.h>

#include <algorithm>
#include <cstdlib>

#include "Date.h"
#include "Errori.h"
#include "Testo.h"

namespace leggibot {

namespace {

std::string figlio(const Poco::XML::Element* e, const std::string& nome) {
    Poco::AutoPtr<Poco::XML::NodeList> l = e->childNodes();
    for (unsigned long i = 0; i < l->length(); ++i)
        if (l->item(i)->nodeName() == nome) {
            // Alcuni titoli hanno "&" codificata due volte.
            return testo::sostituisci(testo::compatta(l->item(i)->innerText()), "&amp;", "&");
        }
    return {};
}

// Dal link del numero, es. http://www.gazzettaufficiale.it/eli/gu/2026/12/24/299/SG/html
void leggiNumero(const std::string& link, NumeroGazzetta& n) {
    const std::string chiave = "/eli/gu/";
    const auto p = link.find(chiave);
    if (p != std::string::npos) {
        const auto t = link.substr(p + chiave.size());
        if (t.size() > 11 && t[4] == '/' && t[7] == '/' && t[10] == '/') {
            n.data = t.substr(0, 4) + "-" + t.substr(5, 2) + "-" + t.substr(8, 2);
            n.numero = std::atoi(t.c_str() + 11);
        }
    }
    if (!date::leggi(n.data) || n.numero <= 0) throw ErroreDati("Gazzetta Ufficiale: numero non riconosciuto");
}

// "LEGGE REGIONALE 11 giugno 2026, n. 13" -> "LEGGE REGIONALE"
std::string leggiTipo(std::string t) {
    // Corte Costituzionale: "n. 218 SENTENZA 4 novembre - ..."
    if (t.rfind("n. ", 0) == 0) {
        const auto s = t.find(' ', 3);
        t = s == std::string::npos ? "" : t.substr(s + 1);
    }
    const std::string promovimento = "ORDINANZA (Atto di promovimento)";
    if (t.rfind(promovimento, 0) == 0) return "ATTO DI PROMOVIMENTO";
    std::string r;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const bool inizio = i == 0 || t[i - 1] == ' ';
        if (inizio && ((t[i] >= '0' && t[i] <= '9') || t[i] == '(')) break;
        r += t[i];
    }
    return testo::ripulisci(r);
}

// In queste serie il titolo dice solo chi pubblica: il tipo si riconosce dalle prime parole dell'oggetto.
std::string tipoDaOggetto(const std::string& oggetto) {
    static const std::vector<std::pair<const char*, const char*>> noti{
        {"BANDO DI GARA", "BANDO DI GARA"},
        {"ASTA PUBBLICA", "ASTA PUBBLICA"},
        {"AVVISO DI AGGIUDICAZIONE", "AVVISO DI AGGIUDICAZIONE"},
        {"AVVISO DI CESSIONE", "AVVISO DI CESSIONE"},
        {"AVVISO DI RETTIFICA", "AVVISO DI RETTIFICA"},
        {"CONVOCAZIONE DI ASSEMBLEA", "CONVOCAZIONE DI ASSEMBLEA"},
        {"NOMINA CURATORE EREDITA", "EREDITA' GIACENTE"},
        {"CHIUSURA EREDITA", "EREDITA' GIACENTE"},
        {"EREDITA GIACENTE", "EREDITA' GIACENTE"},
        {"NOTIFICA PER PUBBLICI PROCLAMI", "NOTIFICA PER PUBBLICI PROCLAMI"},
        {"MODIFICA MINORE DI UN AUTORIZZAZIONE", "MODIFICA DI AUTORIZZAZIONE"},
        {"MODIFICA SECONDARIA DI UN AUTORIZZAZIONE", "MODIFICA DI AUTORIZZAZIONE"},
        {"AMMORTAMENTO", "AMMORTAMENTO"},
        {"RICONOSCIMENTO DI PROPRIETA", "RICONOSCIMENTO DI PROPRIETA'"},
    };
    const auto o = regioni::normalizza(oggetto);
    for (const auto& [inizio, tipo] : noti)
        if (o.rfind(inizio, 0) == 0) return tipo;
    return {};
}

}  // namespace

const std::vector<SerieGazzetta>& serieGazzetta() {
    static const std::vector<SerieGazzetta> s{
        {"SG", "Serie Generale", "Generale", "#SerieGenerale"},
        {"S1", "Corte Costituzionale", "Corte Cost.", "#CorteCostituzionale"},
        {"S2", "Unione Europea", "Unione Europea", "#UnioneEuropea"},
        {"S3", "Regioni", "Regioni", "#Regioni"},
        {"S4", "Concorsi ed Esami", "Concorsi", "#Concorsi"},
        {"S5", "Contratti Pubblici", "Contratti", "#ContrattiPubblici"},
        {"P2", "Foglio delle inserzioni", "Inserzioni", "#Inserzioni"},
    };
    return s;
}

std::string nomeSerie(const std::string& sigla) {
    for (const auto& s : serieGazzetta())
        if (sigla == s.sigla) return s.nome;
    return sigla;
}

FonteGazzetta::FonteGazzetta(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa)
    : http_(http), tentativi_(tentativi), pausa_(std::move(pausa)) {}

NumeroGazzetta FonteGazzetta::scarica(const std::string& serie) {
    RichiestaHttp r;
    r.url = INDIRIZZO + serie;
    const auto p = eseguiConTentativi(http_, r, tentativi_, pausa_);
    if (p.stato != 200) throw ErroreDati("Gazzetta Ufficiale: risposta HTTP " + std::to_string(p.stato));
    return interpreta(serie, p.corpo);
}

NumeroGazzetta FonteGazzetta::interpreta(const std::string& serie, const std::string& xml) {
    NumeroGazzetta n;
    n.serie = serie;
    try {
        Poco::XML::DOMParser parser;
        // Il documento non deve poter far leggere altri file o indirizzi.
        parser.setFeature(Poco::XML::XMLReader::FEATURE_EXTERNAL_GENERAL_ENTITIES, false);
        parser.setFeature(Poco::XML::XMLReader::FEATURE_EXTERNAL_PARAMETER_ENTITIES, false);
        Poco::AutoPtr<Poco::XML::Document> d = parser.parseString(xml);
        const auto* canale = d->documentElement()->getChildElement("channel");
        if (!canale) throw ErroreDati("Gazzetta Ufficiale: sommario senza contenuto");
        leggiNumero(figlio(canale, "link"), n);

        Poco::AutoPtr<Poco::XML::NodeList> atti = canale->getElementsByTagName("item");
        for (unsigned long i = 0; i < atti->length(); ++i) {
            const auto* e = static_cast<const Poco::XML::Element*>(atti->item(i));
            VoceGazzetta v;
            v.serie = serie;
            v.data = n.data;
            v.numero = n.numero;
            v.estremi = figlio(e, "title");
            v.oggetto = figlio(e, "content:encoded");
            v.link = testo::sostituisci(figlio(e, "link"), "http://", "https://");
            // Il codice redazionale chiude l'oggetto, tra parentesi: è l'identificativo dell'atto.
            const auto aperta = v.oggetto.rfind('(');
            if (aperta == std::string::npos || v.oggetto.back() != ')') continue;
            v.codice = v.oggetto.substr(aperta + 1, v.oggetto.size() - aperta - 2);
            if (v.codice.empty() || v.codice.find(' ') != std::string::npos) continue;
            v.oggetto = testo::ripulisci(v.oggetto.substr(0, aperta));
            // Si aprono solo pagine della Gazzetta.
            if (v.link.rfind("https://www.gazzettaufficiale.it/", 0) != 0) v.link.clear();

            if (serie == "S5" || serie == "P2") {
                v.ente = v.estremi;  // qui il titolo è solo chi pubblica
                v.tipo = tipoDaOggetto(v.oggetto);
            } else {
                // "ENTE - TIPO data, n. X": il trattino giusto è l'ultimo, ma prima della data
                // ("SENTENZA 4 novembre - 17 dicembre" non ha un ente).
                const auto t = serie == "S1" || serie == "S2" ? std::string::npos : v.estremi.rfind(" - ");
                if (t != std::string::npos) v.ente = v.estremi.substr(0, t);
                v.tipo = leggiTipo(t == std::string::npos ? v.estremi : v.estremi.substr(t + 3));
            }
            v.regione = regioni::riconosci(v.ente, v.oggetto);
            n.voci.push_back(std::move(v));
        }
        if (atti->length() > 0 && n.voci.empty()) throw ErroreDati("Gazzetta Ufficiale: formato del sommario cambiato");
    } catch (const Poco::Exception& e) {
        throw ErroreDati("Gazzetta Ufficiale: sommario non leggibile, " + e.displayText());
    }
    return n;
}

}  // namespace leggibot
