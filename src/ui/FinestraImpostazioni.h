// Finestra per scegliere canale, llama-server e modello.
#pragma once
#include <filesystem>

namespace leggibot::ui {

// Restituisce true se le impostazioni sono state salvate.
bool modificaImpostazioni(const std::filesystem::path& config);

}  // namespace leggibot::ui
