// Pagina per scegliere canale e motore dell'IA.
#pragma once
#include <FL/Fl_Box.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "Configurazione.h"

namespace leggibot::ui {

class PaginaImpostazioni : public Fl_Group {
public:
    PaginaImpostazioni(int x, int y, int w, int h, std::filesystem::path config, std::function<void()> salvate);

    void carica();       // rilegge i valori da config.json
    bool modificata() const;
    void aggiornaColori();  // anche lo stato del token

private:
    Fl_Group* scheda(int& y, const char* titolo, const char* descrizione);
    Fl_Input* scritta(int& y, const char* titolo, const char* descrizione);
    Fl_Input* percorso(int& y, const char* titolo, const char* descrizione, const char* finestra, const char* filtro);
    Fl_Int_Input* numero(int& y, const char* titolo, const char* descrizione);
    void sezione(int& y, const char* titolo);
    void salva();
    std::vector<std::string> valori() const;

    std::filesystem::path config_;
    std::function<void()> salvate_;
    std::vector<Fl_Box*> secondari_;
    std::vector<std::string> caricati_;
    bool leggibile_ = true;  // falso se config.json contiene errori
    Fl_Box *token_, *chiave_;
    void mostraMotore();  // solo i campi del motore scelto
    Fl_Choice* motore_;
    std::vector<Fl_Group*> schedeLocali_, schedeCluster_;
    Fl_Input *canale_, *server_, *modello_, *urlCluster_, *modelloCluster_;
    Fl_Int_Input *contesto_, *attesa_;
};

}  // namespace leggibot::ui
