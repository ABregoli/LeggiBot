#include "Date.h"

#include <cstdio>
#include <ctime>

namespace leggibot::date {

using namespace std::chrono;

std::optional<Giorno> leggi(std::string_view s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return std::nullopt;
    int v[3] = {0, 0, 0};
    const int inizio[3] = {0, 5, 8}, lunghezza[3] = {4, 2, 2};
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < lunghezza[k]; ++i) {
            const char c = s[static_cast<std::size_t>(inizio[k] + i)];
            if (c < '0' || c > '9') return std::nullopt;
            v[k] = v[k] * 10 + (c - '0');
        }
    const year_month_day d{year{v[0]}, month{static_cast<unsigned>(v[1])}, day{static_cast<unsigned>(v[2])}};
    if (!d.ok()) return std::nullopt;
    return sys_days{d};
}

std::string iso(Giorno g) {
    const year_month_day d{g};
    char b[32];
    std::snprintf(b, sizeof b, "%04d-%02u-%02u", static_cast<int>(d.year()), static_cast<unsigned>(d.month()),
                  static_cast<unsigned>(d.day()));
    return b;
}

std::string italiana(std::string_view s) {
    if (!leggi(s)) return std::string(s);
    return std::string(s.substr(8, 2)) + "/" + std::string(s.substr(5, 2)) + "/" + std::string(s.substr(0, 4));
}

Giorno oggiLocale() {
    const std::time_t t = std::time(nullptr);
    std::tm l{};
#ifdef _WIN32
    localtime_s(&l, &t);
#else
    localtime_r(&t, &l);
#endif
    return sys_days{year{l.tm_year + 1900} / month{static_cast<unsigned>(l.tm_mon + 1)} /
                    day{static_cast<unsigned>(l.tm_mday)}};
}

std::string adessoUtc() {
    const std::time_t t = std::time(nullptr);
    std::tm u{};
#ifdef _WIN32
    gmtime_s(&u, &t);
#else
    gmtime_r(&t, &u);
#endif
    char b[32];
    std::strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%SZ", &u);
    return b;
}

}  // namespace leggibot::date
