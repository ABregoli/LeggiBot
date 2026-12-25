#include "Tema.h"

#include <FL/Fl.H>
#include <FL/fl_draw.H>

#include <cstdlib>
#include <string_view>

#ifdef _WIN32
#include <FL/platform.H>
#include <windows.h>
#include <dwmapi.h>
#endif

namespace leggibot::ui::tema {

namespace {

bool temaScuro = false;

bool scuroNelSistema() {
#ifdef _WIN32
    DWORD chiaro = 1, dimensione = sizeof chiaro;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &chiaro, &dimensione);
    return chiaro == 0;
#else
    const char* t = std::getenv("LEGGIBOT_TEMA");
    return t && std::string_view(t) == "scuro";
#endif
}

void applica() {
    if (temaScuro) {
        Fl::background(32, 32, 32);
        Fl::background2(43, 43, 43);
        Fl::foreground(240, 240, 240);
    } else {
        Fl::background(243, 243, 243);
        Fl::background2(255, 255, 255);
        Fl::foreground(27, 27, 27);
    }
}

}  // namespace

void prepara() {
    Fl::scheme("AB_Modern");
    temaScuro = scuroNelSistema();
    applica();
}

bool aggiorna() {
    if (scuroNelSistema() == temaScuro) return false;
    temaScuro = !temaScuro;
    applica();
    return true;
}

bool scuro() { return temaScuro; }

void barraDelTitolo([[maybe_unused]] Fl_Window& finestra) {
#ifdef _WIN32
    if (!finestra.shown()) return;
    const BOOL attiva = temaScuro;
    constexpr DWORD BARRA_SCURA = 20;  // DWMWA_USE_IMMERSIVE_DARK_MODE, assente negli SDK meno recenti
    DwmSetWindowAttribute(fl_xid(&finestra), BARRA_SCURA, &attiva, sizeof attiva);
#endif
}

Fl_Color attenuato() { return fl_color_average(FL_FOREGROUND_COLOR, FL_BACKGROUND_COLOR, 0.65f); }
Fl_Color verde() { return temaScuro ? fl_rgb_color(108, 203, 95) : fl_rgb_color(15, 123, 15); }
Fl_Color ambra() { return temaScuro ? fl_rgb_color(252, 225, 0) : fl_rgb_color(157, 93, 0); }
Fl_Color rosso() { return temaScuro ? fl_rgb_color(255, 153, 164) : fl_rgb_color(196, 43, 28); }
Fl_Color accento() { return temaScuro ? fl_rgb_color(96, 205, 255) : FL_SELECTION_COLOR; }

}  // namespace leggibot::ui::tema
