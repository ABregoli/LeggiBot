#include "PaginaCalendario.h"

#include <FL/AB_Icon.H>
#include <FL/AB_Table.H>
#include <FL/Fl.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <chrono>
#include <map>

#include "Tema.h"

namespace leggibot::ui {

using namespace std::chrono;

namespace {

constexpr int M = 20, H = 34, LARGA_MESE = 330, ALTA_MESE = 318;

const char* const MESI[] = {"Gennaio", "Febbraio", "Marzo",     "Aprile",  "Maggio",   "Giugno",
                            "Luglio",  "Agosto",   "Settembre", "Ottobre", "Novembre", "Dicembre"};
const char* const GIORNI[] = {"L", "M", "M", "G", "V", "S", "D"};

Fl_Text_Display::Style_Table_Entry STILI[] = {
    {FL_FOREGROUND_COLOR, FL_HELVETICA, 14, 0, 0},
    {FL_FOREGROUND_COLOR, FL_HELVETICA_BOLD, 14, 0, 0},
};

}  // namespace

// Un mese con i giorni in cui entra in vigore almeno una legge. Clic su un giorno per sceglierlo.
class Mese : public Fl_Widget {
public:
    Mese(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) { vaiA(date::oggiLocale()); }

    void giorni(std::map<date::Giorno, int> quante) {
        quante_ = std::move(quante);
        redraw();
    }
    void vaiA(date::Giorno g) {
        const year_month_day d{g};
        mese_ = d.year() / d.month();
        redraw();
    }
    void scelto(std::optional<date::Giorno> g) {
        scelto_ = g;
        if (g) vaiA(*g);
        redraw();
    }
    std::function<void(date::Giorno)> suScelta;

private:
    static constexpr int TESTATA = 44, SETTIMANA = 24;

    date::Giorno primo() const {
        const date::Giorno g{mese_ / day{1}};
        return g - (weekday{g} - Monday);
    }
    int lato() const { return (w() - 20) / 7; }
    int alto() const { return (h() - TESTATA - SETTIMANA - 8) / 6; }

    void draw() override {
        draw_box(AB_UP_BOX, FL_BACKGROUND2_COLOR);
        const std::string titolo = std::string(MESI[static_cast<unsigned>(mese_.month()) - 1]) + " " +
                                   std::to_string(static_cast<int>(mese_.year()));
        fl_font(FL_HELVETICA_BOLD, 15);
        fl_color(FL_FOREGROUND_COLOR);
        fl_draw(titolo.c_str(), x() + 16, y() + 6, w() - 160, 34, FL_ALIGN_LEFT);
        fl_font(FL_HELVETICA, 13);
        fl_color(tema::accento());
        fl_draw("Oggi", x() + w() - 134, y() + 6, 50, 34, FL_ALIGN_CENTER);
        ab_draw_icon(AB_ICON_LEFT, x() + w() - 74, y() + 14, 18, FL_FOREGROUND_COLOR, FL_BACKGROUND2_COLOR);
        ab_draw_icon(AB_ICON_RIGHT, x() + w() - 38, y() + 14, 18, FL_FOREGROUND_COLOR, FL_BACKGROUND2_COLOR);

        const int l = lato(), a = alto(), sx = x() + 10, sy = y() + TESTATA;
        fl_font(FL_HELVETICA, 12);
        fl_color(tema::attenuato());
        for (int i = 0; i < 7; ++i) fl_draw(GIORNI[i], sx + i * l, sy, l, SETTIMANA, FL_ALIGN_CENTER);

        const auto oggi = date::oggiLocale();
        for (int i = 0; i < 42; ++i) {
            const auto g = primo() + days(i);
            const year_month_day d{g};
            const int gx = sx + (i % 7) * l + 2, gy = sy + SETTIMANA + (i / 7) * a + 1, gl = l - 4, ga = a - 2;
            const auto q = quante_.find(g);
            const bool piena = q != quante_.end(), delMese = d.year() / d.month() == mese_;
            const Fl_Color tinta = g > oggi ? tema::accento() : tema::verde();
            Fl_Color sfondo = FL_BACKGROUND2_COLOR;
            if (piena) {
                sfondo = fl_color_average(tinta, FL_BACKGROUND2_COLOR, 0.18f);
                fl_rectf(gx, gy, gl, ga, sfondo);
            }
            if (scelto_ == g) {
                fl_color(tinta);
                fl_rect(gx, gy, gl, ga);
                fl_rect(gx + 1, gy + 1, gl - 2, ga - 2);
            } else if (g == oggi) {
                fl_color(tema::attenuato());
                fl_rect(gx, gy, gl, ga);
            }
            fl_font(piena || g == oggi ? FL_HELVETICA_BOLD : FL_HELVETICA, 14);
            fl_color(delMese || piena ? FL_FOREGROUND_COLOR
                             : fl_color_average(FL_FOREGROUND_COLOR, FL_BACKGROUND2_COLOR, 0.4f));
            const auto numero = std::to_string(static_cast<unsigned>(d.day()));
            fl_draw(numero.c_str(), gx, gy, gl, piena ? ga - 12 : ga, FL_ALIGN_CENTER);
            if (piena) {
                // Il numero delle leggi: il giorno si riconosce anche senza distinguere i colori.
                const auto n = std::to_string(q->second) + (q->second == 1 ? " legge" : " leggi");
                fl_font(FL_HELVETICA, 10);
                fl_draw(n.c_str(), gx, gy + ga - 17, gl, 14, FL_ALIGN_CENTER);
            }
        }
    }

    int handle(int evento) override {
        if (evento == FL_ENTER || evento == FL_LEAVE) return 1;
        if (evento == FL_MOUSEWHEEL && Fl::event_inside(this) && Fl::event_dy() != 0) {
            sposta(Fl::event_dy() > 0 ? 1 : -1);
            return 1;
        }
        if (evento != FL_PUSH) return Fl_Widget::handle(evento);
        const int px = Fl::event_x() - x(), py = Fl::event_y() - y();
        if (py < TESTATA) {
            if (px >= w() - 46) sposta(1);
            else if (px >= w() - 82) sposta(-1);
            else if (px >= w() - 134) vaiA(date::oggiLocale());
            return 1;
        }
        const int colonna = (px - 10) / lato(), riga = (py - TESTATA - SETTIMANA) / alto();
        if (px < 10 || colonna > 6 || py < TESTATA + SETTIMANA || riga > 5) return 1;
        const auto g = primo() + days(riga * 7 + colonna);
        if (quante_.count(g) && suScelta) suScelta(g);
        return 1;
    }
    void sposta(int mesi) {
        mese_ += months(mesi);
        redraw();
    }

    year_month mese_{};
    std::map<date::Giorno, int> quante_;
    std::optional<date::Giorno> scelto_;
};

class TabellaVigore : public AB_Table {
public:
    enum Colonna { Data, Quando, Legge, Titolo };

    TabellaVigore(int x, int y, int w, int h) : AB_Table(x, y, w, h) {
        add_column("In vigore dal", 105, DATE);
        column_align(Data, FL_ALIGN_LEFT);
        add_column("Quando", 130);
        add_column("Atto", 240);
        add_column("Titolo", 420);
        filters_visible(0);
        multi_select(0);
        empty_text = "Nessuna legge raccolta finora";
        count_text = "%d di %d";
    }
    void aggiungi(const calendario::Voce& v, date::Giorno oggi) {
        const int r = add_row();
        cell(r, Data, v.vigore ? date::italiana(date::iso(*v.vigore)).c_str() : "");
        cell(r, Quando, calendario::quando(v.vigore, oggi).c_str());
        cell(r, Legge, v.atto.c_str());
        cell(r, Titolo, v.titolo.c_str());
        colori_.push_back(!v.vigore ? tema::ambra() : calendario::futura(v, oggi) ? tema::accento() : tema::verde());
    }
    void svuota() {
        clear_rows();
        colori_.clear();
    }

private:
    void draw_cell(int riga, int colonna, int x, int y, int w, int h, int scelta) override {
        if (colonna == Quando) fl_color(colori_[static_cast<std::size_t>(riga)]);
        AB_Table::draw_cell(riga, colonna, x, y, w, h, scelta);
    }
    std::vector<Fl_Color> colori_;
};

PaginaCalendario::PaginaCalendario(int x, int y, int w, int h, std::function<std::vector<Atto>()> leggi,
                                   std::function<void(const std::string&)> apri)
    : Fl_Group(x, y, w, h), leggi_(std::move(leggi)), apri_(std::move(apri)) {
    const int larga = w - 2 * M, fondo = y + h - M;
    x += M;
    auto* titolo = new Fl_Box(x, y, 160, 36, "Calendario");
    titolo->labelsize(24);
    titolo->labelfont(FL_BOLD);
    titolo->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    riepilogo_ = new Fl_Box(x + 160, y + 4, larga - 160, 30);
    riepilogo_->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    y += 48;

    auto* corpo = new Fl_Group(x, y, larga, fondo - y);
    auto* sinistra = new Fl_Group(x, y, LARGA_MESE, fondo - y);
    mese_ = new Mese(x, y, LARGA_MESE, ALTA_MESE);
    mese_->suScelta = [this](date::Giorno g) { scegliGiorno(g); };
    const int sy = y + ALTA_MESE + 12;
    auto* scheda = new Fl_Group(x, sy, LARGA_MESE, fondo - sy);
    scheda->box(AB_UP_BOX);
    scheda->color(FL_BACKGROUND2_COLOR);
    dettaglio_ = new Fl_Text_Display(x + 10, sy + 10, LARGA_MESE - 14, scheda->h() - H - 30);
    dettaglio_->box(FL_FLAT_BOX);
    dettaglio_->buffer(testo_);
    dettaglio_->highlight_data(&stile_, STILI, 2, 'A', nullptr, nullptr);
    dettaglio_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    mostra_ = new Fl_Button(x + 14, fondo - H - 12, 170, H, "Vedi il riassunto");
    scheda->resizable(dettaglio_);
    scheda->end();
    sinistra->resizable(scheda);
    sinistra->end();
    tabella_ = new TabellaVigore(x + LARGA_MESE + 12, y, larga - LARGA_MESE - 12, fondo - y);
    corpo->resizable(tabella_);
    corpo->end();
    resizable(corpo);
    end();

    const auto mostra = [](Fl_Widget*, void* p) {
        auto* c = static_cast<PaginaCalendario*>(p);
        const int r = c->tabella_->value();
        if (r >= 0) c->apri_(c->voci_[static_cast<std::size_t>(r)].codice);
    };
    mostra_->callback(mostra, this);
    tabella_->callback(
        [](Fl_Widget*, void* p) {
            auto* c = static_cast<PaginaCalendario*>(p);
            // Doppio clic o Invio aprono la legge.
            if (Fl::callback_reason() == FL_REASON_RESELECTED) c->mostra_->do_callback();
            else c->mostraScelta();
        },
        this);
}

void PaginaCalendario::carica() {
    const int riga = tabella_->value();
    const std::string scelta = riga >= 0 ? voci_[static_cast<std::size_t>(riga)].codice : "";
    const auto oggi = date::oggiLocale();
    tabella_->svuota();
    voci_.clear();
    std::map<std::string, std::vector<std::string>> particolari;
    for (const auto& a : leggi_()) {
        voci_.push_back(calendario::voce(a));
        particolari[a.codice] = calendario::decorrenzeParticolari(a);
    }
    calendario::ordina(voci_, oggi);

    particolari_.clear();
    std::map<date::Giorno, int> quante;
    int future = 0, senzaData = 0, daScegliere = voci_.empty() ? -1 : 0;
    for (std::size_t i = 0; i < voci_.size(); ++i) {
        const auto& v = voci_[i];
        tabella_->aggiungi(v, oggi);
        particolari_.push_back(particolari[v.codice]);
        if (v.vigore) ++quante[*v.vigore];
        else ++senzaData;
        if (calendario::futura(v, oggi)) ++future;
        if (v.codice == scelta) daScegliere = static_cast<int>(i);
    }
    mese_->giorni(std::move(quante));
    std::string t = std::to_string(future) + " in arrivo  ·  " +
                    std::to_string(static_cast<int>(voci_.size()) - future - senzaData) + " già in vigore";
    if (senzaData > 0) t += "  ·  " + std::to_string(senzaData) + " senza data";
    riepilogo_->copy_label(t.c_str());
    tabella_->value(daScegliere);
    mostraScelta();
}

void PaginaCalendario::scegliGiorno(date::Giorno g) {
    for (std::size_t i = 0; i < voci_.size(); ++i)
        if (voci_[i].vigore == g) {
            // Una ricerca attiva nasconderebbe la legge scelta.
            tabella_->search("");
            tabella_->value(static_cast<int>(i));
            tabella_->show_row(static_cast<int>(i));
            mostraScelta();
            return;
        }
}

void PaginaCalendario::mostraScelta() {
    std::string t, s;
    const auto scrivi = [&](const std::string& pezzo, char stile) {
        t += pezzo;
        s += std::string(pezzo.size(), stile);
    };
    const int r = tabella_->value();
    if (r < 0) {
        mese_->scelto(std::nullopt);
        mostra_->deactivate();
    } else {
        const auto& v = voci_[static_cast<std::size_t>(r)];
        mese_->scelto(v.vigore);
        scrivi(v.atto + "\n", 'B');
        scrivi("In vigore dal: ", 'B');
        scrivi((v.vigore ? date::italiana(date::iso(*v.vigore)) : std::string("non indicato")) + "\n", 'A');
        const auto& diverse = particolari_[static_cast<std::size_t>(r)];
        if (!diverse.empty()) scrivi("\nAlcune parti hanno una decorrenza propria. Dal testo:\n", 'B');
        for (const auto& d : diverse) scrivi("«" + d + "»\n", 'A');
        scrivi("\n" + v.titolo, 'A');
        mostra_->activate();
    }
    stile_.text(s.c_str());
    testo_.text(t.c_str());
    dettaglio_->scroll(0, 0);
}

void PaginaCalendario::aggiornaColori() {
    riepilogo_->labelcolor(tema::attenuato());
    redraw();
}

}  // namespace leggibot::ui
