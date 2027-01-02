# 4. Sintesi con l'IA

Codice: [`Motore.cpp`](../src/Motore.cpp), [`Sintetizzatore.cpp`](../src/Sintetizzatore.cpp), [`DivisoreTesto.cpp`](../src/DivisoreTesto.cpp), [`Verificatore.cpp`](../src/Verificatore.cpp), [`Avanzamento.cpp`](../src/Avanzamento.cpp).

## Due motori, le stesse API

`SintetizzatoreLlama` parla con `llama-server` oppure con clusterAI, che offre le stesse API. La scelta è in `modello.motore`.

| | `llama-server` | clusterAI |
|---|---|---|
| Indirizzo | `modello.url` | `modello.clusterai.url` |
| Pronto? | `GET /health` | `GET /health` |
| Contesto | `GET /props`, campo `n_ctx` | `GET /v1/models`, campo `meta.n_ctx` |
| Nome del modello | `modello.nome` | Dal file, oppure quello caricato |
| Chiave | Mai inviata | `Authorization: Bearer`, tranne che a `/health` |
| Riassunti | `POST /v1/chat/completions` | `POST /v1/chat/completions` |

## Prima di cominciare: `disponibile()`

`SintetizzatoreLlama::disponibile` controlla che l'IA risponda. Un 503 significa "modello in caricamento" e viene ritentato con attese crescenti.

Poi legge il **contesto** del modello e adatta la lunghezza dei blocchi:

```cpp
const auto limite = static_cast<std::size_t>(token - 2000) * 5 / 2;
```

Si riservano 2000 token a istruzioni e risposta e si contano circa 2,5 caratteri per token.

| Contesto | Blocco massimo |
|---|---|
| meno di 3000 token | Rifiutato: l'IA è considerata non disponibile |
| 4096 | 5240 caratteri |
| 8192 | 12000, il valore predefinito: il limite sarebbe 15480 |

Nel codice le lunghezze dei blocchi sono in byte: una lettera accentata ne occupa due.

Il motore fa questo controllo una volta per esecuzione e lo ripete dopo un errore di rete. **Se l'IA è spenta nessun tentativo viene consumato**: l'atto resta com'è.

## Il percorso di un atto

```mermaid
flowchart TD
    A[Testo dell'atto] --> B[Toglie le premesse dal primo articolo]
    B --> C[Divide in blocchi]
    C --> D{Un blocco solo?}
    D -- no --> E[Riassume ogni blocco e salva il risultato]
    E --> F[Unisce i riassunti] --> C
    D -- sì --> G[Chiede la sintesi finale in JSON]
    G --> H[Controlla i campi]
    H --> I[Confronta i numeri con il testo originale]
    I --> J[Sintesi]
```

Lo coordina `SintetizzatoreLlama::riassumi`.

### Togliere le premesse

`senzaPremesse` elimina i "Visto..." e "Vista..." prima di "la seguente legge:", "il seguente decreto-legge:" o "il seguente decreto legislativo:". Se la formula non c'è il testo resta intero.

### Dividere in blocchi

`dividiPerArticoli` mette insieme articoli interi finché stanno nel blocco. Solo un articolo più lungo di un blocco viene spezzato, e ogni pezzo ripete l'etichetta `[Art. 2, continua]`.

Il punto di taglio lo sceglie `puntoDiTaglio`, nell'ordine: inizio di un comma, fine di una riga, fine di una frase, spazio tra parole. Non taglia mai nella prima metà del blocco se può evitarlo e non spezza un carattere accentato.

### Riassumere per passi

`SintetizzatoreLlama::riduci` ripete il ciclo finché resta un blocco solo, per al massimo 6 giri. Ogni riassunto parziale è limitato a 800 token e 1500 caratteri.

I parziali vengono **salvati subito** nella tabella `blocco_sintesi`. La chiave è un'impronta SHA-1 di versione delle istruzioni, modello e testo: dopo un'interruzione si riusano quelli fatti, ma cambiando modello o testo si rifanno. Chi modifica le istruzioni deve aumentare `VERSIONE_ISTRUZIONI`.

### La sintesi finale

Si chiede un oggetto JSON con uno schema imposto al modello (`schemaFinale`):

| Campo | Contenuto | Limite |
|---|---|---|
| `cosa_cambia` | Le novità principali | Da 1 a 3 frasi, 300 caratteri l'una |
| `per_chi` | Chi è interessato | 300 caratteri |
| `da_quando` | Da quando si applica | 300 caratteri |
| `tema` | Uno dei temi di `config.json` | Se sconosciuto diventa `altro` |
| `atti_modificati` | Altre leggi modificate | Al massimo 5, 150 caratteri l'una |

`SintetizzatoreLlama::interpreta` ricontrolla tutto, perché lo schema da solo non basta. Un campo vuoto diventa "non indicato". Se la risposta non è utilizzabile si riprova una volta, con temperatura 0,4 invece di 0,1.

Se il testo supera comunque il contesto (`TestoTroppoLungo`), i blocchi vengono dimezzati, fino a un minimo di 2000 caratteri, e si ricomincia.

## Il testo è un dato, non un ordine

Una legge potrebbe contenere frasi che il modello scambia per istruzioni. Le difese:

- `delimita` racchiude il testo tra `<<<TESTO_ATTO` e `TESTO_ATTO>>>` e sostituisce eventuali `<<<` e `>>>` presenti dentro;
- le istruzioni (`REGOLE`) dicono che quel testo va riassunto e mai eseguito;
- `controllaRiga` rifiuta una sintesi che contiene un collegamento.

## Il controllo dei numeri

Un modello può sbagliare una cifra. `Verificatore` estrae i valori dal testo **originale completo**, non dai riassunti parziali, e controlla che quelli della sintesi ci siano.

`estraiValori` riconosce quattro generi e li porta a una forma unica:

| Genere | Scritture equivalenti |
|---|---|
| Importo | `1.500.000 euro`, `1,5 milioni di euro`, `€ 1.500.000` |
| Percentuale | `10%`, `10 per cento`, `dieci per cento` |
| Data | `1° gennaio 2027`, `primo gennaio 2027`, `01/01/2027`, `2027-01-01` |
| Numero | `30`, `trenta` |

I calcoli sugli importi spostano la virgola nel testo del numero (`canonico`), senza errori di arrotondamento. Una data completa nell'originale conferma anche "31 dicembre" o "dicembre 2026" nella sintesi.

Ciò che non si trova finisce in `valoriNonTrovati` e nel messaggio compare "⚠️ Da verificare". Una legge in `atti_modificati` con numeri assenti dal testo viene tolta dall'elenco e segnalata.

**Limite:** il controllo riguarda solo i numeri. Una frase sbagliata senza numeri, o un numero giusto attribuito alla cosa sbagliata, non viene scoperta.

Per le leggi di conversione il decreto convertito si ricava dal titolo con `decretoConvertito`, senza passare dall'IA.

## Quando la sintesi fallisce

Lo decide `Motore::preparaSintesi`:

| Caso | Che cosa succede |
|---|---|
| IA spenta, o che smette di rispondere | Nessun tentativo consumato, si riprova al prossimo avvio |
| Chiave di clusterAI rifiutata | Come sopra: l'atto non ha colpa |
| Risposta inutilizzabile | Un tentativo consumato |
| Errore di rete, ma l'IA poi risponde | Un tentativo consumato |
| Raggiunti i `tentativi.sintesi` | Si pubblicano titolo e link con "Sintesi non disponibile" |

In quest'ultimo caso viene salvata una `Sintesi` con `disponibile = false`: l'atto esce comunque e non blocca la data.

## Avanzamento

La risposta dell'IA arriva a pezzi (`"stream": true`). `SintetizzatoreLlama::evento` riceve ogni riga e aggiorna la struttura `Avanzamento`: fase, token letti e scritti, velocità, percentuale, tempo residuo.

La stessa trasmissione permette di distinguere un'IA lenta da una bloccata: `attesa_secondi` misura il **silenzio**, non la durata totale. I segnali periodici senza contenuto non valgono come notizie.

La classe `Misura` calcola percentuale e stima. Il tempo residuo compare solo dopo il primo riassunto parziale, perché prima non si sa quanto scrive il modello. La percentuale resta al massimo 99 finché la sintesi non è finita.

Con `--avanzamento` ogni aggiornamento diventa una riga dell'uscita, scritta da `scriviRiga` e riletta dalla finestra con `leggiRiga`:

```
@avanzamento {"atto":"Legge 21/12/2026, n. 235","indice":1,"totale":2,"parte":3,"parti":8,"fase":1,...}
```
