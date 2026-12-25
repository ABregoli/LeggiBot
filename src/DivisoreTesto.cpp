#include "DivisoreTesto.h"

#include <algorithm>

#include "Testo.h"

namespace leggibot {

namespace {

bool cifra(char c) { return c >= '0' && c <= '9'; }

// Vero se in "pos" (subito dopo un a capo) comincia un comma: "2. " oppure "2-bis. "
bool inizioComma(std::string_view t, std::size_t pos) {
    while (pos < t.size() && t[pos] == ' ') ++pos;
    const auto inizio = pos;
    while (pos < t.size() && cifra(t[pos])) ++pos;
    if (pos == inizio || pos - inizio > 4) return false;
    if (pos < t.size() && t[pos] == '-') {
        ++pos;
        while (pos < t.size() && t[pos] >= 'a' && t[pos] <= 'z') ++pos;
    }
    return pos + 1 < t.size() && t[pos] == '.' && t[pos + 1] == ' ';
}

// Miglior punto di taglio entro "massimo", mai nella prima metà del blocco se si può evitare.
std::size_t puntoDiTaglio(std::string_view t, std::size_t massimo) {
    const std::size_t minimo = massimo / 2;
    for (std::size_t p = massimo; p > minimo; --p)
        if (t[p - 1] == '\n' && inizioComma(t, p)) return p;
    for (std::size_t p = massimo; p > minimo; --p)
        if (t[p - 1] == '\n') return p;
    for (std::size_t p = massimo; p > minimo; --p)
        if (t[p - 1] == ' ' && p >= 2 && (t[p - 2] == '.' || t[p - 2] == ';')) return p;
    for (std::size_t p = massimo; p > minimo; --p)
        if (t[p - 1] == ' ') return p;
    const auto p = testo::confineUtf8(t, massimo);
    return p > 0 ? p : massimo;
}

}  // namespace

std::string senzaPremesse(const std::string& t) {
    static const char* formule[] = {"la seguente legge:", "il seguente decreto-legge:",
                                    "il seguente decreto legislativo:"};
    const auto basso = testo::minuscolo(t.substr(0, std::min<std::size_t>(t.size(), 60000)));
    for (const char* f : formule) {
        const auto p = basso.find(f);
        if (p != std::string::npos) return testo::ripulisci(std::string_view(t).substr(p + std::string(f).size()));
    }
    return t;
}

std::vector<std::string> spezza(std::string_view t, std::size_t massimo) {
    massimo = std::max<std::size_t>(massimo, 16);
    std::vector<std::string> r;
    while (t.size() > massimo) {
        const auto p = puntoDiTaglio(t, massimo);
        r.emplace_back(t.substr(0, p));
        t.remove_prefix(p);
    }
    if (!t.empty()) r.emplace_back(t);
    return r;
}

std::vector<std::string> dividiPerArticoli(const std::vector<Parte>& parti, std::size_t massimo) {
    std::vector<std::string> blocchi;
    std::string attuale;
    const auto chiudi = [&] {
        if (!attuale.empty()) blocchi.push_back(std::move(attuale));
        attuale.clear();
    };
    for (const auto& p : parti) {
        std::string titolo = "[" + p.etichetta + (p.rubrica.empty() ? "" : " - " + p.rubrica) + "]\n";
        const std::string pezzo = titolo + p.testo + "\n\n";
        if (pezzo.size() <= massimo) {
            if (attuale.size() + pezzo.size() > massimo) chiudi();
            attuale += pezzo;
            continue;
        }
        // Articolo troppo lungo: ogni pezzo ripete l'etichetta, così il modello sa di che articolo si tratta.
        chiudi();
        titolo = "[" + p.etichetta + ", continua]\n";
        const std::size_t spazio = massimo > titolo.size() + 200 ? massimo - titolo.size() : massimo;
        for (auto& s : spezza(p.testo, spazio)) blocchi.push_back(titolo + s);
    }
    chiudi();
    return blocchi;
}

}  // namespace leggibot
