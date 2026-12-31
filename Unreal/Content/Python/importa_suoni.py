"""Importa i suoni creati da Strumenti/crea_suoni.py; quelli che iniziano con ciclo_ si ripetono."""
import glob
import os
import unreal
import importa_ambienti as ia

for file in sorted(glob.glob(os.path.join(ia.MODELLI, "suoni", "*.wav"))):
    nome = os.path.basename(file)[:-4]
    s = ia.importa(file, "/Game/Motore/Suoni", nome)
    s.set_editor_property("looping", nome.startswith("ciclo_"))
    s.set_editor_property("volume", 1.5)  # livello generale, misurato registrando una partita
    if nome.startswith("voce_"):
        # Unreal misura quanto e forte la voce istante per istante: lo legge Gigante.cpp per muovere la bocca.
        s.set_editor_property("envelope_follower_frame_size", 512)
        s.set_editor_property("envelope_follower_attack_time", 8)
        s.set_editor_property("envelope_follower_release_time", 45)
        s.set_editor_property("enable_amplitude_envelope_analysis", True)
    ia.EAL.save_loaded_asset(s)
    unreal.log(f"SALA suono {nome} {s.get_editor_property('duration'):.2f} s ciclo={s.get_editor_property('looping')}")
