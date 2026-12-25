// Oggetti finti per provare i moduli senza rete.
#pragma once
#include <deque>
#include <filesystem>
#include <functional>
#include <random>

#include "Archivio.h"
#include "ClientHttp.h"
#include "Errori.h"
#include "IFonteAtti.h"
#include "Pubblicatore.h"
#include "Sintetizzatore.h"

namespace prove {
using namespace leggibot;

// Cartella temporanea eliminata alla fine del test.
struct Cartella {
    std::filesystem::path percorso;
    Cartella() {
        std::random_device rd;
        percorso = std::filesystem::temp_directory_path() / ("leggibot_" + std::to_string(rd()) + std::to_string(rd()));
        std::filesystem::create_directories(percorso);
    }
    ~Cartella() {
        std::error_code e;
        std::filesystem::remove_all(percorso, e);
    }
};

inline Atto atto(const std::string& codice, const std::string& data, const std::string& testo = "Testo di prova.") {
    Atto a;
    a.codice = codice;
    a.tipo = "LEGGE";
    a.numero = codice.substr(codice.size() - 3);
    a.dataAtto = data;
    a.titolo = "Titolo di " + codice;
    a.dataPubblicazione = data;
    a.dataVigore = data;
    a.urn = "urn:nir:stato:legge:" + data + ";" + codice;
    a.linkUfficiale = "https://www.gazzettaufficiale.it/eli/id/" + codice + "/sg";
    a.linkNormattiva = "https://www.normattiva.it/uri-res/N2Ls?" + a.urn;
    a.parti = {{"articolo", "Art. 1", "", testo}};
    return a;
}

inline Sintesi sintesi() {
    Sintesi s;
    s.cosaCambia = {"Cambia una regola."};
    s.perChi = "Cittadini";
    s.daQuando = "non indicato";
    s.tema = "fisco";
    s.modello = "prova";
    return s;
}

struct HttpFinto : IClientHttp {
    std::vector<RichiestaHttp> richieste;
    std::function<RispostaHttp(const RichiestaHttp&)> risposta;
    RispostaHttp esegui(const RichiestaHttp& r) override {
        richieste.push_back(r);
        return risposta(r);
    }
};

struct FonteFinta : IFonteAtti {
    std::vector<Atto> atti;
    std::vector<AttoMancante> mancanti;
    std::vector<std::pair<std::string, std::string>> periodi;
    bool rotta = false;
    EsitoRaccolta scarica(date::Giorno da, date::Giorno a) override {
        periodi.emplace_back(date::iso(da), date::iso(a));
        if (rotta) throw ErroreTemporaneo("rete assente");
        EsitoRaccolta e;
        const auto dentro = [&](const std::string& d) { return d >= date::iso(da) && d <= date::iso(a); };
        for (const auto& x : atti)
            if (dentro(x.dataPubblicazione)) e.atti.push_back(x);
        for (const auto& x : mancanti)
            if (dentro(x.dataPubblicazione)) e.mancanti.push_back(x);
        return e;
    }
};

struct IaFinta : ISintetizzatore {
    bool accesa = true;
    std::vector<std::string> riassunti;
    std::function<void(const Atto&)> guasto;
    bool disponibile() override { return accesa; }
    Sintesi riassumi(const Atto& a, IMemoriaBlocchi&) override {
        if (guasto) guasto(a);
        riassunti.push_back(a.codice);
        return sintesi();
    }
};

struct CanaleFinto : IPubblicatore {
    std::vector<std::string> messaggi;
    std::function<void(const std::string&)> guasto;
    bool diProva = false;
    bool prova() const override { return diProva; }
    long long pubblica(const std::string& html) override {
        if (guasto) guasto(html);
        messaggi.push_back(html);
        return static_cast<long long>(messaggi.size());
    }
};

inline date::Giorno giorno(const char* iso) { return *date::leggi(iso); }

}  // namespace prove
