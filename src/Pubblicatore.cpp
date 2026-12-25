#include "Pubblicatore.h"

#include <ostream>

#include "Errori.h"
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
json::Oggetto::Ptr risultato(const RispostaHttp& r, const std::string& canale) {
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
    if (descrizione.find("chat not found") != std::string::npos)
        throw ErroreConfigurazione(
            "Telegram non trova " + canale + " (chat not found): " +
            (canale.rfind('@', 0) == 0 ? "il titolo del canale non basta, serve il nome del link pubblico t.me/... o l'id, se è privato"
                                       : "controlla l'id e che il bot sia amministratore del canale"));
    if (r.stato == 403 || descrizione.find("not enough rights") != std::string::npos ||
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

    return json::intero(chiama("sendMessage", q), "message_id", 0);
}

json::Oggetto::Ptr PubblicatoreTelegram::chiama(const std::string& metodo, const json::Oggetto::Ptr& dati) {
    RichiestaHttp r;
    r.metodo = "POST";
    r.url = indirizzo_ + "/bot" + token_ + "/" + metodo;
    r.corpo = json::scrivi(dati);
    return risultato(eseguiConTentativi(http_, r, tentativi_, pausa_, attesaTelegram), canale_);
}

std::string PubblicatoreTelegram::verifica() {
    const auto bot = chiama("getMe", new json::Oggetto);
    const std::string nome = "@" + json::stringa(bot, "username");
    json::Oggetto::Ptr q = new json::Oggetto;
    q->set("chat_id", canale_);
    const auto canale = chiama("getChat", q);
    q->set("user_id", bot->get("id"));
    const auto ruolo = chiama("getChatMember", q);
    const auto stato = json::stringa(ruolo, "status");
    const bool amministratore = stato == "administrator" || stato == "creator";
    // Nei canali serve anche il permesso di pubblicare; nei gruppi il campo non c'è.
    if (!amministratore || json::stringa(ruolo, "can_post_messages") == "false")
        throw ErroreConfigurazione("il bot " + nome + " non può pubblicare su \"" + json::stringa(canale, "title") +
                                   "\": rendilo amministratore con il permesso di pubblicare messaggi");
    return "il bot " + nome + " può pubblicare su \"" + json::stringa(canale, "title") + "\" (" + canale_ + ")";
}

long long PubblicatoreSchermo::pubblica(const std::string& html) {
    out_ << "\n----- PROVA: messaggio non inviato (" << messaggi::lunghezzaVisibile(html) << " caratteri) -----\n"
         << messaggi::senzaTag(html) << "\n----- fine messaggio -----\n"
         << std::flush;
    return 0;
}

}  // namespace leggibot
