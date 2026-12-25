#include "PaginaGazzetta.h"

#include <FL/AB_Table.H>
#include <FL/Fl.H>
#include <FL/filename.H>
#include <FL/fl_draw.H>

#include <algorithm>

#include "Date.h"
#include "Tema.h"
#include "Testo.h"

namespace leggibot::ui {

namespace {

constexpr int M = 20, H = 34, ALTA_SCHEDA = 164;
constexpr int MASSIMO_VOCI = 5000;

Fl_Text_Display::Style_Table_Entry STILI[] = {
    {FL_FOREGROUND_COLOR, FL_HELVETICA, 14, 0, 0},
    {FL_FOREGROUND_COLOR, FL_HELVETICA_BOLD, 14, 0, 0},
};

std::string regioneBreve(const regioni::Esito& r) {
    std::string t;
    for (const auto& x : r.regioni) t += (t.empty() ? "" : ", ") + x;
    if (t.empty()) return "non indicata";
    // L'asterisco distingue ciò che è stato dedotto da ciò che dice la Gazzetta.
    return r.origine == regioni::Origine::Ente ? t : t + " *";
}

const char* spiegaRegione(regioni::Origine o) {
    switch (o) {
        case regioni::Origine::Sede: return " (* dedotta dal comune nel nome dell'ente)";
        case regioni::Origine::Oggetto: return " (* citata nell'oggetto, l'ente può essere altrove)";
        default: return "";
    }
}

void voce(Fl_Choice* c, const std::string& testo) {
    // replace() non interpreta "/" come sottomenu; "&" raddoppiata non diventa una sottolineatura.
    c->replace(c->add("-"), testo::sostituisci(testo, "&", "&&").c_str());
}

}  // namespace

class TabellaGazzetta : public AB_Table {
public:
    enum Colonna { Data, Serie, Regione, Tipo, Oggetto, Ente };

    TabellaGazzetta(int x, int y, int w, int h) : AB_Table(x, y, w, h) {
        add_column("Gazzetta del", 100, DATE);
        column_align(Data, FL_ALIGN_LEFT);
        add_column("Serie", 160);
        add_column("Regione", 165);
        add_column("Tipo", 150);
        add_column("Oggetto", 300);
        add_column("Ente", 300);
        filters_visible(0);
        multi_select(0);
    }
    std::string vuota;  // perché non c'è nulla

private:
    void draw() override {
        // Il testo è condiviso da tutte le tabelle: lo si cambia solo per questa.
        const char* prima = empty_text;
        empty_text = vuota.c_str();
        AB_Table::draw();
        empty_text = prima;
    }
    void draw_cell(int riga, int colonna, int x, int y, int w, int h, int scelta) override {
        if (colonna == Regione && std::string_view(cell(riga, Regione)) == "non indicata") fl_color(tema::attenuato());
        AB_Table::draw_cell(riga, colonna, x, y, w, h, scelta);
    }
};

PaginaGazzetta::PaginaGazzetta(int x, int y, int w, int h, Azioni azioni)
    : Fl_Group(x, y, w, h), azioni_(std::move(azioni)) {
    const int larga = w - 2 * M, fondo = y + h - M;
    x += M;
    auto* titolo = new Fl_Box(x, y, 230, 36, "Gazzetta Ufficiale");
    titolo->labelsize(24);
    titolo->labelfont(FL_BOLD);
    titolo->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    riepilogo_ = new Fl_Box(x + 230, y + 4, larga - 230, 30);
    riepilogo_->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    y += 44;

    // Due righe con le stesse serie: cosa leggere e cosa inviare anche sul canale.
    constexpr int ALTA_SCELTE = 72;
    auto* scelte = new Fl_Group(x, y, larga, ALTA_SCELTE);
    scelte->box(AB_UP_BOX);
    scelte->color(FL_BACKGROUND2_COLOR);
    const auto riga = [&](int ry, const char* nome, const std::string& aiuto, std::vector<Fl_Check_Button*>& caselle) {
        auto* etichetta = new Fl_Box(x + 12, ry, 96, 28, nome);
        etichetta->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        int px = x + 112;
        const int larghezze[] = {96, 112, 138, 90, 96, 98, 104};
        for (std::size_t i = 0; i < serieGazzetta().size(); ++i) {
            auto* b = new Fl_Check_Button(px, ry, larghezze[i], 28, serieGazzetta()[i].breve);
            b->copy_tooltip((aiuto + serieGazzetta()[i].nome).c_str());
            b->callback([](Fl_Widget* w, void* p) { static_cast<PaginaGazzetta*>(p)->salvaScelte(w); }, this);
            caselle.push_back(b);
            px += larghezze[i];
        }
        return px;
    };
    riga(y + 6, "Da leggere:", "Legge ogni volta l'ultimo numero: ", serie_);
    const int px = riga(y + 38, "Su Telegram:", "Invia sul canale l'ultimo numero e poi gli atti nuovi: ", telegram_);
    telegram_.back()->tooltip("Invia sul canale l'ultimo numero e poi gli atti nuovi: Foglio delle inserzioni.\n"
                              "L'oggetto viene omesso, perché contiene nomi di persone private");
    scelte->resizable(new Fl_Box(px, y, x + larga - px, ALTA_SCELTE));
    scelte->end();
    y += ALTA_SCELTE + 10;

    auto* fila = new Fl_Group(x, y, larga, H);
    const auto scelta = [&](int sx, int l, const char* aiuto) {
        auto* c = new Fl_Choice(sx, y, l, H);
        c->tooltip(aiuto);
        c->callback([](Fl_Widget*, void* p) { static_cast<PaginaGazzetta*>(p)->carica(); }, this);
        return c;
    };
    filtroSerie_ = scelta(x, 168, "Mostra solo una serie");
    filtroTipo_ = scelta(x + 176, 176, "Mostra solo un tipo di atto");
    filtroRegione_ = scelta(x + 360, 176, "Mostra solo una regione");
    voce(filtroSerie_, "Tutte le serie");
    for (const auto& s : serieGazzetta()) voce(filtroSerie_, s.nome);
    filtroSerie_->value(0);
    voce(filtroTipo_, "Tutti i tipi");
    filtroTipo_->value(0);
    voce(filtroRegione_, "Tutte le regioni");
    for (const auto& r : regioni::elenco()) voce(filtroRegione_, r);
    voce(filtroRegione_, "Regione non indicata");
    filtroRegione_->value(0);
    auto* togli = new Fl_Button(x + 544, y, 100, H, "Togli filtri");
    togli->callback([](Fl_Widget*, void* p) { static_cast<PaginaGazzetta*>(p)->azzera(); }, this);
    scarica_ = new Fl_Button(x + larga - 236, y, 100, H, "Scarica ora");
    scarica_->tooltip("Legge l'ultimo numero delle serie scelte. Non riassume e non invia nulla");
    scarica_->callback([](Fl_Widget*, void* p) { static_cast<PaginaGazzetta*>(p)->azioni_.scarica(); }, this);
    invia_ = new Fl_Button(x + larga - 128, y, 128, H, "Invia Telegram");
    invia_->color(FL_SELECTION_COLOR);
    invia_->labelcolor(FL_WHITE);
    invia_->tooltip("Legge l'ultimo numero e pubblica sul canale gli atti non ancora inviati delle serie scelte");
    invia_->callback(
        [](Fl_Widget*, void* p) {
            auto* c = static_cast<PaginaGazzetta*>(p);
            c->azioni_.invia(c->inAttesa_);
        },
        this);
    fila->resizable(new Fl_Box(x + 646, y, larga - 646 - 238, H));
    fila->end();
    y += H + 10;

    const int sy = fondo - 24 - ALTA_SCHEDA;
    tabella_ = new TabellaGazzetta(x, y, larga, sy - 10 - y);
    auto* scheda = new Fl_Group(x, sy, larga, ALTA_SCHEDA);
    scheda->box(AB_UP_BOX);
    scheda->color(FL_BACKGROUND2_COLOR);
    dettaglio_ = new Fl_Text_Display(x + 10, sy + 8, larga - 14, ALTA_SCHEDA - H - 26);
    dettaglio_->box(FL_FLAT_BOX);
    dettaglio_->buffer(testo_);
    dettaglio_->highlight_data(&stile_, STILI, 2, 'A', nullptr, nullptr);
    dettaglio_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    auto* sotto = new Fl_Group(x + 14, sy + ALTA_SCHEDA - H - 12, larga - 28, H);
    testoUfficiale_ = new Fl_Button(x + 14, sotto->y(), 190, H, "Apri il testo ufficiale");
    riassunto_ = new Fl_Button(x + 212, sotto->y(), 170, H, "Vedi il riassunto");
    sotto->resizable(new Fl_Box(x + 390, sotto->y(), larga - 410, H));
    sotto->end();
    scheda->resizable(dettaglio_);
    scheda->end();
    fonte_ = new Fl_Box(x, fondo - 20, larga, 22,
                        "Fonte: Gazzetta Ufficiale, www.gazzettaufficiale.it. Testo gratuito e non autentico.");
    fonte_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    fonte_->labelsize(12);
    resizable(tabella_);
    end();

    tabella_->callback([](Fl_Widget*, void* p) { static_cast<PaginaGazzetta*>(p)->mostraScelta(); }, this);
    testoUfficiale_->callback(
        [](Fl_Widget*, void* p) {
            auto* c = static_cast<PaginaGazzetta*>(p);
            const int r = c->tabella_->value();
            if (r < 0) return;
            const auto& link = c->voci_[static_cast<std::size_t>(r)].link;
            if (link.rfind("https://www.gazzettaufficiale.it/", 0) == 0) fl_open_uri(link.c_str());
        },
        this);
    riassunto_->callback(
        [](Fl_Widget*, void* p) {
            auto* c = static_cast<PaginaGazzetta*>(p);
            const int r = c->tabella_->value();
            if (r >= 0) c->azioni_.apri(c->voci_[static_cast<std::size_t>(r)].codice);
        },
        this);
}

void PaginaGazzetta::salvaScelte(Fl_Widget* cambiata) {
    std::vector<std::string> leggere, inviare;
    for (std::size_t i = 0; i < serie_.size(); ++i) {
        // Per inviare una serie bisogna leggerla: le due caselle si aggiornano insieme.
        if (cambiata == telegram_[i] && telegram_[i]->value()) serie_[i]->value(1);
        if (!serie_[i]->value()) telegram_[i]->value(0);
        if (serie_[i]->value()) leggere.push_back(serieGazzetta()[i].sigla);
        if (telegram_[i]->value()) inviare.push_back(serieGazzetta()[i].sigla);
    }
    azioni_.scegliSerie(leggere, inviare);
}

void PaginaGazzetta::azzera() {
    filtroSerie_->value(0);
    filtroTipo_->value(0);
    filtroRegione_->value(0);
    tabella_->search("");
    carica();
}

void PaginaGazzetta::carica() {
    const int riga = tabella_->value();
    const std::string scelta = riga >= 0 ? voci_[static_cast<std::size_t>(riga)].codice : "";
    const std::string tipo = filtroTipo_->value() > 0 ? tipi_[static_cast<std::size_t>(filtroTipo_->value() - 1)] : "";
    tabella_->clear_rows();
    voci_.clear();
    tipi_.clear();

    const auto* conf = azioni_.configurazione();
    for (std::size_t i = 0; i < serie_.size(); ++i) {
        const auto contiene = [&](const std::vector<std::string>& s) {
            return std::find(s.begin(), s.end(), serieGazzetta()[i].sigla) != s.end();
        };
        serie_[i]->value(conf && contiene(conf->serieGazzetta));
        telegram_[i]->value(conf && contiene(conf->gazzettaSuTelegram));
    }
    FiltroGazzetta f;
    if (filtroSerie_->value() > 0) f.serie = serieGazzetta()[static_cast<std::size_t>(filtroSerie_->value() - 1)].sigla;
    const int r = filtroRegione_->value();
    const int quante = static_cast<int>(regioni::elenco().size());
    if (r > 0) f.regione = r > quante ? "?" : regioni::elenco()[static_cast<std::size_t>(r - 1)];
    bool archivioVuoto = true;
    inAttesa_ = 0;
    try {
        if (conf && std::filesystem::exists(conf->database)) {
            const Archivio db(conf->database);
            tipi_ = db.tipiGazzetta(f.serie);
            if (std::find(tipi_.begin(), tipi_.end(), tipo) != tipi_.end()) f.tipo = tipo;
            voci_ = db.gazzetta(f, MASSIMO_VOCI);
            for (const auto& s : conf->gazzettaSuTelegram)
                inAttesa_ += static_cast<int>(db.gazzettaDaInviare(s).size());
            archivioVuoto = voci_.empty() && db.gazzetta({}, 1).empty();
        }
    } catch (const std::exception& e) {
        azioni_.errore(e.what());
    }

    filtroTipo_->clear();
    voce(filtroTipo_, "Tutti i tipi");
    int sceltoTipo = 0;
    for (std::size_t i = 0; i < tipi_.size(); ++i) {
        voce(filtroTipo_, tipi_[i]);
        if (tipi_[i] == f.tipo) sceltoTipo = static_cast<int>(i) + 1;
    }
    filtroTipo_->value(sceltoTipo);

    int daScegliere = voci_.empty() ? -1 : 0;
    for (std::size_t i = 0; i < voci_.size(); ++i) {
        const auto& v = voci_[i];
        const int n = tabella_->add_row();
        tabella_->cell(n, TabellaGazzetta::Data, date::italiana(v.data).c_str());
        tabella_->cell(n, TabellaGazzetta::Serie, nomeSerie(v.serie).c_str());
        tabella_->cell(n, TabellaGazzetta::Regione, regioneBreve(v.regione).c_str());
        tabella_->cell(n, TabellaGazzetta::Tipo, v.tipo.empty() ? "non indicato" : v.tipo.c_str());
        tabella_->cell(n, TabellaGazzetta::Oggetto, v.oggetto.c_str());
        tabella_->cell(n, TabellaGazzetta::Ente, v.ente.c_str());
        if (v.codice == scelta) daScegliere = static_cast<int>(i);
    }
    const bool nessunaSerie = !conf || conf->serieGazzetta.empty();
    tabella_->vuota = !archivioVuoto ? "Nessun atto con questi filtri"
                      : nessunaSerie ? "Scegli qui sopra le serie da leggere, poi premi Scarica ora"
                                     : "Premi Scarica ora per leggere l'ultimo numero delle serie scelte";
    std::string t = std::to_string(voci_.size()) + (voci_.size() == 1 ? " atto" : " atti");
    if (voci_.size() == static_cast<std::size_t>(MASSIMO_VOCI)) t = "I " + t + " più recenti, usa i filtri per gli altri";
    if (inAttesa_ > 0) t += "  ·  " + std::to_string(inAttesa_) + " da inviare";
    riepilogo_->copy_label(archivioVuoto ? "" : t.c_str());
    tabella_->value(daScegliere);
    occupata(occupata_);
    mostraScelta();
    redraw();
}

void PaginaGazzetta::occupata(bool lavoroInCorso) {
    occupata_ = lavoroInCorso;
    const auto* conf = azioni_.configurazione();
    for (const auto* righe : {&serie_, &telegram_})
        for (auto* b : *righe) conf ? b->activate() : b->deactivate();
    conf && !conf->gazzettaSuTelegram.empty() && !occupata_ ? invia_->activate() : invia_->deactivate();
    conf && !conf->serieGazzetta.empty() && !occupata_ ? scarica_->activate() : scarica_->deactivate();
}

void PaginaGazzetta::mostraScelta() {
    std::string t, s;
    const auto scrivi = [&](const std::string& pezzo, char stile) {
        t += pezzo;
        s += std::string(pezzo.size(), stile);
    };
    const int r = tabella_->value();
    testoUfficiale_->deactivate();
    riassunto_->hide();
    if (r >= 0) {
        const auto& v = voci_[static_cast<std::size_t>(r)];
        scrivi((v.estremi.empty() ? "Atto " + v.codice : v.estremi) + "\n", 'B');
        scrivi(v.oggetto + "\n", 'A');
        scrivi("Regione: ", 'B');
        std::string nomi;
        for (const auto& x : v.regione.regioni) nomi += (nomi.empty() ? "" : ", ") + x;
        scrivi((nomi.empty() ? "non indicata" : nomi) + spiegaRegione(v.regione.origine) + "\n", 'A');
        scrivi("Pubblicato in: ", 'B');
        scrivi(nomeSerie(v.serie) + " n. " + std::to_string(v.numero) + " del " + date::italiana(v.data) +
                   ", codice " + v.codice,
               'A');
        if (!v.link.empty()) testoUfficiale_->activate();
        if (azioni_.riassunta(v.codice)) riassunto_->show();
    }
    stile_.text(s.c_str());
    testo_.text(t.c_str());
    dettaglio_->scroll(0, 0);
}

void PaginaGazzetta::aggiornaColori() {
    riepilogo_->labelcolor(tema::attenuato());
    fonte_->labelcolor(tema::attenuato());
    redraw();
}

}  // namespace leggibot::ui
