// Avanzamento di un riassunto: quanto testo ha letto il modello, quanto ha scritto e a che velocità.
#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace leggibot {

struct Avanzamento {
    // Raccolta e Collegamento vengono prima dei riassunti: "atto" descrive l'operazione.
    enum class Fase { Attesa, Lettura, Scrittura, Finito, Raccolta, Collegamento };

    std::string atto;  // es. "Legge 18/12/2026, n. 234"
    int indice = 0, totale = 0;  // legge corrente e quante sono
    int parte = 0, parti = 0;    // parte = 0: sintesi finale
    Fase fase = Fase::Attesa;
    int letti = 0, daLeggere = 0;  // token della richiesta in corso, 0 se il server non li comunica
    int scritti = 0;
    double velocita = 0;  // token al secondo della fase in corso, 0 se non ancora nota
    int percento = 0;     // testo della legge già letto
    int restano = -1;     // stima in secondi per questa legge, -1 se non ancora possibile
};

// LeggiBot passa l'avanzamento all'interfaccia come righe riconoscibili della sua uscita.
std::string scriviRiga(const Avanzamento& a);
std::optional<Avanzamento> leggiRiga(const std::string& riga);

// Ricava percentuale e tempo rimanente dai numeri forniti da llama-server.
class Misura {
public:
    // Caratteri di ogni passo. Le velocità misurate restano valide da una legge all'altra.
    void comincia(std::vector<std::size_t> passi);
    void passo(std::size_t i);
    void lettura(int letti, int totale, int riusati, double millisecondi);
    void scrittura(int scritti, double alSecondo);
    void passoFinito();

    int percento() const;
    int restano() const;
    double velocitaLettura() const { return lettura_; }
    double velocitaScrittura() const { return scrittura_; }

private:
    std::vector<std::size_t> passi_;
    std::size_t corrente_ = 0;
    int letti_ = 0, totale_ = 0, scritti_ = 0;
    double lettura_ = 0, scrittura_ = 0;   // token al secondo
    double tokenPerCarattere_ = 0;
    double scrittiInMedia_ = 0;
    int passiMisurati_ = 0;
};

}  // namespace leggibot
