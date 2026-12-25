#include "FinestraImpostazioni.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>

#include <cstdlib>
#include <string>

#include "Configurazione.h"
#include "Testo.h"

namespace leggibot::ui {

namespace {

struct Scelta {
    Fl_Input* campo;
    const char* titolo;
    const char* filtro;
};

void sfoglia(Fl_Widget*, void* dati) {
    const auto& s = *static_cast<Scelta*>(dati);
    Fl_Native_File_Chooser f(Fl_Native_File_Chooser::BROWSE_FILE);
    f.title(s.titolo);
    f.filter(s.filtro);
    if (*s.campo->value()) f.directory(versoUtf8(daUtf8(s.campo->value()).parent_path()).c_str());
    if (f.show() == 0 && f.filename()) s.campo->value(f.filename());
}

// Il valore numerico del campo, oppure -1 se è fuori dai limiti.
int numero(const Fl_Int_Input& campo, int minimo, int massimo) {
    const long v = std::strtol(campo.value(), nullptr, 10);
    return v < minimo || v > massimo ? -1 : static_cast<int>(v);
}

}  // namespace

bool modificaImpostazioni(const std::filesystem::path& config) {
    Configurazione c;
    if (std::filesystem::exists(config)) {
        try {
            c = leggiConfigurazione(config);
        } catch (const std::exception& e) {
            fl_alert("%s", e.what());
            return false;
        }
    }

    Fl_Double_Window w(700, 350, "Impostazioni di LeggiBot");
    constexpr int X = 170, L = 400, H = 30;
    Fl_Input canale(X, 20, L + 110, H, "Canale Telegram ");
    canale.value(c.canale.c_str());
    canale.tooltip("Per esempio @mio_canale, oppure l'id numerico di un canale privato");
    Fl_Input server(X, 65, L, H, "llama-server ");
    server.value(versoUtf8(c.programmaServer).c_str());
    Fl_Button sfogliaServer(X + L + 10, 65, 100, H, "Sfoglia...");
    Fl_Input modello(X, 110, L, H, "Modello (.gguf) ");
    modello.value(versoUtf8(c.fileModello).c_str());
    Fl_Button sfogliaModello(X + L + 10, 110, 100, H, "Sfoglia...");
    Fl_Int_Input contesto(X, 155, 110, H, "Contesto ");
    contesto.value(std::to_string(c.contestoServer).c_str());
    Fl_Box notaContesto(X + 120, 155, 390, H, "token: più è grande, più memoria serve (minimo 4096)");
    notaContesto.align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    Fl_Int_Input attesa(X, 200, 110, H, "Attesa massima ");
    attesa.value(std::to_string(c.attesaModelloSecondi).c_str());
    Fl_Box notaAttesa(X + 120, 200, 390, H, "secondi per risposta (3600 senza scheda video)");
    notaAttesa.align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    Fl_Box notaToken(20, 245, 660, 40,
                     "Il token del bot non si scrive qui: va nella variabile d'ambiente LEGGIBOT_TOKEN.");
    notaToken.align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    Fl_Button annulla(450, 300, 110, 34, "Annulla");
    Fl_Return_Button salva(570, 300, 110, 34, "Salva");
    w.end();

#ifdef _WIN32
    Scelta sceltaServer{&server, "Scegli llama-server.exe", "Programmi\t*.exe"};
#else
    Scelta sceltaServer{&server, "Scegli llama-server", ""};
#endif
    Scelta sceltaModello{&modello, "Scegli il modello", "Modelli GGUF\t*.gguf"};
    sfogliaServer.callback(sfoglia, &sceltaServer);
    sfogliaModello.callback(sfoglia, &sceltaModello);

    bool salvato = false;
    annulla.callback([](Fl_Widget* b, void*) { b->window()->hide(); });
    auto alSalvataggio = [&] {
        Impostazioni i;
        i.canale = testo::ripulisci(canale.value());
        i.programmaServer = testo::ripulisci(server.value());
        i.fileModello = testo::ripulisci(modello.value());
        i.contestoServer = numero(contesto, 4096, 1048576);
        i.attesaModelloSecondi = numero(attesa, 30, 7200);
        if (i.contestoServer < 0) return fl_alert("Il contesto deve essere un numero tra 4096 e 1048576.");
        if (i.attesaModelloSecondi < 0) return fl_alert("L'attesa deve essere un numero tra 30 e 7200 secondi.");
        try {
            salvaImpostazioni(config, i);
            salvato = true;
            w.hide();
        } catch (const std::exception& e) {
            fl_alert("Impostazioni non salvate: %s", e.what());
        }
    };
    salva.callback([](Fl_Widget*, void* f) { (*static_cast<decltype(alSalvataggio)*>(f))(); }, &alSalvataggio);

    w.set_modal();
    w.show();
    while (w.shown()) Fl::wait();
    return salvato;
}

}  // namespace leggibot::ui
