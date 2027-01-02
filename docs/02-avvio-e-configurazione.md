# 2. Avvio e configurazione

## Che cosa succede all'avvio

Il punto d'ingresso è `wmain` in [`main.cpp`](../src/main.cpp). Imposta la console in UTF-8, ricava la cartella dell'eseguibile (l'Utilità di pianificazione può avviare il programma da `System32`) e chiama `proteggi`, che a sua volta chiama `esegui` e trasforma gli errori in codici di uscita.

`esegui` procede in quest'ordine:

1. `leggiOpzioni` interpreta gli argomenti. Un'opzione sconosciuta è un errore di configurazione.
2. `--aiuto` stampa il testo e finisce qui.
3. `leggiConfigurazione` legge `config.json`, cercato accanto all'eseguibile se non c'è `--config`.
4. `--hashtag` stampa l'elenco degli hashtag e finisce qui.
5. `leggiToken` e `leggiChiaveIa` leggono i segreti, che vengono subito passati a `registro::nascondi`.
6. `IstanzaUnica` prova a bloccare il file `<database>.lock`. Se un altro LeggiBot è al lavoro stampa "LeggiBot è già in esecuzione: esco." e termina con codice 0.
7. `registro::avvia` apre il log.
8. `--verifica` e `--stato` fanno il loro controllo e finiscono.
9. `Archivio::annullaCodaGazzetta` toglie dalla coda gli atti delle serie non più scelte.
10. `--gazzetta` legge i sommari e finisce.
11. Se si deve inviare davvero, si controllano token e canale.
12. Si costruiscono fonte, riserva, sintetizzatore e pubblicatore, poi parte il `Motore`.
13. Dopo le leggi si leggono i sommari della Gazzetta e, se previsto, si inviano.

Il controllo del token arriva **prima** della raccolta: un token mancante si scopre subito, non dopo mezz'ora di riassunti.

## Opzioni

| Opzione | Raccoglie | Riassume | Invia | Nota |
|---|:-:|:-:|:-:|---|
| (nessuna) | sì | sì | sì | |
| `--prova` | sì | sì | no | I messaggi vanno a schermo. Atti e riassunti vengono comunque salvati nel database |
| `--solo-raccolta` | sì | no | no | Legge anche i sommari della Gazzetta scelti |
| `--gazzetta` | no | no | no | Solo sommari. Serve almeno una serie in `gazzetta.serie` |
| `--invia-gazzetta` | no | no | sì | Solo sommari. Serve almeno una serie in `gazzetta.telegram` |
| `--hashtag` | no | no | no | Non usa né rete né database |
| `--stato` | no | no | no | Chiama `mostraStato` |
| `--verifica` | no | no | no | Chiama `verifica` |
| `--config FILE` | | | | Altro file di configurazione |
| `--avanzamento` | | | | Usata dalla finestra: aggiunge le righe descritte in [Sintesi](04-sintesi-con-ia.md#avanzamento) |
| `--aiuto`, `--help`, `-h` | | | | Testo di aiuto |

`--stato` e `--verifica` richiedono anche loro il blocco: mentre LeggiBot lavora rispondono che è già in esecuzione.

`--prova --invia-gazzetta` è una combinazione valida: mostra a schermo i messaggi della Gazzetta.

### Che cosa controlla `--verifica`

Ogni controllo fa un solo tentativo. Uno fallito non impedisce i successivi.

| Controllo | Come |
|---|---|
| Normattiva | `GET /tipologiche/estensioni`, attesa risposta 200 |
| Gazzetta Ufficiale | Legge il sommario della Serie Generale |
| IA | `SintetizzatoreLlama::disponibile` |
| Telegram | `PubblicatoreTelegram::verifica`: il bot esiste, vede il canale ed è amministratore con il permesso di pubblicare |

## Codici di uscita

| Codice | Nome nel codice | Significato |
|---|---|---|
| 0 | `OK` | Tutto bene, oppure un altro LeggiBot era già al lavoro |
| 1 | `PROBLEMI` | Qualcosa non è riuscito e verrà ritentato |
| 2 | `CONFIGURAZIONE` | Serve un intervento: `config.json`, token o canale |

## `config.json`

Lo legge `leggiConfigurazione` in [`Configurazione.cpp`](../src/Configurazione.cpp) e diventa la struttura `Configurazione`. Ogni campo mancante prende il valore predefinito. I numeri fuori dai limiti fermano il programma con un messaggio che dice quali sono.

| Campo | Campo nel codice | Predefinito | Limiti |
|---|---|---|---|
| `canale` | `canale` | | |
| `temi` | `temi` | fisco, casa, lavoro, pensioni, famiglia, salute, altro | |
| `modello.motore` | `usaCluster` | `locale` | `locale` o `clusterai` |
| `modello.url` | `urlModello` | `http://127.0.0.1:8080` | |
| `modello.nome` | `modello` | `locale` | |
| `modello.clusterai.url` | `urlCluster` | `http://127.0.0.1:8080` | http o https, senza credenziali |
| `modello.clusterai.nome` | `modelloCluster` | vuoto: quello caricato | |
| `modello.caratteri_per_blocco` | `caratteriPerBlocco` | 12000 | 2000-200000 |
| `modello.attesa_secondi` | `attesaModelloSecondi` | 900 | 30-7200 |
| `modello.server` | `programmaServer` | | Solo per la finestra |
| `modello.file` | `fileModello` | | Solo per la finestra |
| `modello.contesto` | `contestoServer` | 8192 | 4096-1048576, solo per la finestra |
| `gazzetta.serie` | `serieGazzetta` | nessuna | `SG`, `S1`-`S5`, `P2` |
| `gazzetta.telegram` | `gazzettaSuTelegram` | nessuna | Conta solo ciò che è anche in `serie` |
| `giorni.primo_avvio` | `giorniPrimoAvvio` | 7 | 1-365 |
| `giorni.ricontrollo` | `giorniRicontrollo` | 3 | 0-60 |
| `soglia_riepilogo` | `sogliaRiepilogo` | 10 | 1-1000 |
| `tentativi.rete` | `tentativiRete` | 5 | 1-10 |
| `tentativi.sintesi` | `tentativiSintesi` | 5 | 1-50 |
| `percorsi.database` | `database` | `dati/leggibot.db` | |
| `percorsi.log` | `log` | `log/leggibot.log` | |

Particolarità:

- I percorsi relativi partono dalla **cartella di `config.json`**, non da quella corrente.
- Il tema `altro` viene sempre aggiunto: è quello di riserva.
- Un BOM all'inizio del file, come quello che può aggiungere il Blocco note, viene ignorato.
- `indirizzoCanale` accetta anche `t.me/nome`, l'indirizzo di Telegram Web o il link a un messaggio di un canale privato, e li porta alla forma `@nome` o `-100...`. Un link d'invito non basta, perché non contiene l'id.
- Se il file contiene `token`, oppure una chiave dentro `clusterai`, il programma **si ferma** e chiede di toglierli.

L'attesa dell'esportazione di Normattiva (`attesaEsportazioneSecondi`, 600) non si può cambiare dal file. Con la riserva attiva scende comunque a 180 secondi.

### Scrittura del file

Solo la finestra scrive `config.json`, con `salvaImpostazioni` e `salvaSerieGazzetta`. Entrambe rileggono il file, cambiano solo i propri campi e conservano gli altri nello stesso ordine. Si scrive prima un file `.tmp` e poi lo si rinomina: un'interruzione non lascia un file a metà.

## Token e chiave

Li gestisce [`Token.cpp`](../src/Token.cpp).

| Variabile d'ambiente | Serve per |
|---|---|
| `LEGGIBOT_TOKEN` | Il bot di Telegram |
| `LEGGIBOT_CHIAVE_IA` | clusterAI, solo se la chiede |

Su Windows la ricerca avviene in tre posti: ambiente del processo, variabili dell'utente nel registro di sistema, variabili del computer. Così una variabile appena creata viene trovata anche se il programma è partito da una finestra aperta prima.

`scegliToken` preferisce il primo valore con la forma giusta, controllata da `tokenValido`: cifre, due punti, almeno 20 tra lettere, cifre, `_` e `-`. Spazi e virgolette attorno vengono tolti.

## Una sola esecuzione alla volta

[`IstanzaUnica`](../src/IstanzaUnica.cpp) apre il file di blocco senza condividerlo. Windows lo libera da solo alla fine del processo, anche dopo un arresto improvviso: non servono pulizie a mano.

## Log

[`Registro.cpp`](../src/Registro.cpp) scrive sia sul file sia sulla console, nel formato `2027-01-02 10:15:30 [Information] messaggio` con l'ora locale. Oltre 5 MB il file viene archiviato con un numero; se ne conservano 5.

Ogni messaggio passa da `registro::oscura`, che sostituisce token e chiave con `***`.

## Esecuzione automatica

[`installa-attivita.ps1`](../scripts/installa-attivita.ps1) crea l'attività "LeggiBot": 2 minuti dopo l'accesso e poi ogni 4 ore. Se un'esecuzione è ancora in corso quella nuova viene ignorata, e quelle saltate a PC spento partono appena possibile. L'attività non accende l'IA.
