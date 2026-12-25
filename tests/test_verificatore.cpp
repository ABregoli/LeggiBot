#include <doctest/doctest.h>

#include "Verificatore.h"

using leggibot::Verificatore;
using Lista = std::vector<std::string>;

TEST_CASE("numeri: importi equivalenti scritti in modi diversi") {
    const Verificatore v("nel limite di euro 50.000.000 per il 2026, 5,6 milioni di euro per il 2027 e da 1.000 a 5.000 euro");
    CHECK(v.nonTrovati("Stanziati 50 milioni di euro").empty());
    CHECK(v.nonTrovati("€ 50.000.000,00").empty());
    CHECK(v.nonTrovati("5.600.000 €").empty());
    CHECK(v.nonTrovati("da 1.000 euro a 5.000 euro").empty());
    CHECK(v.nonTrovati("Stanziati 500 milioni di euro") == Lista{"500 milioni di euro"});
    // Stesso numero, scala diversa: è un errore da segnalare.
    CHECK(v.nonTrovati("5,6 miliardi di euro").size() == 1);
    CHECK(v.nonTrovati("50 mila euro").size() == 1);
}

TEST_CASE("numeri: percentuali in cifre e in lettere") {
    const Verificatore v("un contributo del 20 per cento, elevato al trentacinque per cento; aliquota 1,50%; 7 anni");
    CHECK(v.nonTrovati("sconto del 20%").empty());
    CHECK(v.nonTrovati("fino al 35 per cento").empty());
    CHECK(v.nonTrovati("aliquota dell'1,5 per cento").empty());
    CHECK(v.nonTrovati("sconto del 25%") == Lista{"25%"});
    // Il 7 c'è, ma come numero di anni e non come percentuale.
    CHECK(v.nonTrovati("il 7%").size() == 1);
}

TEST_CASE("numeri: date in formati diversi") {
    const Verificatore v("dal 1° gennaio 2027 e fino al 31 dicembre 2028. In vigore dal: 22/12/2026");
    CHECK(v.nonTrovati("dal 1 gennaio 2027").empty());
    CHECK(v.nonTrovati("dal primo gennaio 2027").empty());
    CHECK(v.nonTrovati("dal 01/01/2027").empty());
    CHECK(v.nonTrovati("da gennaio 2027").empty());
    CHECK(v.nonTrovati("entro il 31 dicembre").empty());
    CHECK(v.nonTrovati("dal 22 dicembre 2026").empty());
    CHECK(v.nonTrovati("dal 1 gennaio 2028").size() == 1);
    CHECK(v.nonTrovati("dal 22 dicembre 2027").size() == 1);
    CHECK(v.nonTrovati("da marzo 2027").size() == 1);
}

TEST_CASE("numeri: valori semplici e ripetizioni") {
    const Verificatore v("entro trenta giorni, ai sensi della legge 23 agosto 1988, n. 400");
    CHECK(v.nonTrovati("entro 30 giorni").empty());
    CHECK(v.nonTrovati("legge n. 400 del 1988").empty());
    CHECK(v.nonTrovati("entro 60 giorni, cioè 60 giorni") == Lista{"60"});
    CHECK(v.nonTrovati("non indicato").empty());
    CHECK(Verificatore("").nonTrovati("").empty());
}
