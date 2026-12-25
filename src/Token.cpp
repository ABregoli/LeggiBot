#include "Token.h"

#include <cstdlib>

#include "Testo.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace leggibot {

namespace {

#ifdef _WIN32
std::string dalRegistro(HKEY radice, const wchar_t* chiave) {
    wchar_t valore[1024] = {};
    DWORD dimensione = sizeof valore;
    if (RegGetValueW(radice, chiave, L"LEGGIBOT_TOKEN", RRF_RT_REG_SZ, nullptr, valore, &dimensione) != ERROR_SUCCESS)
        return {};
    std::string r;
    // Un token è solo ASCII: un carattere diverso diventa "?" e lo rende non valido.
    for (const wchar_t* c = valore; *c; ++c) r += *c < 128 ? static_cast<char>(*c) : '?';
    return r;
}
#endif

}  // namespace

std::string leggiToken() {
    std::vector<std::string> candidati;
#ifdef _WIN32
    char* v = nullptr;
    std::size_t n = 0;
    if (_dupenv_s(&v, &n, "LEGGIBOT_TOKEN") == 0 && v) candidati.emplace_back(v);
    std::free(v);
    candidati.push_back(dalRegistro(HKEY_CURRENT_USER, L"Environment"));
    candidati.push_back(
        dalRegistro(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment"));
#else
    if (const char* v = std::getenv("LEGGIBOT_TOKEN")) candidati.emplace_back(v);
#endif
    return scegliToken(candidati);
}

std::string scegliToken(const std::vector<std::string>& candidati) {
    std::string primo;
    for (const auto& c : candidati) {
        auto t = testo::ripulisci(c);
        if (t.size() >= 2 && t.front() == t.back() && (t.front() == '"' || t.front() == '\''))
            t = testo::ripulisci(t.substr(1, t.size() - 2));
        if (tokenValido(t)) return t;
        if (primo.empty()) primo = t;
    }
    return primo;
}

bool tokenValido(const std::string& t) {
    const auto due = t.find(':');
    if (due == std::string::npos || due == 0 || t.size() - due - 1 < 20) return false;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const char c = t[i];
        const bool cifra = c >= '0' && c <= '9';
        const bool lettera = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
        if (i < due ? !cifra : (i > due && !cifra && !lettera)) return false;
    }
    return true;
}

}  // namespace leggibot
