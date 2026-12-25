// Date di calendario in formato AAAA-MM-GG (ordinabili come testo).
#pragma once
#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace leggibot::date {

using Giorno = std::chrono::sys_days;

std::optional<Giorno> leggi(std::string_view iso);
std::string iso(Giorno g);
std::string italiana(std::string_view iso);  // "2026-12-22" -> "22/12/2026"
Giorno oggiLocale();
std::string adessoUtc();  // AAAA-MM-GGThh:mm:ssZ

}  // namespace leggibot::date
