// Impostazioni lette da config.json. Il token del bot NON sta qui: arriva solo dall'ambiente.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace leggibot {

struct Configurazione {
    std::string canale;  // es. "@mio_canale"
    std::vector<std::string> temi{"fisco", "casa", "lavoro", "pensioni", "famiglia", "salute", "altro"};

    // Dove gira l'IA: llama-server su questo PC, oppure un servizio raggiunto in rete.
    bool iaRemota = false;
    std::string urlRemoto, modelloRemoto;

    std::string urlModello = "http://127.0.0.1:8080";
    std::string modello = "locale";
    int caratteriPerBlocco = 12000;
    int attesaModelloSecondi = 900;

    // Servono solo all'interfaccia grafica, per avviare llama-server.
    std::filesystem::path programmaServer;  // llama-server.exe
    std::filesystem::path fileModello;      // modello .gguf
    int contestoServer = 8192;

    int giorniPrimoAvvio = 7;
    int giorniRicontrollo = 3;
    int sogliaRiepilogo = 10;

    int tentativiRete = 5;
    int tentativiSintesi = 5;
    int attesaEsportazioneSecondi = 600;

    std::filesystem::path database;
    std::filesystem::path log;
};

// I percorsi relativi partono dalla cartella di config.json.
// Lancia ErroreConfigurazione con un messaggio leggibile.
Configurazione leggiConfigurazione(const std::filesystem::path& file);

// I campi che si cambiano dalla finestra delle impostazioni.
struct Impostazioni {
    std::string canale;
    bool iaRemota = false;
    std::string urlRemoto, modelloRemoto;
    std::string programmaServer, fileModello;
    int contestoServer = 8192;
    int attesaModelloSecondi = 900;
};
// Aggiorna solo questi campi e lascia intatti gli altri. Crea il file se manca.
void salvaImpostazioni(const std::filesystem::path& file, const Impostazioni& i);

std::string versoUtf8(const std::filesystem::path& p);
std::filesystem::path daUtf8(const std::string& s);

}  // namespace leggibot
