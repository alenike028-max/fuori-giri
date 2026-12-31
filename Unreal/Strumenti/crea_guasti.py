"""Un guasto diverso per ogni luogo: prima era ovunque lo stesso tubo di rame. Elia ci lavora con la chiave, a un palmo dagli occhi.

blender -b --factory-startup -P crea_guasti.py -- cartella_uscita
Misure vere, in metri. Il dado da stringere e nell'origine, con l'asse lungo X; chi lavora sta dalla parte di -X, il pezzo si appoggia verso +X.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

Y, X = giro(90, 'X'), giro(90, 'Y'); caso = random.Random(12); V = giro(-90, 'Y')          # V: l'asse Z guarda chi lavora
def dado(p, m="acciaio", r=.040, dove=Matrix.Identity(4)):
    """Il dado che la chiave afferra (come in crea_sala.py), con la rondella, il filetto che sporge e i segni di chi l'ha gia stretto."""
    p.tornito([(.021, -.020), (r * .90, -.020), (r, -.015), (r, .013), (r * .90, .018), (.021, .018)], m, 6, dove @ V @ giro(30), chiuso=True)
    p.tornito([(.021, -.027), (r * 1.42, -.027), (r * 1.48, -.0245), (r * 1.42, -.0205), (.021, -.0205)], "metallo", 40, dove @ V, chiuso=True)
    p.tornito([(0, -.03), (.0205, -.03), (.0205, .038), (.016, .046), (0, .046)], "metallo", 28, dove @ V); [p.tornito([(.0203, z), (.0225, z + .0018), (.0203, z + .0036)], "metallo", 28, dove @ V) for z in (.0195, .0245, .0295, .0345)]
    for k in range(3): p.blocco((.0012, .010 + .004 * k, .0014), "ottone", dove @ T((-.0186, .012 * (k - 1), .016 - .004 * k)) @ giro(20 * k, 'X'), .0003)      # graffi di una chiave scivolata
def tubo(p, punti, r, m, lati=20, dove=Matrix.Identity(4)):
    v = [Vector(q) for q in punti]; fitti = []
    for i in range(len(v) - 1):
        a, b, c, d = v[max(0, i - 1)], v[i], v[i + 1], v[min(len(v) - 1, i + 2)]
        for k in range(10): t = k / 10; fitti.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    fitti.append(v[-1]); bm = bmesh.new(); giri = []; l = None
    for i, q in enumerate(fitti):
        d = (fitti[min(i + 1, len(fitti) - 1)] - fitti[max(0, i - 1)]).normalized(); l = (d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))) if l is None else l - d * l.dot(d)).normalized(); n = l.cross(d); giri.append([bm.verts.new(q + (l * math.cos(g) + n * math.sin(g)) * r) for g in (2 * math.pi * j / lati for j in range(lati))])
    for A, B in zip(giri, giri[1:]):
        for j in range(lati): bm.faces.new((A[j], A[(j + 1) % lati], B[(j + 1) % lati], B[j]))
    bm.faces.new(giri[0][::-1]); bm.faces.new(giri[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m, dove)
def vite(p, dove, r=.016, m="acciaio"):
    """Vite a brugola: il cavo esagonale e la zigrinatura si vedono da vicino."""
    p.tornito([(0, .004), (r * .52, .004), (r * .55, r * .95), (r * .94, r), (r, r * .9), (r, 0), (0, 0)], m, 6 if r < .01 else 40, dove); p.tornito([(0, .0042), (r * .53, .0042)], "scuro", 6, dove); [p.blocco((.0016, .0016, r * .8), m, dove @ giro(15 * k) @ T((r, 0, r * .45)), .0004) for k in range(24)]

# Testata: il cappello di un supporto dell'albero a camme, con l'olio che cola dal giunto.
p = Pezzo("guasto_cappello"); bm = bmesh.new(); f = []
for i in range(41):
    g = math.pi * i / 40; f.append([bm.verts.new((x, -r * math.cos(g), r * math.sin(g) + .06)) for x, r in ((.055, .165), (.055, .255), (.245, .255), (.245, .165))])
for a, b in zip(f, f[1:]): [bm.faces.new((a[j], b[j], b[(j + 1) % 4], a[(j + 1) % 4])) for j in range(4)]
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "alluminio")
p.blocco((.21, .78, .11), "alluminio", T((.150, 0, .015)), .012); p.blocco((.24, .86, .16), "ghisa", T((.165, 0, -.125)), .014); p.tornito([(0, -.02), (.162, -.02), (.162, .22), (0, .22)], "metallo", 64, T((.045, 0, .06)) @ X)
for s in (-1, 1): p.tornito([(0, .15), (.034, .15), (.036, .146), (.036, .11), (.058, .108), (.060, .104), (.060, .07), (0, .07)], "acciaio", 12, T((.150, s * .315, 0))); vite(p, T((.150, s * .315, .15)), .026)
p.blocco((.055, .17, .13), "alluminio", T((.040, 0, 0)), .014); p.blocco((.006, .10, .030), "ottone", T((.0525, .19, .035)), .002); [p.blocco((.002, .004, .016), "scuro", T((.049, .155 + .012 * k, .035)), .0004) for k in range(6)]
for k in range(7): y = caso.uniform(-.34, .34); l = caso.uniform(.05, .15); p.tornito([(0, 0), (.007, -.006), (.005, -l * .5), (.0035, -l * .8), (.0075, -l * .94), (0, -l)], "olio", 12, T((.041, y, -.043)))
dado(p); p.salva(.6)
# Testata: il registro della punteria, bilanciere e controdado.
p = Pezzo("guasto_registro"); bm = bmesh.new(); prof = [(-.30, .05, .055), (-.20, .062, .060), (-.08, .070, .052), (.05, .078, .050), (.17, .070, .060), (.30, .046, .050)]; f = [[bm.verts.new((x, y, z)) for x, z in ((.045, -h), (.045 + 2 * w, -h), (.045 + 2 * w, h), (.045, h))] for y, h, w in prof]
for a, b in zip(f, f[1:]): [bm.faces.new((a[j], b[j], b[(j + 1) % 4], a[(j + 1) % 4])) for j in range(4)]
bm.faces.new(f[0]); bm.faces.new(f[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.010, segments=3, affect='EDGES', profile=.5); p.unisci(bm, "acciaio")
p.tornito([(.052, -.09), (.082, -.09), (.086, -.084), (.086, .084), (.082, .09), (.052, .09)], "ghisa", 48, T((.10, .20, 0)) @ X, chiuso=True); p.tornito([(0, -.30), (.050, -.30), (.050, .34), (0, .34)], "metallo", 48, T((.10, .20, 0)) @ X)
p.tornito([(.0, .0), (.032, 0), (.040, .012), (.040, .10), (.032, .11), (0, .11)], "metallo", 48, T((.10, -.235, -.17))); p.tornito([(0, -.02), (.018, -.02), (.018, .19), (.014, .20), (0, .20)], "acciaio", 24, T((.10, -.235, -.05)))
tubo(p, [(.10 + .062 * math.cos(.62 * k), -.235 + .062 * math.sin(.62 * k), -.50 + .0055 * k) for k in range(62)], .0085, "acciaio", 12); p.blocco((.04, .11, .10), "ghisa", T((.040, 0, 0)), .012); [p.tornito([(0, 0), (.004, .001), (.0045, .004), (0, .006)], "olio", 10, T((.024, caso.uniform(-.05, .05), caso.uniform(-.04, .04))) @ V) for k in range(9)]
dado(p, "ottone"); p.salva(.6)
# Turbina e raffreddamento: la fascetta a vite, stretta attorno a un tubo.
def fascetta(nome, tubo_, nastro, sporco):
    p = Pezzo(nome); R = .34; C = T((.055 + R, 0, 0)); p.tornito([(0, -.55), (R - .016, -.55), (R - .010, -.10), (R - .002, -.075), (R - .002, .075), (R - .010, .10), (R - .016, .55), (0, .55)], tubo_, 96, C)
    for z in (-.34, -.24, .24, .34): p.tornito([(R - .020, z - .022), (R + .004, z - .012), (R + .004, z + .012), (R - .020, z + .022)], tubo_, 96, C)
    p.tornito([(R - .003, -.052), (R + .0025, -.055), (R + .0045, -.052), (R + .0045, .052), (R + .0025, .055), (R - .003, .052)], nastro, 128, C, chiuso=True); [p.blocco((.004, .0055, .058), "scuro", C @ giro(180 + 2.1 * k) @ T((R + .0040, 0, 0)), .001) for k in range(9, 44)]
    p.blocco((.040, .135, .088), nastro, T((.022, -.055, 0)), .010); p.tornito([(.0, -.075), (.030, -.075), (.033, -.066), (.033, .058), (.028, .066), (0, .066)], "metallo", 32, T((.012, -.060, 0)) @ Y); [p.tornito([(.0325, z), (.0365, z + .003), (.0325, z + .006)], "metallo", 32, T((.012, -.060, 0)) @ Y) for z in (-.055 + .011 * k for k in range(10))]
    p.blocco((.026, .060, .060), nastro, T((.020, .0, 0)), .008)
    for k in range(16): a = caso.uniform(-70, 70); z = caso.choice((-1, 1)) * caso.uniform(.055, .16); grumo(p, sporco, C @ giro(180 + a) @ T((R + .002, 0, z)), caso.uniform(.006, .022), (.45, 1.2, 1), k, .5)
    dado(p); p.salva(.6)
fascetta("guasto_fascetta", "ghisa", "acciaio", "pietra"); fascetta("guasto_fascetta_gomma", "gomma", "metallo", "brina")
# Turbina, lato freddo: un dado grande, gelato, con le colate di ghiaccio.
p = Pezzo("guasto_gelato"); p.tornito([(0, .20), (.26, .20), (.27, .19), (.27, .095), (.255, .085), (0, .085)], "alluminio", 80, X); p.tornito([(.0, .09), (.085, .09), (.092, .083), (.092, .030), (.085, .022), (0, .022)], "acciaio", 6, X); [vite(p, T((.085, .205 * math.cos(g), .205 * math.sin(g))) @ V, .020) for g in (math.pi / 3 * k + .3 for k in range(6))]
for k in range(60): d, a = caso.uniform(.06, .25), caso.uniform(0, 6.283); grumo(p, "ghiaccio" if k % 3 else "brina", T((.080 - .05 * (d < .1), d * math.cos(a), d * math.sin(a))) @ giro(caso.uniform(0, 360), 'X'), caso.uniform(.008, .034), (.45, 1.2, 1), k, .4)
for k in range(9): y, l = caso.uniform(-.21, .21), caso.uniform(.05, .17); p.tornito([(0, .01), (.014, 0), (.010, -l * .4), (.0045, -l * .8), (0, -l)], "ghiaccio", 14, T((.070, y, -.18 - .05 * (1 - abs(y) * 4))))
dado(p); p.salva(.6)
# Impianto: il morsetto, con il rame che esce dalla guaina e il cartellino.
p = Pezzo("guasto_morsetto"); p.blocco((.17, .62, .24), "nylon", T((.130, 0, -.02)), .012); [p.blocco((.012, .012, .20), "nylon", T((.042, -.255 + .17 * k, -.02)), .004) for k in range(4)]
for k, y in enumerate((-.17, 0, .17)):
    p.blocco((.026, .115, .13), "ottone", T((.034, y, .010)), .006)
    if y: vite(p, T((.021, y, .030)) @ V, .022, "ottone")
    tubo(p, [(.075, y, -.09), (.060, y + .004, -.18), (.075, y - .02, -.30), (.13, y + .03, -.46)], .026, ("rosso", "scuro", "azzurro")[k], 18)
    for j in range(14): g = j * 2.4; r = .0045 * math.sqrt(j); tubo(p, [(.066 + r * math.cos(g), y + r * math.sin(g) * 1.3, -.10), (.046 + r * math.cos(g), y + r * math.sin(g) * 2.2, -.055), (.030, y + .020 * math.sin(g), -.018 + .004 * (j % 3))], .0032, "rame", 6)
p.blocco((.004, .20, .045), "foglio", T((.043, -.04, .082)), .001); [p.blocco((.001, .010, .022), "scuro", T((.0405, -.12 + .021 * k, .082)), .0003) for k in range(8) if k != 3]; p.blocco((.035, .060, .060), "ottone", T((.030, 0, 0)), .008)
for k in range(12): grumo(p, "scuro", T((.034, caso.uniform(-.05, .05), caso.uniform(-.05, .05))) @ V, caso.uniform(.004, .013), (1, 1, .4), k, .5)
dado(p, "ottone"); p.salva(.6)
# Radio: il bordo del cestello dell'altoparlante, con la guarnizione e la sospensione ondulata.
p = Pezzo("guasto_cestello"); C = T((.09, 0, .62)); p.tornito([(.50, .0), (.70, .0), (.71, .008), (.71, .030), (.70, .038), (.50, .038)], "verniciato", 120, C @ V, chiuso=True); p.tornito([(.48, .038), (.52, .040), (.55, .060), (.58, .040), (.61, .060), (.64, .040), (.66, .038)], "gomma", 120, C @ V); p.tornito([(.30, -.09), (.48, .036), (.485, .032), (.31, -.10)], "carta", 120, C @ V)
[p.bullone(.018, C @ giro(45 * k + 22, 'X') @ T((-.040, 0, .675)) @ V, "acciaio") for k in range(8)]; p.blocco((.040, .13, .11), "verniciato", T((.048, 0, .005)), .010); p.blocco((.10, .055, .42), "verniciato", T((.14, 0, -.14)) @ giro(-14, 'Y'), .010); tubo(p, [(.07, .10, -.05), (.06, .19, -.10), (.09, .25, -.22), (.10, .22, -.40)], .011, "rosso", 14); tubo(p, [(.07, .12, -.02), (.055, .23, -.06), (.09, .29, -.20), (.11, .27, -.40)], .011, "scuro", 14)
dado(p); p.salva(.6)
# La notte: il mozzo di una ruota, bagnato, con il dado allentato.
p = Pezzo("guasto_ruota"); p.tornito([(0, .05), (.10, .05), (.115, .035), (.13, .06), (.30, .085), (.34, .06), (.36, .07), (.36, .16), (0, .16)], "acciaio", 96, T((.02, .0, .115)) @ X)
for k in range(5):
    a = 2 * math.pi * k / 5 - math.pi / 2; q = (.115 * math.cos(a), .115 + .115 * math.sin(a))
    if k: p.tornito([(0, -.006), (.018, -.006), (.024, .0), (.024, .040), (.034, .052), (0, .052)], "metallo", 6, T((.022, q[0], q[1])) @ X)
    p.tornito([(.030, .050), (.040, .056), (.040, .064), (.030, .066)], "scuro", 32, T((.022, q[0], q[1])) @ X, chiuso=True)
for k in range(5): p.blocco((.05, .070, .30), "acciaio", T((.10, 0, .115)) @ giro(72 * k + 36, 'X') @ T((0, 0, .34)), .012)
for k in range(34): d, a = caso.uniform(.05, .33), caso.uniform(0, 6.283); p.tornito([(0, .003), (.004, .002), (.0055, 0), (0, 0)], "ghiaccio", 10, T((.070 + .02 * (d > .28), d * math.cos(a), .115 + d * math.sin(a))) @ V)
dado(p, "metallo"); p.salva(.6)
