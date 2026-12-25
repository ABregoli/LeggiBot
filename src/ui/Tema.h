// Aspetto Windows 11: colori chiari o scuri come nelle impostazioni di Windows.
#pragma once
#include <FL/Fl_Window.H>

namespace leggibot::ui::tema {

// Da chiamare prima di creare le finestre.
void prepara();
// Rilegge la scelta di Windows. Restituisce true se i colori sono cambiati.
bool aggiorna();
bool scuro();
// La barra del titolo è disegnata da Windows, a parte.
void barraDelTitolo(Fl_Window& finestra);

Fl_Color attenuato();  // per i testi secondari
Fl_Color verde();
Fl_Color ambra();
Fl_Color rosso();
Fl_Color accento();

}  // namespace leggibot::ui::tema
