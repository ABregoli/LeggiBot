# 3. Raccolta delle leggi

Codice: [`Motore.cpp`](../src/Motore.cpp), [`FonteNormattiva.cpp`](../src/FonteNormattiva.cpp), [`RiservaGazzetta.cpp`](../src/RiservaGazzetta.cpp), [`ArchivioZip.cpp`](../src/ArchivioZip.cpp).

## Quali giorni si leggono

`Motore::raccogli` parte dall'**ultima data completata**, salvata nel database. Al primo avvio non c'è: viene fissata a `primo_avvio + 1` giorni fa, e salvata subito, così un primo avvio interrotto non perde giorni.

Il periodo lo calcola `periodoDaLeggere`:

```cpp
return {std::min({ultima + days(1), oggi - days(ricontrollo), oggi}), oggi};
```

Si parte quindi dal giorno dopo l'ultimo completato, ma tornando indietro di almeno `ricontrollo` giorni, perché un atto può comparire in ritardo.

**Esempio.** Oggi è il 10, l'ultima data completata è il 9 e il ricontrollo è 3: si legge dal 7 al 10. Se invece il PC è rimasto spento dal 1°, si legge dal 2 al 10.

I periodi lunghi vengono divisi in richieste da 15 giorni (`GIORNI_PER_RICHIESTA`), dal più vecchio al più recente. Se una fallisce le successive non partono: così non resta mai un buco nel mezzo.

## Che cosa fa `FonteNormattiva::scarica`

```mermaid
flowchart TD
    A[Chiede l'elenco degli atti] --> B{Elenco ottenuto?}
    B -- sì --> C[Toglie gli atti già nel database]
    B -- no --> Z[Elenco dall'ultima Gazzetta, periodo segnato come interrotto]
    Z --> C
    C --> D{Ne restano?}
    D -- no --> FINE[Fine]
    D -- "sì, elenco da Normattiva" --> E[Chiede i testi con un'esportazione]
    D -- "sì, elenco dalla Gazzetta" --> H
    E --> G{Tutti ottenuti?}
    G -- sì --> FINE
    G -- no --> H[Chiede gli altri alla riserva, uno per uno]
    H --> FINE
```

Il risultato è un `EsitoRaccolta` con tre campi:

| Campo | Contenuto |
|---|---|
| `atti` | Atti completi di testo, ordinati per data e codice |
| `mancanti` | Atti di cui si conosce l'esistenza ma non il testo |
| `interrotto` | Se presente, l'elenco stesso potrebbe essere incompleto |

### 1. L'elenco

`FonteNormattiva::elenca` chiama `POST /ricerca/avanzata`, 50 atti per pagina, e tiene solo i tre tipi ammessi da `FonteNormattiva::tipoAmmesso`. Un atto senza codice o con una data non valida è un errore: meglio fermarsi che perderlo in silenzio.

L'elenco serve a due cose: sapere se c'è qualcosa di nuovo, senza chiedere testi inutili, e verificare dopo che l'esportazione li contenga tutti.

### 2. I testi

Il testo non si chiede atto per atto. Il dettaglio singolo di Normattiva non lo fornisce finché l'atto non è in vigore, mentre una legge appena pubblicata di solito entra in vigore dopo 15 giorni. Si usa quindi l'**esportazione asincrona** nella versione originaria (`"richiestaExport": "O"`).

| Passo | Richiesta | Funzione |
|---|---|---|
| Nuova ricerca: si riceve il gettone | `POST /ricerca-asincrona/nuova-ricerca` | `FonteNormattiva::chiediEsportazione` |
| Conferma | `PUT /ricerca-asincrona/conferma-ricerca` | `FonteNormattiva::chiediEsportazione` |
| Stato, ogni 5 secondi | `GET /ricerca-asincrona/check-status/{gettone}` | `FonteNormattiva::ritira` |
| Scaricamento dello ZIP | `GET /collections/download/collection-asincrona/{gettone}` | `FonteNormattiva::ritira` |

Gli indirizzi partono da `FonteNormattiva::INDIRIZZO`. Si chiedono solo i giorni compresi tra il primo e l'ultimo atto nuovo.

Le risposte allo stato:

| Risposta | Significato |
|---|---|
| HTTP 303, oppure stato 3 | Pronta: si scarica |
| Stato 4 o 5 | Non riuscita |
| HTTP 400, 404, 410 | Gettone non più valido |
| Altri errori HTTP | Problema temporaneo: il gettone si conserva |
| Altri stati | In preparazione: si aspetta |

### 3. Un'esportazione lenta non si perde

Normattiva può impiegare più di 10 minuti. Il gettone viene salvato nel database **prima** di aspettare (`Archivio::salvaEsportazione`, chiave `esportazione_sospesa`). Se il tempo scade, all'avvio successivo `FonteNormattiva::esporta` prova a ritirare quella già richiesta invece di farne una nuova, che tornerebbe in fondo alla coda.

Vale per 24 ore e solo se i suoi giorni toccano il periodo da leggere. Il gettone si dimentica quando l'esportazione è stata ritirata, quando è fallita o quando tutti i testi sono arrivati dalla riserva.

### 4. Dal file ZIP all'atto

`leggiZip` in [`ArchivioZip.cpp`](../src/ArchivioZip.cpp) legge l'archivio in memoria partendo dall'indice in fondo, perché Normattiva non scrive le dimensioni nelle intestazioni dei singoli file. Controlla il CRC di ogni file e rifiuta archivi che superano 500 MB una volta espansi.

`FonteNormattiva::interpreta` trasforma ogni JSON in un `Atto`:

- a volte il contenuto è in Base64: se non comincia con `{` viene decodificato;
- i dati vengono da `metadati`;
- l'entrata in vigore si ricava da una nota, `Entrata in vigore del provvedimento: 29/12/2026`, con `FonteNormattiva::leggiVigore`;
- articoli e allegati si raccolgono con `raccogliParti`, che percorre gli alberi `articolato` e `annessi` fino a 30 livelli;
- senza codice, data, titolo, URN o testo l'atto viene rifiutato.

Un file illeggibile non blocca gli altri: il suo atto resta tra i mancanti.

## La riserva: il sito della Gazzetta

`main.cpp` collega la riserva con `fonte.riserva(riserva)`. Da quel momento l'attesa massima dell'esportazione scende da 600 a **180 secondi**, perché il testo si può prendere altrove.

Per ogni atto mancante `RiservaGazzetta::scaricaAtto` segue gli stessi passi di una persona sul sito:

| Passo | Pagina | Funzione |
|---|---|---|
| Scheda dell'atto | `/eli/id/{data}/{codice}/sg` | `RiservaGazzetta::leggiScheda` |
| "Atto completo" | `/atto/vediMenuHTML?...` | `RiservaGazzetta::leggiModulo` |
| Testo | `/atto/stampa/...`, inviando il modulo | `RiservaGazzetta::leggiTesto` |

Sono tre richieste per legge, distanziate di 5 secondi, con al massimo 3 tentativi ciascuna.

Controlli prima di accettare il testo:

- la pagina deve riportare lo stesso codice e la stessa data;
- il numero di parti trovate non può essere inferiore a quello annunciato dal modulo;
- se una parte è pubblicata solo **"in formato grafico"**, cioè nel PDF, l'atto viene rifiutato: un riassunto su un testo incompleto ingannerebbe. Succede per esempio con le tabelle della legge di bilancio. In quel caso si aspetta Normattiva.

L'URN costruito è identico a quello di Normattiva e il codice redazionale è lo stesso: quando l'atto arriva anche da lì non viene ripetuto. Nel messaggio resta scritto "Fonte: Gazzetta Ufficiale".

### Se Normattiva non risponde affatto

Manca anche l'elenco. `RiservaGazzetta::elencoRecente` prende allora le leggi dell'ultimo numero della Serie Generale. Ma i numeri precedenti potrebbero averne altre, quindi `interrotto` viene compilato e il periodo resta **aperto**: gli atti trovati si salvano, i giorni si rileggono la volta dopo.

## Salvataggio

Per ogni atto il motore chiama `Archivio::aggiungi`, che restituisce `false` se c'era già. Un atto mancante non ancora nel database fa segnare il suo giorno in `primoIncompleto_`.

## Quando un giorno è completato

`Motore::avanzaData` sposta in avanti l'ultima data completata, un giorno alla volta, e si ferma al primo giorno che:

- è **oggi**, perché la Gazzetta può ancora pubblicare;
- è uguale o successivo a `primoIncompleto_`, cioè la raccolta non era completa;
- contiene un atto non ancora inviato (`Archivio::giornoConSospesi`). Non contano quelli a cui si è [rinunciato](05-messaggi-e-telegram.md#se-telegram-rifiuta-un-messaggio).

La data non avanza in modalità `--prova`, né con `--solo-raccolta`, che non chiama questa funzione.

**Esempio.** Il 5 una legge dà errore, mentre quelle del 6 e del 7 vengono inviate. La data resta ferma al 4. Al prossimo avvio si rileggono i giorni dal 5: le leggi già inviate vengono riconosciute e non ripetute, quella in errore viene ritentata.
