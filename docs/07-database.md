# 7. Database

Codice: [`Archivio.cpp`](../src/Archivio.cpp). È **l'unico** file che parla con SQLite. Il database predefinito è `dati/leggibot.db`.

## Le tabelle

```mermaid
erDiagram
    atto ||--o{ parte_atto : contiene
    atto ||--o{ blocco_sintesi : "riassunti parziali"
    atto ||--o| sintesi : ha
    atto ||--o{ invio_atto : ""
    invio ||--o{ invio_atto : ""
    voce_gazzetta ||--o{ regione_gazzetta : ha
    voce_gazzetta ||--o| coda_gazzetta : "stato di invio"
```

### Leggi

| Tabella | Contenuto | Chiave |
|---|---|---|
| `atto` | Dati dell'atto, stato, errori, fonte | `codice`; anche `urn` è unico |
| `parte_atto` | Articoli e allegati con il testo | `id`; coppia `codice_atto`, `ordine` unica |
| `blocco_sintesi` | Riassunti parziali, cancellati a sintesi finita | `codice_atto`, `impronta` |
| `sintesi` | Il riassunto finale. Gli elenchi sono in JSON | `codice_atto` |
| `invio` | Un messaggio: genere, canale, esito, id di Telegram | `id` |
| `invio_atto` | Quali atti contiene ogni messaggio | `id_invio`, `codice_atto` |

### Gazzetta

| Tabella | Contenuto | Chiave |
|---|---|---|
| `voce_gazzetta` | Un atto di un sommario | `serie`, `codice` |
| `regione_gazzetta` | Le regioni di un atto, anche più d'una | `serie`, `codice`, `regione` |
| `numero_gazzetta` | I numeri già letti, per accorgersi di quelli saltati | `serie`, `anno`, `numero` |
| `coda_gazzetta` | `attesa`, `inviata` o `errore` | `serie`, `codice` |

### `stato_programma`

Coppie chiave e valore:

| Chiave | Valore |
|---|---|
| `ultima_data_completata` | Data `AAAA-MM-GG` |
| `esportazione_sospesa` | Gettone, primo e ultimo giorno, momento della richiesta |

## Gli stati di un atto

```mermaid
stateDiagram-v2
    [*] --> scaricato: aggiungi
    scaricato --> riassunto: salvaSintesi
    scaricato --> errore: sintesi non riuscita
    errore --> riassunto: salvaSintesi
    riassunto --> inviato: confermaInvio
    riassunto --> errore: messaggio rifiutato
    errore --> inviato: confermaInvio
    scaricato --> inviato: riepilogo
    inviato --> [*]
```

| Campo di `atto` | Uso |
|---|---|
| `stato` | `scaricato`, `riassunto`, `inviato`, `errore` |
| `fase_errore` | Dove è successo: `sintesi` o `invio` |
| `tentativi` | Fallimenti nella stessa fase; torna a zero quando la sintesi viene salvata e riparte da 1 se cambia la fase |
| `ultimo_errore` | Il motivo, mostrato nella finestra e da `--stato` |

`Archivio::inSospeso` restituisce **tutto ciò che non è inviato**, errori compresi: per questo un atto in errore viene ritentato.

L'unica eccezione sono gli atti rifiutati 3 volte da Telegram: stato `errore`, fase `invio`, almeno 3 tentativi. Non c'è uno stato apposito, li riconosce la condizione `abbandonato` e li elenca `Archivio::rifiutati`.

Se un errore è di invio, la sintesi esiste ancora. Il motore lo capisce cercando la sintesi e non dallo stato.

## Versioni

La versione è in `PRAGMA user_version`. Il costruttore di `Archivio` aggiorna il database da solo, un passo alla volta:

| Versione | Aggiunge | Funzione |
|---|---|---|
| 1 | Tabelle delle leggi | `Archivio::creaSchema` |
| 2 | Sommari della Gazzetta | `Archivio::aggiungiTabelleGazzetta` |
| 3 | Coda di invio della Gazzetta | `Archivio::aggiungiCodaGazzetta` |
| 4 | Colonna `fonte` in `atto` | `Archivio::aggiungiFonte` |

Ogni passo è una transazione e ricontrolla la versione dopo averla aperta, nel caso in cui finestra e programma si aggiornino insieme. Prima del passo 2, se ci sono già leggi, viene salvata una copia con nome che finisce in `.prima-della-gazzetta`.

Un database creato da una versione **più recente** viene rifiutato. Per questo `LeggiBot.exe` e `LeggiBotUI.exe` vanno ricompilati insieme.

## Regole di accesso

- `Comando` prepara ogni istruzione e passa i valori come parametri: un titolo non può mai diventare SQL.
- `Transazione` annulla tutto se non si arriva a `conferma()`. Un atto e le sue parti si salvano insieme o per niente.
- Le chiavi esterne sono attive. Se il database è occupato si aspettano fino a 5 secondi.
- Gli istanti (`scaricato_il`, `creata_il`...) sono in UTC; le date degli atti sono giorni di calendario.

## Accorgersi delle modifiche altrui

`Archivio::contatoreModifiche` legge 4 byte dell'intestazione del file, il *file change counter* che SQLite aumenta a ogni scrittura. La finestra lo controlla ogni 2 secondi: se cambia rilegge l'elenco. È molto più leggero che interrogare il database.

Il metodo vale con la modalità di scrittura predefinita di SQLite, che LeggiBot non cambia. Passando alla modalità WAL il contatore non si aggiornerebbe più a ogni modifica e andrebbe trovato un altro sistema.

## Casi particolari

`Archivio::aggiungi` ignora un atto se esiste già lo stesso `codice` **oppure** lo stesso `urn`. Se una fonte pubblicasse di nuovo la stessa legge con un altro codice, non verrebbe salvata una seconda volta, ma il nuovo codice resterebbe sconosciuto e il suo testo verrebbe richiesto a ogni avvio finché rientra nel periodo letto.
