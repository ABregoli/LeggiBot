// Log su file (con rotazione) e a schermo. Oscura sempre il token del bot.
#pragma once
#include <filesystem>
#include <string>

namespace leggibot::registro {

void avvia(const std::filesystem::path& file);
void chiudi();
void nascondi(const std::string& segreto);
std::string oscura(std::string messaggio);

void info(const std::string& messaggio);
void avviso(const std::string& messaggio);
void errore(const std::string& messaggio);

}  // namespace leggibot::registro
