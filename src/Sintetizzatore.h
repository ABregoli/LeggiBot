// Riassume gli atti con un modello locale servito da llama-server.
#pragma once
#include <string>
#include <vector>

#include "Archivio.h"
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
    SintetizzatoreLlama(IClientHttp& http, const Configurazione& c, PoliticaTentativi tentativi, Pausa pausa);
    bool disponibile() override;
    Sintesi riassumi(const Atto& a, IMemoriaBlocchi& memoria) override;

private:
    std::string chiedi(const std::string& istruzioni, const std::string& contenuto, bool jsonFinale, int massimoToken,
                       double temperatura);
    std::string riduci(const Atto& a, IMemoriaBlocchi& memoria);
    Sintesi interpreta(const std::string& risposta) const;

    IClientHttp& http_;
    Configurazione conf_;
    PoliticaTentativi tentativi_;
    Pausa pausa_;
    std::size_t blocco_;  // può ridursi se il contesto del modello è piccolo
};

// Atto convertito da una legge di conversione, ricavato dal titolo senza passare dall'IA.
std::string decretoConvertito(const std::string& titolo);

}  // namespace leggibot
