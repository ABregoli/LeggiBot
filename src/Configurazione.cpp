#include "Configurazione.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iterator>

#include "Errori.h"
#include "Json.h"
#include "Testo.h"

namespace leggibot {

std::string versoUtf8(const std::filesystem::path& p) {
    const auto u = p.u8string();
    return std::string(u.begin(), u.end());
}

std::filesystem::path daUtf8(const std::string& s) { return std::filesystem::path(std::u8string(s.begin(), s.end())); }

namespace {

int limitato(const json::Oggetto::Ptr& o, const std::string& chiave, int attuale, int minimo, int massimo) {
    if (!o->has(chiave)) return attuale;
    const int v = json::intero(o, chiave, minimo - 1);
    if (v < minimo || v > massimo)
        throw ErroreConfigurazione("config.json: \"" + chiave + "\" deve essere un numero tra " +
                                   std::to_string(minimo) + " e " + std::to_string(massimo));
    return v;
}

void testoSePresente(const json::Oggetto::Ptr& o, const std::string& chiave, std::string& dove) {
    const auto v = testo::ripulisci(json::stringa(o, chiave));
    if (!v.empty()) dove = v;
}

}  // namespace

Configurazione leggiConfigurazione(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw ErroreConfigurazione("non riesco ad aprire " + versoUtf8(file));
    std::string contenuto(std::istreambuf_iterator<char>(in), {});
    // Il Blocco note può aggiungere un BOM all'inizio del file.
    if (contenuto.rfind("\xEF\xBB\xBF", 0) == 0) contenuto.erase(0, 3);

    json::Oggetto::Ptr o;
    try {
        o = json::oggetto(contenuto);
    } catch (const ErroreDati&) {
        throw ErroreConfigurazione(
            "config.json non è un JSON valido. Nei percorsi usa / oppure \\\\ al posto della singola \\");
    }
    if (o->has("token") || o->has("telegram_token"))
        throw ErroreConfigurazione("togli il token da config.json: va solo nella variabile LEGGIBOT_TOKEN");

    Configurazione c;
    testoSePresente(o, "canale", c.canale);
    if (const auto t = o->getArray("temi")) {
        c.temi.clear();
        for (std::size_t i = 0; i < t->size(); ++i) {
            auto v = testo::minuscolo(testo::ripulisci(t->getElement<std::string>(static_cast<unsigned>(i))));
            if (!v.empty() && std::find(c.temi.begin(), c.temi.end(), v) == c.temi.end()) c.temi.push_back(v);
        }
    }
    // "altro" serve sempre: è il tema di riserva.
    if (std::find(c.temi.begin(), c.temi.end(), "altro") == c.temi.end()) c.temi.push_back("altro");

    if (const auto m = o->getObject("modello")) {
        testoSePresente(m, "url", c.urlModello);
        testoSePresente(m, "nome", c.modello);
        c.caratteriPerBlocco = limitato(m, "caratteri_per_blocco", c.caratteriPerBlocco, 2000, 200000);
        c.attesaModelloSecondi = limitato(m, "attesa_secondi", c.attesaModelloSecondi, 30, 7200);
    }
    while (!c.urlModello.empty() && c.urlModello.back() == '/') c.urlModello.pop_back();

    if (const auto g = o->getObject("giorni")) {
        c.giorniPrimoAvvio = limitato(g, "primo_avvio", c.giorniPrimoAvvio, 1, 365);
        c.giorniRicontrollo = limitato(g, "ricontrollo", c.giorniRicontrollo, 0, 60);
    }
    c.sogliaRiepilogo = limitato(o, "soglia_riepilogo", c.sogliaRiepilogo, 1, 1000);

    if (const auto t = o->getObject("tentativi")) {
        c.tentativiRete = limitato(t, "rete", c.tentativiRete, 1, 10);
        c.tentativiSintesi = limitato(t, "sintesi", c.tentativiSintesi, 1, 50);
    }

    std::string db = "dati/leggibot.db", log = "log/leggibot.log";
    if (const auto p = o->getObject("percorsi")) {
        testoSePresente(p, "database", db);
        testoSePresente(p, "log", log);
    }
    const auto base = std::filesystem::absolute(file).parent_path();
    c.database = base / daUtf8(db);
    c.log = base / daUtf8(log);
    return c;
}

std::string leggiToken() {
#ifdef _WIN32
    char* v = nullptr;
    std::size_t n = 0;
    std::string r;
    if (_dupenv_s(&v, &n, "LEGGIBOT_TOKEN") == 0 && v) r = v;
    std::free(v);
#else
    const char* v = std::getenv("LEGGIBOT_TOKEN");
    std::string r = v ? v : "";
#endif
    return testo::ripulisci(r);
}

bool tokenValido(const std::string& t) {
    const auto due = t.find(':');
    if (due == std::string::npos || due == 0 || t.size() - due - 1 < 20) return false;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const char c = t[i];
        const bool cifra = c >= '0' && c <= '9';
        const bool lettera = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
        if (i < due ? !cifra : (i > due && !cifra && !lettera)) return false;
    }
    return true;
}

}  // namespace leggibot
