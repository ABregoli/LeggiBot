#include <doctest/doctest.h>

#include "Aiuti.h"
#include "Calendario.h"
#include "Testo.h"

using namespace prove;

TEST_CASE("calendario: in arrivo, già in vigore e senza data") {
    const auto oggi = giorno("2026-12-25");
    std::vector<calendario::Voce> v;
    for (const char* d : {"2026-12-20", "2027-03-01", "", "2026-12-25", "2026-12-26"}) {
        auto a = atto("26G00001", "2026-12-18");
        if (*d) a.dataVigore = d;
        else a.dataVigore.reset();
        v.push_back(calendario::voce(a));
    }
    calendario::ordina(v, oggi);
    CHECK(v[0].vigore == giorno("2026-12-26"));
    CHECK(v[1].vigore == giorno("2027-03-01"));
    CHECK(v[2].vigore == oggi);
    CHECK(v[3].vigore == giorno("2026-12-20"));
    CHECK_FALSE(v[4].vigore);
    CHECK(calendario::futura(v[0], oggi));
    CHECK_FALSE(calendario::futura(v[2], oggi));
    CHECK_FALSE(calendario::futura(v[4], oggi));
    CHECK(calendario::quando(v[0].vigore, oggi) == "Da domani");
    CHECK(calendario::quando(v[1].vigore, oggi) == "Tra 66 giorni");
    CHECK(calendario::quando(v[2].vigore, oggi) == "Da oggi");
    CHECK(calendario::quando(v[3].vigore, oggi) == "Da 5 giorni");
    CHECK(calendario::quando(v[4].vigore, oggi) == "Data non indicata");
}

TEST_CASE("calendario: decorrenze particolari solo se scritte nel testo") {
    CHECK(calendario::decorrenzeParticolari(
              atto("26G00001", "2026-12-18", "2. La presente legge entra in vigore il giorno successivo a quello "
                                             "della sua pubblicazione. Sono abrogate le disposizioni precedenti."))
              .empty());
    const auto f = calendario::decorrenzeParticolari(
        atto("26G00002", "2026-12-18",
             "a decorrere dal 1° gennaio 2028.\n  9. Le disposizioni del presente articolo entrano in vigore e\n"
             "acquistano efficacia alle condizioni previste dalla legge n. 317 del 1986. 10. Altro comma."));
    REQUIRE(f.size() == 1);
    CHECK(f[0] == "Le disposizioni del presente articolo entrano in vigore e acquistano efficacia alle condizioni "
                  "previste dalla legge n. 317 del 1986.");
}
