# Il nuovo cilindro: progetto

Stato: **da approvare**. Le parti segnate *(proposta)* le ha scelte Claude.

## Perché
Fuori Giri è un pezzo da portfolio. Vogliamo passare da un gioco realistico in prima persona a un'avventura vista da dietro, ispirata a *It Takes Two* per colori, agilità e varietà. Il cilindro è la prova: se convince, lo stile passa agli altri capitoli.

## Cosa si vede e si fa
Dura 3-5 minuti e si gioca da soli.

1. **Arrivo.** Elia, visto da dietro, entra dalla nicchia in una sala alta come una chiesa. Il pavimento è la testa di un pistone.
2. **Prima riparazione, a terra.** In una nicchia al livello del pavimento. Insegna a riparare.
3. **Bruno: «Gira la chiave».** Otto secondi di avviso, senza numeri sullo schermo. Poi il pistone sale. Chi resta sopra fino in cima viene schiacciato e riparte dalla nicchia; le riparazioni fatte restano.
4. **Seconda riparazione, a metà parete.** In una nicchia a circa 4,5 metri, troppo in alto per i salti: si sale sul pistone e si scende al momento giusto. Il pericolo diventa un ascensore.
5. **Terza riparazione, la candela.** È nel foro al centro del soffitto. Ci si fa portare quasi in cima e si salta dentro prima di essere schiacciati. È la prova finale, come già previsto dalla sceneggiatura.
6. **Finale.** «Eccola! Gira come un orologio.» Silenzio, tre colpi, titolo.

Da una nicchia alta si può sempre saltare giù senza farsi male. Se si sbaglia il momento, il motore si riaccende dopo la calma: non si resta mai bloccati.

### Movimenti
Corsa, salto, doppio salto, scatto (anche in aria). Il magnete resta fuori: nella storia si trova nel capitolo dell'olio.

| Azione | Tastiera | Controller *(proposta)* |
|---|---|---|
| Muoversi / guardare | WASD / mouse | levette |
| Salto e doppio salto | Spazio | A |
| Scatto | Maiusc | B |
| Riparare (tenere premuto) | E | X |
| Torcia | F | Y |

I salti perdonano: si può saltare un attimo dopo aver lasciato il bordo o premere un attimo prima di toccare terra. Il doppio salto arriva a circa 2,5 metri *(proposta, da regolare giocando)*.

### Visuale
Da dietro e un po' dall'alto, morbida. Nelle nicchie si avvicina, senza attraversare le pareti. Quando il pistone sale si allarga, per mostrare il soffitto che arriva.

### Aspetto
- Forme leggermente esagerate, bordi arrotondati, bulloni e guarnizioni grandi e leggibili.
- Materiali ricchi (rame, ottone, metallo unto) ma puliti, con meno ruggine e meno nero.
- Arancio caldo in alto, azzurro nelle nicchie sicure, rosso sui guasti, verde sui guasti riparati. Il colore dice sempre dove andare.
- Scintille, vapore, polvere sollevata da salti e atterraggi, bagliore quando il motore parte.
- Luci morbide, mai accecanti.

### Elia
Si parte dal modello attuale (MakeHuman, licenza libera), ritoccato in Blender: testa e mani un po' più grandi, tuta con colori netti, chiave inglese alla cintura. Non ha uno scheletro, quindi va aggiunto. Usa le animazioni incluse in Unreal.

### Tono
Avventuroso e a tratti buffo, sopra un mistero che resta serio. Dialoghi invariati.

## Cosa non facciamo ora
Gli altri 19 ambienti, il secondo cilindro collegato, il magnete, le voci recitate, l'installer, la modalità in due.

## Cosa sarebbe un fallimento
- Movimenti lenti o imprecisi, anche se la grafica è bella.
- Personaggi, oggetti, musiche o interfaccia copiati da *It Takes Two*.
- Non capire perché si è stati schiacciati.

## Vincoli
- RTX 3060 e 16 GB di RAM: obiettivo 60 immagini al secondo a 1080p.
- La repository è pubblica: i file di Epic (animazioni) **non** ci vanno. Uno script li copia dalla cartella di Unreal sul PC.
- Ogni modello nuovo deve avere una licenza verificata e citata nel README.
- Il pistone occupa tutta la sala: ogni appoggio sta scavato nella parete o nel soffitto.
- Regole e tempi restano in `LogicaCilindro.h`, separati dalla grafica. Le mappe si continuano a generare da script.

## Strade considerate
1. **Cilindro completo (scelta).** Mostra subito se lo stile funziona. Gli altri capitoli aspettano.
2. **Prima solo i movimenti.** Più veloce, ma non dice nulla sull'aspetto.
3. **Prima la grafica ovunque.** Effetto immediato, ma salti e scatti cambieranno gli spazi e si rifarebbe il lavoro.

## In che ordine
1. **Movimenti:** visuale da dietro, corsa, salti e scatto con un personaggio provvisorio.
2. **Sala:** nicchie, foro della candela, pistone, tre riparazioni. → *Tappa: lo provi tu. Si va avanti solo se è divertente.*
3. **Elia:** modello, scheletro, animazioni.
4. **Aspetto:** materiali, colori, luci, effetti.
5. **Suoni e rifinitura:** motore, passi, tre colpi, prestazioni. → *Tappa: capitolo finito.*

## Come capiamo che va bene
- Una prova automatica controlla tempi e regole del pistone.
- Uno script gioca il capitolo dall'inizio al titolo e fotografa i momenti chiave.
- Tu lo finisci senza spiegazioni e hai voglia di rifarlo.

## Decisioni lasciate a chi costruisce
Velocità esatte, giri del pistone per avviamento (oggi quattro in 12 secondi, probabilmente troppo rapidi per scendere a metà strada), distanza della visuale, dimensioni precise delle nicchie, scelta dei suoni liberi.
