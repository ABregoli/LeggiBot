#include "FinestraPrincipale.h"

#include <FL/AB_Table.H>
#include <FL/Fl.H>
#include <FL/Fl_Tile.H>
#include <FL/filename.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <utility>

#include "Archivio.h"
#include "ClientHttp.h"
#include "Date.h"
#include "Errori.h"
#include "Messaggi.h"
#include "ServerLlama.h"
#include "Sintetizzatore.h"
#include "Tema.h"
#include "Testo.h"
#include "Token.h"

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

constexpr int M = 20, H = 34;  // margine e altezza dei pulsanti
constexpr int LARGA_BARRA = 190;

// Nelle etichette di FLTK la chiocciola introduce un simbolo: raddoppiata resta una chiocciola.
std::string etichetta(std::string t) { return testo::sostituisci(std::move(t), "@", "@@"); }

// Il selettore di emoji serve a Telegram: sullo schermo comparirebbe come un quadratino.
std::string senzaSelettori(std::string t) { return testo::sostituisci(std::move(t), "\xEF\xB8\x8F", ""); }

Fl_Box* titoloPagina(int x, int y, int w, const char* testo) {
    auto* t = new Fl_Box(x, y, w, 36, testo);
    t->labelsize(24);
    t->labelfont(FL_BOLD);
    t->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    return t;
}

const char* statoPerEsteso(Stato s) {
    switch (s) {
        case Stato::Scaricato: return "Da riassumere";
        case Stato::Riassunto: return "Da inviare";
        case Stato::Inviato: return "Inviata";
        default: return "Errore";
    }
}

// Il testo visibile del messaggio e, carattere per carattere, il suo stile: B grassetto, A normale.
std::pair<std::string, std::string> conStile(const std::string& html) {
    std::string testo, stile;
    char corrente = 'A';
    for (std::size_t i = 0; i < html.size();) {
        const std::string segno = corrente == 'A' ? "<b>" : "</b>";
        const auto fine = std::min(html.find(segno, i), html.size());
        const auto pezzo = messaggi::senzaTag(html.substr(i, fine - i));
        testo += pezzo;
        stile += std::string(pezzo.size(), corrente);
        i = fine + segno.size();
        corrente = corrente == 'A' ? 'B' : 'A';
    }
    return {testo, stile};
}

constexpr int ALTA_AVANZAMENTO = 100;

std::string durata(long long secondi) {
    if (secondi < 60) return std::to_string(secondi) + " s";
    const auto minuti = secondi / 60;
    if (minuti < 60) return std::to_string(minuti) + " min " + std::to_string(secondi % 60) + " s";
    return std::to_string(minuti / 60) + " h " + std::to_string(minuti % 60) + " min";
}

// Una stima non merita i secondi.
std::string durataStimata(long long secondi) {
    if (secondi < 60) return "meno di un minuto";
    const auto minuti = (secondi + 30) / 60;
    if (minuti < 60) return "circa " + std::to_string(minuti) + " min";
    return "circa " + std::to_string(minuti / 60) + " h " + std::to_string(minuti % 60) + " min";
}

std::string conPunti(int n) {
    auto s = std::to_string(n);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<std::size_t>(i), ".");
    return s;
}

std::string conVirgola(double v) {
    const auto decimi = static_cast<int>(v * 10 + 0.5);
    return std::to_string(decimi / 10) + "," + std::to_string(decimi % 10);
}

Fl_Text_Display::Style_Table_Entry STILI[] = {
    {FL_FOREGROUND_COLOR, FL_HELVETICA, 14, 0, 0},
    {FL_FOREGROUND_COLOR, FL_HELVETICA_BOLD, 14, 0, 0},
};

}  // namespace

// Icona colorata: la forma cambia insieme al colore, così lo stato si capisce anche senza distinguere i colori.
class Icona : public Fl_Widget {
public:
    Icona(int x, int y, int lato) : Fl_Widget(x, y, lato, lato) {}
    void imposta(AB_Icon icona, Fl_Color colore) {
        icona_ = icona;
        color(colore);
        redraw();
    }

private:
    void draw() override {
        fl_rectf(x(), y(), w(), h(), FL_BACKGROUND2_COLOR);
        ab_draw_icon(icona_, x(), y(), w(), color(), FL_BACKGROUND2_COLOR);
    }
    AB_Icon icona_ = AB_ICON_POWER;
};

class Barra : public Fl_Widget {
public:
    Barra(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {}
    void percento(int p) {
        if (p == percento_) return;
        percento_ = p;
        redraw();
    }

private:
    void draw() override {
        fl_rectf(x(), y(), w(), h(), fl_color_average(FL_FOREGROUND_COLOR, FL_BACKGROUND2_COLOR, 0.15f));
        fl_rectf(x(), y(), w() * percento_ / 100, h(), tema::accento());
    }
    int percento_ = 0;
};

class TabellaLeggi : public AB_Table {
public:
    enum Colonna { Atto, Pubblicata, Condizione, Titolo };

    TabellaLeggi(int x, int y, int w, int h) : AB_Table(x, y, w, h) {
        add_column("Atto", 185);
        add_column("Pubblicata", 95, DATE);
        column_align(Pubblicata, FL_ALIGN_LEFT);
        add_column("Stato", 110);
        add_column("Titolo", 420);
        filters_visible(0);
        multi_select(0);
        empty_text = "Nessuna legge raccolta finora";
        count_text = "%d di %d";
    }
    void aggiungi(const leggibot::Atto& a, Stato s) {
        const int r = add_row();
        cell(r, Atto, messaggi::intestazioneAtto(a).c_str());
        cell(r, Pubblicata, date::italiana(a.dataPubblicazione).c_str());
        cell(r, Condizione, statoPerEsteso(s));
        cell(r, Titolo, a.titolo.c_str());
        stati_.push_back(s);
    }
    void svuota() {
        clear_rows();
        stati_.clear();
    }

private:
    void draw_cell(int riga, int colonna, int x, int y, int w, int h, int scelta) override {
        if (colonna == Condizione) {
            const Stato s = stati_[static_cast<std::size_t>(riga)];
            fl_color(s == Stato::Inviato ? tema::verde()
                     : s == Stato::Errore ? tema::rosso()
                     : s == Stato::Riassunto ? tema::accento()
                                             : tema::attenuato());
        }
        AB_Table::draw_cell(riga, colonna, x, y, w, h, scelta);
    }
    std::vector<Stato> stati_;
};

// Un controllo al minuto basta: così parte anche dopo la prima configurazione.
const Fl_Timeout_Handler FinestraPrincipale::OGNI_MINUTO = [](void* p)
{
    static_cast<FinestraPrincipale*>(p)->raccoltaAutomatica();
    Fl::repeat_timeout(60, OGNI_MINUTO, p);
};

FinestraPrincipale::FinestraPrincipale(std::filesystem::path cartella)
    : Fl_Double_Window(1120, 740, "LeggiBot"), cartella_(std::move(cartella)), config_(cartella_ / "config.json") {
    AB_Toast::window(this);

    barra_ = new AB_Nav_Bar(0, 0, LARGA_BARRA, h());
    barra_->title("LeggiBot");
    const int x = LARGA_BARRA, larga = w() - LARGA_BARRA;
    auto* contenuto = new Fl_Group(x, 0, larga, h());
    creaSchedaIa(x + M, 14, larga - 2 * M);
    constexpr int Y = 90;
    auto* pagine = new Fl_Group(x, Y, larga, h() - Y);
    auto* leggi = creaPaginaLeggi(x, Y, larga, h() - Y);
    PaginaGazzetta::Azioni azioni;
    azioni.configurazione = [this] { return conf_ ? &*conf_ : nullptr; };
    azioni.scegliSerie = [this](const std::vector<std::string>& serie, const std::vector<std::string>& telegram) {
        try {
            salvaSerieGazzetta(config_, serie, telegram);
        } catch (const std::exception& e) {
            scrivi(e.what());
            avvisa(AB_Toast::FAILURE, "Scelta non salvata", e.what());
        }
        ricarica();
    };
    azioni.scarica = [this] { chiedi({"--gazzetta"}, false); };
    azioni.invia = [this](int inAttesa) { inviaGazzetta(inAttesa); };
    azioni.riassunta = [this](const std::string& c) {
        return std::find(codici_.begin(), codici_.end(), c) != codici_.end();
    };
    azioni.apri = [this](const std::string& c) { apriLegge(c); };
    azioni.errore = [this](const std::string& e) { scrivi(e); };
    gazzetta_ = new PaginaGazzetta(x, Y, larga, h() - Y, std::move(azioni));
    calendario_ = new PaginaCalendario(
        x, Y, larga, h() - Y, [this] { return tutteLeLeggi(); }, [this](const std::string& c) { apriLegge(c); });
    auto* registro = creaPaginaRegistro(x, Y, larga, h() - Y);
    impostazioni_ = new PaginaImpostazioni(x, Y, larga, h() - Y, config_, [this] {
        ricarica();
        try {
            if (!usaCluster() && !iaDaConfigurare()) llama::argomenti(*conf_);
        } catch (const std::exception& e) {
            AB_Toast::notify(AB_Toast::WARNING, "Salvate, ma l'IA non può partire", e.what(), 15);
            return;
        }
        avvisa(AB_Toast::SUCCESS, "Impostazioni salvate",
               server_.attivo() && !usaCluster() ? "Per usare le nuove, ferma e riavvia l'IA." : "");
    });
    pagine->end();
    contenuto->resizable(pagine);
    contenuto->end();

    voceLeggi_ = barra_->add("Leggi", AB_ICON_FILE, leggi);
    voceGazzetta_ = barra_->add("Gazzetta", AB_ICON_SEARCH, gazzetta_);
    voceCalendario_ = barra_->add("Calendario", AB_ICON_CALENDAR, calendario_);
    voceRegistro_ = barra_->add("Registro", AB_ICON_TABLE, registro);
    voceImpostazioni_ = barra_->add_footer("Impostazioni", AB_ICON_SETTINGS, impostazioni_);
    barra_->content(contenuto);
    barra_->callback(
        [](Fl_Widget*, void* p) {
            auto* f = static_cast<FinestraPrincipale*>(p);
            f->vaiA(f->barra_->value());
        },
        this);
    end();
    resizable(contenuto);
    size_range(1020, 640);
    callback([](Fl_Widget* f, void*) { static_cast<FinestraPrincipale*>(f)->chiudi(); });

    aggiornaColori();
    impostazioni_->carica();
    ricarica();
    if (!std::filesystem::exists(config_)) vaiA(voceImpostazioni_);
    controllo_ = std::thread([this] { controllaIa(); });
    Fl::add_timeout(1, OGNI_MINUTO, this);
}

void FinestraPrincipale::creaSchedaIa(int x, int y, int w) {
    auto* g = new Fl_Group(x, y, w, 62);
    g->box(AB_UP_BOX);
    g->color(FL_BACKGROUND2_COLOR);
    spia_ = new Icona(x + 16, y + 19, 24);
    testoIa_ = new Fl_Box(x + 54, y + 6, w - 54 - 150, 50);
    testoIa_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP | FL_ALIGN_CLIP);
    interruttoreIa_ = new Fl_Button(x + w - 136, y + 14, 120, H);
    interruttoreIa_->callback(
        [](Fl_Widget*, void* p) {
            auto* f = static_cast<FinestraPrincipale*>(p);
            f->server_.attivo() ? f->fermaIa() : f->avviaIa();
        },
        this);
    g->resizable(testoIa_);
    g->end();
}

Fl_Group* FinestraPrincipale::creaPaginaLeggi(int x, int y, int w, int h) {
    auto* pagina = new Fl_Group(x, y, w, h);
    const int fondo = y + h, larga = w - 2 * M;
    x += M;
    titoloPagina(x, y, 110, "Leggi");
    situazione_ = new Fl_Box(x + 110, y + 4, larga - 110, 30);
    situazione_->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    y += 44;

    auto* fila = new Fl_Group(x, y, larga, H);
    int px = x;
    const auto pulsante = [&](int l, const char* testo, const char* aiuto) {
        auto* b = new Fl_Button(px, y, l, H, testo);
        b->tooltip(aiuto);
        px += l + 8;
        return b;
    };
    invia_ = pulsante(160, "Invia su Telegram", "Raccoglie, riassume e pubblica sul canale");
    invia_->color(FL_SELECTION_COLOR);
    invia_->labelcolor(FL_WHITE);
    prova_ = pulsante(170, "Prova senza inviare",
                      "Raccoglie e riassume le nuove leggi e mostra i messaggi nel registro");
    raccogli_ = pulsante(130, "Solo raccolta", "Scarica le nuove leggi senza riassumerle");
    verifica_ = pulsante(170, "Verifica collegamenti", "Controlla Normattiva, Gazzetta, IA e Telegram senza inviare nulla");
    ferma_ = pulsante(90, "Ferma", "Interrompe il lavoro in corso: riprenderà da dove è arrivato");
    fila->resizable(new Fl_Box(px, y, x + larga - px, H));
    fila->end();
    y += H + 12;

    // Compare solo mentre l'IA riassume e prende spazio alla tabella.
    schedaAvanzamento_ = new Fl_Group(x, y, larga, ALTA_AVANZAMENTO - 12);
    schedaAvanzamento_->box(AB_UP_BOX);
    schedaAvanzamento_->color(FL_BACKGROUND2_COLOR);
    const auto scritta = [&](int sx, int sy, int l, int a, Fl_Align lato) {
        auto* b = new Fl_Box(sx, sy, l, a);
        b->align(lato | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
        return b;
    };
    avanzaTitolo_ = scritta(x + 14, y + 8, larga - 200, 24, FL_ALIGN_LEFT);
    avanzaTitolo_->labelfont(FL_BOLD);
    avanzaConto_ = scritta(x + larga - 174, y + 8, 160, 24, FL_ALIGN_RIGHT);
    barraAvanzamento_ = new Barra(x + 16, y + 41, larga - 90, 6);
    avanzaPercento_ = scritta(x + larga - 64, y + 32, 50, 24, FL_ALIGN_RIGHT);
    avanzaFase_ = scritta(x + 14, y + 56, larga - 340, 24, FL_ALIGN_LEFT);
    avanzaTempo_ = scritta(x + larga - 324, y + 56, 310, 24, FL_ALIGN_RIGHT);
    schedaAvanzamento_->resizable(barraAvanzamento_);
    schedaAvanzamento_->end();
    schedaAvanzamento_->hide();

    // Il bordo tra tabella e dettaglio si trascina.
    const int alta = fondo - 40 - y, sinistra = larga * 54 / 100;
    auto* aree = new Fl_Tile(x, y, larga, alta);
    auto* aSinistra = new Fl_Group(x, y, sinistra, alta);
    elenco_ = new TabellaLeggi(x, y, sinistra - 6, alta);
    aSinistra->resizable(elenco_);
    aSinistra->end();
    auto* aDestra = new Fl_Group(x + sinistra, y, larga - sinistra, alta);
    const int dx = x + sinistra + 6, dl = larga - sinistra - 6;
    auto* scheda = new Fl_Group(dx, y, dl, alta);
    scheda->box(AB_UP_BOX);
    scheda->color(FL_BACKGROUND2_COLOR);
    dettaglio_ = new Fl_Text_Display(dx + 10, y + 10, dl - 14, alta - H - 30);
    dettaglio_->box(FL_FLAT_BOX);
    dettaglio_->buffer(testoDettaglio_);
    dettaglio_->highlight_data(&stileDettaglio_, STILI, 2, 'A', nullptr, nullptr);
    dettaglio_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    auto* sotto = new Fl_Group(dx + 14, y + alta - H - 12, dl - 28, H);
    apri_ = new Fl_Button(dx + 14, sotto->y(), 190, H, "Apri il testo ufficiale");
    sotto->resizable(new Fl_Box(dx + 210, sotto->y(), dl - 224, H));
    sotto->end();
    scheda->resizable(dettaglio_);
    scheda->end();
    aDestra->resizable(scheda);
    aDestra->end();
    // Con uno sfondo proprio lo spazio tra le due parti si ridisegna mentre si trascina.
    aSinistra->box(FL_FLAT_BOX);
    aDestra->box(FL_FLAT_BOX);
    // Il bordo si muove solo dentro questo riquadro invisibile: nessuna delle due parti può sparire.
    auto* limiti = new Fl_Box(x + 300, y, larga - 560, alta);
    aree->end();
    aree->resizable(limiti);

    attivita_ = new Fl_Box(x, fondo - 34, larga, 26);
    attivita_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    paginaLeggi_ = pagina;
    aree_ = aree;
    pagina->resizable(aree);
    pagina->end();

    const auto collega = [this](Fl_Button* b, Fl_Callback* f) { b->callback(f, this); };
    collega(prova_, [](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->chiedi({"--prova"}, true); });
    collega(invia_, [](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->invia(); });
    collega(raccogli_,
            [](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->chiedi({"--solo-raccolta"}, false); });
    collega(verifica_, [](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->chiedi({"--verifica"}, false); });
    collega(ferma_, [](Fl_Widget*, void* p) {
        auto* f = static_cast<FinestraPrincipale*>(p);
        if (!f->inAttesaDellIa_.empty()) {
            f->inAttesaDellIa_.clear();
            f->scrivi("Comando annullato.");
            f->aggiornaComandi();
            if (!f->lavoro_.attivo()) return;
        }
        f->lavoroFermato_ = true;
        f->lavoro_.ferma();
    });
    collega(apri_, [](Fl_Widget*, void* p) {
        const auto& link = static_cast<FinestraPrincipale*>(p)->linkAttuale_;
        // Il link viene dal database: si aprono solo pagine web.
        if (link.rfind("https://", 0) == 0) fl_open_uri(link.c_str());
    });
    elenco_->callback([](Fl_Widget*, void* f) { static_cast<FinestraPrincipale*>(f)->mostraAtto(); }, this);
    return pagina;
}

Fl_Group* FinestraPrincipale::creaPaginaRegistro(int x, int y, int w, int h) {
    auto* pagina = new Fl_Group(x, y, w, h);
    auto* testata = new Fl_Group(x + M, y, w - 2 * M, 36);
    auto* titolo = titoloPagina(x + M, y, w - 2 * M - 130, "Registro");
    auto* copia = new Fl_Button(x + w - M - 120, y + 1, 120, H, "Copia tutto");
    testata->resizable(titolo);
    testata->end();
    auto* scheda = new Fl_Group(x + M, y + 48, w - 2 * M, h - 48 - M);
    scheda->box(AB_UP_BOX);
    scheda->color(FL_BACKGROUND2_COLOR);
    registro_ = new Fl_Text_Display(scheda->x() + 8, scheda->y() + 8, scheda->w() - 12, scheda->h() - 16);
    registro_->box(FL_FLAT_BOX);
    registro_->buffer(testoRegistro_);
    registro_->textfont(FL_COURIER);
    registro_->textsize(13);
    registro_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    scheda->resizable(registro_);
    scheda->end();
    pagina->resizable(scheda);
    pagina->end();
    copia->callback(
        [](Fl_Widget*, void* p) {
            auto* f = static_cast<FinestraPrincipale*>(p);
            char* t = f->testoRegistro_.text();
            Fl::copy(t, f->testoRegistro_.length(), 1);
            std::free(t);
            f->avvisa(AB_Toast::INFO, "Registro copiato", "");
        },
        this);
    return pagina;
}

void FinestraPrincipale::aggiornaColori() {
    situazione_->labelcolor(tema::attenuato());
    attivita_->labelcolor(tema::attenuato());
    for (auto* b : {avanzaConto_, avanzaFase_, avanzaTempo_}) b->labelcolor(tema::attenuato());
    impostazioni_->aggiornaColori();
    gazzetta_->aggiornaColori();
    calendario_->aggiornaColori();
    if (barra_->value() == voceCalendario_) calendario_->carica();
}

void FinestraPrincipale::vaiA(int voce) {
    barra_->value(voce);
    if (voce == voceGazzetta_) gazzetta_->carica();
    if (voce == voceCalendario_) calendario_->carica();  // anche perché nel frattempo può essere cambiato giorno
    // Le modifiche non ancora salvate restano dove sono.
    if (voce == voceImpostazioni_) impostazioni_->aggiornaColori();
    if (voce == voceImpostazioni_ && !impostazioni_->modificata()) impostazioni_->carica();
}

// Avviso che scompare da solo; se qualcosa non va porta al registro.
void FinestraPrincipale::avvisa(AB_Toast::Type tipo, const std::string& titolo, const std::string& testo) {
    const bool problema = tipo == AB_Toast::FAILURE || tipo == AB_Toast::WARNING;
    AB_Toast::notify(
        tipo, titolo.c_str(), testo.empty() ? nullptr : testo.c_str(), problema ? 12 : 5,
        problema && barra_->value() != voceRegistro_ ? "Apri il registro" : nullptr,
        [](Fl_Widget*, void* p) {
            auto* f = static_cast<FinestraPrincipale*>(p);
            f->vaiA(f->voceRegistro_);
        },
        this);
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
    Fl::remove_timeout(OGNI_MINUTO, this);
    if (battito_) Fl::remove_timeout(battito_, this);
    AB_Toast::close_all();
    AB_Toast::window(nullptr);
    dettaglio_->highlight_data(nullptr, nullptr, 0, 'A', nullptr, nullptr);
    dettaglio_->buffer(nullptr);
    registro_->buffer(nullptr);
}

void FinestraPrincipale::ricarica() {
    const std::string primaIa = conf_ ? conf_->nomeIa() + conf_->urlIa() : "";
    conf_.reset();
    try {
        if (std::filesystem::exists(config_)) conf_ = leggiConfigurazione(config_);
        else scrivi("Benvenuto. Indica nelle Impostazioni il canale e il motore dell'IA.");
    } catch (const std::exception& e) {
        scrivi(e.what());
    }
    {
        std::lock_guard l(blocco_);
        urlIa_ = conf_ ? conf_->urlIa() : "";
        iaCluster_ = usaCluster();
    }
    // Cambiato motore o indirizzo: quello che si sapeva riguarda l'altra IA.
    if (conf_ && conf_->nomeIa() + conf_->urlIa() != primaIa) {
        ia_ = usaCluster() || !server_.attivo() ? Ia::Spenta : Ia::InAvvio;
        motivoIa_.clear();
        inAttesaDellIa_.clear();
    }
    sveglia_.notify_all();
    aggiornaElenco();
    aggiornaComandi();
}

void FinestraPrincipale::mostraAvanzamento(const std::optional<Avanzamento>& a) {
    const auto ora = std::chrono::steady_clock::now();
    if (a && (!avanzamento_ || avanzamento_->atto != a->atto)) inizioAtto_ = ora;
    ultimoAvanzamento_ = ora;
    avanzamento_ = a;
    const bool visibile = schedaAvanzamento_->visible();
    if (visibile != a.has_value()) {
        const int spazio = a ? ALTA_AVANZAMENTO : -ALTA_AVANZAMENTO;
        aree_->resize(aree_->x(), aree_->y() + spazio, aree_->w(), aree_->h() - spazio);
        a ? schedaAvanzamento_->show() : schedaAvanzamento_->hide();
        paginaLeggi_->init_sizes();
        redraw();
    }
    static const auto ogniSecondo = [](void* p) {
        auto* f = static_cast<FinestraPrincipale*>(p);
        if (!f->avanzamento_) return;
        f->scriviAvanzamento();
        Fl::repeat_timeout(1, f->battito_, p);
    };
    battito_ = ogniSecondo;
    Fl::remove_timeout(battito_, this);
    if (!a) return;
    scriviAvanzamento();
    Fl::add_timeout(1, battito_, this);
}

void FinestraPrincipale::scriviAvanzamento() {
    using std::chrono::duration_cast;
    using std::chrono::seconds;
    const auto& a = *avanzamento_;
    const auto ora = std::chrono::steady_clock::now();
    const auto metti = [](Fl_Box* b, const std::string& t) {
        if (!b->label() || t != b->label()) b->copy_label(t.c_str());
    };
    metti(avanzaTitolo_, a.atto);
    metti(avanzaConto_, a.totale > 0 ? "legge " + std::to_string(a.indice) + " di " + std::to_string(a.totale) : "");
    barraAvanzamento_->percento(a.percento);
    using Fase = Avanzamento::Fase;
    const auto silenzio = duration_cast<seconds>(ora - ultimoAvanzamento_).count();
    // Non tutti i server dicono quanto hanno letto: meglio un trattino che uno 0% fermo.
    const bool senzaLettura = a.daLeggere == 0 && a.fase != Fase::Finito;
    metti(avanzaPercento_, senzaLettura && a.percento == 0 ? "–" : std::to_string(a.percento) + "%");
    const std::string trascorso = "da " + durata(duration_cast<seconds>(ora - inizioAtto_).count());
    if (a.fase == Fase::Raccolta || a.fase == Fase::Collegamento) {
        metti(avanzaConto_, "");
        metti(avanzaFase_, a.fase == Fase::Raccolta ? "Chiedo a Normattiva gli atti pubblicati, può servire qualche minuto"
                                                    : "Controllo che il modello sia pronto");
        metti(avanzaTempo_, trascorso);
        return;
    }

    std::string t = a.parte > 0 ? "Parte " + std::to_string(a.parte) + " di " + std::to_string(a.parti)
                                : "Sintesi finale";
    switch (a.fase) {
        case Fase::Attesa:
            t += silenzio < 5 ? "  ·  prepara il testo" : "  ·  lettura in corso, percentuale non disponibile";
            break;
        case Avanzamento::Fase::Lettura:
            // Il server avvisa a gruppi di token: il primo gruppo può richiedere minuti.
            t += a.letti == 0 && silenzio >= 5
                     ? "  ·  lettura in corso di " + conPunti(a.daLeggere) + " token"
                     : "  ·  lettura: " + conPunti(a.letti) + " di " + conPunti(a.daLeggere) + " token";
            break;
        case Avanzamento::Fase::Scrittura: t += "  ·  scrittura: " + conPunti(a.scritti) + " token"; break;
        case Avanzamento::Fase::Finito: t = "Riassunto finito"; break;
        case Fase::Raccolta:
        case Fase::Collegamento: break;  // già trattate sopra
    }
    if (a.velocita > 0 && a.fase != Avanzamento::Fase::Finito) t += "  ·  " + conVirgola(a.velocita) + " token/s";
    metti(avanzaFase_, t);

    t = trascorso;
    if (a.restano >= 0 && a.fase != Avanzamento::Fase::Finito) {
        const auto r = a.restano - silenzio;
        t += "  ·  resta " + durataStimata(std::max<long long>(r, 0));
    }
    metti(avanzaTempo_, t);
}

void FinestraPrincipale::aggiornaElenco() {
    const int riga = elenco_->value();
    const std::string scelto = riga >= 0 ? codici_[static_cast<std::size_t>(riga)] : "";
    elenco_->svuota();
    codici_.clear();
    // Prima di leggere: una modifica fatta nel frattempo verrà ripresa al controllo successivo.
    contatoreDatabase_ = conf_ ? Archivio::contatoreModifiche(conf_->database) : 0;
    situazione_->copy_label("");
    barra_->badge(voceLeggi_, nullptr);
    if (!conf_ || !std::filesystem::exists(conf_->database)) {
        mostraAtto();
        if (barra_->value() == voceGazzetta_) gazzetta_->carica();
        return;
    }
    try {
        const Archivio db(conf_->database);
        const auto n = db.conteggi();
        const auto u = db.ultimaDataCompletata();
        std::string t = std::to_string(n.scaricati) + " da riassumere  ·  " + std::to_string(n.riassunti) +
                        " da inviare  ·  " + std::to_string(n.inviati) + " inviate";
        if (n.errori > 0) t += "  ·  " + std::to_string(n.errori) + " in errore";
        if (n.rifiutati > 0) t += "  ·  " + std::to_string(n.rifiutati) + " rifiutate da Telegram";
        if (u) t += "  ·  completato fino al " + date::italiana(date::iso(*u));
        situazione_->copy_label(t.c_str());
        // Quante aspettano ancora di uscire sul canale.
        const auto sospese = n.scaricati + n.riassunti + n.errori;
        if (sospese > 0) barra_->badge(voceLeggi_, std::to_string(sospese).c_str());
        codici_ = db.elenco(MASSIMO_ATTI);
        int daScegliere = codici_.empty() ? -1 : 0;
        for (std::size_t i = 0; i < codici_.size(); ++i) {
            elenco_->aggiungi(*db.leggi(codici_[i]), db.stato(codici_[i]).stato);
            if (codici_[i] == scelto) daScegliere = static_cast<int>(i);
        }
        elenco_->value(daScegliere);
    } catch (const std::exception& e) {
        scrivi(e.what());
        // Un elenco vuoto senza spiegazioni sembrerebbe un mancato aggiornamento.
        situazione_->copy_label(etichetta("Elenco non leggibile: " + std::string(e.what())).c_str());
    }
    mostraAtto();
    if (barra_->value() == voceGazzetta_) gazzetta_->carica();
    if (barra_->value() == voceCalendario_) calendario_->carica();
}

std::vector<Atto> FinestraPrincipale::tutteLeLeggi() {
    std::vector<Atto> r;
    if (!conf_ || !std::filesystem::exists(conf_->database)) return r;
    try {
        const Archivio db(conf_->database);
        for (const auto& c : db.elenco(MASSIMO_ATTI))
            if (auto a = db.leggi(c)) r.push_back(std::move(*a));
    } catch (const std::exception& e) {
        scrivi(e.what());
    }
    return r;
}

void FinestraPrincipale::apriLegge(const std::string& codice) {
    const auto p = std::find(codici_.begin(), codici_.end(), codice);
    if (p == codici_.end()) return;
    elenco_->search("");  // una ricerca attiva potrebbe nasconderla
    elenco_->value(static_cast<int>(p - codici_.begin()));
    mostraAtto();
    vaiA(voceLeggi_);
}

void FinestraPrincipale::mostraAtto() {
    linkAttuale_.clear();
    std::string html;
    const int riga = elenco_->value();
    if (conf_ && riga >= 0 && static_cast<std::size_t>(riga) < codici_.size()) {
        using testo::escapeHtml;
        try {
            const Archivio db(conf_->database);
            const auto& codice = codici_[static_cast<std::size_t>(riga)];
            const auto a = db.leggi(codice);
            const auto stato = db.stato(codice);
            if (const auto s = db.leggiSintesi(codice)) {
                html = messaggi::singolo(*a, *s);
            } else {
                html = "<b>" + escapeHtml(messaggi::intestazioneAtto(*a)) + "</b>\n" + escapeHtml(a->titolo) +
                       "\n\n<b>Pubblicata il:</b> " + date::italiana(a->dataPubblicazione) +
                       "\n<b>In vigore dal:</b> " + (a->dataVigore ? date::italiana(*a->dataVigore) : "non indicato") +
                       "\n\nNon ancora riassunta.";
            }
            if (!stato.ultimoErrore.empty()) html += "\n\n<b>Ultimo errore:</b> " + escapeHtml(stato.ultimoErrore);
            linkAttuale_ = a->linkUfficiale;
        } catch (const std::exception& e) {
            html = escapeHtml(e.what());
        }
    }
    const auto [visibile, stile] = conStile(senzaSelettori(html));
    char* prima = testoDettaglio_.text();
    const bool uguale = visibile == prima;
    std::free(prima);
    // Un aggiornamento dell'elenco non deve riportare in cima chi sta leggendo.
    if (!uguale) {
        stileDettaglio_.text(stile.c_str());
        testoDettaglio_.text(visibile.c_str());
        dettaglio_->scroll(0, 0);
    }
    linkAttuale_.empty() ? apri_->deactivate() : apri_->activate();
}

void FinestraPrincipale::aggiornaComandi() {
    const bool occupato = lavoro_.attivo() || !inAttesaDellIa_.empty();
    for (auto* b : {prova_, invia_, raccogli_, verifica_}) conf_ && !occupato ? b->activate() : b->deactivate();
    occupato ? ferma_->activate() : ferma_->deactivate();
    gazzetta_->occupata(occupato);
    interruttoreIa_->label(server_.attivo() ? "Ferma IA" : iaDaConfigurare() ? "Configura" : "Avvia IA");
    interruttoreIa_->tooltip(server_.attivo() ? "Spegne llama-server"
                                              : "Avvia llama-server con il modello scelto nelle Impostazioni");
    // Se risponde già un'IA avviata altrove non c'è nulla da accendere.
    server_.attivo() || ia_ != Ia::Pronta ? interruttoreIa_->activate() : interruttoreIa_->deactivate();
    // clusterAI si accende dal suo gestore: qui si può solo spegnere un llama-server rimasto attivo.
    !usaCluster() || server_.attivo() ? interruttoreIa_->show() : interruttoreIa_->hide();
    if (!inAttesaDellIa_.empty() && !lavoro_.attivo()) attivita_->copy_label("Aspetto che l'IA sia pronta, poi comincio.");
    else if (!lavoro_.attivo()) attivita_->copy_label("");

    std::string t;
    if (usaCluster()) {
        const bool pronta = ia_ == Ia::Pronta && !portaContesa();
        t = portaContesa()         ? "clusterAI non raggiungibile\nL'IA di LeggiBot occupa la stessa porta: premi Ferma IA"
            : pronta               ? "clusterAI pronto\n" + conf_->urlCluster
            : ia_ == Ia::InAvvio   ? "clusterAI in avvio\n" + caricamento()
            : ia_ == Ia::Errore    ? "clusterAI non utilizzabile\n" + motivoIa_
                                   : "clusterAI non risponde\nAvvia il server dal suo gestore: " + conf_->urlCluster;
        spia_->imposta(pronta ? AB_ICON_CHECK : AB_ICON_WARNING, pronta ? tema::verde() : tema::ambra());
    } else switch (ia_) {
        case Ia::Spenta:
            t = iaDaConfigurare() ? "IA locale da configurare\nScegli llama-server e il modello nelle Impostazioni"
                                  : "IA locale spenta";
            spia_->imposta(iaDaConfigurare() ? AB_ICON_WARNING : AB_ICON_POWER,
                           iaDaConfigurare() ? tema::ambra() : tema::attenuato());
            break;
        case Ia::InAvvio:
            t = "IA locale in avvio\n" + caricamento();
            spia_->imposta(AB_ICON_DOWNLOAD, tema::ambra());
            break;
        case Ia::Pronta:
            t = server_.attivo() ? "IA locale pronta" : "IA locale pronta\nAvviata fuori da questa finestra, per esempio da clusterAI";
            spia_->imposta(AB_ICON_CHECK, tema::verde());
            break;
        case Ia::Errore:
            t = "IA locale non avviata\n" + motivoIa_;
            spia_->imposta(AB_ICON_ERROR, tema::rosso());
            break;
    }
    t = etichetta(t);
    testoIa_->copy_label(t.c_str());
    testoIa_->copy_tooltip(t.c_str());
    redraw();
}

void FinestraPrincipale::scrivi(const std::string& riga) {
    testoRegistro_.append((senzaSelettori(riga) + "\n").c_str());
    if (testoRegistro_.length() > MASSIMO_REGISTRO)
        testoRegistro_.remove(0, testoRegistro_.line_end(testoRegistro_.length() - MASSIMO_REGISTRO * 3 / 4) + 1);
    registro_->insert_position(testoRegistro_.length());
    registro_->show_insert_position();
}

// llama-server non comunica una percentuale mentre carica il modello: si mostra almeno il tempo.
std::string FinestraPrincipale::caricamento() const {
    using namespace std::chrono;
    return "Carica il modello da " + durata(duration_cast<seconds>(steady_clock::now() - inizioAvvio_).count()) +
           ", può servire qualche minuto";
}

bool FinestraPrincipale::usaCluster() const { return conf_ && conf_->usaCluster; }

// Risponderebbe il llama-server avviato da qui al posto di clusterAI.
bool FinestraPrincipale::portaContesa() const { return usaCluster() && server_.attivo() && stessaPorta(*conf_); }

bool FinestraPrincipale::iaDaConfigurare() const {
    return !conf_ || conf_->programmaServer.empty() || conf_->fileModello.empty();
}

void FinestraPrincipale::avviaIa() {
    if (server_.attivo()) return;
    if (iaDaConfigurare()) {
        inAttesaDellIa_.clear();
        vaiA(voceImpostazioni_);
        AB_Toast::notify(AB_Toast::WARNING, "Prima configura l'IA locale",
                         "Scegli il programma llama-server e il modello, premi Salva e riprova.", 12);
        aggiornaComandi();
        return;
    }
    motivoIa_.clear();
    iaFermata_ = false;
    try {
        if (ia_ == Ia::InAvvio)
            throw ErroreConfigurazione("la porta è già occupata da un'altra IA in avvio, forse clusterAI: "
                                       "sceglila nelle Impostazioni oppure spegnila");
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
        inizioAvvio_ = std::chrono::steady_clock::now();
    } catch (const std::exception& e) {
        ia_ = Ia::Errore;
        motivoIa_ = e.what();
        scrivi(e.what());
        avvisa(AB_Toast::FAILURE, "IA locale non avviata", motivoIa_);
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
        avvisa(AB_Toast::FAILURE, "IA locale non attiva", motivoIa_);
        if (!inAttesaDellIa_.empty()) scrivi("Comando annullato: serviva l'IA.");
    }
    inAttesaDellIa_.clear();
    aggiornaComandi();
}

void FinestraPrincipale::controllaIa() {
    ClientHttpPoco http;
    std::string chiaveAccettata;  // indirizzo di clusterAI su cui la chiave va già bene
    std::unique_lock l(blocco_);
    while (!fine_) {
        const std::string url = urlIa_;
        const bool cluster = iaCluster_;
        l.unlock();
        int stato = 0;
        if (!url.empty()) {
            try {
                RichiestaHttp r;
                r.url = url + "/health";
                r.attesa = std::chrono::seconds(2);
                stato = http.esegui(r).stato;
                // /health risponde anche senza chiave: da solo farebbe sembrare pronto un server che poi rifiuta.
                if (stato != 200 || !cluster) {
                    chiaveAccettata.clear();
                } else if (chiaveAccettata != url) {
                    r.url = url + "/v1/models";
                    r.chiave = leggiChiaveIa();
                    const int esito = http.esegui(r).stato;
                    if (esito == 401 || esito == 403) stato = 401;
                    else if (esito == 200) chiaveAccettata = url;
                }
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
    // Se nel frattempo Windows è passato al tema chiaro o scuro, la finestra lo segue.
    if (tema::aggiorna()) {
        aggiornaColori();
        aggiornaComandi();
        tema::barraDelTitolo(*this);
    }
    controllaDatabase();
    const auto prima = ia_;
    if (http == 200) {
        ia_ = Ia::Pronta;
    } else if (http == 503) {
        ia_ = Ia::InAvvio;  // llama-server risponde 503 mentre carica il modello
    } else if (http == 401) {
        ia_ = Ia::Errore;
        motivoIa_ = chiaveRifiutata(leggiChiaveIa());
    } else if (ia_ == Ia::Pronta && (server_.attivo() || usaCluster()) && lavoro_.attivo()) {
        // Sotto carico può non rispondere in tempo: finché il programma è vivo resta pronta.
    } else if (ia_ != Ia::Errore || usaCluster()) {
        ia_ = server_.attivo() && !usaCluster() ? Ia::InAvvio : Ia::Spenta;
    }
    if (ia_ == Ia::InAvvio && prima != Ia::InAvvio) inizioAvvio_ = std::chrono::steady_clock::now();
    if (ia_ != prima || ia_ == Ia::InAvvio) aggiornaComandi();
    if (usaCluster() && !inAttesaDellIa_.empty() && (ia_ == Ia::Errore || ia_ == Ia::Spenta)) {
        // clusterAI non si può accendere da qui: inutile restare in attesa.
        inAttesaDellIa_.clear();
        avvisa(AB_Toast::WARNING, "Comando annullato", ia_ == Ia::Errore ? motivoIa_ : "clusterAI ha smesso di rispondere.");
        aggiornaComandi();
    }
    if (ia_ == Ia::Pronta && !inAttesaDellIa_.empty() && !lavoro_.attivo()) {
        const auto opzioni = std::move(inAttesaDellIa_);
        inAttesaDellIa_.clear();
        esegui(opzioni);
    }
}

void FinestraPrincipale::chiedi(const std::vector<std::string>& opzioni, bool serveIa) {
    if (!conf_ || lavoro_.attivo()) return;
    // Le leggi si scaricano subito: se l'IA non parte, l'elenco è comunque aggiornato.
    if (serveIa && ia_ != Ia::Pronta) esegui({"--solo-raccolta"});
    if (serveIa && usaCluster() && (portaContesa() || ia_ == Ia::Spenta || ia_ == Ia::Errore)) {
        const std::string motivo =
            portaContesa()       ? "L'IA di LeggiBot occupa la stessa porta: premi Ferma IA, poi avvia clusterAI."
            : ia_ == Ia::Errore  ? motivoIa_
                                 : "Avvia il server dal gestore di clusterAI, poi riprova.";
        AB_Toast::notify(AB_Toast::WARNING, "clusterAI non utilizzabile", motivo.c_str(), 12);
        return;
    }
    if (!serveIa || ia_ == Ia::Pronta) return esegui(opzioni);
    // I riassunti richiedono l'IA: la si accende e il comando parte appena è pronta.
    inAttesaDellIa_ = opzioni.empty() ? std::vector<std::string>{""} : opzioni;
    if (!usaCluster() && !server_.attivo()) avviaIa();
    if (!inAttesaDellIa_.empty()) scrivi("Aspetto che l'IA sia pronta, poi comincio.");
    aggiornaComandi();
}

void FinestraPrincipale::esegui(const std::vector<std::string>& opzioni) {
    std::vector<std::string> argomenti{"--config", versoUtf8(config_), "--avanzamento"};
    for (const auto& o : opzioni)
        if (!o.empty()) argomenti.push_back(o);
    lavoroFermato_ = false;
    giaInEsecuzione_ = false;
    bilancio_.clear();
    const auto chiesta = [&](const char* o) { return std::find(opzioni.begin(), opzioni.end(), o) != opzioni.end(); };
    if (!chiesta("--verifica") && !chiesta("--gazzetta") && !chiesta("--invia-gazzetta"))
        ultimaRaccolta_ = std::chrono::steady_clock::now();
    try {
        lavoro_.avvia(
            cartella_ / PROGRAMMA, argomenti,
            [this](const std::string& r) {
                nelThreadGrafico([this, r] {
                    if (const auto a = leggiRiga(r)) return mostraAvanzamento(a);
                    scrivi(r);
                    // Ogni legge riassunta passa subito a "Da inviare" o "Inviata" nella tabella.
                    if (testo::contiene(r, "] Riassumo ") || testo::contiene(r, "] Nuovo atto ")) aggiornaElenco();
                    if (r.rfind("LeggiBot è già in esecuzione", 0) == 0) giaInEsecuzione_ = true;
                    if (const auto i = r.find("] Fine: "); i != std::string::npos) bilancio_ = r.substr(i + 8);
                    if (!r.empty()) attivita_->copy_label(etichetta(r).c_str());
                });
            },
            [this](int codice) {
                nelThreadGrafico([this, codice] {
                    const std::string esito =
                        lavoroFermato_ ? "Interrotto: al prossimo avvio riprende da qui."
                        : giaInEsecuzione_ ? "LeggiBot è già al lavoro fuori da questa finestra: l'elenco si aggiorna da solo."
                        : codice == 0  ? "Finito."
                        : codice == 2  ? "Fermato: c'è qualcosa da correggere, vedi il registro."
                                       : "Finito con qualche problema, vedi il registro.";
                    scrivi(esito);
                    avvisa(lavoroFermato_ || giaInEsecuzione_ ? AB_Toast::INFO
                           : codice == 0  ? AB_Toast::SUCCESS
                           : codice == 2  ? AB_Toast::FAILURE
                                          : AB_Toast::WARNING,
                           "LeggiBot", bilancio_.empty() ? esito : esito + "\n" + bilancio_);
                    scrivi("");
                    mostraAvanzamento(std::nullopt);
                    aggiornaElenco();
                    aggiornaComandi();
                });
            });
    } catch (const std::exception& e) {
        scrivi(e.what());
    }
    aggiornaComandi();
}

void FinestraPrincipale::raccoltaAutomatica()
{
    const auto ora = std::chrono::steady_clock::now();
    const bool recente = ultimaRaccolta_ && ora - *ultimaRaccolta_ < std::chrono::hours(4);
    if(!conf_ || recente || lavoro_.attivo() || !inAttesaDellIa_.empty())
    {
        return;
    }
    scrivi("Controllo se ci sono leggi nuove.");
    esegui({"--solo-raccolta"});
}

void FinestraPrincipale::controllaDatabase()
{
    if(conf_ && Archivio::contatoreModifiche(conf_->database) != contatoreDatabase_)
    {
        aggiornaElenco();
    }
}

bool FinestraPrincipale::puoInviare() {
    if (!conf_) return false;
    if (conf_->canale.empty() || conf_->canale == "@il_mio_canale") {
        vaiA(voceImpostazioni_);
        AB_Toast::notify(AB_Toast::WARNING, "Manca il canale", "Scrivi prima il tuo canale Telegram e salva.", 8);
        return false;
    }
    const auto token = leggiToken();
    if (token.empty())
        fl_alert("Non trovo la variabile d'ambiente LEGGIBOT_TOKEN.\n"
                 "Creala tra le variabili dell'utente, con questo nome esatto e il token del bot come valore.");
    else if (!tokenValido(token))
        fl_alert("Il valore di LEGGIBOT_TOKEN non sembra un token.\n"
                 "Copialo da BotFather per intero: numeri, due punti, poi lettere e numeri.");
    else return true;
    return false;
}

void FinestraPrincipale::inviaGazzetta(int inAttesa) {
    if (!puoInviare()) return;
    const std::string quanti = inAttesa > 0 ? "\nAl momento sono " + std::to_string(inAttesa) + "." : "";
    if (fl_choice("Leggo l'ultimo numero delle serie scelte e pubblico su %s\n"
                  "gli atti non ancora inviati, visibili a tutti gli iscritti.%s\nContinuare?",
                  "Annulla", "Pubblica", nullptr, etichetta(conf_->canale).c_str(), quanti.c_str()) == 1)
        chiedi({"--invia-gazzetta"}, false);
}

void FinestraPrincipale::invia() {
    if (!puoInviare()) return;
    const char* altri = conf_->gazzettaSuTelegram.empty() ? "" : " e gli atti nuovi della Gazzetta scelti";
    if (fl_choice("Le nuove leggi%s verranno pubblicate su %s, visibili a tutti gli iscritti. Continuare?", "Annulla",
                  "Pubblica", nullptr, altri, etichetta(conf_->canale).c_str()) == 1)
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
