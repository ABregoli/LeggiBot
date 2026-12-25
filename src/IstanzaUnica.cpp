#include "IstanzaUnica.h"

#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace leggibot {

IstanzaUnica::IstanzaUnica(const std::filesystem::path& file) {
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
#ifdef _WIN32
    // Condivisione 0: una seconda apertura fallisce finché la prima è attiva.
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                           nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        file_ = h;
        ottenuta_ = true;
    } else if (GetLastError() != ERROR_SHARING_VIOLATION) {
        throw std::runtime_error("non riesco a creare il file di blocco nella cartella dei dati");
    }
#else
    file_ = ::open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (file_ < 0) throw std::runtime_error("non riesco a creare il file di blocco nella cartella dei dati");
    ottenuta_ = ::flock(file_, LOCK_EX | LOCK_NB) == 0;
#endif
}

IstanzaUnica::~IstanzaUnica() {
#ifdef _WIN32
    if (file_) CloseHandle(file_);
#else
    if (file_ >= 0) ::close(file_);
#endif
}

}  // namespace leggibot
