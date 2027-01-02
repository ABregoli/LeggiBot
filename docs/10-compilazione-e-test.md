# 10. Compilazione e test

I comandi passo per passo sono nel [README principale](../README.md#compilazione). Qui c'è come è organizzato il progetto.

## Cosa produce CMake

| Obiettivo | Tipo | Dipende da |
|---|---|---|
| `leggibot_core` | Libreria statica con tutta la logica | POCO, SQLite |
| `LeggiBot` | Programma a riga di comando | `leggibot_core` |
| `LeggiBotUI` | Finestra | `leggibot_core`, FLTK modificata |
| `leggibot_test` | Test | `leggibot_core`, doctest |

Lo standard è C++20. Con Visual Studio i file sono letti come UTF-8 (`/utf-8`).

## Da dove vengono le librerie

| Preset | Librerie | Risultato |
|---|---|---|
| `windows` | vcpkg, versioni fissate in [`vcpkg.json`](../vcpkg.json) | Un solo eseguibile, senza DLL di queste librerie |
| `mie-librerie` | Già compilate in `C:\AB_Project\ABLib` | Eseguibile con le DLL accanto |

Senza preset, se `C:\AB_Project\ABLib\poco` esiste viene scelta la seconda strada. I percorsi sono in [`LibrerieLocali.cmake`](../cmake/LibrerieLocali.cmake), che controlla anche che POCO abbia `NetSSL_Win`.

| Libreria | Usata per |
|---|---|
| POCO | HTTP e HTTPS, JSON, XML, log, processi |
| SQLite | Database |
| FLTK con oggetti `AB_` | Finestra |
| doctest | Test |

Su Linux il codice si compila con OpenSSL al posto di Schannel, solo per provarlo.

## I test

Si trovano in [`tests/`](../tests) e si avviano con `ctest --preset windows` o `ctest --preset mie-librerie`. Non usano Internet: la rete è simulata con una versione finta di `IClientHttp`, e le attese non durano davvero.

| File | Che cosa prova |
|---|---|
| `test_fonte` | Lettura degli atti, ZIP, esportazioni lente o fallite |
| `test_riserva` | Testo dalla Gazzetta, PDF, Normattiva spenta |
| `test_motore` | Doppioni, riprese dopo un'interruzione, avanzamento della data, riepiloghi |
| `test_sintesi` | Richieste all'IA, risposte a pezzi, blocchi, clusterAI |
| `test_verificatore` | Importi, percentuali e date scritti in modi diversi |
| `test_testo` | Divisione del testo, messaggi, hashtag, configurazione |
| `test_gazzetta` | Sommari, regioni, coda di invio, dati personali |
| `test_rete` | Tentativi, risposte di Telegram, token nascosto, certificati |
| `test_server` | Argomenti di `llama-server`, processi, impostazioni |
| `test_calendario` | Ordine e decorrenze |

Il test sui certificati usa la rete solo se esiste la variabile d'ambiente `LEGGIBOT_TEST_RETE`.

[`prova-reale.ps1`](../tests/prova-reale.ps1) fa invece un giro completo con Normattiva vera, un'IA finta ([`server_finto.py`](../tests/server_finto.py)) e nessun invio. La finestra non ha test automatici.

[`windows.yml`](../.github/workflows/windows.yml) ripete compilazione e test su GitHub a ogni modifica, con entrambe le strade. Non compila la finestra, perché la FLTK modificata è in un repository privato.

## Dove intervenire

| Per... | Modifica |
|---|---|
| Aggiungere un'altra fonte di leggi | Una nuova classe che realizza `IFonteAtti`, collegata in `main.cpp` |
| Pubblicare altrove | Una nuova classe che realizza `IPubblicatore` |
| Cambiare le istruzioni all'IA | `REGOLE` e `SintetizzatoreLlama::riassumi`; poi aumenta `VERSIONE_ISTRUZIONI` |
| Aggiungere un campo alla sintesi | `Sintesi`, `schemaFinale`, `SintetizzatoreLlama::interpreta`, la tabella `sintesi`, `messaggi::singolo` |
| Cambiare l'aspetto dei messaggi | `messaggi::singolo` o `messaggi::voceGazzetta` |
| Aggiungere un'impostazione | `Configurazione`, `leggiConfigurazione`, [`config.esempio.json`](../config.esempio.json) |
| Aggiungere un'opzione | `Opzioni`, `leggiOpzioni` e `AIUTO` in `main.cpp` |
| Cambiare le tabelle | Un nuovo passo di versione in `Archivio`, mai una modifica a quelli esistenti |
| Aggiungere una pagina alla finestra | Una classe che deriva da `Fl_Group`, aggiunta a `barra_` nel costruttore di `FinestraPrincipale` |

Quando una modifica cambia il comportamento descritto qui, aggiorna anche questa cartella.
