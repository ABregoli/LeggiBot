// LeggiBotUI: finestra per usare LeggiBot senza la riga di comando.
#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <filesystem>
#include <string>

#include "FinestraPrincipale.h"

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

}  // namespace

int main(int, char** argv) {
    Fl::lock();  // abilita i messaggi dagli altri thread
    // AB_Modern c'è solo nella FLTK modificata: altrimenti si usa uno schema standard.
    Fl::scheme("AB_Modern");
    if (!Fl::is_scheme("AB_Modern")) Fl::scheme("gtk+");
    fl_message_title_default("LeggiBot");
    try {
        leggibot::ui::FinestraPrincipale finestra(cartellaProgramma(argv));
        finestra.show();
        return Fl::run();
    } catch (const std::exception& e) {
        fl_alert("LeggiBot non può partire: %s", e.what());
        return 1;
    }
}
