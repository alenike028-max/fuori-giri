"""Il motore dell'officina e il suo vano, tutto originale: quattro cilindri di traverso, visto da un palmo.

blender -b --factory-startup -P crea_motore.py -- modelli/unreal [cartella_foto]
Sostituisce a1_dyn_motore.fbx. Misure in metri, gia al loro posto sotto il cofano (muso verso -X). Restano fermi i punti della
scena in OfficinaGameMode.cpp: il segno giallo (-1.545, .10, 1.176), il piano a 1.16 attorno, la bocca (-1.505, .30, 1.196).
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *  # noqa: E402,F403

random.seed(8)
COLORI.update({"nero": (.02, .02, .022), "segno": (.85, .55, .03), "rosso": (.5, .03, .02), "giallo": (.8, .55, .04), "ceramica": (.75, .74, .68), "blu": (.03, .12, .4), "carta": (.75, .7, .55)})
AL, FE, GH, GO, PL, RA, OT, NE = "alluminio", "acciaio", "ghisa", "gomma", "plastica", "rame", "ottone", "nero"
p = Pezzo("a1_dyn_motore"); X90, Y90 = giro(90, 'X'), giro(90, 'Y')
def verso(d): return Vector(d).normalized().to_track_quat('Z', 'Y').to_matrix().to_4x4()
def B(x0, x1, y0, y1, z0, z1, m, s=.006): p.blocco((x1 - x0, y1 - y0, z1 - z0), m, T(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)), s)


def curva(punti, passi=10):
    q = [Vector(a) for a in punti]; q = [q[0] * 2 - q[1]] + q + [q[-1] * 2 - q[-2]]; f = []
    for i in range(1, len(q) - 2):
        for k in range(passi):
            t = k / passi; a, b, c, d = q[i - 1:i + 3]; f.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return f + [q[-2]]


def tubo(punti, r, m, lati=20, passi=10, onda=None, vuoto=None, piatto=1):
    """Tubo lungo una curva morbida. onda: (altezza, passo) per i soffietti e le guaine; vuoto: spessore, se la bocca si vede."""
    c = curva(punti, passi)
    if onda:  # punti fitti: quattro per ogni piega
        tot = [0]
        for a, b in zip(c, c[1:]): tot.append(tot[-1] + (b - a).length)
        n = max(8, int(tot[-1] / onda[1] * 5)); nuovi = []; j = 0
        for i in range(n + 1):
            s = tot[-1] * i / n
            while j < len(tot) - 2 and tot[j + 1] < s: j += 1
            nuovi.append(c[j].lerp(c[j + 1], (s - tot[j]) / max(1e-9, tot[j + 1] - tot[j])))
        c = nuovi; lungo = tot[-1] / n
    bm = bmesh.new(); anelli = []; su = Vector((0, 0, 1)) if abs((c[1] - c[0]).normalized().z) < .9 else Vector((1, 0, 0))
    def giri(raggio):
        nonlocal su
        f = []; s = su.copy()
        for i, a in enumerate(c):
            d = (c[min(i + 1, len(c) - 1)] - c[max(i - 1, 0)]).normalized(); s = (s - d * s.dot(d)).normalized(); l = d.cross(s)
            rr = raggio + (onda[0] * (.5 - .5 * math.cos(2 * math.pi * i * lungo / onda[1])) ** .7 if onda else 0)
            f.append([bm.verts.new(a + (l * math.cos(g) + s * math.sin(g) * piatto) * rr) for g in (2 * math.pi * k / lati for k in range(lati))])
        return f
    def cuci(A, C):
        for k in range(lati): bm.faces.new((A[k], A[(k + 1) % lati], C[(k + 1) % lati], C[k]))
    a = giri(r); [cuci(u, v) for u, v in zip(a, a[1:])]
    if vuoto: b = giri(r - vuoto); [cuci(u, v) for u, v in zip(b, b[1:])]; cuci(a[0], b[0]); cuci(a[-1], b[-1])
    else: bm.faces.new(a[0]); bm.faces.new(a[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)


def fascetta(dove, asse, r, gradi=0, k=1):
    """Fascetta a vite: nastro con i bordi rialzati, tacche, cassa e vite a taglio."""
    D = T(dove) @ verso(asse) @ giro(gradi); h = .0052 * k
    p.tornito([(r, -h), (r + .0012 * k, -h), (r + .0019 * k, -h * .8), (r + .0011 * k, -h * .6), (r + .0011 * k, h * .6), (r + .0019 * k, h * .8), (r + .0012 * k, h), (r, h)], FE, 48, D, True)
    n = int(2 * math.pi * r / (.0032 * k))
    for i in range(3, n // 2): g = 360 * i / n; p.blocco((.0006 * k, .0011 * k, h * 1.0), NE, D @ giro(g + 20) @ T((r + .0010 * k, 0, 0)) @ giro(14, 'X'), .0001)
    C = D @ T((r + .0048 * k, 0, 0)); p.blocco((.0075 * k, .013 * k, h * 2.3), FE, C, .0016 * k)
    p.tornito([(0, -.011 * k), (.0032 * k, -.011 * k), (.0032 * k, .009 * k), (.0050 * k, .009 * k), (.0050 * k, .0128 * k), (.0044 * k, .0135 * k), (0, .0135 * k)], FE, 6, C @ T((.0006 * k, 0, 0)) @ giro(-90, 'X')); p.blocco((.0088 * k, .0012 * k, .0016 * k), NE, C @ T((.0006 * k, .0133 * k, 0)), .0002)


def vite(x, y, z, r=.0055, d=(0, 0, 1), m=FE): p.bullone(r, T((x, y, z)) @ verso(d) @ giro(random.uniform(0, 60)), m)
def scritta(testo, alto, m, dove, sp=.0009):
    c = bpy.data.curves.new("t", 'FONT'); c.body, c.size, c.extrude, c.align_x, c.align_y, c.resolution_u = testo, alto, sp, 'CENTER', 'CENTER', 3; o = bpy.data.objects.new("t", c); scena.collection.objects.link(o)
    b = bmesh.new(); b.from_mesh(o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()); bpy.data.objects.remove(o); p.unisci(b, m, dove)
def spina(dove, d, k=1, m=PL):
    """Connettore elettrico: corpo, linguetta, cuffia di gomma."""
    D = T(dove) @ verso(d); p.blocco((.022 * k, .015 * k, .026 * k), m, D @ T((0, 0, .013 * k)), .0022 * k); p.blocco((.010 * k, .004 * k, .018 * k), m, D @ T((0, .0085 * k, .014 * k)), .001 * k)
    for z in (.006, .020): p.blocco((.0235 * k, .0165 * k, .0018 * k), m, D @ T((0, 0, z * k)), .0004)
    p.tornito([(.0085 * k, .025 * k), (.0085 * k, .031 * k), (.006 * k, .036 * k), (0, .036 * k)], GO, 16, D)
def guaina(punti, r=.0062): tubo(punti, r, PL, 10, 10, (.0013, .0042))


# --- Basamento di ghisa: nervature, tappi, sensori, numero di fusione.
B(-1.63, -1.17, -.34, .38, .73, .985, GH, .014); B(-1.645, -1.155, -.35, .39, .955, .990, GH, .006)
for i in range(9): B(-1.642, -1.628, -.31 + i * .083, -.300 + i * .083, .76, .955, GH, .004)
for z in (.80, .885): B(-1.640, -1.628, -.34, .38, z, z + .010, GH, .004)
for i in range(4): p.tornito([(0, -.004), (.019, -.004), (.021, .002), (.024, .002), (.024, -.012)], OT, 40, T((-1.632, -.235 + i * .165, .845)) @ verso((-1, 0, 0)))
scritta("FG 1.8  16V", .020, GH, T((-1.640, .12, .925)) @ giro(-90) @ X90, .003)
B(-1.60, -1.20, -.32, .36, .655, .735, NE, .02)  # coppa
for i in range(8): vite(-1.606, -.30 + i * .09, .728, .0045, (-1, 0, 0))
# Filtro dell'olio e sensore.
p.tornito([(0, .10), (.030, .10), (.037, .094), (.037, .012), (.033, .004), (.024, 0), (0, 0)], "blu", 48, T((-1.640, -.27, .80)) @ verso((-1, 0, -.12)))
for i in range(14): p.blocco((.0024, .005, .022), "blu", T((-1.640, -.27, .80)) @ verso((-1, 0, -.12)) @ giro(i * 360 / 14) @ T((.0372, 0, .083)), .001)
# --- Guarnizione a strati, poi testata d'alluminio lavorata.
B(-1.648, -1.152, -.352, .392, .990, .9925, FE, .0004); B(-1.646, -1.154, -.350, .390, .9925, .9945, NE, .0004)
B(-1.635, -1.165, -.345, .385, .9945, 1.100, AL, .007); B(-1.645, -1.155, -.352, .392, 1.078, 1.101, AL, .003)
for i in range(5): B(-1.645, -1.633, -.325 + i * .168, -.311 + i * .168, 1.0, 1.078, AL, .003)
for y in (-.352, .392): [vite(x, y, 1.04, .006, (0, -1 if y < 0 else 1, 0)) for x in (-1.58, -1.40, -1.22)]
# --- Coperchio punterie: fusione con bordo imbullonato, guarnizione di gomma, nervature, vano delle bobine.
B(-1.640, -1.160, -.348, .388, 1.101, 1.1045, GO, .001); B(-1.638, -1.162, -.346, .386, 1.1045, 1.114, AL, .003)
B(-1.622, -1.178, -.330, .370, 1.110, 1.160, AL, .013)
for x in (-1.631, -1.169):
    for i in range(6):
        y = -.300 + i * .128; p.tornito([(0, .114), (.0105, .114), (.0095, .124), (0, .124)], AL, 24, T((x, y, 0))); vite(x, y, 1.124, .0048)
for y in (-.27, -.18, -.09, .0, .10): B(-1.575, -1.405, y - .0075, y + .0075, 1.150, 1.1745, AL, .0045)
B(-1.395, -1.265, -.345, .245, 1.150, 1.166, AL, .004)  # cornice delle bobine
B(-1.385, -1.275, -.335, .235, 1.160, 1.1665, NE, .002)
scritta("QUATTRO VALVOLE", .019, AL, T((-1.600, -.09, 1.1605)) @ giro(-90), .0016)
# Pennellata gialla di Elia sulla nervatura: due strisciate irregolari, spesse quanto la vernice.
for x0, x1, y, z, g in ((-1.572, -1.520, .1000, 1.1748, 0), (-1.566, -1.512, .1010, 1.1753, 2)):
    bm = bmesh.new(); n = 26; su = [bm.verts.new((x0 + (x1 - x0) * i / n, y + .0062 + random.uniform(-.0009, .0009), z)) for i in range(n + 1)]; giu = [bm.verts.new((x0 + (x1 - x0) * i / n, y - .0062 + random.uniform(-.0009, .0009), z)) for i in range(n + 1)]
    for i in range(n): bm.faces.new((giu[i], giu[i + 1], su[i + 1], su[i]))
    e = bmesh.ops.extrude_face_region(bm, geom=bm.faces[:]); bmesh.ops.translate(bm, vec=(0, 0, .0005), verts=[v for v in e["geom"] if isinstance(v, bmesh.types.BMVert)]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "segno", T((0, 0, 0)))
for q in ((-1.545, .124), (-1.530, .131)): p.tornito([(0, .0008), (.0022, .0006), (.0030, 0)], "segno", 12, T((q[0], q[1], 1.1600)))  # gocce
# Tappo dell'olio, zigrinato.
D = T((-1.50, -.225 + .0, 1.160)); p.tornito([(.030, 0), (.030, .008), (.026, .010), (.026, .016)], AL, 48, D); p.tornito([(0, .034), (.020, .034), (.0235, .031), (.0245, .016), (.0245, .013), (0, .013)], NE, 48, D)
for i in range(24): p.blocco((.003, .0035, .014), NE, D @ giro(i * 15) @ T((.0248, 0, .023)), .001)
p.blocco((.040, .009, .010), NE, D @ T((0, 0, .037)) @ giro(35), .003); scritta("OLIO", .008, "ceramica", D @ T((0, -.012, .0342)) @ giro(-90), .0003)
# --- Bobine sulle candele, viti, spine e cablaggio.
YB = (-.30, -.13, .04, .21)
for y in YB:
    D = T((-1.330, y, 1.1665)); p.tornito([(.021, 0), (.021, .006), (.017, .010), (.0165, .026)], GO, 32, D); p.blocco((.056, .034, .026), PL, D @ T((.006, 0, .037)), .005); p.blocco((.040, .026, .004), PL, D @ T((.004, 0, .051)), .0015)
    p.blocco((.022, .020, .010), PL, D @ T((-.036, 0, .029)), .003); vite(-1.330 - .040, y, 1.1665 + .034, .0045)
    for k in range(4): p.blocco((.003, .030, .0015), PL, D @ T((-.010 + k * .008, 0, .0535)), .0005)
    spina((-1.300, y, 1.2035), (1, 0, .05), .85); tubo([(-1.268, y, 1.205), (-1.250, y + .008, 1.203), (-1.240, y + .03, 1.196)], .0042, NE, 10)
guaina([(-1.238, -.34, 1.185), (-1.240, -.18, 1.194), (-1.238, .0, 1.192), (-1.240, .15, 1.194), (-1.235, .26, 1.188), (-1.195, .33, 1.165), (-1.15, .36, 1.10)], .008)
for y in (-.21, .13): p.tornito([(.0085, -.004), (.0108, -.004), (.0108, .004), (.0085, .004)], NE, 24, T((-1.239, y, 1.193)) @ verso((0, 1, 0)), True); B(-1.247, -1.231, y - .004, y + .004, 1.160, 1.186, NE, .001)
# --- La bocca dell'aria: cornetto d'alluminio, soffietto di gomma, fascette, gomito verso il corpo farfallato.
R = .0310; Z = 1.1965
p.tornito([(R, 0), (R + .0015, -.006), (R + .0065, -.012), (R + .0115, -.012), (R + .0125, -.008), (R + .0065, .000), (R + .0040, .010), (R + .0040, .030), (R, .030)], AL, 64, T((-1.497, .30, Z)) @ Y90, True)
tubo([(-1.470, .30, Z), (-1.43, .30, Z), (-1.38, .30, Z), (-1.33, .30, Z), (-1.27, .30, Z - .003), (-1.20, .297, Z - .02), (-1.13, .28, Z - .055), (-1.09, .25, Z - .10)], R + .0025, GO, 40, 8, (.0070, .0118), .0030)
fascetta((-1.463, .30, Z), (1, 0, 0), R + .0068, 120)
for x in (-1.45, -1.36): B(x - .006, x + .006, .288, .312, 1.150, 1.163, AL, .002)
# --- Collettore di scarico davanti, brunito, con lo scudo termico.
for i, y in enumerate((-.255, -.085, .085, .255)):
    B(-1.654, -1.644, y - .042, y + .042, 1.008, 1.068, FE, .004)
    for s in (-1, 1): vite(-1.654, y + s * .031, 1.038 + s * .014, .0055, (-1, 0, 0), OT)
    tubo([(-1.650, y, 1.038), (-1.690, y, 1.034), (-1.716, y * .84, 1.000), (-1.722, y * .46 - .01, .935), (-1.716, y * .16 - .02, .865), (-1.700, (i - 1.5) * .03 - .02, .80)], .0205, GH, 24)
    p.tornito([(.0205, -.003), (.0245, -.001), (.0245, .003), (.0205, .004)], GH, 32, T((-1.6555, y, 1.038)) @ verso((-1, 0, 0)), True)
tubo([(-1.702, -.02, .825), (-1.698, -.02, .77), (-1.67, -.02, .70)], .046, GH, 32)
p.tornito([(0, 0), (.008, 0), (.008, .018), (.0065, .020), (.0065, .045), (.004, .050), (0, .050)], FE, 6, T((-1.742, -.02, .80)) @ verso((-1, 0, .3))); tubo([(-1.79, -.02, .815), (-1.82, -.06, .84), (-1.82, -.2, .90), (-1.78, -.36, .95)], .0035, NE, 8)
bm = bmesh.new(); N, K = 40, 14; g = [[bm.verts.new((-1.735 - .020 * math.sin(math.pi * j / K) - .0022 * math.sin(i * .95) * math.sin(math.pi * j / K), -.235 + .47 * i / N, 1.070 - .115 * j / K + .010 * math.cos(math.pi * 2 * i / N))) for j in range(K + 1)] for i in range(N + 1)]
for i in range(N):
    for j in range(K): bm.faces.new((g[i][j], g[i + 1][j], g[i + 1][j + 1], g[i][j + 1]))
e = bmesh.ops.extrude_face_region(bm, geom=bm.faces[:]); bmesh.ops.translate(bm, vec=(-.0014, 0, 0), verts=[v for v in e["geom"] if isinstance(v, bmesh.types.BMVert)]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, FE)
for y, z in ((-.20, 1.05), (.20, 1.05), (0, .985)): vite(-1.753 if z < 1 else -1.746, y, z, .006, (-1, 0, .15))
# --- Lato distribuzione: carter, pulegge, cinghia, alternatore.
B(-1.60, -1.20, .388, .425, .76, 1.135, PL, .012)
for x, z in ((-1.58, 1.11), (-1.22, 1.11), (-1.58, .95), (-1.22, .95), (-1.40, 1.12)): vite(x, .425, z, .005, (0, 1, 0))
def puleggia(x, z, r, m=FE, gole=5):
    f = [(0, 0), (r * .30, 0), (r * .34, .004), (r * .80, .004), (r * .86, 0), (r + .002, 0)]
    for k in range(gole): f += [(r - .001, .0025 + k * .0042), (r + .0012, .0046 + k * .0042)]
    f += [(r + .002, .026), (r * .86, .026), (r * .80, .018), (r * .34, .018), (r * .30, .028), (0, .028)]
    p.tornito(f, m, 64, T((x, .428, z)) @ verso((0, 1, 0))); vite(x, .456, z, .009, (0, 1, 0))
    for i in range(5): g = math.radians(72 * i); p.tornito([(0, .0186), (r * .13, .0186), (r * .15, .0175)], NE, 20, T((x + r * .57 * math.cos(g), .428, z + r * .57 * math.sin(g))) @ verso((0, 1, 0)))
RUOTE = ((-1.40, .80, .075), (-1.60, .93, .031), (-1.53, 1.055, .040), (-1.30, 1.02, .060))
for x, z, r in RUOTE: puleggia(x, z, r, NE if r > .07 else FE)
# La cinghia: tangenti esterne tra una puleggia e la prossima.
punti = []; n = len(RUOTE)
for i in range(n):
    (x0, z0, r0), (x1, z1, r1) = RUOTE[i], RUOTE[(i + 1) % n]; d = math.hypot(x1 - x0, z1 - z0); a = math.atan2(z1 - z0, x1 - x0) + math.acos((r0 - r1) / d); punti.append((a, i, (i + 1) % n))
giri = []
for i in range(n):
    esce, entra = punti[i][0], punti[i - 1][0]
    while entra < esce: entra += 2 * math.pi
    x, z, r = RUOTE[i]; giri += [(x + (r + .003) * math.cos(entra + (esce - entra) * k / 14), z + (r + .003) * math.sin(entra + (esce - entra) * k / 14)) for k in range(15)]
bm = bmesh.new(); fuori_ = [[bm.verts.new((x, y, z)) for x, z in giri] for y in (.4315, .4525)]; m_ = len(giri)
cx, cz = sum(q[0] for q in giri) / m_, sum(q[1] for q in giri) / m_
for k in range(m_): bm.faces.new((fuori_[0][k], fuori_[0][(k + 1) % m_], fuori_[1][(k + 1) % m_], fuori_[1][k]))
e = bmesh.ops.extrude_face_region(bm, geom=bm.faces[:])
for v in [v for v in e["geom"] if isinstance(v, bmesh.types.BMVert)]: d = Vector((v.co.x - cx, 0, v.co.z - cz)).normalized(); v.co += d * .0042
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, GO)
# Alternatore: due gusci di alluminio con le feritoie e il rame che si intravede.
D = T((-1.60, .425, .93)) @ verso((0, -1, 0)); p.tornito([(0, 0), (.030, 0), (.054, .012), (.060, .024), (.060, .050), (.058, .052), (.058, .064), (.060, .066), (.060, .096), (.052, .110), (.020, .114), (0, .114)], AL, 48, D); p.tornito([(.0585, .026), (.0585, .090)], RA, 48, D)
for i in range(18):
    p.blocco((.030, .0045, .003), NE, D @ giro(i * 20) @ T((.040, 0, .0085)) @ giro(33, 'Y'), .0008); p.blocco((.0035, .0050, .020), NE, D @ giro(i * 20) @ T((.0600, 0, .080)), .0008); p.blocco((.0035, .0050, .018), NE, D @ giro(i * 20) @ T((.0600, 0, .037)), .0008)
for g in (60, 200, 320): p.blocco((.020, .016, .104), AL, D @ giro(g) @ T((.064, 0, .056)), .004); p.tornito([(0, 0), (.0040, 0), (.0040, .006), (0, .006)], FE, 6, D @ giro(g) @ T((.066, 0, .108)))
# --- Collettore di aspirazione dietro, iniettori, corpo farfallato.
tubo([(-1.055, -.30, 1.085), (-1.055, -.1, 1.090), (-1.055, .1, 1.090), (-1.055, .22, 1.085)], .044, AL, 32)
for y in (-.255, -.085, .085, .215):
    tubo([(-1.060, y, 1.115), (-1.085, y, 1.135), (-1.120, y, 1.120), (-1.150, y, 1.075), (-1.165, y, 1.045)], .0225, AL, 24); B(-1.166, -1.152, y - .034, y + .034, 1.012, 1.072, AL, .003); [vite(-1.150, y + s * .028, 1.060, .005, (1, 0, .3)) for s in (-1, 1)]
    p.tornito([(.0075, 0), (.0085, .010), (.0085, .030), (.0065, .032), (.0065, .042)], PL, 16, T((-1.158, y, 1.082)) @ verso((.25, 0, 1))); p.tornito([(.0088, .008), (.0098, .010), (.0088, .012)], "blu", 16, T((-1.158, y, 1.082)) @ verso((.25, 0, 1)))
tubo([(-1.147, -.33, 1.128), (-1.147, 0, 1.128), (-1.147, .27, 1.128)], .0095, FE, 6); tubo([(-1.147, -.33, 1.128), (-1.16, -.37, 1.12), (-1.12, -.42, 1.08), (-1.0, -.45, 1.02)], .006, GO, 12); fascetta((-1.150, -.342, 1.127), (.2, 1, 0), .0068, 200, .75)
p.tornito([(.042, 0), (.050, 0), (.050, .010), (.040, .012), (.040, .050), (.046, .052), (.046, .060), (.034, .060)], AL, 40, T((-1.068, .245, 1.085)) @ verso((-.15, .3, .1)))
# --- Scatola del filtro: vaschetta, coperchio nervato, ganci di molla, e il manicotto con le fascette.
B(-1.86, -1.585, -.65, -.36, .93, 1.035, PL, .014); B(-1.868, -1.577, -.658, -.352, 1.035, 1.045, PL, .003); B(-1.862, -1.583, -.652, -.358, 1.045, 1.112, PL, .018)
for i in range(7): B(-1.83, -1.615, -.625 + i * .038, -.619 + i * .038, 1.108, 1.1165, PL, .002)
for x, y, d in ((-1.80, -.352, 0), (-1.65, -.352, 0), (-1.868, -.58, 90), (-1.868, -.44, 90)):
    D = T((x, y, 1.040)) @ giro(d); p.blocco((.016, .004, .050), FE, D @ T((0, .004, 0)), .0014); p.blocco((.016, .013, .003), FE, D @ T((0, -.001, .024)), .001); p.blocco((.020, .005, .007), FE, D @ T((0, .007, -.020)), .002)
B(-1.79, -1.69, -.54, -.47, 1.113, 1.1172, "carta", .0003); scritta("FILTRO ARIA", .0095, NE, T((-1.727, -.505, 1.1173)) @ giro(-90), .0002); scritta("cambio 15.000 km", .0065, NE, T((-1.752, -.505, 1.1173)) @ giro(-90), .0002)
tubo([(-1.640, -.352, 1.075), (-1.642, -.32, 1.078), (-1.70, -.24, 1.095), (-1.74, -.15, 1.105), (-1.735, -.06, 1.115), (-1.69, .0, 1.122), (-1.64, .0, 1.125)], .034, GO, 32, 9, (.0062, .0125))
fascetta((-1.6405, -.338, 1.077), (0, 1, 0), .0402, 60); fascetta((-1.665, .0, 1.1245), (1, 0, .05), .0402, 200)
p.tornito([(0, 0), (.036, 0), (.036, .030), (.043, .032), (.043, .040), (0, .040)], AL, 40, T((-1.620, .0, 1.127)) @ verso((-1, 0, 0)))
# --- Radiatore: alette, serbatoi di plastica bordati, tappo a pressione, traversa.
B(-1.925, -1.902, -.47, .47, .72, 1.055, NE, .001)
for i in range(118): B(-1.899, -1.8975, -.466 + i * .0079, -.4648 + i * .0079, .722, 1.053, AL, .0003)
for i in range(24): B(-1.900, -1.8955, -.468, .468, .726 + i * .0141, .7285 + i * .0141, AL, .0006)
for s in (-1, 1):
    B(-1.938, -1.885, s * .50 - .032, s * .50 + .032, .70, 1.075, PL, .012)
    for i in range(16): B(-1.941, -1.882, s * .468 - .004, s * .468 + .004, .715 + i * .0222, .727 + i * .0222, AL, .001)
B(-1.950, -1.872, -.60, .60, 1.075, 1.097, NE, .005); [vite(-1.911, y, 1.097, .007) for y in (-.56, -.28, .28, .56)]
for y in (-.42, -.14, .14, .42): B(-1.935, -1.888, y - .045, y + .045, 1.090, 1.0985, NE, .003)
D = T((-1.911, .415, 1.097)); p.tornito([(.021, -.02), (.021, .006), (.027, .007), (.027, .010)], AL, 40, D); p.tornito([(0, .022), (.018, .022), (.021, .019), (.030, .018), (.0315, .015), (.0315, .009), (0, .009)], FE, 48, D); p.blocco((.012, .070, .006), FE, D @ giro(25) @ T((0, 0, .0185)), .002)
scritta("NON APRIRE A CALDO", .0062, NE, D @ T((0, 0, .0221)) @ giro(-65), .0002)
# Manicotti dell'acqua con le fascette.
for (pt, a, da, b, db) in (([(-1.885, .47, 1.03), (-1.85, .46, 1.055), (-1.78, .40, 1.10), (-1.72, .345, 1.10), (-1.66, .33, 1.05), (-1.63, .33, 1.04)], (-1.868, .466, 1.045), (.8, -.2, .5), (-1.648, .33, 1.045), (1, 0, -.2)),
                           ([(-1.885, -.46, .77), (-1.83, -.44, .775), (-1.76, -.38, .82), (-1.70, -.33, .86), (-1.64, -.31, .87)], (-1.865, -.455, .771), (1, .3, 0), (-1.655, -.314, .869), (1, .2, 0))):
    tubo(pt, .0205, GO, 28); fascetta(a, da, .0207, 90); fascetta(b, db, .0207, 140)
# --- Batteria con morsetti, cavi e staffa.
B(-1.19, -1.01, .43, .665, .90, 1.085, PL, .006); B(-1.193, -1.007, .427, .668, 1.085, 1.110, NE, .005)
for i in range(6): p.tornito([(0, .0035), (.009, .0035), (.0105, .001), (.0105, -.001)], NE, 24, T((-1.05, .455 + i * .037, 1.110))); p.blocco((.013, .002, .001), PL, T((-1.05, .455 + i * .037, 1.1138)), .0003)
B(-1.192, -1.191, .47, .63, .94, 1.05, "carta", .0002); scritta("12V  60Ah", .022, "rosso", T((-1.1922, .55, 1.01)) @ giro(-90) @ X90, .0003); scritta("540 A", .014, NE, T((-1.1922, .55, .975)) @ giro(-90) @ X90, .0003)
for y, m, su in ((.465, "rosso", 1), (.63, NE, 0)):
    p.tornito([(.0088, 0), (.0080, .018), (0, .018)], FE, 20, T((-1.15, y, 1.110))); p.tornito([(.0092, .002), (.0145, .002), (.0145, .013), (.0092, .013)], OT, 24, T((-1.15, y, 1.110)), True); p.blocco((.030, .012, .010), OT, T((-1.170, y, 1.118)), .002); vite(-1.176, y, 1.124, .0042)
    if su: p.blocco((.040, .034, .004), m, T((-1.158, y, 1.132)) @ giro(12, 'Y'), .0015)
    tubo([(-1.185, y, 1.118), (-1.215, y - .01, 1.118), (-1.225, y - .02, 1.08), (-1.20, y - .02 * (1 if su else -2), 1.0), (-1.17, .425, .92)], .0062, m, 12)
B(-1.115, -1.085, .425, .672, 1.110, 1.116, FE, .001); tubo([(-1.10, .428, 1.113), (-1.10, .424, 1.0), (-1.10, .424, .91)], .003, FE, 8); vite(-1.10, .434, 1.116, .0048)
# --- Vaschetta del liquido, asta dell'olio, vaschetta freni, duomi.
B(-1.86, -1.72, .53, .66, .94, 1.085, "ceramica", .022); B(-1.862, -1.718, .528, .662, 1.012, 1.016, "ceramica", .001); D = T((-1.79, .595, 1.085)); p.tornito([(.022, 0), (.022, .008)], "ceramica", 32, D); p.tornito([(0, .026), (.022, .026), (.026, .023), (.027, .008), (0, .008)], "blu", 40, D)
for i in range(18): p.blocco((.0028, .0035, .013), "blu", D @ giro(i * 20) @ T((.0272, 0, .015)), .0008)
for z, t in ((1.045, "MAX"), (.985, "MIN")): B(-1.8612, -1.8600, .565, .585, z, z + .0016, NE, .0002); scritta(t, .010, NE, T((-1.8605, .610, z)) @ giro(-90) @ X90, .0002)
tubo([(-1.74, .54, 1.07), (-1.76, .50, 1.10), (-1.84, .44, 1.115), (-1.892, .425, 1.112)], .0055, GO, 12)
tubo([(-1.655, -.15, .90), (-1.668, -.15, 1.0), (-1.660, -.155, 1.09), (-1.655, -.157, 1.15)], .0042, FE, 10); p.tornito([(.0065, 0), (.0075, .004), (.0075, .016), (.005, .020), (0, .020)], "giallo", 16, T((-1.655, -.157, 1.148)))
tubo([(-1.655, -.157, 1.165), (-1.655, -.172, 1.180), (-1.655, -.170, 1.200), (-1.655, -.157, 1.208), (-1.655, -.144, 1.200), (-1.655, -.142, 1.180), (-1.655, -.156, 1.165)], .0035, "giallo", 10)
for s in (-1, 1):
    D = T((-1.24, s * .60, 1.02 if s < 0 else .86)); p.tornito([(.062, -.02), (.058, .010), (.046, .016), (.020, .016), (.018, .022), (0, .022)], NE, 48, D); p.tornito([(.010, .02), (.010, .036), (.0085, .038), (0, .038)], FE, 6, D)
    for g in (30, 150, 270): q = math.radians(g); p.bullone(.0065, D @ T((.036 * math.cos(q), .036 * math.sin(q), .016)), FE)
B(-1.03, -.93, -.62, -.52, 1.05, 1.105, "ceramica", .012); p.tornito([(0, .022), (.022, .022), (.025, .018), (.025, .004), (0, 0)], NE, 32, T((-.98, -.57, 1.105)))
# --- Cablaggi con le guaine corrugate e le fascette di plastica.
for q in ([(-1.62, .41, 1.10), (-1.60, .45, 1.13), (-1.50, .50, 1.12), (-1.36, .52, 1.09), (-1.24, .50, 1.05), (-1.19, .44, 1.0)], [(-1.58, -.40, 1.06), (-1.50, -.42, 1.09), (-1.38, -.41, 1.11), (-1.26, -.39, 1.12), (-1.238, -.34, 1.185)],
          [(-1.88, .55, 1.09), (-1.80, .50, 1.115), (-1.70, .46, 1.10), (-1.62, .41, 1.10)], [(-1.70, -.32, .97), (-1.665, -.365, 1.02), (-1.60, -.40, 1.05), (-1.58, -.40, 1.06)]): guaina(q)
for x, y, z, d in ((-1.50, .50, 1.12, (1, .2, -.1)), (-1.38, -.41, 1.11, (1, .1, .1)), (-1.70, .46, 1.10, (1, -.5, 0))): p.tornito([(.0074, -.0022), (.0088, -.0022), (.0088, .0022), (.0074, .0022)], NE, 20, T((x, y, z)) @ verso(d), True); p.blocco((.005, .0055, .005), NE, T((x, y, z + .0095)), .001); p.blocco((.0024, .0010, .014), NE, T((x, y + .002, z + .018)) @ giro(20, 'X'), .0003)
spina((-1.655, .20, 1.045), (-.4, 0, 1), .9); tubo([(-1.670, .20, 1.078), (-1.68, .24, 1.10), (-1.66, .33, 1.12), (-1.62, .41, 1.10)], .004, NE, 8)
# --- Vano: pareti e fondo, con saldature e bulloni.
B(-1.925, -.875, -.65, .65, .60, .615, NE, .004); B(-.915, -.885, -.70, .70, .60, 1.16, NE, .006)
for s in (-1, 1):
    B(-1.945, -.895, s * .70 - .010, s * .70 + .010, .56, 1.12, NE, .004); B(-1.945, -.895, s * .685 - .010, s * .685 + .010, 1.105, 1.122, NE, .004)
    for i in range(6): vite(-1.90 + i * .19, s * .685, 1.122, .006)
o = p.salva(cubo=1.0)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_EEVEE_NEXT'; scena.render.resolution_x, scena.render.resolution_y = 900, 640; scena.view_settings.look = 'AgX - Medium High Contrast'
    for m in o.data.materials: m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (*COLORI[m.name], 1); b.inputs["Metallic"].default_value = 1 if m.name in (AL, FE, RA, OT) else .6 if m.name == GH else 0; b.inputs["Roughness"].default_value = .38
    w = bpy.data.worlds.new("w"); scena.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.5, .6, .7, 1); w.node_tree.nodes["Background"].inputs[1].default_value = .5
    for q, e, s in (((-2.2, -.9, 2.2), 45, .6), ((-1.3, .9, 2.1), 25, .3)): l = bpy.data.objects.new("l", bpy.data.lights.new("l", 'AREA')); l.data.size, l.data.energy = s, e; l.location = q; l.rotation_euler = (Vector((-1.5, 0, 1.1)) - l.location).to_track_quat('-Z', 'Y').to_euler(); scena.collection.objects.link(l)
    k = bpy.data.objects.new("k", bpy.data.cameras.new("k")); scena.collection.objects.link(k); scena.camera = k; k.data.clip_start = .005
    for i, (da, a, mm) in enumerate((((-2.75, .22, 1.80), (-1.55, .02, 1.06), 40), ((-1.95, .42, 1.42), (-1.50, .22, 1.14), 34), ((-2.02, -.30, 1.40), (-1.66, -.20, 1.08), 34), ((-1.55, .15, 1.172), (-1.50, .28, 1.19), 20))):
        k.location = da; k.data.lens = mm; k.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"motore_{i}.png"); bpy.ops.render.render(write_still=True)
