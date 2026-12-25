// Controlla che i numeri di una sintesi compaiano davvero nel testo originale.
#pragma once
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace leggibot {

enum class GenereValore { Importo, Percentuale, Data, Numero };

struct Valore {
    GenereValore genere;
    std::string canonico;  // forma normalizzata, es. "50000000" o "2027-01-01"
    std::string originale; // come compare nel testo
    std::string grezzo;    // solo il numero, senza scala né valuta
};

std::vector<Valore> estraiValori(std::string_view testo);

class Verificatore {
public:
    explicit Verificatore(std::string_view testoOriginale);
    // Valori della sintesi che non hanno riscontro nell'originale, senza ripetizioni.
    std::vector<std::string> nonTrovati(std::string_view sintesi) const;

private:
    std::set<std::string> importi_, percentuali_, date_, numeri_;
};

}  // namespace leggibot
