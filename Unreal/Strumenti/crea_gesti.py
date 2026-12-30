"""I gesti di Elia, sullo scheletro del manichino: stringere con la chiave, premere, sollevare, tenere un foglio, aggrapparsi.

blender -b --factory-startup -P crea_gesti.py -- [cartella_foto]
Scrive Intermediate/Elia/AS_Elia_<gesto>.fbx. Contengono lo scheletro di Epic: restano sul PC, non vanno in Git.
Il corpo guarda verso -Y, la sua destra e -X; tutto in centimetri, come in Unreal.
"""
import math, os, sys
import bpy
from mathutils import Matrix, Quaternion, Vector

QUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, QUI)
from corpo_base import LAVORO, attiva, carica, scena_foto

FOTO = os.path.abspath(sys.argv[sys.argv.index("--") + 1]) if "--" in sys.argv and len(sys.argv) > sys.argv.index("--") + 1 else None
bpy.ops.wm.read_factory_settings(use_empty=True)
scena = bpy.context.scene
ossa, mesh, _ = carica("manichino.fbx")
for o in mesh: bpy.data.objects.remove(o)
attiva(ossa); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
ossa.data.transform(Matrix.Scale(100, 4)); bpy.context.view_layer.update()
scena.unit_settings.scale_length = .01; scena.render.fps = 30

R = {b.name: b.matrix_local.copy() for b in ossa.data.bones}     # riposo, spazio del corpo
P = {b.name: b.parent.name if b.parent else None for b in ossa.data.bones}
def T0(n): return R[n].translation.copy()
def lungo(v, asse): return (v - asse * v.dot(asse)).normalized()


class Mano:
    """Telaio della mano a riposo: dita (dal polso alle nocche), largo (dal mignolo all'indice), palmo (dove si chiudono le dita)."""
    DITA = ("index", "middle", "ring", "pinky")
    def __init__(s, l):
        s.l = l; s.osso = "hand_" + l
        s.dita = (T0("middle_01_" + l) - T0(s.osso)).normalized(); s.largo = lungo(T0("index_01_" + l) - T0("pinky_01_" + l), s.dita)
        piega = sum(((T0(f"{d}_02_{l}") - T0(f"{d}_01_{l}")).cross(T0(f"{d}_03_{l}") - T0(f"{d}_02_{l}")).normalized() for d in s.DITA), Vector())
        s.asse = s.largo if piega.dot(s.largo) > 0 else -s.largo   # attorno a questo le dita si chiudono
        s.palmo = s.asse.cross(s.dita).normalized()
MANI = {l: Mano(l) for l in "lr"}


class Posa:
    """Una posa calcolata a parte dalle ossa di Blender: rotazione aggiunta a ogni osso e spostamento del bacino."""
    def __init__(s): s.giri, s.bacino = {}, Vector()
    def gira(s, osso, asse, gradi): s.giri[osso] = Quaternion(asse, math.radians(gradi)) @ s.giri.get(osso, Quaternion())
    def mondo(s, n):
        """Matrice dell'osso nello spazio del corpo."""
        p = P[n]; m = (s.mondo(p) @ R[p].inverted() if p else Matrix.Identity(4)) @ R[n] if p else R[n].copy()
        if n == "pelvis": m = Matrix.Translation(s.bacino) @ m
        q = s.giri.get(n)
        if q:
            r = R[n].to_3x3(); locale = (r.inverted() @ q.to_matrix() @ r).to_4x4(); m = m @ locale
        return m
    def punto(s, n): return s.mondo(n).translation.copy()
    def voltato(s, n):
        """Rotazione dal riposo alla posa, nello spazio del corpo."""
        return (s.mondo(n).to_3x3() @ R[n].to_3x3().inverted()).to_quaternion()
    def imponi(s, n, q):
        """L'osso deve essere girato di q rispetto al riposo, qualunque cosa faccia chi sta sopra."""
        s.giri.pop(n, None); s.giri[n] = s.voltato(P[n]).inverted() @ q
    def dita(s, l, chiuse, pollice=("riposo", 0), allarga=0):
        """chiuse: gradi delle tre falangi, uguali per tutte o per ciascun dito."""
        M = MANI[l]
        for k, d in enumerate(M.DITA):
            g = chiuse[d] if isinstance(chiuse, dict) else chiuse
            for j in range(3): s.giri[f"{d}_0{j + 1}_{l}"] = Quaternion(M.asse, math.radians(g[j]))
            if allarga: s.gira(f"{d}_01_{l}", M.palmo, allarga * (1.5 - k) * (1 if M.asse.dot(M.largo) > 0 else -1))
        s.pollice(l, *pollice)
    def pollice(s, l, verso="riposo", quanto=0.):
        """Il polpastrello del pollice va su un punto: sopra le dita chiuse ("pugno") o contro l'indice ("indice")."""
        uno, due, tre = (f"thumb_0{k}_{l}" for k in (1, 2, 3)); a = T0(due) - T0(uno); b = T0(tre) - T0(due); asse = a.cross(b).normalized()
        for n in (uno, due, tre): s.giri.pop(n, None)
        if verso == "riposo" or quanto <= 0: return
        M = MANI[l]
        if verso == "pugno":
            m = (s.punto("middle_02_" + l) + s.punto("middle_03_" + l) + s.punto("index_02_" + l) + s.punto("index_03_" + l)) / 4; mira = m + (m - s.nelpugno(l)).normalized() * 1.7
        else:
            f = (s.punto("index_03_" + l) - s.punto("index_02_" + l)).normalized(); q = s.voltato("index_03_" + l); mira = s.punto("index_03_" + l) + f * 1.7 + (q @ M.asse).cross(f).normalized() * 1.55
        def punta(): return s.punto(tre) + (s.punto(tre) - s.punto(due)).normalized() * 2.4
        lontano = (mira - s.punto(uno)).length; meglio = None
        for g in range(-10, 75, 3):   # quanto piegarlo perche la punta arrivi alla distanza giusta
            s.giri[due] = Quaternion(asse, math.radians(g * .8)); s.giri[tre] = Quaternion(asse, math.radians(g)); e = abs((punta() - s.punto(uno)).length - lontano)
            if meglio is None or e < meglio[0]: meglio = (e, g)
        g = meglio[1] * quanto; s.giri[due] = Quaternion(asse, math.radians(g * .8)); s.giri[tre] = Quaternion(asse, math.radians(g))
        A = s.punto(uno); giro = (punta() - A).rotation_difference(mira - A); q = s.voltato(uno); s.imponi(uno, Quaternion().slerp(giro, quanto) @ q)
    def nelpugno(s, l):
        """Il centro del pugno chiuso, visto dal polso a riposo: li passa il manico."""
        punti = [s.punto(f"{d}_0{j}_{l}") for d in ("middle", "ring") for j in (1, 2, 3)] + [s.punto(f"{d}_03_{l}") + (s.punto(f"{d}_03_{l}") - s.punto(f"{d}_02_{l}")) * .8 for d in ("middle", "ring")]
        return sum(punti, Vector()) / len(punti)
    def mano(s, l, dove, dita, largo, gomito, presa=None):
        """Porta la mano: dita e largo sono le direzioni volute; dove e il posto del polso, o di 'presa' se c'e (un punto della mano)."""
        M = MANI[l]; dita = dita.normalized(); largo = lungo(largo, dita)
        prima = Matrix((M.dita, M.largo, M.dita.cross(M.largo))).transposed(); dopo = Matrix((dita, largo, dita.cross(largo))).transposed()
        q = (dopo @ prima.inverted()).to_quaternion()
        if presa: dove = dove - q @ (s.voltato(M.osso).inverted() @ (presa(s) - s.punto(M.osso)))
        alto, basso, polso = "upperarm_" + l, "lowerarm_" + l, "hand_" + l
        for n in (alto, basso): s.giri.pop(n, None)
        A = s.punto(alto); l1 = (T0(basso) - T0(alto)).length; l2 = (T0(polso) - T0(basso)).length
        d = dove - A; L = min(d.length, (l1 + l2) * .995); u = d.normalized(); fuori = lungo(Vector(gomito) - A, u)
        c = (l1 * l1 + L * L - l2 * l2) / (2 * l1 * L); g = A + u * l1 * c + fuori * l1 * math.sqrt(max(0, 1 - c * c)); fine = A + u * L
        # Braccio e avambraccio girano anche su se stessi, cosi l'interno del gomito guarda dalla parte giusta.
        def arto(n, f, da, a):
            v0 = (T0(f) - T0(n)).normalized(); v1 = (a - da).normalized()
            gomito0 = lungo(((T0(basso) - T0(alto)).normalized() - (T0(polso) - T0(basso)).normalized()) + Vector((0, .001, 0)), v0); gomito1 = lungo(fuori, v1)
            m0 = Matrix((v0, gomito0, v0.cross(gomito0))).transposed(); m1 = Matrix((v1, gomito1, v1.cross(gomito1))).transposed()
            s.imponi(n, (m1 @ m0.inverted()).to_quaternion())
        arto(alto, basso, A, g)
        # Sull'avambraccio il giro del polso si divide: meta lo fa l'osso, il resto le ossa di torsione.
        arto(basso, polso, g, fine); v = (fine - g).normalized()
        resto = q @ s.voltato(basso).inverted(); tors = 2 * math.atan2(Vector((resto.x, resto.y, resto.z)).dot(v), resto.w); tors = (tors + math.pi) % (2 * math.pi) - math.pi
        s.imponi(basso, Quaternion(v, tors * .5) @ s.voltato(basso))
        for n, quota in (("lowerarm_twist_02_", .25), ("lowerarm_twist_01_", .75)):
            if n + l in R: s.imponi(n + l, Quaternion(v, tors * .5 * quota) @ s.voltato(basso))
        s.imponi(polso, q)
    def piede(s, l, dove, gomito):
        alto, basso, fine = "thigh_" + l, "calf_" + l, "foot_" + l
        for n in (alto, basso): s.giri.pop(n, None)
        A = s.punto(alto); l1 = (T0(basso) - T0(alto)).length; l2 = (T0(fine) - T0(basso)).length
        d = dove - A; L = min(d.length, (l1 + l2) * .995); u = d.normalized(); fuori = lungo(Vector(gomito) - A, u)
        c = (l1 * l1 + L * L - l2 * l2) / (2 * l1 * L); g = A + u * l1 * c + fuori * l1 * math.sqrt(max(0, 1 - c * c))
        for n, f, a, b in ((alto, basso, A, g), (basso, fine, g, A + u * L)):
            q = s.voltato(n); s.imponi(n, (q @ (T0(f) - T0(n))).rotation_difference(b - a) @ q)
        s.imponi(fine, Quaternion())
    def scrivi(s, f):
        for b in ossa.pose.bones:
            q = s.giri.get(b.name)
            if not q and b.name != "pelvis": continue
            r = R[b.name].to_3x3(); b.rotation_mode = 'QUATERNION'
            q = (r.inverted() @ (q or Quaternion()).to_matrix() @ r).to_quaternion()
            prima = scritti.get(b.name)
            if prima and prima.dot(q) < 0: q = -q
            scritti[b.name] = q; b.rotation_quaternion = q; b.keyframe_insert("rotation_quaternion", frame=f)
            if b.name == "pelvis": b.location = r.inverted() @ s.bacino; b.keyframe_insert("location", frame=f)


scritti = {}
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
def liscio(a, b, t): t = min(1, max(0, (t - a) / (b - a))); return t * t * (3 - 2 * t)
def misto(a, b, k): return a + (b - a) * k

# Le dita: gradi delle tre falangi. La punta segue la seconda, come i tendini veri.
PUGNO = {"index": (56, 74, 44), "middle": (62, 78, 46), "ring": (66, 80, 46), "pinky": (70, 78, 44)}
MORBIDA = {"index": (12, 16, 9), "middle": (17, 21, 12), "ring": (21, 25, 14), "pinky": (25, 27, 15)}
APPOGGIO = {"index": (2, 8, 4), "middle": (4, 9, 5), "ring": (5, 10, 5), "pinky": (3, 12, 6)}
PIZZICO = {"index": (38, 34, 16), "middle": (44, 40, 20), "ring": (52, 46, 24), "pinky": (58, 48, 26)}
def tra(a, b, k): return {d: tuple(misto(x, y, k) for x, y in zip(a[d], b[d])) for d in a}


def base(p, china=0., torce=0., scende=0.):
    """In piedi, un piede avanti, il busto che segue il lavoro."""
    p.bacino = Vector((0, 3, -7 - scende))
    for n, g in (("spine_02", 7 + china * .3), ("spine_04", 5 + china * .3), ("spine_05", china * .2), ("neck_01", 3), ("head", 6)): p.gira(n, X, g)
    p.gira("spine_05", Z, torce)
    for l, d, g in (("l", (4, -14, 0), (22, -120, 50)), ("r", (-5, 12, 0), (-24, -120, 50))): p.piede(l, T0("foot_" + l) + Vector(d), g)


def pugno(l): return lambda p: p.nelpugno(l)
def polpastrelli(l):
    def punto(p):
        a, b = (p.punto(f"{d}_03_{l}") + (p.punto(f"{d}_03_{l}") - p.punto(f"{d}_02_{l}")) * .85 for d in ("index", "thumb")); return (a + b) / 2
    return punto
def indice(l): return lambda p: p.punto("index_03_" + l) + (p.punto("index_03_" + l) - p.punto("index_02_" + l)) * .95
def palmo(l): return lambda p: (p.punto("middle_01_" + l) + p.punto("hand_" + l)) / 2 + p.voltato("hand_" + l) @ MANI[l].palmo * 2.6

DADO = Vector((-4, -47, 120)); BRACCIO = 22
def ripara(t):
    """Un secondo: spinge piano con tutta la spalla, poi torna di scatto. Il manico passa nel pugno, il pollice e steso sopra."""
    q = liscio(0, .60, t) if t < .60 else 1 - liscio(.64, 1, t)
    a = math.radians(202 + 58 * q); raggio = Vector((math.cos(a), 0, math.sin(a)))
    p = Posa(); base(p, 3 * q, -5 + 9 * q, 2.5 * q)
    forza = liscio(0, .12, t) - liscio(.60, .72, t)
    p.dita("r", tra(tra(MORBIDA, PUGNO, .86), PUGNO, forza), ("pugno", .9 + .1 * forza))
    p.mano("r", DADO + raggio * BRACCIO, -Y * .92 + Vector((-math.sin(a), 0, math.cos(a))) * .38, -raggio, (-60, 40, 88), pugno("r"))
    # La sinistra tiene fermo il pezzo vicino al dado, con il peso sul palmo.
    p.dita("l", tra(APPOGGIO, MORBIDA, .10 + .25 * forza), ("riposo", 0), 5)
    p.mano("l", Vector((17, -47, 127 - .4 * q)), Vector((-.30, -.18, .93)), Vector((-.95, 0, -.3)), (58, 25, 96), palmo("l"))
    return p


def preme(t, punto=Vector((-10, -50, 142)), china=0):
    """La mano sale, l'indice si distende, affonda e resta li; a rilasciarla ci pensa il gioco."""
    su = liscio(0, .55, t); giu = liscio(.62, .85, t)
    p = Posa(); base(p, 4 * giu + china * su, 6 * su)
    tesa = {"index": (-4, 0, 2), "middle": (48, 62, 34), "ring": (56, 68, 38), "pinky": (60, 66, 36)}
    p.dita("r", tra(MORBIDA, tesa, su), ("pugno", .15 + .8 * su))
    riposo = Vector((-26, -14, 92))
    p.mano("r", misto(riposo, punto + Vector((0, 4 - 5.2 * giu, 0)), su), misto(Vector((0, -.45, -.9)), Vector((.10, -.97, .06)), su), misto(Vector((.35, -.9, .2)), Vector((.55, 0, .8)), su), (-62, 30, 82), indice("r"))
    p.dita("l", MORBIDA, ("indice", .25)); p.mano("l", Vector((25, -6, 88)), Vector((.05, -.35, -.93)), Vector((0, -1, .3)), (50, 40, 100))
    return p


def solleva(t):
    """Le dita entrano sotto il bordo, tirano, poi i palmi accompagnano in alto."""
    entra = liscio(0, .22, t); sale = liscio(.30, .92, t); gira = liscio(.45, .75, t)
    p = Posa(); base(p, 10 * (1 - sale), 0, 5 * (entra - sale))
    uncino = tra(MORBIDA, {d: (22, 46, 30) for d in Mano.DITA}, entra)
    for l, k in (("l", 1), ("r", -1)):
        p.dita(l, tra(uncino, APPOGGIO, gira), ("indice", .3 * entra * (1 - gira)), 2)
        dove = Vector((k * misto(20, 24, sale), misto(-42, -48, sale), misto(misto(92, 100, entra), 176, sale)))
        p.mano(l, dove, misto(Vector((k * -.08, -.92, .30)), Vector((0, -.45, .89)), gira), Vector((-k * .98 * (-1), 0, .1)), (k * 62, 30, misto(80, 110, sale)), palmo(l))
    return p


def foglio(t):
    """La destra tiene un foglio che sta fermo nello spazio: prima aperta, a meta del gesto ha stretto. Pollice davanti, dita dietro."""
    k = liscio(0, 1, t)
    p = Posa(); base(p)
    p.dita("r", tra({"index": (22, 20, 10), "middle": (28, 24, 12), "ring": (36, 30, 16), "pinky": (42, 34, 18)}, PIZZICO, k), ("indice", misto(.35, 1, k)))
    p.mano("r", FOGLIO, Vector((.62, -.42, .66)), Vector((-.55, .15, .82)), (-60, 20, 90), polpastrelli("r"))
    p.dita("l", MORBIDA, ("indice", .25)); p.mano("l", Vector((25, -6, 88)), Vector((.05, -.35, -.93)), Vector((0, -1, .3)), (50, 40, 100))
    return p
FOGLIO = Vector((-14, -36, 132))


def strappa(t):
    """Le mani lavorano una alla volta: afferra, tira a se di scatto, lascia e torna a prendere. Ricomincia da capo senza stacchi."""
    p = Posa(); fasi = {"r": t % 1, "l": (t + .5) % 1}
    tiro = {l: liscio(.16, .40, f) - liscio(.52, .92, f) for l, f in fasi.items()}
    base(p, 5 - 3 * max(tiro.values()), 7 * (tiro["l"] - tiro["r"]), 2.5)
    for l, s in (("l", 1), ("r", -1)):
        f = fasi[l]; stretta = 1 - liscio(.48, .60, f) + liscio(.90, 1, f)
        p.dita(l, tra(MORBIDA, PUGNO, .25 + .62 * stretta), ("pugno", .25 + .65 * stretta), 4 * (1 - stretta))
        p.mano(l, Vector((s * misto(10, 15, tiro[l]), misto(-50, -31, tiro[l]), 126 - 6 * tiro[l] + 4 * (1 - stretta))), Vector((-s * .25, -.93, .26)), Vector((-s * .86, 0, .50)), (s * 60, 28, 92), pugno(l))
    return p


def spinge(t):
    """I due palmi si appoggiano e il peso va avanti: per rimettere a posto una guarnizione."""
    k = liscio(0, .42, t); peso = liscio(.45, .95, t)
    p = Posa(); base(p, 3 * k + 7 * peso, 0, 3 * peso)
    for l, s in (("l", 1), ("r", -1)):
        p.dita(l, tra(MORBIDA, APPOGGIO, k), ("riposo", 0), 6 * k)
        p.mano(l, misto(Vector((s * 22, -22, 104)), Vector((s * 12.5, -49.5 + 2 * (1 - peso), 131)), k), misto(Vector((0, -.6, .8)), Vector((-s * .16, -.10, .98)), k), misto(Vector((-s * .8, 0, .5)), Vector((-s * .98, 0, -.12)), k), (s * 56, 30, 94), palmo(l))
    return p


def aggrappa(t):
    """Le due mani afferrano un bordo davanti e lo tirano a se: per salire o per reggersi nel vento."""
    k = liscio(0, .3, t); tira = liscio(.35, .95, t)
    p = Posa(); base(p, 8 * k, 0, 4 * k)
    for l, s in (("l", 1), ("r", -1)):
        p.dita(l, tra(MORBIDA, PUGNO, .72 * k), ("pugno", .95 * k))
        p.mano(l, Vector((s * 21, misto(-34, misto(-50, -34, tira), k), misto(118, misto(150, 112, tira), k))), Vector((0, -.80, .60 - .9 * tira)), Vector((-s, 0, .08)), (s * 62, 20, 90), pugno(l))
    return p


GESTI = {"Ripara": (ripara, 31), "Preme": (preme, 28), "Tocca": (lambda t: preme(t, Vector((-8, -56, 118)), 14), 40), "Solleva": (solleva, 61), "Foglio": (foglio, 16), "Aggrappa": (aggrappa, 31), "Strappa": (strappa, 37), "Spinge": (spinge, 28)}


def anima(nome):
    fa, n = GESTI[nome]; scritti.clear()
    if ossa.animation_data: ossa.animation_data_clear()
    for b in ossa.pose.bones: b.matrix_basis = Matrix.Identity(4)
    scena.frame_start, scena.frame_end = 1, n
    for f in range(1, n + 1): fa((f - 1) / (n - 1)).scrivi(f)
    scena.frame_set(1); bpy.context.view_layer.update()


if FOTO:
    # Il corpo nuovo addosso alle stesse ossa, per guardare le mani vere e non uno scheletro.
    B, parti, nuovi = carica("SKM_Elia_nuovo.fbx")
    corpi = []
    for o in parti:
        attiva(o); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        if max(o.dimensions) < 10: o.data.transform(Matrix.Scale(100, 4))
        o.modifiers.clear(); o.modifiers.new("ossa", 'ARMATURE').object = ossa; corpi.append(o)
    bpy.data.objects.remove(B)
    import bmesh
    for o in corpi:  # la testa non c'e nemmeno nel gioco: starebbe davanti agli occhi
        via = {g.index for g in o.vertex_groups if g.name in ("head", "neck_01", "neck_02")}
        bm = bmesh.new(); bm.from_mesh(o.data); d = bm.verts.layers.deform.verify()
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if sum(w for i, w in v[d].items() if i in via) > .3], context='VERTS'); bm.to_mesh(o.data); bm.free()
    COL = {"elia_tuta": (.05, .12, .26), "elia_braccia": (.62, .36, .25), "elia_peli": (.12, .07, .04), "elia_cuoio": (.16, .07, .03), "elia_ferro": (.6, .6, .62)}
    for o in corpi:
        for i, m in enumerate(o.data.materials):
            n = m.name.split(".")[0]; m.use_nodes = True; b = m.node_tree.nodes.get("Principled BSDF")
            if b: b.inputs["Base Color"].default_value = (*COL.get(n, (.4, .35, .3)), 1); b.inputs["Roughness"].default_value = .55
    luce, scatta = scena_foto(720, 540)
    for da, a, w, l in (((-120, -160, 260), (0, -40, 120), 900000, 60), ((160, -60, 180), (0, -40, 120), 350000, 80), ((0, -20, 240), (0, -45, 120), 250000, 60)): luce(da, a, w, l)
    scena.camera.data.clip_end = 5000; scena.camera.data.clip_start = .5
    chiave = bpy.data.objects.new("manico", None); scena.collection.objects.link(chiave)
    bpy.ops.mesh.primitive_cylinder_add(radius=1.1, depth=30); manico = bpy.context.object
    bpy.ops.mesh.primitive_cube_add(size=1); carta = bpy.context.object; carta.dimensions = (15, .06, 21); carta.location = FOGLIO + Vector((7.2, 0, 7)) * 1
    occhio = Vector((0, -12, 166)); k = 0
    for nome, momenti in (("Ripara", (1, 10, 19, 27)), ("Preme", (12, 28)), ("Tocca", (40,)), ("Solleva", (10, 32, 58)), ("Foglio", (1, 16)), ("Aggrappa", (12, 30)), ("Strappa", (1, 10, 16, 28)), ("Spinge", (12, 28))):
        anima(nome); manico.hide_render = nome != "Ripara"; carta.hide_render = nome != "Foglio"
        for f in momenti:
            scena.frame_set(f); bpy.context.view_layer.update(); pb = ossa.pose.bones
            mira = {"Ripara": DADO + Vector((-6, 0, -4)), "Preme": Vector((-10, -50, 138)), "Tocca": Vector((-8, -56, 118)), "Solleva": (pb["hand_r"].head + pb["hand_l"].head) / 2, "Foglio": FOGLIO, "Aggrappa": (pb["hand_r"].head + pb["hand_l"].head) / 2, "Strappa": Vector((0, -46, 124)), "Spinge": Vector((0, -50, 130))}[nome]
            if nome == "Ripara":
                g = GESTI[nome][0]((f - 1) / 30).nelpugno("r"); d = (DADO - g).normalized(); manico.location = g + d * 9; manico.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
            for vista in (0, 1):
                # Dagli occhi, e di fianco dalla parte della mano.
                scatta(os.path.join(FOTO, f"gesti_{k:02d}.png"), occhio if vista == 0 else mira + Vector((-62, -30, 22)), mira, 30 if vista == 0 else 40, 'Y'); k += 1
    print("GESTI foto", k); sys.exit()

for nome in GESTI:
    anima(nome); attiva(ossa)
    file = os.path.join(LAVORO, f"AS_Elia_{nome}.fbx")
    bpy.ops.export_scene.fbx(filepath=file, use_selection=True, object_types={'ARMATURE'}, axis_forward='Y', axis_up='Z', add_leaf_bones=False,
        bake_anim=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_simplify_factor=0)
    print("GESTI creato", nome, GESTI[nome][1])

# Come sta la presa del foglio rispetto al corpo, per metterla sul foglio vero in OfficinaGameMode.cpp (in Unreal la Y e opposta).
p = foglio(1.0); i_, t_ = (p.punto(f"{d}_03_r") + (p.punto(f"{d}_03_r") - p.punto(f"{d}_02_r")) * .85 for d in ("index", "thumb"))
fuori = (t_ - i_).normalized(); avanti = lungo((i_ + t_) / 2 - p.punto("hand_r"), fuori); c = (i_ + t_) / 2
for n, v in (("Presa", c), ("Fuori", fuori), ("Avanti", avanti)): print("GESTI foglio", n, [round(k, 3) for k in (v.x, -v.y, v.z)])
