// Comando di avvio di llama-server e spiegazione dei suoi errori più comuni.
#pragma once
#include <string>
#include <vector>

#include "Configurazione.h"

namespace leggibot::llama {

// Argomenti per llama-server, ricavati da config.json. Lancia ErroreConfigurazione
// se mancano il programma o il modello, o se l'indirizzo non è su questo PC.
std::vector<std::string> argomenti(const Configurazione& c);

// Traduce una riga di errore di llama-server in un consiglio. Vuota se la riga non dice nulla di utile.
std::string spiega(const std::string& riga);

}  // namespace leggibot::llama
