// Calendario delle entrate in vigore: mese a sinistra, leggi in ordine di data a destra.
#pragma once
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include <functional>
#include <string>
#include <vector>

#include "Calendario.h"

namespace leggibot::ui {

class Mese;
class TabellaVigore;

class PaginaCalendario : public Fl_Group {
public:
    // "leggi" restituisce tutte le leggi raccolte, "apri" ne mostra una nella pagina Leggi.
    PaginaCalendario(int x, int y, int w, int h, std::function<std::vector<Atto>()> leggi,
                     std::function<void(const std::string&)> apri);
    void carica();
    void aggiornaColori();

private:
    void mostraScelta();
    void scegliGiorno(date::Giorno g);

    std::function<std::vector<Atto>()> leggi_;
    std::function<void(const std::string&)> apri_;
    std::vector<calendario::Voce> voci_;
    std::vector<std::vector<std::string>> particolari_;  // decorrenze diverse, per ogni voce
    Fl_Box* riepilogo_;
    Mese* mese_;
    TabellaVigore* tabella_;
    Fl_Text_Buffer testo_, stile_;
    Fl_Text_Display* dettaglio_;
    Fl_Button* mostra_;
};

}  // namespace leggibot::ui
