#include "Processo.h"

#include <Poco/Exception.h>
#include <Poco/Pipe.h>
#include <Poco/Process.h>

#include <optional>

#include "Configurazione.h"
#include "Errori.h"
#include "Testo.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace leggibot {

struct Processo::Interno {
    std::optional<Poco::ProcessHandle> processo;
#ifdef _WIN32
    // Se l'interfaccia si interrompe, Windows chiude anche i programmi in questo gruppo:
    // llama-server non resta acceso a occupare la memoria.
    HANDLE gruppo = nullptr;
    Interno() {
        gruppo = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limiti{};
        limiti.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (gruppo) SetInformationJobObject(gruppo, JobObjectExtendedLimitInformation, &limiti, sizeof limiti);
    }
    ~Interno() {
        if (gruppo) CloseHandle(gruppo);
    }
    void aggiungi(DWORD id) const {
        if (HANDLE h = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE, id)) {
            if (gruppo) AssignProcessToJobObject(gruppo, h);
            CloseHandle(h);
        }
    }
#endif
};

Processo::Processo() : interno_(std::make_unique<Interno>()) {}

Processo::~Processo() { ferma(); }

void Processo::avvia(const std::filesystem::path& programma, const std::vector<std::string>& argomenti, SuRiga suRiga,
                     SuFine suFine) {
    if (attivo_) throw ErroreConfigurazione("il programma è già in esecuzione");
    if (lettore_.joinable()) lettore_.join();

    Poco::Pipe uscita;
    try {
        // Uscita normale ed errori finiscono nella stessa sequenza di righe.
        interno_->processo.emplace(Poco::Process::launch(versoUtf8(programma), argomenti, nullptr, &uscita, &uscita));
    } catch (const Poco::Exception& e) {
        throw ErroreConfigurazione("non riesco ad avviare " + versoUtf8(programma) + ": " + e.displayText());
    }
#ifdef _WIN32
    interno_->aggiungi(static_cast<DWORD>(interno_->processo->id()));
#endif
    attivo_ = true;
    lettore_ = std::thread([this, uscita, suRiga = std::move(suRiga), suFine = std::move(suFine)]() mutable {
        std::string sospeso;
        char blocco[4096];
        try {
            for (int n; (n = uscita.readBytes(blocco, sizeof blocco)) > 0;) {
                sospeso.append(blocco, static_cast<std::size_t>(n));
                for (std::size_t f; (f = sospeso.find('\n')) != std::string::npos;) {
                    std::string riga = sospeso.substr(0, f);
                    sospeso.erase(0, f + 1);
                    if (!riga.empty() && riga.back() == '\r') riga.pop_back();
                    suRiga(riga);
                }
            }
        } catch (const Poco::Exception&) {
            // Uscita chiusa di colpo: il programma è terminato.
        }
        if (!sospeso.empty()) suRiga(sospeso);
        int codice = -1;
        try {
            codice = interno_->processo->wait();
        } catch (const Poco::Exception&) {
        }
        attivo_ = false;
        suFine(codice);
    });
}

void Processo::ferma() {
    if (attivo_) {
        try {
            Poco::Process::kill(*interno_->processo);
        } catch (const Poco::Exception&) {
            // Già terminato nel frattempo.
        }
    }
    if (lettore_.joinable()) lettore_.join();
}

}  // namespace leggibot
