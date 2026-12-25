// Impostazioni lette da config.json. Il token del bot NON sta qui: arriva solo dall'ambiente.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace leggibot {

struct Configurazione {
    std::string canale;  // es. "@mio_canale"
    std::vector<std::string> temi{"fisco", "casa", "lavoro", "pensioni", "famiglia", "salute", "altro"};

    std::string urlModello = "http://127.0.0.1:8080";
    std::string modello = "locale";
    int caratteriPerBlocco = 12000;
    int attesaModelloSecondi = 900;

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

// Legge LEGGIBOT_TOKEN. Stringa vuota se manca.
std::string leggiToken();
bool tokenValido(const std::string& token);

std::string versoUtf8(const std::filesystem::path& p);
std::filesystem::path daUtf8(const std::string& s);

}  // namespace leggibot
