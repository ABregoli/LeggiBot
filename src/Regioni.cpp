#include "Regioni.h"

#include <algorithm>
#include <sstream>
#include <unordered_map>

#include "Testo.h"

namespace leggibot::regioni {

namespace {

bool haParola(const std::string& t, const std::string& parola) {
    return testo::contiene(" " + t + " ", " " + parola + " ");
}

// Nomi normalizzati, comprese le forme che la Gazzetta usa al posto del nome ufficiale.
const std::vector<std::pair<std::string, std::string>>& nomi() {
    static const auto n = [] {
        std::vector<std::pair<std::string, std::string>> r;
        for (const auto& x : elenco()) r.emplace_back(normalizza(x), x);
        r.emplace_back("SICILIANA", "Sicilia");
        r.emplace_back("PROVINCIA AUTONOMA DI TRENTO", "Trentino-Alto Adige");
        r.emplace_back("PROVINCIA AUTONOMA DI BOLZANO", "Trentino-Alto Adige");
        return r;
    }();
    return n;
}

void aggiungi(std::vector<std::string>& v, const std::string& r) {
    if (std::find(v.begin(), v.end(), r) == v.end()) v.push_back(r);
}

std::string regioneDelComune(const std::string& nome) {
    static const auto mappa = [] {
        std::unordered_map<std::string, std::string> m;
        for (const auto& [regione, lista] : comuni()) {
            std::istringstream s(lista);
            for (std::string c; std::getline(s, c, '|');) m.emplace(c, regione);
        }
        return m;
    }();
    const auto p = mappa.find(nome);
    return p == mappa.end() ? std::string() : p->second;
}

// Il comune deve chiudere il nome dell'ente ("UNIVERSITA' DI FERRARA"): così non si scambia
// per una sede una parola qualunque.
std::string dallaSede(const std::string& ente) {
    if (const auto t = ente.rfind(" - "); t != std::string::npos)
        if (auto r = regioneDelComune(normalizza(ente.substr(t + 3))); !r.empty()) return r;
    const auto n = normalizza(ente);
    for (const char* legame : {" DI ", " DELL "}) {
        for (auto i = n.find(legame); i != std::string::npos; i = n.find(legame, i + 1)) {
            const auto resto = n.substr(i + std::string(legame).size());
            if (auto r = regioneDelComune(resto); !r.empty()) return r;
            // "DI MODENA E REGGIO EMILIA": due comuni della stessa regione.
            if (const auto e = resto.find(" E "); e != std::string::npos) {
                const auto primo = regioneDelComune(resto.substr(0, e));
                if (!primo.empty() && primo == regioneDelComune(resto.substr(e + 3))) return primo;
            }
        }
    }
    return {};
}

}  // namespace

const std::vector<std::string>& elenco() {
    static const std::vector<std::string> r{
        "Abruzzo", "Basilicata", "Calabria", "Campania", "Emilia-Romagna", "Friuli-Venezia Giulia", "Lazio",
        "Liguria", "Lombardia", "Marche", "Molise", "Piemonte", "Puglia", "Sardegna", "Sicilia", "Toscana",
        "Trentino-Alto Adige", "Umbria", "Valle d'Aosta", "Veneto"};
    return r;
}

std::string normalizza(const std::string& t) {
    std::string r;
    const auto metti = [&](char c) {
        if (c != ' ' || (!r.empty() && r.back() != ' ')) r += c;
    };
    for (std::size_t i = 0; i < t.size(); ++i) {
        const auto c = static_cast<unsigned char>(t[i]);
        if (c >= 'a' && c <= 'z') metti(static_cast<char>(c - 32));
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) metti(static_cast<char>(c));
        else if (c == 0xC3 && i + 1 < t.size()) {
            // Lettere accentate in UTF-8: la seconda metà distingue la lettera, minuscola e maiuscola.
            const auto d = static_cast<unsigned char>(t[++i]) & 0x1F;
            metti(d <= 5 ? 'A' : d == 7 ? 'C' : d >= 8 && d <= 11 ? 'E' : d >= 12 && d <= 15 ? 'I'
                  : d >= 18 && d <= 22 ? 'O' : d >= 25 && d <= 28 ? 'U' : ' ');
        } else if (c < 0x80 || c >= 0xC0) metti(' ');
    }
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r;
}

Esito riconosci(const std::string& ente, const std::string& oggetto) {
    Esito e;
    const auto n = normalizza(ente);
    const bool regionale = haParola(n, "REGIONE") || haParola(n, "REGIONALE");
    for (const auto& [nome, regione] : nomi())
        if (haParola(n, nome) && (regionale || nome.rfind("PROVINCIA", 0) == 0)) aggiungi(e.regioni, regione);
    if (!e.regioni.empty()) {
        e.origine = Origine::Ente;
        return e;
    }
    if (const auto r = dallaSede(ente); !r.empty()) return {{r}, Origine::Sede};

    const auto o = " " + normalizza(oggetto) + " ";
    for (const auto& [nome, regione] : nomi()) {
        for (auto i = o.find(" " + nome + " "); i != std::string::npos; i = o.find(" " + nome + " ", i + 1)) {
            // Il nome da solo può essere altro ("Marche", "Lazio" in una denominazione): serve "regione" poco prima.
            const auto prima = o.substr(i > 90 ? i - 90 : 0, std::min<std::size_t>(i, 90) + 1);
            const auto una = prima.rfind(" REGIONE "), tante = prima.rfind(" REGIONI ");
            const bool vicina = una != std::string::npos && prima.size() - una <= 32;
            if (vicina || tante != std::string::npos || nome.rfind("PROVINCIA", 0) == 0) aggiungi(e.regioni, regione);
        }
    }
    if (!e.regioni.empty()) e.origine = Origine::Oggetto;
    return e;
}

}  // namespace leggibot::regioni
