// Log su file (con rotazione) e a schermo. Oscura sempre il token del bot e la chiave dell'IA.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace leggibot::registro {

void avvia(const std::filesystem::path& file);
void chiudi();
void nascondi(const std::vector<std::string>& segreti);
std::string oscura(std::string messaggio);

void info(const std::string& messaggio);
void avviso(const std::string& messaggio);
void errore(const std::string& messaggio);

}  // namespace leggibot::registro
