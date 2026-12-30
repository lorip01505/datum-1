# Changelog

## 1.0.1 — 30 dicembre 2026

- **Auto, CAD:** ridisegnati da zero, come modelli di ingombro originali, gli 8 componenti comprati di cui non si trovava l'autore: servo LD-20MG, squadretta del servo, giunti CVD (albero, assale, nucleo), tirante sterzo, sfera dello snodo e batteria. Stessi file, stesse origini e stesse quote di montaggio; schizzi completamente quotati.
- Accoppiamenti ricollegati alla nuova geometria, nessun errore. Sterzo e sospensione si muovono come prima: stessa corsa e stessi fine corsa.
- Nel nucleo del giunto CVD il foro del perno trasversale ora è esattamente a squadra (nel vecchio modello era storto di circa 0,8°).
- Sterzo provato su tutta la corsa del modello (destra, centro, sinistra); nel README del CAD è spiegato come muoverlo.
- Licenze confermate: CC BY-NC-SA 4.0 per hardware e documentazione, MIT per il firmware. Repository resa pubblica.
- Aggiornati l'assieme STEP e il modello `datum-1-auto.glb`. Restano scaricati solo i modelli di motore, ESC, interni degli ammortizzatori e differenziale (vedi `TERZE-PARTI.md`).

## 1.0.0 — 29 dicembre 2026

Prima versione della repository. Corrisponde al sito [rc.lorenzopirini.com](https://rc.lorenzopirini.com/) pubblicato il 28 dicembre 2026.

- **Auto:** CAD completo (revisione D3/D4, prima chiamata "RC V3"), 15 pezzi stampati in STEP e STL, progetto Bambu Studio a 3 colori in PETG (4 piatti, 24 pezzi), manuali in italiano e inglese (montaggio, lista della spesa, guida di stampa), modello 3D leggero (.glb).
- **Radiocomando:** CAD R1.2, 10 pezzi stampati in STEP e STL, progetto Bambu Studio PETG + TPU (4 piatti), manuali in italiano e inglese, modello 3D leggero.
- **Elettronica:** schema KiCad del radiocomando; scheda ricevente Rev C (38 × 64 mm, 2 strati) con gerber, distinta e modello 3D.
- **Firmware 0.4.1:** radiocomando e ricevente (PlatformIO). Lo sterzo si ferma a ±14,9° di squadretta, prima del punto morto dei tiranti. Chiavi radio fuori dalla repository (modello `apex_keys.example.h`).
