#include "Calendario.h"

#include <algorithm>
#include <cstdlib>
#include <tuple>

#include "Messaggi.h"
#include "Testo.h"

namespace leggibot::calendario {

Voce voce(const Atto& a) {
    return {a.codice, messaggi::intestazioneAtto(a), a.titolo, a.dataVigore ? date::leggi(*a.dataVigore) : std::nullopt};
}

bool futura(const Voce& v, date::Giorno oggi) { return v.vigore && *v.vigore > oggi; }

void ordina(std::vector<Voce>& voci, date::Giorno oggi) {
    const auto posizione = [&](const Voce& v) {
        const int gruppo = !v.vigore ? 2 : futura(v, oggi) ? 0 : 1;
        const long long distanza = v.vigore ? std::abs((*v.vigore - oggi).count()) : 0;
        return std::tuple(gruppo, distanza);
    };
    std::stable_sort(voci.begin(), voci.end(),
                     [&](const Voce& a, const Voce& b) { return posizione(a) < posizione(b); });
}

std::string quando(const std::optional<date::Giorno>& vigore, date::Giorno oggi) {
    if (!vigore) return "Data non indicata";
    const auto g = (*vigore - oggi).count();
    if (g == 0) return "Da oggi";
    if (g == 1) return "Da domani";
    if (g == -1) return "Da ieri";
    return g > 0 ? "Tra " + std::to_string(g) + " giorni" : "Da " + std::to_string(-g) + " giorni";
}

std::vector<std::string> decorrenzeParticolari(const Atto& a) {
    constexpr std::size_t DISTANZA = 250, LUNGHEZZA = 300;
    std::vector<std::string> trovate;
    for (const auto& p : a.parti) {
        const auto t = testo::compatta(p.testo);
        const auto b = testo::minuscolo(t);
        for (const char* verbo : {"entrano in vigore", "acquistano efficacia", "hanno effetto dal", "hanno effetto a decorrere",
                                  "si applicano a decorrere", "si applicano dal"}) {
            for (auto i = b.find(verbo); i != std::string::npos; i = b.find(verbo, i + 1)) {
                // "La presente legge entra in vigore..." è la decorrenza generale: qui servono "le disposizioni...".
                const auto inizio = b.rfind("le disposizioni", i);
                if (inizio == std::string::npos || i - inizio > DISTANZA) continue;
                if (b.substr(inizio, i - inizio).find(';') != std::string::npos) continue;
                // La frase finisce al punto seguito da una maiuscola, non a quello di "n. 266".
                auto fine = i;
                do fine = b.find(". ", fine + 1);
                while (fine != std::string::npos && !(t[fine + 2] >= 'A' && t[fine + 2] <= 'Z') &&
                       !(t[fine + 2] >= '0' && t[fine + 2] <= '9' && b.compare(fine - 1, 1, "n") != 0));
                const auto frase = testo::accorcia(
                    t.substr(inizio, fine == std::string::npos ? std::string::npos : fine + 1 - inizio), LUNGHEZZA);
                if (std::find(trovate.begin(), trovate.end(), frase) == trovate.end()) trovate.push_back(frase);
            }
        }
    }
    return trovate;
}

}  // namespace leggibot::calendario
