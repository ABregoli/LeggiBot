// Interfaccia della fonte degli atti: per cambiare fonte basta una nuova implementazione.
#pragma once
#include <optional>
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
    // Se c'è, l'elenco degli atti potrebbe non essere completo: il periodo va riletto.
    std::optional<std::string> interrotto;
};

/**
 * @brief Seconda fonte, usata per i singoli atti che la principale non riesce a dare.
 */
class IRiservaAtti
{
public:
virtual ~IRiservaAtti() = default;

/**
 * @brief Scarica un atto completo; lancia un'eccezione se non è possibile.
 * @param m Codice redazionale e data di pubblicazione.
 * @return Atto con il testo.
 */
virtual Atto scaricaAtto(const AttoMancante& m) = 0;

/**
 * @brief Elenca solo gli ultimi atti pubblicati.
 * @return Codici e date.
 */
virtual std::vector<AttoMancante> elencoRecente() = 0;
};

// Un'esportazione chiesta alla fonte e non ancora ritirata.
struct EsportazioneSospesa {
    std::string gettone, da, a;
    long long chiesta = 0;  // secondi dal 1970
};

// Ciò che la fonte ricorda tra un'esecuzione e l'altra.
class IMemoriaFonte {
public:
    virtual ~IMemoriaFonte() = default;
    virtual bool conosce(const std::string& codice) const = 0;  // atto già scaricato
    virtual std::optional<EsportazioneSospesa> esportazioneSospesa() const = 0;
    virtual void salvaEsportazione(const std::optional<EsportazioneSospesa>& e) = 0;  // vuota: la dimentica
};

class IFonteAtti {
public:
    virtual ~IFonteAtti() = default;
    // Atti pubblicati tra i due giorni, estremi compresi.
    // Lancia ErroreTemporaneo se la fonte non risponde: in quel caso il periodo NON è completo.
    virtual EsitoRaccolta scarica(date::Giorno da, date::Giorno a) = 0;
};

}  // namespace leggibot
