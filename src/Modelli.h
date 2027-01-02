// Strutture dati condivise tra i moduli.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace leggibot {

// Un articolo o un allegato dell'atto.
struct Parte {
    std::string genere;     // "articolo" oppure "allegato"
    std::string etichetta;  // es. "Art. 2"
    std::string rubrica;    // titolo dell'articolo, può mancare
    std::string testo;
};

struct Atto {
    std::string codice;  // codice redazionale, es. 26G00253: è l'identificativo univoco
    std::string tipo;    // LEGGE, DECRETO-LEGGE, DECRETO LEGISLATIVO
    std::string numero;
    std::string dataAtto;            // AAAA-MM-GG
    std::string titolo;
    std::string dataPubblicazione;   // AAAA-MM-GG
    std::optional<std::string> dataVigore;
    std::string urn;
    std::string linkUfficiale;    // Gazzetta Ufficiale
    std::string linkNormattiva;
    std::string fonte = "Normattiva";  // da dove viene il testo
    std::vector<Parte> parti;
};

enum class Stato { Scaricato, Riassunto, Inviato, Errore };
enum class Fase { Nessuna, Sintesi, Invio };

struct StatoAtto {
    Stato stato = Stato::Scaricato;
    Fase faseErrore = Fase::Nessuna;
    int tentativi = 0;
    std::string ultimoErrore;
};

struct Sintesi {
    std::vector<std::string> cosaCambia;  // da 1 a 3 righe
    std::string perChi;
    std::string daQuando;
    std::string tema;
    std::vector<std::string> attiModificati;
    std::vector<std::string> valoriNonTrovati;  // non vuoto = "da verificare"
    std::string modello;
    bool disponibile = true;  // false: l'IA ha fallito troppe volte

    bool daVerificare() const { return !valoriNonTrovati.empty(); }
};

}  // namespace leggibot
