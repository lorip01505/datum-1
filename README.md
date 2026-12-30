# DATUM-1

**Un'auto radiocomandata 2WD e il suo radiocomando, disegnati da zero in SOLIDWORKS e stampati in 3D.**

Questa repository contiene tutto il progetto: modelli CAD originali, file neutri (STEP), file di stampa pronti per Bambu Studio, manuali PDF in italiano e inglese, schemi e scheda elettronica in KiCad e il firmware del radiocomando.

🌐 Sito con film 3D, scheda tecnica e vista libera: **[rc.lorenzopirini.com](https://rc.lorenzopirini.com/)** · 🇬🇧 [English version](README.en.md)

![DATUM-1](docs/immagini/datum-1-auto.jpg)

---

## Le due metà del progetto

| | L'auto | Il radiocomando |
|---|---|---|
| | ![Auto](docs/immagini/auto-isometrica.png) | ![Radiocomando](docs/immagini/datum-1-radiocomando.jpg) |
| Cos'è | Auto RC 2WD in scala 1:10 circa, telaio e sospensioni stampati | Radiocomando a pistola con schermo tattile e volantino |
| Ingombro | ≈ 389 × 313 × 119 mm, passo 300 mm | 138 × 89 × 185 mm, volantino compreso |
| Pezzi stampati | 24 (15 diversi), PETG in tre colori | 10, PETG nero e arancio + TPU |
| Stampa | 4 piatti, ≈ 19 h 12 min, ≈ 493 g | 4 piatti, ≈ 9 h 19 min, ≈ 244 g |
| Cuore | Motore brushless 3650, ESC 60 A, LiPo 2S, differenziale HSP | ESP32, schermo 3,5" MSP3520, cella 18650 |
| Cartella | [`auto/`](auto/) | [`radiocomando/`](radiocomando/) |

L'auto si può guidare anche con un radiocomando del commercio: il radiocomando DATUM-1 e la sua ricevente sono la parte "fatta in casa", facoltativa.

## Struttura della repository

```text
datum-1/
├── auto/
│   ├── cad/solidworks/      assieme SOLIDWORKS completo (DATUM-1 Auto.SLDASM + 79 file collegati)
│   ├── cad/step/            assieme completo (zip) e i 15 pezzi stampati in STEP
│   ├── stampa-3d/           progetto Bambu Studio (.3mf) e 15 STL orientati per la stampa
│   ├── manuali/it · en/     montaggio, lista della spesa, guida di stampa (PDF)
│   └── modello-3d/          modello leggero .glb con i colori (per viewer web)
├── radiocomando/
│   ├── cad/solidworks/      assieme SOLIDWORKS (DATUM-1 Radiocomando.SLDASM + 34 pezzi)
│   ├── cad/step/            assieme e i 10 pezzi stampati in STEP
│   ├── stampa-3d/           progetto Bambu Studio (.3mf) e 10 STL
│   ├── elettronica/         KiCad: schema del radiocomando, scheda ricevente Rev C, file di produzione
│   ├── firmware/            PlatformIO: firmware del radiocomando e della ricevente
│   ├── manuali/it · en/     i tre manuali PDF del radiocomando
│   └── modello-3d/          modello leggero .glb
├── docs/
│   ├── stato-e-verifiche.md cosa è verificato e cosa va controllato sui pezzi veri
│   └── immagini/            immagini usate in questi README
├── LICENSE.md               licenze (proposta) · LICENSES/ testi completi
├── TERZE-PARTI.md           componenti e modelli non disegnati in questo progetto
└── CHANGELOG.md
```

## Da dove iniziare

| Voglio… | Vai a |
|---|---|
| **Stampare** l'auto | [`auto/stampa-3d/`](auto/stampa-3d/): apri il `.3mf` in Bambu Studio, oppure usa gli STL con il tuo slicer |
| **Sapere cosa comprare** | `Lista della spesa` in [`auto/manuali/`](auto/manuali/) e [`radiocomando/manuali/`](radiocomando/manuali/) |
| **Montare** | `Manuale di montaggio` (24 passi l'auto, 17 il radiocomando) |
| **Modificare il CAD** | [`auto/cad/`](auto/cad/) e [`radiocomando/cad/`](radiocomando/cad/): SOLIDWORKS 2024 o più recente, oppure gli STEP con qualsiasi CAD |
| **Fare la scheda ricevente** | [`radiocomando/elettronica/`](radiocomando/elettronica/): gerber pronti da ordinare |
| **Caricare il firmware** | [`radiocomando/firmware/`](radiocomando/firmware/): PlatformIO, prima scegli le tue chiavi radio |

## Software usato

| Cosa | Programma | Note |
|---|---|---|
| CAD | SOLIDWORKS 2024 SP5 (Student Edition) | I file si aprono solo con SOLIDWORKS 2024 o più recente. Per altri CAD ci sono gli STEP (AP214). |
| Stampa | Bambu Studio 2.x, stampante Bambu Lab P2S | Gli STL vanno bene con qualsiasi slicer. |
| Elettronica | KiCad 10 | Librerie del progetto incluse, con percorsi relativi. |
| Firmware | PlatformIO (ESP32, Arduino) | LVGL 8.3 e LovyanGFX vengono scaricate da PlatformIO. |

## Stato del progetto

DATUM-1 è un **progetto completo sul piano digitale**: CAD senza errori di ricostruzione né accoppiamenti rotti, manuali generati dai modelli, file di stampa calcolati, scheda elettronica passata ai controlli elettrici e di layout, firmware che compila per entrambe le schede e passa i test sul PC.

Il **collaudo fisico è in corso**: alcune misure (lunghezza degli ammortizzatori, fori del motore, corsa dello sterzo) vanno confermate sui pezzi veri. Il dettaglio è in [`docs/stato-e-verifiche.md`](docs/stato-e-verifiche.md). Leggilo prima di ordinare i componenti.

## Licenza

Proposta (da confermare prima della pubblicazione): **CC BY-NC-SA 4.0** per hardware, file di stampa, documentazione e immagini; **MIT** per il firmware. Dettagli in [LICENSE.md](LICENSE.md) e [TERZE-PARTI.md](TERZE-PARTI.md).

Il progetto è originale. Fanno eccezione solo i modelli 3D di quattro componenti che si comprano già fatti (motore, ESC, interni degli ammortizzatori, differenziale), scaricati da librerie online: sono elencati uno per uno in [TERZE-PARTI.md](TERZE-PARTI.md) con autore e link, e restano dei loro autori.

Progetto di **Lorenzo Pirini** · [lorenzopirini.com](https://www.lorenzopirini.com/)
