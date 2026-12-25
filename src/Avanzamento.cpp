#include "Avanzamento.h"

#include <algorithm>

#include "Json.h"

namespace leggibot {

namespace {

constexpr const char* SEGNO = "@avanzamento ";

double decimale(const json::Oggetto::Ptr& o, const std::string& chiave) {
    try {
        return o->optValue<double>(chiave, 0);
    } catch (const std::exception&) {
        return 0;
    }
}

}  // namespace

std::string scriviRiga(const Avanzamento& a) {
    json::Oggetto::Ptr o = new json::Oggetto(Poco::JSON_PRESERVE_KEY_ORDER);
    o->set("atto", a.atto);
    o->set("indice", a.indice);
    o->set("totale", a.totale);
    o->set("parte", a.parte);
    o->set("parti", a.parti);
    o->set("fase", static_cast<int>(a.fase));
    o->set("letti", a.letti);
    o->set("da_leggere", a.daLeggere);
    o->set("scritti", a.scritti);
    o->set("velocita", a.velocita);
    o->set("percento", a.percento);
    o->set("restano", a.restano);
    return SEGNO + json::scrivi(o);
}

std::optional<Avanzamento> leggiRiga(const std::string& riga) {
    if (riga.rfind(SEGNO, 0) != 0) return std::nullopt;
    Avanzamento a;
    try {
        const auto o = json::oggetto(riga.substr(std::string(SEGNO).size()));
        a.atto = json::stringa(o, "atto");
        a.indice = json::intero(o, "indice", 0);
        a.totale = json::intero(o, "totale", 0);
        a.parte = json::intero(o, "parte", 0);
        a.parti = json::intero(o, "parti", 0);
        a.fase = static_cast<Avanzamento::Fase>(std::clamp(json::intero(o, "fase", 0), 0, 3));
        a.letti = json::intero(o, "letti", 0);
        a.daLeggere = json::intero(o, "da_leggere", 0);
        a.scritti = json::intero(o, "scritti", 0);
        a.velocita = decimale(o, "velocita");
        a.percento = std::clamp(json::intero(o, "percento", 0), 0, 100);
        a.restano = json::intero(o, "restano", -1);
    } catch (const ErroreDati&) {
        // Riga rovinata: vale come avanzamento sconosciuto, non va mostrata come testo.
    }
    return a;
}

void Misura::comincia(std::vector<std::size_t> passi) {
    passi_ = std::move(passi);
    passo(0);
}

void Misura::passo(std::size_t i) {
    corrente_ = i;
    letti_ = totale_ = scritti_ = 0;
}

void Misura::lettura(int letti, int totale, int riusati, double millisecondi) {
    letti_ = letti;
    totale_ = totale;
    scritti_ = 0;
    if (letti > riusati && millisecondi > 0) lettura_ = (letti - riusati) * 1000.0 / millisecondi;
    if (corrente_ < passi_.size() && passi_[corrente_] > 0 && totale > 0)
        tokenPerCarattere_ = static_cast<double>(totale) / static_cast<double>(passi_[corrente_]);
}

void Misura::scrittura(int scritti, double alSecondo) {
    letti_ = totale_;
    scritti_ = scritti;
    if (alSecondo > 0) scrittura_ = alSecondo;
}

void Misura::passoFinito() {
    if (scritti_ > 0) {
        scrittiInMedia_ = (scrittiInMedia_ * passiMisurati_ + scritti_) / (passiMisurati_ + 1);
        ++passiMisurati_;
    }
    passo(corrente_ + 1);
}

int Misura::percento() const {
    double fatti = 0, tutti = 0;
    for (std::size_t i = 0; i < passi_.size(); ++i) {
        const auto c = static_cast<double>(passi_[i]);
        tutti += c;
        if (i < corrente_) fatti += c;
        else if (i == corrente_ && totale_ > 0) fatti += c * letti_ / totale_;
    }
    return tutti > 0 ? static_cast<int>(100 * std::min(1.0, fatti / tutti)) : 0;
}

int Misura::restano() const {
    // Finché non è finito almeno un riassunto non si sa quanto scrive il modello.
    if (lettura_ <= 0 || scrittura_ <= 0 || passiMisurati_ == 0) return -1;
    double daLeggere = 0, daScrivere = 0;
    for (std::size_t i = corrente_; i < passi_.size(); ++i) {
        const bool inCorso = i == corrente_ && totale_ > 0;
        daLeggere += inCorso ? totale_ - letti_ : static_cast<double>(passi_[i]) * tokenPerCarattere_;
        daScrivere += inCorso ? std::max(0.0, scrittiInMedia_ - scritti_) : scrittiInMedia_;
    }
    return static_cast<int>(daLeggere / lettura_ + daScrivere / scrittura_);
}

}  // namespace leggibot
