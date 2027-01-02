// Accesso HTTP/HTTPS. L'interfaccia permette di simulare la rete nei test.
#pragma once
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>

namespace leggibot {

struct RichiestaHttp {
    std::string metodo = "GET";
    std::string url;
    std::string corpo;
    std::string tipoCorpo = "application/json";
    std::string chiave;  // se c'è, parte come "Authorization: Bearer"
    std::chrono::seconds attesa{60};  // silenzio massimo del server, non durata totale
    // Se c'è, riceve ogni riga della risposta appena arriva: serve per le risposte trasmesse a pezzi.
    std::function<void(const std::string&)> suRiga;
};

struct RispostaHttp {
    int stato = 0;
    std::string corpo;
    std::map<std::string, std::string> intestazioni;  // nomi in minuscolo
};

class IClientHttp {
public:
    virtual ~IClientHttp() = default;
    // Lancia ErroreTemporaneo se la rete non risponde. Gli stati HTTP non sono eccezioni.
    virtual RispostaHttp esegui(const RichiestaHttp& r) = 0;
};

// Implementazione con POCO. In HTTPS il certificato è sempre verificato e non c'è modo di disattivarlo.
class ClientHttpPoco : public IClientHttp {
public:
    ClientHttpPoco();
    RispostaHttp esegui(const RichiestaHttp& r) override;
};

using Pausa = std::function<void(std::chrono::seconds)>;
// Dalla risposta ricava quanto aspettare, se il servizio lo dice (es. retry_after).
using AttesaRichiesta = std::function<std::optional<std::chrono::seconds>(const RispostaHttp&)>;

struct PoliticaTentativi {
    int massimo = 5;
    std::chrono::seconds prima{2};        // poi raddoppia
    std::chrono::seconds tetto{60};
    std::chrono::seconds tettoRichiesto{300};  // oltre questo valore si rimanda al prossimo avvio
};

void pausaReale(std::chrono::seconds s);

// Riprova su rete assente, 408, 429 e 5xx con attese crescenti.
// Finiti i tentativi lancia ErroreTemporaneo.
RispostaHttp eseguiConTentativi(IClientHttp& http, const RichiestaHttp& r, const PoliticaTentativi& p,
                                const Pausa& pausa, const AttesaRichiesta& attesa = {});

}  // namespace leggibot
