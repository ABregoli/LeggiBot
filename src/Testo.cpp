#include "Testo.h"

#include <Poco/Base64Decoder.h>
#include <Poco/Exception.h>
#include <Poco/SHA1Engine.h>

#include <iterator>
#include <sstream>

#include "Errori.h"

namespace leggibot::testo {

namespace {
bool spazio(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\f' || c == '\v'; }
bool continuazione(char c) { return (static_cast<unsigned char>(c) & 0xC0) == 0x80; }
}  // namespace

std::string ripulisci(std::string_view s) {
    while (!s.empty() && spazio(s.front())) s.remove_prefix(1);
    while (!s.empty() && spazio(s.back())) s.remove_suffix(1);
    return std::string(s);
}

std::string compatta(std::string_view s) {
    std::string r;
    r.reserve(s.size());
    bool attesa = false;
    for (char c : s) {
        if (spazio(c)) {
            attesa = !r.empty();
            continue;
        }
        if (attesa) r += ' ';
        attesa = false;
        r += c;
    }
    return r;
}

std::string minuscolo(std::string_view s) {
    std::string r(s);
    for (char& c : r)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return r;
}

std::string sostituisci(std::string s, std::string_view da, std::string_view a) {
    if (da.empty()) return s;
    for (std::size_t p = 0; (p = s.find(da, p)) != std::string::npos; p += a.size()) s.replace(p, da.size(), a);
    return s;
}

bool contiene(std::string_view s, std::string_view cosa) { return s.find(cosa) != std::string_view::npos; }

std::vector<std::string> righe(std::string_view s) {
    std::vector<std::string> r;
    std::size_t inizio = 0;
    while (inizio <= s.size()) {
        const auto fine = s.find('\n', inizio);
        r.emplace_back(s.substr(inizio, fine == std::string_view::npos ? fine : fine - inizio));
        if (fine == std::string_view::npos) break;
        inizio = fine + 1;
    }
    return r;
}

std::string escapeHtml(std::string_view s) {
    std::string r;
    r.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
            case '&': r += "&amp;"; break;
            case '<': r += "&lt;"; break;
            case '>': r += "&gt;"; break;
            case '"': r += "&quot;"; break;
            default: r += c;
        }
    }
    return r;
}

std::size_t lunghezzaUtf16(std::string_view s) {
    std::size_t n = 0;
    for (char c : s) {
        if (continuazione(c)) continue;
        // I caratteri da 4 byte (es. le emoji) occupano due unità UTF-16.
        n += (static_cast<unsigned char>(c) >= 0xF0) ? 2 : 1;
    }
    return n;
}

std::size_t confineUtf8(std::string_view s, std::size_t pos) {
    if (pos >= s.size()) return s.size();
    while (pos > 0 && continuazione(s[pos])) --pos;
    return pos;
}

std::string accorcia(std::string_view s, std::size_t massimo) {
    if (lunghezzaUtf16(s) <= massimo) return std::string(s);
    if (massimo == 0) return {};
    std::size_t unita = 0, taglio = 0, ultimoSpazio = 0;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t dopo = i + 1;
        while (dopo < s.size() && continuazione(s[dopo])) ++dopo;
        const std::size_t peso = static_cast<unsigned char>(s[i]) >= 0xF0 ? 2 : 1;
        if (unita + peso > massimo - 1) break;
        if (spazio(s[i])) ultimoSpazio = i;
        unita += peso;
        taglio = i = dopo;
    }
    // Mai a metà parola: un numero tagliato cambierebbe significato.
    if (ultimoSpazio > 0) taglio = ultimoSpazio;
    return ripulisci(s.substr(0, taglio)) + "…";
}

std::string decodificaBase64(std::string_view s) {
    try {
        std::istringstream in{std::string(s)};
        Poco::Base64Decoder dec(in);
        return std::string(std::istreambuf_iterator<char>(dec), {});
    } catch (const Poco::Exception&) {
        throw ErroreDati("contenuto Base64 non valido");
    }
}

std::string sha1(std::string_view s) {
    Poco::SHA1Engine motore;
    motore.update(s.data(), s.size());
    return Poco::DigestEngine::digestToHex(motore.digest());
}

}  // namespace leggibot::testo
