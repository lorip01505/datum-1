# Auto · stampa 3D

| File | Cosa contiene |
|---|---|
| `DATUM-1 Auto - PETG 3 colori.3mf` | Progetto **Bambu Studio** con i 4 piatti, i colori e le impostazioni di ogni pezzo |
| `stl/` | I 15 pezzi diversi in STL binario, in millimetri, già orientati come nel progetto |

Stampante di riferimento: **Bambu Lab P2S**, ugello 0,4 mm, strato 0,20 mm, piatto PEI testurizzato. Profilo filamento: Generic PETG @BBL P2S con ugello a 245 °C (250 °C sul primo strato) e piatto a 70 °C. Il `.3mf` contiene modelli e impostazioni, non il G-code: con un'altra stampante o un'altra bobina rifai lo slicing.

## I quattro piatti

| Piatto | Colore | Pezzi | Contenuto | Tempo | PETG |
|---|---|---|---|---|---|
| 1 | nero | 1 | Telaio posteriore | 2 h 58 min | 96 g |
| 2 | nero | 9 | Telaio anteriore, 4 bracci inferiori, 4 puntoni superiori | 5 h 48 min | 147 g |
| 3 | grigio | 9 | 4 portamozzi, 2 fuselli, scatola del differenziale (sopra e sotto), supporto motore | 6 h 18 min | 148 g |
| 4 | bianco | 5 | 2 torri ammortizzatori, paratia anteriore, barra sterzo, leva di rinvio | 4 h 09 min | 102 g |
| **Totale** | | **24** | | **19 h 12 min** | **≈ 493 g** |

Tempi e grammi sono stime di Bambu Studio. Ordine consigliato: piatto 1, poi 2, 3 e 4. Il telaio posteriore è un pezzo semplice e fa da prova del filamento.

## Pezzi e impostazioni

Riempimento gyroid. Supporti normali, automatici, **solo dal piatto**. Brim esterno da 5 mm solo sulla scatola differenziale superiore.

| File | Q.tà | Colore | Pareti | Riempimento | Supporti | Ingombro (mm) |
|---|---|---|---|---|---|---|
| `Telaio posteriore.stl` | 1 | nero | 4 | 25% | no | 252 × 132 × 22 |
| `Telaio anteriore.stl` | 1 | nero | 4 | 25% | sì | 130 × 132 × 53.8 |
| `Braccio inferiore.stl` | 4 | nero | 6 | 35% | no | 44 × 93 × 8 |
| `Puntone superiore.stl` | 4 | nero | 5 | 35% | no | 18 × 87 × 8 |
| `Portamozzo a C anteriore.stl` | 2 | grigio | 6 | 40% | sì | 18 × 56 × 21 |
| `Portamozzo posteriore.stl` | 2 | grigio | 6 | 40% | sì | 18 × 56 × 17.4 |
| `Fusello sinistro.stl` | 1 | grigio | 6 | 40% | sì | 30 × 17.4 × 21 |
| `Fusello destro.stl` | 1 | grigio | 6 | 40% | sì | 30 × 17.4 × 21 |
| `Scatola differenziale inferiore.stl` | 1 | grigio | 5 | 35% | sì | 64.6 × 68 × 36 |
| `Scatola differenziale superiore.stl` | 1 | grigio | 5 | 35% | sì | 62.6 × 80 × 29 |
| `Supporto motore.stl` | 1 | grigio | 5 | 35% | sì | 63 × 52 × 24 |
| `Torre ammortizzatori.stl` | 2 | bianco | 5 | 35% | no | 57.5 × 116 × 11.4 |
| `Paratia anteriore.stl` | 1 | bianco | 5 | 30% | sì | 54 × 80 × 65 |
| `Barra sterzo.stl` | 1 | bianco | 5 | 35% | no | 8 × 92 × 4 |
| `Leva di rinvio.stl` | 1 | bianco | 5 | 35% | no | 28 × 10 × 4.1 |

## Note

- **Prima prova:** stampa una torre ammortizzatori e controlla i fori A (esterni) e B (interni). I due ammortizzatori dello stesso asse vanno nella stessa posizione.
- **Telaio posteriore lungo 252 mm:** serve un piatto da almeno 256 × 256 mm.
- **Nessun filetto stampato:** le viti entrano in 21 inserti a caldo M3 × 3 (fori fatti per CNC Kitchen TC-M3x3.0) o nei dadi autobloccanti.
- **Non si stampano:** ruote, esagoni, assali, viteria e snodi dei tiranti.
- **Supporto motore e scatola del differenziale** erano previsti in ASA (più resistente al calore). In PETG vanno considerati un prototipo: dopo le prime corse controlla quanto scalda il motore.
