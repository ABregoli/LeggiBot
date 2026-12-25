// Ordine delle leggi per entrata in vigore. Usa solo la data fornita da Normattiva: se manca, resta mancante.
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "Date.h"
#include "Modelli.h"

namespace leggibot::calendario {

struct Voce {
    std::string codice, atto, titolo;  // atto: es. "Legge 21/12/2026, n. 235"
    std::optional<date::Giorno> vigore;
};

Voce voce(const Atto& a);
// Prima quelle che devono ancora entrare in vigore, dalla più vicina; poi quelle già in vigore,
// dalla più recente; in fondo quelle senza data. Chi entra in vigore oggi è già in vigore.
void ordina(std::vector<Voce>& voci, date::Giorno oggi);
bool futura(const Voce& v, date::Giorno oggi);
std::string quando(const std::optional<date::Giorno>& vigore, date::Giorno oggi);  // es. "tra 3 giorni"

// Frasi dell'atto che danno ad alcune disposizioni una decorrenza diversa da quella generale,
// copiate dal testo così come sono.
std::vector<std::string> decorrenzeParticolari(const Atto& a);

}  // namespace leggibot::calendario
