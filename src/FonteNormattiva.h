// Fonte ufficiale: API Open Data di Normattiva (licenza CC BY 4.0).
// Specifica: https://dati.normattiva.it/assets/come_fare_per/API_Normattiva_OpenData.pdf
#pragma once
#include <algorithm>
#include <optional>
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

    // Con la memoria non si riscaricano atti già noti e un'esportazione lenta si riprende al prossimo avvio.
    void ricorda(IMemoriaFonte& m) { memoria_ = &m; }

    /**
     * @brief Imposta la riserva. L'esportazione si aspetta meno, perché il testo si può prendere altrove.
     * @param r Fonte di riserva.
     * @param attesaEsportazione Attesa massima dell'esportazione.
     */
    void riserva(IRiservaAtti& r, std::chrono::seconds attesaEsportazione = std::chrono::seconds(180))
    {
        riserva_ = &r;
        attesaEsportazione_ = std::min(attesaEsportazione_, attesaEsportazione);
    }

    EsitoRaccolta scarica(date::Giorno da, date::Giorno a) override;

    // Interpreta il JSON di un atto (anche se codificato in Base64). Pubblica per i test.
    static Atto interpreta(const std::string& contenuto);
    /**
     * @brief Legge la data da "Entrata in vigore del provvedimento: 29/12/2026".
     * @param nota Nota dell'atto.
     * @return Data ISO, se presente.
     */
    static std::optional<std::string> leggiVigore(const std::string& nota);
    static bool tipoAmmesso(const std::string& tipo);

private:
    /**
     * @brief Chiede a Normattiva i testi mancanti e sposta quelli ottenuti tra gli atti.
     * @param esito Raccolta da completare.
     */
    void leggiEsportazione(EsitoRaccolta& esito);
    /**
     * @brief Chiede alla riserva, uno per uno, gli atti ancora mancanti.
     * @param esito Raccolta da completare.
     */
    void chiediAllaRiserva(EsitoRaccolta& esito);
    std::vector<AttoMancante> elenca(const std::string& da, const std::string& a);
    std::string chiediEsportazione(const std::string& da, const std::string& a);  // restituisce il gettone
    // Vuoto se l'esportazione è fallita o scaduta. ErroreTemporaneo se non è ancora pronta.
    std::optional<std::string> ritira(const std::string& gettone);
    std::string esporta(const std::string& da, const std::string& a);
    RispostaHttp chiama(const std::string& metodo, const std::string& percorso, const std::string& corpo = {});

    IClientHttp& http_;
    PoliticaTentativi tentativi_;
    Pausa pausa_;
    std::chrono::seconds attesaEsportazione_;
    std::string indirizzo_;
    IMemoriaFonte* memoria_ = nullptr;
    IRiservaAtti* riserva_ = nullptr;
};

}  // namespace leggibot
