// Finestra principale: comandi, IA locale, elenco delle leggi e registro.
#pragma once
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include <condition_variable>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "Configurazione.h"
#include "Processo.h"

namespace leggibot::ui {

class FinestraPrincipale : public Fl_Double_Window {
public:
    // "cartella" contiene LeggiBot e config.json.
    explicit FinestraPrincipale(std::filesystem::path cartella);
    ~FinestraPrincipale() override;

private:
    enum class Ia { Spenta, InAvvio, Pronta, Errore };

    void ricarica();         // rilegge config.json
    void aggiornaElenco();   // rilegge il database
    void mostraAtto();
    void aggiornaComandi();
    void scrivi(const std::string& riga);

    void avviaIa();
    void fermaIa();
    void iaTerminata(int codice);
    void controllaIa();      // corpo del thread che interroga llama-server
    void statoIa(int http);  // risposta di /health, 0 se non risponde

    void chiedi(const std::vector<std::string>& opzioni, bool serveIa);
    void esegui(const std::vector<std::string>& opzioni);
    void invia();
    void chiudi();

    std::filesystem::path cartella_, config_;
    std::optional<Configurazione> conf_;
    std::vector<std::string> codici_;
    std::string linkAttuale_;

    Ia ia_ = Ia::Spenta;
    std::string motivoIa_;
    bool iaFermata_ = false, lavoroFermato_ = false;
    std::vector<std::string> inAttesaDellIa_;  // comando da eseguire quando l'IA è pronta

    Fl_Box *spia_, *testoIa_, *situazione_;
    Fl_Button *avviaIa_, *fermaIa_, *prova_, *invia_, *raccogli_, *verifica_, *ferma_, *impostazioni_, *apri_;
    Fl_Hold_Browser* elenco_;
    Fl_Text_Buffer testoDettaglio_, testoRegistro_;
    Fl_Text_Display *dettaglio_, *registro_;

    Processo server_, lavoro_;

    std::mutex blocco_;
    std::condition_variable sveglia_;
    std::string urlIa_;
    bool fine_ = false;
    std::thread controllo_;
};

}  // namespace leggibot::ui
