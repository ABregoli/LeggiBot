#include "RiservaGazzetta.h"

#include <Poco/URI.h>

#include <algorithm>
#include <cstdlib>

#include "Errori.h"
#include "FonteGazzetta.h"
#include "FonteNormattiva.h"
#include "Testo.h"

namespace leggibot
{

namespace
{

/**
 * @brief Estrae il testo compreso tra due delimitatori.
 * @param t Testo in cui cercare.
 * @param inizio Delimitatore iniziale.
 * @param fine Delimitatore finale.
 * @param da Posizione di partenza.
 * @return Testo trovato, oppure vuoto.
 */
std::string tra(const std::string& t, const std::string& inizio, const std::string& fine, std::size_t da = 0)
{
    const auto i = t.find(inizio, da);
    if(i == std::string::npos)
    {
        return {};
    }
    const auto j = t.find(fine, i + inizio.size());
    return j == std::string::npos ? std::string() : t.substr(i + inizio.size(), j - i - inizio.size());
}

/**
 * @brief Aggiunge un carattere Unicode in UTF-8; lo spazio unificatore diventa uno spazio.
 * @param r Testo da allungare.
 * @param c Codice del carattere.
 */
void aggiungiUtf8(std::string& r, unsigned long c)
{
    if(c == 0xA0)
    {
        c = ' ';  // spazio unificatore
    }
    if(c < 0x80)
    {
        r += static_cast<char>(c);
    }
    else if(c < 0x800)
    {
        r += static_cast<char>(0xC0 | (c >> 6));
        r += static_cast<char>(0x80 | (c & 0x3F));
    }
    else if(c < 0x10000)
    {
        r += static_cast<char>(0xE0 | (c >> 12));
        r += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        r += static_cast<char>(0x80 | (c & 0x3F));
    }
}

/**
 * @brief Sostituisce le entità HTML con i caratteri.
 * @param t Testo con entità.
 * @return Testo in UTF-8; le entità sconosciute restano come sono.
 */
std::string decodifica(const std::string& t)
{
    static const std::vector<std::pair<std::string, unsigned long>> note{
        {"amp", '&'},     {"lt", '<'},      {"gt", '>'},      {"quot", '"'},    {"apos", '\''},   {"nbsp", 0xA0},
        {"agrave", 0xE0}, {"egrave", 0xE8}, {"eacute", 0xE9}, {"igrave", 0xEC}, {"ograve", 0xF2}, {"ugrave", 0xF9},
        {"laquo", 0xAB},  {"raquo", 0xBB},  {"deg", 0xB0},    {"euro", 0x20AC}};
    std::string r;
    for(std::size_t i = 0; i < t.size(); ++i)
    {
        const auto fine = t[i] == '&' ? t.find(';', i) : std::string::npos;
        if(fine == std::string::npos || fine - i > 10)
        {
            r += t[i];
            continue;
        }
        const auto nome = t.substr(i + 1, fine - i - 1);
        unsigned long c = 0;
        if(nome.size() > 1 && nome[0] == '#')
        {
            c = nome[1] == 'x' || nome[1] == 'X' ? std::strtoul(nome.c_str() + 2, nullptr, 16)
                                                 : std::strtoul(nome.c_str() + 1, nullptr, 10);
        }
        else
        {
            for(const auto& [n, v] : note)
            {
                if(nome == n)
                {
                    c = v;
                }
            }
        }
        if(c == 0 || c > 0xFFFF || (c >= 0xD800 && c <= 0xDFFF))
        {
            r += t[i];
            continue;
        }
        aggiungiUtf8(r, c);
        i = fine;
    }
    return r;
}

/**
 * @brief Toglie i tag HTML e decodifica le entità.
 * @param html Frammento di pagina.
 * @return Solo il testo.
 */
std::string soloTesto(const std::string& html)
{
    std::string r;
    for(std::size_t i = 0; i < html.size(); ++i)
    {
        // Un "<" seguito da altro è un segno di minore nel testo.
        const char dopo = i + 1 < html.size() ? html[i + 1] : ' ';
        const bool tag = html[i] == '<' &&
                         (dopo == '/' || dopo == '!' || (dopo >= 'a' && dopo <= 'z') || (dopo >= 'A' && dopo <= 'Z'));
        const auto fine = tag ? html.find('>', i) : std::string::npos;
        if(fine == std::string::npos)
        {
            r += html[i];
        }
        else
        {
            i = fine;
        }
    }
    return decodifica(r);
}

/**
 * @brief Legge un attributo di un tag.
 * @param tag Tag HTML.
 * @param nome Nome dell'attributo.
 * @return Valore, oppure vuoto.
 */
std::string attributo(const std::string& tag, const std::string& nome)
{
    return decodifica(tra(tag, " " + nome + "=\"", "\""));
}

/**
 * @brief Legge un metadato ELI: <meta property="eli:date_document" content="2026-12-21">.
 * @param html Pagina dell'atto.
 * @param nome Nome senza il prefisso "eli:".
 * @return Valore, oppure vuoto.
 */
std::string metadato(const std::string& html, const std::string& nome)
{
    const auto p = html.find("property=\"eli:" + nome + "\"");
    if(p == std::string::npos)
    {
        return {};
    }
    return attributo(html.substr(p, html.find('>', p) - p), "content");
}

/**
 * @brief Cerca la riga che apre un articolo, per esempio "Art. 2-bis".
 * @param parte Testo di una parte dell'atto.
 * @return Etichetta, oppure vuoto.
 */
std::string etichettaArticolo(const std::string& parte)
{
    for(const auto& riga : testo::righe(parte))
    {
        const auto r = testo::compatta(riga);
        if(r.rfind("Art. ", 0) == 0 && r.size() > 5 && r.size() < 30 && r[5] >= '0' && r[5] <= '9')
        {
            return r;
        }
    }
    return {};
}

}  // namespace

RiservaGazzetta::RiservaGazzetta(IClientHttp& http, PoliticaTentativi tentativi, Pausa pausa)
    : m_http(http), m_tentativi(tentativi), m_pausa(std::move(pausa))
{
}

std::string RiservaGazzetta::chiama(const std::string& percorso, const std::string& modulo)
{
    // Poche richieste e distanziate, come farebbe una persona.
    if(!m_primo)
    {
        m_pausa(std::chrono::seconds(5));
    }
    m_primo = false;
    RichiestaHttp r;
    r.url = SITO + percorso;
    if(!modulo.empty())
    {
        r.metodo = "POST";
        r.corpo = modulo;
        r.tipoCorpo = "application/x-www-form-urlencoded";
    }
    const auto p = eseguiConTentativi(m_http, r, m_tentativi, m_pausa);
    if(p.stato != 200)
    {
        throw ErroreTemporaneo("Gazzetta Ufficiale: risposta HTTP " + std::to_string(p.stato));
    }
    return p.corpo;
}

Atto RiservaGazzetta::leggiScheda(const AttoMancante& m, const std::string& html)
{
    Atto a;
    a.fonte = "Gazzetta Ufficiale";
    a.codice = m.codice;
    a.dataPubblicazione = metadato(html, "date_publication");
    a.dataAtto = metadato(html, "date_document");
    // La pagina deve essere proprio quella dell'atto chiesto.
    if(metadato(html, "id_local") != m.codice || a.dataPubblicazione != m.dataPubblicazione || !date::leggi(a.dataAtto))
    {
        throw ErroreDati("Gazzetta Ufficiale: pagina inattesa per " + m.codice);
    }

    // "DECRETO LEGISLATIVO 28 dicembre 2026, n. 243"
    const auto estremi = testo::compatta(soloTesto(tra(html, "<h2 class=\"consultazione\">", "</h2>")));
    for(const char* t : {"LEGGE", "DECRETO-LEGGE", "DECRETO LEGISLATIVO"})
    {
        if(estremi.rfind(std::string(t) + " ", 0) == 0)
        {
            a.tipo = t;
        }
    }
    const auto n = estremi.rfind("n. ");
    if(n != std::string::npos)
    {
        a.numero = testo::ripulisci(estremi.substr(n + 3));
    }
    const bool numeroValido = !a.numero.empty() && a.numero.find_first_not_of("0123456789") == std::string::npos;
    a.titolo = testo::compatta(soloTesto(tra(html, "property=\"eli:title\">", "</span>")));
    a.titolo = testo::compatta(testo::sostituisci(a.titolo, "(" + m.codice + ")", ""));
    if(a.tipo.empty() || !numeroValido || a.titolo.empty())
    {
        throw ErroreDati("Gazzetta Ufficiale: dati incompleti per " + m.codice);
    }
    a.dataVigore = FonteNormattiva::leggiVigore(soloTesto(tra(html, "<h4 class=\"note\">", "</h4>")));

    // Stesso nome permanente usato da Normattiva.
    a.urn = "urn:nir:stato:" +
            std::string(a.tipo == "LEGGE"           ? "legge"
                        : a.tipo == "DECRETO-LEGGE" ? "decreto.legge"
                                                    : "decreto.legislativo") +
            ":" + a.dataAtto + ";" + a.numero;
    a.linkNormattiva = "https://www.normattiva.it/uri-res/N2Ls?" + a.urn;
    a.linkUfficiale =
        std::string(SITO) + "/eli/id/" + testo::sostituisci(a.dataPubblicazione, "-", "/") + "/" + a.codice + "/sg";
    return a;
}

ModuloAtto RiservaGazzetta::leggiModulo(const std::string& html)
{
    ModuloAtto m;
    const auto inizio = html.find("<form id=\"menuExportForm\"");
    const auto fine = html.find("</form>", inizio == std::string::npos ? 0 : inizio);
    if(inizio == std::string::npos || fine == std::string::npos)
    {
        throw ErroreDati("Gazzetta Ufficiale: pagina dell'atto completo cambiata");
    }
    const auto modulo = html.substr(inizio, fine - inizio);
    m.azione = attributo(modulo.substr(0, modulo.find('>')), "action");
    if(m.azione.rfind("/atto/stampa/", 0) != 0)
    {
        throw ErroreDati("Gazzetta Ufficiale: modulo inatteso");
    }

    for(auto i = modulo.find("<input"); i != std::string::npos; i = modulo.find("<input", i + 1))
    {
        // Gli a capo tra gli attributi diventano spazi.
        const auto tag = testo::compatta(modulo.substr(i, modulo.find('>', i) - i));
        const auto nome = attributo(tag, "name");
        if(nome.empty() || (attributo(tag, "type") == "checkbox" && tag.find(" checked=") == std::string::npos))
        {
            continue;
        }
        if(nome == "articoliSelected")
        {
            ++m.elementi;
        }
        std::string valore;
        Poco::URI::encode(attributo(tag, "value"), "!#$&'()*+,/:;=?@[]%", valore);
        m.corpo += (m.corpo.empty() ? "" : "&") + nome + "=" + valore;
    }
    if(m.elementi == 0)
    {
        throw ErroreDati("Gazzetta Ufficiale: atto senza articoli");
    }
    return m;
}

std::vector<Parte> RiservaGazzetta::leggiTesto(const std::string& html, std::size_t elementi)
{
    std::vector<Parte> parti;
    const auto corpo = html.find("class=\"wrapper_pre\"");
    for(auto i = html.find("<PRE", corpo); corpo != std::string::npos && i != std::string::npos;
        i = html.find("<PRE", i + 1))
    {
        const auto da = html.find('>', i), a = html.find("</PRE>", i);
        if(da == std::string::npos || a == std::string::npos)
        {
            throw ErroreTemporaneo("Gazzetta Ufficiale: testo interrotto");
        }
        Parte p;
        p.testo = testo::ripulisci(soloTesto(html.substr(da + 1, a - da - 1)));
        if(p.testo.empty())
        {
            continue;
        }
        // Tabelle e allegati a volte sono solo nel PDF: un riassunto su un testo a metà ingannerebbe.
        if(testo::contiene(testo::minuscolo(testo::compatta(p.testo)), "in formato grafico"))
        {
            throw ErroreDati("Gazzetta Ufficiale: una parte dell'atto è solo nel PDF");
        }
        p.etichetta = etichettaArticolo(p.testo);
        // Dopo gli allegati gli articoli citati non sono dell'atto.
        const auto inizio = testo::minuscolo(p.testo.substr(0, 10));
        const bool allegato = p.etichetta.empty() || inizio.rfind("allegat", 0) == 0 ||
                              inizio.rfind("tabella", 0) == 0 || (!parti.empty() && parti.back().genere == "allegato");
        p.genere = allegato && !parti.empty() ? "allegato" : "articolo";
        if(p.genere == "allegato")
        {
            p.etichetta = "Allegato";
        }
        else if(p.etichetta.empty())
        {
            p.etichetta = "Articolo";
        }
        parti.push_back(std::move(p));
    }
    if(parti.empty() || parti.size() < elementi)
    {
        throw ErroreDati("Gazzetta Ufficiale: testo incompleto");
    }
    return parti;
}

Atto RiservaGazzetta::scaricaAtto(const AttoMancante& m)
{
    const bool valido =
        !m.codice.empty() && m.codice.size() <= 20 && date::leggi(m.dataPubblicazione) &&
        std::all_of(m.codice.begin(), m.codice.end(),
                    [](char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); });
    if(!valido)
    {
        throw ErroreDati("Gazzetta Ufficiale: codice non valido");
    }
    auto a =
        leggiScheda(m, chiama("/eli/id/" + testo::sostituisci(m.dataPubblicazione, "-", "/") + "/" + m.codice + "/sg"));
    const auto modulo =
        leggiModulo(chiama("/atto/vediMenuHTML?atto.dataPubblicazioneGazzetta=" + m.dataPubblicazione +
                           "&atto.codiceRedazionale=" + m.codice + "&tipoSerie=serie_generale&tipoVigenza=originario"));
    a.parti = leggiTesto(chiama(modulo.azione, modulo.corpo), modulo.elementi);
    return a;
}

std::vector<AttoMancante> RiservaGazzetta::elencoRecente()
{
    std::vector<AttoMancante> r;
    FonteGazzetta sommari(m_http, m_tentativi, m_pausa);
    for(const auto& v : sommari.scarica("SG").voci)
    {
        if(FonteNormattiva::tipoAmmesso(v.tipo))
        {
            r.push_back({v.codice, v.data});
        }
    }
    m_primo = false;
    return r;
}

}  // namespace leggibot
