# 8. Interfaccia grafica

Codice: cartella [`src/ui/`](../src/ui).

| File | Contenuto |
|---|---|
| `main_ui.cpp` | Avvio, icona, dimensione della finestra |
| `FinestraPrincipale` | Comandi, stato dell'IA, pagine Leggi e Registro |
| `PaginaGazzetta` | Sommari con filtri |
| `PaginaCalendario` | Leggi per entrata in vigore |
| `PaginaImpostazioni` | I campi principali di `config.json` |
| `Tema` | Colori chiari e scuri, presi da Windows |

## Perché non c'è un file `.fl`

L'interfaccia è scritta **direttamente in C++**, per scelta. Usa gli oggetti `AB_` della FLTK modificata (`AB_Nav_Bar`, `AB_Table`, `AB_Toast`), mette insieme le pagine con funzioni proprie e ridefinisce il disegno di alcuni widget. Un file FLUID non la rappresenterebbe e sarebbe solo una copia da tenere allineata. Il sorgente da modificare sono i file `.cpp` di questa cartella.

CMake compila la finestra solo se trova `FL/AB_Nav_Bar.H`. Altrimenti produce soltanto `LeggiBot.exe`.

## Tre flussi di lavoro

```mermaid
flowchart LR
    subgraph F[LeggiBotUI.exe]
        G[Thread grafico]
        C[Thread controllaIa]
        L1[Lettore di LeggiBot]
        L2[Lettore di llama-server]
        Q[(Coda)]
        C & L1 & L2 --> Q --> G
    end
    G -- avvia --> P1[LeggiBot.exe]
    G -- avvia --> P2[llama-server.exe]
    P1 -- uscita --> L1
    P2 -- uscita --> L2
    C -- "/health ogni 2 s" --> P2
```

FLTK si può usare solo dal thread principale. Gli altri thread non toccano mai i widget: consegnano una funzione a `nelThreadGrafico`, che la mette in coda e sveglia FLTK con `Fl::awake`.

[`Processo`](../src/Processo.cpp) avvia un programma e ne legge l'uscita riga per riga in un thread suo. Su Windows i programmi avviati entrano in un *job object*: se la finestra si chiude di colpo anche loro terminano, e `llama-server` non resta acceso a occupare memoria.

## Che cosa fa ogni pulsante

| Pulsante | Comando | Serve l'IA |
|---|---|:-:|
| Invia su Telegram | `LeggiBot.exe` | sì |
| Prova senza inviare | `--prova` | sì |
| Solo raccolta | `--solo-raccolta` | no |
| Verifica collegamenti | `--verifica` | no |
| Ferma | Termina il processo; riprenderà da dove era arrivato | |
| Scarica ora (Gazzetta) | `--gazzetta` | no |
| Invia Telegram (Gazzetta) | `--invia-gazzetta` | no |

`FinestraPrincipale::esegui` aggiunge sempre `--config` e `--avanzamento`. I due pulsanti di invio chiedono conferma e prima controllano canale e token con `FinestraPrincipale::puoInviare`.

### Se l'IA è spenta

`FinestraPrincipale::chiedi` non fa aspettare:

1. avvia subito una raccolta, così l'elenco si aggiorna comunque;
2. intanto accende `llama-server`;
3. ricorda il comando in `inAttesaDellIa_`;
4. lo esegue quando l'IA è pronta e la raccolta è finita (`FinestraPrincipale::statoIa`).

clusterAI non si può accendere da qui: se è spento, la finestra dice di avviarlo dal suo gestore.

## Lo stato dell'IA

`FinestraPrincipale::controllaIa` interroga `/health` ogni 2 secondi:

| Risposta | Stato mostrato |
|---|---|
| 200 | Pronta |
| 503 | In avvio: carica il modello |
| 401, oppure 403 | Errore: chiave di clusterAI mancante o rifiutata |
| Nessuna | Spenta, o ancora in avvio se l'ha accesa la finestra |

Con clusterAI si chiama anche `/v1/models`, perché `/health` risponde pure senza chiave e farebbe sembrare pronto un server che poi rifiuta.

### Avvio di `llama-server`

`llama::argomenti` in [`ServerLlama.cpp`](../src/ServerLlama.cpp) controlla che il programma sia quello giusto, che il modello esista e cominci con la firma `GGUF`, poi compone:

```
llama-server.exe -m <modello> -c <contesto> -b 512 --host 127.0.0.1 --port <porta>
```

L'indirizzo è sempre `127.0.0.1`: il server non è raggiungibile dalla rete. `llama::spiega` traduce gli errori più comuni in un consiglio, per esempio "la memoria non basta" o "la porta è già occupata".

## L'elenco si aggiorna da solo

| Quando | Funzione |
|---|---|
| Un secondo dopo l'apertura e poi ogni 4 ore: raccolta automatica | `FinestraPrincipale::raccoltaAutomatica` |
| Ogni 2 secondi, se il database è cambiato | `FinestraPrincipale::controllaDatabase` |
| A ogni legge nuova o riassunta | `FinestraPrincipale::esegui`, leggendo l'uscita |

La raccolta automatica usa `--solo-raccolta`: non riassume e non invia nulla. Il secondo controllo fa comparire anche il lavoro di un LeggiBot avviato dal prompt o dall'attività pianificata. L'elenco mostra al massimo 500 leggi.

La finestra riconosce alcune righe del log, come `] Riassumo ` e `] Fine: `. Chi cambia quei testi in `Motore.cpp` o `main.cpp` deve aggiornare anche `FinestraPrincipale::esegui`.

## Le pagine

**Leggi.** Tabella, riassunto e comandi. Durante il lavoro compare la scheda di avanzamento, scritta da `FinestraPrincipale::scriviAvanzamento`. Il riassunto è lo stesso testo inviato a Telegram: viene da `messaggi::singolo`.

**Gazzetta.** Due righe di caselle: le serie da leggere e quelle da inviare. Spuntando l'invio si attiva anche la lettura (`PaginaGazzetta::salvaScelte`), e la scelta si salva subito. I filtri per serie, tipo e regione interrogano il database, fino a 5000 atti.

**Calendario.** `calendario::ordina` mette prima le leggi in arrivo, poi quelle già in vigore, infine quelle senza data. `calendario::decorrenzeParticolari` cerca nel testo frasi come "le disposizioni ... si applicano a decorrere dal" e le riporta così come sono, senza interpretarle. Codice in [`Calendario.cpp`](../src/Calendario.cpp).

**Registro.** Tutta l'uscita di LeggiBot e di `llama-server`, quest'ultima con davanti `[IA]`. Oltre 400.000 byte si tolgono le righe più vecchie.

**Impostazioni.** Mostra le schede del motore scelto. Di token e chiave dice solo se ci sono, mai il valore. Se `config.json` non è valido non lo sovrascrive: va corretto a mano.

## Chiusura

Chiudendo la finestra si fermano LeggiBot, se è al lavoro, e il `llama-server` avviato da lì. Con un lavoro in corso viene chiesta conferma. Esc non chiude, per non spegnere l'IA per sbaglio.
