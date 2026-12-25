// Sommari della Gazzetta Ufficiale: serie da scaricare, filtri per serie, tipo e regione, elenco e dettaglio.
#pragma once
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include <functional>
#include <string>
#include <vector>

#include "Archivio.h"
#include "Configurazione.h"

namespace leggibot::ui {

class TabellaGazzetta;

class PaginaGazzetta : public Fl_Group {
public:
    struct Azioni {
        std::function<const Configurazione*()> configurazione;  // nullptr se manca o non è valida
        // Serie da leggere e, tra queste, da inviare su Telegram.
        std::function<void(const std::vector<std::string>&, const std::vector<std::string>&)> scegliSerie;
        std::function<void()> scarica;
        std::function<void(int)> invia;  // riceve quanti atti sono in attesa
        std::function<bool(const std::string&)> riassunta;  // il codice è tra le leggi raccolte
        std::function<void(const std::string&)> apri;       // lo mostra nella pagina Leggi
        std::function<void(const std::string&)> errore;
    };
    PaginaGazzetta(int x, int y, int w, int h, Azioni azioni);
    void carica();
    void occupata(bool lavoroInCorso);
    void aggiornaColori();

private:
    void salvaScelte(Fl_Widget* cambiata);
    void mostraScelta();
    void azzera();

    Azioni azioni_;
    bool occupata_ = false;
    std::vector<VoceGazzetta> voci_;
    std::vector<std::string> tipi_;
    int inAttesa_ = 0;
    std::vector<Fl_Check_Button*> serie_, telegram_;
    Fl_Box *riepilogo_, *fonte_;
    Fl_Choice *filtroSerie_, *filtroTipo_, *filtroRegione_;
    Fl_Button *scarica_, *invia_, *testoUfficiale_, *riassunto_;
    TabellaGazzetta* tabella_;
    Fl_Text_Buffer testo_, stile_;
    Fl_Text_Display* dettaglio_;
};

}  // namespace leggibot::ui
