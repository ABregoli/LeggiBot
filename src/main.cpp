// LeggiBot: raccoglie le nuove leggi italiane, le riassume con un'IA locale
// e le pubblica su un canale Telegram. Parte, lavora e si chiude.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "Archivio.h"
#include "ClientHttp.h"
#include "Configurazione.h"
#include "Errori.h"
#include "FonteGazzetta.h"
#include "FonteNormattiva.h"
#include "InvioGazzetta.h"
#include "IstanzaUnica.h"
#include "Messaggi.h"
#include "Motore.h"
#include "Pubblicatore.h"
#include "Registro.h"
#include "RiservaGazzetta.h"
#include "Sintetizzatore.h"
#include "Token.h"

#ifdef _WIN32
#include <windows.h>
#endif

using namespace leggibot;

namespace {

// Codici di uscita, utili nell'Utilità di pianificazione.
enum Uscita { OK = 0, PROBLEMI = 1, CONFIGURAZIONE = 2 };

const char* AIUTO = R"(LeggiBot - nuove leggi italiane su Telegram

Uso: LeggiBot [opzioni]
  (nessuna opzione)   raccoglie, riassume e invia
  --prova             come sopra, ma stampa i messaggi a schermo senza inviarli
  --solo-raccolta     scarica gli atti nel database e si ferma
  --gazzetta          legge solo i sommari della Gazzetta Ufficiale scelti in config.json
  --invia-gazzetta    come sopra, poi invia su Telegram gli atti nuovi delle serie scelte
  --hashtag           stampa l'elenco degli hashtag, da fissare in alto nel canale
  --stato             mostra la situazione del database
  --verifica          controlla Normattiva, IA e Telegram senza inviare nulla
  --config FILE       usa un altro file di configurazione
  --aiuto             mostra questo testo

Il token del bot va nella variabile d'ambiente LEGGIBOT_TOKEN,
la chiave di clusterAI (solo se la chiede) in LEGGIBOT_CHIAVE_IA.
)";

struct Opzioni {
    bool prova = false, soloRaccolta = false, gazzetta = false, inviaGazzetta = false, hashtag = false, stato = false, verifica = false, aiuto = false;
    bool avanzamento = false;  // usata dall'interfaccia grafica
    std::filesystem::path config;
};

Opzioni leggiOpzioni(const std::vector<std::string>& argomenti, const std::filesystem::path& cartella) {
    Opzioni o;
    o.config = cartella / "config.json";
    for (std::size_t i = 0; i < argomenti.size(); ++i) {
        const auto& a = argomenti[i];
        if (a == "--prova") o.prova = true;
        else if (a == "--solo-raccolta") o.soloRaccolta = true;
        else if (a == "--gazzetta") o.gazzetta = true;
        else if (a == "--invia-gazzetta") o.inviaGazzetta = true;
        else if (a == "--hashtag") o.hashtag = true;
        else if (a == "--stato") o.stato = true;
        else if (a == "--verifica") o.verifica = true;
        else if (a == "--avanzamento") o.avanzamento = true;
        else if (a == "--aiuto" || a == "--help" || a == "-h") o.aiuto = true;
        else if (a == "--config" && i + 1 < argomenti.size()) o.config = daUtf8(argomenti[++i]);
        else throw ErroreConfigurazione("opzione non riconosciuta: " + a + " (prova --aiuto)");
    }
    return o;
}

void mostraStato(const Archivio& db) {
    const auto c = db.conteggi();
    const auto u = db.ultimaDataCompletata();
    std::cout << "Ultima data completata: " << (u ? date::italiana(date::iso(*u)) : "nessuna") << "\n"
              << "Scaricati, da riassumere: " << c.scaricati << "\n"
              << "Riassunti, da inviare:    " << c.riassunti << "\n"
              << "Inviati:                  " << c.inviati << "\n"
              << "In errore:                " << c.errori << "\n"
              << "Rifiutati da Telegram:    " << c.rifiutati << "\n";
    auto daMostrare = db.inSospeso();
    for (const auto& codice : db.rifiutati()) daMostrare.push_back(codice);
    for (const auto& codice : daMostrare) {
        const auto a = db.leggi(codice);
        const auto s = db.stato(codice);
        std::cout << "  " << codice << "  " << messaggi::intestazioneAtto(*a) << "  [" << nomeStato(s.stato) << "]"
                  << (s.ultimoErrore.empty() ? "" : " " + s.ultimoErrore) << "\n";
    }
}

// I sommari non toccano leggi, riassunti e invii. Un errore qui non ferma il resto.
bool leggiGazzetta(const Configurazione& c, IClientHttp& http, Archivio& db) {
    PoliticaTentativi pochi;
    pochi.massimo = std::min(c.tentativiRete, 3);
    FonteGazzetta fonte(http, pochi, pausaReale);
    bool bene = true;
    for (const auto& serie : c.serieGazzetta) {
        const std::string nome = "Gazzetta Ufficiale, " + nomeSerie(serie);
        try {
            const auto n = fonte.scarica(serie);
            const auto e = db.aggiungiGazzetta(
                n, std::find(c.gazzettaSuTelegram.begin(), c.gazzettaSuTelegram.end(), serie) != c.gazzettaSuTelegram.end());
            registro::info(nome + " n. " + std::to_string(n.numero) + " del " + date::italiana(n.data) + ": " +
                           std::to_string(e.nuove) + " atti nuovi");
            if (e.numeriSaltati > 0)
                registro::avviso(nome + ": " + std::to_string(e.numeriSaltati) +
                                 " numeri usciti a PC spento non sono più nel sommario, consultali sul sito");
        } catch (const std::exception& e) {
            bene = false;
            registro::errore(nome + ": " + e.what());
        }
    }
    return bene;
}

int verifica(const Configurazione& c, IClientHttp& http, const std::string& token, const std::string& chiaveIa) {
    PoliticaTentativi una;
    una.massimo = 1;
    bool bene = true;
    const auto controlla = [&](const std::string& nome, const auto& azione) {
        try {
            const std::string esito = azione();
            std::cout << nome << ": " << esito << "\n";
        } catch (const std::exception& e) {
            bene = false;
            std::cout << nome << ": ERRORE, " << registro::oscura(e.what()) << "\n";
        }
    };
    controlla("Normattiva", [&] {
        RichiestaHttp r;
        r.url = std::string(FonteNormattiva::INDIRIZZO) + "/tipologiche/estensioni";
        const auto s = eseguiConTentativi(http, r, una, pausaReale).stato;
        if (s != 200) throw ErroreDati("risposta HTTP " + std::to_string(s));
        return std::string("raggiungibile");
    });
    controlla("Gazzetta Ufficiale (riserva)", [&] {
        const auto n = FonteGazzetta(http, una, pausaReale).scarica("SG");
        return "raggiungibile, ultimo numero " + std::to_string(n.numero) + " del " + date::italiana(n.data);
    });
    controlla(c.nomeIa(), [&] {
        SintetizzatoreLlama ia(http, c, una, pausaReale, chiaveIa);
        if (!ia.disponibile()) throw ErroreTemporaneo("non pronto su " + c.urlIa());
        return "attivo su " + c.urlIa();
    });
    controlla("Telegram", [&] {
        if (token.empty()) throw ErroreConfigurazione("manca LEGGIBOT_TOKEN");
        if (c.canale.empty() || c.canale == "@il_mio_canale") throw ErroreConfigurazione("manca il canale");
        return PubblicatoreTelegram(http, token, c.canale, una, pausaReale).verifica();
    });
    return bene ? OK : PROBLEMI;
}

int esegui(const std::vector<std::string>& argomenti, const std::filesystem::path& cartella) {
    // L'interfaccia grafica legge l'uscita mentre il programma lavora: niente attese nel buffer.
    std::cout << std::unitbuf;
    const auto o = leggiOpzioni(argomenti, cartella);
    if (o.aiuto) {
        std::cout << AIUTO;
        return OK;
    }
    const auto c = leggiConfigurazione(o.config);
    if (o.hashtag) {
        std::cout << messaggi::elencoHashtag(c.temi);
        return OK;
    }
    const auto token = leggiToken();
    const auto chiaveIa = leggiChiaveIa();
    registro::nascondi({token, chiaveIa});

    auto fileBlocco = c.database;
    fileBlocco += ".lock";
    const IstanzaUnica istanza(fileBlocco);
    if (!istanza.ottenuta()) {
        std::cout << "LeggiBot è già in esecuzione: esco.\n";
        return OK;
    }
    registro::avvia(c.log);

    ClientHttpPoco http;
    if (o.verifica) return verifica(c, http, token, chiaveIa);

    Archivio db(c.database);
    if (o.stato) {
        mostraStato(db);
        return OK;
    }

    db.annullaCodaGazzetta(c.gazzettaSuTelegram);  // serie tolte dalla scelta: niente arretrati se tornano
    if (o.gazzetta) {
        if (c.serieGazzetta.empty()) throw ErroreConfigurazione("scegli almeno una serie della Gazzetta Ufficiale");
        return leggiGazzetta(c, http, db) ? OK : PROBLEMI;
    }

    if (!o.prova && !o.soloRaccolta) {
        if (token.empty()) throw ErroreConfigurazione("manca la variabile d'ambiente LEGGIBOT_TOKEN (oppure usa --prova)");
        if (!tokenValido(token)) throw ErroreConfigurazione("LEGGIBOT_TOKEN non ha la forma di un token di Telegram");
        if (c.canale.empty() || c.canale == "@il_mio_canale")
            throw ErroreConfigurazione("scrivi il tuo canale in config.json, campo \"canale\"");
    }

    PoliticaTentativi tentativi;
    tentativi.massimo = c.tentativiRete;
    FonteNormattiva fonte(http, tentativi, pausaReale, std::chrono::seconds(c.attesaEsportazioneSecondi));
    fonte.ricorda(db);
    PoliticaTentativi pochi = tentativi;
    pochi.massimo = std::min(c.tentativiRete, 3);
    RiservaGazzetta riserva(http, pochi, pausaReale);
    fonte.riserva(riserva);
    SintetizzatoreLlama ia(http, c, tentativi, pausaReale, chiaveIa);
    PubblicatoreTelegram telegram(http, token, c.canale, tentativi, pausaReale);
    PubblicatoreSchermo schermo(std::cout);
    IPubblicatore& canale = o.prova ? static_cast<IPubblicatore&>(schermo) : telegram;

    if (o.inviaGazzetta) {
        if (c.gazzettaSuTelegram.empty()) throw ErroreConfigurazione("scegli almeno una serie da inviare su Telegram");
        const bool lette = leggiGazzetta(c, http, db);
        const auto e = inviaGazzetta(c, db, canale);
        registro::info("Fine: " + (e.inviati > 0 || o.prova || e.problemi
                                       ? std::to_string(e.inviati) + " atti della Gazzetta inviati"
                                       : std::string("niente da inviare, l'ultimo numero delle serie scelte è già stato inviato")));
        return lette && !e.problemi ? OK : PROBLEMI;
    }

    registro::info(o.prova ? "Avvio in modalità di prova" : "Avvio");
    Motore motore(c, fonte, db, ia, canale);
    int indice = 0, totale = 0;
    if (o.avanzamento) {
        motore.segui([&](int i, int n) {
            indice = i;
            totale = n;
        });
        ia.segui([&](Avanzamento a) {
            a.indice = indice;
            a.totale = totale;
            std::cout << scriviRiga(a) + "\n";
        });
        Avanzamento raccolta;
        raccolta.atto = "Raccolta delle nuove leggi";
        raccolta.fase = Avanzamento::Fase::Raccolta;
        std::cout << scriviRiga(raccolta) + "\n";
    }
    Resoconto r;
    if (o.soloRaccolta)
        motore.raccogli(date::oggiLocale(), r);
    else
        r = motore.esegui(date::oggiLocale());
    if (!c.serieGazzetta.empty() && !leggiGazzetta(c, http, db)) r.problemi = true;
    if (!o.soloRaccolta && !c.gazzettaSuTelegram.empty()) {
        const auto e = inviaGazzetta(c, db, canale);
        r.inviati += e.inviati;
        r.problemi = r.problemi || e.problemi;
    }
    registro::info("Fine: " + std::to_string(r.nuovi) + " nuovi, " + std::to_string(r.riassunti) + " riassunti, " +
                   std::to_string(r.inviati) + " inviati" + (r.problemi ? ", con problemi" : ""));
    return r.problemi ? PROBLEMI : OK;
}

int proteggi(const std::vector<std::string>& argomenti, const std::filesystem::path& cartella) {
    int uscita = PROBLEMI;
    try {
        uscita = esegui(argomenti, cartella);
    } catch (const ErroreConfigurazione& e) {
        std::cerr << "Configurazione: " << registro::oscura(e.what()) << "\n";
        uscita = CONFIGURAZIONE;
    } catch (const std::exception& e) {
        registro::errore(std::string("Errore imprevisto: ") + e.what());
    }
    registro::chiudi();
    return uscita;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    std::vector<std::string> argomenti;
    for (int i = 1; i < argc; ++i) argomenti.push_back(versoUtf8(std::filesystem::path(argv[i])));
    // Cartella dell'eseguibile: l'Utilità di pianificazione può partire da System32.
    std::wstring percorso(32768, L'\0');
    percorso.resize(GetModuleFileNameW(nullptr, percorso.data(), static_cast<DWORD>(percorso.size())));
    return proteggi(argomenti, std::filesystem::path(percorso).parent_path());
}
#else
int main(int argc, char** argv) {
    return proteggi({argv + 1, argv + argc}, std::filesystem::absolute(argv[0]).parent_path());
}
#endif
