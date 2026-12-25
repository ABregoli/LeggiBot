// Riconosce la regione di un atto della Gazzetta Ufficiale, dicendo sempre da dove è stata ricavata.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace leggibot::regioni {

enum class Origine {
    Nessuna,   // non indicata
    Ente,      // l'atto è della regione stessa, o di un suo ente che la nomina
    Sede,      // dedotta dal comune nel nome dell'ente
    Oggetto,   // citata nel titolo dell'atto
};

struct Esito {
    std::vector<std::string> regioni;
    Origine origine = Origine::Nessuna;
};

const std::vector<std::string>& elenco();  // le 20 regioni, in ordine alfabetico
Esito riconosci(const std::string& ente, const std::string& oggetto);

// Maiuscolo senza accenti né punteggiatura: "Forlì" e "FORLI'" diventano uguali.
std::string normalizza(const std::string& testo);

// Coppie regione, comuni separati da "|". In Comuni.cpp.
const std::vector<std::pair<const char*, const char*>>& comuni();

}  // namespace leggibot::regioni
