# Cilindro avventura, tappa 1: movimenti e sala

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Un cilindro giocabile dall'inizio al titolo, visto da dietro, con forme semplici, da far provare.

**Architecture:** Le regole restano in `LogicaCilindro.h` (C++ puro). `AEliaCharacter` contiene visuale e movimenti; `ACilindroGameMode` costruisce la sala e dirige la scena. Il manichino di Epic è provvisorio, copiato da uno script e mai messo in Git.

**Tech Stack:** Unreal 5.9 C++, Python, cl.exe.

**Spec:** docs/superpowers/specs/2026-12-30-cilindro-avventura-design.md

## Global Constraints
- Si gioca da soli; testi e nomi del codice in italiano.
- Nessun conto alla rovescia sullo schermo. Avviso di 8 secondi.
- File di Epic fuori da Git. Mappe generate solo da script.
- Appoggi solo scavati nella parete o nel soffitto (raggio pistone 1000 cm).
- Commit solo quando lo chiede il proprietario.

## Review Focus
- Salto premuto un attimo dopo il bordo: deve partire lo stesso, e resta il doppio salto (Task 2).
- Scatto ripetuto in aria: uno solo finché non si tocca terra (Task 2).
- Schiacciato mentre si è sotto il foro o già nella camera della candela: non deve succedere (Task 1).
- Nicchia mancata al primo giro: al successivo si può riprovare (Task 1, il pistone torna sempre a zero).
- Manichino di Epic non copiato: il gioco parte comunque, con una sagoma semplice (Task 2).

### Task 1: Regole del pistone
**Files:** Modify `Unreal/Source/FuoriGiri/LogicaCilindro.h`; Test `test/prova_logica_cilindro.cpp`
**Produces:** `RaggioForo = 200`, `SpessoreTestata = 50`, `AltezzaNicchiaAlta = 450`, `GiriPerAvviamento = 2`, `DurataCalma = 16`, `bool Schiacciato(float Distanza, float AltezzaPiano, float AltezzaPersona, float Piedi)`
- [x] Prova: pistone a 0 all'inizio e alla fine, massimo circa 1000; velocità sotto 500 cm/s al primo passaggio a 450; schiacciato a 980 fuori dal foro; salvo sotto il foro, in nicchia e nella camera
- [x] Vederla fallire, scrivere le regole, vederla passare

### Task 2: Elia da dietro
**Files:** Modify `EliaCharacter.h/.cpp`, `Config/DefaultInput.ini`, `.gitignore`, `Compila_e_apri.bat` (copia il manichino)
**Produces:** `void VistaLarga(bool)`, `bool StaRiparando() const`
- [x] Corsa 650 cm/s, doppio salto a 250 cm, scatto di circa 270 cm con pausa 0,5 s, tolleranza salto 0,15 s prima e dopo
- [x] Tastiera e controller come da progetto
- [x] Compila; misure verificate in gioco nel Task 4

### Task 3: Sala
**Files:** Modify `CilindroGameMode.h/.cpp`
- [x] Nicchia sicura (0°), guasto 1 a terra (90°), guasto 2 a 450 cm (circa 214°), guasto 3 nella camera sopra il foro
- [x] Visuale larga durante l'effetto; messaggio di schiacciamento che spiega cosa fare

### Task 4: Prova completa
- [x] Uno script misura salto, salto in ritardo e scatto, poi finisce il capitolo salendo davvero sul pistone
- [x] Guardare le immagini, correggere, lasciar provare il proprietario
