// Lettura di archivi ZIP in memoria (quelli esportati da Normattiva).
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace leggibot {

// Restituisce coppie nome/contenuto. Lancia ErroreDati se l'archivio è danneggiato.
std::vector<std::pair<std::string, std::string>> leggiZip(const std::string& dati);

}  // namespace leggibot
