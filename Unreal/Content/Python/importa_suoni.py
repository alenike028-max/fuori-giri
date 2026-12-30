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
    ia.EAL.save_loaded_asset(s)
    unreal.log(f"SALA suono {nome} {s.get_editor_property('duration'):.2f} s ciclo={s.get_editor_property('looping')}")
