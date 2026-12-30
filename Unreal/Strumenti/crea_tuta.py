"""La tuta di Elia: stoffa simulata sul suo corpo, con pieghe vere, maniche arrotolate, tasche, cintura e scarponi.

blender -b --factory-startup -P crea_tuta.py -- [cartella_foto]
Parte da braccia.blend (crea_corpo.py) e da vecchio.fbx, il corpo di crea_elia.py, da cui riusa testa e scarpe (solo per ombra e piedi).
Scrive Unreal/Intermediate/Elia/SKM_Elia.fbx: contiene parti di Epic, resta sul PC.
"""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bmesh
from mathutils.bvhtree import BVHTree
from corpo_base import *  # noqa: E402,F403

ARG = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
PASSI = int(os.environ.get("TUTA_PASSI", "46"))
norma = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
liscio = lambda x, a, b: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))

bpy.ops.wm.open_mainfile(filepath=os.path.join(LAVORO, "braccia.blend"))
for o in list(bpy.data.objects):
    if o.name not in ("braccia", "peli"): bpy.data.objects.remove(o)
braccia, peli = bpy.data.objects["braccia"], bpy.data.objects["peli"]
A, corpo, V, W, nomi = corpo_su_manichino(); me = corpo.data; sc = bpy.context.scene
pos = {b.name: telaio(A, b.name)[1] for b in A.data.bones}; di = lambda n: W[:, nomi.index(n)]
somma = lambda *r: sum(W[:, k] for k, n in enumerate(nomi) if n.startswith(r))
bordi = np.array([e.vertices[:] for e in me.edges])

def media(X, forza, giri, f=.5):
    grado = np.bincount(bordi.ravel(), minlength=len(X))[:, None]
    for _ in range(giri):
        m = np.zeros_like(X); np.add.at(m, bordi[:, 0], X[bordi[:, 1]]); np.add.at(m, bordi[:, 1], X[bordi[:, 0]]); X = X + f * forza[:, None] * (m / np.maximum(grado, 1) - X)
    return X

# --- Busto da uomo: petto piatto e largo, vita dritta, fianchi stretti.
torso = np.clip(somma("spine", "pelvis", "clavicle") * 1.3 - .15, 0, 1)
aperti = np.bincount(np.array([e.key for e in me.edges if e.use_edge_sharp] or [(0, 0)]).ravel(), minlength=len(V))
bm = bmesh.new(); bm.from_mesh(me); orlo = np.array([v.is_boundary for v in bm.verts]); bm.free()
seno = torso * liscio(V[:, 2], 1.16, 1.24) * (1 - liscio(V[:, 2], 1.40, 1.46)) * liscio(-V[:, 1], -.02, .05)
V = media(V, seno * ~orlo, 90); V = media(V, torso * .5 * ~orlo, 14)
z = V[:, 2]; vita = np.exp(-((z - 1.13) / .10) ** 2); petto = np.exp(-((z - 1.34) / .11) ** 2); fianchi = np.exp(-((z - .93) / .09) ** 2)
V[:, 0] *= 1 + torso * (.17 * vita + .05 * petto - .03 * fianchi); asse = np.interp(z, [.9, 1.15, 1.35, 1.5], [-.02, -.03, -.03, .0])
V[:, 1] = asse + (V[:, 1] - asse) * (1 + torso * (.16 * vita + .10 * petto))
me.vertices.foreach_set("co", V.astype(np.float32).ravel()); me.update()

# --- Taglio della tuta: tutto tranne mani, avambracci e piedi. La manica finisce arrotolata sotto il gomito.
def lungo_braccio(X, s): a, b = pos[f"lowerarm_{s}"], pos[f"hand_{s}"]; return (X - a) @ (b - a) / ((b - a) @ (b - a))
POLSINO = .30; tieni = V[:, 2] > .105
for s, g in (("l", 1), ("r", -1)):
    br = (V[:, 0] * g > .22) & (somma(f"lowerarm", f"hand", "thumb", "index", "middle", "ring", "pinky", "upperarm") > .5); tieni &= ~(br & (lungo_braccio(V, s) > POLSINO))
NV = np.array([v.normal for v in me.vertices]); gamba = somma("thigh", "calf", "foot"); brac = somma("upperarm", "lowerarm")
agio = .010 + .012 * torso + .013 * gamba * liscio(.95 - V[:, 2], 0, .2) + .008 * brac
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); num = bm.verts.layers.int.new("num")
for v in bm.verts: v[num] = v.index
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not tieni[v.index]], context='VERTS')
mt = bpy.data.meshes.new("tuta"); bm.to_mesh(mt); bm.free(); tuta = bpy.data.objects.new("tuta", mt); sc.collection.objects.link(tuta)
idx = np.array([a.value for a in mt.attributes["num"].data]); X = V[idx] + NV[idx] * agio[idx][:, None]; WT = W[idx].copy()
bm = bmesh.new(); bm.from_mesh(mt); orlo = np.array([v.is_boundary for v in bm.verts]); bm.free()
mt.vertices.foreach_set("co", X.astype(np.float32).ravel()); mt.polygons.foreach_set("use_smooth", [True] * len(mt.polygons)); mt.update()

# --- Simulazione: la stoffa e un po' piu grande del corpo, quindi cade e si piega.
CINTA = 1.035; fermo = np.where(orlo, 1.0, 0); fermo = np.maximum(fermo, np.exp(-((X[:, 2] - CINTA) / .016) ** 2) * (np.abs(X[:, 0]) < .25) * (somma("pelvis", "spine", "thigh")[idx] > .5))
fermo = np.maximum(fermo, 1 - liscio(X[:, 2], .125, .165)); fermo = np.maximum(fermo, .55 * liscio(X[:, 2], 1.44, 1.50))
gr = tuta.vertex_groups.new(name="fermo")
for i in np.nonzero(fermo > .01)[0]: gr.add([int(i)], float(fermo[i]), 'REPLACE')
corpo.modifiers.new("urto", 'COLLISION'); corpo.collision.thickness_outer = .004; corpo.collision.thickness_inner = .02; corpo.collision.cloth_friction = 12
mod = tuta.modifiers.new("stoffa", 'CLOTH'); c = mod.settings; c.quality = 7; c.mass = .28; c.tension_stiffness = c.compression_stiffness = 18; c.shear_stiffness = 6; c.bending_stiffness = .7; c.tension_damping = c.compression_damping = 8; c.air_damping = 2.0
c.vertex_group_mass = "fermo"; c.pin_stiffness = 1; c.shrink_min = -.075; mod.collision_settings.distance_min = .003; mod.collision_settings.collision_quality = 3; mod.collision_settings.use_self_collision = False
mod.point_cache.frame_start, mod.point_cache.frame_end = 1, PASSI; sc.frame_start, sc.frame_end = 1, PASSI
for f in range(1, PASSI + 1): sc.frame_set(f)
ev = tuta.evaluated_get(bpy.context.evaluated_depsgraph_get()); X = np.array([v.co for v in ev.data.vertices]); spinta = np.linalg.norm(X - np.array([v.co for v in mt.vertices]), axis=1)
print("TUTA vertici", len(X), "spostamento medio cm", round(spinta.mean() * 100, 2), "massimo", round(spinta.max() * 100, 1), "rotti", int(np.isnan(X).any(1).sum()))
tuta.modifiers.clear(); tuta.vertex_groups.clear(); corpo.modifiers.clear()
albero = BVHTree.FromPolygons([Vector(v) for v in V], [tuple(f.vertices) for f in me.polygons])
for i in range(len(X)):  # nessun punto sotto la pelle
    q, n, _, d = albero.find_nearest(Vector(X[i]))
    if (Vector(X[i]) - q).dot(n) < .004: X[i] = np.array(q + n * .004)
bordi = np.array([e.vertices[:] for e in mt.edges]); X = media(X, (~orlo).astype(float), 2, .35)
mt.vertices.foreach_set("co", X.astype(np.float32).ravel()); mt.update()

# --- Colore dei vertici: R ombra nelle pieghe, G sporco e consumo, B cuciture.
NT = np.array([v.normal for v in mt.vertices]); lap = media(X, np.ones(len(X)), 5, .5) - X; piega = (lap * NT).sum(1); ombra = np.clip(1 - piega / .0045, .25, 1.15) / 1.15
ginocchia = sum(np.exp(-(np.linalg.norm(X - (pos[f"calf_{s}"] + [0, -.05, 0]), axis=1) / .10) ** 2) for s in "lr"); cosce = np.exp(-((X[:, 2] - .78) / .10) ** 2) * liscio(-X[:, 1], 0, .06) * (gamba[idx] > .3)
petto_ = np.exp(-((X[:, 2] - 1.22) / .09) ** 2) * liscio(-X[:, 1], .05, .12); logoro = np.clip(.9 * ginocchia + .55 * cosce + .35 * petto_ + .5 * (1 - liscio(X[:, 2], .15, .35)), 0, 1)
def tinge(m, col):
    a = m.color_attributes.new("Col", 'BYTE_COLOR', 'POINT'); q = np.ones((len(m.vertices), 4), np.float32); q[:, :3] = col; a.data.foreach_set("color", q.ravel())
tinge(mt, np.stack([ombra, logoro, np.zeros(len(X))], 1))

# --- Materiali
def materiale(nome, colore, metallo=0, ruvido=.8):
    m = bpy.data.materials.get(nome) or bpy.data.materials.new(nome); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*colore, 1); b.inputs["Metallic"].default_value = metallo; b.inputs["Roughness"].default_value = ruvido; return m
STOFFA = materiale("elia_tuta", (.055, .085, .135)); CUOIO = materiale("elia_cuoio", (.10, .045, .02), 0, .5); FERRO = materiale("elia_ferro", (.55, .54, .52), 1, .32); MAGLIA = materiale("elia_maglia", (.32, .31, .29))
mt.materials.clear(); mt.materials.append(STOFFA)
# UV in metri, a pezzi lungo le ossa: la trama corre dritta sulla gamba, sul busto e sulla manica.
def uv_metri(o, direzione=None):
    m = o.data; u = m.uv_layers.get("UVMap") or m.uv_layers.new(name="UVMap"); P_ = np.array([v.co for v in m.vertices])
    for f in m.polygons:
        n = np.array(f.normal); su = np.array(direzione(P_[f.vertices[0]])) if direzione else np.array([0, 0, 1.]); su = su - n * (su @ n); su = norma(su) if np.linalg.norm(su) > .1 else norma(np.cross(n, [1, 0, 0])); la = np.cross(su, n)
        for l, v in zip(f.loop_indices, f.vertices): u.data[l].uv = (P_[v] @ la, P_[v] @ su)
def verso(p):
    s = "l" if p[0] > 0 else "r"
    if abs(p[0]) > .24 and p[2] > 1.0: return norma(pos[f"upperarm_{s}"] - pos[f"lowerarm_{s}"])
    return np.array([0, 0, 1.])
for l in list(mt.uv_layers): mt.uv_layers.remove(l)
uv_metri(tuta, verso)

stoffa = BVHTree.FromPolygons([Vector(v) for v in X], [tuple(f.vertices) for f in mt.polygons]); facce = [f.vertices[:] for f in mt.polygons]
def peso_da(P_):
    r = np.zeros((len(P_), len(nomi)))
    for i, p in enumerate(P_):
        q, n, f, d = stoffa.find_nearest(Vector(p)); v = facce[f]; w = 1 / (np.linalg.norm(X[list(v)] - np.array(q), axis=1) + .002); r[i] = (WT[list(v)] * w[:, None]).sum(0) / w.sum()
    return r
pezzi = []
def pezzo(nome, bm, mat, pesi_=None, col=(1, .3, 0), direzione=None, tondo=True):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); m = bpy.data.meshes.new(nome); bm.to_mesh(m); bm.free(); m.materials.append(mat); o = bpy.data.objects.new(nome, m); sc.collection.objects.link(o)
    if tondo: m.polygons.foreach_set("use_smooth", [True] * len(m.polygons)); attiva(o); bpy.ops.object.shade_auto_smooth(angle=.7); bpy.ops.object.convert(target='MESH')
    uv_metri(o, direzione); tinge(o.data, col); w = peso_da([v.co for v in o.data.vertices]) if pesi_ is None else np.tile([pesi_.get(n, 0) for n in nomi], (len(o.data.vertices), 1)); pesi(o, w, nomi); pezzi.append(o); return o
def anello(punti_per_giro):
    bm = bmesh.new(); g = [[bm.verts.new(p) for p in giro] for giro in punti_per_giro]
    for a, b in zip(g, g[1:] + g[:1]):
        for j in range(len(a)): bm.faces.new((a[j], b[j], b[(j + 1) % len(b)], a[(j + 1) % len(a)]))
    return bm
def tocca(o, d, lontano=.35):
    """Ultimo strato di stoffa andando in fuori da o lungo d."""
    c = stoffa.ray_cast(Vector(o) + Vector(d) * lontano, -Vector(d), lontano); return lontano - c[3] if c[0] else None

# Maniche arrotolate: tre giri di stoffa uno sull'altro, mai perfettamente tondi.
caso = np.random.default_rng(8)
for s in "lr":
    a, b = pos[f"lowerarm_{s}"], pos[f"hand_{s}"]; d = norma(b - a); u = norma(np.cross(d, [0, 0, 1.])); v = np.cross(d, u); L = np.linalg.norm(b - a); N_ = 56; fasi = caso.uniform(0, 6.28, 6); giri = []
    for i in range(N_):
        t = 2 * math.pi * i / N_; r = u * math.cos(t) + v * math.sin(t); onda = lambda k, f: math.sin(k * t + fasi[f])
        centro = lambda q: a + d * (L * (POLSINO + q))
        base = [q[3] if (q := albero.ray_cast(Vector(centro(o) + r * .12), -Vector(r), .12))[0] else .07 for o in (-.05, .0, .05)]; raggio = .12 - np.array(base)
        rr = lambda o: float(np.interp(o, [-.05, 0, .05], raggio)); prof = []
        # profilo: esterno a gradini (tre pieghe), bordo tondo, interno aderente
        for o, h in ((-.105, .010), (-.085, .0185 + .002 * onda(3, 0)), (-.050, .0205 + .0025 * onda(2, 1)), (-.028, .0200 + .002 * onda(4, 2)), (-.022, .0155), (-.016, .0215 + .002 * onda(3, 3)), (.012, .0225 + .0025 * onda(2, 4)), (.030, .0205 + .002 * onda(3, 5)), (.036, .0150), (.040, .0185 + .0015 * onda(2, 0)), (.058, .0175 + .002 * onda(3, 1)), (.068, .0125), (.066, .0075), (.045, .0060), (-.02, .0055)):
            o2 = o + .006 * onda(1, 2) + .003 * onda(3, 4); prof.append(centro(o2) + r * (rr(o2) + h))
        giri.append(prof)
    pezzo("manica_" + s, anello(giri), STOFFA, col=(.86, .45, 0), direzione=lambda p, d=d: d)

# Cintura di cuoio con fibbia e passanti.
C0 = np.array([0, np.mean(X[np.abs(X[:, 2] - CINTA) < .02][:, 1]), CINTA])
def cinta(t, dz, su):
    d = np.array([math.sin(t), -math.cos(t), 0]); r = max(tocca(C0 + [0, 0, k], d) or .14 for k in (-.022, 0, .022)); return C0 + d * (r + su) + [0, 0, dz]
giri = []; N_ = 72
for i in range(N_):
    t = 2 * math.pi * i / N_; giri.append([cinta(t, z_, s_) for z_, s_ in ((-.021, -.002), (-.022, .004), (-.019, .0062), (.019, .0062), (.022, .004), (.021, -.002))])
pezzo("cintura", anello(giri), CUOIO, {"pelvis": .6, "spine_01": .4}, (1, .5, 0), lambda p: np.array([0, 0, 1.]))
def quadro(o, rx, rz, w, h, gr_, sp, tondo_=.004):
    """Cornice con foro, per fibbie."""
    bm = bmesh.new(); fuori, dentro = [(-w, -h), (w, -h), (w, h), (-w, h)], [(-w + gr_, -h + gr_), (w - gr_, -h + gr_), (w - gr_, h - gr_), (-w + gr_, h - gr_)]; n = np.cross(rx, rz); n = n if n @ (o - C0) > 0 else -n
    v = [[bm.verts.new(o + rx * x + rz * z_ + n * s_) for x, z_ in g] for g, s_ in ((fuori, 0), (fuori, sp), (dentro, sp), (dentro, 0))]
    for a_, b_ in zip(v, v[1:] + v[:1]):
        for j in range(4): bm.faces.new((a_[j], a_[(j + 1) % 4], b_[(j + 1) % 4], b_[j]))
    bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.0012, segments=2, affect='EDGES'); return bm
fib = cinta(0, 0, .0065); pezzo("fibbia", quadro(fib, np.array([1., 0, 0]), np.array([0, 0, 1.]), .027, .027, .0065, .005), FERRO, {"pelvis": .6, "spine_01": .4})
bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bm.transform(Matrix.Translation(Vector(fib + [-.004, -.0045, 0])) @ Matrix.Diagonal((.042, .004, .005, 1))); bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.0012, segments=2, affect='EDGES'); pezzo("ardiglione", bm, FERRO, {"pelvis": .6, "spine_01": .4})

def toppa(nome, griglia, spesso, mat, col=(1, .35, 0), bordo_=True, dorso_=0.0):
    """Pezza di stoffa appoggiata sulla tuta. griglia[i][j] = punto; si alza di 'spesso' con orlo chiuso."""
    n, m = len(griglia), len(griglia[0]); P_ = np.array(griglia, float); N_ = np.zeros_like(P_)
    for i in range(n):
        for j in range(m):
            q, nn, _, _ = stoffa.find_nearest(Vector(P_[i, j])); P_[i, j] = q; N_[i, j] = nn
    for _ in range(2): N_[1:-1, 1:-1] = norma((N_[:-2, 1:-1] + N_[2:, 1:-1] + N_[1:-1, :-2] + N_[1:-1, 2:] + N_[1:-1, 1:-1]))
    bm = bmesh.new(); sopra = [[None] * m for _ in range(n)]
    for i in range(n):
        for j in range(m):
            orlo_ = min(i, n - 1 - i, j, m - 1 - j); h = spesso * (1 if orlo_ else .75) + (dorso_ * math.sin(math.pi * i / (n - 1)) * math.sin(math.pi * j / (m - 1))); sopra[i][j] = bm.verts.new(P_[i, j] + N_[i, j] * (h + .0015))
    for i in range(n - 1):
        for j in range(m - 1): bm.faces.new((sopra[i][j], sopra[i + 1][j], sopra[i + 1][j + 1], sopra[i][j + 1]))
    giro = [(i, 0) for i in range(n)] + [(n - 1, j) for j in range(1, m)] + [(i, m - 1) for i in range(n - 2, -1, -1)] + [(0, j) for j in range(m - 2, 0, -1)]
    sotto = [bm.verts.new(P_[i, j] - N_[i, j] * .003) for i, j in giro]
    for k in range(len(giro)): a_, b_ = giro[k], giro[(k + 1) % len(giro)]; bm.faces.new((sopra[a_[0]][a_[1]], sopra[b_[0]][b_[1]], sotto[(k + 1) % len(giro)], sotto[k]))
    return pezzo(nome, bm, mat, col=col)
def davanti(x, z_, y0=0.0):
    c_ = stoffa.ray_cast(Vector((x, -.5, z_)), Vector((0, 1, 0)), 1.0); return np.array(c_[0]) if c_[0] else np.array([x, -.1, z_])
def fuori(z_, y, s):
    c_ = stoffa.ray_cast(Vector((.45 * s, y, z_)), Vector((-s, 0, 0)), .45); return np.array(c_[0]) if c_[0] else np.array([.15 * s, y, z_])
lin = lambda a_, b_, k: [a_ + (b_ - a_) * i / (k - 1) for i in range(k)]
# Listino con i bottoni, taschini con la patta, tasche sulle cosce, fettucce della cintura.
toppa("listino", [[davanti(x, z_) for x in lin(-.021, .021, 4)] for z_ in lin(1.075, 1.445, 30)], .0032, STOFFA, (.95, .25, 0))
for s in (-1, 1):
    toppa(f"taschino{s}", [[davanti(s * x, z_) for x in lin(.048, .128, 8)] for z_ in lin(1.225, 1.325, 9)], .0030, STOFFA, (.97, .35, 0), dorso_=.004)
    toppa(f"patta{s}", [[davanti(s * x, z_ - .010 * (1 - abs(x - .088) / .043) * (z_ < 1.312)) for x in lin(.045, .131, 9)] for z_ in lin(1.300, 1.342, 5)], .0062, STOFFA, (1, .25, 0), dorso_=.002)
    toppa(f"tasca{s}", [[fuori(z_, y, s) for y in lin(-.075, .055, 9)] for z_ in lin(.600, .760, 11)], .0036, STOFFA, (.95, .55, 0), dorso_=.007)
    toppa(f"tasca_patta{s}", [[fuori(z_, y, s) for y in lin(-.079, .059, 9)] for z_ in lin(.728, .782, 6)], .0078, STOFFA, (1, .4, 0), dorso_=.002)
for t in (-.62, .62, 1.9, -1.9, math.pi):  # passanti: fettucce che scavalcano la cintura
    bm = bmesh.new(); g = []
    for z_, su_ in ((-.034, -.002), (-.033, .0055), (-.026, .0085), (-.012, .0098), (.012, .0098), (.026, .0085), (.033, .0055), (.034, -.002)): g.append([bm.verts.new(cinta(t + q / .16, z_, su_ - .0012 * (abs(q) > .006))) for q in (-.007, -.005, .005, .007)])
    for a_, b_ in zip(g, g[1:]):
        for j in range(3): bm.faces.new((a_[j], a_[j + 1], b_[j + 1], b_[j]))
    pezzo(f"passante{t:.1f}", bm, STOFFA, {"pelvis": .6, "spine_01": .4}, (1, .35, 0))
def bottone(p, n, r=.0072):
    bm = bmesh.new(); q = Vector((0, 0, 1)).rotation_difference(Vector(n)).to_matrix().to_4x4(); pr = [(0, .0030), (r * .55, .0030), (r * .72, .0038), (r * .95, .0034), (r, .0018), (r * .95, 0)]; g = [[bm.verts.new((x * math.cos(k * math.pi / 9), x * math.sin(k * math.pi / 9), h)) for x, h in pr] for k in range(18)]
    for a_, b_ in zip(g, g[1:] + g[:1]):
        for j in range(len(pr) - 1): bm.faces.new((a_[j], b_[j], b_[j + 1], a_[j + 1]))
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bm.transform(Matrix.Translation(Vector(p)) @ q); return bm
for k, z_ in enumerate(lin(1.115, 1.405, 5)): p = davanti(0, z_); n = np.array(stoffa.find_nearest(Vector(p))[1]); pezzo(f"bottone{k}", bottone(p + n * .0045, n), FERRO)
for s in (-1, 1): p = davanti(s * .088, 1.301); n = np.array(stoffa.find_nearest(Vector(p))[1]); pezzo(f"bottone_t{s}", bottone(p + n * .0075, n), FERRO)
# Sprone: dalle spalle al collo, cucito sopra la tuta. Poi colletto aperto e girocollo della maglia.
collo = X[orlo & (X[:, 2] > 1.38)]; cc = collo.mean(0); ang = np.arctan2(collo[:, 0] - cc[0], -(collo[:, 1] - cc[1])); od = np.argsort(ang); ang, collo = ang[od], collo[od]; N_ = 72
base = pos["neck_01"] + [0, -.012, .012]; print("TUTA collo", base.round(3), "orlo", collo.min(0).round(3), collo.max(0).round(3))
def bordo_collo(t): return base + np.array([.072 * math.sin(t), -.074 * math.cos(t) - .010 * math.cos(t), -.030 * math.cos(t) ** 1 - .010])
giri, colletto, sotto = [], [], []
for i in range(N_):
    t = -math.pi + 2 * math.pi * (i + .5) / N_; p = np.array([np.interp(t, ang, collo[:, k], period=2 * math.pi) for k in range(3)]); q = bordo_collo(t); d = norma((q - base) * [1, 1, 0]); n0 = np.array(stoffa.find_nearest(Vector(p))[1])
    f0 = p + norma(p - q) * .014; w_ = stoffa.find_nearest(Vector(f0)); f0 = np.array(w_[0] + w_[1] * .0022); prof = [f0 - n0 * .006, f0]
    for k in range(1, 9):
        u = k / 8; c_ = p + (q - p) * u; prof.append(c_ + np.array([0, 0, 1.]) * (.020 * math.sin(math.pi * u) * abs(math.sin(t)) + .004) + d * .002 + n0 * .0045 * (1 - u) + np.array([0, 0, .0016 * math.sin(9 * t + 5 * u)]) * math.sin(math.pi * u))
    giri.append(prof + [q - np.array([0, 0, .012])])
    ap = 1 - .9 * math.exp(-(t / .30) ** 2); punta = math.exp(-((abs(t) - .46) / .15) ** 2); o = q + d * .003
    colletto.append([o + d * a_ * ap + np.array([0, 0, h * (.25 + .75 * ap)]) for a_, h in ((-.003, -.010), (-.004, .014), (-.002, .030), (.003, .036), (.009, .034), (.020 + .008 * punta, .014), (.030 + .016 * punta, -.008 - .022 * punta), (.033 + .016 * punta, -.012 - .025 * punta), (.029 + .015 * punta, -.012 - .024 * punta), (.012, .008), (.004, .004))])
    sotto.append([q - d * a_ + np.array([0, 0, h]) for a_, h in ((.006, -.03), (.010, .006), (.012, .012), (.017, .012), (.019, .006), (.016, -.03))])
def aperto(giri):
    bm = bmesh.new(); g = [[bm.verts.new(p) for p in giro] for giro in giri]
    for a_, b_ in zip(g, g[1:] + g[:1]):
        for j in range(len(a_) - 1): bm.faces.new((a_[j], b_[j], b_[j + 1], a_[j + 1]))
    return bm
o = pezzo("sprone", aperto(giri), STOFFA, col=(.97, .35, 0))
for nome, g_, m_, k_ in (("colletto", colletto, STOFFA, (.95, .5, 0)), ("maglia", sotto, MAGLIA, (.9, .3, 0))): pezzo(nome, anello(g_), m_, {"spine_05": .8, "neck_01": .0, "clavicle_l": .1, "clavicle_r": .1}, k_)

# --- Testa e scarpe dal corpo di prima.
_, vecchi, nuovi = carica("vecchio.fbx"); vec = vecchi[0]; vm = vec.matrix_world.copy(); vec.parent = None; vec.modifiers.clear(); vec.data.transform(vm); vec.matrix_world = Matrix.Identity(4)
for o in nuovi:
    if o is not vec: bpy.data.objects.remove(o)
nomi_m = [m.name.split(".")[0] for m in vec.data.materials]; ossa_v = {g.index: g.name for g in vec.vertex_groups}
via = {"elia_vesti", "elia_cintura"}; bm = bmesh.new(); bm.from_mesh(vec.data); dl = bm.verts.layers.deform.verify()
capo = lambda v: sum(w for g, w in v[dl].items() if ossa_v[g].startswith(("neck", "head"))) > .5
bmesh.ops.delete(bm, geom=[f for f in bm.faces if nomi_m[f.material_index] in via or (nomi_m[f.material_index] == "elia_pelle" and not all(capo(v) for v in f.verts)) or (nomi_m[f.material_index] == "elia_scarpe" and max(v.co.z for v in f.verts) > .135)], context='FACES'); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
testa = Vector(pos["head"])
for v in bm.verts:
    if capo(v): v.co = testa + (v.co - testa) * .88
bm.to_mesh(vec.data); bm.free()
fuoriv = np.array([v.co for v in vec.data.vertices]); sc_v = {v for f in vec.data.polygons if nomi_m[f.material_index] == "elia_chiave" for v in f.vertices}
if sc_v:  # la chiave appesa si sposta fuori dalla stoffa nuova
    q = list(sc_v); m_ = fuoriv[q].mean(0); d = norma((m_ - C0) * [1, 1, 0]); r = tocca([C0[0], C0[1], m_[2]], d) or .15; sp = r + .012 - min((fuoriv[k] - C0) @ d for k in q)
    for k in q: vec.data.vertices[k].co = Vector(fuoriv[k] + d * sp)
for l in list(vec.data.uv_layers)[1:]: vec.data.uv_layers.remove(l)
vec.data.uv_layers[0].name = "UVMap"; tinge(vec.data, (1, .3, 0)); pesi(tuta, WT, nomi)
for m in vec.data.materials: m.name = m.name.split(".")[0]
if "Col" not in braccia.data.color_attributes: tinge(braccia.data, (1, 0, 0)); tinge(peli.data, (1, 0, 0))

if ARG:
    for m, c_ in (("elia_pelle", (.5, .32, .24)), ("elia_scarpe", (.045, .035, .03)), ("elia_capelli", (.05, .03, .02))): materiale(m, c_); [bpy.data.materials[m].node_tree.links.remove(l) for l in list(bpy.data.materials[m].node_tree.links) if l.to_socket.name in ("Base Color", "Alpha")]
    luce, foto = scena_foto(620, 1000); luce((-1.6, -2.2, 2.4), (0, 0, 1), 90, .8); luce((1.8, .8, 1.8), (0, 0, 1.1), 45, 1); corpo.hide_render = True
    b = STOFFA.node_tree.nodes["Principled BSDF"]; at = STOFFA.node_tree.nodes.new("ShaderNodeAttribute"); at.attribute_name = "Col"; mx = STOFFA.node_tree.nodes.new("ShaderNodeSeparateColor"); mu = STOFFA.node_tree.nodes.new("ShaderNodeMix"); mu.data_type = 'RGBA'; mu.inputs["A"].default_value = (.018, .028, .045, 1); mu.inputs["B"].default_value = (.075, .115, .18, 1)
    STOFFA.node_tree.links.new(at.outputs[0], mx.inputs[0]); STOFFA.node_tree.links.new(mx.outputs[0], mu.inputs["Factor"]); STOFFA.node_tree.links.new(mu.outputs["Result"], b.inputs["Base Color"])
    for i, (da, a_, mm) in enumerate((((-.9, -3.3, 1.35), (0, 0, .86), 50), ((-.35, -1.2, 1.42), (0, 0, 1.18), 45), ((2.9, 1.2, 1.4), (0, 0, .9), 50))): foto(f"{ARG[0]}/t{i}.png", da, a_, mm)
    foto(f"{ARG[0]}/t5.png", (-.55, -.75, .35), (0, 0, .10), 45); vec.hide_render = True
    c_ = (pos["lowerarm_r"] + pos["hand_r"]) / 2; foto(f"{ARG[0]}/t3.png", c_ + [-.35, -.35, .30], c_, 45); foto(f"{ARG[0]}/t4.png", (0, -.16, 1.68), (0, -.40, .55), 20, 'Y')

# --- Tutto insieme, in centimetri, sullo scheletro del manichino.
bpy.data.objects.remove(corpo); tutti = [tuta, braccia, peli, vec] + pezzi; attiva(*tutti); bpy.ops.object.join(); elia = tuta; elia.name = elia.data.name = "SKM_Elia"
bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=8); bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
usati = {f.material_index for f in elia.data.polygons}
for i in range(len(elia.data.materials) - 1, -1, -1):
    if i not in usati: elia.active_material_index = i; bpy.ops.object.material_slot_remove()
# Prima si stacca lo scheletro dal suo genitore, che porta la scala; solo dopo si cancella il resto.
attiva(A); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
for o in list(bpy.data.objects):
    if o not in (elia, A): bpy.data.objects.remove(o)
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(os.path.join(LAVORO, "elia.blend")))
elia.data.transform(Matrix.Scale(100, 4)); A.data.transform(Matrix.Scale(100, 4)); sc.unit_settings.scale_length = .01; elia.parent = A; elia.modifiers.new("ossa", 'ARMATURE').object = A; attiva(A); elia.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(LAVORO, "SKM_Elia_nuovo.fbx"), use_selection=True, object_types={'ARMATURE', 'MESH'}, axis_forward='Y', axis_up='Z', add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP', colors_type='LINEAR')
elia.data.calc_loop_triangles(); print("TUTA finita: vertici", len(elia.data.vertices), "triangoli", len(elia.data.loop_triangles), "materiali", [m.name for m in elia.data.materials])

# --- Il solo braccio destro, per le scene in cui la mano segue un oggetto e non il corpo: tiene il foglio (crea_gesti.py).
destro = {g.index for g in elia.vertex_groups if g.name.endswith("_r") and g.name.split("_")[0] in ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")}
bm = bmesh.new(); bm.from_mesh(elia.data); dl = bm.verts.layers.deform.verify()
bmesh.ops.delete(bm, geom=[v for v in bm.verts if sum(w for g, w in v[dl].items() if g in destro) < .5], context='VERTS'); bm.to_mesh(elia.data); bm.free()
usati = {f.material_index for f in elia.data.polygons}; bpy.context.view_layer.objects.active = elia
for i in range(len(elia.data.materials) - 1, -1, -1):
    if i not in usati: elia.active_material_index = i; bpy.ops.object.material_slot_remove()
elia.name = elia.data.name = "SKM_Elia_Braccio"; attiva(A); elia.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(LAVORO, "SKM_Elia_Braccio.fbx"), use_selection=True, object_types={'ARMATURE', 'MESH'}, axis_forward='Y', axis_up='Z', add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP', colors_type='LINEAR')
print("TUTA braccio: vertici", len(elia.data.vertices), "materiali", [m.name for m in elia.data.materials])
