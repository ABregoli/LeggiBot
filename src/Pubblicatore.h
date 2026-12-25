// Pubblicazione dei messaggi: su Telegram oppure, in prova, a schermo.
#pragma once
#include <iosfwd>
#include <string>

#include "ClientHttp.h"
#include "Json.h"

namespace leggibot {

class IPubblicatore {
public:
    virtual ~IPubblicatore() = default;
    // Vero se i messaggi non partono davvero: in quel caso gli atti non diventano "inviati".
    virtual bool prova() const = 0;
    // Restituisce l'id del messaggio. Lancia ErroreTemporaneo, ErroreConfigurazione
    // (token o canale errati) o ErroreDati (messaggio rifiutato).
    virtual long long pubblica(const std::string& html) = 0;
};

class PubblicatoreTelegram : public IPubblicatore {
public:
    PubblicatoreTelegram(IClientHttp& http, std::string token, std::string canale, PoliticaTentativi tentativi,
                         Pausa pausa, std::string indirizzo = "https://api.telegram.org");
    bool prova() const override { return false; }
    long long pubblica(const std::string& html) override;
    // Controlla token, canale e permessi del bot senza inviare nulla. Restituisce un testo da mostrare.
    std::string verifica();

private:
    json::Oggetto::Ptr chiama(const std::string& metodo, const json::Oggetto::Ptr& dati);
    IClientHttp& http_;
    std::string token_, canale_;
    PoliticaTentativi tentativi_;
    Pausa pausa_;
    std::string indirizzo_;
    bool primo_ = true;
};

class PubblicatoreSchermo : public IPubblicatore {
public:
    explicit PubblicatoreSchermo(std::ostream& out) : out_(out) {}
    bool prova() const override { return true; }
    long long pubblica(const std::string& html) override;

private:
    std::ostream& out_;
};

}  // namespace leggibot
