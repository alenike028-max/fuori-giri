"""Crea Elia animabile: raddrizza il modello MakeHuman, lo ritocca e lo lega allo scheletro del manichino.

blender -b --factory-startup -P crea_elia.py -- manichino.fbx uscita.fbx [cartella_foto]
Il risultato contiene lo scheletro di Epic: resta sul PC, non va in Git.
"""
import math, os, sys
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

ARG = sys.argv[sys.argv.index("--") + 1:]
MODELLI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "modelli", "unreal")
TEX = os.path.join(MODELLI, "tex")
GROSSO = 1.04   # spessore del corpo
TESTA = 1.22    # testa e mani esagerate: si leggono meglio da lontano
MANI = 1.28
PIEDI = 1.12

bpy.ops.wm.read_factory_settings(use_empty=True)
scena = bpy.context.scene

def carica(file):
    prima = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=file)
    return [o for o in bpy.data.objects if o not in prima]

def attiva(*oggetti):
    bpy.ops.object.select_all(action='DESELECT')
    for o in oggetti: o.select_set(True)
    bpy.context.view_layer.objects.active = oggetti[0]

# --- scheletro del manichino, in metri
nuovi = carica(ARG[0])
ossa = next(o for o in nuovi if o.type == 'ARMATURE')
M = {b.name: np.array(ossa.matrix_world @ b.head_local) for b in ossa.data.bones}
for o in nuovi:
    if o.type == 'MESH': bpy.data.objects.remove(o)

# --- Elia: guarda verso -Y come il manichino, sinistra = +X
elia = next(o for o in carica(os.path.join(MODELLI, "vera_elia_banco.fbx")) if o.type == 'MESH')
mw = elia.matrix_world.copy()
elia.parent = None
elia.matrix_world = Matrix.Identity(4)
me = elia.data
V = np.array([mw @ v.co for v in me.vertices])
V = np.stack([V[:, 1], -V[:, 0], V[:, 2]], 1)
V[:, 0] -= (V[:, 0].min() + V[:, 0].max()) / 2

def scrivi(mesh, punti):
    mesh.vertices.foreach_set("co", punti.astype(np.float32).ravel()); mesh.update()
scrivi(me, V)
if me.has_custom_normals:
    attiva(elia); bpy.ops.mesh.customdata_custom_splitnormals_clear()
me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))

# --- giunture di Elia nella sua posa (x a sinistra, -y in avanti, z in alto)
def p(avanti, sinistra, alto): return np.array([sinistra, -avanti, alto])
E = {"thigh_l": p(.03, .095, .92), "calf_l": p(.015, .16, .49), "foot_l": p(.0, .185, .08), "ball_l": p(.14, .195, .012),
     "clavicle_l": p(.085, .03, 1.42), "upperarm_l": p(.065, .19, 1.375), "lowerarm_l": p(.125, .34, 1.215),
     "hand_l": p(.3625, .243, 1.19), "middle_01_l": p(.443, .2255, 1.1216), "index_01_l": p(.443, .208, 1.117), "pinky_01_l": p(.435, .258, 1.143)}
def centra(nome, verso, raggio, passo=.02):
    d = verso / np.linalg.norm(verso); r = V - E[nome]; lungo = r @ d
    vicino = (abs(lungo) < passo) & (np.linalg.norm(r - np.outer(lungo, d), axis=1) < raggio)
    c = V[vicino]; E[nome] = (c.min(0) + c.max(0)) / 2 if len(c) > 8 else E[nome]
centra("calf_l", E["foot_l"] - E["thigh_l"], .11)
centra("hand_l", E["hand_l"] - E["lowerarm_l"], .05, .01)
for n in list(E): E[n[:-1] + "r"] = E[n] * [-1, 1, 1]
SPINA = ["pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head"]
curva = np.array([p(.03, 0, .93), p(.035, 0, 1.03), p(.045, 0, 1.18), p(.06, 0, 1.32), p(.105, 0, 1.455), p(.175, 0, 1.555)])
def lunghezze(c): return np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(c, axis=0), axis=1))])
lm = lunghezze(np.array([M[n] for n in SPINA])); le = lunghezze(curva)
for n, t in zip(SPINA, lm / lm[-1]): E[n] = np.array([np.interp(t * le[-1], le, curva[:, k]) for k in range(3)])
E["cima"] = p(.275, 0, 1.70); M["cima"] = M["head"] + [0, -.01, .18]

CODA = {a: b for a, b in zip(SPINA, SPINA[1:])} | {"head": "cima"}
for s in "lr":
    CODA |= {f"clavicle_{s}": f"upperarm_{s}", f"upperarm_{s}": f"lowerarm_{s}", f"lowerarm_{s}": f"hand_{s}", f"hand_{s}": f"middle_01_{s}",
             f"thigh_{s}": f"calf_{s}", f"calf_{s}": f"foot_{s}", f"foot_{s}": f"ball_{s}", f"ball_{s}": f"punta_{s}"}
    E[f"punta_{s}"] = E[f"ball_{s}"] + (E[f"ball_{s}"] - E[f"foot_{s}"]) * [1, 1, 0] * .5
    M[f"punta_{s}"] = M[f"ball_{s}"] + (M[f"ball_{s}"] - M[f"foot_{s}"]) * [1, 1, 0] * .5

# --- pesi: dipendono solo dalla distanza dalle ossa, cosi pelle e vestiti sovrapposti si muovono insieme
nomi = list(CODA)
SPESSORE = {"pelvis": .12, "spine": .15, "neck": .065, "head": .11, "clavicle": .075, "upperarm": .065, "lowerarm": .05, "hand": .05,
            "thigh": .09, "calf": .075, "foot": .06, "ball": .05}
def distanza(a, b):
    ab = b - a; t = np.clip((V - a) @ ab / (ab @ ab), 0, 1)
    return np.linalg.norm(V - a - t[:, None] * ab, axis=1)
W = np.zeros((len(V), len(nomi)))
for k, n in enumerate(nomi):
    d = distanza(E[n], E[CODA[n]])
    if n == "pelvis": d = np.minimum(d, distanza(E["thigh_l"], E["thigh_r"]))
    W[:, k] = (d / SPESSORE[n.split("_")[0]] + .15) ** -7
    # Le ossa di un lato non toccano l'altro.
    if n.endswith("_l"): W[:, k] *= np.clip(V[:, 0] / .03 + .5, 0, 1)
    if n.endswith("_r"): W[:, k] *= np.clip(-V[:, 0] / .03 + .5, 0, 1)
W /= W.sum(1, keepdims=True)
W[W < .03] = 0
W /= W.sum(1, keepdims=True)
# Testa e mani restano rigide: oltre il collo, o oltre il polso, conta un osso solo.
def solo(nome, t):
    global W
    W = W * (1 - t)[:, None]; W[:, nomi.index(nome)] += t
gradino = lambda x, da, a: (lambda t: t * t * (3 - 2 * t))(np.clip((x - da) / (a - da), 0, 1))
su = np.array([0, -.75, .66]); solo("head", gradino((V - E["head"]) @ su, -.035, .0) * (V[:, 2] > 1.42) * (abs(V[:, 0]) < .13))
teste = {i for i, m in enumerate(me.materials) if m.name.split(".")[0] in ("elia_capelli", "elia_ciglia", "elia_ciglia2", "elia_occhi")}
capo = np.zeros(len(V)); capo[[v for f in me.polygons if f.material_index in teste for v in f.vertices]] = 1; solo("head", capo)
for q in "lr":
    d = E[f"hand_{q}"] - E[f"lowerarm_{q}"]; d = d / np.linalg.norm(d) + (E[f"middle_01_{q}"] - E[f"hand_{q}"]) / np.linalg.norm(E[f"middle_01_{q}"] - E[f"hand_{q}"])
    d /= np.linalg.norm(d); r_ = V - E[f"hand_{q}"]
    solo(f"hand_{q}", gradino(r_ @ d, -.015, .02) * (np.linalg.norm(r_, axis=1) < .23) * (V[:, 1] < -.29))
W /= W.sum(1, keepdims=True)

# --- dalla posa di Elia a quella del manichino
def terna(P, n, lato):
    y = P[CODA[n]] - P[n]; L = np.linalg.norm(y); y = y / L
    x = lato - y * (lato @ y); x /= np.linalg.norm(x)
    return np.stack([x, y, np.cross(x, y)], 1), L
def lato(P, n):
    s = n[-1]
    if n.startswith(("upperarm", "lowerarm")): return np.cross(P[f"lowerarm_{s}"] - P[f"upperarm_{s}"], P[f"hand_{s}"] - P[f"lowerarm_{s}"])
    if n.startswith("hand"): return P[f"pinky_01_{s}"] - P[f"index_01_{s}"]
    return np.array([1., 0, 0])
nuova = np.zeros_like(V)
for k, n in enumerate(nomi):
    Fe, Le = terna(E, n, lato(E, n)); Fm, Lm = terna(M, n, lato(M, n))
    g = {"head": TESTA, "hand": MANI, "foot": PIEDI, "ball": PIEDI}.get(n.split("_")[0], GROSSO)
    lungo = g if n.startswith(("head", "hand", "foot", "ball")) else Lm / Le
    A = Fm @ np.diag([g, lungo, g]) @ Fe.T
    nuova += W[:, k:k + 1] * ((V - E[n]) @ A.T + M[n])
# Suole a terra.
for s, segno in (("l", 1), ("r", -1)):
    piede = W[:, nomi.index(f"foot_{s}")] + W[:, nomi.index(f"ball_{s}")]
    nuova[:, 2] -= piede * nuova[piede > .9][:, 2].min()
V = nuova
scrivi(me, V)

# --- cintura e chiave inglese
def materiale(nome, colore, metallo, ruvido):
    m = bpy.data.materials.new(nome); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*colore, 1); b.inputs["Metallic"].default_value = metallo; b.inputs["Roughness"].default_value = ruvido
    return m
corpo = BVHTree.FromPolygons([Vector(v) for v in V], [tuple(f.vertices) for f in me.polygons])
def oggetto(nome, bm, mat, peso):
    m = bpy.data.meshes.new(nome); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(m); bm.free(); m.materials.append(mat)
    m.uv_layers.new(name=me.uv_layers[0].name)
    o = bpy.data.objects.new(nome, m); scena.collection.objects.link(o)
    for n, w in peso.items(): o.vertex_groups.new(name=n).add(range(len(m.vertices)), w, 'REPLACE')
    return o
ZC, H, SP, N = 1.035, .045, .010, 48
bacino = V[(abs(V[:, 2] - ZC) < .03) & (abs(V[:, 0]) < .25)]
centro = Vector(((bacino[:, 0].min() + bacino[:, 0].max()) / 2, (bacino[:, 1].min() + bacino[:, 1].max()) / 2, ZC))
def bordo(ang, z):
    d = Vector((math.cos(ang), math.sin(ang), 0)); o = Vector((centro.x, centro.y, z))
    c = corpo.ray_cast(o + d * .27, -d)
    return (c[0] - o).length if c[0] else .15
bm = bmesh.new(); giro = []
for i in range(N):
    a = 2 * math.pi * i / N; r = max(bordo(a, ZC + dz) for dz in (-H / 2, 0, H / 2)); d = Vector((math.cos(a), math.sin(a), 0))
    giro.append([bm.verts.new(centro + d * (r + q) + Vector((0, 0, z))) for q, z in ((-.01, -H / 2), (SP, -H / 2), (SP, H / 2), (-.01, H / 2))])
for i in range(N):
    A, B = giro[i], giro[(i + 1) % N]
    for j in range(3): bm.faces.new((A[j], B[j], B[j + 1], A[j + 1]))
cintura = oggetto("cintura", bm, materiale("elia_cintura", (.30, .10, .03), 0, .6), {"pelvis": .5, "spine_01": .5})

# Chiave a forchetta, appesa dietro sul fianco destro: si vede sempre da dietro.
sagoma = [(-.013, 0), (.013, 0), (.011, .15), (.030, .165), (.036, .195), (.026, .222), (.013, .222), (.013, .192), (-.013, .192), (-.013, .222), (-.026, .222), (-.036, .195), (-.030, .165), (-.011, .15)]
bm = bmesh.new(); f = bm.faces.new([bm.verts.new((x, 0, z)) for x, z in sagoma])
e = bmesh.ops.extrude_face_region(bm, geom=[f]); bmesh.ops.translate(bm, vec=(0, .012, 0), verts=[v for v in e["geom"] if isinstance(v, bmesh.types.BMVert)])
ang = math.radians(128); r = bordo(ang, ZC) + SP + .004
bm.transform(Matrix.Translation(centro + Vector((math.cos(ang) * r, math.sin(ang) * r, -.165))) @ Matrix.Rotation(ang - math.pi / 2, 4, 'Z') @ Matrix.Rotation(math.radians(-10), 4, 'Y') @ Matrix.Scale(1.15, 4))
chiave = oggetto("chiave", bm, materiale("elia_chiave", (.75, .76, .78), 1, .3), {"pelvis": 1})

elia.vertex_groups.clear()
for k, n in enumerate(nomi):
    g = elia.vertex_groups.new(name=n)
    for i in np.nonzero(W[:, k] > .001)[0]: g.add([int(i)], float(W[i, k]), 'REPLACE')
attiva(elia, cintura, chiave); bpy.ops.object.join(); elia.name = elia.data.name = "SKM_Elia"
bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=4)
bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)

# --- tuta con colori netti: meno macchie, blu piu vivo, maglia crema
img = bpy.data.images.load(os.path.join(TEX, "elia_vesti_colore.png")); w, h = img.size
px = np.array(img.pixels[:], dtype=np.float32).reshape(h, w, 4); rgb = px[..., :3]
yy, xx = np.mgrid[0:h, 0:w]; u, v = xx / w, 1 - yy / h
luce = rgb.max(2)
maglia = (u > .32) & (u < .68) & (v > .05) & (v < .335) & (luce > .12)
blu = ~maglia & (rgb[..., 2] > rgb[..., 0] * 1.25) & (luce > .1)
def ravviva(maschera, tinta, macchie):
    l = luce[maschera]; rif = np.percentile(l, 70); q = 1 - (1 - np.clip(l / rif, 0, 1.25)) * macchie
    rgb[maschera] = np.clip(np.array(tinta) * q[:, None], 0, 1)
ravviva(blu, (.10, .33, .66), .28); ravviva(maglia, (.93, .78, .52), .35)
nuovo = bpy.data.images.new("elia_vesti_stile", w, h); nuovo.pixels = px.ravel(); nuovo.file_format = 'PNG'
nuovo.filepath_raw = os.path.join(TEX, "elia_vesti_stile.png"); nuovo.save()

# --- foto di controllo
if len(ARG) > 2:
    for m in elia.data.materials:
        if m.name in ("elia_cintura", "elia_chiave"): continue
        n = m.name.split(".")[0]; f = os.path.join(TEX, ("elia_vesti_stile" if n == "elia_vesti" else n + "_colore") + ".png")
        m.use_nodes = True; T = m.node_tree; T.nodes.clear()
        o = T.nodes.new("ShaderNodeOutputMaterial"); b = T.nodes.new("ShaderNodeBsdfPrincipled"); i = T.nodes.new("ShaderNodeTexImage"); i.image = bpy.data.images.load(f)
        b.inputs["Roughness"].default_value = .7; T.links.new(i.outputs[0], b.inputs[0]); T.links.new(b.outputs[0], o.inputs[0])
        if n in ("elia_capelli", "elia_ciglia", "elia_ciglia2"): T.links.new(i.outputs[1], b.inputs["Alpha"])
    scena.render.engine = 'BLENDER_EEVEE_NEXT'; scena.render.resolution_x, scena.render.resolution_y = 480, 800
    scena.world = bpy.data.worlds.new("w"); scena.world.use_nodes = True; scena.world.node_tree.nodes["Background"].inputs[0].default_value = (.5, .5, .55, 1)
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(cam); scena.camera = cam; cam.data.type = 'ORTHO'; cam.data.ortho_scale = 2.05
    sole = bpy.data.objects.new("s", bpy.data.lights.new("s", 'SUN')); scena.collection.objects.link(sole); sole.data.energy = 2.5
    for k, g in enumerate((-90, 180, 90, 45)):
        a = math.radians(g); m = Vector((0, 0, .95)); cam.location = m + Vector((math.cos(a), math.sin(a), .1)) * 5
        cam.rotation_euler = (m - cam.location).to_track_quat('-Z', 'Y').to_euler(); sole.rotation_euler = (Matrix.Rotation(.5, 4, 'Z').to_quaternion() @ cam.rotation_euler.to_quaternion()).to_euler()
        scena.render.filepath = os.path.join(ARG[2], f"elia_{k}.png"); bpy.ops.render.render(write_still=True)
    for o in (cam, sole): bpy.data.objects.remove(o)

# --- esportazione in centimetri, senza rotazioni ne scale nascoste
attiva(ossa); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
elia.data.transform(Matrix.Scale(100, 4)); ossa.data.transform(Matrix.Scale(100, 4))
scena.unit_settings.scale_length = .01
elia.parent = ossa; elia.modifiers.new("ossa", 'ARMATURE').object = ossa
attiva(ossa); elia.select_set(True)
bpy.ops.export_scene.fbx(filepath=ARG[1], use_selection=True, object_types={'ARMATURE', 'MESH'}, axis_forward='Y', axis_up='Z',
    add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP')
print("ELIA mano", np.round(M["hand_l"], 2), "giunture", {n: np.round(E[n], 2).tolist() for n in ("calf_l", "hand_l", "neck_01", "head")})
print("ELIA creato", ARG[1], "vertici", len(elia.data.vertices), "altezza", round(max(v.co.z for v in elia.data.vertices)))
