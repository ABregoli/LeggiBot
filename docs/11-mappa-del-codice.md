# 11. Mappa del codice

Tutte le funzioni definite nei file `.cpp`, con la riga nel commit `df330a1` e la pagina in cui se ne parla. I collegamenti aprono GitHub **su quel commit**, quindi restano esatti anche quando il codice cambia.

Quelle senza pagina sono funzioni di servizio. `Comuni.cpp` contiene solo dati. I dati condivisi sono in [`Modelli.h`](../src/Modelli.h), le interfacce in [`IFonteAtti.h`](../src/IFonteAtti.h).

## Programma e coordinamento

### `src/main.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `leggiOpzioni` | [59](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L59) | [2](02-avvio-e-configurazione.md), [10](10-compilazione-e-test.md) |
| `mostraStato` | [79](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L79) | [2](02-avvio-e-configurazione.md) |
| `leggiGazzetta` | [99](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L99) | [6](06-sommari-della-gazzetta.md) |
| `verifica` | [123](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L123) | [2](02-avvio-e-configurazione.md) |
| `esegui` | [160](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L160) | [2](02-avvio-e-configurazione.md) |
| `proteggi` | [265](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L265) | [2](02-avvio-e-configurazione.md) |
| `wmain` | [282](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L282) | [2](02-avvio-e-configurazione.md) |
| `main` | [292](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/main.cpp#L292) | [1](01-architettura.md) |

### `src/Motore.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `periodoDaLeggere` | [18](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L18) | [3](03-raccolta-delle-leggi.md) |
| `Motore::Motore` | [22](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L22) |  |
| `Motore::raccogli` | [26](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L26) | [1](01-architettura.md), [3](03-raccolta-delle-leggi.md) |
| `Motore::preparaSintesi` | [68](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L68) | [4](04-sintesi-con-ia.md) |
| `Motore::invia` | [108](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L108) | [5](05-messaggi-e-telegram.md) |
| `Motore::inviaRiepilogo` | [146](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L146) | [5](05-messaggi-e-telegram.md) |
| `Motore::componi` | [181](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L181) | [5](05-messaggi-e-telegram.md) |
| `Motore::lavora` | [192](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L192) | [1](01-architettura.md), [5](05-messaggi-e-telegram.md) |
| `Motore::avanzaData` | [215](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L215) | [1](01-architettura.md), [3](03-raccolta-delle-leggi.md) |
| `Motore::esegui` | [232](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Motore.cpp#L232) | [1](01-architettura.md) |

## Fonti

### `src/FonteNormattiva.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `raccogliParti` | [21](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L21) | [3](03-raccolta-delle-leggi.md) |
| `pulisciTitolo` | [40](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L40) |  |
| `gettonePerso` | [50](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L50) |  |
| `descrizione` | [53](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L53) |  |
| `rifiutata` | [58](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L58) |  |
| `FonteNormattiva::FonteNormattiva` | [65](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L65) |  |
| `FonteNormattiva::leggiVigore` | [73](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L73) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::tipoAmmesso` | [85](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L85) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::chiama` | [89](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L89) |  |
| `FonteNormattiva::elenca` | [98](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L98) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::chiediEsportazione` | [134](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L134) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::ritira` | [163](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L163) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::esporta` | [197](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L197) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::interpreta` | [224](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L224) | [3](03-raccolta-delle-leggi.md) |
| `FonteNormattiva::leggiEsportazione` | [262](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L262) |  |
| `FonteNormattiva::chiediAllaRiserva` | [295](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L295) |  |
| `FonteNormattiva::scarica` | [312](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteNormattiva.cpp#L312) | [3](03-raccolta-delle-leggi.md) |

### `src/ArchivioZip.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `numero` | [17](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ArchivioZip.cpp#L17) | [1](01-architettura.md), [6](06-sommari-della-gazzetta.md), [7](07-database.md) |
| `leggiZip` | [26](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ArchivioZip.cpp#L26) | [3](03-raccolta-delle-leggi.md) |

### `src/RiservaGazzetta.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `tra` | [27](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L27) |  |
| `aggiungiUtf8` | [43](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L43) |  |
| `decodifica` | [71](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L71) |  |
| `soloTesto` | [119](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L119) |  |
| `attributo` | [147](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L147) |  |
| `metadato` | [158](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L158) |  |
| `etichettaArticolo` | [173](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L173) |  |
| `RiservaGazzetta::RiservaGazzetta` | [188](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L188) |  |
| `RiservaGazzetta::chiama` | [193](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L193) |  |
| `RiservaGazzetta::leggiScheda` | [217](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L217) | [3](03-raccolta-delle-leggi.md) |
| `RiservaGazzetta::leggiModulo` | [265](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L265) | [3](03-raccolta-delle-leggi.md) |
| `RiservaGazzetta::leggiTesto` | [305](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L305) | [3](03-raccolta-delle-leggi.md) |
| `RiservaGazzetta::scaricaAtto` | [351](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L351) | [3](03-raccolta-delle-leggi.md) |
| `RiservaGazzetta::elencoRecente` | [370](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/RiservaGazzetta.cpp#L370) | [3](03-raccolta-delle-leggi.md) |

### `src/FonteGazzetta.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `figlio` | [21](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L21) |  |
| `leggiNumero` | [32](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L32) |  |
| `leggiTipo` | [46](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L46) |  |
| `tipoDaOggetto` | [64](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L64) | [6](06-sommari-della-gazzetta.md) |
| `serieGazzetta` | [89](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L89) | [2](02-avvio-e-configurazione.md), [6](06-sommari-della-gazzetta.md) |
| `nomeSerie` | [102](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L102) |  |
| `FonteGazzetta::FonteGazzetta` | [108](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L108) |  |
| `FonteGazzetta::scarica` | [111](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L111) | [6](06-sommari-della-gazzetta.md) |
| `FonteGazzetta::interpreta` | [119](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/FonteGazzetta.cpp#L119) | [6](06-sommari-della-gazzetta.md) |

## IA

### `src/Sintetizzatore.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `delimita` | [38](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L38) | [4](04-sintesi-con-ia.md) |
| `scheda` | [45](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L45) |  |
| `tipo` | [51](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L51) | [1](01-architettura.md), [6](06-sommari-della-gazzetta.md) |
| `schemaFinale` | [57](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L57) | [4](04-sintesi-con-ia.md), [10](10-compilazione-e-test.md) |
| `senzaRagionamento` | [85](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L85) |  |
| `controllaRiga` | [91](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L91) | [4](04-sintesi-con-ia.md) |
| `conPredefinito` | [100](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L100) |  |
| `rifiuta` | [110](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L110) |  |
| `daiPezzi` | [120](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L120) |  |
| `intera` | [139](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L139) |  |
| `chiaveRifiutata` | [149](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L149) |  |
| `decretoConvertito` | [154](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L154) | [4](04-sintesi-con-ia.md) |
| `SintetizzatoreLlama::SintetizzatoreLlama` | [166](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L166) |  |
| `SintetizzatoreLlama::richiesta` | [176](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L176) |  |
| `SintetizzatoreLlama::contesto` | [184](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L184) |  |
| `SintetizzatoreLlama::disponibile` | [200](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L200) | [2](02-avvio-e-configurazione.md), [4](04-sintesi-con-ia.md) |
| `SintetizzatoreLlama::chiedi` | [244](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L244) |  |
| `SintetizzatoreLlama::evento` | [305](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L305) | [4](04-sintesi-con-ia.md) |
| `SintetizzatoreLlama::mostra` | [348](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L348) |  |
| `SintetizzatoreLlama::riduci` | [359](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L359) | [4](04-sintesi-con-ia.md) |
| `SintetizzatoreLlama::interpreta` | [403](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L403) | [4](04-sintesi-con-ia.md), [10](10-compilazione-e-test.md) |
| `SintetizzatoreLlama::riassumi` | [430](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Sintetizzatore.cpp#L430) | [4](04-sintesi-con-ia.md), [10](10-compilazione-e-test.md) |

### `src/DivisoreTesto.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `cifra` | [11](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/DivisoreTesto.cpp#L11) |  |
| `inizioComma` | [14](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/DivisoreTesto.cpp#L14) |  |
| `puntoDiTaglio` | [27](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/DivisoreTesto.cpp#L27) | [4](04-sintesi-con-ia.md) |
| `senzaPremesse` | [43](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/DivisoreTesto.cpp#L43) | [4](04-sintesi-con-ia.md) |
| `spezza` | [54](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/DivisoreTesto.cpp#L54) |  |
| `dividiPerArticoli` | [66](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/DivisoreTesto.cpp#L66) | [4](04-sintesi-con-ia.md) |

### `src/Verificatore.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `cifra` | [19](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L19) |  |
| `scomponi` | [22](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L22) |  |
| `leggiDecimale` | [57](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L57) |  |
| `canonico` | [76](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L76) | [4](04-sintesi-con-ia.md) |
| `zeriScala` | [92](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L92) |  |
| `mese` | [99](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L99) |  |
| `numeroInLettere` | [108](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L108) |  |
| `due` | [134](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L134) |  |
| `interoBreve` | [140](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L140) |  |
| `anno` | [145](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L145) | [7](07-database.md) |
| `estraiValori` | [152](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L152) | [4](04-sintesi-con-ia.md) |
| `Verificatore::Verificatore` | [244](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L244) |  |
| `Verificatore::nonTrovati` | [267](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Verificatore.cpp#L267) |  |

### `src/Avanzamento.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `decimale` | [13](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L13) |  |
| `scriviRiga` | [23](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L23) | [4](04-sintesi-con-ia.md) |
| `leggiRiga` | [40](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L40) | [4](04-sintesi-con-ia.md) |
| `Misura::comincia` | [63](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L63) |  |
| `Misura::passo` | [68](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L68) |  |
| `Misura::lettura` | [73](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L73) |  |
| `Misura::scrittura` | [82](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L82) |  |
| `Misura::passoFinito` | [88](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L88) |  |
| `Misura::percento` | [96](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L96) |  |
| `Misura::restano` | [107](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Avanzamento.cpp#L107) |  |

## Pubblicazione

### `src/Messaggi.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `nota` | [19](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L19) |  |
| `link` | [25](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L25) | [6](06-sommari-della-gazzetta.md) |
| `vigore` | [29](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L29) |  |
| `ammesso` | [32](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L32) |  |
| `hashtagTema` | [38](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L38) |  |
| `hashtagNome` | [49](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L49) |  |
| `hashtagGazzetta` | [97](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L97) |  |
| `hashtagSerie` | [110](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L110) |  |
| `numeroPerEsteso` | [116](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L116) |  |
| `conNomiPrivati` | [120](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L120) | [6](06-sommari-della-gazzetta.md) |
| `titoloVoce` | [122](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L122) | [6](06-sommari-della-gazzetta.md) |
| `unisci` | [136](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L136) |  |
| `intestazioneAtto` | [144](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L144) |  |
| `hashtagAtto` | [150](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L150) |  |
| `elencoHashtag` | [159](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L159) | [5](05-messaggi-e-telegram.md) |
| `singolo` | [173](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L173) | [5](05-messaggi-e-telegram.md), [8](08-interfaccia-grafica.md), [10](10-compilazione-e-test.md) |
| `raggruppa` | [212](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L212) | [5](05-messaggi-e-telegram.md) |
| `voceRiepilogo` | [238](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L238) |  |
| `riepiloghi` | [247](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L247) | [5](05-messaggi-e-telegram.md) |
| `voceGazzetta` | [260](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L260) | [6](06-sommari-della-gazzetta.md), [10](10-compilazione-e-test.md) |
| `riepiloghiGazzetta` | [280](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L280) | [6](06-sommari-della-gazzetta.md) |
| `senzaTag` | [299](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L299) |  |
| `lunghezzaVisibile` | [313](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Messaggi.cpp#L313) | [5](05-messaggi-e-telegram.md) |

### `src/Pubblicatore.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `attesaTelegram` | [13](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L13) |  |
| `risultato` | [24](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L24) | [5](05-messaggi-e-telegram.md) |
| `PubblicatoreTelegram::PubblicatoreTelegram` | [49](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L49) |  |
| `PubblicatoreTelegram::pubblica` | [58](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L58) | [5](05-messaggi-e-telegram.md) |
| `PubblicatoreTelegram::chiama` | [75](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L75) |  |
| `PubblicatoreTelegram::verifica` | [83](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L83) | [2](02-avvio-e-configurazione.md) |
| `PubblicatoreSchermo::pubblica` | [100](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Pubblicatore.cpp#L100) |  |

### `src/InvioGazzetta.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `inviaGazzetta` | [9](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/InvioGazzetta.cpp#L9) | [6](06-sommari-della-gazzetta.md) |

## Dati

### `src/Archivio.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `fallisci` | [16](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L16) |  |
| `Comando::Comando` | [21](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L21) |  |
| `Comando::~Comando` | [24](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L24) |  |
| `Comando::con` | [28](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L28) |  |
| `Comando::con` | [32](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L32) |  |
| `Comando::con` | [33](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L33) |  |
| `Comando::con` | [37](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L37) |  |
| `Comando::riga` | [43](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L43) |  |
| `Comando::esegui` | [49](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L49) |  |
| `Comando::testo` | [54](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L54) |  |
| `Comando::testoOpz` | [59](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L59) |  |
| `Comando::intero` | [63](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L63) |  |
| `Comando::controlla` | [66](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L66) |  |
| `Transazione::Transazione` | [77](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L77) |  |
| `Transazione::~Transazione` | [78](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L78) |  |
| `Transazione::conferma` | [81](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L81) |  |
| `inLista` | [91](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L91) |  |
| `daLista` | [99](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L99) |  |
| `nomeFase` | [108](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L108) |  |
| `abbandonato` | [120](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L120) | [7](07-database.md) |
| `leggiCodici` | [132](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L132) |  |
| `nomeStato` | [144](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L144) |  |
| `Archivio::Archivio` | [153](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L153) |  |
| `Archivio::~Archivio` | [173](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L173) |  |
| `Archivio::esegui` | [175](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L175) |  |
| `Archivio::creaSchema` | [179](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L179) | [7](07-database.md) |
| `leggiVoci` | [275](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L275) |  |
| `Archivio::aggiungiTabelleGazzetta` | [303](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L303) | [7](07-database.md) |
| `Archivio::aggiungiCodaGazzetta` | [353](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L353) | [7](07-database.md) |
| `Archivio::aggiungiFonte` | [376](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L376) | [7](07-database.md) |
| `Archivio::gazzettaDaInviare` | [397](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L397) | [6](06-sommari-della-gazzetta.md) |
| `Archivio::segnaGazzetta` | [409](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L409) |  |
| `Archivio::annullaCodaGazzetta` | [418](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L418) | [2](02-avvio-e-configurazione.md), [6](06-sommari-della-gazzetta.md) |
| `Archivio::aggiungiGazzetta` | [424](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L424) | [6](06-sommari-della-gazzetta.md) |
| `Archivio::gazzetta` | [462](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L462) |  |
| `Archivio::tipiGazzetta` | [473](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L473) |  |
| `Archivio::aggiungi` | [481](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L481) | [3](03-raccolta-delle-leggi.md), [7](07-database.md) |
| `Archivio::leggi` | [500](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L500) |  |
| `Archivio::stato` | [524](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L524) |  |
| `Archivio::inSospeso` | [540](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L540) | [7](07-database.md) |
| `Archivio::rifiutati` | [546](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L546) | [7](07-database.md) |
| `Archivio::contatoreModifiche` | [552](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L552) | [7](07-database.md) |
| `Archivio::elenco` | [566](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L566) |  |
| `Archivio::giornoConSospesi` | [574](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L574) | [3](03-raccolta-delle-leggi.md) |
| `Archivio::salvaSintesi` | [581](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L581) |  |
| `Archivio::leggiSintesi` | [598](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L598) |  |
| `Archivio::registraErrore` | [616](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L616) |  |
| `Archivio::iniziaInvio` | [623](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L623) |  |
| `Archivio::confermaInvio` | [641](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L641) |  |
| `Archivio::fallisciInvio` | [653](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L653) |  |
| `Archivio::ultimaDataCompletata` | [657](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L657) |  |
| `Archivio::conosce` | [663](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L663) |  |
| `Archivio::esportazioneSospesa` | [669](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L669) |  |
| `Archivio::salvaEsportazione` | [678](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L678) | [3](03-raccolta-delle-leggi.md) |
| `Archivio::impostaUltimaDataCompletata` | [687](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L687) |  |
| `Archivio::leggiBlocco` | [692](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L692) |  |
| `Archivio::salvaBlocco` | [699](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L699) |  |
| `Archivio::conteggi` | [704](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Archivio.cpp#L704) |  |

## Ambiente

### `src/Configurazione.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `versoUtf8` | [17](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L17) |  |
| `daUtf8` | [22](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L22) |  |
| `limitato` | [26](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L26) |  |
| `testoSePresente` | [35](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L35) |  |
| `apri` | [40](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L40) |  |
| `suQuestoPc` | [56](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L56) |  |
| `indirizzoCanale` | [62](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L62) | [2](02-avvio-e-configurazione.md) |
| `indirizzoCluster` | [79](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L79) |  |
| `viaggiaInChiaro` | [98](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L98) | [9](09-rete-errori-e-sicurezza.md) |
| `stessaPorta` | [103](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L103) |  |
| `leggiConfigurazione` | [112](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L112) | [2](02-avvio-e-configurazione.md), [10](10-compilazione-e-test.md) |
| `scrivi` | [210](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L210) |  |
| `salvaSerieGazzetta` | [224](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L224) | [2](02-avvio-e-configurazione.md) |
| `salvaImpostazioni` | [240](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Configurazione.cpp#L240) | [2](02-avvio-e-configurazione.md) |

### `src/Token.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `dalRegistro` | [17](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L17) |  |
| `cerca` | [30](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L30) |  |
| `pulito` | [46](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L46) |  |
| `leggiToken` | [55](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L55) | [2](02-avvio-e-configurazione.md) |
| `leggiChiaveIa` | [56](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L56) | [2](02-avvio-e-configurazione.md) |
| `scegliChiave` | [58](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L58) |  |
| `scegliToken` | [66](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L66) | [2](02-avvio-e-configurazione.md) |
| `tokenValido` | [76](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Token.cpp#L76) | [2](02-avvio-e-configurazione.md) |

### `src/Registro.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `logger` | [21](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L21) |  |
| `avvia` | [24](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L24) | [2](02-avvio-e-configurazione.md) |
| `chiudi` | [42](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L42) |  |
| `nascondi` | [47](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L47) | [2](02-avvio-e-configurazione.md) |
| `oscura` | [49](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L49) | [2](02-avvio-e-configurazione.md), [9](09-rete-errori-e-sicurezza.md) |
| `info` | [55](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L55) |  |
| `avviso` | [56](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L56) |  |
| `errore` | [57](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Registro.cpp#L57) | [6](06-sommari-della-gazzetta.md), [7](07-database.md) |

### `src/IstanzaUnica.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `IstanzaUnica::IstanzaUnica` | [15](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/IstanzaUnica.cpp#L15) |  |
| `IstanzaUnica::~IstanzaUnica` | [34](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/IstanzaUnica.cpp#L34) |  |

### `src/Processo.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `Processo::aggiungi` | [34](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Processo.cpp#L34) |  |
| `Processo::Processo` | [43](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Processo.cpp#L43) |  |
| `Processo::~Processo` | [45](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Processo.cpp#L45) |  |
| `Processo::avvia` | [47](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Processo.cpp#L47) |  |
| `Processo::ferma` | [90](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Processo.cpp#L90) |  |

### `src/ServerLlama.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `argomenti` | [12](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ServerLlama.cpp#L12) | [8](08-interfaccia-grafica.md) |
| `spiega` | [40](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ServerLlama.cpp#L40) | [8](08-interfaccia-grafica.md) |

## Base

### `src/ClientHttp.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `contestoTls` | [34](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L34) |  |
| `verificaCertificato` | [56](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L56) | [9](09-rete-errori-e-sicurezza.md) |
| `SessioneHttps::connect` | [87](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L87) |  |
| `ClientHttpPoco::ClientHttpPoco` | [99](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L99) |  |
| `ClientHttpPoco::esegui` | [107](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L107) | [9](09-rete-errori-e-sicurezza.md) |
| `pausaReale` | [162](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L162) |  |
| `eseguiConTentativi` | [164](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ClientHttp.cpp#L164) | [9](09-rete-errori-e-sicurezza.md) |

### `src/Testo.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `spazio` | [15](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L15) |  |
| `continuazione` | [16](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L16) |  |
| `ripulisci` | [19](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L19) |  |
| `compatta` | [25](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L25) |  |
| `minuscolo` | [41](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L41) |  |
| `sostituisci` | [48](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L48) |  |
| `contiene` | [54](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L54) |  |
| `righe` | [56](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L56) |  |
| `escapeHtml` | [68](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L68) | [5](05-messaggi-e-telegram.md), [9](09-rete-errori-e-sicurezza.md) |
| `lunghezzaUtf16` | [83](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L83) |  |
| `confineUtf8` | [93](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L93) |  |
| `accorcia` | [99](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L99) | [5](05-messaggi-e-telegram.md) |
| `decodificaBase64` | [117](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L117) |  |
| `sha1` | [127](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Testo.cpp#L127) |  |

### `src/Date.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `leggi` | [10](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Date.cpp#L10) |  |
| `iso` | [25](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Date.cpp#L25) |  |
| `italiana` | [33](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Date.cpp#L33) |  |
| `oggiLocale` | [38](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Date.cpp#L38) |  |
| `adessoUtc` | [50](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Date.cpp#L50) |  |

### `src/Regioni.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `haParola` | [13](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L13) |  |
| `nomi` | [18](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L18) |  |
| `aggiungi` | [30](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L30) |  |
| `regioneDelComune` | [34](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L34) |  |
| `dallaSede` | [49](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L49) |  |
| `elenco` | [69](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L69) |  |
| `normalizza` | [77](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L77) | [6](06-sommari-della-gazzetta.md) |
| `riconosci` | [97](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Regioni.cpp#L97) | [6](06-sommari-della-gazzetta.md) |

### `src/Calendario.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `voce` | [12](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Calendario.cpp#L12) |  |
| `futura` | [16](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Calendario.cpp#L16) |  |
| `ordina` | [18](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Calendario.cpp#L18) | [8](08-interfaccia-grafica.md) |
| `quando` | [28](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Calendario.cpp#L28) |  |
| `decorrenzeParticolari` | [37](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/Calendario.cpp#L37) | [8](08-interfaccia-grafica.md) |

## Interfaccia

### `src/ui/main_ui.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `cartellaProgramma` | [18](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/main_ui.cpp#L18) |  |
| `mettiIcona` | [29](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/main_ui.cpp#L29) |  |
| `main` | [41](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/main_ui.cpp#L41) | [1](01-architettura.md) |

### `src/ui/FinestraPrincipale.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `svuotaCoda` | [44](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L44) |  |
| `nelThreadGrafico` | [57](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L57) | [8](08-interfaccia-grafica.md) |
| `etichetta` | [72](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L72) |  |
| `senzaSelettori` | [75](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L75) |  |
| `titoloPagina` | [77](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L77) |  |
| `statoPerEsteso` | [85](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L85) |  |
| `conStile` | [95](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L95) |  |
| `durata` | [112](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L112) |  |
| `durataStimata` | [120](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L120) |  |
| `conPunti` | [127](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L127) |  |
| `conVirgola` | [133](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L133) |  |
| `Icona::Icona` | [148](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L148) |  |
| `Icona::imposta` | [149](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L149) |  |
| `Icona::draw` | [156](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L156) |  |
| `Barra::Barra` | [165](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L165) |  |
| `Barra::percento` | [166](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L166) |  |
| `Barra::draw` | [173](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L173) |  |
| `TabellaLeggi::TabellaLeggi` | [184](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L184) |  |
| `TabellaLeggi::aggiungi` | [195](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L195) |  |
| `TabellaLeggi::svuota` | [203](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L203) |  |
| `TabellaLeggi::draw_cell` | [209](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L209) |  |
| `FinestraPrincipale::FinestraPrincipale` | [229](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L229) |  |
| `FinestraPrincipale::creaSchedaIa` | [303](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L303) |  |
| `FinestraPrincipale::creaPaginaLeggi` | [321](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L321) |  |
| `FinestraPrincipale::creaPaginaRegistro` | [436](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L436) |  |
| `FinestraPrincipale::aggiornaColori` | [468](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L468) |  |
| `FinestraPrincipale::vaiA` | [478](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L478) |  |
| `FinestraPrincipale::avvisa` | [488](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L488) |  |
| `FinestraPrincipale::~FinestraPrincipale` | [500](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L500) |  |
| `FinestraPrincipale::ricarica` | [523](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L523) |  |
| `FinestraPrincipale::mostraAvanzamento` | [548](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L548) |  |
| `FinestraPrincipale::scriviAvanzamento` | [574](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L574) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::aggiornaElenco` | [627](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L627) |  |
| `FinestraPrincipale::tutteLeLeggi` | [671](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L671) |  |
| `FinestraPrincipale::apriLegge` | [684](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L684) |  |
| `FinestraPrincipale::mostraAtto` | [693](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L693) |  |
| `FinestraPrincipale::aggiornaComandi` | [731](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L731) |  |
| `FinestraPrincipale::scrivi` | [781](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L781) |  |
| `FinestraPrincipale::caricamento` | [790](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L790) |  |
| `FinestraPrincipale::usaCluster` | [796](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L796) |  |
| `FinestraPrincipale::portaContesa` | [799](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L799) |  |
| `FinestraPrincipale::iaDaConfigurare` | [801](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L801) |  |
| `FinestraPrincipale::avviaIa` | [805](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L805) |  |
| `FinestraPrincipale::fermaIa` | [847](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L847) |  |
| `FinestraPrincipale::iaTerminata` | [856](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L856) |  |
| `FinestraPrincipale::controllaIa` | [873](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L873) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::statoIa` | [908](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L908) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::chiedi` | [944](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L944) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::esegui` | [964](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L964) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::raccoltaAutomatica` | [1014](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L1014) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::controllaDatabase` | [1026](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L1026) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::puoInviare` | [1034](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L1034) | [8](08-interfaccia-grafica.md) |
| `FinestraPrincipale::inviaGazzetta` | [1052](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L1052) |  |
| `FinestraPrincipale::invia` | [1061](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L1061) |  |
| `FinestraPrincipale::chiudi` | [1069](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/FinestraPrincipale.cpp#L1069) |  |

### `src/ui/PaginaGazzetta.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `regioneBreve` | [26](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L26) |  |
| `spiegaRegione` | [34](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L34) |  |
| `voce` | [42](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L42) |  |
| `TabellaGazzetta::TabellaGazzetta` | [53](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L53) |  |
| `TabellaGazzetta::draw` | [67](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L67) |  |
| `TabellaGazzetta::draw_cell` | [74](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L74) |  |
| `PaginaGazzetta::PaginaGazzetta` | [80](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L80) |  |
| `PaginaGazzetta::salvaScelte` | [200](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L200) | [8](08-interfaccia-grafica.md) |
| `PaginaGazzetta::azzera` | [212](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L212) |  |
| `PaginaGazzetta::carica` | [220](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L220) |  |
| `PaginaGazzetta::occupata` | [292](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L292) |  |
| `PaginaGazzetta::mostraScelta` | [301](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L301) |  |
| `PaginaGazzetta::aggiornaColori` | [330](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaGazzetta.cpp#L330) |  |

### `src/ui/PaginaCalendario.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `Mese::Mese` | [36](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L36) |  |
| `Mese::giorni` | [38](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L38) |  |
| `Mese::vaiA` | [42](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L42) |  |
| `Mese::scelto` | [47](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L47) |  |
| `Mese::primo` | [57](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L57) |  |
| `Mese::lato` | [61](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L61) |  |
| `Mese::alto` | [62](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L62) |  |
| `Mese::draw` | [64](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L64) |  |
| `Mese::handle` | [117](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L117) |  |
| `Mese::sposta` | [137](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L137) |  |
| `TabellaVigore::TabellaVigore` | [151](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L151) |  |
| `TabellaVigore::aggiungi` | [162](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L162) |  |
| `TabellaVigore::svuota` | [170](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L170) |  |
| `TabellaVigore::draw_cell` | [176](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L176) |  |
| `PaginaCalendario::PaginaCalendario` | [183](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L183) |  |
| `PaginaCalendario::carica` | [236](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L236) |  |
| `PaginaCalendario::scegliGiorno` | [270](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L270) |  |
| `PaginaCalendario::mostraScelta` | [282](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L282) |  |
| `PaginaCalendario::aggiornaColori` | [309](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaCalendario.cpp#L309) |  |

### `src/ui/PaginaImpostazioni.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `Sfoglia::Sfoglia` | [22](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L22) |  |
| `Sfoglia::scegli` | [28](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L28) |  |
| `valoreNumerico` | [40](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L40) |  |
| `PaginaImpostazioni::PaginaImpostazioni` | [47](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L47) |  |
| `PaginaImpostazioni::sezione` | [113](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L113) |  |
| `PaginaImpostazioni::scheda` | [120](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L120) |  |
| `PaginaImpostazioni::scritta` | [135](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L135) |  |
| `PaginaImpostazioni::percorso` | [143](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L143) |  |
| `PaginaImpostazioni::numero` | [154](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L154) |  |
| `PaginaImpostazioni::mostraMotore` | [162](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L162) |  |
| `PaginaImpostazioni::aggiornaColori` | [169](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L169) |  |
| `PaginaImpostazioni::valori` | [183](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L183) |  |
| `PaginaImpostazioni::modificata` | [188](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L188) |  |
| `PaginaImpostazioni::carica` | [190](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L190) |  |
| `PaginaImpostazioni::salva` | [211](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/PaginaImpostazioni.cpp#L211) |  |

### `src/ui/Tema.cpp`

| Funzione | Riga | Spiegata in |
|---|--:|---|
| `scuroNelSistema` | [21](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L21) |  |
| `applica` | [33](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L33) |  |
| `prepara` | [47](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L47) |  |
| `aggiorna` | [53](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L53) |  |
| `scuro` | [60](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L60) |  |
| `barraDelTitolo` | [62](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L62) |  |
| `attenuato` | [71](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L71) |  |
| `verde` | [72](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L72) |  |
| `ambra` | [73](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L73) |  |
| `rosso` | [74](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L74) |  |
| `accento` | [75](https://github.com/ABregoli/LeggiBot/blob/df330a1de146450383de983f4c1606b144555321/src/ui/Tema.cpp#L75) |  |
