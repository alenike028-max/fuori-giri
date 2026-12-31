"""Attiva Nanite sui pezzi: ombre precise anche con forme molto dettagliate (senza, la coda delle ombre trabocca e i bordi vengono a scalini).

Da lanciare dopo un'importazione completa; importa_sala.py lo fa gia da solo per i pezzi che importa.
Resta fuori chi ha materiali trasparenti, gli abeti (foglie ritagliate) e le forme minuscole.
"""
import unreal

LIB, SM = unreal.EditorAssetLibrary, unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
ADATTI = (unreal.BlendMode.BLEND_OPAQUE, unreal.BlendMode.BLEND_MASKED)


def prepara_materiale(m):
    """Il materiale di base deve dire che si usa con Nanite, altrimenti nel gioco impacchettato il pezzo diventa grigio."""
    b = m.get_base_material() if m else None
    if b and not b.get_editor_property("used_with_nanite"):
        b.set_editor_property("used_with_nanite", True)
        unreal.MaterialEditingLibrary.recompile_material(b)
        LIB.save_loaded_asset(b)
    return b


def nanite(mesh):
    materiali = [s.get_editor_property("material_interface") for s in mesh.get_editor_property("static_materials")]
    if any(m is None or m.get_blend_mode() not in ADATTI for m in materiali):
        return False
    s = mesh.get_editor_property("nanite_settings")
    if s.get_editor_property("enabled"):
        return True
    for m in materiali:
        prepara_materiale(m)
    s.set_editor_property("enabled", True)
    s.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.RELATIVE_ERROR)
    s.set_editor_property("fallback_relative_error", 0.0)  # chi non ha Nanite, e le collisioni, usano la forma intera
    if SM:
        SM.set_nanite_settings(mesh, s, apply_changes=True)
    else:  # senza finestra il sottosistema non c'e: cambiare la proprieta fa ricostruire il pezzo allo stesso modo
        mesh.set_editor_property("nanite_settings", s)
    return True


def tutti(cartelle=("/Game/Motore/Sala", "/Game/Motore")):
    si, no = 0, []
    for c in cartelle:
        for p in LIB.list_assets(c, recursive=False):
            a = LIB.load_asset(p)
            if not isinstance(a, unreal.StaticMesh):
                continue
            n = a.get_name()
            if "abete" in n or "abeti" in n or a.get_num_triangles(0) < 60:
                continue
            if nanite(a):
                LIB.save_loaded_asset(a)
                si += 1
            else:
                no.append(n)
    # I materiali con il foro nella parete si scelgono mentre si gioca: vanno preparati anche loro.
    for p in LIB.list_assets("/Game/Motore/Sala", recursive=False):
        a = LIB.load_asset(p)
        if isinstance(a, unreal.MaterialInterface) and a.get_blend_mode() in ADATTI:
            prepara_materiale(a)
    unreal.log(f"SALA nanite: attivo su {si} pezzi; fuori {len(no)}: {', '.join(no[:30])}")


if __name__ == "__main__":
    tutti()
