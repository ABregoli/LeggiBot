// Avvia un altro programma senza finestra e ne legge l'uscita riga per riga.
#pragma once
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace leggibot {

class Processo {
public:
    // Entrambe vengono chiamate dal thread di lettura, non da quello dell'interfaccia.
    using SuRiga = std::function<void(const std::string&)>;
    using SuFine = std::function<void(int codiceUscita)>;

    Processo();
    ~Processo();  // ferma il programma se è ancora attivo
    Processo(const Processo&) = delete;
    Processo& operator=(const Processo&) = delete;

    // Lancia ErroreConfigurazione se il programma non parte.
    void avvia(const std::filesystem::path& programma, const std::vector<std::string>& argomenti, SuRiga suRiga,
               SuFine suFine);
    void ferma();
    bool attivo() const { return attivo_; }

private:
    struct Interno;
    std::unique_ptr<Interno> interno_;
    std::thread lettore_;
    std::atomic<bool> attivo_{false};
};

}  // namespace leggibot
