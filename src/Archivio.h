// Unico punto di accesso al database SQLite.
#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Date.h"
#include "FonteGazzetta.h"
#include "IFonteAtti.h"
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

// Dopo tanti rifiuti di Telegram per lo stesso atto si rinuncia: ripeterlo non servirebbe.
constexpr int TENTATIVI_INVIO = 3;

struct Conteggi {
    int scaricati = 0, riassunti = 0, inviati = 0, errori = 0;
    int rifiutati = 0;  // abbandonati dopo TENTATIVI_INVIO rifiuti, non compresi negli errori
    int totale() const { return scaricati + riassunti + inviati + errori + rifiutati; }
};

// Campi vuoti: nessun filtro. Regione "?" = non indicata.
struct FiltroGazzetta {
    std::string serie, tipo, regione;
};

class Archivio : public IMemoriaBlocchi, public IMemoriaFonte {
public:
    explicit Archivio(const std::filesystem::path& file);
    ~Archivio() override;
    Archivio(const Archivio&) = delete;
    Archivio& operator=(const Archivio&) = delete;

    // false se l'atto c'era già: il codice univoco impedisce i duplicati.
    bool aggiungi(const Atto& a);
    std::optional<Atto> leggi(const std::string& codice) const;
    StatoAtto stato(const std::string& codice) const;

    // Codici degli atti ancora da inviare, dal più vecchio al più recente. Quelli abbandonati non ci sono.
    std::vector<std::string> inSospeso() const;
    /**
     * @brief Elenca gli atti che Telegram ha rifiutato troppe volte e che non verranno più inviati.
     * @return Codici, dal più vecchio.
     */
    std::vector<std::string> rifiutati() const;
    // Codici di tutti gli atti, dal più recente.
    /**
     * @brief Contatore che SQLite aumenta a ogni modifica, anche fatta da un altro programma.
     * @param file File del database.
     * @return Valore del contatore, 0 se il file non c'è o non si può leggere.
     */
    static unsigned long contatoreModifiche(const std::filesystem::path& file);
    std::vector<std::string> elenco(int massimo) const;
    bool giornoConSospesi(const std::string& data) const;

    void salvaSintesi(const std::string& codice, const Sintesi& s);  // passa a "riassunto"
    std::optional<Sintesi> leggiSintesi(const std::string& codice) const;
    // I tentativi si contano per fase: un errore in una fase diversa riparte da 1.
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

    bool conosce(const std::string& codice) const override;
    std::optional<EsportazioneSospesa> esportazioneSospesa() const override;
    void salvaEsportazione(const std::optional<EsportazioneSospesa>& e) override;

    // Sommari della Gazzetta: separati dagli atti, non vengono né riassunti né inviati.
    struct EsitoGazzetta {
        int nuove = 0;
        int numeriSaltati = 0;  // usciti dall'ultima lettura e non più disponibili nel feed
    };
    // "daInviare": gli atti nuovi si mettono in attesa per Telegram.
    EsitoGazzetta aggiungiGazzetta(const NumeroGazzetta& n, bool daInviare = false);
    // Gli atti in attesa più quelli dell'ultimo numero non ancora inviati, anche se scaricati prima di
    // scegliere la serie. I numeri precedenti alla scelta restano fuori. Dal più vecchio.
    std::vector<VoceGazzetta> gazzettaDaInviare(const std::string& serie) const;
    void segnaGazzetta(const std::string& serie, const std::vector<std::string>& codici, const std::string& stato);
    void annullaCodaGazzetta(const std::vector<std::string>& serieAttive);  // toglie le attese delle altre serie
    std::vector<VoceGazzetta> gazzetta(const FiltroGazzetta& f, int massimo) const;  // dalla più recente
    std::vector<std::string> tipiGazzetta(const std::string& serie) const;

private:
    void esegui(const char* sql) const;
    void creaSchema();
    void aggiungiTabelleGazzetta(const std::filesystem::path& file);
    void aggiungiCodaGazzetta();
    /**
     * @brief Porta il database alla versione 4, con la fonte del testo di ogni legge.
     */
    void aggiungiFonte();
    sqlite3* db_ = nullptr;
};

const char* nomeStato(Stato s);

}  // namespace leggibot
