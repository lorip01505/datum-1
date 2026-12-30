# Stato del progetto e verifiche

Aggiornato al 30 dicembre 2026.

## Verificato sul progetto digitale

**Auto**
- Assieme SOLIDWORKS: 276 componenti, ricostruzione senza errori, nessun accoppiamento in errore.
- Dopo il ridisegno dei modelli di servo, squadretta, giunti CVD, tirante e batteria (versione 1.0.1): sterzo e sospensione provati muovendo l'assieme, con la stessa corsa di prima; nessuna compenetrazione dei pezzi ridisegnati con quelli vicini.
- Sterzo provato nel CAD su tutta la corsa del modello: tutto a destra la ruota interna gira di 20,2° e l'esterna di 15,2°, tutto a sinistra 18,4° e 14,2°, passando dal centro senza errori. La ruota interna gira più dell'esterna, come serve in curva.

  ![Sterzo nel CAD: tutto a destra, dritto, tutto a sinistra](immagini/sterzo-cad.png)
- Verifica statica degli innesti ruota: nessuna compenetrazione nei componenti controllati.
- Manuali generati dai modelli 3D. Un test controlla che ogni vite abbia lo spazio per entrare nel suo passo e che le quantità tornino.
- Progetto di stampa calcolato in Bambu Studio: 4 piatti, 24 pezzi, ≈ 19 h 12 min, ≈ 493 g.

**Radiocomando**
- Assieme R1.2: 77 componenti, 117 accoppiamenti, nessun errore. Le 22 interferenze sono inserti a caldo nei loro fori, volute.
- STL fedeli al CAD (scarto massimo 0,22 %).
- Controllo elettrico (ERC) senza errori su radiocomando e ricevente; scheda ricevente Rev C senza errori DRC e senza collegamenti mancanti.
- Firmware: compila per entrambe le schede e passa 35 test sul PC (`test/host`).

## Non ancora verificato

- **Montaggio reale:** ordine dei passi e viti sono controllati sul modello, non ancora con i pezzi in mano. Vale per auto e radiocomando.
- **Hardware del radiocomando:** schermo, tocco, lettura dei comandi e portata radio non sono ancora stati provati su una scheda vera.
- **Stampa del radiocomando:** orientamento, pareti, riempimento e supporti sono scelte di progetto, non ancora provate.
- **Supporto motore in PETG:** da controllare con il calore del motore. La versione definitiva è prevista in ASA.

## Dati da confermare sull'auto vera

Ricavati dalla cinematica calcolata sui fori del CAD: sono risultati geometrici, non prove.

- **Sterzo:** a circa 19° di squadretta il tirante della ruota interna si allinea al fusello (punto morto). Il limite utile è circa ±15°: ruota esterna 17,7°, interna 24,3°. Il firmware DATUM-1 0.4.1 lo rispetta; con un altro radiocomando va impostato a mano.
- **Altezza da terra:** dipende dalla lunghezza vera degli ammortizzatori, misurata tra i due occhielli.

  | Lunghezza ammortizzatore | Attacco A | Attacco B |
  |---|---|---|
  | 85 mm | 8,8 mm | −5,6 mm (il telaio tocca) |
  | 89 mm | 15,7 mm | 1,5 mm |
  | 90,4 mm (posa del CAD) | 18,1 mm | 4,0 mm |

- **Rapporto di leva** della sospensione: 0,580 con l'attacco A e 0,524 con il B. A parità di molla, con il B la ruota è circa il 19 % più morbida.
- **Corona conica del differenziale:** nel CAD ha 37 denti, il ricambio HSP 02024 dovrebbe averne 38. Vanno contati.
- **Fori del motore:** misura la profondità utile dei fori M3. Da lì dipende la lunghezza delle due viti (nel CAD M3 × 8).
- **Ruote:** fondo della tasca del dado M4 a 21 mm dalla faccia interna del cerchio (quota CAD), filetto utile dell'assale e ritenuta della spina Ø 2 × 7 mm.

## Radiocomando: scelte da confermare con i pezzi in mano

- Disposizione dei fori della basetta millefori: i test controllano che ogni punto tocchi tutti e soli quelli del suo collegamento nello schema, ma non è ancora stata saldata.
- Moduli (ESP32, caricatore, convertitore, culla) fermati con biadesivo spesso: nel CAD non hanno viti.
- Vano batteria lungo 75 mm, contatti compresi: una cella protetta arriva a 70 mm.
- Colori dei fili: solo un consiglio.
