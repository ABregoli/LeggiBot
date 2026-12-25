// Coordina una esecuzione completa: raccolta, sintesi, invio, avanzamento della data.
#pragma once
#include "Archivio.h"
#include "Configurazione.h"
#include "Date.h"
#include "IFonteAtti.h"
#include "Pubblicatore.h"
#include "Sintetizzatore.h"

namespace leggibot {

struct Periodo {
    date::Giorno da, a;
};

// Dal giorno dopo l'ultimo completato a oggi, ricontrollando sempre gli ultimi giorni.
Periodo periodoDaLeggere(date::Giorno ultimaCompletata, date::Giorno oggi, int ricontrollo);

struct Resoconto {
    int nuovi = 0;
    int riassunti = 0;
    int inviati = 0;
    bool problemi = false;
};

class Motore {
public:
    Motore(const Configurazione& c, IFonteAtti& fonte, Archivio& archivio, ISintetizzatore& ia, IPubblicatore& canale);

    void raccogli(date::Giorno oggi, Resoconto& r);
    void lavora(Resoconto& r);
    void avanzaData(date::Giorno oggi);
    Resoconto esegui(date::Giorno oggi);

private:
    enum class EsitoInvio { Inviato, Rifiutato, Fermati };

    void inviaRiepilogo(const std::vector<std::string>& codici, Resoconto& r);
    bool preparaSintesi(const Atto& a, Resoconto& r);
    EsitoInvio invia(const std::string& genere, const std::string& html, const std::vector<std::string>& codici,
                     Resoconto& r);

    const Configurazione& conf_;
    IFonteAtti& fonte_;
    Archivio& archivio_;
    ISintetizzatore& ia_;
    IPubblicatore& canale_;

    // Primo giorno del periodo per cui la raccolta NON è completa.
    std::optional<date::Giorno> primoIncompleto_;
    std::optional<bool> iaAttiva_;
};

}  // namespace leggibot
