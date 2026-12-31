# A Quarter Turn

*Un quarto di giro. Prima si chiamava "Fuori Giri": l'installer qui sotto porta ancora il vecchio nome.*

Elia, un meccanico, diventa alto otto millimetri e finisce dentro un motore. Per uscirne deve ripararlo, mentre qualcuno, da fuori, continua ad accenderlo.

![Il menu iniziale](immagini/00_menu.jpg)

## [Scarica per Windows](https://github.com/alenike028-max/fuori-giri/raw/main/FuoriGiri_Setup.exe)

1. Apri `FuoriGiri_Setup.exe` e segui l'installazione: l'icona compare sul desktop.
2. L'app non ha una firma digitale, quindi Windows può mostrare un avviso: *Ulteriori informazioni*, poi *Esegui comunque*.

Il gioco si apre in una finestra sua, usando Microsoft Edge (già presente in Windows 10 e 11). Servono tastiera e mouse; le cuffie aiutano. Non servono internet né un account: i progressi restano sul PC.

![Il capitolo Il banco](immagini/12_banco.jpg)

17 capitoli, 48 ricordi nascosti, 3 finali. I dialoghi sono sottotitolati in italiano.

## Crediti dei modelli

| Cosa | Fonte | Licenza |
|---|---|---|
| Auto principale | Scena dimostrativa BMW27 di Mike Pan, distribuita da Blender | In corso di verifica |
| Coupé | "Car Concept" di Eric Chadwick, Darmstadt Graphics Group (Khronos), modificata | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| Auto scura (officina) | ["Generic Sport Coupé Car"](https://sketchfab.com/3d-models/generic-sport-coupe-car-820a13c4831c41959ce75e6c2014e882) di [Márcio Meireles](https://sketchfab.com/marciomeireles), modificata con `Unreal/Strumenti/crea_auto_scura.py` | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| Coupé grigia dietro (officina) | La stessa "Car Concept" qui sopra | CC BY 4.0 |
| Berlina | "aiSimArcher" di aiMotive, da [ASAM OpenMATERIAL 3D](https://github.com/asam-ev/OpenMATERIAL-3D), modificata | MPL 2.0 |
| Cabrio | "vehicle_example" di BMW AG e Persival GmbH, stessa raccolta, modificata | MPL 2.0 |
| Sala del cilindro e suoni (`Unreal/Strumenti/crea_sala.py`, `crea_suoni.py`) | Originali del progetto | - |
| Personaggi (ritoccati con `Unreal/Strumenti/crea_elia.py` e `crea_giganti.py`) | MakeHuman | CC0 |
| Attrezzi, arredi, materiali | Poly Haven | CC0 |
| Voci (`modelli/suoni/voce_*`) | Sintetizzate con [Qwen3-TTS](https://github.com/QwenLM/Qwen3-TTS) e filtrate con `Unreal/Strumenti/crea_voci.py` | Apache 2.0 |
| Superfici fotografate (metalli, legno, plastica, gomma, pelle, stoffa, carta) | [ambientCG](https://ambientcg.com), adattate con `Unreal/Strumenti/prepara_superfici.py` | [CC0](https://docs.ambientcg.com/license/) |
| Musica della radio (`modelli/suoni/ciclo_radio_*`, `canzone_vera`) | "In Your Arms", "Backbay Lounge", "Cool Vibes" di Kevin MacLeod ([incompetech.com](https://incompetech.com)), accorciati e filtrati con `Unreal/Strumenti/crea_musica.py` | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

Le versioni modificate di berlina e cabrio, con lo script che le prepara e il testo della licenza, sono in [`licenze/`](licenze).

BMW è un marchio di BMW AG, che non ha legami con questo gioco.
