"""Le fotografie appese in officina, scattate in Blender con le auto e le persone del gioco: raccontano chi era Elia prima.

blender -b --factory-startup -P crea_foto.py -- cartella_uscita [vittoria inaugurazione notte] [campioni]
Servono modelli/unreal e SKM_Elia.fbx (Elia con lo scheletro, da crea_elia.py: resta fuori da Git). Bordi e scritte li aggiunge crea_ricordi.ps1.
"""
import bpy, json, math, os, random, sys
from mathutils import Matrix, Vector
import numpy as np

ARG = sys.argv[sys.argv.index("--") + 1:]; USCITA = os.path.abspath(ARG[0]); os.makedirs(USCITA, exist_ok=True)
QUALI = [a for a in ARG[1:] if a.isalpha()] or ["vittoria", "inaugurazione", "notte"]; CAMPIONI = next((int(a) for a in ARG[1:] if a.isdigit()), 160)
RAD = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")); MOD = os.path.join(RAD, "modelli", "unreal")
VERI = json.load(open(os.path.join(MOD, "veri.json"), encoding="utf-8"))["materiali"]; ELIA = os.path.join(RAD, "Unreal", "Saved", "strumenti_prova", "SKM_Elia.fbx")
T, caso = Matrix.Translation, random.Random(7)
def giro(g, asse="Z"): return Matrix.Rotation(math.radians(g), 4, asse)

def tinta(nome, base, ruvido=.6, metallo=0., luce=0., vernice=0.):
    m = bpy.data.materials.new(nome); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*base, 1); b.inputs["Roughness"].default_value = ruvido; b.inputs["Metallic"].default_value = metallo; b.inputs["Coat Weight"].default_value = vernice
    if luce: b.inputs["Emission Color"].default_value = (*base, 1); b.inputs["Emission Strength"].default_value = luce
    return m
def rumore(m, scala, quanto, rilievo=0.):
    """Macchie e grana: nessuna superficie vera e tutta uguale."""
    n, l, b = m.node_tree.nodes, m.node_tree.links, m.node_tree.nodes["Principled BSDF"]; c = tuple(b.inputs["Base Color"].default_value)
    r = n.new("ShaderNodeTexNoise"); r.inputs["Scale"].default_value = scala; r.inputs["Detail"].default_value = 9; s = n.new("ShaderNodeValToRGB"); s.color_ramp.elements[0].position, s.color_ramp.elements[1].position = .35, .68
    s.color_ramp.elements[0].color = (*[x * (1 - quanto) for x in c[:3]], 1); s.color_ramp.elements[1].color = (*[min(1, x * (1 + quanto)) for x in c[:3]], 1); g = n.new("ShaderNodeTexCoord"); l.new(g.outputs["Object"], r.inputs["Vector"]); l.new(r.outputs["Fac"], s.inputs["Fac"]); l.new(s.outputs["Color"], b.inputs["Base Color"])
    if rilievo: u = n.new("ShaderNodeBump"); u.inputs["Strength"].default_value = rilievo; u.inputs["Distance"].default_value = .02; l.new(r.outputs["Fac"], u.inputs["Height"]); l.new(u.outputs["Normal"], b.inputs["Normal"])
    return m
def vero(nome):
    nome = nome.split(".")[0]; m = bpy.data.materials.get("R_" + nome)
    if m: return m
    d = VERI.get(nome) or {"base": [.20, .13, .08] if "cintura" in nome else [.5, .5, .5], "ruvido": .5, "metallo": .9 if "chiave" in nome else 0, "ritaglio": False, "vetro": False}
    m = tinta("R_" + nome, d["base"], d["ruvido"], d["metallo"], vernice=1. if d.get("vernice") else 0.); n, l, b = m.node_tree.nodes, m.node_tree.links, m.node_tree.nodes["Principled BSDF"]
    if "colore" in d:
        t = n.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(os.path.join(MOD, d["colore"]), check_existing=True); l.new(t.outputs["Color"], b.inputs["Base Color"])
        if d["ritaglio"]: l.new(t.outputs["Alpha"], b.inputs["Alpha"])
    if d["vetro"]: b.inputs["Alpha"].default_value = .45; b.inputs["Roughness"].default_value = .02; b.inputs["Coat Weight"].default_value = 1
    return m
def carica(file, dove=Matrix.Identity(4)):
    prima = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=file if os.path.isabs(file) else os.path.join(MOD, file + ".fbx")); nuovi = [o for o in bpy.data.objects if o not in prima]
    for o in nuovi:
        if o.type == "MESH":
            for s in o.material_slots:
                if s.material: s.material = vero(s.material.name)
    for o in nuovi:
        if not o.parent: o.matrix_world = dove @ o.matrix_world
    bpy.context.view_layer.update(); return nuovi
def auto(dove, cofano=0.):
    carica("auto_scura", dove @ T((0, 0, .0))); carica("auto_dentro", dove); carica("auto_cofano", dove @ T((-.73, 0, .95)) @ giro(cofano, "Y"))
def blocco(misure, m, dove, smusso=.0):
    bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.object; o.matrix_world = dove @ Matrix.Diagonal((*misure, 1)); o.data.materials.append(m)
    if smusso: bpy.ops.object.transform_apply(location=False, rotation=False, scale=True); k = o.modifiers.new("s", "BEVEL"); k.width, k.segments = smusso, 3
    return o
def tubo(r, h, m, dove, lati=32):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=h, vertices=lati); o = bpy.context.object; o.matrix_world = dove; o.data.materials.append(m); bpy.ops.object.shade_smooth_by_angle(angle=.6); return o
def scritta(testo, alto, m, dove, spesso=.01, tipo="arialbd.ttf"):
    c = bpy.data.curves.new("t", "FONT"); c.body = testo; c.size = alto; c.extrude = spesso; c.align_x = "CENTER"; c.align_y = "CENTER"; f = os.path.join("C:/Windows/Fonts", tipo)
    if os.path.exists(f): c.font = bpy.data.fonts.load(f, check_existing=True)
    o = bpy.data.objects.new("t", c); bpy.context.scene.collection.objects.link(o); o.matrix_world = dove @ giro(90, "X"); c.materials.append(m); return o
def coppa(dove, m, base, scala=1.):
    """La stessa coppa che sta sulla mensola: base di marmo, stelo, calice e due manici."""
    p = [(.0, .10), (.030, .10), (.034, .108), (.018, .125), (.012, .150), (.020, .162), (.012, .175), (.016, .195), (.045, .215), (.066, .255), (.074, .305), (.078, .350), (.082, .354), (.078, .357), (.070, .352), (.064, .300), (.050, .245), (.0, .222)]
    me = bpy.data.meshes.new("coppa"); n = 48; v = [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n), z) for r, z in p for i in range(n)]; f = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(p) - 1) for i in range(n)]
    me.from_pydata(v, [], f); me.materials.append(m); o = bpy.data.objects.new("coppa", me); bpy.context.scene.collection.objects.link(o); o.matrix_world = dove @ Matrix.Scale(scala, 4); [setattr(q, "use_smooth", True) for q in me.polygons]
    for s in (-1, 1):
        c = bpy.data.curves.new("m", "CURVE"); c.dimensions = "3D"; c.bevel_depth = .006; g = c.splines.new("BEZIER"); q = [(s * .072, 0, .335), (s * .125, 0, .330), (s * .118, 0, .262), (s * .056, 0, .240)]; g.bezier_points.add(len(q) - 1)
        for b, x in zip(g.bezier_points, q): b.co = x; b.handle_left_type = b.handle_right_type = "AUTO"
        c.materials.append(m); h = bpy.data.objects.new("m", c); bpy.context.scene.collection.objects.link(h); h.matrix_world = o.matrix_world
    blocco((.12, .12, .10), base, dove @ Matrix.Scale(scala, 4) @ T((0, 0, .05)), .006)
def elia(dove, giri):
    """giri: osso, asse nel mondo del corpo (guarda verso -Y, la sua destra e -X), gradi."""
    n = carica(ELIA); a = next(o for o in n if o.type == "ARMATURE"); bpy.context.view_layer.objects.active = a
    for osso, asse, g in giri:
        b = a.pose.bones[osso]; m = a.matrix_world @ b.matrix; c = T(m.translation); b.matrix = a.matrix_world.inverted() @ (c @ Matrix.Rotation(math.radians(g), 4, Vector(asse)) @ c.inverted() @ m); bpy.context.view_layer.update()
    a.matrix_world = dove @ a.matrix_world; bpy.context.view_layer.update(); return a
def pugno(l, g=62): return [(f"{d}_0{j}_{l}", (0, 1, 0), (g if l == "r" else -g) * (1 if j < 3 else .7)) for d in ("index", "middle", "ring", "pinky") for j in (1, 2, 3)]

def scena():
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.samples = CAMPIONI; s.cycles.use_denoising = True; s.cycles.max_bounces = 6; s.cycles.transparent_max_bounces = 48
    try:
        q = bpy.context.preferences.addons["cycles"].preferences; q.compute_device_type = "OPTIX"; q.get_devices(); [setattr(d, "use", d.type == "OPTIX") for d in q.devices]; s.cycles.device = "GPU"
    except Exception as e: print("senza scheda video:", e)
    s.view_settings.view_transform = "AgX"; s.view_settings.look = "AgX - Medium High Contrast"; s.world = bpy.data.worlds.new("w"); s.world.use_nodes = True; return s
def cielo(s, alto, verso, forza):
    n, l = s.world.node_tree.nodes, s.world.node_tree.links; t = n.new("ShaderNodeTexSky"); t.sky_type = "NISHITA"; t.sun_elevation, t.sun_rotation, t.sun_size = math.radians(alto), math.radians(verso), math.radians(1.2); t.dust_density = 2.2; l.new(t.outputs[0], n["Background"].inputs[0]); n["Background"].inputs[1].default_value = forza
def luce(tipo, dove, energia, colore, misura=.3, mira=None):
    d = bpy.data.lights.new("l", tipo); d.energy, d.color = energia, colore
    if tipo == "AREA": d.size = misura
    else: d.shadow_soft_size = misura
    o = bpy.data.objects.new("l", d); bpy.context.scene.collection.objects.link(o); o.location = dove
    if mira: o.rotation_euler = (Vector(mira) - Vector(dove)).to_track_quat("-Z", "Y").to_euler()
    return o
def scatta(s, nome, da, a, mm, fuoco, f, w, h, espone=0., scolora=(1., .97, .90), alza=.05, grana=.035, piega=0.):
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); s.collection.objects.link(c); s.camera = c; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat("-Z", "Y").to_euler(); c.rotation_euler.rotate_axis("Z", math.radians(piega)); c.data.lens = mm
    c.data.dof.use_dof = True; c.data.dof.focus_distance = (Vector(fuoco) - Vector(da)).length; c.data.dof.aperture_fstop = f; s.view_settings.exposure = espone
    s.render.resolution_x, s.render.resolution_y = w, h; s.render.image_settings.file_format = "PNG"; via = os.path.join(USCITA, f"foto_{nome}_cruda.png"); s.render.filepath = via; bpy.ops.render.render(write_still=True)
    # La stampa: neri che non sono piu neri, colori scaldati dal tempo, un po' di grana, angoli piu scuri.
    i = bpy.data.images.load(via); p = np.array(i.pixels[:], dtype=np.float32).reshape(h, w, 4); x = p[..., :3]; g = x.mean(axis=2, keepdims=True); x = g + (x - g) * .86; x = alza + x * (1 - alza - .03); x *= np.array(scolora, dtype=np.float32)
    yy, xx = np.mgrid[0:h, 0:w]; v = ((xx / w - .5) ** 2 + (yy / h - .5) ** 2); x *= (1 - .55 * v)[..., None]; x += np.random.default_rng(3).normal(0, grana, (h, w, 1)) * (.35 + .65 * (1 - g)); p[..., :3] = np.clip(x, 0, 1); p[..., 3] = 1
    o = bpy.data.images.new("o", w, h); o.pixels = p.ravel(); o.filepath_raw = os.path.join(USCITA, f"foto_{nome}.png"); o.file_format = "PNG"; o.save(); os.remove(via); print("FOTO", nome, w, h)

ORO = dict(base=(.86, .62, .22), ruvido=.18, metallo=1.); MARMO = dict(base=(.02, .02, .022), ruvido=.12)
def bosco(quanti, x0, x1, y0, y1, quota, alti=(7, 13)):
    base = [carica(f"vero_abete{k}")[0] for k in range(4)]
    for o in base: o.hide_render = True
    for _ in range(quanti):
        x, y = caso.uniform(x0, x1), caso.uniform(y0, y1); k = caso.choice(base)
        for g in (0, 90): o = k.copy(); o.hide_render = False; bpy.context.scene.collection.objects.link(o); h = caso.uniform(*alti); o.matrix_world = T((x, y, quota(x, y) - .3)) @ giro(g + caso.uniform(-20, 20)) @ Matrix.Diagonal((h, h, h, 1))
def terreno(quota, m, lato=160, passi=90):
    v, f = [], []
    for j in range(passi + 1):
        for i in range(passi + 1): x, y = -lato / 2 + lato * i / passi, -lato / 2 + lato * j / passi; v.append((x, y, quota(x, y)))
    for j in range(passi):
        for i in range(passi): a = j * (passi + 1) + i; f.append((a, a + 1, a + passi + 2, a + passi + 1))
    me = bpy.data.meshes.new("terra"); me.from_pydata(v, [], f); me.materials.append(m); [setattr(q, "use_smooth", True) for q in me.polygons]; o = bpy.data.objects.new("terra", me); bpy.context.scene.collection.objects.link(o)

def vittoria():
    """In cima alla salita: lui con la coppa in alto, la coupe che ha rifatto da solo, Bruno che applaude."""
    s = scena(); cielo(s, 24, 238, .16)
    def quota(x, y): d = max(0, y - 5.2); return -.04 + (0 if d == 0 else .34 * d ** 1.12 * (1 + .25 * math.sin(x * .11)) + .5 * math.sin(x * .31 + y * .2)) if y > 0 else -.04 - .16 * max(0, -y - 9)
    terreno(quota, rumore(tinta("erba", (.090, .115, .035), .95), 1.4, .55, .8)); bosco(150, -60, 60, 11, 60, quota)
    blocco((70, 9.4, .08), rumore(tinta("asfalto", (.075, .075, .078), .86), 60, .35, .35), T((0, 0, -.03))); bianco = rumore(tinta("bianco", (.74, .73, .70), .6), 12, .2)
    for y in (-4.35, 4.35): blocco((70, .12, .012), bianco, T((0, y, .012)))
    paglia = rumore(tinta("paglia", (.52, .37, .13), .95), 38, .5, 1.); rosso = tinta("rosso", (.55, .025, .02), .45)
    for k in range(9): blocco((1.05, .48, .44), paglia, T((-6.4 + 1.5 * k, 5.0 + caso.uniform(-.12, .12), .22)) @ giro(caso.uniform(-7, 7)), .05); blocco((1.05, .48, .44), paglia, T((-5.6 + 1.5 * k, 5.05 + caso.uniform(-.1, .1), .66)) @ giro(caso.uniform(-9, 9)), .05) if k % 2 else None
    # lo striscione del traguardo attraversa la strada dietro l'auto
    for y in (-4.8, 4.75): tubo(.055, 4.6, tinta("palo", (.6, .6, .6), .4, .8), T((3.4, y, 2.3)))
    blocco((.03, 9.4, .92), rosso, T((3.4, 0, 3.98))); scritta("ARRIVO", .62, bianco, T((3.375, .0, 3.98)) @ giro(-90)); [blocco((.034, .24, .23), bianco if (k + j) % 2 else tinta("n", (.02, .02, .02), .5), T((3.4, 3.42 + .24 * k, 3.64 + .23 * j))) for k in range(5) for j in range(4)]; [blocco((.034, .24, .23), bianco if (k + j) % 2 else tinta("n", (.02, .02, .02), .5), T((3.4, -4.38 + .24 * k, 3.64 + .23 * j))) for k in range(5) for j in range(4)]
    auto(T((.35, .35, 0)) @ giro(24))
    su = [("upperarm_r", (0, 1, 0), 112), ("upperarm_r", (1, 0, 0), 14), ("lowerarm_r", (0, 1, 0), 12), ("upperarm_l", (0, 1, 0), 22), ("upperarm_l", (1, 0, 0), 26), ("lowerarm_l", (1, 0, 0), 46), ("lowerarm_l", (0, 0, 1), -34), ("head", (0, 0, 1), 9), ("head", (1, 0, 0), -7), ("spine_03", (0, 0, 1), 5)]
    a = elia(T((-2.25, -1.35, 0)) @ giro(-62), su + pugno("r") + pugno("l", 30)); mano = a.matrix_world @ a.pose.bones["middle_02_r"].matrix.translation
    coppa(T(mano) @ giro(-40) @ giro(9, "X") @ T((0, 0, -.06)), tinta("oro", **ORO), tinta("marmo", **MARMO), 1.25)
    carica("vera_bruno_fermo", T((-.75, 2.05, 0)) @ giro(196)); carica("vera_bruno_fermo", T((4.6, 2.9, 0)) @ giro(200)); carica("vera_elia_banco", T((5.4, 3.5, 0)) @ giro(190)); carica("vera_bruno_fermo", T((5.9, -3.4, 0)) @ giro(150))
    colori = [tinta(f"c{k}", c, .6) for k, c in enumerate(((.9, .75, .1), (.1, .35, .8), (.85, .1, .1), (.9, .9, .9)))]                     # coriandoli
    for _ in range(170): blocco((.022, .016, .001), caso.choice(colori), T((caso.uniform(-4, 3.5), caso.uniform(-2.8, 3.2), caso.uniform(.2, 3.6))) @ giro(caso.uniform(0, 360), "X") @ giro(caso.uniform(0, 360), "Y"))
    for _ in range(150): blocco((.022, .016, .001), caso.choice(colori), T((caso.uniform(-5, 2), caso.uniform(-3, 3), .012)) @ giro(caso.uniform(0, 360)))
    luce("AREA", (-7, -5, 3.2), 90, (1, .90, .76), 3, (-1.5, 0, 1))
    scatta(s, "vittoria", (-6.6, -3.55, 1.42), (-.55, .15, 1.34), 36, (-2.25, -1.35, 1.5), 3.2, 1500, 1050, .15, (1., .965, .88), .035, .022)

def inaugurazione():
    """Il primo giorno: due soci davanti alla serranda, l'insegna appena accesa."""
    s = scena(); cielo(s, 34, 196, .13); muro = rumore(tinta("muro", (.52, .43, .30), .92), 3.2, .25, .25); terreno(lambda x, y: -.02, rumore(tinta("piazzale", (.17, .165, .155), .9), 7, .4, .4), 60, 4)
    blocco((16, .4, 5.4), muro, T((0, 4.2, 2.7))); blocco((16.2, .6, .28), tinta("cornice", (.30, .27, .22), .8), T((0, 4.1, 5.4))); lam = rumore(tinta("serranda", (.10, .17, .24), .45, .5), 5, .3)
    for k in range(20): tubo(.085, 4.4, lam, T((.5, 3.98, .10 + .165 * k)) @ giro(90, "Y"), 16)
    for x in (-1.78, 2.78): blocco((.14, .18, 3.5), tinta("guida", (.25, .26, .27), .4, .8), T((x, 3.93, 1.75)))
    blocco((5.4, .14, .82), tinta("insegna", (.012, .016, .022), .3), T((.5, 3.92, 4.18)), .02); scritta("SERRA GARAGE", .46, tinta("neon", (1, .52, .12), luce=3.2), T((.5, 3.835, 4.20)), .012)
    blocco((1.3, .10, 2.2), tinta("porta", (.05, .13, .16), .5), T((-4.0, 3.97, 1.1)), .01); blocco((.75, .04, .95), tinta("vetro", (.10, .13, .15), .05), T((-4.0, 3.91, 1.45))); [tubo(.33, .24, vero("auto_gomma"), T((5.0 + .05 * k, 3.45, .13 + .245 * k)), 40) for k in range(4)]
    auto(T((1.35, .95, 0)) @ giro(-157)); nastro = tinta("nastro", (.62, .02, .02), .35); blocco((4.7, .012, .09), nastro, T((.5, 3.72, 1.12)) @ giro(1.5, "Y"))
    fianchi = [("upperarm_r", (0, 1, 0), 4), ("upperarm_r", (1, 0, 0), -12), ("lowerarm_r", (0, 1, 0), -88), ("lowerarm_r", (1, 0, 0), 16), ("upperarm_l", (0, 1, 0), 30), ("lowerarm_l", (1, 0, 0), 14), ("head", (0, 0, 1), -6), ("head", (1, 0, 0), -4)]
    elia(T((-1.65, -1.35, 0)) @ giro(8), fianchi + pugno("r", 40) + pugno("l", 26)); carica("vera_bruno_fermo", T((-.72, -1.22, 0)) @ giro(-96))
    scatta(s, "inaugurazione", (-1.5, -6.9, 1.42), (-.05, 1.2, 1.62), 34, (-1.2, -1.3, 1.4), 5.6, 1200, 900, .1, (1., .955, .84), .055, .024)

def notte():
    """Le tre di notte: il cofano aperto, una lampada, lui dentro fino alle spalle."""
    s = scena(); n = s.world.node_tree.nodes["Background"]; n.inputs[0].default_value = (.05, .08, .14, 1); n.inputs[1].default_value = .10
    terreno(lambda x, y: 0, rumore(tinta("cemento", (.12, .118, .11), .55), 3, .4, .2), 30, 4); blocco((14, .3, 4), rumore(tinta("muro", (.16, .17, .16), .9), 2, .3, .2), T((0, 3.4, 2))); blocco((.3, 9, 4), rumore(tinta("muro2", (.15, .16, .155), .9), 2, .3, .2), T((3.9, 0, 2)))
    blocco((3.4, .03, 1.1), tinta("pannello", (.22, .15, .08), .8), T((-.6, 3.22, 1.75))); ferro = tinta("ferro", (.5, .51, .53), .3, 1.)
    for k in range(13): h = .20 + .035 * k; tubo(.011, h, ferro, T((-2.05 + .24 * k, 3.18, 2.12 - h / 2)), 10); tubo(.026, .018, ferro, T((-2.05 + .24 * k, 3.18, 2.13)) @ giro(90, "X"), 14)
    auto(T((.6, .2, 0)) @ giro(12), 50); carica("a1_dyn_motore", T((.6, .2, 0)) @ giro(12) @ T((0, 0, 0))); carica("vera_elia_cofano", T((-1.86, -.95, 0)) @ giro(38))
    luce("POINT", (-.85, .35, 1.42), 70, (1, .70, .38), .04); luce("AREA", (-3.2, 2.7, 3.2), 110, (.62, .78, 1), .7, (-1, 0, .8)); luce("AREA", (2.6, -2.9, 2.6), 40, (1, .8, .6), .8, (0, 0, 1)); tubo(.030, .15, tinta("lampadina", (1, .75, .42), luce=22), T((-.85, .35, 1.42)) @ giro(80, "Y"), 20)
    scatta(s, "notte", (-1.0, -4.1, 1.62), (-1.05, -.25, 1.08), 34, (-1.6, -.7, 1.3), 2.8, 1080, 1080, 1.0, (1., .93, .80), .05, .035, 2.5)

for q in QUALI: globals()[q]()
