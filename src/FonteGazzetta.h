// Sommari della Gazzetta Ufficiale, dai feed RSS ufficiali: https://www.gazzettaufficiale.it (F.A.Q., "Il servizio
// feed RSS"). Ogni feed contiene solo l'ultimo numero di una serie, con titolo, oggetto e link di ogni atto.
// Il testo completo non c'è e non viene prelevato dalle pagine del sito.
#pragma once
#include <string>
#include <vector>

#include "ClientHttp.h"
#include "Regioni.h"

namespace leggibot {

struct VoceGazzetta {
    std::string serie;    // sigla, es. "SG"
    std::string codice;   // codice redazionale
    std::string data;     // della Gazzetta, AAAA-MM-GG
    int numero = 0;       // della Gazzetta
    std::string ente;     // può mancare
    std::string tipo;     // es. "DECRETO", vuoto se il sommario non lo dice
    std::string estremi;  // titolo completo, così come nel sommario
    std::string oggetto;
    std::string link;
    regioni::Esito regione;
};

struct NumeroGazzetta {
    std::string serie, data;
    int numero = 0;
    std::vector<VoceGazzetta> voci;
};

struct SerieGazzetta {
    const char *sigla, *nome, *breve, *hashtag;
};
const std::vector<SerieGazzetta>& serieGazzetta();
std::string nomeSerie(const std::string& sigla);

class FonteGazzetta {
public:
    static constexpr const char* INDIRIZZO = "https://www.gazzettaufficiale.it/rss/";
    FonteGazzetta(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa);

    NumeroGazzetta scarica(const std::string& serie);
    static NumeroGazzetta interpreta(const std::string& serie, const std::string& xml);  // pubblica per i test

private:
    IClientHttp& http_;
    PoliticaTentativi tentativi_;
    Pausa pausa_;
};

}  // namespace leggibot
