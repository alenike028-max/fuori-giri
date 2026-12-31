# Il fanale: progetto del capitolo nuovo

**Stato:** proposta, da approvare. Il codice è una bozza in `Unreal/Strumenti/da_fare/fanale`, fuori dal gioco: non compilato con Unreal, non provato. Mappe, menu ed elenchi non sono stati toccati.

## L'idea in tre righe
Elia arriva dentro un fanale. Davanti alla lampada la sua ombra finisce sulla nebbia della strada, e diventa enorme. Per una volta il gigante è lui: Sara lo vede, Bruno frena, e l'auto si ferma a un metro da un cartello con dei fiori legati.

## Perché qui
- Il fanale non è ancora usato, e si può disegnare bene: metallo lucido, lampada, polvere nella luce.
- **Posto nel cammino:** tra Sospensioni e Parabrezza. Dal passaruota si arriva a piedi dietro il fanale; si esce dal tubo dell'acqua lavavetri, che sale al parabrezza. Si capisce sempre dove si è arrivati.
- **Storia:** i fiori li porta Nina, ogni ottobre. Bruno bussa tre volte sul vetro, come i tre colpi di Elia. Con la luce negli occhi non vede niente: Sara guarda, lui no.

## Una regola sola
**Più Elia è vicino alla lampada, più la sua ombra è grande. Ma lì davanti scotta: basta spostarsi di lato e si raffredda.**

Niente tasti nuovi, niente conto alla rovescia, niente da imparare a memoria. Chi si scotta fa un salto indietro e riprova.

## Cosa si fa, un obiettivo per volta
| | Obiettivo scritto | Cosa succede |
|---|---|---|
| 1 | Stringi la ghiera della lampada | Si sale a gradini fino alla lampada. La luce smette di tremare. |
| 2 | Libera la falena | È in una ragnatela che sbarra la strada. L'ombra della falena sulla nebbia fa capire il gioco delle ombre prima che serva. |
| 3 | Raddrizza il fascio di luce | L'ombra di Elia cade sull'asfalto. Spingendo la vite, si alza davanti ai suoi occhi. |
| 4 | Fai vedere la tua ombra: mettiti davanti alla lampada | Sara grida, Bruno frena. Non si può sbagliare: servono pochi secondi nel posto giusto. |
| 5 | Guarda fuori, oltre il vetro | Il cartello del bivio e i fiori. Parlano Sara, Bruno, Vera ed Elia. |
| 6 | Aspetta: Bruno è sceso | Il suo viso davanti al vetro, abbagliato. Bussa tre volte e se ne va. |
| 7 | Segui il tubo dell'acqua, fino al vetro | Due salti e l'imbocco del tubo. |

Durata stimata: 3-4 minuti. Ogni obiettivo ha già il suo aiuto per chi resta fermo.

## Cosa c'è nella cartella
| File | Cos'è | Verificato |
|---|---|---|
| `LogicaFanale.h` | Regole e misure | Sì: `test/prova_logica_fanale.cpp`, 27 controlli su 27, due compilatori |
| `FanaleGameMode.h/.cpp` | Bozza del capitolo | Solo letto da un compilatore con un Unreal finto. Mai compilato né giocato |
| `crea_fanale.py` | I 19 pezzi, per Blender | Solo eseguito con un Blender finto: nomi, materiali e misure tornano. Mai disegnato |
| `cap_f3.py` | Copione della prova automatica | Giocato nel simulatore: arriva in fondo. Mai nel gioco |

## Battute nuove (23, tutte da registrare)
Finché non si registrano, sono mute.

1. ELIA: Il fanale. Da qui si vede la strada.
2. BRUNO: Il faro balla. Con questa nebbia, poi.
3. BRUNO: Oh. Si è ripreso.
4. SARA: Cos'è quell'ombra, nella nebbia?
5. BRUNO: Una falena. È finita nel fanale.
6. ELIA: Vai. Sei libera.
7. ELIA: Quell'ombra per terra. Sono io.
8. VERA: Da lontano si vedono solo i fari. Mai chi c'è dietro.
9. ELIA: Stavolta sì.
10. SARA: Frena! C'è un uomo!
11. BRUNO: Dove?
12. SARA: Lì. Grande come una casa.
13. BRUNO: È la falena nel fanale.
14. SARA: Le falene non hanno le mani.
15. SARA: E quei fiori?
16. BRUNO: Li lasciano qui, al bivio. Sulla statale non ci si può fermare.
17. VERA: Li porta Nina. Ogni ottobre.
18. ELIA: Adesso ne ha dieci.
19. BRUNO (davanti): Vieni fuori, falena.
20. BRUNO (davanti): Con questa luce negli occhi non vedo niente.
21. ELIA: Tre colpi. Anche lui.
22. BRUNO: Una falena. Te l'avevo detto.
23. ELIA: Il tubo dell'acqua. Sale fino al vetro.

## Se piace: come metterlo nel gioco (sul PC)
1. Spostare `FanaleGameMode.*` e `LogicaFanale.h` in `Unreal/Source/FuoriGiri`, `crea_fanale.py` in `Unreal/Strumenti`, `cap_f3.py` in `Unreal/Strumenti/prova` (e nella copia in `Unreal/Saved/strumenti_prova`). Correggere i percorsi in `test/prova_logica_fanale.cpp`, `test/prova_copioni.py` e `test/prova_pezzi.py`.
2. Creare i pezzi con Blender e guardarli nelle foto, prima di importarli.
3. Aggiungere la famiglia `fanale` a `FAMIGLIE` in `importa_sala.py` e la mappa `f3_fanale` a `DAL_CODICE` in `importa_ambienti.py`, ad `atmosfera.json` e a `MapsToCook`.
4. In `Schizzo.h`: luogo, frase del menu, `Costruiti` da 21 a 22. In `Ricordi.h`: un foglietto.
5. In `SospensioneGameMode.cpp` il passaggio deve portare a `f3_fanale`. L'ultima battuta di Elia lì ("Su, verso il vetro…") va rivista.
6. Registrare le voci.

## Da guardare con gli occhi
- **Le luci:** le ho stimate a tavolino. Devono essere belle e mai accecanti, soprattutto da vicino.
- **Il vetro:** manca un materiale davvero trasparente. Per ora la lente è fatta di cornice, costole e gocce.
- **L'ombra sulla nebbia** è una sagoma nera mossa dal codice, non un'ombra vera: è più sicura, ma va controllato che sembri naturale.
- **Il viso di Bruno** davanti al vetro: distanza e luce.
