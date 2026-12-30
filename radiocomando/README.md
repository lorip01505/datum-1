# DATUM-1 · Radiocomando

Radiocomando a pistola fatto in casa per l'auto DATUM-1: **volantino e grilletto** su potenziometri, **schermo tattile da 3,5"** con l'interfaccia di guida e telemetria, collegamento **ESP-NOW** cifrato con la ricevente montata sull'auto.

![Tavola quotata del radiocomando](../docs/immagini/radiocomando-tavola.png)

## Scheda tecnica

| | |
|---|---|
| Ingombro | 138 × 89 × 185 mm, volantino compreso |
| Comandi | Volantino (sterzo, fermo a ±14,9° di squadretta dal firmware 0.4.1) e grilletto (gas e freno) su potenziometri WH148 B10K, con molle di richiamo a torsione |
| Schermo | MSP3520 3,5" 320 × 480, tattile resistivo |
| Processore e radio | ESP32 DevKitC 38 pin, ESP-NOW a 50 Hz con firma, CRC16 e cifratura |
| Alimentazione | Cella 18650 protetta, ricarica USB-C (TP4056), convertitore a 5 V (TPS61088) |
| Collegamenti | 33 fili tra moduli già pronti, una basetta millefori 20 × 22 mm |
| Stampa | 10 pezzi, PETG nero e arancio + TPU, ≈ 244 g, ≈ 9 h 19 min |
| Ricevente sull'auto | Scheda Rev C 38 × 64 mm con ESP32: comanda ESC e servo, legge la tensione della LiPo, failsafe |

![I moduli e i 33 fili](../docs/immagini/radiocomando-elettronica.png)

## Cartelle

| Cartella | Contenuto |
|---|---|
| [`cad/`](cad/) | SOLIDWORKS (R1.2) e STEP |
| [`stampa-3d/`](stampa-3d/) | Progetto Bambu Studio, STL, piatti e impostazioni |
| [`elettronica/`](elettronica/) | KiCad: schema del radiocomando, scheda ricevente Rev C, gerber e distinta |
| [`firmware/`](firmware/) | PlatformIO: firmware del radiocomando (`radio`) e della ricevente (`ricevente`) |
| [`manuali/`](manuali/) | Manuale di montaggio (27 pagine, 17 passi), lista della spesa (6 pagine), guida di stampa (8 pagine), in italiano e inglese |
| [`modello-3d/`](modello-3d/) | `datum-1-radiocomando.glb`, modello leggero con i colori |

## Prima di accendere

1. **Chiavi radio:** copia `firmware/lib/apex_core/src/apex_keys.example.h` come `apex_keys.h`, scegli due chiavi tue (16 caratteri) e carica il firmware su **entrambe** le schede.
2. **Batteria per ultima:** collegala solo a cablaggio finito, dopo aver misurato i 5 V.
3. **Sterzo:** il firmware 0.4.1 limita lo sterzo prima del punto morto dei tiranti. Con un altro servo o altri tiranti rifai i conti (vedi `firmware/README.md`).
4. **Collaudo al banco** nell'ordine del README del firmware: ricevente da sola, servo, ESC con ruote sollevate, failsafe, portata.

> "APEX" è il nome di lavoro del radiocomando: resta nei nomi di alcuni file del CAD, dell'elettronica e del firmware.
