// Divide il testo di un atto in blocchi adatti al modello.
#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "Modelli.h"

namespace leggibot {

// Toglie le premesse ("Visto...", "Vista...") che precedono la formula di emanazione.
std::string senzaPremesse(const std::string& testoArticolo);

// Spezza un testo in pezzi di al massimo "massimo" byte, preferendo la fine
// di un comma, poi di una riga, di una frase, di una parola.
std::vector<std::string> spezza(std::string_view testo, std::size_t massimo);

// Raggruppa articoli interi finché stanno in un blocco; solo un articolo
// più lungo del blocco viene spezzato. Nessuna parte del testo va persa.
std::vector<std::string> dividiPerArticoli(const std::vector<Parte>& parti, std::size_t massimo);

}  // namespace leggibot
