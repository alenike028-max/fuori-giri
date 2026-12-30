"""Parti comuni di crea_corpo.py e crea_gesti.py: carica i due scheletri e porta il corpo MetaHuman sulle ossa del manichino.

Il corpo e lo scheletro sono di Epic: stanno in Unreal/Intermediate/Elia, restano sul PC e non vanno in Git.
"""
import os
import bpy
import numpy as np
from mathutils import Matrix, Vector

QUI = os.path.dirname(os.path.abspath(__file__))
LAVORO = os.path.join(QUI, "..", "Intermediate", "Elia")


def carica(file):
    prima = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(LAVORO, file))
    nuovi = [o for o in bpy.data.objects if o not in prima]
    return next(o for o in nuovi if o.type == 'ARMATURE'), [o for o in nuovi if o.type == 'MESH'], nuovi


def attiva(*oggetti):
    bpy.ops.object.select_all(action='DESELECT')
    for o in oggetti: o.select_set(True)
    bpy.context.view_layer.objects.active = oggetti[0]


def telaio(arm, n):
    m = arm.matrix_world @ arm.data.bones[n].matrix_local
    return np.array(m.to_3x3().normalized()), np.array(m.translation)


# Quanto ingrossare ogni parte rispetto al corpo di partenza: mani e avambracci di chi lavora.
GROSSO = {"upperarm": 1.36, "lowerarm": 1.30, "hand": 1.25, "metacarpal": 1.25, "thumb": 1.27, "index": 1.25, "middle": 1.25, "ring": 1.25, "pinky": 1.27,
          "clavicle": 1.25, "spine": 1.22, "pelvis": 1.04, "thigh": 1.0, "calf": 1.12, "foot": 1.16, "ball": 1.16, "neck": 1.2, "head": 1.2}
FIGLIO = {"upperarm": "lowerarm", "lowerarm": "hand", "hand": "middle_01", "thigh": "calf", "calf": "foot", "foot": "ball"}


def figlio(n):
    b, _, lato = n.rpartition("_")
    if b in FIGLIO: return f"{FIGLIO[b]}_{lato}"
    if b.endswith("_metacarpal"): return f"{b.split('_')[0]}_01_{lato}"
    if b[-3:] in ("_01", "_02") and b.split("_")[0] in ("thumb", "index", "middle", "ring", "pinky"): return f"{b[:-1]}{int(b[-1]) + 1}_{lato}"
    catena = ["pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head"]
    return catena[catena.index(n) + 1] if n in catena[:-1] else None


def corpo_su_manichino():
    """Restituisce (armatura, corpo, V, W, nomi): vertici in metri nella posa del manichino e pesi sulle sue ossa."""
    A, mesh_a, _ = carica("manichino.fbx")
    for o in mesh_a: bpy.data.objects.remove(o)
    B, mesh_b, nuovi = carica("mh/corpo.fbx")
    corpo = mesh_b[0]; me = corpo.data; nA = {b.name for b in A.data.bones}
    def nostro(n):  # l'osso del manichino che comanda quell'osso: se stesso o il primo antenato in comune
        b = B.data.bones.get(n)
        while b and b.name not in nA: b = b.parent
        return b.name if b else "pelvis"
    mappa = [nostro(g.name) for g in corpo.vertex_groups]; nomi = sorted(set(mappa)); posto = {n: i for i, n in enumerate(nomi)}
    V = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", V); V = V.reshape(-1, 3); mw = np.array(corpo.matrix_world); V = V @ mw[:3, :3].T + mw[:3, 3]
    W = np.zeros((len(V), len(nomi)))
    for v in me.vertices:
        for g in v.groups: W[v.index, posto[mappa[g.group]]] += g.weight
    W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
    nuova = np.zeros_like(V)
    for k, n in enumerate(nomi):
        base = n
        while "_twist_" in base: base = base.split("_twist_")[0] + base[-2:]
        Ra, Pa = telaio(A, base); Rb, Pb = telaio(B, base); f = figlio(base)
        chiave = next((c for c in ("metacarpal",) if c in base), base.split("_")[0]); g = GROSSO.get(chiave, 1.15)
        S = np.eye(3) * g
        if f and f in nA and B.data.bones.get(f):
            pa, pb = telaio(A, f)[1] - Pa, telaio(B, f)[1] - Pb; d = pb / np.linalg.norm(pb); lungo = np.linalg.norm(pa) / np.linalg.norm(pb)
            S += (lungo - g) * np.outer(d, d)
            # Le ossa puntano quasi nella stessa direzione locale; la differenza si toglie girando.
            q = Vector(Rb.T @ d).rotation_difference(Vector(Ra.T @ (pa / np.linalg.norm(pa)))); giro = np.array(q.to_matrix())
        else: S = np.eye(3) * (g * 1.03); giro = np.eye(3)
        M = Ra @ giro @ Rb.T @ S
        nuova += W[:, k:k + 1] * ((V - Pb) @ M.T + Pa)
    for o in nuovi:
        if o is not corpo:
            pass
    corpo.parent = None; corpo.matrix_world = Matrix.Identity(4); corpo.modifiers.clear(); corpo.vertex_groups.clear()
    if me.has_custom_normals: attiva(corpo); bpy.ops.mesh.customdata_custom_splitnormals_clear()
    me.vertices.foreach_set("co", nuova.astype(np.float32).ravel()); me.polygons.foreach_set("use_smooth", [True] * len(me.polygons)); me.update()
    for o in nuovi:
        if o is not corpo: bpy.data.objects.remove(o)
    return A, corpo, nuova, W, nomi


def pesi(ogg, W, nomi):
    ogg.vertex_groups.clear()
    for k, n in enumerate(nomi):
        i = np.nonzero(W[:, k] > .002)[0]
        if len(i):
            g = ogg.vertex_groups.new(name=n)
            for j in i: g.add([int(j)], float(W[j, k]), 'REPLACE')


def scena_foto(x=900, y=700):
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_EEVEE_NEXT'; sc.render.resolution_x, sc.render.resolution_y = x, y
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; n = w.node_tree.nodes["Background"]; n.inputs[0].default_value = (.45, .5, .56, 1); n.inputs[1].default_value = .30
    k = bpy.data.objects.new("k", bpy.data.cameras.new("k")); sc.collection.objects.link(k); sc.camera = k; k.data.clip_start = .005
    def luce(da, a, watt, largo):
        l = bpy.data.objects.new("l", bpy.data.lights.new("l", 'AREA')); l.data.size, l.data.energy = largo, watt; l.location = da
        l.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(l); return l
    def foto(file, da, a, mm=50, su='Y'):
        k.location = da; k.data.lens = mm; k.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', su).to_euler(); sc.render.filepath = file; bpy.ops.render.render(write_still=True)
    return luce, foto
