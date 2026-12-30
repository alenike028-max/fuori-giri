# L'inizio: officina, trasformazione, aspirazione

Stato: **approvato** (30/12/2026). **Cambiato lo stesso giorno dal proprietario: tutto il gioco è in prima persona**, non più visto da dietro; chiesti anche effetti, regia e passaggi più spettacolari. Le parti segnate *(proposta)* le ha scelte Claude. Movimenti, visuale, Elia e colori-guida sono quelli già approvati nel cilindro.

## Perché
Oggi il gioco parte dentro il motore e non si capisce chi è Elia né come ci è finito. Con questi due capitoli chi lo prova ha una storia con un inizio e una fine: officina, aspirazione, cilindro, titolo. È la demo prevista dal progetto di gioco.

## 1. Officina (3-4 minuti)
Notte, pioggia sulla lamiera. Nessun pericolo, solo curiosità che diventa inquietudine.

1. **Il foglio** sul bancone: «Nessun nome. Nessun numero. Solo "fa un rumore".»
2. **Il ponte:** Elia tiene premuta la leva e la berlina scura scende.
3. **Il cofano** si apre. Si vede il motore.
4. **Candela e bobina:** due controlli con lo stesso gesto della riparazione. Il giocatore impara E prima che serva davvero.
5. **Tre colpi, a motore spento.** Il suono viene da un punto preciso: ci si arriva a orecchio, aiutati da un tremolio della luce.
6. **Il segno giallo** sul blocco motore: è il suo. Toccandolo parte la trasformazione.

Si può girare liberamente e saltare; non ci si può fare male. Un obiettivo alla volta, scritto in alto come nel cilindro.

## 2. La trasformazione (circa 20 secondi, senza stacchi)
In prima persona, come nella sceneggiatura: è il mondo che cresce attorno a Elia.

1. I neon tremano. Un ultimo colpo, poi silenzio.
2. La visuale si stringe su Elia mentre tutto cresce: soffitto e pareti si allontanano, i suoni diventano gravi, il segno giallo diventa un muro.
3. La chiave cade accanto a lui come una trave e suona come una campana.
4. Il condotto comincia a respirare. I trucioli scivolano, poi tocca a lui. Buio.

Dalla seconda volta si può saltare tenendo premuto Invio.
*Come:* nessuno scambio. Gli occhi scendono davvero sul motore dell'officina, a un centimetro dal metallo, e poi dentro il condotto; il capitolo dopo comincia con Elia che riapre gli occhi.

## 3. Aspirazione (4-5 minuti)
Un condotto lungo, azzurro e lucido, che respira. **La trovata del capitolo è il vento:** prima ti ostacola, poi impari a usarlo per volare.

1. **Il filtro.** Una foresta di pieghe di carta. Il condotto aspira a ondate: si sentono arrivare e la polvere corre in avanti un attimo prima. Un salto fatto durante l'ondata è molto più lungo: serve a superare i vuoti tra le pieghe.
2. **Il manicotto strappato.** Dallo strappo nella parete l'aria tira di lato, fuori dal motore. Si avanza di riparo in riparo tra un'ondata e l'altra e si stringono **tre fascette**. Chi viene risucchiato riparte dall'ultimo riparo; le fascette strette restano strette.
3. **Il volo.** Chiuso lo strappo, il vento soffia tutto in avanti e forte: lunghi salti da una costola all'altra del condotto. È la parte liberatoria.
4. **La farfalla.** Un disco d'ottone alto nove metri si apre e si chiude a ogni respiro. Si blocca aperta con un perno (riparazione), poi si passa con uno scatto.
5. **La valvola.** Il vento porta Elia nel cilindro, nella nicchia da cui il capitolo già parte.

Voci di Sara e Bruno, lontane e ovattate, che si sentono (sottotitoli solo se accesi): «La luce era accesa, ma Elia non c'è.»

## Aspetto
- **Officina:** calda sul banco, blu sul ponte, pioggia che luccica dalla porta. Molto più leggibile di oggi, mai accecante.
- **L'auto:** la berlina già presente (licenza MPL 2.0, citata), dipinta di scuro, con il cofano tagliato in Blender perché si apra. Il file modificato resta pubblicabile, come chiede la licenza. Niente BMW.
- **Aspirazione:** azzurro e ghiaccio, ottone sulla farfalla, carta calda nel filtro. Rosso sui guasti, verde su quelli riparati.
- **Suoni** creati da zero: pioggia, neon, leva del ponte, cofano, chiave-campana, respiro del condotto, carta, vento.

## Struttura
- Un solo gioco: schermata iniziale, officina, aspirazione, cilindro, titolo. Il passaggio avviene nel buio, senza schermate di caricamento.
- Nel menu di pausa "Ricomincia" riparte dal capitolo in cui si è. Il gioco ricorda l'ultimo capitolo raggiunto e lo ripropone come "Continua" *(proposta)*.
- Le parti comuni (riparazione, suggerimenti, sottotitoli, suoni, polvere) si estraggono dal cilindro e si riusano. Il cilindro deve comportarsi esattamente come ora.
- Regole e tempi del vento in un file a parte con prova automatica, come `LogicaCilindro.h`.

## I giganti (aggiunto il 30/12/2026, su richiesta del proprietario)
La scena del Banco e dell'Abitacolo torna in ogni capitolo: il gigante lavora, ti nota, si china, prova a prenderti. Non riconosce mai Elia: vede un moscerino, qualcosa che luccica. Non sempre la presa è completa.
- **Officina:** mentre Elia è minuscolo, Bruno si china sul motore e allunga la mano; il condotto lo risucchia un attimo prima.
- **Aspirazione:** Elia arriva svenuto e si riprende piano, si guarda intorno e vede la ventola alle spalle; dopo pochi passi la ventola parte e l'aria a spirale lo butta di qua e di là. Allo strappo c'è Bruno, non Sara: cerca di chiuderlo con le mani, e le dita entrano a ogni ondata. Il riparo salva dal vento e da lui.
- **Cilindro:** dopo l'ultima riparazione si apre il foro della candela, Bruno cerca con la torcia, vede luccicare qualcosa, poi richiude.
- **Altri capitoli:** il gigante arriva insieme a ciascuno. Nei capitoli con l'auto in marcia solo ombre, voci e occhi nello specchietto; Vera solo nei ricordi.

## Azione continua e aspetto (aggiunto il 30/12/2026, su richiesta del proprietario)
- **Niente blocchi e ripartenze.** Chi cade batte sul fondo della scatola del filtro e l'aria lo riporta su in volo; chi esce dallo strappo, o viene preso, e soffiato di nuovo dentro da Bruno; nel cilindro, tra pistone e soffitto, Elia si accuccia da solo nei 150 cm che restano. Si perde tempo, mai il controllo dello sguardo.
- **Quando Bruno guarda da vicino** il viso e nitido e lo sfondo sfocato (`MettiAFuoco`).
- **Condotto modellato** (`crea_condotto.py`): scatola del filtro in carta, soffietto di gomma, collettore d'alluminio, ventola, farfalla, valvola, fondo con foglie e sassolini, vano motore oltre lo strappo. I blocchi semplici restano invisibili, solo per i piedi.
- **Superfici** originali a 2048 punti (`crea_superfici.py`, in `modelli/superfici`) e un solo materiale `M_sala_motore`: spigoli consumati, sporco nelle pieghe.

## Cosa non facciamo ora
Ricordi da raccogliere, voci recitate, scelta dei capitoli, opzioni, la turbina.

## Cosa sarebbe un fallimento
- Un'officina dove si cammina e si legge soltanto, e ci si annoia prima di arrivare al motore.
- Essere trascinati dal vento senza averlo sentito arrivare.
- Una trasformazione che sembra un cambio di livello.
- Rovinare il cilindro già approvato.

## Strade considerate
1. **Prima tutto giocabile con forme semplici, poi l'aspetto (scelta).** Ha funzionato nel cilindro: il divertimento si controlla quando cambiare costa poco.
2. **Un capitolo finito alla volta.** Si vede prima qualcosa di bello, ma vento e trasformazione, i punti più incerti, arrivano tardi.
3. **Usare le mappe attuali così come sono.** Più rapido, ma sono pensate per la prima persona: buie, strette, senza spazio per salti e visuale da dietro.

## In che ordine
1. **Vento e condotto** con forme semplici, poi **officina** con i suoi passaggi sulla mappa attuale. → *Tappa: li provi tu.*
2. **Trasformazione** e collegamento dei tre capitoli. → *Tappa: si gioca dall'inizio al titolo.*
3. **Aspetto** di officina, berlina e condotto. → *Tappa: lo guardi tu.*
4. **Suoni, fluidità, nuovo installer.** → *Tappa: demo finita.*

## Come capiamo che va bene
- Prova automatica sulle regole del vento; le prove del cilindro continuano a passare.
- Uno script gioca tutto, dalla schermata iniziale al titolo, anche nella versione installata.
- 60 immagini al secondo a 1080p sulla RTX 3060.
- Tu lo finisci senza spiegazioni.

## Decisioni lasciate a chi costruisce
Forza e ritmo delle ondate, numero di pieghe e costole, distanza della visuale nell'officina, dove tagliare il cofano.
