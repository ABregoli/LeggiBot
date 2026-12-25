#include <doctest/doctest.h>

#include <chrono>
#include <cstdlib>
#include <thread>

#include "Aiuti.h"
#include "Configurazione.h"
#include "Registro.h"
#include "Testo.h"
#include "Token.h"

using namespace prove;
using std::chrono::seconds;

namespace {
const std::string TOKEN = "123456789:AAprovaprovaprovaprovaprovaprova12";
}

TEST_CASE("rete: attese crescenti, poi si rinuncia") {
    HttpFinto h;
    h.risposta = [](const RichiestaHttp&) -> RispostaHttp { throw ErroreTemporaneo("giù"); };
    std::vector<long long> attese;
    PoliticaTentativi p;
    p.massimo = 4;
    CHECK_THROWS_AS(eseguiConTentativi(h, {}, p, [&](seconds s) { attese.push_back(s.count()); }), ErroreTemporaneo);
    CHECK(h.richieste.size() == 4);
    CHECK(attese == std::vector<long long>{2, 4, 8});
}

TEST_CASE("telegram: rispetta retry_after e poi invia") {
    HttpFinto h;
    int n = 0;
    h.risposta = [&](const RichiestaHttp&) {
        return ++n == 1 ? RispostaHttp{429, R"({"ok":false,"error_code":429,"parameters":{"retry_after":17}})", {}}
                        : RispostaHttp{200, R"({"ok":true,"result":{"message_id":42}})", {}};
    };
    std::vector<long long> attese;
    PubblicatoreTelegram t(h, TOKEN, "@canale", {}, [&](seconds s) { attese.push_back(s.count()); });
    CHECK(t.pubblica("<b>ciao</b>") == 42);
    REQUIRE(attese.size() == 1);
    CHECK(attese[0] >= 17);
    CHECK(testo::contiene(h.richieste[1].corpo, "\"parse_mode\":\"HTML\""));
}

TEST_CASE("telegram: un'attesa troppo lunga rimanda al prossimo avvio") {
    HttpFinto h;
    h.risposta = [](const RichiestaHttp&) { return RispostaHttp{429, R"({"ok":false,"parameters":{"retry_after":9000}})", {}}; };
    PubblicatoreTelegram t(h, TOKEN, "@canale", {}, [](seconds) { FAIL("non deve aspettare"); });
    CHECK_THROWS_AS(t.pubblica("x"), ErroreTemporaneo);
    CHECK(h.richieste.size() == 1);
}

TEST_CASE("telegram: distingue token, canale e messaggio errati") {
    HttpFinto h;
    PubblicatoreTelegram t(h, TOKEN, "@canale", {}, [](seconds) {});
    h.risposta = [](const RichiestaHttp&) { return RispostaHttp{401, R"({"ok":false,"description":"Unauthorized"})", {}}; };
    CHECK_THROWS_AS(t.pubblica("x"), ErroreConfigurazione);
    h.risposta = [](const RichiestaHttp&) { return RispostaHttp{400, R"({"ok":false,"description":"Bad Request: chat not found"})", {}}; };
    CHECK_THROWS_AS(t.pubblica("x"), ErroreConfigurazione);
    h.risposta = [](const RichiestaHttp&) { return RispostaHttp{400, R"({"ok":false,"description":"Bad Request: can't parse entities"})", {}}; };
    CHECK_THROWS_AS(t.pubblica("x"), ErroreDati);
    CHECK_THROWS_AS(t.pubblica(std::string(4097, 'x')), ErroreDati);
}

TEST_CASE("sicurezza: il token non finisce mai nei messaggi") {
    registro::nascondi({TOKEN, "chiave-segreta"});
    CHECK(registro::oscura("Bearer chiave-segreta") == "Bearer ***");
    CHECK(registro::oscura("GET /bot" + TOKEN + "/getMe") == "GET /bot***/getMe");
    // Porta 1 chiusa: l'errore reale di rete non deve contenere il percorso con il token.
    ClientHttpPoco http;
    RichiestaHttp r;
    r.url = "http://127.0.0.1:1/bot" + TOKEN + "/getMe";
    r.attesa = seconds(3);
    try {
        http.esegui(r);
        FAIL("la connessione doveva fallire");
    } catch (const ErroreTemporaneo& e) {
        CHECK_FALSE(testo::contiene(e.what(), TOKEN));
    }
    registro::nascondi({});
    CHECK(tokenValido(TOKEN));
    CHECK_FALSE(tokenValido("abc:def"));
    CHECK_FALSE(tokenValido(TOKEN + "/x"));
}

TEST_CASE("token: vale il primo valido, senza spazi né virgolette") {
    CHECK(scegliToken({}).empty());
    CHECK(scegliToken({"", "  "}).empty());
    CHECK(scegliToken({"", TOKEN}) == TOKEN);                    // salvata dopo l'avvio
    CHECK(scegliToken({"vecchio", TOKEN}) == TOKEN);             // corretta dopo l'avvio
    CHECK(scegliToken({" \"" + TOKEN + "\" \n"}) == TOKEN);
    CHECK_FALSE(tokenValido(scegliToken({"", "sbagliato"})));    // resta riconoscibile come errore
    CHECK(scegliToken({"", "sbagliato"}) == "sbagliato");
    CHECK(scegliChiave({"", " 'abc' "}) == "abc");
    CHECK(scegliChiave({"con spazio", "a\r\nX: y"}).empty());  // romperebbero l'intestazione HTTP
}

// Richiede Internet: si attiva con LEGGIBOT_TEST_RETE=1.
TEST_CASE("https: i certificati non validi vengono rifiutati") {
#ifdef _WIN32
    char* v = nullptr;
    std::size_t n = 0;
    _dupenv_s(&v, &n, "LEGGIBOT_TEST_RETE");
    const bool attivo = v != nullptr;
    std::free(v);
#else
    const bool attivo = std::getenv("LEGGIBOT_TEST_RETE") != nullptr;
#endif
    if (!attivo) return;
    // badssl.com a volte non risponde: un'attesa scaduta non dice nulla sui certificati, si riprova.
    const auto esito = [](const std::string& url) {
        ClientHttpPoco http;
        RichiestaHttp r;
        r.url = url;
        std::string errore;
        for (int i = 0; i < 5; ++i) {
            try {
                return std::to_string(http.esegui(r).stato);
            } catch (const ErroreTemporaneo& e) {
                errore = testo::minuscolo(e.what());
            }
            if (testo::contiene(errore, "certificat")) break;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
        return errore;
    };
    CHECK(esito("https://badssl.com/") == "200");
    for (const std::string u : {"https://expired.badssl.com/", "https://wrong.host.badssl.com/",
                                "https://self-signed.badssl.com/", "https://untrusted-root.badssl.com/"}) {
        CAPTURE(u);
        const auto e = esito(u);
        CAPTURE(e);
        CHECK(testo::contiene(e, "certificat"));
    }
}

TEST_CASE("telegram: la verifica controlla canale e permessi senza inviare nulla") {
    HttpFinto h;
    std::string ruolo = R"({"status":"administrator","can_post_messages":true})";
    h.risposta = [&](const RichiestaHttp& r) -> RispostaHttp {
        if (testo::contiene(r.url, "/getMe")) return {200, R"({"ok":true,"result":{"id":8123456789,"username":"mio_bot"}})", {}};
        if (testo::contiene(r.url, "/getChatMember")) return {200, R"({"ok":true,"result":)" + ruolo + "}", {}};
        return {200, R"({"ok":true,"result":{"id":-1001,"title":"Leggi","type":"channel"}})", {}};
    };
    PubblicatoreTelegram t(h, TOKEN, "@canale", {}, [](seconds) {});
    CHECK(t.verifica() == "il bot @mio_bot può pubblicare su \"Leggi\" (@canale)");
    CHECK(testo::contiene(h.richieste.back().corpo, "8123456789"));
    for (const auto& r : h.richieste) CHECK_FALSE(testo::contiene(r.url, "sendMessage"));
    ruolo = R"({"status":"administrator","can_post_messages":false})";
    CHECK_THROWS_AS(t.verifica(), ErroreConfigurazione);
    ruolo = R"({"status":"member"})";
    CHECK_THROWS_AS(t.verifica(), ErroreConfigurazione);
}

TEST_CASE("telegram: il canale si può scrivere anche come link") {
    CHECK(indirizzoCanale(" @mio_canale ") == "@mio_canale");
    CHECK(indirizzoCanale("mio_canale") == "@mio_canale");
    CHECK(indirizzoCanale("https://t.me/mio_canale/12") == "@mio_canale");
    CHECK(indirizzoCanale("-1001234567890") == "-1001234567890");
    CHECK(indirizzoCanale("https://t.me/c/1234567890/5") == "-1001234567890");
    CHECK(indirizzoCanale("https://web.telegram.org/a/#-1001234567890") == "-1001234567890");
    CHECK(indirizzoCanale("").empty());
    CHECK_THROWS_AS(indirizzoCanale("https://t.me/+AbCdEf"), ErroreConfigurazione);
}
