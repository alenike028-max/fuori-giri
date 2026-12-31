# Lavoro nel cloud, 31/12/2026

Ramo: `cloud/controlli-e-capitolo-nuovo`, partito da `d891769`. Nessun altro ramo è stato toccato.

**Da sapere prima di tutto.** Nel cloud non c'è Unreal. Ogni modifica al gioco qui sotto è **non compilata, non provata**. Dove c'è scritto "verificato", è spiegato con cosa.

## In breve
- I tre blocchi delle prove automatiche (Turbina, Raffreddamento, Testata) erano **errori dei copioni, non del gioco**. Copioni corretti.
- Rileggendo i capitoli ho trovato e corretto alcuni errori veri. I più seri: nella Notte due compiti si scambiavano testi e battute; nel Finale A lo schermo diventava nero prima della voce di Vera; in tre capitoli chi cadeva alla fine restava intrappolato.
- Ogni compito ha un aiuto che dice dove andare e cosa fare. La vaschetta che si scalda ora è spiegata.
- C'è un capitolo nuovo in bozza, **Il fanale**, da approvare.

## 1. Prove senza Unreal
| Prova | Esito |
|---|---|
| `test/prova_import_unreal.py` | Passa: 416 file, 24 mappe, 2 avvisi |
| Le 7 prove `test/prova_logica_*.cpp` che c'erano già | Tutte passate, con due compilatori (g++ e clang++) |
| `test/prova_logica_fanale.cpp` (nuova) | 27 controlli su 27, con entrambi |

I due avvisi non bloccano: manca `vera_auto.fbx`, e si usa la coupé; in `a1_dyn_motore` lo slot 8 non trova il suo materiale.

**Prove nuove**, utili anche sul PC prima di aprire Unreal:
- `test/prova_copioni.py`: gioca alcuni copioni in un mondo semplificato, in pochi secondi.
- `test/finto_unreal/prova.sh`: fa leggere tutti i capitoli a un compilatore, con un Unreal finto. Trova errori di scrittura, non sostituisce la compilazione vera. Oggi: 25 file su 25 senza errori.
- `test/prova_pezzi.py`: esegue uno script di Blender con un Blender finto e controlla nomi, materiali e misure. Capisce il fanale e gli script semplici; con altri si ferma (per esempio `crea_turbina.py`).

## 2. I tre punti in cui la prova si fermava
In tutti e tre sbagliava il copione. Verificato nel simulatore: i copioni vecchi falliscono, quelli corretti arrivano in fondo. **Da rigiocare nel gioco vero.**

- **Turbina** (`cap_e1.py`): lo sbarramento si apre solo quando le voci finiscono, circa 12 secondi dopo la riparazione. Il copione non aspettava, e il vento teneva Elia fermo a x 2714.
- **Raffreddamento** (`cap_a5.py`): il copione aspettava fuori dai ripari, e l'ondata riportava Elia indietro.
- **Testata** (`cap_c1.py`): il copione saltava contro lo sbarramento ancora chiuso, finiva i tentativi e poi si incastrava contro un cavalletto.

Ho aggiunto a `giocatore.py` il comando `zitti()`, che aspetta la fine delle voci. **Sul PC:** le copie in `Unreal/Saved/strumenti_prova` vanno aggiornate da `Unreal/Strumenti/prova`.

Nella Turbina ho corretto anche due cose nel gioco: chi si scotta accanto alla fascetta torna sull'ultimo scudo, e non all'inizio; davanti a uno sbarramento già sistemato si legge "ascolta" (`TurbinaGameMode.cpp`, `CapitoloGameMode.cpp`).

## 3. Rilettura dei capitoli
Riletti tutti. L'Officina solo in parte: obiettivi e aiuti. Nessun puntatore nullo pericoloso trovato.

| Dove | Cosa non andava | Correzione |
|---|---|---|
| Notte (`NotteGameMode`) | Testi e battute del dado e del finestrino erano scambiati, e una battuta non si sentiva mai | Ognuno ha i suoi. Nuovo obiettivo per attraversare il vuoto |
| Finale A (`FinaleGameMode`, `cap_fa.py`) | Lo schermo diventava nero prima della voce di Vera (tempi calcolati) | L'auto parte dopo le voci. Copione allungato a 32 secondi |
| Finale A (`CapitoloGameMode`) | Compariva un foglietto che non si poteva prendere | Tolto |
| Cilindro, Impianto, Radio | Chi cadeva dopo l'ultima riparazione restava intrappolato | Ora viene riportato su |
| Tutti (`CapitoloGameMode`) | Un obiettivo già fatto restava scritto; a volte mancavano gli aiuti del compito | Corretto |
| Abitacolo | Dopo la radio c'erano due obiettivi in uno; chi veniva preso poteva tornare dentro un oggetto | Prima "Nasconditi dietro la radio", poi "Premi le quattro frecce". Si torna sul pavimento |
| Sospensioni | Dopo la sosta la prima buca arrivava senza avviso a voce | L'avviso torna |
| Menu (`Schizzo.h`) | 19 frasi per 21 luoghi: dal Blocchetto in poi erano sbagliate | Aggiunte le due che mancavano |

## 4. Aiuti
- **Raffreddamento, seconda vaschetta** (`RaffreddamentoGameMode.cpp`). Il senso è questo: una valvola chiude il tubo, il caldo la apre, e intanto si aspetta dove c'è aria. Ora l'obiettivo è "Aspetta nel tubo che l'acqua si scaldi", poi "La valvola è aperta: vai in fondo al tubo". Una scritta lo spiega subito, senza aspettare che uno resti fermo.
- **Aiuti completati** in Aspirazione, Banco, Blocchetto, Cambio, Cilindro, Distribuzione, Impianto, Notte, Parabrezza, Serbatoio, Testata, Turbina e Ventola: dicono dove andare e quando tenere premuto E.
- Nel Cilindro l'aiuto mandava dalla parte sbagliata: il vapore è a sinistra, non a destra.

## 5. Capitolo nuovo: Il fanale
Progetto in `2026-12-31-capitolo-fanale-design.md`, bozza in `Unreal/Strumenti/da_fare/fanale`. Non è in mappe, menu o elenchi: il gioco di oggi non cambia.

Verificato: le regole (27 controlli), il copione nel simulatore, nomi e misure dei pezzi con un Blender finto. **Mai visto:** pezzi, luci, vetro, ombra, viso di Bruno.

## Battute
- **Capitoli esistenti:** nessuna battuta aggiunta o cambiata. Sono cambiati solo obiettivi, aiuti e una frase del menu per due luoghi. Le voci già registrate vanno bene.
- **Fanale:** 23 battute nuove, elencate nel suo progetto. Da registrare solo se il capitolo piace.

## Da fare sul PC, in ordine
1. Compilare.
2. Aggiornare le copie dei copioni in `Unreal/Saved/strumenti_prova`.
3. Rigiocare `e1`, `a5`, `c1`, poi `fa` e la Notte: sono i punti più cambiati.
4. Provare a mano: cadere dopo l'ultima riparazione in Cilindro, Impianto e Radio; farsi prendere nell'Abitacolo; la prima buca dopo la sosta nelle Sospensioni.
5. Guardare le frasi del menu, dal Blocchetto in poi.
6. Leggere la vaschetta che si scalda come se fosse la prima volta: si capisce?

## Dubbi lasciati aperti (niente di applicato)
- **Turbina:** il vento spinge giù dagli scudi chi sta fermo 3-4 secondi, mentre l'aiuto dice di aspettare proprio lì. Proposta: niente vento sopra gli scudi.
- **Impianto:** i vuoti sono di 5 metri. Forse un doppio salto di corsa li supera senza usare il ponte.
- **Testata:** chi cade tra x 2200 e 2500 torna al cavalletto prima, un po' lontano.
- **Abitacolo:** il motore parte mentre Bruno sta ancora parlando.
- **Sospensioni:** la luce sul viso di Bruno resta accesa dopo che se n'è andato.
- **Distribuzione:** se qualcuno sta parlando, la curva arriva senza avviso a voce.
- **Ventola:** dopo la foglia l'obiettivo sparisce per un momento, finché non si accende quello della staffa.
- **Bullone, e i guasti che si accendono in un certo luogo:** il compito nuovo può comparire mentre qualcuno parla ancora.
