# Tutti i capitoli: progetto

Il proprietario ha dato carta bianca il 30/12/2026: si costruisce tutto, poi si rivede insieme. Questo documento dice cosa costruire e perché. La storia resta quella di `sceneggiatura.md`; dove l'ordine cambia, vale questo.

## Perché un ordine nuovo
Il proprietario non vuole cambi di scena a caso: vuole un cammino. Perciò ogni luogo è collegato al successivo da un pezzo che esiste davvero in un'auto. Chi conosce i motori lo riconosce, chi non li conosce capisce comunque di essere passato da una parte all'altra.

| # | Luogo | Da dove si esce verso il prossimo | Regola nuova | Il gigante |
|---|---|---|---|---|
| 1 | Officina | La bocca del condotto risucchia Elia | Riparare | Bruno si china sul motore |
| 2 | Aspirazione | La valvola aperta | Vento a ondate | Bruno chiude lo strappo |
| 3 | Cilindri | Il foro della candela | Il pavimento sale | Bruno guarda con la torcia |
| 4 | Testata | La luce di scarico, giù per la valvola | Punterie che salgono e scendono, due velocità | Sara toglie il tappo dell'olio e versa: una cascata d'oro |
| 5 | Turbina *(spostata)* | Il tubo che riporta l'olio in coppa: esiste davvero | Pale da attraversare a tempo, freddo e rovente | Solo le mani di Bruno sul collettore |
| 6 | Coppa dell'olio | Lo scambiatore, dove l'olio cede calore all'acqua | Il Battito, che ascolta; il magnete | Bruno svita il tappo: il lago si svuota |
| 7 | Raffreddamento | Il termostato si apre e trascina al radiatore | Correnti d'acqua, bolle per respirare | L'occhio di Bruno nella vaschetta |
| 8 | Ventola | Il tubicino della benzina, sotto l'auto | Colonne d'aria che sollevano | Sara tiene una striscia di carta davanti alla ventola |
| 9 | Serbatoio | Il cavo della pompa | Buio totale, si sente e non si vede | La pistola della pompa, il tappo che si apre come un sole |
| 10 | Impianto elettrico | Il cavo dell'altoparlante | Piste accese e spente | Le dita di Bruno tolgono i fusibili uno a uno |
| 11 | Radio *(nuova)* | Il segnale: si entra nella canzone di Vera | Il ritmo muove il mondo; la manopola lo ruota | Bruno gira la manopola |
| 12 | La notte | Il guardrail si apre su un banco da lavoro | Il tempo va avanti solo se ci si muove | Vera nello specchietto |
| 13 | Il banco | La cornetta del telefono | Un'ombra ripete i passi già fatti | L'Elia di allora, enorme |
| 14 | Abitacolo | La cuffia della leva del cambio | Nascondersi, farsi sentire | Bruno e Sara, davanti, a figura intera |
| 15 | Cambio | Il semiasse, fino alla ruota | Ingranaggi che si invertono a ogni marcia | Ombre e voci: l'auto è in strada |
| 16 | Freni | La mozza, poi su per il passaruota | Il disco trascina e diventa rovente | Il piede di Bruno sul pedale |
| 17 | Parabrezza *(nuovo)* | Lo scolo dell'acqua, dentro il carter | Pioggia e tergicristalli; ci si aggrappa | Bruno e Sara dietro il vetro, in marcia |
| 18 | Distribuzione | La cinghia porta in cima | Curve, frenate, accelerate inclinano il mondo | Le voci annunciano dove cadrà il mondo |
| 19 | Il bullone, e i tre finali | | La scelta | Sara richiude il cofano |

Il **Parabrezza** serve alla storia: Sara ha appena letto BULLONE sul vetro e nessuno le crede; qui è lei che, dal posto del passeggero, vede qualcosa di vivo tra le gocce. È anche l'unico momento all'aperto prima del finale.

## I passaggi (uguali per tutti)
1. **Si cammina verso il prossimo luogo.** Un cunicolo con i materiali del luogo che si lascia; in fondo c'è un bordo da scavalcare, con la luce e il suono di quello che viene.
2. **Si passa a mano.** Elia afferra il bordo con due mani e ci si infila: è buio perché è stretto, non perché lo schermo si spegne.
3. **Lo schizzo.** Nel buio appare il disegno a penna dell'auto, fatto come la sua scheda di lavoro: una linea d'inchiostro va dal luogo di prima a quello nuovo e ne scrive il nome. Dura due o tre secondi e copre il caricamento.
4. **Si esce camminando**, dallo stesso bordo visto dall'altra parte.

Mai: vista che si avvita, schermo che si deforma, luoghi che compaiono senza che ci si sia arrivati.

Eccezione voluta: tra officina e condotto Elia viene risucchiato e sviene. Lo sguardo resta dritto; poi lo schizzo, poi il risveglio.

## Cosa deve avere ogni capitolo
- Un'immagine che si ricorda, visibile entro dieci secondi dall'arrivo.
- Una regola sola, insegnata senza parole in un posto sicuro, poi complicata due volte.
- Tre riparazioni con gesti diversi, non sempre la chiave.
- Un momento con il gigante, che per lui ha un senso normale.
- Un ricordo della storia, e un silenzio.
- Un fondo vero dove si cade, e un modo di tornare su senza ripartire.
- Materiali da motore vero, luce motivata da qualcosa che si vede, tre piani di profondità.
- Da quattro a sei minuti.

## Le voci
| Chi | Come si sente |
|---|---|
| Elia | Vicinissimo, caldo, quasi pensato |
| Bruno e Sara fuori | Altre voci, ovattate dal metallo, con una direzione |
| Chi ha il viso davanti | Piena, grave, enorme; il respiro muove l'aria |
| Vera | Vicina ma in una stanza che non c'è più |
| Radio | Un altoparlante piccolo e lontano |

## Come si costruisce
- `CapitoloGameMode` resta la base. Ci entrano le parti che servono a più luoghi: passaggio, schizzo, piattaforme mobili, correnti, zone che fanno male, ricordi.
- Ogni luogo ha un suo file C++ e uno script Blender per i pezzi, con le superfici comuni.
- Le regole con dei tempi stanno in un file a parte con una prova automatica, come cilindro e vento.
- Uno script gioca ogni capitolo dall'inizio alla fine e scatta le foto. Un capitolo è finito solo quando lo script lo finisce e le foto sono state guardate.

## Ordine di lavoro
1. Voci, corpo, passaggi, pistoni nei primi tre capitoli.
2. Dal 4 al 9, seguendo la strada.
3. Dal 10 al 14.
4. Dal 15 al 19 e i finali.
5. Partita intera, fluidità, installer nuovo.

## Cosa sarebbe un fallimento
- Capitoli che si somigliano: stessa stanza con un altro colore.
- Un gigante che compare perché deve, e non perché sta lavorando.
- Aggiungere quantità e perdere la cura dei primi tre.

## Strade considerate
1. **Un luogo finito alla volta, nell'ordine del cammino (scelta).** Ogni passaggio si prova appena esiste.
2. Tutti i luoghi grezzi, poi l'aspetto. Più veloce all'inizio, ma il proprietario guarda soprattutto la cura.
3. Un unico mondo senza caricamenti. Il più bello sulla carta; con 16 GB di memoria e venti luoghi è un rischio inutile, visto che lo schizzo copre bene il cambio.
