# Prove automatiche
`giocatore.py` muove Elia, fotografa e controlla; `cap_<codice>.py` e il copione di un capitolo; `gioca.ps1 <codice> <mappa>` lo gioca nell'editor.
`catena*.ps1` mettono in fila importazioni, partite, voci e creazione dell'installer. I percorsi sono quelli del PC di sviluppo: altrove vanno cambiati.

`python test/prova_copioni.py e1 a5 c1 f3` gioca i copioni di Turbina, Raffreddamento, Testata e del Fanale (ancora in `da_fare`) **senza Unreal**, in un mondo semplificato: trova in pochi secondi gli errori dei copioni (attese nel posto sbagliato, salti contro uno sbarramento ancora chiuso). Le misure sono copiate a mano dal C++: se un capitolo cambia, vanno aggiornate anche li. Non dice nulla su come il gioco si vede o si sente.
Tre cose da ricordare scrivendo un copione: il guasto dopo si accende, e lo sbarramento si apre, solo quando nessuno parla (`g.zitti()`); chi sta fermo nel vento o nella corrente viene spostato; contano i guasti riparati (`riparati()`), non il turno.
