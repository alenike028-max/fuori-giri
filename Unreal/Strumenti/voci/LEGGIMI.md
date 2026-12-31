# Come si fanno le voci

Recitate da Qwen3-TTS (Apache 2.0) sul PC. Il programma e i modelli stanno in `D:/AQuarterTurn_voci`, fuori dal progetto: chi gioca non deve scaricare niente.

1. `umori.py`: la voce di ogni personaggio e i suoi stati d'animo, con una frase detta davvero cosi.
2. `regia.txt`: per ogni battuta, lo stato d'animo e come si dice, con pause ed esitazioni. Una battuta nuova va aggiunta qui.
   `python battute.py` dice se ne manca una.
3. `provini.py CARTELLA_PROVINI 4`: quattro prove per ogni stato d'animo.
4. `recita.py CARTELLA_PROVINI CARTELLA_VOCI 4`: sceglie i provini (`scegli.py`), poi fa quattro letture di ogni battuta.
   Scarta quelle con parole diverse dalle altre e tiene la piu viva. Rifa solo i file che mancano; con i nomi in fondo rifa quelli.
5. `crea_voci.py -- filtra CARTELLA_VOCI modelli/suoni`: vicino, ovattato o davanti.

I passi 3 e 4 si lanciano con `D:/AQuarterTurn_voci/amb/Scripts/python.exe`.
Perche cosi: imitando un solo campione neutro, e tenendo la lettura di durata piu normale, ogni frase usciva piatta.
