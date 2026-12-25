// Tipi di errore: distinguono ciò che va ritentato da ciò che richiede un intervento.
#pragma once
#include <stdexcept>
#include <string>

namespace leggibot {

// Rete assente, servizio sovraccarico, tempo scaduto: si riprova più tardi.
struct ErroreTemporaneo : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// config.json, token o canale errati: riprovare non serve.
struct ErroreConfigurazione : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Risposta inattesa o dati non validi, riferiti al singolo elemento.
struct ErroreDati : std::runtime_error {
    using std::runtime_error::runtime_error;
};

}  // namespace leggibot
