"""I pezzi della turbina: il collettore rovente, le due giranti sullo stesso albero, il lato freddo con il ghiaccio.

blender -b --factory-startup -P crea_turbina.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Tutto corre lungo X; l'asse e a 4.32 m dal pavimento, come in LogicaTurbina.h.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

ASSE, TORSIONE, CALDE, FREDDE = 4.32, .06, 7, 7  # radianti per metro
TUBO, CORONA = 5.6, 4.42
X = giro(90, 'Y')  # quello che e tornito attorno a Z finisce lungo X
caso = random.Random(5); pezzi = []


def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))


def pala(p, m, r0, r1, x0, x1, spesso, curva, angolo, passi=(18, 14)):
    """Una pala: superficie curva con spessore, piu sottile in punta e ai bordi. Angolo zero: punta in basso."""
    bm = bmesh.new(); nr, nx = passi; lati = []
    for s in (-1, 1):
        griglia = []
        for i in range(nr + 1):
            u = i / nr; r = r0 + (r1 - r0) * u; riga = []
            for j in range(nx + 1):
                v = j / nx; x = x0 + (x1 - x0) * v; bordo = min(1, 6 * min(v, 1 - v) + .25)
                g = angolo - TORSIONE * x - curva * (1 - u) ** 2 * (v - .5) + s * spesso * (1.15 - .6 * u) * bordo / (2 * r)
                riga.append(bm.verts.new((x, r * math.sin(g), -r * math.cos(g))))
            griglia.append(riga)
        lati.append(griglia)
    A, B = lati
    for i in range(nr):
        for j in range(nx): bm.faces.new((A[i][j], A[i][j + 1], A[i + 1][j + 1], A[i + 1][j])); bm.faces.new((B[i][j], B[i + 1][j], B[i + 1][j + 1], B[i][j + 1]))
        for j in (0, nx): bm.faces.new((A[i][j], A[i + 1][j], B[i + 1][j], B[i][j]))
    for j in range(nx):
        for i in (0, nr): bm.faces.new((A[i][j], B[i][j], B[i][j + 1], A[i][j + 1]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)


# Girante calda: mozzo fuso, sette pale larghe, il dado in punta.
p = Pezzo("turbina_girante")
p.tornito([(0, -2.05), (.30, -2.02), (.46, -1.85), (.50, -1.55), (.62, -1.35), (.95, -1.0), (1.25, -.4), (1.45, .35), (1.55, .95), (1.55, 1.12), (.62, 1.16), (0, 1.16)], "ghisa", 96, X)
bm = bmesh.new(); bmesh.ops.create_cone(bm, segments=6, cap_ends=True, radius1=.48, radius2=.44, depth=.5, matrix=T((-1.95, 0, 0)) @ X); bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.05, segments=2, affect='EDGES', profile=.5); p.unisci(bm, "scuro")
for k in range(CALDE): pala(p, "acciaio", 1.0, 4.30, -1.05, 1.05, .20, 1.1, 2 * math.pi * k / CALDE)
fatto(p, 1.5)

# Girante fredda: sette pale lunghe che arrivano a terra e, tra loro, sette corte.
p = Pezzo("turbina_compressore")
p.tornito([(0, 2.15), (.26, 2.1), (.44, 1.95), (.50, 1.6), (.60, 1.25), (.80, .7), (1.15, .1), (1.6, -.6), (1.9, -1.05), (1.9, -1.16), (.62, -1.18), (0, -1.18)], "alluminio", 96, X)
bm = bmesh.new(); bmesh.ops.create_cone(bm, segments=6, cap_ends=True, radius1=.46, radius2=.42, depth=.5, matrix=T((2.0, 0, 0)) @ X); bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.05, segments=2, affect='EDGES', profile=.5); p.unisci(bm, "acciaio")
for k in range(FREDDE):
    pala(p, "alluminio", .9, 4.30, -1.05, 1.05, .16, 1.4, 2 * math.pi * k / FREDDE); pala(p, "alluminio", 1.0, 2.25, -1.05, .3, .12, 1.4, 2 * math.pi * (k + .5) / FREDDE, (8, 10))
fatto(p, 1.5)

# Corona: la parete piena con il foro in cui gira la girante. Bordo smussato, giri di tornio, bulloni.
for nome, m in (("turbina_corona_calda", "ghisa"), ("turbina_corona_fredda", "alluminio")):
    p = Pezzo(nome); gole = []
    for k in range(9): x = -1.2 + .3 * k; gole += [(CORONA, x - .10), (CORONA, x + .10), (CORONA + .025, x + .12), (CORONA + .025, x + .18)]
    p.tornito([(6.6, -1.5), (CORONA + .35, -1.5), (CORONA + .12, -1.46), (CORONA, -1.33)] + gole[:-2] + [(CORONA, 1.33), (CORONA + .12, 1.46), (CORONA + .35, 1.5), (6.6, 1.5)], m, 128, X, chiuso=True)
    for s in (-1, 1):
        p.tornito([(4.86, s * 1.49), (4.90, s * 1.56), (5.42, s * 1.56), (5.46, s * 1.49)], "acciaio", 128, X)
        for k in range(16):
            g = 2 * math.pi * (k + .5) / 16
            if math.cos(g) < .72: p.bullone(.14, T((s * 1.56, 5.16 * math.sin(g), -5.16 * math.cos(g))) @ giro(90 * s, 'Y'), "scuro" if m == "ghisa" else "acciaio")
    fatto(p)


def tubo(nome, profilo, m, extra=None):
    p = Pezzo(nome); p.tornito(profilo, m, 96, X)
    if extra: extra(p)
    return p


# Collettore: fusione ruvida, con il cordone di saldatura e le pieghe che lo lasciano dilatare.
CALDO = [(TUBO + .5, -2.0), (TUBO, -2.0), (TUBO - .10, -1.94), (TUBO - .12, -1.88), (TUBO - .10, -1.82), (TUBO, -1.76), (TUBO + .02, -.8)]
for k in range(4): CALDO += [(TUBO + .02, -.6 + .42 * k), (TUBO + .20, -.52 + .42 * k), (TUBO + .24, -.42 + .42 * k), (TUBO + .20, -.32 + .42 * k)]
CALDO += [(TUBO + .02, 1.10), (TUBO, 2.0), (TUBO + .5, 2.0)]
def squame(p):
    for k in range(150):  # le squame della saldatura
        g = 2 * math.pi * k / 150; p.tornito([(0, .05), (.09, .035), (.15, 0)], "acciaio", 8, T((-1.88, (TUBO - .11) * math.sin(g), (TUBO - .11) * math.cos(g))) @ giro(-math.degrees(g), 'X') @ giro(180, 'X'))
p = tubo("turbina_tubo", CALDO, "ghisa", squame); fatto(p)
p = tubo("turbina_tubo_foro", [(TUBO + .5, -2.0), (TUBO, -2.0), (TUBO, 2.0), (TUBO + .5, 2.0)], "ghisa"); taglia(p, raggio=1.45, alto=3, dove=T((0, 0, TUBO)))
p.tornito([(1.45, TUBO - .45), (1.75, TUBO - .45), (1.95, TUBO - .3), (2.05, TUBO + .1), (2.05, TUBO + 1.5), (1.45, TUBO + 1.5)], "acciaio", 72, chiuso=True)
for k in range(5): p.tornito([(1.45, TUBO - .3 + .34 * k), (1.36, TUBO - .19 + .34 * k), (1.45, TUBO - .08 + .34 * k)], "acciaio", 72)
fatto(p)

# Sonda: quella che annusa i gas. Avvitata nel soffitto, con la gabbietta in punta.
p = Pezzo("turbina_sonda")
p.tornito([(0, -2.6), (.55, -2.6), (.75, -2.45), (.78, -2.3), (.78, -.7), (1.05, -.55), (1.34, -.5), (1.34, 1.3), (2.3, 1.35), (2.4, 1.45), (2.4, 2.0), (0, 2.0)], "acciaio", 64)
for r in range(3):
    for k in range(10): g = 2 * math.pi * (k + .5 * (r % 2)) / 10; p.tornito([(0, .012), (.11, .012), (.13, 0)], "scuro", 16, T((.775 * math.cos(g), .775 * math.sin(g), -2.0 + .5 * r)) @ giro(math.degrees(g)) @ giro(90, 'Y'))
for k in range(5): p.tornito([(1.34, -.3 + .34 * k), (1.43, -.19 + .34 * k), (1.34, -.08 + .34 * k)], "ottone", 64)
fatto(p)

# Piastra: il pavimento del collettore, che si arroventa. Piu lunga di quattro metri di un soffio: dilatandosi si tocca con la vicina.
p = Pezzo("turbina_piastra"); p.blocco((3.94, 7.5, .5), "ghisa", T((0, 0, -.25)), .07)
for y in (-2.7, -.9, .9, 2.7): p.blocco((3.5, .16, .05), "ghisa", T((0, y, .015)), .02)
for x in (-1.6, 1.6):
    for y in (-3.1, 3.1): p.bullone(.13, T((x, y, 0)), "scuro")
fatto(p)

# Scudo termico: lamiera stampata a bozzi, sollevata su quattro piedini.
p = Pezzo("turbina_scudo"); bm = bmesh.new(); nx, ny = 40, 48; L, W, H = 2.4, 3.0, .62
def quota(x, y):
    a, b = abs(x) - (L / 2 - .22), abs(y) - (W / 2 - .22); c = max(0, a, b) / .22
    bozzo = .035 * max(0, math.cos(x * 15.7) * math.cos(y * 15.7)) if c == 0 else 0
    return H + bozzo - .34 * c * c
V = [[bm.verts.new((x, y, quota(x, y))) for y in (W * (j / ny - .5) for j in range(ny + 1))] for x in (L * (i / nx - .5) for i in range(nx + 1))]
for i in range(nx):
    for j in range(ny): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
r = bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.05); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "alluminio")
for x in (-.85, .85):
    for y in (-1.15, 1.15): p.tornito([(.20, 0), (.20, .05), (.09, .10), (.09, .56), (.16, .60)], "acciaio", 20, T((x, y, 0))); p.bullone(.09, T((x, y, H + .02)), "scuro")
fatto(p, 1.0)

# Fascetta a V: tiene insieme collettore e turbina. Una vite sola, di lato.
p = Pezzo("turbina_fascetta"); p.tornito([(TUBO + .1, -.42), (TUBO - .12, -.42), (TUBO - .30, -.18), (TUBO - .30, .18), (TUBO - .12, .42), (TUBO + .1, .42)], "acciaio", 128, X, chiuso=True)
for k in range(40):
    g = 2 * math.pi * k / 40; p.blocco((.24, .34, .05), "metallo", T((0, (TUBO - .31) * math.sin(g), (TUBO - .31) * math.cos(g))) @ giro(-math.degrees(g), 'X'), .015)
fatto(p)

# La valvola da cui si arriva: il fungo chiuso contro la sua sede.
p = Pezzo("turbina_valvola"); p.tornito([(TUBO + .4, -.6), (TUBO + .4, .3), (TUBO - .2, .35), (TUBO - .55, .1), (TUBO - .62, -.15), (TUBO - .8, -.2), (3.8, .05), (2.2, .35), (1.1, .85), (.62, 1.5), (.50, 2.2), (0, 2.2)], "acciaio", 96, X)
p.tornito([(TUBO - .15, .36), (TUBO - .15, .42), (TUBO + .3, .42)], "ottone", 96, X); fatto(p)

# Centro: il corpo dei cuscinetti, lavorato e unto. L'albero passa sopra la testa.
p = Pezzo("turbina_centro"); PR = [(TUBO + .5, -2.0), (TUBO, -2.0)]
for k in range(3): x = -1.3 + 1.3 * k; PR += [(TUBO, x - .28), (TUBO - .22, x - .22), (TUBO - .22, x + .22), (TUBO, x + .28)]
p.tornito(PR + [(TUBO, 2.0), (TUBO + .5, 2.0)], "alluminio", 96, X)
for g in (62, 118, 242, 298):
    a = math.radians(g); p.tornito([(.17, -2.0), (.17, 2.0)], "rame", 20, T((0, (TUBO - .4) * math.sin(a), (TUBO - .4) * -math.cos(a))) @ X)
fatto(p)
p = Pezzo("turbina_grata"); p.blocco((3.98, 7.4, .4), "acciaio", T((0, 0, -.32)), .04)
for k in range(12): p.blocco((3.9, .16, .14), "scuro", T((0, -3.4 + .62 * k, -.07)), .03)
for k in range(5): p.blocco((.12, 7.3, .12), "scuro", T((-1.7 + .85 * k, 0, -.10)), .03)
fatto(p)
p = Pezzo("turbina_albero"); p.tornito([(.60, -2.0), (.60, -1.2), (.56, -1.15), (.56, -1.0), (.60, -.95), (.60, 1.2), (.56, 1.25), (.56, 1.4), (.60, 1.45), (.60, 2.0)], "acciaio", 72, X)
for k in range(3): g = 2 * math.pi * k / 3; p.tornito([(0, .01), (.10, .01), (.13, 0)], "scuro", 20, T((.2, .60 * math.sin(g), .60 * math.cos(g))) @ giro(-math.degrees(g), 'X'))
fatto(p, 1.5)
p = Pezzo("turbina_cuscinetto"); p.tornito([(.64, -.7), (.64, .7), (.98, .7), (1.04, .64), (1.04, -.64), (.98, -.7)], "ottone", 72, X, chiuso=True)
p.tornito([(1.06, -.95), (1.06, .95), (1.55, .95), (1.65, .85), (1.65, -.85), (1.55, -.95)], "ghisa", 72, X, chiuso=True)
for k in range(8): g = 2 * math.pi * k / 8; p.tornito([(0, .01), (.09, .01), (.12, 0)], "scuro", 16, T((.7, .84 * math.sin(g), .84 * math.cos(g))) @ X)
for s in (-1, 1):
    lungo_x(p, [(s * 1.35, -.9), (s * 1.75, -.6), (s * 2.45, -ASSE + .3), (s * 2.65, -ASSE), (s * 1.75, -ASSE), (s * 1.70, -ASSE + .3)], "ghisa", -.6, .6)
    for x in (-.42, .42): p.bullone(.12, T((x, s * 2.2, -ASSE + .02)), "acciaio")
fatto(p)
# La morchia: olio cotto, a croste, che tappa lo scarico.
p = Pezzo("turbina_morchia")
for k in range(46):
    r = caso.uniform(.12, .34); y, z = caso.uniform(-.74, .74), caso.uniform(-.52, .52)
    grumo(p, "scuro" if k % 4 else "olio", T((caso.uniform(-.10, .16), y, z)) @ giro(caso.uniform(0, 360)) @ giro(caso.uniform(-40, 40), 'X'), r, (.8, 1.25, 1.0), k, .42)
for k in range(9): y = caso.uniform(-.6, .6); p.tornito([(.0, .0), (.035, -.03), (.028, -.16), (.018, -.30), (.030, -.40), (.0, -.43)], "olio", 14, T((-.24 + caso.uniform(-.05, .05), y, caso.uniform(-.2, .35))))     # colature
fatto(p, 1.0)

# Lato freddo: alluminio tornito, brina sul fondo, lastre di ghiaccio, ghiaccioli.
FR = [(TUBO + .5, -2.0), (TUBO, -2.0)]
for k in range(8): x = -1.75 + .5 * k; FR += [(TUBO, x), (TUBO - .06, x + .10), (TUBO - .06, x + .34), (TUBO, x + .44)]
p = tubo("turbina_tubo_freddo", FR + [(TUBO, 2.0), (TUBO + .5, 2.0)], "alluminio")
for k in range(70):
    g = caso.gauss(0, .9); r = caso.uniform(.12, .5); x = caso.uniform(-1.9, 1.9); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1)
    for v in bm.verts: v.co *= 1 + caso.uniform(-.14, .14)
    p.unisci(bm, "brina", T((x, (TUBO + .02) * math.sin(g), (TUBO + .02) * math.cos(g))) @ giro(-math.degrees(g), 'X') @ giro(caso.uniform(0, 360)) @ Matrix.Diagonal((r * 1.5, r, r * .28, 1)))
fatto(p)
p = Pezzo("turbina_lastra"); bm = bmesh.new(); nx, ny = 26, 48
def onda(x, y): return -.02 - .05 * (math.sin(1.7 * x + .6 * y) * math.sin(1.1 * y - .4) + 1) * .5
V = [[bm.verts.new((4 * (i / nx - .5), 7.6 * (j / ny - .5), onda(2 * math.pi * i / nx, 7.6 * (j / ny - .5)))) for j in range(ny + 1)] for i in range(nx + 1)]
for i in range(nx):
    for j in range(ny): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
p.unisci(bm, "ghiaccio")
for k in range(44):
    s = caso.choice((-1, 1)); r = caso.uniform(.12, .42); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1)
    for v in bm.verts: v.co *= 1 + caso.uniform(-.15, .15)
    p.unisci(bm, "brina", T((caso.uniform(-1.9, 1.9), s * caso.uniform(2.7, 3.7), -.03)) @ giro(caso.uniform(0, 360)) @ Matrix.Diagonal((r * 1.4, r, r * .5, 1)))
fatto(p)
for n in range(2):
    p = Pezzo(f"turbina_ghiacciolo_{n}"); bm = bmesh.new(); L = 2.3 + .7 * n; file = []; k0 = 14
    for i in range(27):
        z = i / 26; r = .34 * (1 - z) ** .8 * (1 + .10 * math.sin(21 * z + n)) + .004
        file.append([bm.verts.new((r * (1 + .12 * math.sin(3 * a + 4 * z)) * math.cos(a) + .05 * math.sin(5 * z), r * math.sin(a), -L * z)) for a in (2 * math.pi * j / k0 for j in range(k0))])
    for a, b in zip(file, file[1:]):
        for j in range(k0): bm.faces.new((a[j], a[(j + 1) % k0], b[(j + 1) % k0], b[j]))
    bm.faces.new(file[0]); bm.faces.new(file[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "ghiaccio"); p.tornito([(0, .1), (.5, .06), (.62, -.02), (.40, -.10), (0, -.10)], "brina", 20); fatto(p, 1.0)
# In fondo al freddo: la griglia da cui entra l'aria, mezza gelata.
p = Pezzo("turbina_presa")
for r in (1.2, 2.4, 3.6, 4.8): p.tornito([(r - .07, -.5), (r - .07, .5), (r + .07, .5), (r + .07, -.5)], "alluminio", 96, X, chiuso=True)
for k in range(24):
    g = 2 * math.pi * k / 24; p.blocco((.9, .07, TUBO - 1.1), "alluminio", giro(math.degrees(g), 'X') @ T((0, 0, (TUBO + 1.2) / 2)), .02)
p.tornito([(0, -.6), (.9, -.6), (1.15, -.4), (1.2, .5), (0, .5)], "alluminio", 64, X)
for k in range(60):
    g, d = caso.uniform(0, 6.28), caso.uniform(1.2, 5.4); r = caso.uniform(.1, .3); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=1, radius=1); p.unisci(bm, "brina", T((-.42, d * math.sin(g), d * math.cos(g))) @ Matrix.Diagonal((r * .5, r, r, 1)))
fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x, y=0, z=ASSE, g=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -500
    metti("turbina_valvola", -.3)
    for k in range(7): metti("turbina_tubo_foro" if k == 3 else "turbina_tubo", 2 + 4 * k); metti("turbina_piastra", 2 + 4 * k, z=0)
    for x in (9.2, 17.2, 25.2): metti("turbina_scudo", x, z=0)
    metti("turbina_sonda", 14, z=ASSE + TUBO); metti("turbina_fascetta", 26)
    for x, n in ((30, "calda"), (45, "fredda")): metti("turbina_corona_" + n, x); metti("turbina_girante" if n == "calda" else "turbina_compressore", x)
    for x in (33.5, 37.5, 41.5): metti("turbina_centro", x); metti("turbina_grata", x, z=0); metti("turbina_albero", x)
    for x in (35.2, 39.8): metti("turbina_cuscinetto", x)
    metti("turbina_morchia", 37.5, 3.5, 1.1)
    for k in range(5): metti("turbina_tubo_freddo", 48.5 + 4 * k); metti("turbina_lastra", 48.5 + 4 * k, z=0)
    for k in range(9): metti(f"turbina_ghiacciolo_{k % 2}", 49 + 1.9 * k, 2.4 * math.sin(k * 2.1), ASSE + 4.9)
    metti("turbina_presa", 66.6)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((2, 0, 1.65), (16, 0, 3), 17), ((20, -1.5, 1.65), (30, 0, 3.4), 18), ((32, 2.6, 1.65), (45, 0, 3), 18), ((49, 0, 1.65), (45, 0, 3.8), 17), ((49, 1, 1.65), (62, 0, 3), 18), ((12, 0, 1.6), (14.2, .3, 9), 18))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"turbina_{k}.png"); bpy.ops.render.render(write_still=True)
