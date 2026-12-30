"""Le braccia di Elia: corpo MetaHuman adattato al manichino, con la pelle dipinta per calcolo (rughe, vene, unghie, sporco d'officina).

blender -b --factory-startup -P crea_corpo.py -- braccia [cartella_foto]
Legge manichino.fbx e mh/ in Unreal/Intermediate/Elia (vedi importa_elia.py), scrive li braccia.blend e pelle_{colore,normale,orm}.png.
Tutto quello che nasce da qui contiene parti di Epic: resta sul PC, non va in Git.
"""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bmesh
from mathutils.bvhtree import BVHTree
from corpo_base import *  # noqa: E402,F403

ARG = sys.argv[sys.argv.index("--") + 1:]
LATO = int(os.environ.get("PELLE_LATO", "4096"))
DITA = ("thumb", "index", "middle", "ring", "pinky")
norma = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
liscio = lambda x, a, b: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
gauss = lambda x, w: np.exp(-(x / w) ** 2)


def rumore3(P, passo, seme=0):
    """Rumore morbido nello spazio, tra 0 e 1: niente cuciture tra le isole della texture."""
    q = P / passo; i = np.floor(q).astype(np.int64); f = q - i; f = f * f * (3 - 2 * f); r = 0
    def caso(a, b, c):
        h = (a * 374761393 + b * 668265263 + c * 2147483647 + seme * 1274126177) & 0xffffffff; h = ((h ^ (h >> 13)) * 1274126177) & 0xffffffff
        return ((h ^ (h >> 16)) & 0xffff) / 65535.0
    for x in (0, 1):
        for y in (0, 1):
            for z in (0, 1):
                p = (f[:, 0] if x else 1 - f[:, 0]) * (f[:, 1] if y else 1 - f[:, 1]) * (f[:, 2] if z else 1 - f[:, 2]); r = r + p * caso(i[:, 0] + x, i[:, 1] + y, i[:, 2] + z)
    return r
def strati(P, passo, seme=0, n=3): return sum(rumore3(P, passo / 2 ** k, seme + k) / 2 ** k for k in range(n)) / sum(1 / 2 ** k for k in range(n))


bpy.ops.wm.read_factory_settings(use_empty=True)
A, corpo, V, W, nomi = corpo_su_manichino()
pos = {b.name: telaio(A, b.name)[1] for b in A.data.bones}
me = corpo.data

# --- Si tiene la pelle che si vede: dal gomito in giu. Il resto e sotto la tuta.
tieni = np.zeros(len(V), bool)
for s in "lr":
    a, b = pos[f"lowerarm_{s}"], pos[f"hand_{s}"]; t = (V - a) @ (b - a) / ((b - a) @ (b - a)); segno = 1 if s == "l" else -1
    lontano = np.linalg.norm(V - a - np.clip(t, 0, 1)[:, None] * (b - a), axis=1)
    tieni |= (t > .12) & (V[:, 0] * segno > .30) & ((lontano < .10) | (t > .9))
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not tieni[v.index]], context='VERTS'); bm.to_mesh(me); bm.free()
V, W = V[tieni], W[tieni]; me.update(); corpo.name = me.name = "braccia"
print("CORPO vertici braccia", len(V), "facce", len(me.polygons))

# --- UV nuove: le stesse isole, impacchettate, cosi quasi tutta la texture va alle mani.
vecchie = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", vecchie); vecchie = vecchie.reshape(-1, 2) - [1, 0]
attiva(corpo); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT')
bpy.ops.uv.average_islands_scale(); bpy.ops.uv.pack_islands(rotate=True, margin=.004); bpy.ops.object.mode_set(mode='OBJECT')
me.uv_layers[0].name = "UVMap"; uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2)
me.calc_loop_triangles(); T = np.array([t.vertices[:] for t in me.loop_triangles]); L = np.array([t.loops[:] for t in me.loop_triangles])
NV = np.array([v.normal for v in me.vertices])

# --- Ogni pixel sa dove sta sulla mano.
chi = np.full(LATO * LATO, -1, np.int32); bar = np.zeros((LATO * LATO, 3), np.float32)
for k, l in enumerate(L):
    q = uv[l] * LATO - .5; x0, y0 = np.floor(q.min(0)).astype(int); x1, y1 = np.ceil(q.max(0)).astype(int)
    xs, ys = np.meshgrid(np.arange(max(x0, 0), min(x1, LATO - 1) + 1), np.arange(max(y0, 0), min(y1, LATO - 1) + 1)); xs, ys = xs.ravel(), ys.ravel()
    e1, e2 = q[1] - q[0], q[2] - q[0]; det = e1[0] * e2[1] - e1[1] * e2[0]
    if abs(det) < 1e-9: continue
    dx, dy = xs - q[0, 0], ys - q[0, 1]; b1 = (dx * e2[1] - dy * e2[0]) / det; b2 = (dy * e1[0] - dx * e1[1]) / det; b0 = 1 - b1 - b2
    ok = (b0 > -.02) & (b1 > -.02) & (b2 > -.02); j = ys[ok] * LATO + xs[ok]; chi[j] = k; bar[j] = np.stack([b0, b1, b2], 1)[ok]
pieni = np.nonzero(chi >= 0)[0]; tr, bb = chi[pieni], bar[pieni][:, :, None]
P = (V[T[tr]] * bb).sum(1); N = norma((NV[T[tr]] * bb).sum(1)); uvv = (vecchie[L[tr]] * bb).sum(1)
print("CORPO pixel usati", round(len(pieni) / LATO ** 2, 2))
def maschera(file):
    i = bpy.data.images.load(os.path.join(LAVORO, "mh", file)); w, h = i.size; a = np.empty(w * h * 4, np.float32); i.pixels.foreach_get(a); a = a.reshape(h, w, 4)
    return a[np.clip((uvv[:, 1] * h).astype(int), 0, h - 1), np.clip((uvv[:, 0] * w).astype(int), 0, w - 1), :3]
zone = maschera("T_HandAdjustment_Region.tga"); unghia = np.clip(maschera("T_region_body_D.1001.tga")[:, 1] * 1.4, 0, 1)

n = len(P); H = np.zeros(n); rosso = np.zeros(n); fondo = np.zeros(n); palmo = np.zeros(n); vena = np.zeros(n); nocca = np.zeros(n); punta = np.zeros(n)
lun = np.zeros(n); bordo_u = np.zeros(n)
superficie = BVHTree.FromPolygons([Vector(v) for v in V], [tuple(f.vertices) for f in me.polygons])
gruppo = np.array([nomi[k] for k in W.argmax(1)]); suo = gruppo[T[tr][np.arange(n), bb[:, :, 0].argmax(1)]]
for s in "lr":
    segno = 1 if s == "l" else -1; braccio = P[:, 0] * segno > 0
    polso, ind, mig, med = (pos[f"{q}_{s}"] for q in ("hand", "index_01", "pinky_01", "middle_01")); gomito = pos[f"lowerarm_{s}"]
    lungo = norma(med - polso); largo = norma(mig - ind); dorso = np.cross(lungo, largo); dorso = norma(dorso) * (1 if s == "r" else -1)
    # il dorso e dalla parte opposta a dove si piegano le dita
    pieg = pos[f"middle_03_{s}"] - med - lungo * ((pos[f"middle_03_{s}"] - med) @ lungo)
    if dorso @ pieg > 0: dorso = -dorso
    largo = norma(np.cross(dorso, lungo)); largo = largo if largo @ (mig - ind) > 0 else -largo
    su = N @ dorso; r = P - polso; x, y = r @ lungo, r @ largo; mano = braccio & (x > -.01)
    palmo[braccio] = (liscio(-su, .05, .55) * liscio(x, -.012, .012))[braccio]
    for d in DITA:
        J = [pos[f"{d}_0{k}_{s}"] for k in (1, 2, 3)]; J.append(J[2] + norma(J[2] - J[1]) * (.030 if d == "thumb" else .025))
        q = np.nonzero(braccio & np.char.startswith(suo.astype(str), d + "_0"))[0]
        if not len(q): continue
        p, nn = P[q], N[q]; arco = (J[0] + J[3]) / 2 - (J[1] + J[2]) / 2
        for k in (1, 2):
            a = norma(J[k] - J[k - 1]) + norma(J[k + 1] - J[k]); a = norma(a); sopra = -(arco - a * (arco @ a)); sopra = norma(sopra); fianco = np.cross(a, sopra)
            z = p - J[k]; t, w, e = z @ a * 1000, z @ fianco * 1000, nn @ sopra   # millimetri
            vicino = np.linalg.norm(z, axis=1) < .024
            onda = (rumore3(p, .0035, 5) - .5) * 1.5
            # Sopra la nocca: solchi a mandorla, fitti al centro. Dalla parte opposta: due pieghe nette.
            grande = 1.0 if k == 1 and d != "thumb" else .62; sopra_ = liscio(e, .25, .75) * vicino; t2 = t * (1 - .035 * np.abs(w)) + onda; centro = t + (2.5 if k == 1 else .5)
            t2 = t2 + (2.5 if k == 1 else .5)
            for c, f in ((-5.6, .5), (-3.7, .8), (-2.0, 1), (-.5, 1), (1.1, 1), (2.8, .85), (4.8, .5)): H[q] -= grande * f * .00022 * gauss(t2 - c * grande * (1 + .012 * w * w * np.sign(c)), .42) * sopra_
            H[q] += grande * .00025 * gauss(centro, 5.5) * sopra_; nocca[q] = np.maximum(nocca[q], gauss(centro, 7) * sopra_ * grande)
            sotto = liscio(-e, -.05, .5) * vicino
            for c, f in ((-1.0, 1), (1.3, .8), (4.0, .25), (-3.8, .25)): H[q] -= f * .00042 * gauss(t - c + onda * .6, .50) * sotto; fondo[q] += f * .30 * gauss(t - c + onda * .6, .7) * sotto * liscio(rumore3(p, .005, 77), .2, .7)
        # Attaccatura del dito, sotto.
        a = norma(J[1] - J[0]); z = p - J[0]; t = z @ a * 1000; e = nn @ dorso; meta = np.linalg.norm(J[1] - J[0]) * 520
        for c in (meta, meta + 2.2): H[q] -= .00035 * gauss(t - c + (rumore3(p, .004, 9) - .5) * 1.6, .55) * liscio(-e, .1, .5)
        # Polpastrello: impronta, e piu sangue in punta. Unghia: lunula, bordo bianco, sporco sotto.
        a = norma(J[2] - J[1]); z = p - J[2]; t = z @ a * 1000; cima = np.percentile(t, 99.7); punta[q] = np.maximum(punta[q], liscio(t, cima - 17, cima - 3))
        pf = liscio(-(nn @ norma(-(arco - a * (arco @ a)))), .2, .7) * liscio(t, 4, 10); w = z @ np.cross(a, dorso) * 1000
        H[q] += .000035 * np.sin((np.hypot(w * 1.15, t - cima + 9) + (rumore3(p, .006, 3) - .5) * 5) * 2 * np.pi / .55) * pf
        u = unghia[q] > .5
        if u.any():
            tu = t[u]; lo, hi = np.percentile(tu, 1), np.percentile(tu, 99); g = (t - lo) / max(hi - lo, 1e-6); wu = w - np.median(w[u])
            lun[q] = gauss(np.hypot(wu / 4.2, (g + .06) / .30), 1) * (unghia[q]); bordo_u[q] = liscio(g + .012 * np.abs(wu), .80, .88) * unghia[q]
            H[q] += unghia[q] * .00002 * np.sin(wu * 2 * np.pi / .6 + rumore3(p, .003, 4) * 3)
    # Dorso della mano: tendini tesi verso le nocche e vene che confluiscono al polso e salgono sull'avambraccio.
    def a_pelle(c):
        v = superficie.find_nearest(Vector(c)); return np.array(v[0])
    def traccia(punti, passi=26):
        q = [np.array(c, float) for c in punti]; q = [2 * q[0] - q[1]] + q + [2 * q[-1] - q[-2]]; f = []
        for i in range(1, len(q) - 2):
            for k in range(passi):
                t = k / passi; a, b, c, d = q[i - 1:i + 3]; f.append(a_pelle(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
        return np.array(f)
    def lontano(linea, q):
        d = np.full(len(q), 9.0)
        for a, b in zip(linea, linea[1:]):
            ab = b - a; t = np.clip(((P[q] - a) @ ab) / max(ab @ ab, 1e-12), 0, 1); d = np.minimum(d, np.linalg.norm(P[q] - a - t[:, None] * ab, axis=1))
        return d
    D = np.nonzero(braccio & (su > .05) & (x < .11))[0]; nz = {d: pos[f"{d}_01_{s}"] for d in DITA}
    for d in DITA[1:]:
        l = lontano(traccia([nz[d] + dorso * .012 - lungo * .006, (nz[d] + polso) / 2 + dorso * .02, polso + dorso * .025 + (nz[d] - med) * .22 + lungo * .012], 12), D)
        H[D] += .0005 * gauss(l, .0030) * liscio(x[D], .012, .03)
    avam = norma(gomito - polso); base = polso + dorso * .03
    m = lambda i, j, f, giu, z=0: nz[i] * (1 - f) + nz[j] * f - lungo * giu + dorso * .02 + largo * z
    reti = [([m("index", "middle", .5, .012), m("index", "middle", .55, .035, .002), m("index", "middle", .7, .060, -.003), base + largo * -.004 + lungo * .010, base + avam * .05 - largo * .016, base + avam * .12 - largo * .010, base + avam * .20 - largo * .022], 1.0),
            ([m("middle", "ring", .5, .013), m("middle", "ring", .5, .032, -.002), m("index", "middle", .7, .060, -.003)], .85),
            ([m("ring", "pinky", .5, .012), m("ring", "pinky", .4, .036, .003), m("ring", "pinky", .1, .062, .002), base + largo * .018 + avam * .02, base + avam * .09 + largo * .012, base + avam * .19 + largo * .020], .9),
            ([m("middle", "ring", .5, .032, -.002), m("ring", "pinky", .2, .046, 0), m("ring", "pinky", .1, .062, .002)], .6),
            ([nz["thumb"] + dorso * .012 + lungo * .02, nz["thumb"] + dorso * .014 - lungo * .008, base - largo * .020 + avam * .02, base + avam * .05 - largo * .016], .7)]
    Q = np.nonzero(braccio & (su > -.25))[0]
    for linea, f in reti:
        l = lontano(traccia([c + largo * .0016 * math.sin(3.1 * i + (0 if s == "l" else 1.7)) for i, c in enumerate(linea)]), Q); v = f * gauss(l, .0022); H[Q] += .00042 * v; vena[Q] = np.maximum(vena[Q], f * gauss(l, .0026))
    # Palmo: linea della vita, della testa e del cuore, piu una rete di pieghe sottili.
    K = np.nonzero(braccio & (su < .1) & (x > -.02) & (x < .115))[0]; c = lambda a, b: polso + lungo * a + largo * b - dorso * .02
    lar = abs((mig - ind) @ largo); lu = np.linalg.norm(med - polso)
    for linea, f in (([c(lu * .86, -lar * .62), c(lu * .72, -lar * .30), c(lu * .45, -lar * .12), c(lu * .18, -lar * .14)], 1), ([c(lu * .84, -lar * .62), c(lu * .68, -lar * .20), c(lu * .56, lar * .22), c(lu * .46, lar * .50)], .9), ([c(lu * .99, -lar * .22), c(lu * .84, lar * .02), c(lu * .76, lar * .32), c(lu * .76, lar * .62)], 1)):
        l = lontano(traccia(linea, 16), K); H[K] -= f * .0005 * gauss(l, .00055); fondo[K] += f * .5 * gauss(l, .0009)
    for passo, seme in ((.0060, 21), (.0042, 23), (.0030, 27)):  # pieghe sottili e spezzate, mai linee chiuse
        H[K] -= .00007 * gauss(rumore3(P[K], passo, seme) - .5, .035) * liscio(rumore3(P[K], passo * 1.7, seme + 60), .48, .72) * palmo[K]
    # Polso: pieghe di traverso, sotto.
    for cc in (-.004, .0015): H[K] -= .0003 * gauss((x[K] - cc) + (rumore3(P[K], .012, 8) - .5) * .003, .0006) * palmo[K]

# --- Grana: losanghe della pelle, pori, grinze sottili sul dorso.
g1, g2 = rumore3(P, .0011, 31), rumore3(P, .0011, 47); reticolo = np.minimum(np.abs(g1 - .5), np.abs(g2 - .5)); H -= .00005 * gauss(reticolo, .05) * (1 - .6 * unghia) * (1 - .5 * palmo)
H += .00005 * (strati(P, .0035, 55) - .5) * (1 - unghia)
# Un taglio vecchio sul pollice sinistro e uno sull'indice destro: mani che lavorano.
for (a, b), k in (((pos["thumb_01_l"], pos["thumb_02_l"]), .55), ((pos["index_metacarpal_r"], pos["index_01_r"]), .7)):
    c = np.array(superficie.find_nearest(Vector(a + (b - a) * k + np.array([0, -.02, .03])))[0]); d = norma(np.cross(b - a, [.3, .2, 1.])); z = P - c; t = z @ d; l = np.linalg.norm(z - np.outer(t, d), axis=1); v = gauss(l, .0007) * liscio(-np.abs(t), -.009, -.006); H += .00018 * v; rosso -= .5 * v

# --- Colore: base mediterranea, sangue su nocche e punte, vene fredde, chiazze, nei.
to = lambda *c: np.array(c) / 255.0
C = np.tile(to(186, 138, 110), (n, 1)); mischia = lambda c, a: C + (np.array(c) - C) * np.clip(a, 0, 1)[:, None]
C = mischia(to(203, 152, 130), palmo * .85)
C = mischia(to(186, 112, 92), .55 * nocca + .42 * punta * (1 - unghia) + .22 * np.clip(rosso, 0, 1) + .30 * liscio(strati(P, .020, 61), .52, .72) + .25 * palmo * liscio(strati(P, .012, 63), .5, .7))
C = mischia(to(168, 126, 92), .45 * liscio(strati(P, .034, 71), .5, .75) * (1 - palmo))
C = mischia(to(128, 122, 108), .20 * vena * (1 - palmo))
C = mischia(to(214, 168, 146), np.clip(-rosso, 0, 1) * .8)
nei = rumore3(P, .0042, 83) * rumore3(P, .016, 85); C = mischia(to(112, 70, 48), .38 * liscio(nei, .74, .86) * (1 - palmo) * (1 - unghia))
C *= (1 + .10 * (strati(P, .0016, 91) - .5) + .07 * (strati(P, .007, 95) - .5))[:, None]
C = mischia(to(218, 162, 146), unghia); C = mischia(to(222, 188, 172), .55 * lun); C = mischia(to(214, 200, 176), .85 * bordo_u)
# Le pieghe tengono l'olio, le dita di piu del dorso. Mai uniforme.
solco = np.clip(-H / .00030, 0, 1); zona = np.clip(.35 + .9 * punta + .45 * nocca + .3 * palmo, 0, 1) * liscio(strati(P, .018, 101), .30, .62)
unto = np.clip(.62 * solco * zona + .30 * fondo * zona, 0, .8); C = mischia(to(46, 36, 30), unto)
macchia = liscio(strati(P, .015, 111, 4), .50, .78) * (.35 + .65 * liscio(strati(P, .0022, 113), .35, .65)) * np.clip(.35 + punta + .5 * palmo, 0, 1) * (1 - .6 * unghia); C = mischia(to(58, 46, 38), .40 * macchia)
giro = np.clip(gauss(unghia - .5, .42) * (zone[:, 1] > .02), 0, 1); C = mischia(to(48, 34, 28), .80 * giro * (.45 + .55 * liscio(strati(P, .004, 121), .3, .6))); H -= .00030 * giro
C = mischia(to(44, 34, 28), .55 * bordo_u * liscio(strati(P, .003, 131), .45, .65))
ruvido = .50 + .10 * (strati(P, .006, 141) - .5) - .10 * nocca + .06 * palmo; ruvido += (.24 - ruvido) * unghia * .85; ruvido += (.34 - ruvido) * .6 * macchia
buio = np.clip(1 - .55 * solco - .35 * giro, .3, 1)

# --- Dal rilievo alla normale, nello spazio della texture. Bordi allargati perche le mipmap non sfumino nel nero.
def piano(v, vuoto=0.0): a = np.full((LATO * LATO,) + v.shape[1:], vuoto, np.float32); a[pieni] = v; return a.reshape((LATO, LATO) + v.shape[1:])
def allarga(a, m, giri=12):
    a, m = a.copy(), m.copy()
    for _ in range(giri):
        for asse, d in ((0, 1), (0, -1), (1, 1), (1, -1)):
            b, k = np.roll(a, d, asse), np.roll(m, d, asse); nuovo = k & ~m; a[nuovo] = b[nuovo]; m |= nuovo
    return a
M = (chi >= 0).reshape(LATO, LATO); h = allarga(piano(H), M, 3)
q0, q1, q2 = (uv[L[:, k]] for k in range(3)); p0, p1, p2 = (V[T[:, k]] for k in range(3)); d1, d2 = q1 - q0, q2 - q0; det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]; det = np.where(np.abs(det) < 1e-12, 1e-12, det)
pu = ((p1 - p0) * d2[:, 1:2] - (p2 - p0) * d1[:, 1:2]) / det[:, None]; pv = ((p2 - p0) * d1[:, 0:1] - (p1 - p0) * d2[:, 0:1]) / det[:, None]
su_, sv_ = np.linalg.norm(pu, axis=1)[tr], np.linalg.norm(pv, axis=1)[tr]
dhu = ((np.roll(h, -1, 1) - np.roll(h, 1, 1)) * LATO / 2).ravel()[pieni]; dhv = ((np.roll(h, -1, 0) - np.roll(h, 1, 0)) * LATO / 2).ravel()[pieni]
nn = norma(np.stack([-dhu / su_, -dhv / sv_, np.ones(n)], 1))
def salva(nome, v, vuoto, dati):
    a = np.ones((LATO, LATO, 4), np.float32); a[..., :3] = allarga(piano(v), M); a[..., :3][~allarga(M.astype(np.float32), M).astype(bool)] = vuoto
    i = bpy.data.images.new(nome, LATO, LATO, alpha=False); i.colorspace_settings.name = "Non-Color" if dati else "sRGB"; i.pixels.foreach_set(np.clip(a, 0, 1).ravel()); i.file_format = 'PNG'; i.filepath_raw = os.path.join(LAVORO, nome + ".png"); i.save(); return i
I = [salva("pelle_colore", C, (.6, .42, .33), False), salva("pelle_normale", nn * .5 + .5, (.5, .5, 1), True), salva("pelle_orm", np.stack([buio, ruvido, np.zeros(n)], 1), (1, .5, 0), True)]

# --- Peli sull'avambraccio e, pochi, sul dorso: fili veri, sottili e piegati.
caso = np.random.default_rng(4); bm = bmesh.new(); wp = []; area = np.array([f.area for f in me.polygons]); fp = [f.vertices[:] for f in me.polygons]; scelti = 0
prova = caso.choice(len(fp), 9000, p=area / area.sum())
for i in prova:
    v = list(fp[i]); b = caso.dirichlet(np.ones(len(v))); c = b @ V[v]; nn_ = norma(b @ NV[v]); s = "l" if c[0] > 0 else "r"; po, go = pos[f"hand_{s}"], pos[f"lowerarm_{s}"]; av = norma(po - go); t = (c - go) @ av / np.linalg.norm(po - go)
    lu_ = norma(pos[f"middle_01_{s}"] - po); la = norma(pos[f"pinky_01_{s}"] - pos[f"index_01_{s}"]); do = np.cross(lu_, la); do = do if do @ (pos[f"middle_03_{s}"] - pos[f"middle_01_{s}"]) < 0 else -do
    e = nn_ @ norma(do); folto = liscio(e, -.35, .4) * (liscio(t, .05, .2) * (1 - .72 * liscio(t, .86, 1.0)) if t < 1.0 else .22 * liscio(e, .5, .8) * ((c - po) @ lu_ < .065))
    if gruppo[v[0]].split("_")[0] in DITA and "_0" in gruppo[v[0]]: folto = 0
    if caso.random() > folto * .62: continue
    dire = norma(av * 1.0 + la * (.55 + .5 * caso.normal()) + nn_ * .30); dire = norma(dire - nn_ * (dire @ nn_) * .55); lungo_ = caso.uniform(.006, .013) * (.6 if t > 1 else 1); fi = norma(np.cross(dire, nn_)); r = 5.5e-5
    prec = None
    for k in range(4):
        u = k / 3; q = c + dire * lungo_ * u + nn_ * (.0016 * u - .0024 * u * u) * lungo_ / .01 + fi * .0012 * u * u * caso.normal(); g = r * (1 - .8 * u); a = [bm.verts.new(q + fi * g), bm.verts.new(q - fi * g)]
        if prec: bm.faces.new((prec[0], prec[1], a[1], a[0]))
        prec = a; wp += [W[v[0]]] * 2
    scelti += 1
mp = bpy.data.meshes.new("peli"); bm.to_mesh(mp); bm.free(); mp.uv_layers.new(name="UVMap"); peli = bpy.data.objects.new("peli", mp); bpy.context.scene.collection.objects.link(peli)
print("CORPO peli", scelti)
pm = bpy.data.materials.new("elia_peli"); pm.use_nodes = True; b = pm.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (.045, .024, .014, 1); b.inputs["Roughness"].default_value = .5; pm.use_backface_culling = False; mp.materials.append(pm)
m = bpy.data.materials.new("elia_braccia"); m.use_nodes = True; t = m.node_tree; b = t.nodes["Principled BSDF"]; b.inputs["Subsurface Weight"].default_value = .12; b.inputs["Subsurface Radius"].default_value = (.008, .003, .0015); b.inputs["Specular IOR Level"].default_value = .35
nodi = []
for i in I: x = t.nodes.new("ShaderNodeTexImage"); x.image = i; nodi.append(x)
t.links.new(nodi[0].outputs[0], b.inputs["Base Color"]); nm = t.nodes.new("ShaderNodeNormalMap"); t.links.new(nodi[1].outputs[0], nm.inputs[1]); t.links.new(nm.outputs[0], b.inputs["Normal"]); sp = t.nodes.new("ShaderNodeSeparateColor"); t.links.new(nodi[2].outputs[0], sp.inputs[0]); t.links.new(sp.outputs[1], b.inputs["Roughness"])
me.materials.clear(); me.materials.append(m); pesi(corpo, W, nomi); pesi(peli, np.array(wp), nomi)
for o in (corpo, peli): o.parent = None
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(os.path.join(LAVORO, "braccia.blend")))
if len(ARG) > 1:
    luce, foto = scena_foto(900, 700); c = Vector(pos["middle_01_r"]); luce(c + Vector((-.35, -.45, .5)), c, 7, .12); luce(c + Vector((.5, .1, .4)), c, 3, .3)
    for i, d in enumerate([(-.26, -.10, .12), (.02, -.26, .10)]): foto(f"{ARG[1]}/p{i}.png", c + Vector(d), c, 45)
    c = Vector(pos["middle_03_r"]); foto(f"{ARG[1]}/p4.png", c + Vector((-.11, -.06, .06)), c, 50)
    c = Vector((pos["hand_l"] + pos["middle_01_l"]) / 2); l = norma(np.array(pos["middle_01_l"] - pos["hand_l"])); luce(c + Vector((-.3, .1, -.2)), c, 3, .2)
    foto(f"{ARG[1]}/p2.png", c + Vector((-.27, .02, -.09)), c, 45); c = Vector((pos["hand_r"] + pos["lowerarm_r"]) / 2); foto(f"{ARG[1]}/p3.png", c + Vector((-.28, -.16, .16)), c, 40)
