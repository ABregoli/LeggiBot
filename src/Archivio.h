// Unico punto di accesso al database SQLite.
#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Date.h"
#include "Modelli.h"

struct sqlite3;

namespace leggibot {

// Riassunti parziali già fatti: dopo un'interruzione non si ricomincia da capo.
class IMemoriaBlocchi {
public:
    virtual ~IMemoriaBlocchi() = default;
    virtual std::optional<std::string> leggiBlocco(const std::string& codice, const std::string& impronta) = 0;
    virtual void salvaBlocco(const std::string& codice, const std::string& impronta, const std::string& testo) = 0;
};

struct Conteggi {
    int scaricati = 0, riassunti = 0, inviati = 0, errori = 0;
};

class Archivio : public IMemoriaBlocchi {
public:
    explicit Archivio(const std::filesystem::path& file);
    ~Archivio() override;
    Archivio(const Archivio&) = delete;
    Archivio& operator=(const Archivio&) = delete;

    // false se l'atto c'era già: il codice univoco impedisce i duplicati.
    bool aggiungi(const Atto& a);
    std::optional<Atto> leggi(const std::string& codice) const;
    StatoAtto stato(const std::string& codice) const;

    // Codici degli atti non ancora inviati, dal più vecchio al più recente.
    std::vector<std::string> inSospeso() const;
    // Codici di tutti gli atti, dal più recente.
    std::vector<std::string> elenco(int massimo) const;
    bool giornoConSospesi(const std::string& data) const;

    void salvaSintesi(const std::string& codice, const Sintesi& s);  // passa a "riassunto"
    std::optional<Sintesi> leggiSintesi(const std::string& codice) const;
    void registraErrore(const std::string& codice, Fase fase, const std::string& messaggio);

    // L'invio è annotato prima di partire e confermato dopo.
    long long iniziaInvio(const std::string& genere, const std::string& canale,
                          const std::vector<std::string>& codici);
    void confermaInvio(long long id, long long idMessaggio);  // passa gli atti a "inviato"
    void fallisciInvio(long long id);

    std::optional<date::Giorno> ultimaDataCompletata() const;
    void impostaUltimaDataCompletata(date::Giorno g);

    std::optional<std::string> leggiBlocco(const std::string& codice, const std::string& impronta) override;
    void salvaBlocco(const std::string& codice, const std::string& impronta, const std::string& testo) override;

    Conteggi conteggi() const;

private:
    void esegui(const char* sql) const;
    void creaSchema();
    sqlite3* db_ = nullptr;
};

const char* nomeStato(Stato s);

}  // namespace leggibot
