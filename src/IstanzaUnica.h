// Impedisce due esecuzioni contemporanee sullo stesso database.
#pragma once
#include <filesystem>

namespace leggibot {

// Tiene aperto in esclusiva un file di blocco. Il sistema lo libera
// da solo anche se il programma si interrompe.
class IstanzaUnica {
public:
    explicit IstanzaUnica(const std::filesystem::path& file);
    ~IstanzaUnica();
    IstanzaUnica(const IstanzaUnica&) = delete;
    IstanzaUnica& operator=(const IstanzaUnica&) = delete;
    bool ottenuta() const { return ottenuta_; }

private:
    bool ottenuta_ = false;
#ifdef _WIN32
    void* file_ = nullptr;
#else
    int file_ = -1;
#endif
};

}  // namespace leggibot
