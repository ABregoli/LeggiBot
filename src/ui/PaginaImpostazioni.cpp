#include "PaginaImpostazioni.h"

#include <FL/AB_Toast.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Native_File_Chooser.H>

#include <cstdlib>

#include "Tema.h"
#include "Testo.h"
#include "Token.h"

namespace leggibot::ui {

namespace {

constexpr int MARGINE = 20, ALTEZZA_SCHEDA = 52, DESTRA = 440;

// Sceglie un file e ne scrive il percorso nel campo.
class Sfoglia : public Fl_Button {
public:
    Sfoglia(int x, int y, int w, int h, Fl_Input* campo, const char* titolo, const char* filtro)
        : Fl_Button(x, y, w, h, "Sfoglia..."), campo_(campo), titolo_(titolo), filtro_(filtro) {
        callback([](Fl_Widget* b, void*) { static_cast<Sfoglia*>(b)->scegli(); });
    }

private:
    void scegli() {
        Fl_Native_File_Chooser f(Fl_Native_File_Chooser::BROWSE_FILE);
        f.title(titolo_);
        f.filter(filtro_);
        if (*campo_->value()) f.directory(versoUtf8(daUtf8(campo_->value()).parent_path()).c_str());
        if (f.show() == 0 && f.filename()) campo_->value(f.filename());
    }
    Fl_Input* campo_;
    const char *titolo_, *filtro_;
};

// Il valore numerico del campo, oppure -1 se è fuori dai limiti.
int valoreNumerico(const Fl_Int_Input& campo, int minimo, int massimo) {
    const long v = std::strtol(campo.value(), nullptr, 10);
    return v < minimo || v > massimo ? -1 : static_cast<int>(v);
}

}  // namespace

PaginaImpostazioni::PaginaImpostazioni(int x, int y, int w, int h, std::filesystem::path config,
                                       std::function<void()> salvate)
    : Fl_Group(x, y, w, h), config_(std::move(config)), salvate_(std::move(salvate)) {
    auto* titolo = new Fl_Box(x + MARGINE, y, w - 2 * MARGINE, 36, "Impostazioni");
    titolo->labelsize(24);
    titolo->labelfont(FL_BOLD);
    titolo->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y += 42;

#ifdef _WIN32
    constexpr const char* PROGRAMMI = "Programmi\t*.exe";
#else
    constexpr const char* PROGRAMMI = "";
#endif
    sezione(y, "Telegram");
    canale_ = scritta(y, "Canale", "@@nome del link pubblico, o id -100... se è privato");
    auto* s = scheda(y, "Token del bot", "Non si scrive qui: resta nella variabile d'ambiente");
    token_ = new Fl_Box(s->x() + s->w() - DESTRA, s->y() + 10, DESTRA - 16, 32);
    token_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    s->resizable(token_);
    s->end();

    sezione(y, "Intelligenza artificiale");
    s = scheda(y, "Motore dell'IA", "Avviato da LeggiBot, oppure dal tuo clusterAI");
    motore_ = new Fl_Choice(s->x() + s->w() - DESTRA, s->y() + 10, 240, 32);
    motore_->add("llama-server");
    motore_->add("clusterAI");
    motore_->callback([](Fl_Widget*, void* p) { static_cast<PaginaImpostazioni*>(p)->mostraMotore(); }, this);
    s->resizable(new Fl_Box(motore_->x() + 250, motore_->y(), DESTRA - 266, 32));
    s->end();
    attesa_ = numero(y, "Attesa massima", "Secondi di silenzio dell'IA prima di rinunciare");

    // Le schede dei due motori occupano lo stesso posto: se ne vede un gruppo alla volta.
    int yCluster = y;
    server_ = percorso(y, "Programma llama-server", "Il file che fa funzionare il modello", "Scegli llama-server",
                       PROGRAMMI);
    modello_ = percorso(y, "Modello", "Un file in formato GGUF", "Scegli il modello", "Modelli GGUF\t*.gguf");
    contesto_ = numero(y, "Contesto", "In token, minimo 4096: più è grande, più memoria serve");
    schedeLocali_ = {server_->parent(), modello_->parent(), contesto_->parent()};
    urlCluster_ = scritta(yCluster, "Indirizzo di clusterAI", "Di solito http://127.0.0.1:8080");
    modelloCluster_ = scritta(yCluster, "Nome del modello", "Vuoto: usa quello caricato in clusterAI");
    s = scheda(yCluster, "Chiave", "Serve se in clusterAI l'API è aperta alla rete");
    chiave_ = new Fl_Box(s->x() + s->w() - DESTRA, s->y() + 10, DESTRA - 16, 32);
    chiave_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    s->resizable(chiave_);
    s->end();
    schedeCluster_ = {urlCluster_->parent(), modelloCluster_->parent(), s};

    y += 8;
    auto* fila = new Fl_Group(x + MARGINE, y, w - 2 * MARGINE, 34);
    auto* salva = new Fl_Button(x + MARGINE, y, 120, 34, "Salva");
    salva->color(FL_SELECTION_COLOR);
    salva->labelcolor(FL_WHITE);
    salva->callback([](Fl_Widget*, void* p) { static_cast<PaginaImpostazioni*>(p)->salva(); }, this);
    auto* annulla = new Fl_Button(x + MARGINE + 128, y, 160, 34, "Annulla modifiche");
    annulla->callback([](Fl_Widget*, void* p) { static_cast<PaginaImpostazioni*>(p)->carica(); }, this);
    fila->resizable(new Fl_Box(x + MARGINE + 300, y, w - 2 * MARGINE - 300, 34));
    fila->end();
    y += 40;

    // Lo spazio in più va sotto: le schede si allargano ma restano alte uguali.
    resizable(new Fl_Box(x + MARGINE, y, w - 2 * MARGINE, this->y() + h - y));
    end();
    aggiornaColori();
}

void PaginaImpostazioni::sezione(int& y, const char* titolo) {
    auto* t = new Fl_Box(x() + MARGINE, y, w() - 2 * MARGINE, 28, titolo);
    t->labelfont(FL_BOLD);
    t->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y += 30;
}

Fl_Group* PaginaImpostazioni::scheda(int& y, const char* titolo, const char* descrizione) {
    const int larga = w() - 2 * MARGINE;
    auto* g = new Fl_Group(x() + MARGINE, y, larga, ALTEZZA_SCHEDA);
    g->box(AB_UP_BOX);
    g->color(FL_BACKGROUND2_COLOR);
    auto* t = new Fl_Box(g->x() + 14, y + 5, larga - DESTRA - 24, 22, titolo);
    t->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    auto* d = new Fl_Box(g->x() + 14, y + 26, larga - DESTRA - 24, 20, descrizione);
    d->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    d->labelsize(12);
    secondari_.push_back(d);
    y += ALTEZZA_SCHEDA + 4;
    return g;
}

Fl_Input* PaginaImpostazioni::scritta(int& y, const char* titolo, const char* descrizione) {
    auto* g = scheda(y, titolo, descrizione);
    auto* campo = new Fl_Input(g->x() + g->w() - DESTRA, g->y() + 10, DESTRA - 16, 32);
    g->resizable(campo);
    g->end();
    return campo;
}

Fl_Input* PaginaImpostazioni::percorso(int& y, const char* titolo, const char* descrizione, const char* finestra,
                                       const char* filtro) {
    auto* g = scheda(y, titolo, descrizione);
    const int sinistra = g->x() + g->w() - DESTRA;
    auto* campo = new Fl_Input(sinistra, g->y() + 10, DESTRA - 126, 32);
    new Sfoglia(sinistra + DESTRA - 118, g->y() + 10, 102, 32, campo, finestra, filtro);
    g->resizable(campo);
    g->end();
    return campo;
}

Fl_Int_Input* PaginaImpostazioni::numero(int& y, const char* titolo, const char* descrizione) {
    auto* g = scheda(y, titolo, descrizione);
    auto* campo = new Fl_Int_Input(g->x() + g->w() - DESTRA, g->y() + 10, 120, 32);
    g->resizable(new Fl_Box(campo->x() + 130, campo->y(), DESTRA - 146, 32));
    g->end();
    return campo;
}

void PaginaImpostazioni::mostraMotore() {
    const bool remota = motore_->value() == 1;
    for (auto* s : schedeLocali_) remota ? s->hide() : s->show();
    for (auto* s : schedeCluster_) remota ? s->show() : s->hide();
    redraw();
}

void PaginaImpostazioni::aggiornaColori() {
    for (auto* b : secondari_) b->labelcolor(tema::attenuato());
    // Si dice solo se c'è: il valore non compare mai.
    const auto token = leggiToken();
    const bool valido = tokenValido(token);
    token_->label(token.empty() ? "LEGGIBOT_TOKEN non trovata"
                  : valido      ? "LEGGIBOT_TOKEN trovata"
                                : "LEGGIBOT_TOKEN trovata, ma non sembra un token");
    token_->labelcolor(valido ? tema::verde() : tema::ambra());
    const bool chiave = !leggiChiaveIa().empty();
    chiave_->label(chiave ? "LEGGIBOT_CHIAVE_IA trovata" : "LEGGIBOT_CHIAVE_IA non trovata");
    chiave_->labelcolor(chiave ? tema::verde() : tema::attenuato());
}

std::vector<std::string> PaginaImpostazioni::valori() const {
    return {canale_->value(), std::to_string(motore_->value()), urlCluster_->value(), modelloCluster_->value(),
            server_->value(), modello_->value(), contesto_->value(), attesa_->value()};
}

bool PaginaImpostazioni::modificata() const { return valori() != caricati_; }

void PaginaImpostazioni::carica() {
    Configurazione c;
    leggibile_ = true;
    try {
        if (std::filesystem::exists(config_)) c = leggiConfigurazione(config_);
    } catch (const std::exception& e) {
        leggibile_ = false;
        AB_Toast::notify(AB_Toast::FAILURE, "Impostazioni non lette", e.what(), 15);
    }
    canale_->value(c.canale.c_str());
    motore_->value(c.usaCluster ? 1 : 0);
    urlCluster_->value(c.urlCluster.c_str());
    modelloCluster_->value(c.modelloCluster.c_str());
    mostraMotore();
    server_->value(versoUtf8(c.programmaServer).c_str());
    modello_->value(versoUtf8(c.fileModello).c_str());
    contesto_->value(std::to_string(c.contestoServer).c_str());
    attesa_->value(std::to_string(c.attesaModelloSecondi).c_str());
    caricati_ = valori();
}

void PaginaImpostazioni::salva() {
    const auto errore = [](const char* testo) {
        AB_Toast::notify(AB_Toast::WARNING, "Impostazioni non salvate", testo, 8);
    };
    // Un file non valido va corretto a mano: salvando si perderebbe quello che contiene.
    if (!leggibile_) return errore("Correggi prima config.json, poi riapri questa pagina.");
    Impostazioni i;
    try {
        i.canale = indirizzoCanale(canale_->value());
    } catch (const std::exception& e) {
        return errore(e.what());
    }
    i.usaCluster = motore_->value() == 1;
    i.modelloCluster = testo::ripulisci(modelloCluster_->value());
    try {
        i.urlCluster = indirizzoCluster(urlCluster_->value());
    } catch (const std::exception&) {
        return errore("Scrivi l'indirizzo di clusterAI, per esempio http://127.0.0.1:8080");
    }
    i.programmaServer = testo::ripulisci(server_->value());
    i.fileModello = testo::ripulisci(modello_->value());
    i.contestoServer = valoreNumerico(*contesto_, 4096, 1048576);
    i.attesaModelloSecondi = valoreNumerico(*attesa_, 30, 7200);
    if (i.contestoServer < 0) return errore("Il contesto deve essere un numero tra 4096 e 1048576.");
    if (i.attesaModelloSecondi < 0) return errore("L'attesa deve essere un numero tra 30 e 7200 secondi.");
    try {
        salvaImpostazioni(config_, i);
    } catch (const std::exception& e) {
        return errore(e.what());
    }
    carica();
    salvate_();
    if (i.usaCluster && viaggiaInChiaro(i.urlCluster))
        AB_Toast::notify(AB_Toast::WARNING, "Collegamento non cifrato",
                         "clusterAI è su un altro computer: testi e chiave passano in chiaro. "
                         "Usalo solo in una rete fidata.", 15);
}

}  // namespace leggibot::ui
