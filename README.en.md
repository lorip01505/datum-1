# DATUM-1

**A 2WD RC car and its transmitter, designed from scratch in SOLIDWORKS and 3D printed.**

This repository holds the whole project: native CAD, neutral STEP files, print-ready Bambu Studio projects and STLs, PDF manuals (Italian and English), KiCad schematics and the receiver PCB, and the transmitter firmware. Folder names and most notes are in Italian; the manuals exist in both languages.

🌐 Website with 3D film, spec sheet and free view: **[rc.lorenzopirini.com](https://rc.lorenzopirini.com/)** · 🇮🇹 [Versione italiana](README.md)

[![DATUM-1: the car and the transmitter](docs/immagini/datum-1-film.gif)](https://rc.lorenzopirini.com/)

| | Car (`auto/`) | Transmitter (`radiocomando/`) |
|---|---|---|
| What | ~1:10 2WD RC car, printed chassis and suspension | Pistol-grip transmitter with touch screen and wheel |
| Size | ≈ 389 × 313 × 119 mm, 300 mm wheelbase | 138 × 89 × 185 mm including the wheel |
| Printed parts | 24 (15 unique), PETG in three colours | 10, black and orange PETG + TPU |
| Printing | 4 plates, ≈ 19 h 12 min, ≈ 493 g | 4 plates, ≈ 9 h 19 min, ≈ 244 g |
| Core | 3650 brushless motor, 60 A ESC, 2S LiPo, HSP differential | ESP32, 3.5" MSP3520 touch screen, 18650 cell |

## Where to find things

| Folder | Content |
|---|---|
| `auto/cad/solidworks/`, `radiocomando/cad/solidworks/` | Native SOLIDWORKS assemblies (SOLIDWORKS 2024 or newer) |
| `auto/cad/step/`, `radiocomando/cad/step/` | STEP AP214: full assemblies and every printed part |
| `auto/stampa-3d/`, `radiocomando/stampa-3d/` | Bambu Studio `.3mf` projects and print-oriented STL files |
| `auto/manuali/en/`, `radiocomando/manuali/en/` | Assembly manual, shopping list, 3D printing guide |
| `radiocomando/elettronica/` | KiCad 10 projects, receiver PCB Rev C, Gerbers and BOM |
| `radiocomando/firmware/` | PlatformIO firmware for transmitter and receiver |
| `docs/stato-e-verifiche.md` | What has been verified and what must be measured on real parts |

The car can also be driven with any off-the-shelf 2-channel radio: the DATUM-1 transmitter and receiver are an optional home-made part.

**Before flashing the firmware**, copy `lib/apex_core/src/apex_keys.example.h` to `apex_keys.h` and choose your own 16-character keys. The real key file is ignored by git. "APEX" is the transmitter's working name and still appears in file names and code.

**Status:** complete as a digital design (CAD rebuilds cleanly, manuals generated from the models, PCB passes ERC/DRC, firmware builds and passes host tests). Physical testing is in progress: see `docs/stato-e-verifiche.md` before ordering parts.

**License:** CC BY-NC-SA 4.0 for hardware, print files, documentation and images; MIT for firmware. See [LICENSE.md](LICENSE.md) and [TERZE-PARTI.md](TERZE-PARTI.md). The CAD was made with SOLIDWORKS Student Edition (non-commercial use). The design is original; the only exceptions are the downloaded CAD models of four off-the-shelf parts (motor, ESC, shock internals, differential), listed file by file with author and link in [TERZE-PARTI.md](TERZE-PARTI.md#in-english). They remain their authors' property.

A project by **Lorenzo Pirini** · [lorenzopirini.com](https://www.lorenzopirini.com/)
