#include "Pubblicatore.h"

#include <ostream>

#include "Errori.h"
#include "Json.h"
#include "Messaggi.h"

namespace leggibot {

namespace {

// Telegram mette l'attesa richiesta nel corpo: {"parameters":{"retry_after":N}}
std::optional<std::chrono::seconds> attesaTelegram(const RispostaHttp& r) {
    if (r.stato != 429) return std::nullopt;
    try {
        const int s = json::intero(json::oggetto(r.corpo)->getObject("parameters"), "retry_after", 0);
        if (s > 0) return std::chrono::seconds(s + 1);
    } catch (const std::exception&) {
    }
    return std::nullopt;
}

// Controlla la risposta e restituisce il campo "result".
json::Oggetto::Ptr risultato(const RispostaHttp& r) {
    json::Oggetto::Ptr o;
    try {
        o = json::oggetto(r.corpo);
    } catch (const ErroreDati&) {
        throw ErroreTemporaneo("Telegram: risposta non valida, HTTP " + std::to_string(r.stato));
    }
    if (r.stato == 200 && json::stringa(o, "ok") == "true") return o->getObject("result");

    const auto descrizione = json::stringa(o, "description");
    const std::string m = "Telegram: " + std::to_string(r.stato) + " " + descrizione;
    if (r.stato == 401 || r.stato == 404) throw ErroreConfigurazione(m + " (controlla LEGGIBOT_TOKEN)");
    if (r.stato == 403 || descrizione.find("chat not found") != std::string::npos ||
        descrizione.find("not enough rights") != std::string::npos ||
        descrizione.find("chat_id is empty") != std::string::npos)
        throw ErroreConfigurazione(m + " (controlla \"canale\" e che il bot sia amministratore)");
    throw ErroreDati(m);
}

}  // namespace

PubblicatoreTelegram::PubblicatoreTelegram(IClientHttp& http, std::string token, std::string canale,
                                           PoliticaTentativi tentativi, Pausa pausa, std::string indirizzo)
    : http_(http),
      token_(std::move(token)),
      canale_(std::move(canale)),
      tentativi_(tentativi),
      pausa_(std::move(pausa)),
      indirizzo_(std::move(indirizzo)) {}

long long PubblicatoreTelegram::pubblica(const std::string& html) {
    if (messaggi::lunghezzaVisibile(html) > messaggi::LIMITE_TELEGRAM) throw ErroreDati("messaggio troppo lungo");
    // Telegram accetta circa 20 messaggi al minuto per canale: una breve pausa evita i 429.
    if (!primo_) pausa_(std::chrono::seconds(3));
    primo_ = false;

    json::Oggetto::Ptr anteprima = new json::Oggetto;
    anteprima->set("is_disabled", true);
    json::Oggetto::Ptr q = new json::Oggetto;
    q->set("chat_id", canale_);
    q->set("text", html);
    q->set("parse_mode", "HTML");
    q->set("link_preview_options", anteprima);

    RichiestaHttp r;
    r.metodo = "POST";
    r.url = indirizzo_ + "/bot" + token_ + "/sendMessage";
    r.corpo = json::scrivi(q);
    const auto o = risultato(eseguiConTentativi(http_, r, tentativi_, pausa_, attesaTelegram));
    return json::intero(o, "message_id", 0);
}

std::string PubblicatoreTelegram::nomeBot() {
    RichiestaHttp r;
    r.url = indirizzo_ + "/bot" + token_ + "/getMe";
    return json::stringa(risultato(eseguiConTentativi(http_, r, tentativi_, pausa_, attesaTelegram)), "username");
}

long long PubblicatoreSchermo::pubblica(const std::string& html) {
    out_ << "\n----- PROVA: messaggio non inviato (" << messaggi::lunghezzaVisibile(html) << " caratteri) -----\n"
         << messaggi::senzaTag(html) << "\n----- fine messaggio -----\n"
         << std::flush;
    return 0;
}

}  // namespace leggibot
