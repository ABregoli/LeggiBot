#include "Messaggi.h"

#include <algorithm>

#include "Date.h"
#include "Regioni.h"
#include "Testo.h"

namespace leggibot::messaggi {

namespace {

/**
 * @brief Compone la nota finale di un messaggio.
 * @param fonte Da dove viene il testo.
 * @param cosa "Sintesi automatica" o "Riepilogo automatico".
 * @return Nota in HTML.
 */
std::string nota(const std::string& fonte, const std::string& cosa)
{
    return "Fonte: " + testo::escapeHtml(fonte) + ", testo non autentico e gratuito\n<i>" + cosa +
           " senza valore legale</i>";
}

std::string link(const std::string& url, const std::string& etichetta) {
    return "<a href=\"" + testo::escapeHtml(url) + "\">" + testo::escapeHtml(etichetta) + "</a>";
}

std::string vigore(const Atto& a) { return a.dataVigore ? date::italiana(*a.dataVigore) : "non indicato"; }

// Telegram accetta solo lettere, cifre e trattino basso. Le lettere accentate restano.
bool ammesso(char c) {
    const auto u = static_cast<unsigned char>(c);
    return u >= 0x80 || (u >= '0' && u <= '9') || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z');
}

// "previdenza sociale" -> "#previdenza_sociale"
std::string hashtagTema(const std::string& tema) {
    std::string r;
    for (char c : tema) {
        if (ammesso(c)) r += c;
        else if (!r.empty() && r.back() != '_') r += '_';
    }
    while (!r.empty() && r.back() == '_') r.pop_back();
    return "#" + (r.empty() ? "altro" : r);
}

// "Emilia-Romagna" -> "#EmiliaRomagna"
std::string hashtagNome(const std::string& nome) {
    std::string r = "#";
    bool iniziale = true;
    for (char c : nome) {
        if (ammesso(c)) r += iniziale && c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
        iniziale = !ammesso(c);
    }
    return r;
}

struct TipoAtto {
    const char *nome, *hashtag;
};
constexpr TipoAtto TIPI[] = {
    {"LEGGE", "#Legge"}, {"DECRETO LEGGE", "#DecretoLegge"}, {"DECRETO LEGISLATIVO", "#DecretoLegislativo"}};

// I tipi della Gazzetta sono molti: per avere filtri coerenti si usa un elenco fisso, dal più preciso.
// Vale l'inizio del tipo: "REGOLAMENTO DI ESECUZIONE" è un regolamento.
constexpr TipoAtto TIPI_GAZZETTA[] = {
    {"LEGGE REGIONALE", "#LeggeRegionale"},
    {"REGOLAMENTO REGIONALE", "#RegolamentoRegionale"},
    {"LEGGE", "#Legge"},
    {"DECRETO LEGGE", "#DecretoLegge"},
    {"DECRETO LEGISLATIVO", "#DecretoLegislativo"},
    {"DECRETO", "#Decreto"},
    {"DELIBERA", "#Delibera"},
    {"DETERMINA", "#Determina"},
    {"ORDINANZA", "#Ordinanza"},
    {"SENTENZA", "#Sentenza"},
    {"ATTO DI PROMOVIMENTO", "#AttoDiPromovimento"},
    {"RICORSO", "#Ricorso"},
    {"REGOLAMENTO", "#Regolamento"},
    {"DIRETTIVA", "#Direttiva"},
    {"DECISIONE", "#Decisione"},
    {"ACCORDO", "#Accordo"},
    {"CIRCOLARE", "#Circolare"},
    {"PROVVEDIMENTO", "#Provvedimento"},
    {"COMUNICATO", "#Comunicato"},
    {"CONCORSO", "#Concorso"},
    {"DIARIO", "#DiarioProve"},
    {"RETTIFICA", "#Rettifica"},
    {"AVVISO DI RETTIFICA", "#Rettifica"},
    {"BANDO DI GARA", "#BandoDiGara"},
    {"ASTA PUBBLICA", "#AstaPubblica"},
    {"CONVOCAZIONE DI ASSEMBLEA", "#Assemblea"},
    {"AVVISO", "#Avviso"},
};

std::vector<std::string> hashtagGazzetta(const VoceGazzetta& v) {
    std::vector<std::string> r;
    const auto tipo = regioni::normalizza(v.tipo) + " ";
    for (const auto& t : TIPI_GAZZETTA)
        // "DELIBERA" vale anche per "DELIBERAZIONE", "LEGGE" non per altre parole.
        if (tipo.rfind(t.nome, 0) == 0) {
            r.push_back(t.hashtag);
            break;
        }
    for (const auto& x : v.regione.regioni) r.push_back(hashtagNome(x));
    return r;
}

const char* hashtagSerie(const std::string& sigla) {
    for (const auto& s : serieGazzetta())
        if (sigla == s.sigla) return s.hashtag;
    return "";
}

std::string numeroPerEsteso(const std::string& serie, int numero, const std::string& data) {
    return "Gazzetta Ufficiale, " + nomeSerie(serie) + " n. " + std::to_string(numero) + " del " + date::italiana(data);
}

bool conNomiPrivati(const VoceGazzetta& v) { return v.serie == "P2"; }

std::string titoloVoce(const VoceGazzetta& v) {
    std::string t = v.estremi;
    if (conNomiPrivati(v)) {
        const bool eredita = regioni::normalizza(v.ente).rfind("EREDITA ", 0) == 0;
        t = eredita ? "" : v.ente;
        const auto tipo = v.tipo.empty() ? "INSERZIONE" : v.tipo;
        t += (t.empty() ? "" : " - ") + tipo;
    }
    return testo::accorcia(t.empty() ? "Atto " + v.codice : t, 300);
}

const std::string NOTA_GAZZETTA =
    "Fonte: Gazzetta Ufficiale, testo non autentico e gratuito\n<i>Dati del sommario, senza riassunto</i>";

std::string unisci(const std::vector<std::string>& v) {
    std::string r;
    for (const auto& x : v) r += (r.empty() ? "" : " ") + x;
    return r;
}

}  // namespace

std::string intestazioneAtto(const Atto& a) {
    std::string tipo = testo::minuscolo(a.tipo);
    if (!tipo.empty() && tipo[0] >= 'a' && tipo[0] <= 'z') tipo[0] = static_cast<char>(tipo[0] - 'a' + 'A');
    return tipo + " " + date::italiana(a.dataAtto) + ", n. " + a.numero;
}

std::vector<std::string> hashtagAtto(const Atto& a) {
    std::vector<std::string> r;
    const auto tipo = regioni::normalizza(a.tipo);
    for (const auto& t : TIPI)
        if (tipo == t.nome) r.push_back(t.hashtag);
    for (const auto& x : regioni::riconosci("", a.titolo).regioni) r.push_back(hashtagNome(x));
    return r;
}

std::string elencoHashtag(const std::vector<std::string>& temi) {
    std::vector<std::string> t, tipi, nomi, serie;
    for (const auto& x : temi) t.push_back(hashtagTema(x));
    for (const auto& x : TIPI) tipi.push_back(x.hashtag);
    for (const auto& x : TIPI_GAZZETTA)
        if (std::find(tipi.begin(), tipi.end(), x.hashtag) == tipi.end()) tipi.push_back(x.hashtag);
    for (const auto& x : serieGazzetta()) serie.push_back(x.hashtag);
    for (const auto& x : regioni::elenco()) nomi.push_back(hashtagNome(x));
    return "🔎 Come filtrare le notizie\n"
           "Tocca un hashtag per vedere solo i messaggi di quella categoria.\n\n"
           "Tema (solo leggi riassunte)\n" + unisci(t) + "\n\nSerie della Gazzetta\n" + unisci(serie) + "\n\nTipo di atto\n" + unisci(tipi) +
           "\n\nRegione (quando si può ricavare)\n" + unisci(nomi) + "\n";
}

std::string singolo(const Atto& a, const Sintesi& s) {
    using testo::escapeHtml;
    auto filtri = hashtagAtto(a);
    filtri.insert(filtri.begin(), hashtagTema(s.tema));
    std::string m = escapeHtml(unisci(filtri)) + "\n<b>" + escapeHtml(intestazioneAtto(a)) + "</b>\n" +
                    escapeHtml(testo::accorcia(a.titolo, 700)) + "\n\n";
    if (s.disponibile) {
        if (s.cosaCambia.size() == 1) {
            m += "<b>Cosa cambia:</b> " + escapeHtml(s.cosaCambia[0]) + "\n";
        } else {
            m += "<b>Cosa cambia:</b>\n";
            for (const auto& r : s.cosaCambia) m += "• " + escapeHtml(r) + "\n";
        }
        m += "<b>Per chi:</b> " + escapeHtml(s.perChi) + "\n";
        m += "<b>Da quando:</b> " + escapeHtml(s.daQuando) + "\n";
        if (!s.attiModificati.empty()) {
            std::string elenco;
            for (const auto& x : s.attiModificati) elenco += (elenco.empty() ? "" : "; ") + x;
            m += "<b>Modifica:</b> " + escapeHtml(testo::accorcia(elenco, 500)) + "\n";
        }
        if (s.daVerificare()) {
            std::string elenco;
            for (const auto& x : s.valoriNonTrovati) elenco += (elenco.empty() ? "" : "; ") + x;
            m += "⚠️ <b>Da verificare</b> (non trovato nel testo): " + escapeHtml(testo::accorcia(elenco, 300)) + "\n";
        }
    } else {
        m += "Sintesi non disponibile: consulta il testo ufficiale.\n";
    }
    m += "\n<b>In vigore dal:</b> " + escapeHtml(vigore(a)) + "\n";
    m += link(a.linkUfficiale, "Testo ufficiale in Gazzetta Ufficiale") + "\n\n" + nota(a.fonte, "Sintesi automatica");
    return m;
}

namespace {

// Oltre 100 tra link, hashtag e grassetti Telegram ignora quelli in più: i link sparirebbero.
constexpr std::size_t MASSIMO_ELEMENTI = 90;

// Raggruppa le voci senza superare il limite. "fisso" comprende lo spazio per "(12/34)".
std::vector<Riepilogo> raggruppa(const std::vector<std::pair<std::string, std::string>>& voci,  // codice, html
                                 const std::string& titolo, const std::string& coda, std::size_t limite) {
    const std::size_t fisso = lunghezzaVisibile(titolo) + lunghezzaVisibile(coda) + 20;
    std::vector<Riepilogo> gruppi;
    std::size_t usati = 0, elementi = 0;
    for (const auto& [codice, voce] : voci) {
        const auto l = lunghezzaVisibile(voce);
        const auto e = 1 + static_cast<std::size_t>(std::count(voce.begin(), voce.end(), '#'));
        if (gruppi.empty() || ((usati + l > limite || elementi + e > MASSIMO_ELEMENTI) && !gruppi.back().codici.empty())) {
            gruppi.emplace_back();
            usati = fisso;
            elementi = 0;
        }
        gruppi.back().html += voce;
        gruppi.back().codici.push_back(codice);
        usati += l;
        elementi += e;
    }
    for (std::size_t i = 0; i < gruppi.size(); ++i) {
        const std::string pagina =
            gruppi.size() > 1 ? " (" + std::to_string(i + 1) + "/" + std::to_string(gruppi.size()) + ")" : "";
        gruppi[i].html = titolo + pagina + "\n\n" + gruppi[i].html + "\n" + coda;
    }
    return gruppi;
}

std::string voceRiepilogo(const std::string& url, const std::string& titolo, const std::string& oggetto,
                          const std::vector<std::string>& hashtag) {
    return "• " + (url.empty() ? testo::escapeHtml(titolo) : link(url, titolo)) + "\n" +
           (oggetto.empty() ? "" : testo::escapeHtml(testo::accorcia(oggetto, 250)) + "\n") +
           (hashtag.empty() ? "" : unisci(hashtag) + "\n");
}

}  // namespace

std::vector<Riepilogo> riepiloghi(const std::vector<Atto>& atti, std::size_t limite) {
    std::vector<std::pair<std::string, std::string>> voci;
    std::string fonti;
    for (const auto& a : atti)
        if (!testo::contiene(fonti, a.fonte)) fonti += (fonti.empty() ? "" : " e ") + a.fonte;
    // Il tema manca: nel riepilogo gli atti non sono riassunti.
    for (const auto& a : atti)
        voci.emplace_back(a.codice, voceRiepilogo(a.linkUfficiale, intestazioneAtto(a), a.titolo, hashtagAtto(a)));
    return raggruppa(voci, "<b>Riepilogo: " + std::to_string(atti.size()) + " nuovi atti</b>",
                     nota(fonti, "Riepilogo automatico"),
                     limite);
}

std::string voceGazzetta(const VoceGazzetta& v) {
    using testo::escapeHtml;
    auto filtri = hashtagGazzetta(v);
    filtri.insert(filtri.begin(), hashtagSerie(v.serie));
    std::string m = unisci(filtri) + "\n<b>" + escapeHtml(titoloVoce(v)) + "</b>\n";
    if (!conNomiPrivati(v)) m += escapeHtml(testo::accorcia(v.oggetto, 1500)) + "\n";
    m += "\n";
    if (!v.regione.regioni.empty()) {
        std::string nomi;
        for (const auto& x : v.regione.regioni) nomi += (nomi.empty() ? "" : ", ") + x;
        m += "<b>Regione:</b> " + escapeHtml(nomi) +
             (v.regione.origine == regioni::Origine::Sede      ? " (dedotta dal nome dell'ente)"
              : v.regione.origine == regioni::Origine::Oggetto ? " (citata nell'oggetto)"
                                                               : "") + "\n";
    }
    m += numeroPerEsteso(v.serie, v.numero, v.data) + "\n";
    if (!v.link.empty()) m += link(v.link, "Testo ufficiale") + "\n";
    return m + "\n" + NOTA_GAZZETTA;
}

std::vector<Riepilogo> riepiloghiGazzetta(const NumeroGazzetta& n, std::size_t limite) {
    // Per regione: chi filtra con un hashtag trova gli atti vicini, in pochi messaggi.
    auto voci = n.voci;
    std::stable_sort(voci.begin(), voci.end(), [](const auto& a, const auto& b) {
        const auto chiave = [](const VoceGazzetta& v) {
            return v.regione.regioni.empty() ? std::string() : v.regione.regioni.front();
        };
        return chiave(a) < chiave(b);
    });
    std::vector<std::pair<std::string, std::string>> pronte;
    for (const auto& v : voci)
        pronte.emplace_back(v.codice, voceRiepilogo(v.link, titoloVoce(v), conNomiPrivati(v) ? "" : v.oggetto,
                                                    hashtagGazzetta(v)));
    return raggruppa(pronte,
                     std::string(hashtagSerie(n.serie)) + "\n<b>" + numeroPerEsteso(n.serie, n.numero, n.data) + ": " +
                         std::to_string(n.voci.size()) + " atti</b>",
                     NOTA_GAZZETTA, limite);
}

std::string senzaTag(const std::string& html) {
    std::string r;
    bool tag = false;
    for (char c : html) {
        if (c == '<') tag = true;
        else if (c == '>' && tag) tag = false;
        else if (!tag) r += c;
    }
    for (const auto& [da, a] : std::initializer_list<std::pair<const char*, const char*>>{
             {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&amp;", "&"}})
        r = testo::sostituisci(std::move(r), da, a);
    return r;
}

std::size_t lunghezzaVisibile(const std::string& html) { return testo::lunghezzaUtf16(senzaTag(html)); }

}  // namespace leggibot::messaggi
