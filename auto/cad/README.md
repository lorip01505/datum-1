# Auto · CAD

## `solidworks/` — modello originale

Apri **`DATUM-1 Auto.SLDASM`**. Tutti i 79 file che usa sono nelle sottocartelle, con riferimenti già aggiornati: la cartella si può spostare intera dove vuoi.

| Cartella | Contenuto |
|---|---|
| `Telaio/` | Telaio posteriore, telaio anteriore, paratia anteriore |
| `Meccanica/` | Bracci, puntoni, torri, portamozzi, fuselli, sterzo, scatola del differenziale, supporto motore, trasmissione |
| `Ammortizzatori/` | Due sotto-assiemi (corpo e stelo) con le loro parti, e le quattro molle |
| `Ruote/` | Cerchio, gomma, esagono |
| `Equipaggio/` | Motore, ESC, servo e squadretta, batteria, UBEC, ricevente e scheda ESP32 |
| `Viteria/` | Viti, dadi, inserti, cuscinetti, boccole, spine |

- **Versione:** creato con **SOLIDWORKS 2024 SP5 Student Edition**. Si apre solo con SOLIDWORKS 2024 o più recente, e porta il contrassegno della versione didattica.
- **Configurazione:** `Default`. 276 componenti, nessun accoppiamento in errore. `ESP32 ingombro` è soppresso (sostituito dalla ricevente).
- **Posa salvata:** ruote anteriori sterzate quasi tutte a destra e ammortizzatori anteriori non alla stessa compressione. Non è una posa "a terra".
- **Sterzo:** è tenuto fermo dall'accoppiamento `Finecorsa servo - corsa laterale squadretta` (Accoppiamenti → cartella Sterzo), che fa la parte del servo: per questo le ruote non si trascinano col mouse. Per girarle cambia il valore e ricostruisci (Ctrl+B): 17,35 mm ruote dritte, da 11,9 mm (tutto a destra) a 22,3 mm (tutto a sinistra). Nel modello la squadretta arriva a circa ±12,5°, fermata da due accoppiamenti di guida; il firmware 0.4.1 la porta fino a ±14,9°.
- **Componenti comprati:** sono modelli di ingombro, servono a controllare spazi e montaggio e non sono disegni costruttivi. Motore, ESC, parti interne degli ammortizzatori e differenziale sono **modelli scaricati** e restano dei loro autori: sono gli unici file non originali, elencati file per file con autore e link in [TERZE-PARTI.md](../../TERZE-PARTI.md). Servo, squadretta, giunti CVD, tirante con snodo e batteria sono stati ridisegnati da zero per DATUM-1, con schizzi quotati e le stesse quote di montaggio; anche ricevente, ESP32 e UBEC sono originali.
- **Ricevente:** `Equipaggio/Ricevente APEX rev C.SLDPRT` importa la geometria della scheda da `APEX-Ricevente-revC.step`, che si trova accanto. Se SOLIDWORKS segnala il collegamento, indica quel file.
- **Nomi:** rispetto alla cartella di lavoro sono stati tolti il prefisso di revisione `D3`/`D4` e il suffisso `(tuo)`. Il modello è lo stesso.

## `step/` — per qualsiasi CAD

| File | Contenuto |
|---|---|
| `DATUM-1 Auto - assieme completo.step.zip` | Assieme completo in STEP AP214 (35,4 MB decompresso) |
| `parti-stampate/*.step` | I 15 pezzi da stampare, uno per file, per modificarli in Fusion, FreeCAD, Onshape… |

Unità: millimetri. Nell'assieme l'asse Z è verso l'alto e l'anteriore verso +X.
