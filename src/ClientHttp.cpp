#include "ClientHttp.h"

#include <Poco/Exception.h>
#include <Poco/Net/Context.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/NetSSL.h>
#include <Poco/Net/SSLException.h>
#include <Poco/URI.h>

#ifdef LEGGIBOT_TLS_WINDOWS
#include <Poco/Error.h>
#include <Poco/Net/X509Certificate.h>
#include <windows.h>
#include <wincrypt.h>
#endif

#include <algorithm>
#include <memory>
#include <thread>

#include "Errori.h"
#include "Registro.h"
#include "Testo.h"

namespace leggibot {

namespace {

constexpr std::size_t MASSIMO_RISPOSTA = 200u * 1024 * 1024;

Poco::Net::Context::Ptr contestoTls() {
    using Poco::Net::Context;
#if defined(LEGGIBOT_TLS_WINDOWS)
    // Con VERIFY_STRICT è Windows (Schannel) a verificare la catena durante la connessione.
    // Il controllo aggiuntivo di POCO è spento perché cerca la radice in una copia dell'archivio
    // letta all'avvio: rifiuta anche siti validi se Windows non aveva ancora scaricato la radice.
    // Nome, scadenza e catena li ricontrolla sempre verificaCertificato, qui sotto.
    static Context::Ptr c = [] {
        Context::Ptr nuovo = new Context(Context::TLS_CLIENT_USE, "", Context::VERIFY_STRICT,
                                         Context::OPT_USE_STRONG_CRYPTO | Context::OPT_TRUST_ROOTS_WIN_CERT_STORE);
        nuovo->enableExtendedCertificateVerification(false);
        return nuovo;
    }();
#else
    static Context::Ptr c = new Context(Context::TLS_CLIENT_USE, "", "", "", Context::VERIFY_RELAXED, 9, true);
#endif
    return c;
}

#if defined(LEGGIBOT_TLS_WINDOWS)
// Controllo con le regole complete di Windows (nome, scadenza, catena, radice), subito dopo la
// connessione e prima di inviare qualunque dato. È lo stesso usato da curl e dai browser su Windows.
void verificaCertificato(PCCERT_CONTEXT certificato, const std::string& host) {
    std::wstring nome(host.begin(), host.end());  // i nomi host sono ASCII
    CERT_CHAIN_PARA parametri{};
    parametri.cbSize = sizeof parametri;
    PCCERT_CHAIN_CONTEXT catena = nullptr;
    if (!certificato || !CertGetCertificateChain(nullptr, certificato, nullptr, certificato->hCertStore, &parametri, 0,
                                                 nullptr, &catena))
        throw Poco::Net::SSLException("certificato non verificabile");

    HTTPSPolicyCallbackData https{};
    https.cbStruct = sizeof https;
    https.dwAuthType = AUTHTYPE_SERVER;
    https.pwszServerName = nome.data();
    CERT_CHAIN_POLICY_PARA politica{};
    politica.cbSize = sizeof politica;
    politica.pvExtraPolicyPara = &https;
    CERT_CHAIN_POLICY_STATUS esito{};
    esito.cbSize = sizeof esito;
    const BOOL fatto = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, catena, &politica, &esito);
    CertFreeCertificateChain(catena);
    if (!fatto) throw Poco::Net::SSLException("certificato non verificabile");
    if (esito.dwError != 0)
        throw Poco::Net::SSLException("certificato non valido per " + host + ": " +
                                      testo::ripulisci(Poco::Error::getMessage(esito.dwError)));
}

class SessioneHttps : public Poco::Net::HTTPSClientSession {
public:
    using HTTPSClientSession::HTTPSClientSession;

protected:
    void connect(const Poco::Net::SocketAddress& indirizzo) override {
        HTTPSClientSession::connect(indirizzo);
        const auto certificato = serverCertificate();
        verificaCertificato(certificato.system(), getHost());
    }
};
#else
using SessioneHttps = Poco::Net::HTTPSClientSession;
#endif

}  // namespace

ClientHttpPoco::ClientHttpPoco() {
    static const bool avviato = [] {
        Poco::Net::initializeSSL();
        return true;
    }();
    (void)avviato;
}

RispostaHttp ClientHttpPoco::esegui(const RichiestaHttp& r) {
    using namespace Poco::Net;
    std::string dove;
    try {
        const Poco::URI uri(r.url);
        dove = uri.getHost();  // nei messaggi solo l'host: l'URL di Telegram contiene il token
        std::unique_ptr<HTTPClientSession> s;
        if (uri.getScheme() == "https")
            s = std::make_unique<SessioneHttps>(uri.getHost(), uri.getPort(), contestoTls());
        else if (uri.getScheme() == "http")
            s = std::make_unique<HTTPClientSession>(uri.getHost(), uri.getPort());
        else
            throw ErroreConfigurazione("indirizzo non valido per " + dove);

        const Poco::Timespan attesa(static_cast<long>(r.attesa.count()), 0);
        s->setTimeout(Poco::Timespan(std::min<long>(30, static_cast<long>(r.attesa.count())), 0), attesa, attesa);

        HTTPRequest q(r.metodo, uri.getPathEtc().empty() ? "/" : uri.getPathEtc(), HTTPMessage::HTTP_1_1);
        q.set("User-Agent", "LeggiBot/1.0");
        q.set("Accept", "*/*");
        // I reindirizzamenti non vengono seguiti: la chiave arriva solo all'indirizzo scelto.
        if (!r.chiave.empty()) q.set("Authorization", "Bearer " + r.chiave);
        if (!r.corpo.empty() || r.metodo == "POST" || r.metodo == "PUT") {
            q.setContentType("application/json");
            q.setContentLength64(static_cast<Poco::Int64>(r.corpo.size()));
        }
        s->sendRequest(q) << r.corpo;

        HTTPResponse p;
        std::istream& in = s->receiveResponse(p);
        RispostaHttp out;
        out.stato = static_cast<int>(p.getStatus());
        for (const auto& [nome, valore] : p) out.intestazioni[testo::minuscolo(nome)] = valore;

        const auto controllaLunghezza = [&] {
            if (out.corpo.size() > MASSIMO_RISPOSTA) throw ErroreDati("risposta troppo grande da " + dove);
        };
        if (r.suRiga)
            for (std::string riga; std::getline(in, riga); controllaLunghezza()) {
                out.corpo += riga + "\n";
                r.suRiga(riga);
            }
        char blocco[16384];
        while (in.read(blocco, sizeof blocco) || in.gcount() > 0) {
            out.corpo.append(blocco, static_cast<std::size_t>(in.gcount()));
            controllaLunghezza();
        }
        if (p.hasContentLength() && static_cast<Poco::Int64>(out.corpo.size()) < p.getContentLength64())
            throw ErroreTemporaneo("risposta interrotta da " + dove);
        return out;
    } catch (const Poco::Exception& e) {
        throw ErroreTemporaneo("connessione a " + dove + " non riuscita: " + registro::oscura(e.displayText()));
    }
}

void pausaReale(std::chrono::seconds s) { std::this_thread::sleep_for(s); }

RispostaHttp eseguiConTentativi(IClientHttp& http, const RichiestaHttp& r, const PoliticaTentativi& p,
                                const Pausa& pausa, const AttesaRichiesta& attesa) {
    auto prossima = p.prima;
    for (int n = 1;; ++n) {
        std::string motivo;
        std::optional<std::chrono::seconds> richiesta;
        try {
            auto risposta = http.esegui(r);
            const int s = risposta.stato;
            if (s != 408 && s != 429 && s < 500) return risposta;
            motivo = "risposta HTTP " + std::to_string(s);
            if (attesa) richiesta = attesa(risposta);
            if (!richiesta) {
                const auto h = risposta.intestazioni.find("retry-after");
                if (h != risposta.intestazioni.end() && !h->second.empty() && h->second.size() < 7 &&
                    h->second.find_first_not_of("0123456789") == std::string::npos)
                    richiesta = std::chrono::seconds(std::stoi(h->second));
            }
        } catch (const ErroreTemporaneo& e) {
            motivo = e.what();
        }
        if (n >= p.massimo) throw ErroreTemporaneo(motivo + " dopo " + std::to_string(n) + " tentativi");
        if (richiesta && *richiesta > p.tettoRichiesto)
            throw ErroreTemporaneo(motivo + ": il servizio chiede di aspettare " + std::to_string(richiesta->count()) +
                                   " secondi");
        const auto quanto = richiesta.value_or(prossima);
        registro::avviso(motivo + ", riprovo tra " + std::to_string(quanto.count()) + " s");
        pausa(quanto);
        prossima = std::min(prossima * 2, p.tetto);
    }
}

}  // namespace leggibot
