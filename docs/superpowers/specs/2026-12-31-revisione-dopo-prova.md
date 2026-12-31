# Revisione dopo la prima prova completa del proprietario (31/12/2026)

Il proprietario ha giocato tutti i capitoli con l'installer del 31/12 (00:43). Queste sono le sue richieste. Vuole che il lavoro prosegua in autonomia.
Spuntare le voci fatte, con commit e push frequenti sul ramo di lavoro.

**31/12 mattina:** il proprietario e fuori e non vuole domande: "fai tutto da solo, fai tutto completamente ed esagera". Opus 5.6, impegno massimo.
**Lavoro in corso (31/12, dalle 13:05):** ci lavora la sessione avviata in automatico ("A Quarter Turn: riprendi il lavoro"). Il codice e gia tornato tutto in `Unreal/Source/FuoriGiri`; gli script di prova stanno in `Unreal/Saved/strumenti_prova` e non usano piu cartelle temporanee. Un'altra sessione non tocchi gli stessi file finche questa e attiva.

## Regole per tutto il gioco
- [x] **Una cosa per volta.** (Fatto il 31/12: `Adesso`, `Compito`, `Sbarra` in `CapitoloGameMode`; tutti i capitoli convertiti. Da riguardare quando Banco, Parabrezza e Notte saranno rifatti.) Si vede solo l'obiettivo da fare adesso, mai quelli dopo. Chi corre non deve saltare eventi, dialoghi o scene: ogni passo si apre solo quando il precedente e finito (varchi chiusi, riparazioni e inviti spenti finche non tocca a loro).
- [x] **Entrate e uscite.** (Fatto il 31/12: la parete passava dentro il cunicolo in dieci capitoli. Ora `ApriParete` la ritaglia con i materiali `MI_<nome>_foro`, il bordo compare da solo se manca, il cunicolo curva con la luce in fondo.) Il cunicolo in cui ci si infila piace. A volte pero la cavita e coperta da materiali o da altri pezzi: controllare ogni varco, che si veda bene e sia libero.
- [ ] **Corpo di Elia.** (31/12: ora si mette davanti al pezzo, si china o si allunga alla sua altezza; da riguardare nelle foto di `visita.ps1`.) In certi punti il braccio si gira o si muove male: controllare tutti i gesti in ogni capitolo e raddrizzarli.
- [x] **Suggerimenti nel menu.** (Fatto il 31/12: pagina "Suggerimenti" nella pausa, da uno a tre per ogni compito, in tutti i capitoli.) Una sezione da aprire quando si vuole, con che cosa fare in quel momento. Ogni tanto se ne puo avere uno nuovo. Base gia pronta: `AggiornaAiuto` in `CapitoloGameMode.cpp`, da completare per tutti i capitoli.
- [x] **Menu piu esagerato (31/12 mattina).** (Fatto: ripresa viva dell'officina, contagiri, bullone che fa un quarto di giro, temporale, tre colpi.) Quello di adesso gli piace molto: tenerne l'identita, ma renderlo molto piu spettacolare e particolare.
- [ ] Controllo generale di tutti gli elementi; ambiente grafico bello e curato.
- [ ] **Grafica, ambiente ed effetti (31/12, 13:34, parole sue):** "vorrei migliorare certi punti come la grafica, l'ambiente circostante e tutto... piu dettagliato, con piu realismo e con piu effetti visivi e ambientali. Con anche le texture migliorate." Ha la precedenza. Da togliere: riflessi bianchi che bruciano (anche sulle mani), macchie sfocate da vicino (serve grana fine), fondali vuoti a tinta unita, forme sfaccettate in primo piano, lo stesso pezzo di rame da riparare ovunque, aria ferma. Riferimento: l'Aspirazione. Prima quello che vale per tutti (materiali, luci, aria), poi un capitolo per volta. Nessun download nuovo.
- [ ] **Giganti piu umani e occhio in alto (31/12, 13:58, parole sue):** "rendere umano il movimento delle persone quando sono enormi... movimenti piu tranquilli, piuttosto che uno che si abbassa diretto e allunga la mano. Come anche sulla scrivania. Metti in alto un occhio per far vedere quando mi sta osservando e quando cerca di prendermi... si avvicina con l'occhio per vedere che cosa e." Scritto dall'altra sessione (`consegna3`: `LogicaMovenze.h`, `OcchioInAlto.inl`, `Gigante`, `Attenzione()`), unito alle 14:11; da compilare e guardare in gioco.
- [ ] **Voci piu umane e bocche che si muovono (31/12):** 292 battute rifatte dall'altra sessione e importate alle 16:26; il proprietario ha ascoltato quelle dei finali e gli piacciono ("Si, mi convincono"). La regia sta in `Unreal/Strumenti/voci`: una battuta nuova si aggiunge a `regia.txt` e si registra con `recita.py` (vedi il suo LEGGIMI). Il nome del file nasce dal testo: cambiare una battuta la rende muta. Restano da controllare volumi ed equilibrio nel gioco. La musica della radio e gia unita (Kevin MacLeod, CC BY 4.0, scaricata con il suo si).

## Capitolo per capitolo
- [x] **Officina:** (provata nelle foto del 31/12, 14:04, mancano solo le voci nuove. 31/12: bracci, carrelli e fondo dell'auto da `crea_ponte.py` salgono con lei; parete dei ricordi da `crea_foto.py`, `crea_ricordi.ps1`, `crea_ricordi.py`; da provare in gioco e generare le tre battute nuove.) l'auto e in alto ma i bracci del ponte restano in basso: devono salire con lei e toccarla. Piu dettagli che raccontino la storia a chi arriva senza saperla: oggetti in giro, foto di quella macchina, lui che ha vinto qualcosa con quella macchina.
- [ ] **Aspirazione (reazione):** piace. Vale la regola di una cosa per volta.
- [ ] **Cilindro (pistone):** va bene; correggere entrata e uscita.
- [ ] **Scarico (Turbina):** piace; migliorare estetica e grafica.
- [ ] **Olio (Coppa):** piace; olio piu realistico, luogo e senso piu particolari.
- [ ] **Acqua (Raffreddamento):** acqua e sporco diversi e piu veri. L'altra vaschetta, dove si salta di la e si scalda, non si capisce: rendere chiaro cosa succede e cosa fare.
- [ ] **Aria (Ventola):** piace. **Fusibili (Impianto):** piace. **Benzina (Serbatoio):** piace.
- [ ] **Radio:** musica vera, scaricata, senza diritti, che si senta nello spazio e suoni bene. Prima di scaricare dire brano, sito, licenza e peso e avere il suo si.
- [ ] **Sogno (La notte):** piacciono il rallentatore e gli elementi. Molto piu realistico, estetico e particolare, piu dettagli, effetti molto piu esagerati. Piu presenza del sogno nel gioco: la storia gli piace, va spinta e continuata.
- [ ] **Banco:** ombra e righello in bilico sono macchinosi e difficili: toglierli. Banco molto piu largo e con piu elementi. Il gigante non va diretto: si avvicina, guarda, prova a prenderlo anche sbattendo giu un attrezzo; il colpo fa rimbalzare Elia sulla scrivania, con rumore. Molto movimento, effetti visivi e d'ambiente, in parte gli stessi del sogno.
- [ ] **Abitacolo (sotto i sedili):** non gli e rimasto in mente: rivederlo meglio.
- [ ] **Cambio:** piace molto; un passaggio per volta prima di passare al successivo.
- [ ] **Freni:** piace molto. (Nostro: il disco abbaglia quando Bruno frena.)
- [ ] **Parabrezza (tergicristallo):** non si capisce e non piace, nemmeno come finisce: ripensarlo.

## Avanti
- [ ] Piu capitoli, con altri componenti dell'auto, e molti piu dettagli dell'auto.
- [ ] Distribuzione, Il bullone e i tre finali. (31/12, 14:32: scritti e compilati. `DistribuzioneGameMode`; `BulloneGameMode`: scappare dallo scarico, stringere e andarsene zitto, stringere e togliere la propria riga gialla; `FinaleGameMode` per i finali a e c sulla statale, `AggiornaFinale` in `OfficinaGameMode` per il b. Pezzi `crea_distribuzione.py`, `crea_bullone.py`. Da provare in gioco; voci nuove da generare.)

## Ordine di lavoro
1. Una cosa per volta, varchi liberi, gesti di Elia (toccano ogni capitolo).
2. Officina: ponte e storia.
3. Banco e Parabrezza da ripensare; poi Notte, vaschetta dell'acqua, Abitacolo.
4. Suggerimenti nel menu, olio, acqua, scarico, musica della radio.
5. Installer nuovo; poi Distribuzione, finali e capitoli in piu.

L'installer con menu nuovo e porta (commit e450ccd) non e stato completato: il PC e stato spento. Le correzioni al menu sono compilate ma da riguardare con `-menuprova`.

## Appunti di lavoro (31/12 pomeriggio)
- **Prove:** `Unreal/Saved/strumenti_prova/visita.ps1 "a2 a3 ..."` percorre i capitoli da solo e fotografa arrivi, gesti e uscite (`Saved/Visita/insieme_<cap>.png`). `importa_e_visita.ps1 -pezzi "..." -materiali "motore mondo" -capitoli "..."` compila, importa e prova. `rifai_pezzi.sh` rifa i pezzi di Blender. `SKM_Elia.fbx` in quella cartella serve a `crea_foto.py`.
- **Voci nuove da generare** (poi `crea_voci.py`, `genera_voci.py`, `crea_voci.py`): le tre dell'officina davanti a fotografia, ritaglio, calendario; quelle del Banco e del Parabrezza rifatti.
- **Banco, progetto nuovo:** banco lungo 96 metri e profondo 45 (oggi 60 x 18). Niente ombra ne righello. L'Elia di allora cammina lungo il banco, nota, si china a guardare, alza un martello e lo sbatte: tutto rimbalza, anche Elia, che vola via e atterra. Chi sta fermo o al riparo non viene visto. Tre compiti: spingere la dinamometrica fuori dalla custodia, strappare il filo della lampada, sollevare la cornetta. Oggetti che si alzano e galleggiano quando parla Vera, come nel sogno. Tra gli oggetti la fotografia della vittoria.
- **Storia aggiunta:** la macchina sul ponte e quella con cui Elia vinse la Salita del Passo; la vendette con il suo segno giallo. Il calendario e fermo al 24 ottobre di tre anni fa, "macchina scura: consegna".

### Stato alla chiusura del PC (31/12, sera): si riparte da qui
**Installer:** `AQuarterTurn_Setup.exe` (15:33) ha 19 capitoli; non ha voci nuove, sospensioni, blocchetto, ricordi, interno dell'auto, suoni che si abbassano. Va rifatto (`finale.ps1`) quando le prove passano.
**Tutto compila** (ultima compilazione 18:23, consegne 1-7 dentro). **Da reimportare:** famiglia `vetro` (volante e plancia della consegna 7) e materiale `goccia` (schiarito): l'importazione delle 18:23 potrebbe essere stata interrotta a meta, rifarla.
**Da provare in gioco:** `d5_sospensioni` (Freni -> d5 -> Parabrezza; molla girata di 200 gradi, filo piu largo), `d6_blocchetto` (Banco -> d6 -> Abitacolo), 19 foglietti (`Ricordi.h`), mano di Bruno sul volante, Sara che si sporge, ambiente che si abbassa quando parlano, gocce, Abitacolo rifatto, Banco fino al passaggio.
**Prove automatiche:** Notte, Cambio e Freni arrivano al capitolo dopo. Gli altri vanno rigiocati: gli errori "riparato" del giro delle 17:43 erano del copione, ora `tieni` e `ripara` usano `RiparatiProva()`. Sospetti veri: Turbina (fascetta, fermo a x 2714 davanti allo sbarramento), Raffreddamento (la corrente riporta indietro), Testata (canalina).
**Ombre a scalini:** risolte nell'esperimento (`om_*.png`); impostazioni in `DefaultEngine.ini`, sezione `[SystemSettings]`. Da confermare in Abitacolo e Parabrezza, e misurare la fluidita.
**PC:** si e spento di colpo alle 16:31 (quinta volta da agosto): salvare spesso, un Unreal per volta, prove a 60 fps.

**Comando per ripartire** (compila, importa, rigioca tutto, circa un'ora):
`Unreal/Saved/strumenti_prova/catena_sera.ps1 -pezzi "vetro" -materiali "goccia" -gioca "d5:d5_sospensioni d6:d6_blocchetto f2:f2_parabrezza d4:d4_il_banco c4:c4_abitacolo e1:e1_turbina a5:a5_raffreddamento c1:c1_testata a4:a4_coppa_dell_olio d3:d3_ventola c2:c2_serbatoio a6:a6_impianto_elettrico f1:f1_radio d1:d1_cambio d2:d2_freni a3:a3_cilindri"`
**Poi:** 1) correggere quello che non passa. 2) installer completo (`finale.ps1`) e autoprova di 21 capitoli. 3) spuntare le voci di questo documento. 4) README con foto della versione Unreal. 5) `CLAUDE.md` va aggiornato solo con il si del proprietario.
**Pesi:** 16 GB di memoria: mai due Unreal insieme.
