// Impostazioni lette da config.json. Il token del bot NON sta qui: arriva solo dall'ambiente.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace leggibot {

struct Configurazione {
    std::string canale;  // es. "@mio_canale"
    std::vector<std::string> temi{"fisco", "casa", "lavoro", "pensioni", "famiglia", "salute", "altro"};

    // Chi fa girare l'IA: il llama-server avviato da LeggiBot, oppure clusterAI con le sue API.
    bool usaCluster = false;
    std::string urlCluster = "http://127.0.0.1:8080";  // senza /v1
    std::string modelloCluster;                        // vuoto: quello caricato in clusterAI

    std::string urlModello = "http://127.0.0.1:8080";
    std::string modello = "locale";
    int caratteriPerBlocco = 12000;
    int attesaModelloSecondi = 900;

    // Servono solo all'interfaccia grafica, per avviare llama-server.
    std::filesystem::path programmaServer;  // llama-server.exe
    std::filesystem::path fileModello;      // modello .gguf
    int contestoServer = 8192;

    // Serie della Gazzetta Ufficiale di cui leggere il sommario (es. "SG"). Vuoto: nessuna.
    std::vector<std::string> serieGazzetta;
    // Tra quelle, le serie i cui atti nuovi vanno anche su Telegram.
    std::vector<std::string> gazzettaSuTelegram;

    int giorniPrimoAvvio = 7;
    int giorniRicontrollo = 3;
    int sogliaRiepilogo = 10;

    int tentativiRete = 5;
    int tentativiSintesi = 5;
    int attesaEsportazioneSecondi = 600;

    std::filesystem::path database;
    std::filesystem::path log;

    // Quelli del motore scelto.
    const std::string& urlIa() const { return usaCluster ? urlCluster : urlModello; }
    const std::string& modelloIa() const { return usaCluster ? modelloCluster : modello; }
    std::string nomeIa() const { return usaCluster ? "clusterAI" : "llama-server"; }
};

// I percorsi relativi partono dalla cartella di config.json.
// Lancia ErroreConfigurazione con un messaggio leggibile.
Configurazione leggiConfigurazione(const std::filesystem::path& file);

// Porta alla forma accettata da Telegram (@nome oppure id) anche un link t.me o un nome senza chiocciola.
// Lancia ErroreConfigurazione per i link d'invito, da cui il canale non si ricava.
std::string indirizzoCanale(std::string canale);
// Toglie "/" e "/v1" finali. Lancia ErroreConfigurazione se non è un indirizzo http o https utilizzabile.
std::string indirizzoCluster(std::string url);
// Vero se testi e chiave viaggerebbero in rete senza cifratura: http verso un altro computer.
bool viaggiaInChiaro(const std::string& url);
// Vero se clusterAI e il llama-server di LeggiBot sono sulla stessa porta di questo PC.
bool stessaPorta(const Configurazione& c);

// I campi che si cambiano dalla finestra delle impostazioni.
struct Impostazioni {
    std::string canale;
    bool usaCluster = false;
    std::string urlCluster, modelloCluster;
    std::string programmaServer, fileModello;
    int contestoServer = 8192;
    int attesaModelloSecondi = 900;
};
// Aggiorna solo questi campi e lascia intatti gli altri. Crea il file se manca.
void salvaImpostazioni(const std::filesystem::path& file, const Impostazioni& i);

// Come sopra, solo per le scelte sulle serie della Gazzetta.
void salvaSerieGazzetta(const std::filesystem::path& file, const std::vector<std::string>& serie,
                         const std::vector<std::string>& telegram);

std::string versoUtf8(const std::filesystem::path& p);
std::filesystem::path daUtf8(const std::string& s);

}  // namespace leggibot
