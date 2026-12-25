#include "Messaggi.h"

#include "Date.h"
#include "Testo.h"

namespace leggibot::messaggi {

namespace {

const std::string NOTA =
    "Fonte: Normattiva, testo non autentico e gratuito\n<i>Sintesi automatica senza valore legale</i>";

std::string link(const std::string& url, const std::string& etichetta) {
    return "<a href=\"" + testo::escapeHtml(url) + "\">" + testo::escapeHtml(etichetta) + "</a>";
}

std::string vigore(const Atto& a) { return a.dataVigore ? date::italiana(*a.dataVigore) : "non indicato"; }

std::string hashtag(const std::string& tema) { return "#" + testo::sostituisci(tema, " ", "_"); }

}  // namespace

std::string intestazioneAtto(const Atto& a) {
    std::string tipo = testo::minuscolo(a.tipo);
    if (!tipo.empty() && tipo[0] >= 'a' && tipo[0] <= 'z') tipo[0] = static_cast<char>(tipo[0] - 'a' + 'A');
    return tipo + " " + date::italiana(a.dataAtto) + ", n. " + a.numero;
}

std::string singolo(const Atto& a, const Sintesi& s) {
    using testo::escapeHtml;
    std::string m = escapeHtml(hashtag(s.tema)) + "\n<b>" + escapeHtml(intestazioneAtto(a)) + "</b>\n" +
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
    m += link(a.linkUfficiale, "Testo ufficiale in Gazzetta Ufficiale") + "\n\n" + NOTA;
    return m;
}

std::vector<Riepilogo> riepiloghi(const std::vector<Atto>& atti, std::size_t limite) {
    const std::string titolo = "<b>Riepilogo: " + std::to_string(atti.size()) + " nuovi atti</b>";
    const std::string coda = "\nFonte: Normattiva, testo non autentico e gratuito\n<i>Riepilogo automatico senza valore legale</i>";
    // Spazio per intestazione, "(12/34)" e nota finale.
    const std::size_t fisso = lunghezzaVisibile(titolo) + lunghezzaVisibile(coda) + 20;

    std::vector<Riepilogo> gruppi;
    std::size_t usati = 0;
    for (const auto& a : atti) {
        const std::string voce = "• " + link(a.linkUfficiale, intestazioneAtto(a)) + "\n" +
                                 testo::escapeHtml(testo::accorcia(a.titolo, 250)) + "\n";
        const auto l = lunghezzaVisibile(voce);
        if (gruppi.empty() || (usati + l > limite && !gruppi.back().codici.empty())) {
            gruppi.emplace_back();
            usati = fisso;
        }
        gruppi.back().html += voce;
        gruppi.back().codici.push_back(a.codice);
        usati += l;
    }
    for (std::size_t i = 0; i < gruppi.size(); ++i) {
        const std::string pagina =
            gruppi.size() > 1 ? " (" + std::to_string(i + 1) + "/" + std::to_string(gruppi.size()) + ")" : "";
        gruppi[i].html = titolo + pagina + "\n\n" + gruppi[i].html + coda;
    }
    return gruppi;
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
