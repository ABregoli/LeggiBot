#include "ServerLlama.h"

#include <Poco/URI.h>

#include <fstream>

#include "Errori.h"
#include "Testo.h"

namespace leggibot::llama {

std::vector<std::string> argomenti(const Configurazione& c) {
    if (c.programmaServer.empty()) throw ErroreConfigurazione("indica dove si trova llama-server nelle Impostazioni");
    if (c.fileModello.empty()) throw ErroreConfigurazione("indica il file del modello (.gguf) nelle Impostazioni");
    // Nella stessa cartella ci sono programmi dal nome simile, che non accettano queste opzioni.
    const auto nome = testo::minuscolo(versoUtf8(c.programmaServer.stem()));
    if ((nome == "llama" || nome.rfind("llama-", 0) == 0) && nome != "llama-server")
        throw ErroreConfigurazione("hai scelto " + versoUtf8(c.programmaServer.filename()) +
                                   ", ma serve llama-server: sceglilo nelle Impostazioni");
    if (!std::filesystem::is_regular_file(c.programmaServer))
        throw ErroreConfigurazione("llama-server non trovato: " + versoUtf8(c.programmaServer));
    if (!std::filesystem::is_regular_file(c.fileModello))
        throw ErroreConfigurazione("modello non trovato: " + versoUtf8(c.fileModello));

    char firma[4] = {};
    std::ifstream(c.fileModello, std::ios::binary).read(firma, sizeof firma);
    if (std::string(firma, sizeof firma) != "GGUF")
        throw ErroreConfigurazione("il file scelto non è un modello GGUF: " + versoUtf8(c.fileModello));

    const Poco::URI uri(c.urlModello);
    const auto host = uri.getHost();
    if (host != "127.0.0.1" && host != "localhost")
        throw ErroreConfigurazione("in config.json l'IA è su un altro computer (" + host + "): va avviata lì");
    // A gruppi di 512 token l'avanzamento della lettura si aggiorna 4 volte più spesso, a parità di velocità.
    // Sempre 127.0.0.1: il server non deve essere raggiungibile dalla rete.
    return {"-m",     versoUtf8(c.fileModello), "-c",     std::to_string(c.contestoServer), "-b", "512",
            "--host", "127.0.0.1",              "--port", std::to_string(uri.getPort())};
}

std::string spiega(const std::string& riga) {
    const auto r = testo::minuscolo(riga);
    const auto ha = [&](const char* s) { return testo::contiene(r, s); };
    if (ha("no backends are loaded"))
        return "llama.cpp è senza motore di calcolo: ricompilalo con -DGGML_CPU=ON "
               "(o -DGGML_CUDA=ON per una scheda NVIDIA)";
    if (ha("corrupted or incomplete") || ha("not within the file bounds") || ha("not within file bounds"))
        return "il file del modello è incompleto o rovinato: scegline un altro nelle Impostazioni o scaricalo di nuovo";
    if (ha("unknown command"))
        return "il programma scelto non è llama-server: sceglilo nelle Impostazioni";
    if (ha("unknown model architecture"))
        return "questa versione di llama.cpp non conosce il modello: aggiorna llama.cpp";
    if (ha("couldn't bind") || ha("address already in use"))
        return "la porta è già occupata: forse un altro llama-server o clusterAI è già acceso";
    if (ha("failed to allocate") || ha("unable to allocate") || ha("out of memory") || ha("bad_alloc"))
        return "la memoria non basta: usa un modello più piccolo o riduci il contesto";
    return {};
}

}  // namespace leggibot::llama
