# Componenti e materiali di terzi

## In breve

**DATUM-1 è un progetto originale di Lorenzo Pirini.** Sono disegnati per questo progetto il telaio, le sospensioni, lo sterzo, le scatole del differenziale, le ruote, gli ingranaggi, gli assali, le molle, tutti i pezzi da stampare, l'intero radiocomando e le schede elettroniche.

Le **uniche eccezioni** sono i modelli 3D di quattro **componenti che si comprano già fatti**: motore, ESC, parti interne degli ammortizzatori e differenziale. Sono stati scaricati da librerie online e servono solo a controllare ingombri e montaggio nell'assieme: non sono pezzi da costruire. Sono elencati **file per file** nella tabella qui sotto. **Se un file non è in questa tabella, è originale.**

Questi modelli restano dei loro autori e **non sono coperti dalla licenza di DATUM-1**. Sono inclusi per uso non commerciale, con autore e link alla pagina originale, come chiedono le condizioni di GrabCAD.

## Modelli CAD scaricati (solo nell'auto)

Percorsi relativi a `auto/cad/solidworks/`. Il radiocomando non contiene modelli scaricati.

| Componente | File | Modello originale | Autore | Come è stato identificato |
|---|---|---|---|---|
| Motore brushless 3650 | `Equipaggio/Motore 3650.SLDPRT` | [QueenHobby 3650 3100KV Waterproof Brushless Motor (4 Poles)](https://grabcad.com/library/queenhobby-3650-3100kv-waterproof-brushless-motor-4-poles-1), GrabCAD, 05/08/2025 | Alex Andrusevych | **Certo**: il file STEP scaricato ha la stessa data della pubblicazione |
| ESC 60 A | `Equipaggio/ESC 60A.SLDPRT` | [GoolRC Bruchless ESC 60A](https://grabcad.com/library/goolrc-bruchless-esc-60a-1), GrabCAD, 21/10/2025 | Creative Electronics | **Certo**: stessa data e stesso programma (SolidWorks 2025) del file scaricato |
| Ammortizzatore 85 mm, parti interne | `Ammortizzatori/`: `Shock Body`, `Shock Shaft`, `Shock Piston`, `Shock Shaft Nut`, `Shaft Nut`, `Shock Cap Eyelet`, `Spring CAP`, `Diaphragm`, `Adjuster Nut`, `Rod End`, `Shaft_Ball Mount` | [RC Shock Absorber Adjustable (Aluminum + Oil-Filled)](https://grabcad.com/library/rc-shock-absorber-adjustable-aluminum-oil-filled-1), GrabCAD, 06/08/2025 | Alex Andrusevych | **Molto probabile**: file originale "RC shock absorber v5", classe 85–90 mm, stesso autore del motore |
| Differenziale HSP 02024 | `Meccanica/Differenziale HSP.SLDPRT` | Dalla versione CAD [OpenRC TRuggy HSPr](https://grabcad.com/library/openrc-truggy-hspr-1) (GrabCAD) del progetto [OpenRC Truggy HSP Remix](https://www.thingiverse.com/thing:3939239) | DubP (remix, CC0), dall'OpenRC Truggy di Daniel Norée | **Probabile**: il file era insieme agli altri file di quel modello |

Sono **originali**, anche se stanno nelle stesse cartelle:

- le 4 molle (`Ammortizzatori/Molla ammortizzatore …`) e i due sottoassiemi `Ammortizzatori/Ammortizzatore 85 corpo.SLDASM` e `Ammortizzatori/Ammortizzatore 85 stelo.SLDASM`;
- `Viteria/Spina giunto CVD D2.SLDPRT`, `Equipaggio/ESP32 …`, `Equipaggio/UBEC …` e `Equipaggio/Ricevente APEX rev C.SLDPRT`;
- i modelli di ingombro di **servo, squadretta, giunti CVD, tirante con snodo e batteria**: `Equipaggio/Servo LD-20MG.SLDPRT`, `Equipaggio/Squadretta servo.SLDPRT`, `Meccanica/CVD albero.SLDPRT`, `Meccanica/CVD assale.SLDPRT`, `Meccanica/Nucleo articolato CVD.SLDPRT`, `Meccanica/Tirante sterzo.SLDPRT`, `Meccanica/Sfera snodo tirante M3.SLDPRT`, `Equipaggio/Batteria.SLDPRT`. Nella prima versione erano modelli scaricati di cui non si trovava l'autore: il 30 dicembre 2026 sono stati **ridisegnati da zero** per DATUM-1, con le stesse quote di montaggio (vedi [CHANGELOG.md](CHANGELOG.md)).

Dato che rappresentano l'auto completa, contengono i quattro modelli scaricati anche l'assieme `auto/cad/step/DATUM-1 Auto - assieme completo.step.zip` e il modello `auto/modello-3d/datum-1-auto.glb`. I file di stampa (`auto/stampa-3d/`) e gli STEP dei pezzi stampati **non** li contengono.

### Viteria e cuscinetti normalizzati

Viti, dadi, spina e cuscinetto in `Viteria/` con nome di norma (ISO 4762, ISO 10642, ISO 7040, ISO 4035, ISO 2338, MR105ZZ) vengono da una libreria di parti standard: la forma è fissata dalla norma.

### Progetti studiati come riferimento

Durante il progetto è stato studiato l'[OpenRC Truggy HSP Remix](https://www.thingiverse.com/thing:3939239) di DubP, basato sull'OpenRC Truggy di Daniel Norée. Di quel progetto è incluso solo il modello del differenziale indicato sopra: i pezzi stampati di DATUM-1 sono disegnati per questo progetto.

## Inclusi nella repository

| Cosa | Dove | Licenza |
|---|---|---|
| Carattere **Barlow Condensed** (Jeremy Tribby) e la sua conversione per LVGL | `radiocomando/firmware/tools/fonts/`, `radiocomando/firmware/src/radio/fonts/` | SIL Open Font License 1.1 (`OFL.txt` accanto ai file) |

## Scaricati da PlatformIO durante la compilazione (non inclusi)

| Libreria | Licenza |
|---|---|
| LVGL 8.3.11 | MIT |
| LovyanGFX 1.1.16 | FreeBSD (BSD 2 clausole) |
| Piattaforma espressif32 / framework Arduino-ESP32 | Apache 2.0 / LGPL, secondo i componenti |

## Marchi

SOLIDWORKS è un marchio di Dassault Systèmes. Bambu Lab, Bambu Studio, HSP, QueenHobby, GoolRC, LewanSoul, CNC Kitchen, Espressif ed ESP32 sono marchi dei rispettivi proprietari. DATUM-1 non è affiliato a nessuno di loro.

---

## In English

DATUM-1 is an original design by Lorenzo Pirini. The **only** files not designed for this project are the CAD models of four off-the-shelf parts (motor, ESC, shock absorber internals, differential), downloaded from online libraries and used only to check fit and clearances. They are listed file by file in the table above, with author and link. They remain the property of their authors, are **not** covered by the DATUM-1 license and are included for non-commercial use only. Every file not listed in that table is original, including the servo, servo horn, CVD joint, tie rod and battery models, which were redrawn from scratch for DATUM-1 on 30 December 2026.
