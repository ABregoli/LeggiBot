// Composizione dei messaggi in HTML per Telegram.
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "Modelli.h"

namespace leggibot::messaggi {

// Limite di Telegram, misurato sul testo visibile (senza i tag).
constexpr std::size_t LIMITE_TELEGRAM = 4096;

std::string intestazioneAtto(const Atto& a);  // es. "Legge 21/12/2026, n. 235"
std::string singolo(const Atto& a, const Sintesi& s);

struct Riepilogo {
    std::string html;
    std::vector<std::string> codici;  // atti contenuti in questo messaggio
};
// Divide in più messaggi se serve: ogni atto sta per intero in uno solo.
std::vector<Riepilogo> riepiloghi(const std::vector<Atto>& atti, std::size_t limite = LIMITE_TELEGRAM);

std::string senzaTag(const std::string& html);  // testo visibile, per lo schermo e per i limiti
std::size_t lunghezzaVisibile(const std::string& html);

}  // namespace leggibot::messaggi
