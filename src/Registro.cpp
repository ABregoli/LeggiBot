#include "Registro.h"

#include <Poco/AutoPtr.h>
#include <Poco/ConsoleChannel.h>
#include <Poco/FileChannel.h>
#include <Poco/FormattingChannel.h>
#include <Poco/Logger.h>
#include <Poco/PatternFormatter.h>
#include <Poco/SplitterChannel.h>

#include <iostream>

#include "Configurazione.h"
#include "Testo.h"

namespace leggibot::registro {

namespace {
std::vector<std::string> segreti_;
bool avviato_ = false;
Poco::Logger& logger() { return Poco::Logger::get("LeggiBot"); }
}  // namespace

void avvia(const std::filesystem::path& file) {
    std::filesystem::create_directories(file.parent_path());
    Poco::AutoPtr<Poco::FileChannel> suFile(new Poco::FileChannel(versoUtf8(file)));
    suFile->setProperty("rotation", "5 M");
    suFile->setProperty("archive", "number");
    suFile->setProperty("purgeCount", "5");

    Poco::AutoPtr<Poco::SplitterChannel> entrambi(new Poco::SplitterChannel);
    entrambi->addChannel(suFile);
    entrambi->addChannel(Poco::AutoPtr<Poco::Channel>(new Poco::ConsoleChannel));

    Poco::AutoPtr<Poco::PatternFormatter> formato(new Poco::PatternFormatter("%Y-%m-%d %H:%M:%S [%p] %t"));
    formato->setProperty("times", "local");
    logger().setChannel(Poco::AutoPtr<Poco::Channel>(new Poco::FormattingChannel(formato, entrambi)));
    logger().setLevel(Poco::Message::PRIO_INFORMATION);
    avviato_ = true;
}

void chiudi() {
    avviato_ = false;
    Poco::Logger::shutdown();
}

void nascondi(const std::vector<std::string>& s) { segreti_ = s; }

std::string oscura(std::string m) {
    for (const auto& s : segreti_)
        if (!s.empty()) m = testo::sostituisci(std::move(m), s, "***");
    return m;
}

void info(const std::string& m) { logger().information(oscura(m)); }
void avviso(const std::string& m) { logger().warning(oscura(m)); }
void errore(const std::string& m) {
    // Prima dell'avvio del log un errore deve comunque essere visibile.
    if (avviato_) logger().error(oscura(m));
    else std::cerr << oscura(m) << "\n";
}

}  // namespace leggibot::registro
