# Radiocomando · CAD

## `solidworks/` — modello originale (revisione R1.2)

Apri **`DATUM-1 Radiocomando.SLDASM`**: 77 componenti, 117 accoppiamenti, nessun errore. I 34 file che usa sono nella stessa cartella e i riferimenti sono già aggiornati.

I nomi dei file hanno un prefisso che dice di che tipo di pezzo si tratta:

| Prefisso | Tipo | Esempi |
|---|---|---|
| `H` | Carena | `H01 Carena inferiore`, `H02 Cornice touch inclinata`, `H03 Culla ricarica` |
| `G` | Impugnatura | `G01 Presa con vano cella`, `G02 Sportello grip` |
| `M` | Meccanismi | `M01 Rinvio di sterzo`, `M02 Cerchio Apex` (volantino), `M04 Grilletto biforcuto`, `M05 Richiamo torsione` (molla) |
| `E` | Elettronica (ingombri dei moduli) | ESP32, schermo MSP3520, TP4056, TPS61088, potenziometri WH148, cella 18650 |
| `F`, `I`, `V`, `W`, `D` | Ghiere, inserti a caldo, viti, rondelle, dadi | |

- **Versione:** creato con **SOLIDWORKS 2024 SP5 Student Edition**. Si apre con SOLIDWORKS 2024 o più recente.
- **Interferenze:** le 22 interferenze rilevate da SOLIDWORKS sono gli inserti a caldo nei loro fori, volute.
- **Ingombro:** 138 × 89 × 185 mm, volantino compreso.
- "APEX" è il nome di lavoro del radiocomando: compare ancora in alcuni nomi di file.

## `step/` — per qualsiasi CAD

| File | Contenuto |
|---|---|
| `DATUM-1 Radiocomando.step` | Assieme completo, STEP AP214 |
| `parti-stampate/*.step` | I 10 pezzi da stampare, uno per file |

Unità: millimetri.
