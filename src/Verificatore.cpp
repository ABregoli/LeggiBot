#include "Verificatore.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <map>

#include "Testo.h"

namespace leggibot {

namespace {

struct Pezzo {
    bool numero = false;
    std::string testo;
};

bool cifra(char c) { return c >= '0' && c <= '9'; }

// Divide in numeri, parole e singoli simboli, dopo aver uniformato le varianti tipografiche.
std::vector<Pezzo> scomponi(std::string_view originale) {
    std::string s = testo::minuscolo(originale);
    for (const auto& [da, a] : std::initializer_list<std::pair<const char*, const char*>>{
             {"€", " euro "}, {"%", " percento "}, {"\xC2\xA0", " "}, {"\xE2\x80\xAF", " "},
             {"°", " "}, {"º", " "}, {"’", " "}, {"'", " "}, {"–", " - "}, {"−", " - "}})
        s = testo::sostituisci(std::move(s), da, a);

    std::vector<Pezzo> r;
    for (std::size_t i = 0; i < s.size();) {
        const char c = s[i];
        const auto u = static_cast<unsigned char>(c);
        if (cifra(c)) {
            std::size_t f = i + 1;
            while (f < s.size() && (cifra(s[f]) || ((s[f] == '.' || s[f] == ',') && f + 1 < s.size() && cifra(s[f + 1]))))
                ++f;
            r.push_back({true, s.substr(i, f - i)});
            i = f;
        } else if ((c >= 'a' && c <= 'z') || u >= 0x80) {
            std::size_t f = i + 1;
            while (f < s.size() && ((s[f] >= 'a' && s[f] <= 'z') || static_cast<unsigned char>(s[f]) >= 0x80)) ++f;
            r.push_back({false, s.substr(i, f - i)});
            i = f;
        } else {
            if (c == '/' || c == '-') r.push_back({false, std::string(1, c)});
            ++i;
        }
    }
    return r;
}

// Notazione italiana: "1.500.000,50" -> interi "1500000", decimali "5".
struct Decimale {
    std::string interi, decimali;
};

Decimale leggiDecimale(const std::string& t) {
    std::string interi, decimali;
    const auto virgola = t.rfind(',');
    std::string sinistra = virgola == std::string::npos ? t : t.substr(0, virgola);
    if (virgola != std::string::npos) decimali = t.substr(virgola + 1);
    // I punti separano le migliaia solo se seguiti da gruppi di tre cifre; altrimenti "1.5" è decimale.
    const auto punto = sinistra.find('.');
    if (punto != std::string::npos && virgola == std::string::npos && sinistra.rfind('.') == punto &&
        sinistra.size() - punto - 1 != 3) {
        decimali = sinistra.substr(punto + 1);
        sinistra = sinistra.substr(0, punto);
    }
    for (char c : sinistra)
        if (cifra(c)) interi += c;
    decimali.erase(std::remove_if(decimali.begin(), decimali.end(), [](char c) { return !cifra(c); }), decimali.end());
    return {interi, decimali};
}

// Moltiplica per 10^zeri spostando la virgola: nessun errore di arrotondamento.
std::string canonico(const std::string& t, std::size_t zeri = 0) {
    auto [i, d] = leggiDecimale(t);
    for (std::size_t k = 0; k < zeri; ++k) {
        if (d.empty()) {
            i += '0';
        } else {
            i += d.front();
            d.erase(0, 1);
        }
    }
    while (!d.empty() && d.back() == '0') d.pop_back();
    const auto primo = i.find_first_not_of('0');
    i = primo == std::string::npos ? "0" : i.substr(primo);
    return d.empty() ? i : i + "," + d;
}

std::size_t zeriScala(const std::string& p) {
    if (p == "mila") return 3;
    if (p == "milione" || p == "milioni" || p == "mln") return 6;
    if (p == "miliardo" || p == "miliardi" || p == "mld") return 9;
    return 0;
}

int mese(const std::string& p) {
    static const std::array<const char*, 12> nomi{"gennaio", "febbraio", "marzo",     "aprile",  "maggio",   "giugno",
                                                  "luglio",  "agosto",   "settembre", "ottobre", "novembre", "dicembre"};
    for (std::size_t i = 0; i < nomi.size(); ++i)
        if (p == nomi[i]) return static_cast<int>(i) + 1;
    return 0;
}

// Le leggi scrivono spesso in lettere le percentuali: "dieci per cento".
std::string numeroInLettere(const std::string& p) {
    static const std::map<std::string, int> tabella = [] {
        const char* unita[] = {"",       "uno",    "due",       "tre",     "quattro", "cinque",  "sei",
                               "sette",  "otto",   "nove",      "dieci",   "undici",  "dodici",  "tredici",
                               "quattordici", "quindici", "sedici", "diciassette", "diciotto", "diciannove"};
        const char* decine[] = {"", "", "venti", "trenta", "quaranta", "cinquanta", "sessanta", "settanta", "ottanta", "novanta"};
        std::map<std::string, int> m;
        for (int i = 1; i < 20; ++i) m[unita[i]] = i;
        for (int d = 2; d < 10; ++d) {
            const std::string base = decine[d];
            m[base] = d * 10;
            for (int u = 1; u < 10; ++u) {
                // "ventuno" e "ventotto" perdono la vocale finale della decina.
                const bool elide = u == 1 || u == 8;
                m[(elide ? base.substr(0, base.size() - 1) : base) + unita[u]] = d * 10 + u;
            }
            m[base + "tré"] = d * 10 + 3;
        }
        m["un"] = 1;
        m["cento"] = 100;
        return m;
    }();
    const auto i = tabella.find(p);
    return i == tabella.end() ? std::string() : std::to_string(i->second);
}

std::string due(int n) {
    char b[16];
    std::snprintf(b, sizeof b, "%02d", n);
    return b;
}

int interoBreve(const std::string& t, std::size_t massimoCifre) {
    if (t.empty() || t.size() > massimoCifre || !std::all_of(t.begin(), t.end(), cifra)) return -1;
    return std::stoi(t);
}

int anno(const std::string& t) {
    const int a = t.size() == 4 ? interoBreve(t, 4) : -1;
    return a >= 1800 && a <= 2200 ? a : -1;
}

}  // namespace

std::vector<Valore> estraiValori(std::string_view testoIn) {
    const auto p = scomponi(testoIn);
    const std::size_t n = p.size();
    std::vector<Valore> r;
    const auto parola = [&](std::size_t i, const char* v) { return i < n && !p[i].numero && p[i].testo == v; };
    const auto num = [&](std::size_t i) { return i < n && p[i].numero; };
    const auto unisci = [&](std::size_t da, std::size_t a) {
        std::string s;
        for (std::size_t i = da; i < a; ++i) s += (s.empty() ? "" : " ") + p[i].testo;
        return testo::sostituisci(testo::sostituisci(s, " percento", "%"), " / ", "/");
    };
    const auto perCento = [&](std::size_t i) -> std::size_t {
        if (parola(i, "percento")) return 1;
        return parola(i, "per") && parola(i + 1, "cento") ? 2 : 0;
    };

    for (std::size_t i = 0; i < n;) {
        // Date numeriche: 22/12/2026, 22-12-2026, 2026-12-22
        if (num(i) && num(i + 2) && num(i + 4) && (parola(i + 1, "/") || parola(i + 1, "-")) &&
            p[i + 3].testo == p[i + 1].testo) {
            int g = interoBreve(p[i].testo, 2), m = interoBreve(p[i + 2].testo, 2), a = anno(p[i + 4].testo);
            if (a < 0) {
                a = anno(p[i].testo);
                g = interoBreve(p[i + 4].testo, 2);
            }
            if (a > 0 && m >= 1 && m <= 12 && g >= 1 && g <= 31) {
                r.push_back({GenereValore::Data, std::to_string(a) + "-" + due(m) + "-" + due(g), unisci(i, i + 5), ""});
                i += 5;
                continue;
            }
        }
        // Date in lettere: "1° gennaio 2027", "primo gennaio", "31 dicembre"
        const int g = num(i) ? interoBreve(p[i].testo, 2) : (parola(i, "primo") ? 1 : -1);
        if (g >= 1 && g <= 31 && i + 1 < n && mese(p[i + 1].testo)) {
            const int m = mese(p[i + 1].testo);
            const int a = num(i + 2) ? anno(p[i + 2].testo) : -1;
            const std::size_t fine = i + (a > 0 ? 3 : 2);
            r.push_back({GenereValore::Data, (a > 0 ? std::to_string(a) : std::string("*")) + "-" + due(m) + "-" + due(g),
                         unisci(i, fine), ""});
            i = fine;
            continue;
        }
        // "gennaio 2027"
        if (!p[i].numero && mese(p[i].testo) && num(i + 1) && anno(p[i + 1].testo) > 0) {
            r.push_back({GenereValore::Data, p[i + 1].testo + "-" + due(mese(p[i].testo)) + "-*", unisci(i, i + 2), ""});
            i += 2;
            continue;
        }
        // Percentuali in lettere
        if (!p[i].numero) {
            if (const auto l = perCento(i + 1)) {
                const auto v = numeroInLettere(p[i].testo);
                if (!v.empty()) {
                    r.push_back({GenereValore::Percentuale, v, unisci(i, i + 1 + l), v});
                    i += 1 + l;
                    continue;
                }
            }
        }
        // "euro 1.500" oppure "euro 2 milioni"
        if (parola(i, "euro") && num(i + 1)) {
            const auto z = i + 2 < n ? zeriScala(p[i + 2].testo) : 0;
            const std::size_t fine = i + 2 + (z ? 1 : 0);
            r.push_back({GenereValore::Importo, canonico(p[i + 1].testo, z), unisci(i, fine), canonico(p[i + 1].testo)});
            i = fine;
            continue;
        }
        if (num(i)) {
            const auto& t = p[i].testo;
            if (const auto l = perCento(i + 1)) {
                r.push_back({GenereValore::Percentuale, canonico(t), unisci(i, i + 1 + l), canonico(t)});
                i += 1 + l;
                continue;
            }
            const auto z = i + 1 < n ? zeriScala(p[i + 1].testo) : 0;
            std::size_t f = i + 1 + (z ? 1 : 0);
            if (parola(f, "di") && parola(f + 1, "euro")) ++f;
            const bool valuta = parola(f, "euro");
            // "1.000 euro 500": l'"euro" appartiene al numero che lo precede.
            if (z || valuta) {
                const std::size_t fine = valuta ? f + 1 : i + 2;
                r.push_back({GenereValore::Importo, canonico(t, z), unisci(i, fine), canonico(t)});
                i = fine;
                continue;
            }
            r.push_back({GenereValore::Numero, canonico(t), t, canonico(t)});
        }
        ++i;
    }
    return r;
}

Verificatore::Verificatore(std::string_view originale) {
    for (const auto& v : estraiValori(originale)) {
        switch (v.genere) {
            case GenereValore::Importo: importi_.insert(v.canonico); break;
            case GenereValore::Percentuale: percentuali_.insert(v.canonico); break;
            case GenereValore::Data:
                date_.insert(v.canonico);
                // Una data completa conferma anche "31 dicembre" e "dicembre 2026".
                if (v.canonico[0] != '*') {
                    date_.insert("*" + v.canonico.substr(4));
                    date_.insert(v.canonico.substr(0, 8) + "*");
                }
                break;
            case GenereValore::Numero: break;
        }
    }
    for (const auto& p : scomponi(originale)) {
        // "entro trenta giorni" nella legge conferma "entro 30 giorni" nella sintesi.
        const auto v = p.numero ? canonico(p.testo) : numeroInLettere(p.testo);
        if (!v.empty()) numeri_.insert(v);
    }
}

std::vector<std::string> Verificatore::nonTrovati(std::string_view sintesi) const {
    std::vector<std::string> r;
    for (const auto& v : estraiValori(sintesi)) {
        bool ok = false;
        switch (v.genere) {
            case GenereValore::Importo:
                // "da 1.000 a 5.000 euro": il primo importo compare senza valuta accanto.
                ok = importi_.count(v.canonico) || numeri_.count(v.canonico);
                break;
            case GenereValore::Percentuale: ok = percentuali_.count(v.canonico) != 0; break;
            case GenereValore::Data: ok = date_.count(v.canonico) != 0; break;
            case GenereValore::Numero: ok = numeri_.count(v.canonico) != 0; break;
        }
        if (!ok && std::find(r.begin(), r.end(), v.originale) == r.end()) r.push_back(v.originale);
    }
    return r;
}

}  // namespace leggibot
