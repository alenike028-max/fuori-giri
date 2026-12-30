"""I dettagli dell'officina che si guardano da vicino: la scheda di lavoro, la mano che la tiene, la pulsantiera del ponte.

powershell -File crea_scheda.ps1 cartella_carta
blender -b --factory-startup -P crea_dettagli.py -- modelli/unreal cartella_carta [cartella_foto]
"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *  # noqa: E402,F403

CARTA = os.path.abspath(ARG[1])
COLORI.update({"scheda": (.8, .75, .62), "scheda_retro": (.72, .66, .52), "elia_pelle": (.6, .36, .26), "det_manica": (.05, .07, .12), "det_guscio": (.45, .46, .46), "det_nero": (.02, .02, .02), "det_rosso": (.5, .02, .015),
               "det_giallo": (.75, .5, .03), "det_vite": (.6, .61, .63), "det_targa": (.7, .7, .68), "luce_verde": (.1, .9, .3), "det_bianco": (.75, .74, .7)})
caso = np.random.default_rng(4)
W, H = 1240, 1754


def leggi(nome):
    i = bpy.data.images.load(os.path.join(CARTA, nome)); a = np.empty(W * H * 4, np.float32); i.pixels.foreach_get(a)
    return a.reshape(H, W, 4)[::-1, :, 0]  # riga zero in alto


def scrivi(nome, a, dati=False):
    i = bpy.data.images.new(nome, W, H); i.colorspace_settings.name = "Non-Color" if dati else "sRGB"
    b = np.ones((H, W, 4), np.float32); b[..., :3] = np.clip(a, 0, 1)[::-1]; i.pixels.foreach_set(b.ravel())
    i.file_format = 'JPEG'; i.filepath_raw = os.path.join(USCITA, nome); i.save(quality=93)


def rumore(scala):
    """Macchie morbide larghe circa scala punti."""
    f = np.hypot(np.fft.fftfreq(H)[:, None], np.fft.rfftfreq(W)[None]); x = np.fft.irfft2(np.fft.rfft2(caso.standard_normal((H, W))) * np.exp(-(f * scala) ** 2 * 6), (H, W)); return x / x.std()


# --- La carta: cartoncino vissuto, pieghe, ditate di grasso, un cerchio di caffe.
y, x = np.mgrid[0:H, 0:W].astype(np.float32); stampa, inchiostro = 1 - leggi("stampa.png"), 1 - leggi("inchiostro.png")
grana, macchie, nuvole = rumore(3), rumore(60), rumore(380)
carta = np.array([.80, .735, .60]) * (1 + .016 * grana + .022 * macchie + .035 * nuvole)[..., None]
bordo = np.minimum(np.minimum(x, W - x), np.minimum(y, H - y)); carta *= (1 - .20 * np.exp(-bordo / 26) * (1 + .5 * macchie))[..., None]
alto = .5 * grana * .05
for a, b, c, forza in ((0.02, 1, -.505 * H, 1), (1, .05, -.53 * W, .45), (.7, 1, -1.75 * H, .5)):  # pieghe
    d = (a * x + b * y + c) / math.hypot(a, b) + 5 * macchie * .4; alto += -forza * np.exp(-(d / 5) ** 2) + .4 * forza * np.exp(-(d / 22) ** 2); carta *= (1 - .13 * forza * np.exp(-(d / 3.5) ** 2) * (1 + .4 * grana))[..., None]
r = np.hypot(x - 965, y - 640) + 4 * macchie; ang = np.arctan2(y - 640, x - 965)
caffe = np.exp(-((r - 178) / 7) ** 2) * (.55 + .45 * np.sin(ang * 1.5 + 1)) + .14 * (r < 176) * (1 + .3 * nuvole)
carta = carta * (1 - np.clip(caffe, 0, 1)[..., None] * np.array([.30, .46, .62]))
for cx, cy, g in ((110, 1500, .3), (185, 1590, -.2), (1130, 1310, .5)):  # ditate
    u, v = (x - cx) * math.cos(g) + (y - cy) * math.sin(g), -(x - cx) * math.sin(g) + (y - cy) * math.cos(g); e = (u / 46) ** 2 + (v / 64) ** 2
    solchi = .5 + .5 * np.sin(np.hypot(u, v * .8 + 20) * .85 + macchie); carta *= (1 - .34 * np.clip(1.2 - e, 0, 1) * (.35 + .65 * solchi) * np.clip(.8 + .35 * macchie, 0, 1))[..., None]
q = np.clip(stampa * (.86 + .10 * grana), 0, 1)[..., None]; carta = carta * (1 - q) + np.array([.10, .17, .15]) * q
q = np.clip(inchiostro * (.88 + .07 * macchie + .05 * grana), 0, 1)[..., None]; carta = carta * (1 - q) + np.array([.055, .085, .33]) * q
scrivi("scheda_colore.jpg", carta)
alto -= .35 * inchiostro  # la penna incide
dy, dx = np.gradient(alto); n = np.stack((-dx * 1.6, -dy * 1.6, np.ones_like(dx)), -1); n /= np.linalg.norm(n, axis=-1, keepdims=True); scrivi("scheda_normale.jpg", n * .5 + .5, True)
scrivi("scheda_orm.jpg", np.stack((np.ones_like(x), .82 - .25 * inchiostro - .2 * np.clip(caffe, 0, 1), np.zeros_like(x)), -1), True)

# Distesa sul piano: su verso +X, chi legge ha la destra verso -Y (in Unreal +Y). Gli angoli si sollevano appena.
LA, AL = .148, .210; NX, NY = 24, 18
def curva(u, v): return .0035 * (2 * u - 1) ** 2 + .006 * max(0, u - .72) * max(0, v - .6) * 9 + .0012 * abs(u - .5) ** .5
bm = bmesh.new(); uv = bm.loops.layers.uv.new("UVMap"); g = [[bm.verts.new((AL * (i / NX - .5), LA * (.5 - j / NY), curva(i / NX, j / NY))) for j in range(NY + 1)] for i in range(NX + 1)]
sotto = [[bm.verts.new(v.co - Vector((0, 0, .0004))) for v in f] for f in g]
for i in range(NX):
    for j in range(NY):
        for k, (G, ordine) in enumerate(((g, ((0, 0), (0, 1), (1, 1), (1, 0))), (sotto, ((0, 0), (1, 0), (1, 1), (0, 1))))):
            f = bm.faces.new([G[i + a][j + b] for a, b in ordine]); f.material_index = k; f.smooth = True
            for l, (a, b) in zip(f.loops, ordine): l[uv].uv = ((j + b) / NY, (i + a) / NX)
for f in [f for f in bm.faces if f.material_index == 0][:1]:
    f.normal_update()
    if f.normal.z < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)


def fuori(nome, bm, nomi):
    me = bpy.data.meshes.new(nome); bm.to_mesh(me); [me.materials.append(mat(n)) for n in nomi]
    o = bpy.data.objects.new(nome, me); scena.collection.objects.link(o); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=os.path.join(USCITA, nome + ".fbx"), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP'); print("DETTAGLIO", nome, len(me.polygons), [round(v, 3) for v in o.dimensions]); return o
scheda = fuori("scheda", bm, ["scheda", "scheda_retro"])

# --- La mano destra di Elia: dita distese dietro il cartoncino, pollice piegato davanti.
prima = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=os.path.join(USCITA, "vera_mano.fbx")); nuovi = set(bpy.data.objects) - prima
corpo = next(o for o in nuovi if o.type == 'MESH'); bm = bmesh.new(); bm.from_mesh(corpo.data); bm.transform(giro(180) @ corpo.matrix_world)
alti = [v.co for v in bm.verts]; punta_x = min(c.x for c in alti); dito = [c for c in alti if c.x < punta_x + .07 and c.y > -.02 + sum(k.y for k in alti if k.x < punta_x + .01) / max(1, sum(k.x < punta_x + .01 for k in alti))]
web = Vector((punta_x + .088, sum(k.y for k in alti if k.x < punta_x + .01) / sum(k.x < punta_x + .01 for k in alti), sum(k.z for k in dito) / len(dito)))
# x verso le dita, y verso il mignolo, z dal palmo verso chi legge.
bm.transform(Matrix(((-1, 0, 0), (0, 1, 0), (0, 0, -1))).to_4x4() @ T(-web)); bm.verts.ensure_lookup_table()


def piega(base, verso, asse, gradi, lungo, largo=None, passi=6, riposo=None):
    """Piega a poco a poco tutto quello che sta oltre base lungo verso; largo limita la piega attorno a quell'asse."""
    base, verso, asse = Vector(base), Vector(verso).normalized(), Vector(asse).normalized(); dati = []
    for v in bm.verts:
        r = v.co - base; q = r.dot(verso); d = (r - verso * q); d.z = 0; dati.append((q, 1 if largo is None else min(1, max(0, (largo * 1.4 - d.length) / (largo * .4)))))
    if riposo: dati = riposo
    cardini = [base + verso * lungo * k / passi for k in range(passi)]
    for k in range(passi):
        c = cardini[k].copy()
        for v, (q, w) in zip(bm.verts, dati):
            if q > lungo * k / passi and w > 0: v.co = c + Matrix.Rotation(math.radians(gradi / passi * w), 3, asse) @ (v.co - c)
        R = Matrix.Rotation(math.radians(gradi / passi), 3, asse); cardini = [h if n <= k else c + R @ (h - c) for n, h in enumerate(cardini)]


POLLICE = (-44, 58)
estremo = min((v.co for v in bm.verts if -.075 < v.co.x < .02), key=lambda c: c.y).copy()  # la punta del pollice
POL = Vector((.68, -.73, 0)); BASE = estremo - POL * .064 + Vector((.73, .68, 0)) * .009; print("MANO pollice", [round(c, 3) for c in estremo], "medio", [round(max(v.co.x for v in bm.verts), 3)]);
POLL = [v for v in bm.verts if (v.co - BASE).dot(POL) > .004 and ((v.co - BASE) - POL * (v.co - BASE).dot(POL)).to_2d().length < .023]; POLLSET = set(POLL)
FALANGE = [((v.co - BASE).dot(POL) - .030, 1 if v in POLLSET else 0) for v in bm.verts]
FIANCO = Vector((0, 0, 1)).cross(POL)
piega((-.09, 0, 0), (-1, 0, 0), (0, 1, 0), 26, .05)                     # il polso: l'avambraccio torna verso chi legge
piega((-.02, 0, 0), (1, 0, 0), (0, 1, 0), 8, .03)                       # dita in piano con il cartoncino
piega(BASE, POL, FIANCO, POLLICE[0], .016, .024); C = BASE + POL * .040  # il pollice si alza sopra il foglio
rialzo = math.radians(-POLLICE[0]); avanti = POL * math.cos(rialzo) + Vector((0, 0, 1)) * math.sin(rialzo)
piega(BASE + avanti * .030, avanti, FIANCO, POLLICE[1], .018, riposo=FALANGE)       # e la punta torna ad appoggiarsi
print("MANO", len(bm.verts), "z", round(min(v.co.z for v in bm.verts), 3), round(max(v.co.z for v in bm.verts), 3))
G = giro(50); bm.transform(G); cima = min(POLL, key=lambda v: -((v.co - G @ BASE).dot(G.to_3x3() @ POL))).co.copy()
bm.transform(T((-.030 - cima.x, -.056 - cima.y, 0)))  # il pollice cade sul margine destro, lontano dalla scritta
sotto_ = [v.co.z for v in bm.verts if v not in POLLSET and -.104 < v.co.x < .104 and -.073 < v.co.y < .073]
su = -.0012 - max(sotto_); bm.transform(T((0, 0, su))); print("MANO spostata di", round(su, 4), "pollice", len(POLL), "tocca a", round(min(v.co.z for v in POLL if (v.co.to_2d() - Vector((-.036, -.056))).length < .012), 4))
nomi = ["elia_pelle" if "pelle" in m.name else "det_manica" for m in corpo.data.materials]
for f in bm.faces: f.smooth = True
for o in nuovi: bpy.data.objects.remove(o)
mano = fuori("mano_scheda", bm, nomi)

# --- Pulsantiera del ponte: copre quella semplice della stanza. Guarda verso +Y (in Unreal -Y).
p = Pezzo("pulsantiera"); F = T((.10, 2.072, 1.35)) @ giro(-90, 'X') @ giro(180)  # x a destra di chi guarda, y in alto, z verso chi guarda
D = lambda x, y, z=0: F @ T((x, y, z))
p.blocco((.206, .375, .10), "det_guscio", D(0, 0, -.152), .010); p.blocco((.212, .381, .006), "det_nero", D(0, 0, -.099), .003); p.blocco((.206, .375, .097), "det_guscio", D(0, 0, -.0485), .014)
for x in (-.085, .085):
    for y_ in (-.170, .170):
        p.tornito([(0, -.003), (.0075, -.003), (.0085, .0005), (.0100, .0008), (.0100, -.004)], "det_nero", 24, D(x, y_)); p.tornito([(0, .0014), (.0050, .0014), (.0064, .0003), (.0064, -.003)], "det_vite", 24, D(x, y_)); p.blocco((.0095, .0014, .0008), "det_nero", D(x, y_, .0013) @ giro(35 + 700 * x + 90 * y_), .0002)
# Fungo d'emergenza su disco giallo.
p.tornito([(0, .0015), (.047, .0015), (.0485, .0006), (.0485, -.001)], "det_giallo", 64, D(0, .092)); p.tornito([(.024, 0), (.024, .010), (.022, .012), (.0165, .012), (.0165, .022)], "det_nero", 48, D(0, .092))
p.tornito([(.016, .018), (.028, .0195), (.0325, .0235), (.0335, .028), (.0322, .0325), (.026, .0365), (.014, .0390), (0, .0396)], "det_rosso", 64, D(0, .092))
for g in range(3): arco(a := Pezzo("t"), .0185, .0208, .0383, .0392, 20 + g * 120, 95 + g * 120, "det_bianco", 14, .0003); p.unisci(a.bm, "det_bianco", D(0, .092, -.0008))
# Su e giu: ghiera cromata, tasto con la freccia; spia verde.
for y_, tinta, su in ((-.012, "det_bianco", 1), (-.082, "det_nero", -1)):
    p.tornito([(.0265, 0), (.0265, .005), (.0245, .0072), (.0212, .0072), (.0205, .003)], "det_vite", 64, D(-.03, y_)); p.tornito([(.0202, .001), (.0202, .0100), (.0188, .0116), (.012, .0112), (0, .0108)], tinta, 64, D(-.03, y_))
    bm = bmesh.new(); f = bm.faces.new([bm.verts.new((a, b * su, 0)) for a, b in ((-.0085, -.006), (.0085, -.006), (0, .009))]); e = bmesh.ops.extrude_face_region(bm, geom=[f]); bmesh.ops.translate(bm, vec=(0, 0, .0009), verts=[v for v in e["geom"] if isinstance(v, bmesh.types.BMVert)]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    p.unisci(bm, "det_nero" if su > 0 else "det_bianco", D(-.03, y_, .0108))
p.tornito([(.0165, 0), (.0165, .004), (.0148, .0058), (.0118, .0058)], "det_vite", 48, D(.052, -.047)); p.tornito([(.0118, .003), (.0112, .0075), (.007, .0102), (0, .0110)], "luce_verde", 48, D(.052, -.047))
def etichetta(testo, x, y_, alto, m="det_nero", fondo=None):
    c = bpy.data.curves.new("t", 'FONT'); c.body, c.size, c.extrude, c.align_x, c.align_y = testo, alto, .0003, 'CENTER', 'CENTER'; o = bpy.data.objects.new("t", c); scena.collection.objects.link(o)
    b = bmesh.new(); b.from_mesh(o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()); bpy.data.objects.remove(o)
    if fondo: p.blocco((*fondo, .0014), "det_targa", D(x, y_, .0002), .0004)
    p.unisci(b, m, D(x, y_, .0012 if fondo else .0004))
etichetta("PONTE 1", 0, -.143, .017, "det_nero", (.092, .026)); etichetta("STOP", 0, .154, .013, "det_rosso", (.05, .017)); etichetta("SU", .010, -.012, .010); etichetta("GIÙ", .010, -.082, .010); etichetta("LINEA", .052, -.075, .0075)
# Pressacavo e cavo che scende lungo la colonna.
G = F @ T((.03, -.187, -.06)) @ giro(90, 'X')
p.tornito([(.017, 0), (.017, .008), (.0135, .010), (.0135, .024), (.010, .029), (.0085, .029)], "det_nero", 32, G)
p.tornito([(.0078, .02), (.0078, .75), (0, .75)], "det_nero", 20, G)
puls = p.salva()

if len(ARG) > 2:
    scena.render.engine = 'BLENDER_EEVEE_NEXT'; scena.render.resolution_x, scena.render.resolution_y = 760, 620
    for n in list(COLORI):
        m = bpy.data.materials.get(n)
        if False: m.node_tree.nodes.clear(); b = m.node_tree.nodes.new("ShaderNodeBsdfPrincipled"); b.inputs[0].default_value = (.6, .36, .26, 1); m.node_tree.links.new(b.outputs[0], m.node_tree.nodes.new("ShaderNodeOutputMaterial").inputs[0]); continue
        if m: m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (*COLORI[n], 1); b.inputs["Roughness"].default_value = .45
    m = bpy.data.materials["scheda"]; t = m.node_tree.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(os.path.join(USCITA, "scheda_colore.jpg")); m.node_tree.links.new(t.outputs[0], m.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    w = bpy.data.worlds.new("w"); scena.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[1].default_value = .7
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_start = .01
    l = bpy.data.objects.new("l", bpy.data.lights.new("l", 'AREA')); l.data.size = .5; scena.collection.objects.link(l)
    def foto(k, da, a, su, luce, watt):
        z = (Vector(da) - Vector(a)).normalized(); d = Vector(su).cross(z).normalized(); c.matrix_world = Matrix((d, z.cross(d), z)).transposed().to_4x4(); c.location = da
        l.location = luce; l.data.energy = watt; l.rotation_euler = (Vector(a) - Vector(luce)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[2], f"det_{k}.png"); bpy.ops.render.render(write_still=True)
    puls.hide_render = True; foto(0, (-.03, 0, .46), (-.04, 0, 0), (1, 0, 0), (.4, .4, .6), 6); foto(1, (-.16, -.36, .22), (-.04, -.05, 0), (1, 0, 0), (.4, -.4, .6), 6)
    puls.hide_render = False; foto(2, (.02, 2.55, 1.42), (.10, 2.07, 1.34), (0, 0, 1), (-.4, 2.9, 1.9), 9); foto(3, (.30, 2.32, 1.50), (.10, 2.08, 1.40), (0, 0, 1), (-.4, 2.9, 1.9), 9)
