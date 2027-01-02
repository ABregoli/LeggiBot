# 6. Sommari della Gazzetta

Codice: [`FonteGazzetta.cpp`](../src/FonteGazzetta.cpp), [`Regioni.cpp`](../src/Regioni.cpp), [`Comuni.cpp`](../src/Comuni.cpp), [`InvioGazzetta.cpp`](../src/InvioGazzetta.cpp).

Questa parte è separata dalle leggi. Riguarda **tutti** gli atti della Gazzetta, ma solo titolo, oggetto e link: niente testo e niente riassunto. Un errore qui non ferma le leggi.

Non va confusa con la [riserva](03-raccolta-delle-leggi.md#la-riserva-il-sito-della-gazzetta), che usa lo stesso sito per avere il testo di una legge.

## Le serie

| Sigla | Serie | Hashtag |
|---|---|---|
| `SG` | Serie Generale | `#SerieGenerale` |
| `S1` | Corte Costituzionale | `#CorteCostituzionale` |
| `S2` | Unione Europea | `#UnioneEuropea` |
| `S3` | Regioni | `#Regioni` |
| `S4` | Concorsi ed Esami | `#Concorsi` |
| `S5` | Contratti Pubblici | `#ContrattiPubblici` |
| `P2` | Foglio delle inserzioni | `#Inserzioni` |

L'elenco è in `serieGazzetta()`. All'inizio non ne è scelta nessuna.

## Lettura

`leggiGazzetta` in [`main.cpp`](../src/main.cpp) chiama `FonteGazzetta::scarica` per ogni serie scelta: una sola richiesta, al feed RSS ufficiale `https://www.gazzettaufficiale.it/rss/{sigla}`.

`FonteGazzetta::interpreta` legge l'XML, con le entità esterne disattivate per sicurezza, e crea una `VoceGazzetta` per atto:

| Campo | Come si ricava |
|---|---|
| `data`, `numero` | Dal link del numero, `/eli/gu/2026/12/24/299/...` |
| `codice` | Dalle parentesi che chiudono l'oggetto |
| `ente`, `tipo` | Dal titolo, `ENTE - TIPO data, n. X` |
| `ente` in `S5` e `P2` | È l'intero titolo |
| `tipo` in `S5` e `P2` | Dalle prime parole dell'oggetto, con `tipoDaOggetto` |
| `link` | Solo se porta a `www.gazzettaufficiale.it` |
| `regione` | Con `regioni::riconosci` |

Se ci sono atti ma nessuno è comprensibile, il formato è probabilmente cambiato e viene segnalato.

**Limite importante:** ogni feed contiene solo l'ultimo numero. Quelli usciti a PC spento non si recuperano. `Archivio::aggiungiGazzetta` se ne accorge confrontando i numeri dello stesso anno e lo scrive nel log.

## Da dove viene la regione

`regioni::riconosci` prova tre strade, dalla più sicura, e ricorda sempre quale ha usato:

| Origine | Regola | Nella finestra |
|---|---|---|
| `Ente` | L'ente contiene "Regione" o "Regionale" e il nome di una regione, oppure è una provincia autonoma | `Lazio` |
| `Sede` | Il nome dell'ente finisce con un comune: "Università di Ferrara" | `Emilia-Romagna *` |
| `Oggetto` | L'oggetto nomina la regione subito dopo "Regione" | `Lazio *` |
| `Nessuna` | Nessuna delle precedenti | `non indicata` |

L'asterisco significa **dedotta**. Per un ente nazionale con sede a Roma indica quindi il Lazio.

I confronti usano `regioni::normalizza`: maiuscolo, senza accenti né punteggiatura, così "Forlì" e "FORLI'" coincidono. `Comuni.cpp` è generato dall'elenco comuni-json, dati ISTAT 2020. Mancano i 6 nomi presenti in più regioni, perché da soli non dicono quale.

## Invio su Telegram

Partono solo le serie in `gazzetta.telegram`. `Archivio::gazzettaDaInviare` sceglie:

- gli atti **in attesa**, cioè arrivati dopo la scelta della serie;
- quelli dell'**ultimo numero**, anche se scaricati prima della scelta;
- mai i numeri precedenti alla scelta;
- mai leggi, decreti-legge e decreti legislativi della Serie Generale: arrivano da Normattiva, con il riassunto.

`inviaGazzetta` procede un numero alla volta, dal più vecchio:

| Atti nel numero | Messaggi |
|---|---|
| Fino a `soglia_riepilogo` | Uno per atto, con `messaggi::voceGazzetta` |
| Di più | Raggruppati e ordinati per regione, con `messaggi::riepiloghiGazzetta` |

Dopo ogni messaggio gli atti vengono segnati `inviata`. Se Telegram ne rifiuta uno diventa `errore` e non si ripete. Se cade la rete, il resto aspetta la volta dopo.

Togliendo una serie dalla scelta la sua attesa viene cancellata (`Archivio::annullaCodaGazzetta`): riattivandola non partono gli arretrati tutti insieme.

## Nomi di persone

Il Foglio delle inserzioni contiene eredità, notifiche e altri dati di privati. Per la serie `P2` i messaggi omettono l'oggetto e, per le eredità, anche il nome: restano ente, tipo e link (`conNomiPrivati` e `titoloVoce` in [`Messaggi.cpp`](../src/Messaggi.cpp)). Nella finestra e nel database, che restano sul PC, i dati sono completi.

Le altre serie riportano l'oggetto com'è pubblicato.
