// Interfaccia della fonte degli atti: per cambiare fonte basta una nuova implementazione.
#pragma once
#include <string>
#include <vector>

#include "Date.h"
#include "Modelli.h"

namespace leggibot {

// Atto che la fonte elenca ma di cui non è stato possibile ottenere il testo.
struct AttoMancante {
    std::string codice;
    std::string dataPubblicazione;
};

struct EsitoRaccolta {
    std::vector<Atto> atti;
    std::vector<AttoMancante> mancanti;
};

class IFonteAtti {
public:
    virtual ~IFonteAtti() = default;
    // Atti pubblicati tra i due giorni, estremi compresi.
    // Lancia ErroreTemporaneo se la fonte non risponde: in quel caso il periodo NON è completo.
    virtual EsitoRaccolta scarica(date::Giorno da, date::Giorno a) = 0;
};

}  // namespace leggibot
