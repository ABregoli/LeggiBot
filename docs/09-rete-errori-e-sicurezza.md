# 9. Rete, errori e sicurezza

## Tre tipi di errore

Sono in [`Errori.h`](../src/Errori.h) e decidono che cosa fare dopo:

| Tipo | Significato | Reazione tipica |
|---|---|---|
| `ErroreTemporaneo` | Rete assente, servizio sovraccarico, tempo scaduto | Si riprova più tardi, l'atto non ha colpa |
| `ErroreConfigurazione` | `config.json`, token o canale sbagliati | Riprovare non serve: occorre un intervento |
| `ErroreDati` | Risposta inattesa o dati non validi | Riguarda quel singolo elemento: si passa al successivo |

Chi aggiunge codice deve scegliere il tipo con attenzione. Per esempio, una chiave di clusterAI rifiutata durante un riassunto è *temporanea*, altrimenti consumerebbe i tentativi di una legge che non c'entra.

## Le richieste HTTP

[`ClientHttp.cpp`](../src/ClientHttp.cpp) contiene due livelli.

**`ClientHttpPoco::esegui`** fa una sola richiesta. Uno stato come 404 non è un'eccezione, ma un risultato. L'attesa è il silenzio massimo del server, non la durata totale; per il collegamento iniziale non supera 30 secondi. Una risposta non può superare 200 MB.

**`eseguiConTentativi`** aggiunge i nuovi tentativi:

| Situazione | Comportamento |
|---|---|
| Rete assente, 408, 429, 5xx | Riprova |
| Ogni altro stato | Lo restituisce subito |
| Attese | 2, 4, 8, 16... secondi, al massimo 60 |
| Il servizio dice quanto aspettare | Rispetta l'indicazione, fino a 300 secondi |
| Chiede di più | Rinuncia e rimanda al prossimo avvio |
| Finiti i tentativi | `ErroreTemporaneo` |

Quanti tentativi:

| Servizio | Tentativi |
|---|---|
| Normattiva, Telegram, controllo dell'IA | `tentativi.rete` (5) |
| Sito della Gazzetta | Al massimo 3 |
| Un riassunto | Al massimo 2: ognuno può durare minuti |
| `--verifica` | 1 |

## Certificati

In HTTPS il certificato è **sempre** verificato e non esiste un'opzione per spegnere il controllo. Su Windows avviene due volte: durante la connessione lo fa Schannel, subito dopo `verificaCertificato` ricontrolla nome, scadenza e catena con le regole del sistema, prima di inviare qualunque dato.

Il controllo aggiuntivo di POCO è spento perché rifiutava siti validi quando Windows non aveva ancora scaricato il certificato radice.

## Protezione di token e chiave

| Rischio | Difesa |
|---|---|
| Finire su GitHub con `config.json` | Il programma si ferma se li trova nel file, che è anche in `.gitignore` |
| Comparire nel log | `registro::oscura` li sostituisce con `***` |
| Comparire in un errore di rete | Nei messaggi va solo il nome del sito: l'indirizzo di Telegram contiene il token |
| Essere mandati al server sbagliato | I reindirizzamenti non vengono seguiti; a `llama-server` la chiave non parte mai |
| Viaggiare in chiaro | Avviso se clusterAI è su un altro PC con `http` (`viaggiaInChiaro`) |
| Comparire nella finestra | Si mostra solo se ci sono |

## Dati ricevuti da fuori

| Dato | Difesa |
|---|---|
| Testo degli atti verso l'IA | Delimitatori e istruzioni, vedi [Sintesi](04-sintesi-con-ia.md#il-testo-è-un-dato-non-un-ordine) |
| Testi nei messaggi HTML | `testo::escapeHtml` |
| Valori nel database | Sempre parametri |
| Archivi ZIP | Letti in memoria, mai estratti su disco; CRC e dimensione controllati |
| XML dei sommari | Entità esterne disattivate |
| Link da aprire | Solo `https://`, e per i sommari solo `www.gazzettaufficiale.it` |
| Gettone di Normattiva | Solo cifre esadecimali e trattini, al massimo 64 caratteri |

## Resistenza alle interruzioni

| Se il PC si spegne durante | Al riavvio |
|---|---|
| La raccolta | Si rileggono i giorni non completati |
| L'attesa di Normattiva | Si riprende l'esportazione, entro 24 ore |
| Un riassunto lungo | Si riusano i riassunti parziali salvati |
| L'invio | Si reinvia solo ciò che non risulta confermato |
| Il salvataggio di `config.json` | Resta il file precedente |

## Problemi frequenti

| Messaggio nel log | Causa | Che cosa fare |
|---|---|---|
| "Normattiva non ha ancora preparato i testi" | Il suo server è lento | Nulla: interviene la riserva, oppure si riprende al prossimo avvio |
| "richiesta bloccata dal sito" | Risposta 403 o 409 | Aspettare il prossimo avvio |
| "una parte dell'atto è solo nel PDF" | Tabelle in formato grafico | Nulla: si aspetta Normattiva |
| "llama-server non disponibile" | IA spenta | Accenderla; nessun atto va perso |
| "il contesto ... è troppo piccolo" | Meno di 3000 token | Portarlo ad almeno 8192 |
| "chat not found" | Canale sbagliato | Usare il nome del link pubblico o l'id `-100...` |
| "rifiutato 3 volte da Telegram" | Il contenuto del messaggio non è accettato | Pubblicarlo a mano, se serve; gli altri atti proseguono |
| "LeggiBot è già in esecuzione" | Un'altra copia lavora | Aspettare che finisca |
| "database creato da una versione più recente" | Uno dei due programmi è vecchio | Ricompilare entrambi |
