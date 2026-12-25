#include "FinestraPrincipale.h"

#include <FL/Fl.H>
#include <FL/Fl_Tile.H>
#include <FL/filename.H>
#include <FL/fl_ask.H>

#include <chrono>
#include <deque>

#include "Archivio.h"
#include "ClientHttp.h"
#include "Date.h"
#include "Errori.h"
#include "FinestraImpostazioni.h"
#include "Messaggi.h"
#include "ServerLlama.h"
#include "Testo.h"

namespace leggibot::ui {

namespace {

constexpr int MASSIMO_ATTI = 500;
constexpr int MASSIMO_REGISTRO = 400000;  // byte: oltre si tolgono le righe più vecchie

#ifdef _WIN32
constexpr const char* PROGRAMMA = "LeggiBot.exe";
#else
constexpr const char* PROGRAMMA = "LeggiBot";
#endif

// FLTK si può usare solo dal thread principale: gli altri mettono qui il lavoro da fare.
std::mutex bloccoCoda;
std::deque<std::function<void()>> coda;

void svuotaCoda(void*) {
    for (;;) {
        std::function<void()> f;
        {
            std::lock_guard l(bloccoCoda);
            if (coda.empty()) return;
            f = std::move(coda.front());
            coda.pop_front();
        }
        f();
    }
}

void nelThreadGrafico(std::function<void()> f) {
    bool primo;
    {
        std::lock_guard l(bloccoCoda);
        primo = coda.empty();
        coda.push_back(std::move(f));
    }
    // Un solo avviso per gruppo: con molte righe la coda di FLTK si riempirebbe.
    if (primo) Fl::awake(svuotaCoda, nullptr);
}

}  // namespace

FinestraPrincipale::FinestraPrincipale(std::filesystem::path cartella)
    : Fl_Double_Window(1040, 720, "LeggiBot"), cartella_(std::move(cartella)), config_(cartella_ / "config.json") {
    constexpr int M = 12, H = 34;
    const int larga = w() - 2 * M;

    // Fila dell'IA locale.
    auto* filaIa = new Fl_Group(M, M, larga, H);
    spia_ = new Fl_Box(FL_OVAL_BOX, M + 4, M + 9, 16, 16, nullptr);
    testoIa_ = new Fl_Box(M + 28, M, larga - 28 - 370, H);
    testoIa_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    avviaIa_ = new Fl_Button(w() - M - 360, M, 115, H, "Avvia IA");
    avviaIa_->tooltip("Avvia llama-server con il modello scelto nelle Impostazioni");
    fermaIa_ = new Fl_Button(w() - M - 240, M, 115, H, "Ferma IA");
    impostazioni_ = new Fl_Button(w() - M - 120, M, 120, H, "Impostazioni");
    filaIa->resizable(testoIa_);
    filaIa->end();

    // Fila dei comandi.
    int y = 2 * M + H;
    auto* filaComandi = new Fl_Group(M, y, larga, H);
    prova_ = new Fl_Button(M, y, 190, H, "Prova senza inviare");
    prova_->tooltip("Raccoglie e riassume le nuove leggi e mostra i messaggi nel registro");
    invia_ = new Fl_Button(M + 198, y, 170, H, "Invia su Telegram");
    invia_->tooltip("Raccoglie, riassume e pubblica sul canale");
    raccogli_ = new Fl_Button(M + 376, y, 130, H, "Solo raccolta");
    raccogli_->tooltip("Scarica le nuove leggi senza riassumerle");
    verifica_ = new Fl_Button(M + 514, y, 180, H, "Verifica collegamenti");
    verifica_->tooltip("Controlla Normattiva, IA e Telegram senza inviare nulla");
    ferma_ = new Fl_Button(M + 702, y, 100, H, "Ferma");
    ferma_->tooltip("Interrompe il lavoro in corso: riprenderà da dove è arrivato");
    auto* vuoto = new Fl_Box(M + 810, y, larga - 810, H);
    filaComandi->resizable(vuoto);
    filaComandi->end();

    y += H + 8;
    situazione_ = new Fl_Box(M, y, larga, 24);
    situazione_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    y += 28;

    // Le tre aree si ridimensionano trascinando i bordi.
    const int alta = h() - y - M, sopra = alta * 6 / 10, sinistra = 400;
    auto* aree = new Fl_Tile(M, y, larga, alta);
    elenco_ = new Fl_Hold_Browser(M, y, sinistra, sopra);
    elenco_->textsize(14);
    auto* destra = new Fl_Group(M + sinistra, y, larga - sinistra, sopra);
    dettaglio_ = new Fl_Text_Display(M + sinistra, y, larga - sinistra, sopra - H - 6);
    dettaglio_->buffer(testoDettaglio_);
    dettaglio_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    dettaglio_->textsize(15);
    apri_ = new Fl_Button(M + sinistra + 4, y + sopra - H - 2, 230, H - 2, "Apri il testo ufficiale");
    auto* vuoto2 = new Fl_Box(M + sinistra + 240, y + sopra - H - 2, larga - sinistra - 240, H - 2);
    destra->resizable(dettaglio_);
    destra->end();
    (void)vuoto2;
    registro_ = new Fl_Text_Display(M, y + sopra, larga, alta - sopra);
    registro_->buffer(testoRegistro_);
    registro_->textfont(FL_COURIER);
    registro_->textsize(13);
    registro_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    aree->end();
    end();
    resizable(aree);
    size_range(860, 520);

    avviaIa_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->avviaIa(); }, this);
    fermaIa_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->fermaIa(); }, this);
    impostazioni_->callback(
        [](Fl_Widget*, void* p) {
            auto* f = static_cast<FinestraPrincipale*>(p);
            if (!modificaImpostazioni(f->config_)) return;
            f->ricarica();
            f->scrivi("Impostazioni salvate." +
                      std::string(f->server_.attivo() ? " Per usare le nuove, ferma e riavvia l'IA." : ""));
        },
        this);
    prova_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->chiedi({"--prova"}, true); }, this);
    invia_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->invia(); }, this);
    raccogli_->callback(
        [](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->chiedi({"--solo-raccolta"}, false); }, this);
    verifica_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->chiedi({"--verifica"}, false); },
                        this);
    ferma_->callback(
        [](Fl_Widget*, void* p) {
            auto* f = static_cast<FinestraPrincipale*>(p);
            if (!f->inAttesaDellIa_.empty()) {
                f->inAttesaDellIa_.clear();
                f->scrivi("Comando annullato.");
                f->aggiornaComandi();
                return;
            }
            f->lavoroFermato_ = true;
            f->lavoro_.ferma();
        },
        this);
    elenco_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->mostraAtto(); }, this);
    apri_->callback(
        [](Fl_Widget*, void* p) {
            const auto& link = static_cast<FinestraPrincipale*>(p)->linkAttuale_;
            // Il link viene dal database: si aprono solo pagine web.
            if (link.rfind("https://", 0) == 0) fl_open_uri(link.c_str());
        },
        this);
    callback([](Fl_Widget* f, void*) { static_cast<FinestraPrincipale*>(f)->chiudi(); });

    ricarica();
    controllo_ = std::thread([this] { controllaIa(); });
}

FinestraPrincipale::~FinestraPrincipale() {
    {
        std::lock_guard l(blocco_);
        fine_ = true;
    }
    sveglia_.notify_all();
    if (controllo_.joinable()) controllo_.join();
    lavoro_.ferma();
    server_.ferma();
    // I lavori rimasti in coda si riferiscono a questa finestra.
    {
        std::lock_guard l(bloccoCoda);
        coda.clear();
    }
    dettaglio_->buffer(nullptr);
    registro_->buffer(nullptr);
}

void FinestraPrincipale::ricarica() {
    conf_.reset();
    try {
        if (std::filesystem::exists(config_)) conf_ = leggiConfigurazione(config_);
        else scrivi("Benvenuto. Apri Impostazioni e indica canale, llama-server e modello.");
    } catch (const std::exception& e) {
        scrivi(e.what());
    }
    {
        std::lock_guard l(blocco_);
        urlIa_ = conf_ ? conf_->urlModello : "";
    }
    sveglia_.notify_all();
    aggiornaElenco();
    aggiornaComandi();
}

void FinestraPrincipale::aggiornaElenco() {
    const int riga = elenco_->value();
    const std::string scelto = riga > 0 ? codici_[static_cast<std::size_t>(riga - 1)] : "";
    elenco_->clear();
    codici_.clear();
    if (!conf_ || !std::filesystem::exists(conf_->database)) {
        situazione_->copy_label("Nessuna legge raccolta finora");
        mostraAtto();
        return;
    }
    try {
        const Archivio db(conf_->database);
        const auto n = db.conteggi();
        const auto u = db.ultimaDataCompletata();
        situazione_->copy_label(("Da riassumere: " + std::to_string(n.scaricati) + "     Da inviare: " +
                                 std::to_string(n.riassunti) + "     Inviate: " + std::to_string(n.inviati) +
                                 "     In errore: " + std::to_string(n.errori) + "     Completato fino al: " +
                                 (u ? date::italiana(date::iso(*u)) : "nessuna data"))
                                    .c_str());
        codici_ = db.elenco(MASSIMO_ATTI);
        for (std::size_t i = 0; i < codici_.size(); ++i) {
            const auto a = db.leggi(codici_[i]);
            const auto s = db.stato(codici_[i]).stato;
            // "@." evita che un titolo con @ venga letto come formattazione.
            const std::string colore = s == Stato::Inviato ? "@C60" : s == Stato::Errore ? "@C1" : "";
            elenco_->add((colore + "@." + messaggi::intestazioneAtto(*a) + "  [" + nomeStato(s) + "]").c_str());
            if (codici_[i] == scelto) elenco_->value(static_cast<int>(i) + 1);
        }
        if (elenco_->value() == 0 && !codici_.empty()) elenco_->value(1);
    } catch (const std::exception& e) {
        scrivi(e.what());
    }
    mostraAtto();
}

void FinestraPrincipale::mostraAtto() {
    linkAttuale_.clear();
    std::string t;
    const int riga = elenco_->value();
    if (conf_ && riga > 0 && static_cast<std::size_t>(riga) <= codici_.size()) {
        try {
            const Archivio db(conf_->database);
            const auto& codice = codici_[static_cast<std::size_t>(riga - 1)];
            const auto a = db.leggi(codice);
            const auto stato = db.stato(codice);
            if (const auto s = db.leggiSintesi(codice)) {
                t = messaggi::senzaTag(messaggi::singolo(*a, *s));
            } else {
                t = messaggi::intestazioneAtto(*a) + "\n" + a->titolo + "\n\nPubblicata il " +
                    date::italiana(a->dataPubblicazione) + "\nIn vigore dal: " +
                    (a->dataVigore ? date::italiana(*a->dataVigore) : "non indicato") + "\n\nNon ancora riassunta.";
            }
            if (!stato.ultimoErrore.empty()) t += "\n\nUltimo errore: " + stato.ultimoErrore;
            linkAttuale_ = a->linkUfficiale;
        } catch (const std::exception& e) {
            t = e.what();
        }
    }
    testoDettaglio_.text(t.c_str());
    dettaglio_->scroll(0, 0);
    linkAttuale_.empty() ? apri_->deactivate() : apri_->activate();
}

void FinestraPrincipale::aggiornaComandi() {
    const bool occupato = lavoro_.attivo() || !inAttesaDellIa_.empty();
    for (auto* b : {prova_, invia_, raccogli_, verifica_}) conf_ && !occupato ? b->activate() : b->deactivate();
    occupato ? ferma_->activate() : ferma_->deactivate();
    occupato ? impostazioni_->deactivate() : impostazioni_->activate();
    server_.attivo() ? fermaIa_->activate() : fermaIa_->deactivate();
    conf_ && !server_.attivo() && ia_ != Ia::Pronta ? avviaIa_->activate() : avviaIa_->deactivate();

    std::string t;
    Fl_Color colore = FL_GRAY;
    switch (ia_) {
        case Ia::Spenta: t = "IA locale spenta"; break;
        case Ia::InAvvio:
            t = "IA locale in avvio: carica il modello, può servire qualche minuto";
            colore = fl_rgb_color(240, 170, 0);
            break;
        case Ia::Pronta:
            t = server_.attivo() ? "IA locale pronta" : "IA locale pronta (avviata fuori da questa finestra)";
            colore = fl_rgb_color(20, 160, 70);
            break;
        case Ia::Errore:
            t = "IA locale non avviata: " + motivoIa_;
            colore = fl_rgb_color(210, 40, 40);
            break;
    }
    testoIa_->copy_label(t.c_str());
    testoIa_->copy_tooltip(t.c_str());
    spia_->color(colore);
    redraw();
}

void FinestraPrincipale::scrivi(const std::string& riga) {
    testoRegistro_.append((riga + "\n").c_str());
    if (testoRegistro_.length() > MASSIMO_REGISTRO)
        testoRegistro_.remove(0, testoRegistro_.line_end(testoRegistro_.length() - MASSIMO_REGISTRO * 3 / 4) + 1);
    registro_->insert_position(testoRegistro_.length());
    registro_->show_insert_position();
}

void FinestraPrincipale::avviaIa() {
    if (!conf_ || server_.attivo()) return;
    motivoIa_.clear();
    iaFermata_ = false;
    try {
        const auto argomenti = llama::argomenti(*conf_);
        std::string comando = "Avvio: \"" + versoUtf8(conf_->programmaServer) + "\"";
        for (const auto& a : argomenti) comando += a.find(' ') == std::string::npos ? " " + a : " \"" + a + "\"";
        scrivi(comando);
        server_.avvia(
            conf_->programmaServer, argomenti,
            [this](const std::string& r) {
                nelThreadGrafico([this, r] {
                    scrivi("[IA] " + r);
                    // Vale il primo errore riconosciuto: i successivi ne sono la conseguenza.
                    if (motivoIa_.empty()) motivoIa_ = llama::spiega(r);
                });
            },
            [this](int codice) { nelThreadGrafico([this, codice] { iaTerminata(codice); }); });
        ia_ = Ia::InAvvio;
    } catch (const std::exception& e) {
        ia_ = Ia::Errore;
        motivoIa_ = e.what();
        scrivi(e.what());
        inAttesaDellIa_.clear();
    }
    aggiornaComandi();
}

void FinestraPrincipale::fermaIa() {
    if (lavoro_.attivo() &&
        fl_choice("LeggiBot sta lavorando e potrebbe usare l'IA. Fermarla lo stesso?", "Annulla", "Ferma l'IA",
                  nullptr) != 1)
        return;
    iaFermata_ = true;
    server_.ferma();
}

void FinestraPrincipale::iaTerminata(int codice) {
    if (server_.attivo()) return;  // nel frattempo è stata riavviata
    if (iaFermata_) {
        ia_ = Ia::Spenta;
        scrivi("IA locale fermata.");
    } else {
        ia_ = Ia::Errore;
        if (motivoIa_.empty())
            motivoIa_ = "llama-server si è chiuso (codice " + std::to_string(codice) + "), vedi il registro";
        scrivi("IA locale non attiva: " + motivoIa_);
        if (!inAttesaDellIa_.empty()) scrivi("Comando annullato: serviva l'IA.");
    }
    inAttesaDellIa_.clear();
    aggiornaComandi();
}

void FinestraPrincipale::controllaIa() {
    ClientHttpPoco http;
    std::unique_lock l(blocco_);
    while (!fine_) {
        const std::string url = urlIa_;
        l.unlock();
        int stato = 0;
        if (!url.empty()) {
            try {
                RichiestaHttp r;
                r.url = url + "/health";
                r.attesa = std::chrono::seconds(2);
                stato = http.esegui(r).stato;
            } catch (const std::exception&) {
                // Non risponde: spento o ancora in avvio.
            }
        }
        nelThreadGrafico([this, stato] { statoIa(stato); });
        l.lock();
        sveglia_.wait_for(l, std::chrono::seconds(2), [&] { return fine_ || urlIa_ != url; });
    }
}

void FinestraPrincipale::statoIa(int http) {
    const auto prima = ia_;
    if (http == 200) {
        ia_ = Ia::Pronta;
    } else if (http == 503) {
        ia_ = Ia::InAvvio;  // llama-server risponde 503 mentre carica il modello
    } else if (ia_ == Ia::Pronta && server_.attivo() && lavoro_.attivo()) {
        // Sotto carico può non rispondere in tempo: finché il programma è vivo resta pronta.
    } else if (ia_ != Ia::Errore) {
        ia_ = server_.attivo() ? Ia::InAvvio : Ia::Spenta;
    }
    if (ia_ != prima) aggiornaComandi();
    if (ia_ == Ia::Pronta && !inAttesaDellIa_.empty()) {
        const auto opzioni = std::move(inAttesaDellIa_);
        inAttesaDellIa_.clear();
        esegui(opzioni);
    }
}

void FinestraPrincipale::chiedi(const std::vector<std::string>& opzioni, bool serveIa) {
    if (!conf_ || lavoro_.attivo()) return;
    if (!serveIa || ia_ == Ia::Pronta) return esegui(opzioni);
    // I riassunti richiedono l'IA: la si accende e il comando parte appena è pronta.
    inAttesaDellIa_ = opzioni.empty() ? std::vector<std::string>{""} : opzioni;
    if (!server_.attivo()) avviaIa();
    if (!inAttesaDellIa_.empty()) scrivi("Aspetto che l'IA sia pronta, poi comincio.");
    aggiornaComandi();
}

void FinestraPrincipale::esegui(const std::vector<std::string>& opzioni) {
    std::vector<std::string> argomenti{"--config", versoUtf8(config_)};
    for (const auto& o : opzioni)
        if (!o.empty()) argomenti.push_back(o);
    lavoroFermato_ = false;
    try {
        lavoro_.avvia(
            cartella_ / PROGRAMMA, argomenti,
            [this](const std::string& r) { nelThreadGrafico([this, r] { scrivi(r); }); },
            [this](int codice) {
                nelThreadGrafico([this, codice] {
                    scrivi(lavoroFermato_  ? "Interrotto: al prossimo avvio riprende da qui."
                           : codice == 0 ? "Finito."
                           : codice == 2 ? "Fermato: c'è qualcosa da correggere, vedi sopra."
                                         : "Finito con qualche problema, vedi sopra.");
                    scrivi("");
                    aggiornaElenco();
                    aggiornaComandi();
                });
            });
    } catch (const std::exception& e) {
        scrivi(e.what());
    }
    aggiornaComandi();
}

void FinestraPrincipale::invia() {
    if (!conf_) return;
    if (conf_->canale.empty() || conf_->canale == "@il_mio_canale")
        return fl_alert("Scrivi prima il tuo canale Telegram nelle Impostazioni.");
    if (leggiToken().empty())
        return fl_alert("Manca la variabile d'ambiente LEGGIBOT_TOKEN con il token del bot.\n"
                        "Dopo averla creata chiudi e riapri questa finestra.");
    if (fl_choice("Le nuove leggi verranno pubblicate su %s, visibili a tutti gli iscritti. Continuare?", "Annulla",
                  "Pubblica", nullptr, conf_->canale.c_str()) == 1)
        chiedi({}, true);
}

void FinestraPrincipale::chiudi() {
    // Esc non chiude: spegnerebbe l'IA per un tasto premuto per sbaglio.
    if (Fl::event() == FL_SHORTCUT && Fl::event_key() == FL_Escape) return;
    if (lavoro_.attivo() && fl_choice("LeggiBot sta lavorando. Chiudere e interrompere? Riprenderà da dove è arrivato.",
                                      "Continua", "Chiudi", nullptr) != 1)
        return;
    hide();
}

}  // namespace leggibot::ui
