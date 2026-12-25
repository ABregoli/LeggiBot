// Funzioni di supporto sui testi UTF-8.
#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace leggibot::testo {

std::string ripulisci(std::string_view s);  // toglie gli spazi ai bordi
std::string compatta(std::string_view s);   // riduce ogni sequenza di spazi a uno solo
std::string minuscolo(std::string_view s);  // solo ASCII: basta per parole chiave e unità
std::string sostituisci(std::string s, std::string_view da, std::string_view a);
bool contiene(std::string_view s, std::string_view cosa);
std::vector<std::string> righe(std::string_view s);

std::string escapeHtml(std::string_view s);

// Lunghezza in unità UTF-16, quella usata da Telegram per i limiti.
std::size_t lunghezzaUtf16(std::string_view s);

// Arretra "pos" fino all'inizio di un carattere UTF-8, per non spezzarlo.
std::size_t confineUtf8(std::string_view s, std::size_t pos);

// Accorcia a "massimo" unità UTF-16 tagliando tra due parole e aggiungendo "…".
std::string accorcia(std::string_view s, std::size_t massimo);

std::string decodificaBase64(std::string_view s);
std::string sha1(std::string_view s);

}  // namespace leggibot::testo
