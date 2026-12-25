// Fonte ufficiale: API Open Data di Normattiva (licenza CC BY 4.0).
// Specifica: https://dati.normattiva.it/assets/come_fare_per/API_Normattiva_OpenData.pdf
#pragma once
#include <string>

#include "ClientHttp.h"
#include "IFonteAtti.h"

namespace leggibot {

class FonteNormattiva : public IFonteAtti {
public:
    static constexpr const char* INDIRIZZO =
        "https://api.normattiva.it/t/normattiva.api/bff-opendata/v1/api/v1";

    FonteNormattiva(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa,
                    std::chrono::seconds attesaEsportazione, std::string indirizzo = INDIRIZZO);

    EsitoRaccolta scarica(date::Giorno da, date::Giorno a) override;

    // Interpreta il JSON di un atto (anche se codificato in Base64). Pubblica per i test.
    static Atto interpreta(const std::string& contenuto);
    static bool tipoAmmesso(const std::string& tipo);

private:
    std::vector<AttoMancante> elenca(const std::string& da, const std::string& a);
    std::string esporta(const std::string& da, const std::string& a);
    RispostaHttp chiama(const std::string& metodo, const std::string& percorso, const std::string& corpo = {});

    IClientHttp& http_;
    PoliticaTentativi tentativi_;
    Pausa pausa_;
    std::chrono::seconds attesaEsportazione_;
    std::string indirizzo_;
};

}  // namespace leggibot
