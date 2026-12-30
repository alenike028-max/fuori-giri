"""Esegue l'importatore con un Unreal finto: controlla file, nomi e materiali. NON garantisce che funzioni nel vero Unreal."""
import os, re, struct, sys, types
from unittest.mock import MagicMock
Q = os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."); u = MagicMock(name="unreal"); avvisi = []; mappe = []; importati = []
u.Paths.convert_relative_path_to_full.side_effect = lambda x: x; u.Paths.project_dir.return_value = os.path.join(Q, "Unreal"); u.log_warning.side_effect = avvisi.append; u.log.side_effect = mappe.append
class Compito:
    def set_editor_property(s, k, v): setattr(s, k, v)
u.AssetImportTask.side_effect = Compito
def slot(f):  # nomi dei materiali dentro l'FBX binario
    return {m.decode() for m in re.findall(rb"([\w.]+)\x00\x01Material", open(f, "rb").read())}
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks.side_effect = lambda L: importati.extend(t.filename for t in L)
def carica(p):
    m = MagicMock(); f = importati[-1] if importati else ""
    if p.startswith("/Game/Motore/") and p.count("/") == 3 and f.endswith(".fbx"):
        L = [];
        for n in sorted(slot(f)): q = MagicMock(); q.get_editor_property.return_value = n; L.append(q)
        corpo = MagicMock(); m.get_editor_property.side_effect = lambda k: L if k == "static_materials" else corpo; m.slot = len(L)
    return m
u.load_asset.side_effect = carica; sys.modules["unreal"] = u
os.environ["FUORIGIRI_REIMPORTA"] = "1"; u.EditorAssetLibrary.does_asset_exist.return_value = False
import runpy; runpy.run_path(os.path.join(Q, "Unreal/Content/Python/importa_ambienti.py"), run_name="__main__")
print("file importati", len(importati), "| mappe", sum("Mappa" in m for m in mappe), "| avvisi", len(avvisi)); [print("  ", a) for a in avvisi[:12]]; print("  slot auto:", sorted(slot(next(f for f in importati if f.endswith("vera_coupe.fbx")))))
