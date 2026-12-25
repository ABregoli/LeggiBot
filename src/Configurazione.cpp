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

json::Oggetto::Ptr apri(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw ErroreConfigurazione("non riesco ad aprire " + versoUtf8(file));
    std::string contenuto(std::istreambuf_iterator<char>(in), {});
    // Il Blocco note può aggiungere un BOM all'inizio del file.
    if (contenuto.rfind("\xEF\xBB\xBF", 0) == 0) contenuto.erase(0, 3);
    try {
        // Conserva l'ordine dei campi, per non rimescolare il file quando lo si riscrive.
        Poco::JSON::Parser p(new Poco::JSON::ParseHandler(true));
        return p.parse(contenuto).extract<json::Oggetto::Ptr>();
    } catch (const std::exception&) {
        throw ErroreConfigurazione(
            "config.json non è un JSON valido. Nei percorsi usa / oppure \\\\ al posto della singola \\");
    }
}

}  // namespace

Configurazione leggiConfigurazione(const std::filesystem::path& file) {
    const auto o = apri(file);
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
    if (const auto m = o->getObject("modello")) {
        std::string motore = "locale";
        testoSePresente(m, "motore", motore);
        if (motore != "locale" && motore != "remoto")
            throw ErroreConfigurazione("config.json: \"motore\" può essere \"locale\" o \"remoto\"");
        c.iaRemota = motore == "remoto";
        if (const auto r = m->getObject("remoto")) {
            if (r->has("chiave") || r->has("api_key") || r->has("token"))
                throw ErroreConfigurazione("togli la chiave dell'IA da config.json: va solo in una variabile d'ambiente");
            testoSePresente(r, "url", c.urlRemoto);
            testoSePresente(r, "nome", c.modelloRemoto);
        }
    }
    while (!c.urlRemoto.empty() && c.urlRemoto.back() == '/') c.urlRemoto.pop_back();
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

    if (const auto m = o->getObject("modello")) {
        std::string server, modello;
        testoSePresente(m, "server", server);
        testoSePresente(m, "file", modello);
        if (!server.empty()) c.programmaServer = (base / daUtf8(server)).lexically_normal();
        if (!modello.empty()) c.fileModello = (base / daUtf8(modello)).lexically_normal();
        c.contestoServer = limitato(m, "contesto", c.contestoServer, 4096, 1048576);
    }
    return c;
}

void salvaImpostazioni(const std::filesystem::path& file, const Impostazioni& i) {
    json::Oggetto::Ptr o = std::filesystem::exists(file)
                               ? apri(file)
                               : json::Oggetto::Ptr(new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER));
    auto m = o->getObject("modello");
    if (!m) m = new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER);
    m->set("motore", i.iaRemota ? "remoto" : "locale");
    auto r = m->getObject("remoto");
    if (!r) r = new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER);
    r->set("url", i.urlRemoto);
    r->set("nome", i.modelloRemoto);
    m->set("remoto", r);
    m->set("server", i.programmaServer);
    m->set("file", i.fileModello);
    m->set("contesto", i.contestoServer);
    m->set("attesa_secondi", i.attesaModelloSecondi);
    o->set("canale", i.canale);
    o->set("modello", m);

    // Prima si scrive accanto e poi si sostituisce: un'interruzione non lascia un file a metà.
    auto provvisorio = file;
    provvisorio += ".tmp";
    {
        std::ofstream out(provvisorio, std::ios::binary | std::ios::trunc);
        o->stringify(out, 2);
        out << "\n";
        if (!out.flush()) throw ErroreConfigurazione("non riesco a scrivere " + versoUtf8(file));
    }
    std::filesystem::rename(provvisorio, file);
}

}  // namespace leggibot
