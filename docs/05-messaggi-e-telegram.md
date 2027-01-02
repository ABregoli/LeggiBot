# 5. Messaggi e Telegram

Codice: [`Motore.cpp`](../src/Motore.cpp), [`Messaggi.cpp`](../src/Messaggi.cpp), [`Pubblicatore.cpp`](../src/Pubblicatore.cpp).

## Messaggi singoli o riepilogo

`Motore::lavora` prende gli atti in sospeso, dal più vecchio:

| Atti in sospeso | Che cosa parte |
|---|---|
| Nessuno | Nulla |
| Fino a `soglia_riepilogo` (10) | Un messaggio per atto, con il riassunto |
| Di più | Solo un riepilogo con titoli e link, **senza usare l'IA** |

Nel caso normale ogni atto viene riassunto e inviato prima di passare al successivo. Se Telegram smette di rispondere i riassunti continuano: sarà lavoro già fatto per la volta dopo.

## Il messaggio di una legge

Lo compone `messaggi::singolo`, in HTML:

```
#fisco #DecretoLegge #Lazio
Decreto-legge 21/12/2026, n. 235
Titolo dell'atto

Cosa cambia:
• prima novità
• seconda novità
Per chi: ...
Da quando: ...
Modifica: ...
⚠️ Da verificare (non trovato nel testo): ...

In vigore dal: 01/01/2027
Testo ufficiale in Gazzetta Ufficiale

Fonte: Normattiva, testo non autentico e gratuito
Sintesi automatica senza valore legale
```

- "Modifica" e "Da verificare" compaiono solo quando servono.
- "In vigore dal" è la data ufficiale; "Da quando" è scritto dall'IA.
- La fonte è quella salvata con l'atto.
- Ogni testo passa da `testo::escapeHtml`: un `<` nel titolo non può rompere il messaggio.
- Titolo ed elenchi vengono accorciati con `testo::accorcia`, mai a metà parola.

## Il riepilogo

`messaggi::riepiloghi` elenca gli atti e li divide in più messaggi se serve, numerati `(1/3)`. La divisione la fa `raggruppa`, con due limiti:

- **4096 caratteri visibili**, il massimo di Telegram, contati da `lunghezzaVisibile` senza i tag;
- **90 elementi** tra link e hashtag, perché oltre 100 Telegram ignora quelli in più e i link sparirebbero.

Un atto sta sempre per intero in un solo messaggio. Gli atti usciti in un riepilogo risultano inviati: il riassunto singolo non arriva dopo.

## Hashtag

| Gruppo | Da dove viene | Esempio |
|---|---|---|
| Tema | Campo `tema` della sintesi | `#fisco` |
| Tipo | Elenco fisso `TIPI` | `#DecretoLegge` |
| Regione | Solo se il titolo la nomina | `#EmiliaRomagna` |

Gli hashtag vengono da elenchi fissi, così chi tocca un filtro trova sempre gli stessi. `messaggi::elencoHashtag` produce l'elenco da fissare nel canale, stampato da `--hashtag`. Nei riepiloghi manca il tema, perché gli atti non sono riassunti.

## L'invio

`PubblicatoreTelegram::pubblica` chiama `sendMessage`, con l'anteprima dei link spenta. Aspetta 3 secondi tra un messaggio e l'altro per restare sotto i limiti di Telegram. Se Telegram risponde 429 rispetta l'attesa richiesta in `retry_after`, più un secondo.

Le risposte negative diventano tipi di errore diversi (funzione `risultato`):

| Risposta | Errore | Conseguenza |
|---|---|---|
| 401 o 404 | Configurazione: token sbagliato | Gli invii si fermano |
| "chat not found", 403, permessi mancanti | Configurazione: canale o permessi | Gli invii si fermano |
| Rete assente, 429, 5xx dopo i tentativi | Temporaneo | Gli invii si fermano, si riprova la volta dopo |
| Altro rifiuto | Dati: riguarda quel messaggio | Atto in errore, si passa al successivo. Al massimo 3 volte |

## Perché non arrivano doppioni

`Motore::invia` annota l'invio **prima** di farlo e lo conferma dopo:

```mermaid
sequenceDiagram
    participant M as Motore
    participant A as Archivio
    participant T as Telegram
    M->>A: iniziaInvio: esito "in_corso"
    M->>T: sendMessage
    alt riuscito
        T-->>M: id del messaggio
        M->>A: confermaInvio: atto "inviato"
    else non riuscito
        M->>A: fallisciInvio: esito "errore"
    end
```

Un atto "inviato" non viene più preso in considerazione. Resta un solo caso possibile di doppione: il PC si spegne nell'istante tra la pubblicazione e la conferma. Telegram non offre un modo per chiedere se un messaggio era già partito, quindi al riavvio si reinvia.

Una sintesi già pronta non viene mai rifatta: se manca solo l'invio, si riparte da lì.

## Se Telegram rifiuta un messaggio

Un rifiuto riguarda il contenuto: ripeterlo all'infinito non servirebbe. Si fanno al massimo 3 tentativi (`TENTATIVI_INVIO` in [`Archivio.h`](../src/Archivio.h)), uno per avvio:

| Tentativo | Che cosa parte |
|---|---|
| 1 e 2 | Il messaggio normale |
| 3 | Solo titolo e link, senza sintesi (`Motore::componi`) |
| Rifiutato anche il terzo | LeggiBot rinuncia: l'atto resta in errore, non viene più inviato e **non tiene più ferma la data** |

Gli atti abbandonati sono elencati da `--stato` e contati nella finestra come "rifiutate da Telegram". Il riassunto resta leggibile, e chi vuole può pubblicarli a mano. Un guasto di rete o un errore di configurazione non conta come rifiuto.

Se viene rifiutato un riepilogo non si sa quale atto sia la causa. `Motore::inviaRiepilogo` invia allora i suoi atti uno per uno, e il rifiuto conta solo per quello che lo riceve di nuovo.

## In prova

`PubblicatoreSchermo` stampa il testo visibile tra due righe di trattini. `prova()` vale vero, quindi il motore non annota l'invio e non avanza la data. I riassunti restano invece salvati, e un invio reale successivo li riusa.
