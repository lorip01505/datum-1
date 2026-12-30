# Radiocomando · elettronica

Progetti **KiCad 10**. Le librerie del progetto (`APEX-moduli.kicad_sym`, `APEX-moduli.pretty/`) sono in questa cartella e collegate con percorsi relativi: basta aprire i file `.kicad_pro`.

## `kicad/APEX-Radio/` — dentro il radiocomando

Schema elettrico del radiocomando. Non c'è un circuito stampato: sono **moduli già pronti** collegati da 33 fili corti, più una piccola basetta millefori (20 × 22 mm) con quattro resistenze e cinque condensatori.

| Modulo | Funzione |
|---|---|
| ESP32 DevKitC 38 pin, USB-C | Processore e radio (ESP-NOW) |
| Schermo MSP3520 3,5" 320 × 480, tattile | Interfaccia (ILI9488 + XPT2046, SPI) |
| 2 × potenziometro WH148 B10K, albero a D | Volantino e grilletto |
| Cella 18650 protetta + TP4056 USB-C | Batteria e ricarica |
| TPS61088 | Alza la tensione della cella a 5 V |
| Interruttore a bilanciere KCD1 | Accensione |

`APEX-Radio.pdf` e `APEX-Radio-schema.png` sono lo schema stampato. La disposizione dei fili sulla basetta e la tabella dei fili sono nel manuale di montaggio del radiocomando.

## `kicad/APEX-Ricevente/` — sull'auto (scheda Rev C)

Circuito stampato a **2 strati, 38,1 × 64,1 mm, spessore 1,6 mm**, solo componenti a foro passante: si salda a mano.

| Rif. | Q.tà | Valore |
|---|---|---|
| U1 | 1 | ESP32 DevKitC 38 pin USB-C, su zoccolo |
| J1, J2, J4 | 3 | Connettori a 3 pin passo 2,54: ESC, servo LD-20MG, UBEC 6 V |
| J3 | 1 | JST-XH a 2 pin: lettura della tensione LiPo |
| C1, C3 | 2 | 100 nF |
| C2 | 1 | 470 µF 16 V |
| R1, R3 | 2 | 220 Ω |
| R2, R4 | 2 | 10 kΩ |
| R5 · R6 | 1 · 1 | 100 kΩ · 33 kΩ (partitore della LiPo) |

## `produzione-ricevente-rev-c/` — per ordinare la scheda

| File | A cosa serve |
|---|---|
| `APEX-Ricevente-gerbers.zip` | Da caricare così com'è sul sito del produttore (JLCPCB, PCBWay, …) |
| `gerbers/` | Gli stessi file, non compressi |
| `bom.csv` | Distinta dei componenti |
| `APEX-Ricevente-revC.step` · `-3D.png` | Modello 3D della scheda montata |
| `design-rules-check.json` | Esito del controllo delle regole di progetto (DRC) di KiCad |

Le revisioni precedenti della scheda (Rev A e Rev B) non sono incluse: non vanno usate.
