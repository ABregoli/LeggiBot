#include "Token.h"

#include <algorithm>
#include <cstdlib>

#include "Testo.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace leggibot {

namespace {

#ifdef _WIN32
std::string dalRegistro(HKEY radice, const wchar_t* chiave, const std::string& nome) {
    wchar_t valore[1024] = {};
    DWORD dimensione = sizeof valore;
    const std::wstring largo(nome.begin(), nome.end());  // i nomi delle variabili sono ASCII
    if (RegGetValueW(radice, chiave, largo.c_str(), RRF_RT_REG_SZ, nullptr, valore, &dimensione) != ERROR_SUCCESS)
        return {};
    std::string r;
    // Token e chiavi sono solo ASCII: un carattere diverso diventa "?" e li rende non validi.
    for (const wchar_t* c = valore; *c; ++c) r += *c < 128 ? static_cast<char>(*c) : '?';
    return r;
}
#endif

std::vector<std::string> cerca(const std::string& nome) {
    std::vector<std::string> candidati;
#ifdef _WIN32
    char* v = nullptr;
    std::size_t n = 0;
    if (_dupenv_s(&v, &n, nome.c_str()) == 0 && v) candidati.emplace_back(v);
    std::free(v);
    candidati.push_back(dalRegistro(HKEY_CURRENT_USER, L"Environment", nome));
    candidati.push_back(
        dalRegistro(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment", nome));
#else
    if (const char* v = std::getenv(nome.c_str())) candidati.emplace_back(v);
#endif
    return candidati;
}

std::string pulito(const std::string& valore) {
    auto t = testo::ripulisci(valore);
    if (t.size() >= 2 && t.front() == t.back() && (t.front() == '"' || t.front() == '\''))
        t = testo::ripulisci(t.substr(1, t.size() - 2));
    return t;
}

}  // namespace

std::string leggiToken() { return scegliToken(cerca("LEGGIBOT_TOKEN")); }
std::string leggiChiaveIa() { return scegliChiave(cerca("LEGGIBOT_CHIAVE_IA")); }

std::string scegliChiave(const std::vector<std::string>& candidati) {
    for (const auto& c : candidati) {
        const auto t = pulito(c);
        if (!t.empty() && std::all_of(t.begin(), t.end(), [](char x) { return x > ' ' && x < 127; })) return t;
    }
    return {};
}

std::string scegliToken(const std::vector<std::string>& candidati) {
    std::string primo;
    for (const auto& c : candidati) {
        const auto t = pulito(c);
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
