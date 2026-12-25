// Composizione dei messaggi in HTML per Telegram.
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "FonteGazzetta.h"
#include "Modelli.h"

namespace leggibot::messaggi {

// Limite di Telegram, misurato sul testo visibile (senza i tag).
constexpr std::size_t LIMITE_TELEGRAM = 4096;

std::string intestazioneAtto(const Atto& a);  // es. "Legge 21/12/2026, n. 235"
// Hashtag presi da elenchi fissi: chi legge il canale li tocca per filtrare. Tipo e regioni, senza il tema.
// La regione c'è solo se il titolo dell'atto la nomina ("Regione Lazio").
std::vector<std::string> hashtagAtto(const Atto& a);
std::string elencoHashtag(const std::vector<std::string>& temi);  // testo semplice, da fissare nel canale
std::string singolo(const Atto& a, const Sintesi& s);

struct Riepilogo {
    std::string html;
    std::vector<std::string> codici;  // atti contenuti in questo messaggio
};
// Divide in più messaggi se serve: ogni atto sta per intero in uno solo.
std::vector<Riepilogo> riepiloghi(const std::vector<Atto>& atti, std::size_t limite = LIMITE_TELEGRAM);

// Atti della Gazzetta: titolo, oggetto e link del sommario, senza riassunto. Del Foglio delle inserzioni si
// omettono l'oggetto e le eredità, che contengono nomi di persone private: si leggono sul sito ufficiale.
std::string voceGazzetta(const VoceGazzetta& v);
std::vector<Riepilogo> riepiloghiGazzetta(const NumeroGazzetta& n, std::size_t limite = LIMITE_TELEGRAM);

std::string senzaTag(const std::string& html);  // testo visibile, per lo schermo e per i limiti
std::size_t lunghezzaVisibile(const std::string& html);

}  // namespace leggibot::messaggi
