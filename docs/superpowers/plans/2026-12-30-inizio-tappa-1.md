# Inizio, tappa 1: vento e officina giocabili

**Goal:** Officina e aspirazione giocabili con forme semplici, collegate al cilindro, da far provare.

**Architecture:** `ACapitoloGameMode` raccoglie le parti comuni (riparazioni, testi, forme, buio, passaggio di mappa); cilindro, aspirazione e officina ne ereditano. Le regole del vento stanno in `LogicaVento.h` (C++ puro, provato fuori da Unreal).

**Tech Stack:** Unreal 5.9 C++, Python, cl.exe.

**Spec:** docs/superpowers/specs/2026-12-30-inizio-officina-aspirazione-design.md

## Global Constraints
- Testi e nomi in italiano. Un obiettivo alla volta, in alto. Nessun conto alla rovescia.
- Il cilindro si comporta esattamente come ora.
- L'ondata si annuncia sempre prima (suono e polvere). Chi cade o viene risucchiato riparte dall'ultimo riparo; le riparazioni restano.
- Mappe generate solo da script. File di Epic fuori da Git. Commit solo su richiesta.

## Review Focus
- Vuoto del filtro superabile senza vento: la trovata salterebbe (Task 1, distanza simulata).
- Riparare mentre arriva l'ondata: il gesto si interrompe, il progresso resta (Task 3).
- Scatto dentro l'ondata: non deve annullare il vento (Task 3).
- Caduta prima di toccare il primo riparo: si riparte dall'inizio, mai nel vuoto (Task 3).
- Officina: premere E lontano dall'obiettivo, o su quello successivo, non fa nulla (Task 4).

### Task 1: Regole del vento
**Files:** Create `LogicaVento.h`, `test/prova_logica_vento.cpp`
**Produces:** `Vento::Respiro{Avanza(float), Forza(), Corrente}`, `Vento::Ritmo`, `Vento::DistanzaSalto(float VelVento)`, misure del condotto
- [ ] Prove: avviso sempre prima dell'ondata; forza 0 fuori dall'ondata; vuoti del filtro e del volo tra salto senza e con vento; tempo di calma sufficiente tra due ripari

### Task 2: Parti comuni
**Files:** Create `CapitoloGameMode.h/.cpp`; Modify cilindro, HUD, controller
**Produces:** `Punto(Dove, Uscita, Durata, Invito, bGesto)`, `virtual bool Attivo(int32)`, `virtual void Riparato(int32)`, `VaiA(Mappa)`
- [ ] Il cilindro giocato dallo script dà gli stessi esiti di prima

### Task 3: Aspirazione
**Files:** Create `AspirazioneGameMode.h/.cpp`; Modify `EliaCharacter` (`Vento(Aria, Terra)`), importatore (mappa a2 vuota)
- [ ] Filtro, strappo con tre fascette, volo, farfalla con perno, valvola verso il cilindro

### Task 4: Officina
**Files:** Create `OfficinaGameMode.h/.cpp`; Modify importatore (modalità della mappa a1)
- [ ] Foglio, leva e ponte, cofano, candela, bobina, tre colpi a orecchio, segno, buio, aspirazione

### Task 5: Prova completa
- [ ] Uno script gioca officina e aspirazione muovendosi davvero; il cilindro viene rigiocato
- [ ] Guardare le immagini, correggere, far provare
