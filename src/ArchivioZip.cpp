#include "ArchivioZip.h"

#include <Poco/Checksum.h>
#include <Poco/InflatingStream.h>

#include <cstdint>
#include <sstream>

#include "Errori.h"

namespace leggibot {

namespace {

constexpr std::size_t MASSIMO_ESTRATTO = 500u * 1024 * 1024;

std::uint32_t numero(const std::string& d, std::size_t pos, int byte) {
    if (pos > d.size() || d.size() - pos < static_cast<std::size_t>(byte)) throw ErroreDati("archivio ZIP troncato");
    std::uint32_t v = 0;
    for (int i = byte - 1; i >= 0; --i) v = (v << 8) | static_cast<unsigned char>(d[pos + static_cast<std::size_t>(i)]);
    return v;
}

}  // namespace

std::vector<std::pair<std::string, std::string>> leggiZip(const std::string& d) {
    // Si parte dall'indice in fondo al file: Normattiva non scrive le dimensioni
    // nelle intestazioni dei singoli file, ma nell'indice ci sono sempre.
    const auto fine = d.rfind(std::string("PK\x05\x06", 4));
    if (fine == std::string::npos) throw ErroreDati("il file scaricato non è un archivio ZIP");
    const auto quanti = numero(d, fine + 10, 2);
    std::size_t c = numero(d, fine + 16, 4);

    std::vector<std::pair<std::string, std::string>> r;
    std::size_t totale = 0;
    for (std::uint32_t i = 0; i < quanti; ++i) {
        if (numero(d, c, 4) != 0x02014b50) throw ErroreDati("indice ZIP non valido");
        const auto metodo = numero(d, c + 10, 2);
        const auto crc = numero(d, c + 16, 4);
        const std::size_t compressi = numero(d, c + 20, 4);
        const auto lNome = numero(d, c + 28, 2), lExtra = numero(d, c + 30, 2), lNota = numero(d, c + 32, 2);
        const std::size_t locale = numero(d, c + 42, 4);
        if (c + 46 + lNome > d.size()) throw ErroreDati("indice ZIP troncato");
        const std::string nome = d.substr(c + 46, lNome);
        c += 46 + lNome + lExtra + lNota;

        const std::size_t inizio = locale + 30 + numero(d, locale + 26, 2) + numero(d, locale + 28, 2);
        if (inizio > d.size() || d.size() - inizio < compressi) throw ErroreDati("contenuto ZIP troncato");
        if (!nome.empty() && nome.back() == '/') continue;  // cartella

        std::string contenuto;
        if (metodo == 0) {
            contenuto = d.substr(inizio, compressi);
        } else if (metodo == 8) {
            std::istringstream in(d.substr(inizio, compressi));
            Poco::InflatingInputStream espandi(in, -15);  // -15: dati deflate senza intestazione
            char blocco[16384];
            while (espandi.read(blocco, sizeof blocco) || espandi.gcount() > 0) {
                contenuto.append(blocco, static_cast<std::size_t>(espandi.gcount()));
                if (totale + contenuto.size() > MASSIMO_ESTRATTO) throw ErroreDati("archivio ZIP troppo grande");
            }
        } else {
            throw ErroreDati("compressione ZIP non gestita");
        }
        totale += contenuto.size();

        Poco::Checksum somma(Poco::Checksum::TYPE_CRC32);
        somma.update(contenuto.data(), static_cast<unsigned>(contenuto.size()));
        if (somma.checksum() != crc) throw ErroreDati("file danneggiato nell'archivio ZIP: " + nome);
        r.emplace_back(nome, std::move(contenuto));
    }
    return r;
}

}  // namespace leggibot
