// Finestra principale: comandi, IA locale, elenco delle leggi e registro.
#pragma once
#include <FL/AB_Nav_Bar.H>
#include <FL/AB_Toast.H>
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "Avanzamento.h"
#include "Configurazione.h"
#include "PaginaCalendario.h"
#include "PaginaGazzetta.h"
#include "PaginaImpostazioni.h"
#include "Processo.h"

namespace leggibot::ui {

class TabellaLeggi;
class Icona;
class Barra;

class FinestraPrincipale : public Fl_Double_Window {
public:
    // "cartella" contiene LeggiBot e config.json.
    explicit FinestraPrincipale(std::filesystem::path cartella);
    ~FinestraPrincipale() override;

private:
    enum class Ia { Spenta, InAvvio, Pronta, Errore };

    void creaSchedaIa(int x, int y, int w);
    Fl_Group* creaPaginaLeggi(int x, int y, int w, int h);
    Fl_Group* creaPaginaRegistro(int x, int y, int w, int h);
    void aggiornaColori();
    void vaiA(int voce);
    void avvisa(AB_Toast::Type tipo, const std::string& titolo, const std::string& testo);

    void ricarica();         // rilegge config.json
    void mostraAvanzamento(const std::optional<Avanzamento>& a);  // vuoto: nasconde la scheda
    void scriviAvanzamento();                                     // testi, aggiornati ogni secondo
    void aggiornaElenco();   // rilegge il database
    void mostraAtto();
    std::vector<Atto> tutteLeLeggi();
    void apriLegge(const std::string& codice);  // la sceglie nella pagina Leggi
    void aggiornaComandi();
    void scrivi(const std::string& riga);

    bool iaDaConfigurare() const;  // mancano llama-server o il modello
    std::string caricamento() const;  // da quanto si carica il modello
    bool usaCluster() const;
    bool portaContesa() const;
    void avviaIa();
    void fermaIa();
    void iaTerminata(int codice);
    void controllaIa();      // corpo del thread che interroga llama-server
    void statoIa(int http);  // risposta di /health, 0 se non risponde

    void chiedi(const std::vector<std::string>& opzioni, bool serveIa);
    void esegui(const std::vector<std::string>& opzioni);
    /**
     * @brief Scarica le leggi nuove all'apertura e poi ogni 4 ore, senza riassumere né inviare.
     */
    void raccoltaAutomatica();
    /**
     * @brief Aggiorna l'elenco se il database è cambiato, anche per opera di LeggiBot avviato altrove.
     */
    void controllaDatabase();
    bool puoInviare();  // canale e token presenti, altrimenti lo spiega
    void invia();
    void inviaGazzetta(int inAttesa);
    void chiudi();

    static const Fl_Timeout_Handler OGNI_MINUTO;
    std::filesystem::path cartella_, config_;
    std::optional<Configurazione> conf_;
    std::vector<std::string> codici_;
    std::string linkAttuale_;

    Ia ia_ = Ia::Spenta;
    std::string motivoIa_;
    std::chrono::steady_clock::time_point inizioAvvio_;
    std::string bilancio_;  // riga finale di LeggiBot: atti nuovi, riassunti, inviati
    unsigned long contatoreDatabase_ = 0;  // stato del database quando è stato letto l'elenco
    std::optional<std::chrono::steady_clock::time_point> ultimaRaccolta_;
    bool giaInEsecuzione_ = false;  // LeggiBot è al lavoro fuori da questa finestra
    bool iaFermata_ = false, lavoroFermato_ = false;
    std::vector<std::string> inAttesaDellIa_;  // comando da eseguire quando l'IA è pronta

    AB_Nav_Bar* barra_;
    int voceLeggi_ = 0, voceGazzetta_ = 0, voceCalendario_ = 0, voceRegistro_ = 0, voceImpostazioni_ = 0;
    PaginaGazzetta* gazzetta_ = nullptr;
    PaginaCalendario* calendario_;
    PaginaImpostazioni* impostazioni_;

    Icona* spia_;
    Fl_Box *testoIa_, *situazione_, *attivita_;
    Fl_Button *interruttoreIa_, *prova_, *invia_, *raccogli_, *verifica_, *ferma_, *apri_;
    Fl_Group *paginaLeggi_, *aree_, *schedaAvanzamento_;
    Fl_Box *avanzaTitolo_, *avanzaConto_, *avanzaFase_, *avanzaTempo_, *avanzaPercento_;
    Barra* barraAvanzamento_;
    std::optional<Avanzamento> avanzamento_;
    Fl_Timeout_Handler battito_ = nullptr;
    std::chrono::steady_clock::time_point inizioAtto_, ultimoAvanzamento_;
    TabellaLeggi* elenco_;
    Fl_Text_Buffer testoDettaglio_, stileDettaglio_, testoRegistro_;
    Fl_Text_Display *dettaglio_, *registro_;

    Processo server_, lavoro_;

    std::mutex blocco_;
    std::condition_variable sveglia_;
    std::string urlIa_;
    bool iaCluster_ = false;  // come urlIa_
    bool fine_ = false;
    std::thread controllo_;
};

}  // namespace leggibot::ui
