# Revisione dopo la prima prova completa del proprietario (31/12/2026)

Il proprietario ha giocato tutti i capitoli con l'installer del 31/12 (00:43). Queste sono le sue richieste. Vuole che il lavoro prosegua in autonomia.
Spuntare le voci fatte, con commit e push frequenti sul ramo di lavoro.

**31/12 mattina:** il proprietario e fuori e non vuole domande: "fai tutto da solo, fai tutto completamente ed esagera". Opus 5.6, impegno massimo.
**Lavoro in corso (31/12, dalle 13:05):** ci lavora la sessione avviata in automatico ("A Quarter Turn: riprendi il lavoro"). Il codice e gia tornato tutto in `Unreal/Source/FuoriGiri`; gli script di prova stanno in `Unreal/Saved/strumenti_prova` e non usano piu cartelle temporanee. Un'altra sessione non tocchi gli stessi file finche questa e attiva.

## Regole per tutto il gioco
- [ ] **Una cosa per volta.** Si vede solo l'obiettivo da fare adesso, mai quelli dopo. Chi corre non deve saltare eventi, dialoghi o scene: ogni passo si apre solo quando il precedente e finito (varchi chiusi, riparazioni e inviti spenti finche non tocca a loro).
- [ ] **Entrate e uscite.** Il cunicolo in cui ci si infila piace. A volte pero la cavita e coperta da materiali o da altri pezzi: controllare ogni varco, che si veda bene e sia libero.
- [ ] **Corpo di Elia.** In certi punti il braccio si gira o si muove male: controllare tutti i gesti in ogni capitolo e raddrizzarli.
- [ ] **Suggerimenti nel menu.** Una sezione da aprire quando si vuole, con che cosa fare in quel momento. Ogni tanto se ne puo avere uno nuovo. Base gia pronta: `AggiornaAiuto` in `CapitoloGameMode.cpp`, da completare per tutti i capitoli.
- [ ] **Menu piu esagerato (31/12 mattina).** Quello di adesso gli piace molto: tenerne l'identita, ma renderlo molto piu spettacolare e particolare.
- [ ] Controllo generale di tutti gli elementi; ambiente grafico bello e curato.

## Capitolo per capitolo
- [ ] **Officina:** l'auto e in alto ma i bracci del ponte restano in basso: devono salire con lei e toccarla. Piu dettagli che raccontino la storia a chi arriva senza saperla: oggetti in giro, foto di quella macchina, lui che ha vinto qualcosa con quella macchina.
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
- [ ] Distribuzione (`Unreal/Strumenti/da_fare/distribuzione`), Il bullone e i tre finali.

## Ordine di lavoro
1. Una cosa per volta, varchi liberi, gesti di Elia (toccano ogni capitolo).
2. Officina: ponte e storia.
3. Banco e Parabrezza da ripensare; poi Notte, vaschetta dell'acqua, Abitacolo.
4. Suggerimenti nel menu, olio, acqua, scarico, musica della radio.
5. Installer nuovo; poi Distribuzione, finali e capitoli in piu.

L'installer con menu nuovo e porta (commit e450ccd) non e stato completato: il PC e stato spento. Le correzioni al menu sono compilate ma da riguardare con `-menuprova`.
