// Coordina una esecuzione completa: raccolta, sintesi, invio, avanzamento della data.
#pragma once
#include <functional>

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

    // Avvisa quando comincia un riassunto: numero d'ordine e quanti ne servono in tutto.
    void segui(std::function<void(int, int)> f) { suRiassunto_ = std::move(f); }

    void raccogli(date::Giorno oggi, Resoconto& r);
    void lavora(Resoconto& r);
    void avanzaData(date::Giorno oggi);
    Resoconto esegui(date::Giorno oggi);

private:
    enum class EsitoInvio { Inviato, Rifiutato, Fermati };

    void inviaRiepilogo(const std::vector<std::string>& codici, Resoconto& r);
    /**
     * @brief Sceglie il messaggio di un atto: all'ultimo tentativo solo titolo e link.
     * @param a Atto da inviare.
     * @param s Sintesi pronta.
     * @return Messaggio in HTML.
     */
    std::string componi(const Atto& a, Sintesi s) const;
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
    std::function<void(int, int)> suRiassunto_;
    int riassunto_ = 0, daRiassumere_ = 0;
};

}  // namespace leggibot
