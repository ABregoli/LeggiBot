#include "Motore.h"

#include <algorithm>

#include "Errori.h"
#include "Messaggi.h"
#include "Registro.h"

namespace leggibot {

using std::chrono::days;

namespace {
// Periodi brevi: dopo un'interruzione si riparte da poco prima e Normattiva non riceve richieste enormi.
constexpr int GIORNI_PER_RICHIESTA = 15;
}  // namespace

Periodo periodoDaLeggere(date::Giorno ultima, date::Giorno oggi, int ricontrollo) {
    return {std::min({ultima + days(1), oggi - days(ricontrollo), oggi}), oggi};
}

Motore::Motore(const Configurazione& c, IFonteAtti& fonte, Archivio& archivio, ISintetizzatore& ia,
               IPubblicatore& canale)
    : conf_(c), fonte_(fonte), archivio_(archivio), ia_(ia), canale_(canale) {}

void Motore::raccogli(date::Giorno oggi, Resoconto& r) {
    auto ultima = archivio_.ultimaDataCompletata();
    if (!ultima) {
        // Fissare subito il punto di partenza evita di perdere giorni se il primo avvio si interrompe.
        ultima = oggi - days(conf_.giorniPrimoAvvio + 1);
        archivio_.impostaUltimaDataCompletata(*ultima);
        registro::info("Primo avvio: parto dagli ultimi " + std::to_string(conf_.giorniPrimoAvvio) + " giorni");
    }
    const auto periodo = periodoDaLeggere(*ultima, oggi, conf_.giorniRicontrollo);
    primoIncompleto_.reset();

    for (auto da = periodo.da; da <= periodo.a; da += days(GIORNI_PER_RICHIESTA)) {
        const auto a = std::min(da + days(GIORNI_PER_RICHIESTA - 1), periodo.a);
        registro::info("Leggo gli atti pubblicati dal " + date::italiana(date::iso(da)) + " al " +
                       date::italiana(date::iso(a)));
        try {
            const auto esito = fonte_.scarica(da, a);
            for (const auto& atto : esito.atti) {
                if (!archivio_.aggiungi(atto)) continue;
                ++r.nuovi;
                const auto pubblicato = date::leggi(atto.dataPubblicazione);
                registro::info("Nuovo atto " + atto.codice + ": " + messaggi::intestazioneAtto(atto) +
                               ", pubblicato " + std::to_string((oggi - *pubblicato).count()) + " giorni fa");
            }
            for (const auto& m : esito.mancanti) {
                if (archivio_.leggi(m.codice)) continue;  // già scaricato in precedenza
                r.problemi = true;
                registro::avviso("Testo non ancora disponibile per " + m.codice + ": riproverò");
                const auto g = date::leggi(m.dataPubblicazione);
                if (g && (!primoIncompleto_ || *g < *primoIncompleto_)) primoIncompleto_ = *g;
            }
            if (esito.interrotto) throw ErroreTemporaneo(*esito.interrotto);
        } catch (const std::exception& e) {
            // I giorni successivi non si leggono: si va sempre dal più vecchio al più recente.
            r.problemi = true;
            registro::errore(std::string("Raccolta interrotta: ") + e.what());
            if (!primoIncompleto_ || da < *primoIncompleto_) primoIncompleto_ = da;
            return;
        }
    }
}

bool Motore::preparaSintesi(const Atto& a, Resoconto& r) {
    if (archivio_.leggiSintesi(a.codice)) return true;
    if (!iaAttiva_) iaAttiva_ = ia_.disponibile();
    if (!*iaAttiva_) {
        // IA spenta: l'atto resta com'è, senza consumare tentativi.
        r.problemi = true;
        return false;
    }
    std::string motivo;
    try {
        if (suRiassunto_) suRiassunto_(++riassunto_, daRiassumere_);
        registro::info("Riassumo " + a.codice);
        archivio_.salvaSintesi(a.codice, ia_.riassumi(a, archivio_));
        ++r.riassunti;
        return true;
    } catch (const ErroreTemporaneo& e) {
        motivo = e.what();
        iaAttiva_ = ia_.disponibile();
        if (!*iaAttiva_) {
            r.problemi = true;
            return false;
        }
    } catch (const ErroreDati& e) {
        motivo = e.what();
    }
    r.problemi = true;
    motivo = registro::oscura(motivo);
    registro::errore(a.codice + ", sintesi non riuscita: " + motivo);
    archivio_.registraErrore(a.codice, Fase::Sintesi, motivo);
    if (archivio_.stato(a.codice).tentativi < conf_.tentativiSintesi) return false;

    registro::avviso(a.codice + ": troppi tentativi, pubblico titolo e link senza sintesi");
    Sintesi vuota;
    vuota.tema = "altro";
    vuota.modello = conf_.modelloIa();
    vuota.disponibile = false;
    archivio_.salvaSintesi(a.codice, vuota);
    return true;
}

Motore::EsitoInvio Motore::invia(const std::string& genere, const std::string& html,
                                 const std::vector<std::string>& codici, Resoconto& r) {
    if (canale_.prova()) {
        canale_.pubblica(html);
        return EsitoInvio::Inviato;
    }
    const auto id = archivio_.iniziaInvio(genere, conf_.canale, codici);
    std::string motivo;
    EsitoInvio esito = EsitoInvio::Fermati;
    try {
        archivio_.confermaInvio(id, canale_.pubblica(html));
        r.inviati += static_cast<int>(codici.size());
        registro::info("Inviato: " + std::to_string(codici.size()) + (codici.size() == 1 ? " atto" : " atti"));
        return EsitoInvio::Inviato;
    } catch (const ErroreDati& e) {
        motivo = registro::oscura(e.what());
        // In un riepilogo non si sa quale atto ha causato il rifiuto: si riprova uno per uno.
        if(codici.size() == 1)
        {
            archivio_.registraErrore(codici.front(), Fase::Invio, motivo);
            if(archivio_.stato(codici.front()).tentativi >= TENTATIVI_INVIO)
            {
                registro::avviso(codici.front() + ": rifiutato " + std::to_string(TENTATIVI_INVIO) +
                                 " volte da Telegram, non verrà più inviato");
            }
        }
        esito = EsitoInvio::Rifiutato;
    } catch (const ErroreTemporaneo& e) {
        motivo = registro::oscura(e.what());
    } catch (const ErroreConfigurazione& e) {
        motivo = registro::oscura(e.what());
    }
    archivio_.fallisciInvio(id);
    r.problemi = true;
    registro::errore("Invio non riuscito: " + motivo);
    return esito;
}

void Motore::inviaRiepilogo(const std::vector<std::string>& codici, Resoconto& r) {
    registro::info(std::to_string(codici.size()) + " atti arretrati: invio un riepilogo");
    std::vector<Atto> atti;
    for (const auto& c : codici)
        if (auto a = archivio_.leggi(c)) atti.push_back(std::move(*a));
    for(const auto& m : messaggi::riepiloghi(atti))
    {
        const auto esito = invia("riepilogo", m.html, m.codici, r);
        if(esito == EsitoInvio::Fermati)
        {
            return;
        }
        if(esito == EsitoInvio::Inviato || m.codici.size() == 1)
        {
            continue;
        }
        // Un solo atto rifiutato non deve trattenere gli altri dello stesso messaggio.
        registro::info("Riepilogo rifiutato: invio i suoi atti uno per uno");
        for(const auto& a : atti)
        {
            if(std::find(m.codici.begin(), m.codici.end(), a.codice) == m.codici.end())
            {
                continue;
            }
            for(const auto& uno : messaggi::riepiloghi({a}))
            {
                if(invia("riepilogo", uno.html, uno.codici, r) == EsitoInvio::Fermati)
                {
                    return;
                }
            }
        }
    }
}

std::string Motore::componi(const Atto& a, Sintesi s) const
{
    const auto stato = archivio_.stato(a.codice);
    if(stato.faseErrore == Fase::Invio && stato.tentativi >= TENTATIVI_INVIO - 1)
    {
        registro::avviso(a.codice + ": ultimo tentativo, invio titolo e link senza sintesi");
        s.disponibile = false;
    }
    return messaggi::singolo(a, s);
}

void Motore::lavora(Resoconto& r) {
    const auto codici = archivio_.inSospeso();
    if (codici.empty()) {
        registro::info("Nessun atto da inviare");
        return;
    }
    if (static_cast<int>(codici.size()) > conf_.sogliaRiepilogo) {
        inviaRiepilogo(codici, r);
        return;
    }
    riassunto_ = 0;
    daRiassumere_ = static_cast<int>(std::count_if(codici.begin(), codici.end(),
                                                   [&](const auto& c) { return !archivio_.leggiSintesi(c); }));
    bool invioAttivo = true;
    for (const auto& codice : codici) {
        const auto a = archivio_.leggi(codice);
        // Se Telegram non risponde si continua comunque a riassumere: sarà lavoro già fatto.
        if (!a || !preparaSintesi(*a, r) || !invioAttivo) continue;
        const auto s = archivio_.leggiSintesi(codice);
        if (s && invia("singolo", componi(*a, *s), {codice}, r) == EsitoInvio::Fermati) invioAttivo = false;
    }
}

void Motore::avanzaData(date::Giorno oggi) {
    if (canale_.prova()) return;
    const auto inizio = archivio_.ultimaDataCompletata();
    if (!inizio) return;
    auto ultima = *inizio;
    // Oggi resta aperto: la Gazzetta può ancora pubblicare.
    for (auto g = ultima + days(1); g < oggi; g += days(1)) {
        if (primoIncompleto_ && g >= *primoIncompleto_) break;
        if (archivio_.giornoConSospesi(date::iso(g))) break;
        ultima = g;
    }
    if (ultima != *inizio) {
        archivio_.impostaUltimaDataCompletata(ultima);
        registro::info("Completato fino al " + date::italiana(date::iso(ultima)));
    }
}

Resoconto Motore::esegui(date::Giorno oggi) {
    Resoconto r;
    iaAttiva_.reset();
    raccogli(oggi, r);
    lavora(r);
    avanzaData(oggi);
    return r;
}

}  // namespace leggibot
