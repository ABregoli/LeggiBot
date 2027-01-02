#include "Archivio.h"

#include <fstream>
#include <algorithm>
#include <sqlite3.h>

#include <stdexcept>

#include "Configurazione.h"
#include "Json.h"

namespace leggibot {

namespace {

[[noreturn]] void fallisci(sqlite3* db) { throw std::runtime_error(std::string("database: ") + sqlite3_errmsg(db)); }

// Istruzione SQL preparata: i valori passano sempre come parametri.
class Comando {
public:
    Comando(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db, sql, -1, &s_, nullptr) != SQLITE_OK) fallisci(db);
    }
    ~Comando() { sqlite3_finalize(s_); }
    Comando(const Comando&) = delete;
    Comando& operator=(const Comando&) = delete;

    Comando& con(const std::string& v) {
        controlla(sqlite3_bind_text(s_, ++n_, v.data(), static_cast<int>(v.size()), SQLITE_TRANSIENT));
        return *this;
    }
    Comando& con(const char* v) { return con(std::string(v)); }
    Comando& con(long long v) {
        controlla(sqlite3_bind_int64(s_, ++n_, v));
        return *this;
    }
    Comando& con(const std::optional<std::string>& v) {
        if (v) return con(*v);
        controlla(sqlite3_bind_null(s_, ++n_));
        return *this;
    }

    bool riga() {
        const int r = sqlite3_step(s_);
        if (r == SQLITE_ROW) return true;
        if (r != SQLITE_DONE) fallisci(db_);
        return false;
    }
    void esegui() {
        while (riga()) {
        }
    }

    std::string testo(int c) const {
        const auto* p = sqlite3_column_text(s_, c);
        return p ? std::string(reinterpret_cast<const char*>(p), static_cast<std::size_t>(sqlite3_column_bytes(s_, c)))
                 : std::string();
    }
    std::optional<std::string> testoOpz(int c) const {
        if (sqlite3_column_type(s_, c) == SQLITE_NULL) return std::nullopt;
        return testo(c);
    }
    long long intero(int c) const { return sqlite3_column_int64(s_, c); }

private:
    void controlla(int r) {
        if (r != SQLITE_OK) fallisci(db_);
    }
    sqlite3* db_;
    sqlite3_stmt* s_ = nullptr;
    int n_ = 0;
};

// Annulla tutto se non si arriva a conferma().
class Transazione {
public:
    explicit Transazione(sqlite3* db) : db_(db) { Comando(db_, "BEGIN IMMEDIATE").esegui(); }
    ~Transazione() {
        if (!fatta_) sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
    }
    void conferma() {
        Comando(db_, "COMMIT").esegui();
        fatta_ = true;
    }

private:
    sqlite3* db_;
    bool fatta_ = false;
};

std::string inLista(const std::vector<std::string>& v) {
    json::Lista l;
    for (const auto& x : v) l.add(x);
    std::ostringstream s;
    l.stringify(s);
    return s.str();
}

std::vector<std::string> daLista(const std::string& t) {
    std::vector<std::string> r;
    if (t.empty()) return r;
    Poco::JSON::Parser p;
    const auto l = p.parse(t).extract<json::Lista::Ptr>();
    for (std::size_t i = 0; i < l->size(); ++i) r.push_back(l->getElement<std::string>(static_cast<unsigned>(i)));
    return r;
}

const char* nomeFase(Fase f) {
    switch (f) {
        case Fase::Sintesi: return "sintesi";
        case Fase::Invio: return "invio";
        default: return "";
    }
}

/**
 * @brief Condizione SQL che riconosce gli atti abbandonati dopo troppi rifiuti di Telegram.
 * @return Espressione sulla tabella "atto".
 */
const std::string& abbandonato()
{
    static const std::string c =
        "(stato='errore' AND fase_errore='invio' AND tentativi>=" + std::to_string(TENTATIVI_INVIO) + ")";
    return c;
}

/**
 * @brief Legge una colonna di codici.
 * @param c Comando pronto da eseguire.
 * @return Codici, nell'ordine del comando.
 */
std::vector<std::string> leggiCodici(Comando& c)
{
    std::vector<std::string> r;
    while(c.riga())
    {
        r.push_back(c.testo(0));
    }
    return r;
}

}  // namespace

const char* nomeStato(Stato s) {
    switch (s) {
        case Stato::Scaricato: return "scaricato";
        case Stato::Riassunto: return "riassunto";
        case Stato::Inviato: return "inviato";
        default: return "errore";
    }
}

Archivio::Archivio(const std::filesystem::path& file) {
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
    if (sqlite3_open(versoUtf8(file).c_str(), &db_) != SQLITE_OK) {
        const std::string m = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("database: " + m);
    }
    try {
        sqlite3_busy_timeout(db_, 5000);
        esegui("PRAGMA foreign_keys = ON");
        creaSchema();
        aggiungiTabelleGazzetta(file);
        aggiungiCodaGazzetta();
        aggiungiFonte();
    } catch (...) {
        sqlite3_close(db_);
        throw;
    }
}

Archivio::~Archivio() { sqlite3_close(db_); }

void Archivio::esegui(const char* sql) const {
    if (sqlite3_exec(db_, sql, nullptr, nullptr, nullptr) != SQLITE_OK) fallisci(db_);
}

void Archivio::creaSchema() {
    Comando v(db_, "PRAGMA user_version");
    v.riga();
    const auto versione = v.intero(0);
    v.esegui();
    if (versione >= 1 && versione <= 4) return;
    if (versione > 4) throw std::runtime_error("database creato da una versione più recente di LeggiBot");

    Transazione t(db_);
    esegui(R"sql(
        CREATE TABLE atto (
            codice             TEXT PRIMARY KEY,
            tipo               TEXT NOT NULL,
            numero             TEXT NOT NULL,
            data_atto          TEXT NOT NULL,
            titolo             TEXT NOT NULL,
            data_pubblicazione TEXT NOT NULL,
            data_vigore        TEXT,
            urn                TEXT NOT NULL UNIQUE,
            link_ufficiale     TEXT NOT NULL,
            link_normattiva    TEXT NOT NULL,
            stato              TEXT NOT NULL DEFAULT 'scaricato'
                               CHECK (stato IN ('scaricato','riassunto','inviato','errore')),
            fase_errore        TEXT NOT NULL DEFAULT '' CHECK (fase_errore IN ('','sintesi','invio')),
            tentativi          INTEGER NOT NULL DEFAULT 0,
            ultimo_errore      TEXT NOT NULL DEFAULT '',
            scaricato_il       TEXT NOT NULL,
            aggiornato_il      TEXT NOT NULL
        );
        CREATE INDEX atto_per_data  ON atto (data_pubblicazione, codice);
        CREATE INDEX atto_per_stato ON atto (stato);

        CREATE TABLE parte_atto (
            id          INTEGER PRIMARY KEY,
            codice_atto TEXT NOT NULL REFERENCES atto (codice) ON DELETE CASCADE,
            ordine      INTEGER NOT NULL,
            genere      TEXT NOT NULL,
            etichetta   TEXT NOT NULL,
            rubrica     TEXT NOT NULL,
            testo       TEXT NOT NULL,
            UNIQUE (codice_atto, ordine)
        );

        -- Riassunti parziali degli atti lunghi, riconosciuti dall'impronta del testo.
        CREATE TABLE blocco_sintesi (
            codice_atto TEXT NOT NULL REFERENCES atto (codice) ON DELETE CASCADE,
            impronta    TEXT NOT NULL,
            testo       TEXT NOT NULL,
            PRIMARY KEY (codice_atto, impronta)
        );

        CREATE TABLE sintesi (
            codice_atto        TEXT PRIMARY KEY REFERENCES atto (codice) ON DELETE CASCADE,
            cosa_cambia        TEXT NOT NULL,
            per_chi            TEXT NOT NULL,
            da_quando          TEXT NOT NULL,
            tema               TEXT NOT NULL,
            atti_modificati    TEXT NOT NULL,
            da_verificare      INTEGER NOT NULL,
            valori_non_trovati TEXT NOT NULL,
            modello            TEXT NOT NULL,
            disponibile        INTEGER NOT NULL,
            creata_il          TEXT NOT NULL
        );

        CREATE TABLE invio (
            id           INTEGER PRIMARY KEY,
            genere       TEXT NOT NULL CHECK (genere IN ('singolo','riepilogo')),
            canale       TEXT NOT NULL,
            esito        TEXT NOT NULL CHECK (esito IN ('in_corso','inviato','errore')),
            id_messaggio INTEGER,
            creato_il    TEXT NOT NULL,
            inviato_il   TEXT
        );
        CREATE TABLE invio_atto (
            id_invio    INTEGER NOT NULL REFERENCES invio (id) ON DELETE CASCADE,
            codice_atto TEXT NOT NULL REFERENCES atto (codice) ON DELETE CASCADE,
            PRIMARY KEY (id_invio, codice_atto)
        );

        CREATE TABLE stato_programma (
            chiave TEXT PRIMARY KEY,
            valore TEXT NOT NULL
        );
        PRAGMA user_version = 1;
    )sql");
    t.conferma();
}

namespace {

constexpr const char* SELEZIONE_GAZZETTA =
    "SELECT v.serie,v.codice,v.data,v.numero,v.ente,v.tipo,v.estremi,v.oggetto,v.link,v.origine_regione,"
    "(SELECT group_concat(regione,'|') FROM regione_gazzetta r WHERE r.serie=v.serie AND r.codice=v.codice) "
    "FROM voce_gazzetta v ";

std::vector<VoceGazzetta> leggiVoci(Comando& c) {
    std::vector<VoceGazzetta> tutte;
    while (c.riga()) {
        VoceGazzetta v;
        v.serie = c.testo(0);
        v.codice = c.testo(1);
        v.data = c.testo(2);
        v.numero = static_cast<int>(c.intero(3));
        v.ente = c.testo(4);
        v.tipo = c.testo(5);
        v.estremi = c.testo(6);
        v.oggetto = c.testo(7);
        v.link = c.testo(8);
        const auto o = c.testo(9);
        v.regione.origine = o == "ente"      ? regioni::Origine::Ente
                            : o == "sede"    ? regioni::Origine::Sede
                            : o == "oggetto" ? regioni::Origine::Oggetto
                                             : regioni::Origine::Nessuna;
        std::istringstream nomi(c.testo(10));
        for (std::string r; std::getline(nomi, r, '|');) v.regione.regioni.push_back(r);
        tutte.push_back(std::move(v));
    }
    return tutte;
}

}  // namespace

// Versione 2 del database: aggiunge tabelle senza toccare quelle esistenti.
void Archivio::aggiungiTabelleGazzetta(const std::filesystem::path& file) {
    const auto versione = [&] {
        Comando v(db_, "PRAGMA user_version");
        v.riga();
        return v.intero(0);
    };
    if (versione() >= 2) return;
    // Se ci sono già dati si conserva una copia di com'erano.
    auto copia = file;
    copia += ".prima-della-gazzetta";
    if (conteggi().totale() > 0 && !std::filesystem::exists(copia))
        Comando(db_, "VACUUM INTO ?").con(versoUtf8(copia)).esegui();

    Transazione t(db_);
    if (versione() >= 2) return;  // nel frattempo ci ha pensato un altro processo
    esegui(R"sql(
        CREATE TABLE voce_gazzetta (
            serie           TEXT NOT NULL,
            codice          TEXT NOT NULL,
            data            TEXT NOT NULL,
            numero          INTEGER NOT NULL,
            ente            TEXT NOT NULL,
            tipo            TEXT NOT NULL,
            estremi         TEXT NOT NULL,
            oggetto         TEXT NOT NULL,
            link            TEXT NOT NULL,
            origine_regione TEXT NOT NULL CHECK (origine_regione IN ('','ente','sede','oggetto')),
            aggiunta_il     TEXT NOT NULL,
            PRIMARY KEY (serie, codice)
        );
        CREATE INDEX voce_gazzetta_per_data ON voce_gazzetta (data);
        CREATE TABLE regione_gazzetta (
            serie   TEXT NOT NULL,
            codice  TEXT NOT NULL,
            regione TEXT NOT NULL,
            PRIMARY KEY (serie, codice, regione),
            FOREIGN KEY (serie, codice) REFERENCES voce_gazzetta (serie, codice) ON DELETE CASCADE
        );
        CREATE TABLE numero_gazzetta (
            serie  TEXT NOT NULL,
            anno   INTEGER NOT NULL,
            numero INTEGER NOT NULL,
            PRIMARY KEY (serie, anno, numero)
        );
        PRAGMA user_version = 2;
    )sql");
    t.conferma();
}

// Versione 3: atti della Gazzetta in attesa di Telegram.
void Archivio::aggiungiCodaGazzetta() {
    const auto versione = [&] {
        Comando v(db_, "PRAGMA user_version");
        v.riga();
        return v.intero(0);
    };
    if (versione() >= 3) return;
    Transazione t(db_);
    if (versione() >= 3) return;  // nel frattempo ci ha pensato un altro processo
    esegui(R"sql(
        CREATE TABLE coda_gazzetta (
            serie  TEXT NOT NULL,
            codice TEXT NOT NULL,
            stato  TEXT NOT NULL CHECK (stato IN ('attesa','inviata','errore')),
            PRIMARY KEY (serie, codice),
            FOREIGN KEY (serie, codice) REFERENCES voce_gazzetta (serie, codice) ON DELETE CASCADE
        );
        PRAGMA user_version = 3;
    )sql");
    t.conferma();
}

// Versione 4: da dove viene il testo di ogni legge. Quelle già presenti vengono da Normattiva.
void Archivio::aggiungiFonte()
{
    const auto versione = [&]
    {
        Comando v(db_, "PRAGMA user_version");
        v.riga();
        return v.intero(0);
    };
    if(versione() >= 4)
    {
        return;
    }
    Transazione t(db_);
    if(versione() >= 4)
    {
        return;  // nel frattempo ci ha pensato un altro processo
    }
    esegui("ALTER TABLE atto ADD COLUMN fonte TEXT NOT NULL DEFAULT 'Normattiva'; PRAGMA user_version = 4;");
    t.conferma();
}

std::vector<VoceGazzetta> Archivio::gazzettaDaInviare(const std::string& serie) const {
    // Leggi, decreti-legge e decreti legislativi arrivano da Normattiva, con il riassunto.
    Comando c(db_, (std::string(SELEZIONE_GAZZETTA) +
                    "LEFT JOIN coda_gazzetta q ON q.serie=v.serie AND q.codice=v.codice "
                    "WHERE v.serie=?1 AND (q.stato='attesa' OR (q.stato IS NULL "
                    "AND v.data=(SELECT max(data) FROM voce_gazzetta WHERE serie=?1) "
                    "AND NOT (v.serie='SG' AND v.tipo IN ('LEGGE','DECRETO-LEGGE','DECRETO LEGISLATIVO')))) "
                    "ORDER BY v.data,v.numero,v.rowid").c_str());
    c.con(serie);
    return leggiVoci(c);
}

void Archivio::segnaGazzetta(const std::string& serie, const std::vector<std::string>& codici,
                             const std::string& stato) {
    Transazione t(db_);
    for (const auto& codice : codici)
        Comando(db_, "INSERT OR REPLACE INTO coda_gazzetta (serie,codice,stato) VALUES (?,?,?)")
            .con(serie).con(codice).con(stato).esegui();
    t.conferma();
}

void Archivio::annullaCodaGazzetta(const std::vector<std::string>& serieAttive) {
    for (const auto& s : serieGazzetta())
        if (std::find(serieAttive.begin(), serieAttive.end(), s.sigla) == serieAttive.end())
            Comando(db_, "DELETE FROM coda_gazzetta WHERE stato='attesa' AND serie=?").con(s.sigla).esegui();
}

Archivio::EsitoGazzetta Archivio::aggiungiGazzetta(const NumeroGazzetta& n, bool daInviare) {
    EsitoGazzetta esito;
    const long long anno = std::stoi(n.data.substr(0, 4));
    Transazione t(db_);
    {
        Comando u(db_, "SELECT max(numero) FROM numero_gazzetta WHERE serie=? AND anno=?");
        u.con(n.serie).con(anno).riga();
        const auto ultimo = static_cast<int>(u.intero(0));  // 0 se non ce n'è nessuno
        if (ultimo > 0 && n.numero > ultimo + 1) esito.numeriSaltati = n.numero - ultimo - 1;
    }
    Comando(db_, "INSERT OR IGNORE INTO numero_gazzetta (serie,anno,numero) VALUES (?,?,?)")
        .con(n.serie).con(anno).con(static_cast<long long>(n.numero)).esegui();
    const auto ora = date::adessoUtc();
    for (const auto& v : n.voci) {
        const char* origine = v.regione.origine == regioni::Origine::Ente      ? "ente"
                              : v.regione.origine == regioni::Origine::Sede    ? "sede"
                              : v.regione.origine == regioni::Origine::Oggetto ? "oggetto"
                                                                               : "";
        Comando(db_, "INSERT INTO voce_gazzetta (serie,codice,data,numero,ente,tipo,estremi,oggetto,link,"
                     "origine_regione,aggiunta_il) VALUES (?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT DO NOTHING")
            .con(v.serie).con(v.codice).con(v.data).con(static_cast<long long>(v.numero)).con(v.ente).con(v.tipo)
            .con(v.estremi).con(v.oggetto).con(v.link).con(origine).con(ora).esegui();
        if (sqlite3_changes(db_) == 0) continue;
        ++esito.nuove;
        // Leggi, decreti-legge e decreti legislativi arrivano da Normattiva, con il riassunto.
        const bool giaTraLeLeggi =
            v.serie == "SG" && (v.tipo == "LEGGE" || v.tipo == "DECRETO-LEGGE" || v.tipo == "DECRETO LEGISLATIVO");
        if (daInviare && !giaTraLeLeggi)
            Comando(db_, "INSERT INTO coda_gazzetta (serie,codice,stato) VALUES (?,?,'attesa')")
                .con(v.serie).con(v.codice).esegui();
        for (const auto& r : v.regione.regioni)
            Comando(db_, "INSERT OR IGNORE INTO regione_gazzetta (serie,codice,regione) VALUES (?,?,?)")
                .con(v.serie).con(v.codice).con(r).esegui();
    }
    t.conferma();
    return esito;
}

std::vector<VoceGazzetta> Archivio::gazzetta(const FiltroGazzetta& f, int massimo) const {
    // I filtri vuoti valgono sempre; "?" cerca gli atti senza regione.
    Comando c(db_, (std::string(SELEZIONE_GAZZETTA) +
                    "WHERE (?1='' OR v.serie=?1) AND (?2='' OR v.tipo=?2) AND (?3='' "
                    "OR (?3='?' AND v.origine_regione='') OR EXISTS (SELECT 1 FROM regione_gazzetta r "
                    "WHERE r.serie=v.serie AND r.codice=v.codice AND r.regione=?3)) "
                    "ORDER BY v.data DESC,v.rowid LIMIT ?4").c_str());
    c.con(f.serie).con(f.tipo).con(f.regione).con(static_cast<long long>(massimo));
    return leggiVoci(c);
}

std::vector<std::string> Archivio::tipiGazzetta(const std::string& serie) const {
    Comando c(db_, "SELECT DISTINCT tipo FROM voce_gazzetta WHERE tipo<>'' AND (?1='' OR serie=?1) ORDER BY tipo");
    c.con(serie);
    std::vector<std::string> r;
    while (c.riga()) r.push_back(c.testo(0));
    return r;
}

bool Archivio::aggiungi(const Atto& a) {
    Transazione t(db_);
    const auto ora = date::adessoUtc();
    Comando c(db_,
              "INSERT INTO atto (codice,tipo,numero,data_atto,titolo,data_pubblicazione,data_vigore,urn,"
              "link_ufficiale,link_normattiva,scaricato_il,aggiornato_il,fonte) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?) "
              "ON CONFLICT DO NOTHING");
    c.con(a.codice).con(a.tipo).con(a.numero).con(a.dataAtto).con(a.titolo).con(a.dataPubblicazione);
    c.con(a.dataVigore).con(a.urn).con(a.linkUfficiale).con(a.linkNormattiva).con(ora).con(ora).con(a.fonte).esegui();
    if (sqlite3_changes(db_) == 0) return false;

    long long ordine = 0;
    for (const auto& p : a.parti)
        Comando(db_, "INSERT INTO parte_atto (codice_atto,ordine,genere,etichetta,rubrica,testo) VALUES (?,?,?,?,?,?)")
            .con(a.codice).con(++ordine).con(p.genere).con(p.etichetta).con(p.rubrica).con(p.testo).esegui();
    t.conferma();
    return true;
}

std::optional<Atto> Archivio::leggi(const std::string& codice) const {
    Comando c(db_,
              "SELECT codice,tipo,numero,data_atto,titolo,data_pubblicazione,data_vigore,urn,link_ufficiale,"
              "link_normattiva,fonte FROM atto WHERE codice=?");
    c.con(codice);
    if (!c.riga()) return std::nullopt;
    Atto a;
    a.codice = c.testo(0);
    a.tipo = c.testo(1);
    a.numero = c.testo(2);
    a.dataAtto = c.testo(3);
    a.titolo = c.testo(4);
    a.dataPubblicazione = c.testo(5);
    a.dataVigore = c.testoOpz(6);
    a.urn = c.testo(7);
    a.linkUfficiale = c.testo(8);
    a.linkNormattiva = c.testo(9);
    a.fonte = c.testo(10);
    Comando p(db_, "SELECT genere,etichetta,rubrica,testo FROM parte_atto WHERE codice_atto=? ORDER BY ordine");
    p.con(codice);
    while (p.riga()) a.parti.push_back({p.testo(0), p.testo(1), p.testo(2), p.testo(3)});
    return a;
}

StatoAtto Archivio::stato(const std::string& codice) const {
    Comando c(db_, "SELECT stato,fase_errore,tentativi,ultimo_errore FROM atto WHERE codice=?");
    c.con(codice);
    if (!c.riga()) throw std::runtime_error("atto non presente: " + codice);
    StatoAtto s;
    const auto n = c.testo(0), f = c.testo(1);
    s.stato = n == "scaricato" ? Stato::Scaricato
              : n == "riassunto" ? Stato::Riassunto
              : n == "inviato"   ? Stato::Inviato
                                 : Stato::Errore;
    s.faseErrore = f == "sintesi" ? Fase::Sintesi : f == "invio" ? Fase::Invio : Fase::Nessuna;
    s.tentativi = static_cast<int>(c.intero(2));
    s.ultimoErrore = c.testo(3);
    return s;
}

std::vector<std::string> Archivio::inSospeso() const {
    Comando c(db_, ("SELECT codice FROM atto WHERE stato<>'inviato' AND NOT " + abbandonato() +
                    " ORDER BY data_pubblicazione,codice").c_str());
    return leggiCodici(c);
}

std::vector<std::string> Archivio::rifiutati() const
{
    Comando c(db_, ("SELECT codice FROM atto WHERE " + abbandonato() + " ORDER BY data_pubblicazione,codice").c_str());
    return leggiCodici(c);
}

unsigned long Archivio::contatoreModifiche(const std::filesystem::path& file)
{
    // Byte 24-27 dell'intestazione: https://www.sqlite.org/fileformat.html#file_change_counter
    std::ifstream f(file, std::ios::binary);
    unsigned char b[4]{};
    f.seekg(24);
    if(!f.read(reinterpret_cast<char*>(b), sizeof b))
    {
        return 0;
    }
    return (static_cast<unsigned long>(b[0]) << 24) | (static_cast<unsigned long>(b[1]) << 16) |
           (static_cast<unsigned long>(b[2]) << 8) | b[3];
}

std::vector<std::string> Archivio::elenco(int massimo) const {
    Comando c(db_, "SELECT codice FROM atto ORDER BY data_pubblicazione DESC,codice DESC LIMIT ?");
    c.con(static_cast<long long>(massimo));
    std::vector<std::string> r;
    while (c.riga()) r.push_back(c.testo(0));
    return r;
}

bool Archivio::giornoConSospesi(const std::string& data) const {
    Comando c(db_, ("SELECT 1 FROM atto WHERE data_pubblicazione=? AND stato<>'inviato' AND NOT " + abbandonato() +
                    " LIMIT 1").c_str());
    c.con(data);
    return c.riga();
}

void Archivio::salvaSintesi(const std::string& codice, const Sintesi& s) {
    Transazione t(db_);
    Comando(db_,
            "INSERT OR REPLACE INTO sintesi (codice_atto,cosa_cambia,per_chi,da_quando,tema,atti_modificati,"
            "da_verificare,valori_non_trovati,modello,disponibile,creata_il) VALUES (?,?,?,?,?,?,?,?,?,?,?)")
        .con(codice).con(inLista(s.cosaCambia)).con(s.perChi).con(s.daQuando).con(s.tema)
        .con(inLista(s.attiModificati)).con(static_cast<long long>(s.daVerificare()))
        .con(inLista(s.valoriNonTrovati)).con(s.modello).con(static_cast<long long>(s.disponibile))
        .con(date::adessoUtc()).esegui();
    Comando(db_,
            "UPDATE atto SET stato='riassunto',fase_errore='',tentativi=0,ultimo_errore='',aggiornato_il=? "
            "WHERE codice=?")
        .con(date::adessoUtc()).con(codice).esegui();
    Comando(db_, "DELETE FROM blocco_sintesi WHERE codice_atto=?").con(codice).esegui();
    t.conferma();
}

std::optional<Sintesi> Archivio::leggiSintesi(const std::string& codice) const {
    Comando c(db_,
              "SELECT cosa_cambia,per_chi,da_quando,tema,atti_modificati,valori_non_trovati,modello,disponibile "
              "FROM sintesi WHERE codice_atto=?");
    c.con(codice);
    if (!c.riga()) return std::nullopt;
    Sintesi s;
    s.cosaCambia = daLista(c.testo(0));
    s.perChi = c.testo(1);
    s.daQuando = c.testo(2);
    s.tema = c.testo(3);
    s.attiModificati = daLista(c.testo(4));
    s.valoriNonTrovati = daLista(c.testo(5));
    s.modello = c.testo(6);
    s.disponibile = c.intero(7) != 0;
    return s;
}

void Archivio::registraErrore(const std::string& codice, Fase fase, const std::string& messaggio) {
    Comando(db_,
            "UPDATE atto SET stato='errore',tentativi=CASE WHEN fase_errore=?1 THEN tentativi+1 ELSE 1 END,"
            "fase_errore=?1,ultimo_errore=?2,aggiornato_il=?3 WHERE codice=?4")
        .con(nomeFase(fase)).con(messaggio).con(date::adessoUtc()).con(codice).esegui();
}

long long Archivio::iniziaInvio(const std::string& genere, const std::string& canale,
                                const std::vector<std::string>& codici) {
    Transazione t(db_);
    // Un invio rimasto "in corso" viene da un'interruzione: ora lo si sta rifacendo.
    for (const auto& c : codici)
        Comando(db_,
                "UPDATE invio SET esito='errore' WHERE esito='in_corso' AND id IN "
                "(SELECT id_invio FROM invio_atto WHERE codice_atto=?)")
            .con(c).esegui();
    Comando(db_, "INSERT INTO invio (genere,canale,esito,creato_il) VALUES (?,?,'in_corso',?)")
        .con(genere).con(canale).con(date::adessoUtc()).esegui();
    const long long id = sqlite3_last_insert_rowid(db_);
    for (const auto& c : codici)
        Comando(db_, "INSERT INTO invio_atto (id_invio,codice_atto) VALUES (?,?)").con(id).con(c).esegui();
    t.conferma();
    return id;
}

void Archivio::confermaInvio(long long id, long long idMessaggio) {
    Transazione t(db_);
    const auto ora = date::adessoUtc();
    Comando(db_, "UPDATE invio SET esito='inviato',id_messaggio=?,inviato_il=? WHERE id=?")
        .con(idMessaggio).con(ora).con(id).esegui();
    Comando(db_,
            "UPDATE atto SET stato='inviato',fase_errore='',ultimo_errore='',aggiornato_il=? WHERE codice IN "
            "(SELECT codice_atto FROM invio_atto WHERE id_invio=?)")
        .con(ora).con(id).esegui();
    t.conferma();
}

void Archivio::fallisciInvio(long long id) {
    Comando(db_, "UPDATE invio SET esito='errore' WHERE id=?").con(id).esegui();
}

std::optional<date::Giorno> Archivio::ultimaDataCompletata() const {
    Comando c(db_, "SELECT valore FROM stato_programma WHERE chiave='ultima_data_completata'");
    if (!c.riga()) return std::nullopt;
    return date::leggi(c.testo(0));
}

bool Archivio::conosce(const std::string& codice) const {
    Comando c(db_, "SELECT 1 FROM atto WHERE codice=?");
    c.con(codice);
    return c.riga();
}

std::optional<EsportazioneSospesa> Archivio::esportazioneSospesa() const {
    Comando c(db_, "SELECT valore FROM stato_programma WHERE chiave='esportazione_sospesa'");
    if (!c.riga()) return std::nullopt;
    std::istringstream s(c.testo(0));
    EsportazioneSospesa e;
    if (!(s >> e.gettone >> e.da >> e.a >> e.chiesta)) return std::nullopt;
    return e;
}

void Archivio::salvaEsportazione(const std::optional<EsportazioneSospesa>& e) {
    if (!e) {
        Comando(db_, "DELETE FROM stato_programma WHERE chiave='esportazione_sospesa'").esegui();
        return;
    }
    Comando(db_, "INSERT OR REPLACE INTO stato_programma (chiave,valore) VALUES ('esportazione_sospesa',?)")
        .con(e->gettone + " " + e->da + " " + e->a + " " + std::to_string(e->chiesta)).esegui();
}

void Archivio::impostaUltimaDataCompletata(date::Giorno g) {
    Comando(db_, "INSERT OR REPLACE INTO stato_programma (chiave,valore) VALUES ('ultima_data_completata',?)")
        .con(date::iso(g)).esegui();
}

std::optional<std::string> Archivio::leggiBlocco(const std::string& codice, const std::string& impronta) {
    Comando c(db_, "SELECT testo FROM blocco_sintesi WHERE codice_atto=? AND impronta=?");
    c.con(codice).con(impronta);
    if (!c.riga()) return std::nullopt;
    return c.testo(0);
}

void Archivio::salvaBlocco(const std::string& codice, const std::string& impronta, const std::string& testo) {
    Comando(db_, "INSERT OR REPLACE INTO blocco_sintesi (codice_atto,impronta,testo) VALUES (?,?,?)")
        .con(codice).con(impronta).con(testo).esegui();
}

Conteggi Archivio::conteggi() const {
    Comando c(db_, "SELECT stato,COUNT(*) FROM atto GROUP BY stato");
    Conteggi n;
    while (c.riga()) {
        const auto s = c.testo(0);
        const int q = static_cast<int>(c.intero(1));
        (s == "scaricato" ? n.scaricati : s == "riassunto" ? n.riassunti : s == "inviato" ? n.inviati : n.errori) = q;
    }
    n.rifiutati = static_cast<int>(rifiutati().size());
    n.errori -= n.rifiutati;
    return n;
}

}  // namespace leggibot
