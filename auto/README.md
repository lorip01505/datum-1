# DATUM-1 · Auto

Auto radiocomandata **2WD a trazione posteriore**, con telaio, sospensioni e sterzo stampati in PETG. Tutto il resto, cioè motore, elettronica, differenziale, ammortizzatori, ruote e viteria, si compra.

![Esploso dell'auto](../docs/immagini/auto-esploso.png)

## Scheda tecnica

| | |
|---|---|
| Ingombro | ≈ 389 × 313 × 119 mm (ruote dritte) |
| Passo · carreggiata | 300 mm · ≈ 278 mm tra i centri delle gomme |
| Ruote | Gomma Ø 89 × 35 mm, cerchio Ø 60 × 33 mm, esagono metallico 7,70 mm in sede da 7,80 mm |
| Trasmissione | Brushless 3650 → pignone 20 denti → corona 64 denti (modulo 0,6) → differenziale HSP → semiassi CVD |
| Sospensioni | Indipendenti a bracci, 4 ammortizzatori a olio da 85 mm; torri con due attacchi, A (esterni) e B (interni) |
| Sterzo | Servo LD-20MG → leva di rinvio → barra → due tiranti da 70 mm con snodi sferici |
| Elettronica | ESC 60 A, LiPo 2S (fino a 138 × 47 × 25 mm), UBEC 6 V 5 A per il servo, ricevente a 2 canali |
| Stampa | 24 pezzi (15 diversi), PETG nero, grigio e bianco, ≈ 493 g |
| Viteria | 67 viti con esagono incassato, dadi autobloccanti, 21 inserti a caldo M3, 8 cuscinetti MR105ZZ |

## Cartelle

| Cartella | Contenuto |
|---|---|
| [`cad/`](cad/) | SOLIDWORKS (assieme completo) e STEP |
| [`stampa-3d/`](stampa-3d/) | Progetto Bambu Studio, STL, piatti e impostazioni |
| [`manuali/`](manuali/) | Manuale di montaggio (32 pagine, 24 passi), lista della spesa (8 pagine), guida di stampa (8 pagine), in italiano (`it/`) e inglese (`en/`) |
| [`modello-3d/`](modello-3d/) | `datum-1-auto.glb`: modello leggero con i colori, per un viewer web (metri, Y in alto, anteriore +X) |

## Prima di ordinare

Alcuni ricambi "compatibili" possono non andare bene. Misura prima di comprare (pagina 8 della lista della spesa):

- **Ammortizzatori:** 85 mm tra i centri degli occhielli, distesi. Se sono più corti il telaio tocca terra.
- **Tiranti:** 70 mm tra i centri delle sfere.
- **Motore:** profondità dei fori frontali M3, che decide la lunghezza delle due viti.
- **Batteria:** al massimo 138 × 47 mm.

L'elenco completo delle verifiche è in [`docs/stato-e-verifiche.md`](../docs/stato-e-verifiche.md).

## Radiocomando

Va bene un qualsiasi radiocomando a 2 canali con la sua ricevente. In alternativa c'è il radiocomando DATUM-1 fatto in casa, con la sua ricevente ESP32: vedi [`../radiocomando/`](../radiocomando/).
