#include "Configurazione.h"

#include <Poco/URI.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iterator>

#include "Errori.h"
#include "FonteGazzetta.h"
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

bool suQuestoPc(const std::string& host) {
    return host == "localhost" || host == "::1" || host.rfind("127.", 0) == 0;
}

}  // namespace

std::string indirizzoCanale(std::string c) {
    c = testo::ripulisci(c);
    // Telegram Web mette l'id dopo "#".
    if (testo::contiene(c, "web.telegram.org/") && testo::contiene(c, "#")) c.erase(0, c.find('#') + 1);
    for (const char* inizio : {"https://", "http://", "t.me/", "telegram.me/"})
        if (testo::minuscolo(c).rfind(inizio, 0) == 0) c.erase(0, std::string(inizio).size());
    if (c.rfind('+', 0) == 0 || c.rfind("joinchat/", 0) == 0)
        throw ErroreConfigurazione("un link d'invito non basta: per un canale privato serve l'id, che comincia con -100");
    // Link a un messaggio di un canale privato: t.me/c/1234567890/5
    const bool privato = c.rfind("c/", 0) == 0;
    if (privato) c.erase(0, 2);
    if (const auto fine = c.find_first_of("/?"); fine != std::string::npos) c.erase(fine);
    if (privato) return "-100" + c;
    const bool numero = !c.empty() && c.find_first_not_of("-0123456789") == std::string::npos;
    return c.empty() || numero || c.front() == '@' ? c : "@" + c;
}

std::string indirizzoCluster(std::string url) {
    url = testo::ripulisci(url);
    const auto togliBarre = [&] {
        while (!url.empty() && url.back() == '/') url.pop_back();
    };
    togliBarre();
    if (url.size() > 3 && url.compare(url.size() - 3, 3, "/v1") == 0) url.erase(url.size() - 3);
    togliBarre();
    try {
        const Poco::URI u(url);
        // Niente credenziali o parametri: la chiave va solo nella variabile d'ambiente.
        if ((u.getScheme() == "http" || u.getScheme() == "https") && !u.getHost().empty() && u.getUserInfo().empty() &&
            u.getRawQuery().empty() && u.getFragment().empty())
            return url;
    } catch (const std::exception&) {
    }
    throw ErroreConfigurazione("l'indirizzo di clusterAI deve essere come http://127.0.0.1:8080");
}

bool viaggiaInChiaro(const std::string& url) {
    const Poco::URI u(url);
    return u.getScheme() == "http" && !suQuestoPc(u.getHost());
}

bool stessaPorta(const Configurazione& c) {
    try {
        const Poco::URI cluster(c.urlCluster), locale(c.urlModello);
        return suQuestoPc(cluster.getHost()) && cluster.getPort() == locale.getPort();
    } catch (const std::exception&) {
        return false;  // "url" scritto male in config.json: l'errore esce avviando llama-server
    }
}

Configurazione leggiConfigurazione(const std::filesystem::path& file) {
    const auto o = apri(file);
    if (o->has("token") || o->has("telegram_token"))
        throw ErroreConfigurazione("togli il token da config.json: va solo nella variabile LEGGIBOT_TOKEN");

    Configurazione c;
    testoSePresente(o, "canale", c.canale);
    try {
        c.canale = indirizzoCanale(c.canale);
    } catch (const ErroreConfigurazione&) {
        // Resta com'è: lo segnalano la verifica e la pagina Impostazioni, che deve potersi aprire.
    }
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
        if (motore != "locale" && motore != "clusterai")
            throw ErroreConfigurazione("config.json: \"motore\" può essere \"locale\" o \"clusterai\"");
        c.usaCluster = motore == "clusterai";
        if (const auto r = m->getObject("clusterai")) {
            if (r->has("chiave") || r->has("api_key") || r->has("token"))
                throw ErroreConfigurazione("togli la chiave di clusterAI da config.json: va solo nella variabile LEGGIBOT_CHIAVE_IA");
            testoSePresente(r, "url", c.urlCluster);
            testoSePresente(r, "nome", c.modelloCluster);
        }
    }
    c.urlCluster = indirizzoCluster(c.urlCluster);
    while (!c.urlModello.empty() && c.urlModello.back() == '/') c.urlModello.pop_back();

    if (const auto g = o->getObject("gazzetta")) {
        const auto leggi = [&](const char* campo) {
            std::vector<std::string> r;
            const auto l = g->getArray(campo);
            for (std::size_t i = 0; l && i < l->size(); ++i) {
                const auto s = l->getElement<std::string>(static_cast<unsigned>(i));
                const auto& note = serieGazzetta();
                if (std::none_of(note.begin(), note.end(), [&](const auto& x) { return s == x.sigla; }))
                    throw ErroreConfigurazione("config.json: serie della Gazzetta sconosciuta: " + s);
                if (std::find(r.begin(), r.end(), s) == r.end()) r.push_back(s);
            }
            return r;
        };
        c.serieGazzetta = leggi("serie");
        // Si può inviare solo ciò che si legge.
        for (const auto& s : leggi("telegram"))
            if (std::find(c.serieGazzetta.begin(), c.serieGazzetta.end(), s) != c.serieGazzetta.end())
                c.gazzettaSuTelegram.push_back(s);
    }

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

namespace {

// Prima si scrive accanto e poi si sostituisce: un'interruzione non lascia un file a metà.
void scrivi(const std::filesystem::path& file, const json::Oggetto::Ptr& o) {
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

}  // namespace

void salvaSerieGazzetta(const std::filesystem::path& file, const std::vector<std::string>& serie,
                         const std::vector<std::string>& telegram) {
    json::Oggetto::Ptr o = apri(file);
    auto g = o->getObject("gazzetta");
    if (!g) g = new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER);
    const auto lista = [](const std::vector<std::string>& v) {
        json::Lista::Ptr l = new json::Lista;
        for (const auto& s : v) l->add(s);
        return l;
    };
    g->set("serie", lista(serie));
    g->set("telegram", lista(telegram));
    o->set("gazzetta", g);
    scrivi(file, o);
}

void salvaImpostazioni(const std::filesystem::path& file, const Impostazioni& i) {
    json::Oggetto::Ptr o = std::filesystem::exists(file)
                               ? apri(file)
                               : json::Oggetto::Ptr(new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER));
    auto m = o->getObject("modello");
    if (!m) m = new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER);
    m->set("motore", i.usaCluster ? "clusterai" : "locale");
    auto r = m->getObject("clusterai");
    if (!r) r = new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER);
    r->set("url", i.urlCluster);
    r->set("nome", i.modelloCluster);
    m->set("clusterai", r);
    m->set("server", i.programmaServer);
    m->set("file", i.fileModello);
    m->set("contesto", i.contestoServer);
    m->set("attesa_secondi", i.attesaModelloSecondi);
    o->set("canale", i.canale);
    o->set("modello", m);
    scrivi(file, o);
}

}  // namespace leggibot
