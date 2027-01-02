# LeggiBot

Raccoglie le nuove leggi italiane, le riassume con un'IA che gira sul tuo PC e le pubblica su un canale Telegram.
Il programma parte, lavora e si chiude. Se il PC è rimasto spento, al riavvio recupera gli arretrati.

- **Fonte:** API Open Data di [Normattiva](https://dati.normattiva.it), licenza CC BY 4.0. Di riserva il sito della [Gazzetta Ufficiale](https://www.gazzettaufficiale.it)
- **Atti:** leggi, decreti-legge e decreti legislativi
- **Sistema:** Windows 10 o 11 a 64 bit

> Le sintesi sono automatiche e senza valore legale. L'unico testo ufficiale è quello della Gazzetta Ufficiale.

Come funziona il programma dall'interno, con riferimenti al codice: [docs/](docs/README.md).

## Installazione

1. In GitHub apri **Actions**, scegli l'ultima esecuzione riuscita di "Windows" e scarica `LeggiBot-windows-x64`.
2. Estrai tutto in una cartella tua, per esempio `C:\LeggiBot`.
3. Copia `config.esempio.json` come `config.json`.

### 1. Telegram

1. In Telegram scrivi a **@BotFather**, usa `/newbot` e conserva il token.
2. Crea il canale e aggiungi il bot come **amministratore** con il permesso di pubblicare.
3. In `config.json` scrivi il nome del **link pubblico** del canale, non il titolo: per `t.me/mio_canale` è `"canale": "@mio_canale"`. Un canale privato non ha un link pubblico: usa l'id numerico tra virgolette, per esempio `"-1001234567890"`. Lo trovi in fondo all'indirizzo aprendo il canale su `web.telegram.org/a/`.
4. Salva il token in una variabile d'ambiente: menu Start, "Modifica le variabili di ambiente per l'account", **Nuova**, nome `LEGGIBOT_TOKEN`, valore il token. Non serve riavviare: il programma la cerca anche tra le variabili salvate.

Il token non va mai in `config.json`: se lo trova lì, il programma si ferma.

### 2. IA locale

1. Scarica llama.cpp per Windows dalle [versioni ufficiali](https://github.com/ggml-org/llama.cpp/releases).
2. Scarica un modello in formato GGUF, di tipo "instruct" e capace in italiano. Più è grande, migliori sono le sintesi e più memoria serve.
3. Avvia il server:

```
llama-server.exe -m C:\modelli\modello.gguf -c 16384 --host 127.0.0.1 --port 8080
```

Il contesto (`-c`) dovrebbe essere almeno 8192. Se il modello ne ha meno, LeggiBot usa blocchi di testo più piccoli.

### In alternativa: clusterAI

LeggiBot può usare le API di clusterAI al posto di `llama-server`.

1. Nel gestore di clusterAI avvia il server, con un contesto di almeno 8192 token. Con meno i testi vengono divisi in parti più piccole; sotto i 3000 LeggiBot si ferma.
2. Nelle **Impostazioni** di LeggiBot scegli **clusterAI** come motore e scrivi il suo indirizzo. In `config.json` è `"motore": "clusterai"`.
3. Se in clusterAI l'API è aperta alla rete, serve la chiave anche dallo stesso PC: copia la chiave dal suo gestore e salvala nella variabile d'ambiente `LEGGIBOT_CHIAVE_IA`, come per il token. Non va mai in `config.json`.

- clusterAI si accende e si spegne dal suo gestore, non da LeggiBot.
- clusterAI e il `llama-server` di LeggiBot usano entrambi la porta 8080: tieni acceso solo uno dei due, oppure cambia la porta di clusterAI.
- Verso un altro computer il collegamento `http` non è cifrato: usalo solo in una rete fidata. LeggiBot lo ricorda nel registro.

### 3. Controllo

```
LeggiBot.exe --verifica
LeggiBot.exe --prova
```

Il primo comando controlla Normattiva, Gazzetta Ufficiale, IA e Telegram, compreso se il bot può pubblicare sul canale. Il secondo fa tutto, ma stampa i messaggi a schermo senza inviarli.

## Interfaccia grafica

`LeggiBotUI.exe` fa le stesse cose da una finestra. Va tenuto nella stessa cartella di `LeggiBot.exe`, con cui condivide `config.json` e database.

Ha l'aspetto di Windows 11 e segue il tema chiaro o scuro scelto in Windows. A sinistra ci sono cinque pagine: **Leggi** (elenco, riassunto e comandi), **Gazzetta**, **Calendario**, **Registro** e **Impostazioni**. Gli avvisi compaiono in basso a destra.

- **Impostazioni:** canale, motore dell'IA (`llama-server` con modello e contesto, oppure clusterAI con il suo indirizzo) e attesa. Token e chiave restano nelle variabili d'ambiente.
- **Avvia IA / Ferma IA:** accende e spegne `llama-server`. Se non parte, il motivo compare in alto e nel registro. Chiudendo la finestra si spegne anche l'IA avviata da lì.
- **Prova senza inviare** e **Invia su Telegram:** se l'IA è spenta scaricano subito le leggi, intanto la accendono e continuano quando è pronta. L'invio chiede sempre conferma.
- **Elenco sempre aggiornato:** all'apertura e poi ogni 4 ore la finestra scarica da sola le leggi nuove, senza riassumerle né inviarle. L'elenco segue anche il lavoro di `LeggiBot.exe` avviato dal prompt o dall'Utilità di pianificazione.
- **Avanzamento:** durante la raccolta si vede il tempo trascorso; se il server non dice quanto ha letto, al posto della percentuale c'è un trattino. Mentre l'IA riassume si vedono legge e parte in corso, percentuale di testo letto, token letti e scritti, velocità e tempo. Il tempo rimanente è una stima e compare dopo il primo riassunto parziale.
- **Gazzetta:** i sommari della Gazzetta Ufficiale, con ricerca e filtri per serie, tipo e regione. Vedi [Gazzetta Ufficiale](#gazzetta-ufficiale).
- **Calendario:** le leggi in ordine di entrata in vigore. Prima quelle in arrivo, poi quelle già in vigore, in fondo quelle senza data. La data è quella generale fornita da Normattiva. Se il testo dà ad alcune disposizioni una decorrenza propria, la frase viene riportata com'è.
- **Ferma:** interrompe il lavoro, che poi riprende da dove è arrivato.

Per averla sul desktop: tasto destro su `LeggiBotUI.exe`, **Mostra altre opzioni**, **Invia a**, **Desktop (crea collegamento)**.

Per compilarla serve la FLTK modificata con gli oggetti `AB_` (`AB_Nav_Bar`, `AB_Table`, `AB_Toast`). Con la FLTK standard, o senza, si compila solo il programma a riga di comando.

L'attività pianificata continua a usare `LeggiBot.exe` e non accende l'IA: per i riassunti automatici `llama-server` deve essere già attivo.

## Gazzetta Ufficiale

La pagina **Gazzetta** mostra tutti gli atti, non solo le leggi: Serie Generale, Corte Costituzionale, Unione Europea, Regioni, Concorsi, Contratti Pubblici e Foglio delle inserzioni. Si spuntano le serie da leggere e si preme **Scarica ora**. Da quel momento vengono lette anche a ogni esecuzione normale. All'inizio non ne è scelta nessuna.

- **Fonte:** i [feed RSS ufficiali](https://www.gazzettaufficiale.it) della Gazzetta, una richiesta per serie. Il testo è gratuito e non autentico. Ogni feed contiene solo l'ultimo numero: quelli usciti a PC spento non si recuperano e vengono segnalati nel registro.
- **Nessun riassunto:** il feed dà titolo, oggetto e link, non il testo.
- **Su Telegram:** nella seconda riga si scelgono le serie da inviare sul canale. All'inizio non ne è scelta nessuna. Partono l'ultimo numero, anche se era già stato scaricato, e poi gli atti nuovi: a ogni esecuzione normale o con **Invia Telegram**. I numeri più vecchi non partono e nessun atto parte due volte. Se un numero ha più atti di `soglia_riepilogo`, vengono raggruppati in pochi messaggi, in ordine di regione. Leggi, decreti-legge e decreti legislativi non si ripetono: arrivano già da Normattiva, con il riassunto.
- **Dati personali:** nei messaggi del Foglio delle inserzioni si omettono l'oggetto e il nome delle eredità, che riguardano persone private. Ci sono ente, tipo e link. Le altre serie riportano l'oggetto com'è pubblicato.
- **Regione:** è un dato della Gazzetta quando l'atto è di una regione. Con un asterisco è dedotta, dal comune nel nome dell'ente (elenco [comuni-json](https://github.com/matteocontrini/comuni-json), dati ISTAT 2020) oppure perché citata nell'oggetto. Per un ente nazionale con sede a Roma l'asterisco indica quindi il Lazio. Altrimenti è "non indicata".
- **Database:** al primo avvio si aggiungono tre tabelle. Se ci sono già leggi, prima viene salvata una copia accanto, con nome che finisce in `.prima-della-gazzetta`.

## Filtrare le notizie su Telegram

I messaggi della Gazzetta cominciano con serie, tipo e regione: per esempio `#Concorsi #Concorso #Lazio`. Ogni nuovo messaggio sulle leggi comincia con gli hashtag del tema, del tipo di atto e, solo se il titolo della legge la nomina, della regione: per esempio `#fisco #DecretoLegge #Lazio`. Toccandone uno si vedono solo i messaggi di quella categoria. Nei riepiloghi manca il tema, perché gli atti non sono riassunti.

`LeggiBot.exe --hashtag` stampa l'elenco completo, da pubblicare e fissare in alto nel canale.

## Comandi

| Comando | Effetto |
|---|---|
| `LeggiBot.exe` | Raccoglie, riassume e invia |
| `--prova` | Stampa i messaggi senza inviarli |
| `--solo-raccolta` | Scarica gli atti nel database e si ferma |
| `--gazzetta` | Legge solo i sommari della Gazzetta scelti |
| `--invia-gazzetta` | Legge i sommari e invia gli atti nuovi delle serie scelte, senza IA |
| `--hashtag` | Stampa l'elenco degli hashtag da fissare nel canale |
| `--stato` | Mostra ultima data completata e atti in sospeso |
| `--verifica` | Controlla i collegamenti senza inviare nulla |
| `--config FILE` | Usa un altro file di configurazione |

Codici di uscita: `0` tutto bene, `1` qualcosa da riprovare, `2` configurazione da correggere.

## Esecuzione automatica

Dalla cartella del programma:

```
powershell -ExecutionPolicy Bypass -File installa-attivita.ps1
```

Crea l'attività "LeggiBot": parte 2 minuti dopo l'accesso e poi ogni 4 ore. Se compare "Accesso negato", ripeti da un PowerShell aperto come amministratore. Per toglierla aggiungi `-Rimuovi`.

A mano, nell'**Utilità di pianificazione**:

1. **Crea attività**, nome "LeggiBot", "Esegui solo se l'utente è connesso".
2. **Attivazione:** una nuova "All'accesso", ritardo 2 minuti. Una seconda "Una volta", ripetuta ogni 4 ore a tempo indeterminato.
3. **Azione:** avvio di `C:\LeggiBot\LeggiBot.exe`, cartella "Inizio" `C:\LeggiBot`.
4. **Impostazioni:** "Esegui l'attività appena possibile se un avvio pianificato non viene eseguito" e "Non avviare una nuova istanza".

Anche `llama-server` deve essere attivo: puoi metterne un collegamento nella cartella di avvio (`Win+R`, `shell:startup`). Se è spento, LeggiBot scarica gli atti e li riassume alla volta successiva.

## Configurazione

| Campo | Significato | Predefinito |
|---|---|---|
| `canale` | Canale Telegram | |
| `temi` | Temi tra cui scegliere; "altro" c'è sempre | 7 temi |
| `gazzetta.serie` | Serie da leggere: `SG`, `S1`, `S2`, `S3`, `S4`, `S5`, `P2` | nessuna |
| `gazzetta.telegram` | Tra quelle, le serie da inviare sul canale | nessuna |
| `modello.motore` | `locale` (llama-server) oppure `clusterai` | `locale` |
| `modello.clusterai.url` | Indirizzo di clusterAI, con o senza `/v1` | `http://127.0.0.1:8080` |
| `modello.clusterai.nome` | Nome del modello; vuoto usa quello caricato | |
| `modello.url` | Indirizzo di llama-server | `http://127.0.0.1:8080` |
| `modello.nome` | Nome del modello | `locale` |
| `modello.caratteri_per_blocco` | Lunghezza massima di ogni parte da riassumere | 12000 |
| `modello.attesa_secondi` | Silenzio massimo dell'IA prima di rinunciare: finché legge o scrive non scade | 900 |
| `giorni.primo_avvio` | Giorni da recuperare la prima volta | 7 |
| `giorni.ricontrollo` | Giorni recenti sempre riletti | 3 |
| `soglia_riepilogo` | Oltre questo numero di arretrati parte un riepilogo | 10 |
| `tentativi.rete` | Tentativi per ogni richiesta | 5 |
| `tentativi.sintesi` | Fallimenti dell'IA prima di pubblicare senza sintesi | 5 |
| `percorsi.database`, `percorsi.log` | Relativi alla cartella di `config.json` | `dati/`, `log/` |

Nei percorsi usa `/` oppure `\\`.

## Come si comporta

- **Un giorno è completato** solo quando è passato e tutti i suoi atti sono stati inviati. Un atto in errore ferma la data, non gli altri invii.
- **Nessun duplicato:** ogni atto è riconosciuto dal codice redazionale. Unica eccezione: se il PC si spegne nell'istante tra l'invio e la conferma di Telegram, quel messaggio può ripetersi.
- **Più di 10 arretrati:** parte solo il riepilogo con titoli e link, senza sintesi singole.
- **"Da verificare":** compare quando un importo, una data, una percentuale o un altro numero della sintesi non si trova nel testo originale. Non garantisce che il resto sia corretto.
- **Normattiva lenta:** i testi vengono preparati dal suo server, che a volte impiega più di 10 minuti. LeggiBot aspetta 3 minuti, poi prende il testo dal sito della Gazzetta Ufficiale: tre richieste distanziate per ogni legge. Il messaggio indica "Fonte: Gazzetta Ufficiale" e la legge non viene ripetuta quando arriva anche da Normattiva.
- **Testo solo nel PDF:** se una parte della legge è pubblicata solo in formato grafico, come le tabelle della legge di bilancio, la riserva non si usa, perché il riassunto sarebbe su un testo incompleto. LeggiBot ricorda la richiesta fatta a Normattiva e la ritira al prossimo avvio, entro 24 ore.
- **Normattiva non risponde affatto:** si leggono le leggi dell'ultimo numero della Gazzetta. Il periodo resta aperto e viene ricontrollato all'avvio successivo, così non si perdono quelle dei numeri precedenti.
- **Messaggio rifiutato da Telegram:** si riprova due volte, l'ultima con solo titolo e link. Poi LeggiBot rinuncia e va avanti. `--stato` elenca gli atti rifiutati.
- **IA spenta:** nessun atto va perso e nessun tentativo viene consumato.
- **Log:** in `log/leggibot.log`, con rotazione. Il token e la chiave dell'IA non vi compaiono mai.

## Compilazione

Servono Visual Studio 2022 con "Sviluppo di applicazioni desktop con C++" e [Git](https://git-scm.com/download/win).

**POCO, SQLite e le altre librerie non vanno installate a mano:** vcpkg ne scarica i sorgenti e li compila durante la configurazione, nelle versioni indicate in `vcpkg.json`.

1. Installa vcpkg una volta sola. Non usare `--depth 1`: serve la cronologia completa.

```
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat -disableMetrics
```

2. Apri "x64 Native Tools Command Prompt for VS 2022" nella cartella del progetto e compila:

```
set VCPKG_ROOT=C:\vcpkg
cmake --preset windows
cmake --build --preset windows
ctest --preset windows
```

La prima configurazione compila POCO e OpenSSL dai sorgenti: può durare 25 minuti o più e sembrare ferma. Le volte successive vcpkg riusa il risultato. L'eseguibile è `build\Release\LeggiBot.exe` e non richiede DLL di queste librerie.

Se qualcosa va storto con POCO, cancella la cartella `build` e ripeti: la configurazione conserva i percorsi di un tentativo precedente.

### Usare le proprie librerie

Il preset `mie-librerie` non usa vcpkg: prende POCO, SQLite, FLTK e doctest da `C:\AB_Project\ABLib`.

| Libreria | Dove la cerca | Per cambiarla |
|---|---|---|
| POCO | `poco` | `-DLEGGIBOT_POCO=...` |
| SQLite | `sqlite-master\sqlite-master` | `-DLEGGIBOT_SQLITE=...` |
| FLTK (facoltativa) | `fltk-1.4.2_VS2022_X64\fltk-1.4.2_VS2022_X64` | `-DLEGGIBOT_FLTK=...` |
| doctest | `json-develop\tests\thirdparty` | `-DLEGGIBOT_DOCTEST=...` |

POCO deve avere `NetSSL_Win`, il modulo HTTPS di Windows, che di norma è spento. Si aggiunge una volta sola:

```
cd C:\AB_Project\ABLib\poco
cmake -S . -B . -DENABLE_NETSSL_WIN=ON -DENABLE_NETSSL=OFF -DENABLE_CRYPTO=OFF -DENABLE_JWT=OFF
cmake --build . --config Release --parallel --target Foundation XML JSON Util Net NetSSLWin
```

Le tre opzioni `OFF` spengono i moduli che richiedono OpenSSL: LeggiBot non li usa, e se restano accesi CMake si ferma con "Could NOT find OpenSSL". Dopo questo comando POCO non avrà quindi `Crypto`, `NetSSL` e `JWT`.

Poi, nella cartella di LeggiBot:

```
cmake --preset mie-librerie
cmake --build --preset mie-librerie
ctest --preset mie-librerie
```

Senza preset, per esempio aprendo la cartella in Visual Studio, CMake usa da solo `C:\AB_Project\ABLib` se esiste.

`LeggiBot.exe` è in `build-mie\Release`, con accanto le DLL che gli servono. Per il Debug usa `--config Debug` con POCO e il preset `mie-librerie-debug` per compilare e provare LeggiBot.

| Modulo | Compito |
|---|---|
| `IFonteAtti`, `FonteNormattiva` | Raccolta degli atti; per cambiare fonte basta una nuova implementazione |
| `Archivio` | Database SQLite |
| `Motore` | Recupero, stati e avanzamento della data |
| `DivisoreTesto`, `Sintetizzatore`, `Verificatore` | Divisione, sintesi e controllo dei numeri |
| `Calendario` | Ordine per entrata in vigore e decorrenze particolari |
| `IRiservaAtti`, `RiservaGazzetta` | Testo delle leggi dalla Gazzetta quando Normattiva è in ritardo |
| `FonteGazzetta`, `Regioni`, `Comuni`, `InvioGazzetta` | Sommari della Gazzetta, regione degli atti e invio |
| `ui/`, `Processo`, `ServerLlama` | Interfaccia grafica e avvio di llama-server |
| `Messaggi`, `Pubblicatore` | Messaggi e invio, oppure stampa in prova |
| `ClientHttp` | HTTPS con certificati sempre verificati e nuovi tentativi |

Su GitHub Actions la compilazione e i test partono a ogni modifica. La prova con Normattiva reale si avvia a mano: **Actions**, "Windows", **Run workflow**.
