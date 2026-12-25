// Riassume gli atti con llama-server o con clusterAI, che ne offre le stesse API.
#pragma once
#include <chrono>
#include <functional>
#include <string>
#include <vector>

#include "Archivio.h"
#include "Avanzamento.h"
#include "ClientHttp.h"
#include "Configurazione.h"
#include "Modelli.h"

namespace leggibot {

class ISintetizzatore {
public:
    virtual ~ISintetizzatore() = default;
    virtual bool disponibile() = 0;
    // Lancia ErroreTemporaneo se l'IA non risponde, ErroreDati se la risposta non è utilizzabile.
    virtual Sintesi riassumi(const Atto& a, IMemoriaBlocchi& memoria) = 0;
};

class SintetizzatoreLlama : public ISintetizzatore {
public:
    SintetizzatoreLlama(IClientHttp& http, const Configurazione& c, PoliticaTentativi tentativi, Pausa pausa,
                        std::string chiave = {});  // la chiave parte solo verso clusterAI
    bool disponibile() override;
    Sintesi riassumi(const Atto& a, IMemoriaBlocchi& memoria) override;
    // Riceve l'avanzamento della legge in corso; indice e totale li conosce solo il motore.
    void segui(std::function<void(const Avanzamento&)> f) { segui_ = std::move(f); }

private:
    RichiestaHttp richiesta(const std::string& percorso, bool conChiave) const;
    int contesto();  // token disponibili, 0 se il server non lo dice
    std::string chiedi(const std::string& istruzioni, const std::string& contenuto, bool jsonFinale, int massimoToken,
                       double temperatura);
    void evento(const std::string& riga);  // una riga della risposta in arrivo
    void mostra(bool subito);
    std::string riduci(const Atto& a, IMemoriaBlocchi& memoria);
    Sintesi interpreta(const std::string& risposta) const;

    IClientHttp& http_;
    Configurazione conf_;
    std::string chiave_;
    std::string modello_;  // con clusterAI si scopre chiedendo che cosa ha caricato
    PoliticaTentativi tentativi_;
    Pausa pausa_;
    std::function<void(const Avanzamento&)> segui_;
    Avanzamento stato_;
    Misura misura_;
    std::chrono::steady_clock::time_point primoToken_, ultimaNotizia_, ultimoMostrato_;
    std::size_t blocco_;  // può ridursi se il contesto del modello è piccolo
};

// Che cosa fare quando clusterAI risponde 401 o 403.
std::string chiaveRifiutata(const std::string& chiave);

// Atto convertito da una legge di conversione, ricavato dal titolo senza passare dall'IA.
std::string decretoConvertito(const std::string& titolo);

}  // namespace leggibot
