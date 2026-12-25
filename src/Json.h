// Lettura tollerante dei campi JSON: un campo assente o nullo vale stringa vuota.
#pragma once
#include <Poco/Dynamic/Var.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Parser.h>

#include <sstream>
#include <string>

#include "Errori.h"

namespace leggibot::json {

using Oggetto = Poco::JSON::Object;
using Lista = Poco::JSON::Array;

inline std::string stringa(const Oggetto::Ptr& o, const std::string& chiave) {
    if (!o || !o->has(chiave) || o->isNull(chiave) || o->isObject(chiave) || o->isArray(chiave)) return {};
    return o->get(chiave).convert<std::string>();
}

inline int intero(const Oggetto::Ptr& o, const std::string& chiave, int predefinito) {
    try {
        const auto s = stringa(o, chiave);
        return s.empty() ? predefinito : std::stoi(s);
    } catch (const std::exception&) {
        return predefinito;
    }
}

inline Oggetto::Ptr oggetto(const std::string& testo) {
    try {
        Poco::JSON::Parser p;
        return p.parse(testo).extract<Oggetto::Ptr>();
    } catch (const std::exception&) {
        throw ErroreDati("risposta JSON non valida");
    }
}

inline std::string scrivi(const Oggetto::Ptr& o) {
    std::ostringstream s;
    o->stringify(s);
    return s.str();
}

}  // namespace leggibot::json
