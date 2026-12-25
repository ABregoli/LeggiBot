#include "InvioGazzetta.h"

#include "Errori.h"
#include "Messaggi.h"
#include "Registro.h"

namespace leggibot {

EsitoInvioGazzetta inviaGazzetta(const Configurazione& c, Archivio& archivio, IPubblicatore& canale) {
    EsitoInvioGazzetta esito;
    // Gli atti di una serie non più scelta non devono partire tutti insieme se la si riattiva.
    if (!canale.prova()) archivio.annullaCodaGazzetta(c.gazzettaSuTelegram);
    for (const auto& serie : c.gazzettaSuTelegram) {
        const auto attesa = archivio.gazzettaDaInviare(serie);
        for (std::size_t i = 0; i < attesa.size();) {
            NumeroGazzetta n{serie, attesa[i].data, attesa[i].numero, {}};
            for (; i < attesa.size() && attesa[i].data == n.data && attesa[i].numero == n.numero; ++i)
                n.voci.push_back(attesa[i]);

            std::vector<messaggi::Riepilogo> pronti;
            if (static_cast<int>(n.voci.size()) > c.sogliaRiepilogo) pronti = messaggi::riepiloghiGazzetta(n);
            else
                for (const auto& v : n.voci) pronti.push_back({messaggi::voceGazzetta(v), {v.codice}});
            for (const auto& m : pronti) {
                try {
                    canale.pubblica(m.html);
                    if (canale.prova()) continue;
                    archivio.segnaGazzetta(serie, m.codici, "inviata");
                    esito.inviati += static_cast<int>(m.codici.size());
                    registro::info("Gazzetta Ufficiale, " + nomeSerie(serie) + ": inviati " +
                                   std::to_string(m.codici.size()) + " atti");
                } catch (const ErroreDati& e) {
                    // Rifiutato: ripeterlo identico non servirebbe.
                    archivio.segnaGazzetta(serie, m.codici, "errore");
                    esito.problemi = true;
                    registro::errore(std::string("Gazzetta Ufficiale, messaggio rifiutato: ") + e.what());
                } catch (const std::exception& e) {
                    // Rete, token o canale: il resto rimane in attesa per la prossima volta.
                    esito.problemi = true;
                    registro::errore(std::string("Gazzetta Ufficiale, invio interrotto: ") + e.what());
                    return esito;
                }
            }
        }
    }
    return esito;
}

}  // namespace leggibot
