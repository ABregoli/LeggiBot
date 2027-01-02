# Documentazione di LeggiBot

Questa cartella spiega **come funziona il programma dall'interno**, con riferimenti al codice. Per installarlo e usarlo parti invece dal [README principale](../README.md).

Descrive il codice del commit `df330a1` (2 gennaio 2027).

## Che cosa fa, in breve

LeggiBot chiede a Normattiva le leggi, i decreti-legge e i decreti legislativi appena pubblicati, li fa riassumere da un'IA che gira sul PC, controlla che i numeri del riassunto esistano davvero nel testo e pubblica il risultato su un canale Telegram. Ogni passaggio è annotato in un database SQLite: se il PC si spegne, al riavvio si riparte da dove si era arrivati.

```mermaid
flowchart LR
    N[Normattiva] --> R[Raccolta]
    G[Gazzetta Ufficiale] -. "riserva per il testo" .-> R
    R --> D[(Database SQLite)]
    D --> S[Sintesi con l'IA]
    S --> V[Controllo dei numeri]
    V --> D
    D --> T[Telegram]
    G -- "sommari di tutte le serie" --> D
```

## Da dove cominciare

| Documento | Risponde a |
|---|---|
| [1. Architettura](01-architettura.md) | Da quali pezzi è fatto il programma e come si parlano |
| [2. Avvio e configurazione](02-avvio-e-configurazione.md) | Che cosa succede quando parte, opzioni, `config.json`, token |
| [3. Raccolta delle leggi](03-raccolta-delle-leggi.md) | Come si scaricano gli atti e che cosa succede se Normattiva è lenta |
| [4. Sintesi con l'IA](04-sintesi-con-ia.md) | Come si divide il testo, che cosa si chiede al modello, come si controllano i numeri |
| [5. Messaggi e Telegram](05-messaggi-e-telegram.md) | Come nasce un messaggio, quando parte un riepilogo, come si evitano i doppioni |
| [6. Sommari della Gazzetta](06-sommari-della-gazzetta.md) | Lettura dei feed, riconoscimento della regione, invio |
| [7. Database](07-database.md) | Tabelle, stati di un atto, aggiornamenti di versione |
| [8. Interfaccia grafica](08-interfaccia-grafica.md) | La finestra, i suoi thread, l'avvio di `llama-server` |
| [9. Rete, errori e sicurezza](09-rete-errori-e-sicurezza.md) | Tentativi, tipi di errore, certificati, protezione di token e chiave |
| [10. Compilazione e test](10-compilazione-e-test.md) | CMake, librerie, che cosa provano i test, come estendere il programma |
| [11. Mappa del codice](11-mappa-del-codice.md) | Ogni funzione con file, riga e pagina in cui è spiegata |

Per seguire il percorso di una legge dall'inizio alla fine leggi nell'ordine 3, 4 e 5.

## Parole usate

| Parola | Significato |
|---|---|
| **Atto** | Una legge, un decreto-legge o un decreto legislativo. Nel codice è la struttura `Atto` |
| **Codice redazionale** | L'identificativo unico di un atto, per esempio `26G00253` |
| **Parte** | Un articolo o un allegato di un atto |
| **Blocco** | Un pezzo di testo abbastanza corto da entrare in una richiesta all'IA |
| **Sintesi** | Il riassunto finale, con i suoi campi fissi |
| **Esportazione** | Il file ZIP con i testi che Normattiva prepara su richiesta |
| **Gettone** | Il codice con cui si ritira un'esportazione |
| **Riserva** | Il sito della Gazzetta Ufficiale, usato quando Normattiva non dà il testo |
| **Sommario** | L'elenco degli atti di un numero della Gazzetta, senza i testi |
| **Motore dell'IA** | Il programma che risponde alle richieste: `llama-server` oppure clusterAI |

## Come sono scritti i riferimenti

Il testo cita **nomi di funzioni**, per esempio `Motore::raccogli`, con il collegamento al file. I numeri di riga cambiano a ogni modifica, perciò stanno solo nella [mappa del codice](11-mappa-del-codice.md), legati al commit descritto.
