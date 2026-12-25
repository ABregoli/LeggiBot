// LeggiBotUI: finestra per usare LeggiBot senza la riga di comando.
#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <algorithm>
#include <filesystem>
#include <string>

#include "FinestraPrincipale.h"
#include "Tema.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

std::filesystem::path cartellaProgramma([[maybe_unused]] char** argv) {
#ifdef _WIN32
    std::wstring percorso(32768, L'\0');
    percorso.resize(GetModuleFileNameW(nullptr, percorso.data(), static_cast<DWORD>(percorso.size())));
    return std::filesystem::path(percorso).parent_path();
#else
    return std::filesystem::absolute(argv[0]).parent_path();
#endif
}

// L'icona contenuta nel programma, nelle misure della barra delle applicazioni e del titolo.
void mettiIcona() {
#ifdef _WIN32
    const auto carica = [](int larga, int alta) {
        return static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON,
                                             GetSystemMetrics(larga), GetSystemMetrics(alta), LR_DEFAULTCOLOR));
    };
    Fl_Window::default_icons(carica(SM_CXICON, SM_CYICON), carica(SM_CXSMICON, SM_CYSMICON));
#endif
}

}  // namespace

int main(int, char** argv) {
    Fl::lock();  // abilita i messaggi dagli altri thread
    leggibot::ui::tema::prepara();
    mettiIcona();
    fl_message_title_default("LeggiBot");
    fl_close = "Chiudi";
    try {
        leggibot::ui::FinestraPrincipale finestra(cartellaProgramma(argv));
        // Sugli schermi piccoli o molto ingranditi la finestra deve starci tutta.
        int x, y, larga, alta;
        Fl::screen_work_area(x, y, larga, alta);
        finestra.size(std::min(finestra.w(), larga), std::min(finestra.h(), alta - 40));
        finestra.show();
        leggibot::ui::tema::barraDelTitolo(finestra);
        return Fl::run();
    } catch (const std::exception& e) {
        fl_alert("LeggiBot non può partire: %s", e.what());
        return 1;
    }
}
