# DATUM-1 – Firmware del radiocomando e della ricevente

> APEX è il nome di lavoro del radiocomando: resta nei nomi dei file e nel codice.

Due firmware nello stesso progetto PlatformIO:

| Ambiente | Scheda | Cosa fa |
|---|---|---|
| `radio` | ESP32 nel radiocomando | volantino (GPIO32) e grilletto (GPIO33), display MSP3520 con touch, interfaccia STRIKE, ESP-NOW 50 Hz |
| `ricevente` | ESP32 sull'auto | ESC (GPIO26) e servo (GPIO27) a 50 Hz, failsafe, telemetria della LiPo (GPIO34) |

I pin sono quelli degli schemi KiCad in `../elettronica/kicad/APEX-Radio` e `../elettronica/kicad/APEX-Ricevente`.

## Struttura

- `lib/apex_core/` – parte comune: protocollo (firma, versione, CRC16), impostazioni, calcolo di sterzo e gas.
- `src/radio/` – controllo a 50 Hz (core 0), collegamento, memoria NVS, display/touch, interfaccia LVGL.
- `src/ricevente/` – firmware dell'auto.
- `test/host/` – test sul PC della parte comune (`g++`).
- `test/sim/` – simulatore PC dell'interfaccia: compila la vera UI LVGL con dati finti e salva le schermate.
- `tools/fonts/` – Barlow Condensed (licenza OFL, `OFL.txt`), convertita in `src/radio/fonts/`.

## Caricare

```
pio run -e ricevente -t upload --upload-port COM5
pio run -e radio -t upload --upload-port COM6
pio device monitor -b 115200
```

**Chiavi radio (obbligatorio prima di compilare).** Le chiavi di cifratura ESP-NOW non sono nella repo.
Copia `lib/apex_core/src/apex_keys.example.h` come `lib/apex_core/src/apex_keys.h`, scegli due chiavi tue (16 caratteri esatti ciascuna) e carica il firmware su **entrambe** le schede. `apex_keys.h` è escluso da git: non pubblicarlo mai.

## Primo avvio della radio

1. Al primissimo avvio parte la calibrazione del touch: tocca le frecce nei 4 angoli.
2. Tocca **DATUM-1** (in alto a sinistra) → **RADIO** → **CALIBRA COMANDI** e segui i 5 passi.
3. **RADIO** → **ABBINA RICEVENTE** → AVVIA, poi accendi la ricevente entro pochi secondi (la ricevente accetta un nuovo abbinamento solo nei primi 10 s dopo l'accensione).
4. Torna alla guida: il pulsante in alto diventa **DISARMATO**. Con il grilletto rilasciato toccalo per **ARMARE**.

## Corsa dello sterzo (dalla 0.4.1)

Dai fori del CAD, oltre 18,4° di squadretta il tirante della ruota interna si allinea al fusello e lo sterzo si blocca. Il servo LD-20MG gira di 0,09° per microsecondo, quindi:

| Valore | Impulso | Squadretta |
|---|---|---|
| 100 % del menu (di fabbrica) | ±165 µs | ±14,9° |
| Fermo, qualunque valore ci sia nel menu | ±185 µs | ±16,7° |
| Blocco dei tiranti | ±204 µs | ±18,4° |

Il fermo si misura dal centro corretto col SUB-TRIM. Fino alla 0.4.0 il 100 % valeva ±500 µs (±45°): non collegare i tiranti con quella versione. Se cambi servo, squadretta o tiranti vanno rifatti i conti in `lib/apex_core/src/apex_protocol.h`.

## Collaudo al banco (in quest'ordine)

1. **Ricevente da sola, via USB**: LED che lampeggia veloce = da abbinare, lento = abbinata in attesa, fisso = riceve, intermittente = failsafe.
2. **Solo servo** (alimentato dal BEC o da 5–6 V esterni): controlla verso, centro e fine corsa, prima senza tiranti; se il servo forza a fondo corsa riduci FINE CORSA SX/DX.
3. **ESC + motore con ruote sollevate** (meglio senza pignone): RADIO → TARATURA ESC.
4. **Failsafe**: con ruote sollevate e un filo di gas, spegni la radio. Entro il tempo impostato (200 ms) il gas deve tornare a neutro.
5. **Portata**: prova a distanza crescente guardando LQ e RSSI nella pagina TELEMETRIA, obiettivo almeno 50 m.

## Sicurezza (comportamento verificato nei test sul PC e nel codice)

- Ricevente: all'accensione nessun impulso verso l'ESC finché non arriva un pacchetto valido dalla radio abbinata.
- Pacchetti con firma, versione, CRC16 e cifratura ESP-NOW; accettati solo dalla radio abbinata.
- Failsafe sulla ricevente: dopo il tempo impostato, gas a neutro (o freno leggero), sterzo fermo o al centro.
- Radio: si arma solo con grilletto a riposo e collegamento attivo; nel menu il gas resta bloccato a neutro; se il collegamento manca per più di 1 s si disarma.
- Taratura ESC: GAS MAX e FRENO MAX partono solo tenendo premuto il tasto.

## Verifiche

```
g++ -std=c++17 -I lib/apex_core/src test/host/test_core.cpp lib/apex_core/src/apex_core.cpp -o build_host/test_core.exe
build_host/test_core.exe                                   # 35 controlli
powershell -ExecutionPolicy Bypass -File test/sim/build_sim.ps1   # schermate in build_host/sim/schermate
```

Non ancora verificato sull'hardware: tempi reali del display, calibrazione touch, letture ADC e portata radio.
