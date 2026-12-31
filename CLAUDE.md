# Fuori Giri: istruzioni per Claude

Gioco narrativo in Unreal Engine 5, per Windows, destinato a un portfolio. Rispondi in italiano, con parole semplici: chi guida il progetto non è programmatore.

## Stato
- Il gioco completo (17 capitoli, 3 finali) esiste come versione web, già impacchettata in `FuoriGiri_Setup.exe`. È il riferimento per storia, regole e atmosfera. Il suo codice è in `riferimento_web/`: `capitoli.js` ha obiettivi, dialoghi e regole di ogni capitolo, `gigante.js` il comportamento di chi ti nota, `prove.js` i minigiochi, `ricordi.js` i 48 ricordi, `gioco.js` movimento e Battito. Da lì si porta in Unreal.
- `Unreal/` contiene il prototipo giocabile del cilindro in C++ e l'importatore di 20 mappe. **Non è mai stato compilato né aperto in Unreal**: ci si aspettano errori.
- Le mappe si generano con `Unreal/Content/Python/importa_ambienti.py` da `modelli/` e `dati/`. `Content/Mappe` e `Content/Motore` sono esclusi da Git: prima di modificarli a mano, decidere come salvarli (Git LFS).

## Piano
1. Compilare (`Unreal/Compila_e_apri.bat`), importare e aprire senza errori.
2. Officina e Cilindri con la grafica al massimo: Lumen, Nanite, Niagara, materiali dettagliati. Luci realistiche, mai accecanti.
3. Installer di prova con questi due capitoli.
4. Gli altri capitoli uno alla volta, seguendo `progetto-di-gioco.md` e `sceneggiatura.md`.
5. Finali, voci, trailer.

## Scelte già prese
- App da installare con menu iniziale, salvataggi sul PC, nessun account.
- Personaggi e oggetti in scala reale; passaggi continui tra i luoghi, senza schermo nero.
- Nel Banco e nell'Abitacolo il gigante lavora, nota il giocatore, si china e prova a prenderlo. Nessun conto alla rovescia.
- L'auto principale è una BMW, ma la licenza del modello è da chiarire: non caricarlo finché la repository è pubblica. Al suo posto c'è la coupé.
- Modelli di terzi: solo con licenza verificata, da citare nel README.

## Prove
`python test/prova_import_unreal.py` controlla file e nomi con un Unreal finto; non garantisce il risultato in quello vero.
