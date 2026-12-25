// Invio degli atti della Gazzetta, dai soli dati del sommario: nessun riassunto.
#pragma once
#include "Archivio.h"
#include "Configurazione.h"
#include "Pubblicatore.h"

namespace leggibot {

struct EsitoInvioGazzetta {
    int inviati = 0;
    bool problemi = false;
};

// Invia ciò che è in attesa, un numero alla volta dal più vecchio. Oltre la soglia del riepilogo
// gli atti di un numero vengono raggruppati in pochi messaggi.
EsitoInvioGazzetta inviaGazzetta(const Configurazione& c, Archivio& archivio, IPubblicatore& canale);

}  // namespace leggibot
