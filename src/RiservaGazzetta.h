// Testo delle leggi dalla Gazzetta Ufficiale, quando Normattiva è in ritardo o non risponde.
// Il sito consente la riproduzione dei testi citando la fonte e il carattere non autentico e gratuito.
// Si seguono gli stessi passi di chi consulta un atto: link permanente, "Atto completo", "Visualizza".
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "ClientHttp.h"
#include "IFonteAtti.h"

namespace leggibot
{

/**
 * @brief Modulo della pagina "Atto completo", pronto da inviare.
 */
typedef struct ModuloAtto
{
    std::string azione;
    std::string corpo;
    std::size_t elementi = 0;  ///< Articoli e allegati dell'atto.
} ModuloAtto;

/**
 * @brief Legge singoli atti dal sito della Gazzetta Ufficiale.
 */
class RiservaGazzetta : public IRiservaAtti
{
private:
    IClientHttp& m_http;
    PoliticaTentativi m_tentativi;
    Pausa m_pausa;
    bool m_primo = true;

/**
 * @brief Esegue una richiesta al sito, distanziandola dalla precedente.
 * @param percorso Percorso della pagina, dopo il nome del sito.
 * @param modulo Corpo del modulo da inviare; vuoto per una semplice lettura.
 * @return Contenuto della pagina.
 */
std::string chiama(const std::string& percorso, const std::string& modulo = {});

public:
    static constexpr const char* SITO = "https://www.gazzettaufficiale.it";

/**
 * @brief Prepara la riserva.
 * @param http Client da usare.
 * @param tentativi Politica dei tentativi in caso di errore.
 * @param pausa Funzione di attesa.
 */
RiservaGazzetta(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa);

/**
 * @brief Scarica un atto completo, con tre richieste.
 * @param m Codice redazionale e data della Gazzetta.
 * @return Atto con il testo; lancia un'eccezione se il testo non è completo.
 */
Atto scaricaAtto(const AttoMancante& m) override;

/**
 * @brief Elenca le leggi dell'ultimo numero della Serie Generale.
 * @return Codici e date degli atti.
 */
std::vector<AttoMancante> elencoRecente() override;

/**
 * @brief Legge la pagina dell'atto. Pubblica per i test.
 * @param m Atto atteso, per controllare che la pagina sia la sua.
 * @param html Pagina del link permanente.
 * @return Atto con tutti i dati tranne il testo.
 */
static Atto leggiScheda(const AttoMancante& m, const std::string& html);

/**
 * @brief Legge il modulo che porta al testo completo. Pubblica per i test.
 * @param html Pagina "Atto completo".
 * @return Modulo da inviare.
 */
static ModuloAtto leggiModulo(const std::string& html);

/**
 * @brief Divide il testo completo in articoli e allegati. Pubblica per i test.
 * @param html Pagina con il testo.
 * @param elementi Numero di parti attese.
 * @return Parti dell'atto; lancia ErroreDati se ne manca qualcuna o se è solo nel PDF.
 */
static std::vector<Parte> leggiTesto(const std::string& html, std::size_t elementi);
};

}  // namespace leggibot
