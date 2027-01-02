# 1. Architettura

## I due programmi

| Programma | Sorgente | Compito |
|---|---|---|
| `LeggiBot.exe` | [`src/main.cpp`](../src/main.cpp) | Fa tutto il lavoro: parte, lavora e si chiude |
| `LeggiBotUI.exe` | [`src/ui/`](../src/ui) | La finestra. Non raccoglie, non riassume e non invia: **avvia `LeggiBot.exe`** e ne legge l'uscita |

Il codice comune sta nella libreria statica `leggibot_core`, definita in [`CMakeLists.txt`](../CMakeLists.txt). I due programmi condividono `config.json` e il database, se stanno nella stessa cartella.

Questa divisione ha un vantaggio pratico: se il lavoro si blocca o viene interrotto la finestra resta in piedi, e l'attività pianificata di Windows usa esattamente lo stesso programma.

## I moduli

```mermaid
flowchart LR
    main[main.cpp] --> Motore
    Motore --> IF([IFonteAtti])
    Motore --> Archivio
    Motore --> IS([ISintetizzatore])
    Motore --> IP([IPubblicatore])
    FonteNormattiva -- realizza --> IF
    FonteNormattiva --> ArchivioZip
    FonteNormattiva --> IR([IRiservaAtti])
    RiservaGazzetta -- realizza --> IR
    SintetizzatoreLlama -- realizza --> IS
    SintetizzatoreLlama --> DivisoreTesto
    SintetizzatoreLlama --> Verificatore
    PubblicatoreTelegram -- realizza --> IP
    PubblicatoreSchermo -- realizza --> IP
    main --> FonteGazzetta
    main --> InvioGazzetta
    FonteGazzetta --> Regioni
    InvioGazzetta --> Archivio
    FonteNormattiva & RiservaGazzetta & FonteGazzetta & SintetizzatoreLlama & PubblicatoreTelegram --> IH([IClientHttp])
    ClientHttpPoco -- realizza --> IH
```

Le forme arrotondate sono interfacce.

| Gruppo | File | Compito |
|---|---|---|
| Coordinamento | `main`, `Motore` | Opzioni, ordine dei passaggi, avanzamento della data |
| Fonti | `FonteNormattiva`, `RiservaGazzetta`, `FonteGazzetta`, `ArchivioZip` | Scaricare e interpretare i dati pubblici |
| IA | `Sintetizzatore`, `DivisoreTesto`, `Verificatore`, `Avanzamento` | Riassumere, controllare i numeri, misurare i progressi |
| Pubblicazione | `Messaggi`, `Pubblicatore`, `InvioGazzetta` | Comporre i messaggi e inviarli |
| Dati | `Archivio`, `Modelli` | Database e strutture comuni |
| Ambiente | `Configurazione`, `Token`, `Registro`, `IstanzaUnica`, `Processo`, `ServerLlama` | Impostazioni, segreti, log, blocco, avvio di altri programmi |
| Base | `ClientHttp`, `Testo`, `Date`, `Json`, `Errori` | Funzioni usate da tutti |
| Territorio e date | `Regioni`, `Comuni`, `Calendario` | Regione di un atto, ordine per entrata in vigore |

## Perché le interfacce

Il `Motore` non sa da dove arrivano gli atti, chi li riassume e dove finiscono. Conosce solo tre interfacce, ricevute nel costruttore:

| Interfaccia | Dove | Metodi | Realizzazioni |
|---|---|---|---|
| `IFonteAtti` | [`IFonteAtti.h`](../src/IFonteAtti.h) | `scarica(da, a)` | `FonteNormattiva` |
| `ISintetizzatore` | [`Sintetizzatore.h`](../src/Sintetizzatore.h) | `disponibile()`, `riassumi(atto, memoria)` | `SintetizzatoreLlama` |
| `IPubblicatore` | [`Pubblicatore.h`](../src/Pubblicatore.h) | `prova()`, `pubblica(html)` | `PubblicatoreTelegram`, `PubblicatoreSchermo` |

Altre quattro servono ai moduli più interni:

| Interfaccia | A che cosa serve |
|---|---|
| `IClientHttp` | Accesso alla rete. Nei test è sostituita da risposte preparate |
| `IRiservaAtti` | Seconda fonte per i singoli atti |
| `IMemoriaFonte` | Ciò che la fonte ricorda tra un avvio e l'altro. La realizza `Archivio` |
| `IMemoriaBlocchi` | I riassunti parziali già fatti. La realizza `Archivio` |

La modalità `--prova` sfrutta proprio questo: `main.cpp` passa al motore `PubblicatoreSchermo` invece di `PubblicatoreTelegram`, e il resto del codice non cambia.

```cpp
IPubblicatore& canale = o.prova ? static_cast<IPubblicatore&>(schermo) : telegram;
```

## Le strutture principali

Sono in [`Modelli.h`](../src/Modelli.h).

**`Atto`**: una legge con il suo testo.

| Campo | Contenuto |
|---|---|
| `codice` | Codice redazionale, l'identificativo unico |
| `tipo` | `LEGGE`, `DECRETO-LEGGE` o `DECRETO LEGISLATIVO` |
| `numero`, `dataAtto`, `titolo` | Estremi dell'atto |
| `dataPubblicazione` | Giorno di uscita in Gazzetta |
| `dataVigore` | Entrata in vigore; può mancare |
| `urn`, `linkUfficiale`, `linkNormattiva` | Nome permanente e collegamenti |
| `fonte` | `Normattiva` oppure `Gazzetta Ufficiale` |
| `parti` | Articoli e allegati, in ordine (`Parte`: genere, etichetta, rubrica, testo) |

**`Sintesi`**: il riassunto. Contiene `cosaCambia` (da 1 a 3 righe), `perChi`, `daQuando`, `tema`, `attiModificati`, `valoriNonTrovati`, `modello` e `disponibile`. Il metodo `daVerificare()` è vero quando `valoriNonTrovati` non è vuoto.

**`StatoAtto`**: a che punto è un atto. È spiegato in [Database](07-database.md#gli-stati-di-un-atto).

Tutte le date sono testo `AAAA-MM-GG` nelle strutture e nel database, e diventano `date::Giorno` quando serve fare calcoli ([`Date.cpp`](../src/Date.cpp)).

## Un'esecuzione completa

```mermaid
sequenceDiagram
    participant M as main.cpp
    participant Mo as Motore
    participant F as FonteNormattiva
    participant A as Archivio
    participant IA as SintetizzatoreLlama
    participant T as Telegram
    M->>M: configurazione, token, blocco, log
    M->>Mo: esegui(oggi)
    Mo->>A: ultima data completata
    Mo->>F: scarica(da, a)
    F-->>Mo: atti e atti mancanti
    Mo->>A: aggiungi(atto)
    loop per ogni atto in sospeso
        Mo->>IA: riassumi(atto)
        IA-->>Mo: sintesi
        Mo->>A: salvaSintesi
        Mo->>A: iniziaInvio
        Mo->>T: pubblica(messaggio)
        Mo->>A: confermaInvio
    end
    Mo->>A: nuova data completata
    M->>M: sommari della Gazzetta e loro invio
```

`Motore::esegui` è breve e riassume tutto il programma:

```cpp
Resoconto Motore::esegui(date::Giorno oggi) {
    Resoconto r;
    iaAttiva_.reset();
    raccogli(oggi, r);
    lavora(r);
    avanzaData(oggi);
    return r;
}
```

| Passo | Funzione | Spiegato in |
|---|---|---|
| Raccolta | `Motore::raccogli` | [3. Raccolta](03-raccolta-delle-leggi.md) |
| Sintesi e invio | `Motore::lavora` | [4. Sintesi](04-sintesi-con-ia.md) e [5. Messaggi](05-messaggi-e-telegram.md) |
| Avanzamento | `Motore::avanzaData` | [3. Raccolta](03-raccolta-delle-leggi.md#quando-un-giorno-è-completato) |
