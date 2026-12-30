"""I pezzi della coppa dell'olio: un lago nero sotto l'albero motore, le paratie, il pescante della pompa e chi ci vive.

blender -b --factory-startup -P crea_coppa.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il pelo dell'olio sta a quota zero, il fondo a -2.6.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

FONDO, MEZZA = -2.6, 15.0
caso = random.Random(9); pezzi = []
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def sasso(p, m, dove, r, scala=(1, 1, 1), storto=.15, liscio=2):
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=liscio, radius=1)
    for v in bm.verts: v.co *= 1 + caso.uniform(-storto, storto)
    p.unisci(bm, m, dove @ giro(caso.uniform(0, 360)) @ Matrix.Diagonal((r * scala[0], r * scala[1], r * scala[2], 1)))
def ricciolo(p, dove, r, giri, filo, m="metallo"):
    """Un truciolo: nastro sottile avvolto, tagliente."""
    bm = bmesh.new(); n = int(giri * 18); file = []
    for i in range(n + 1):
        g = 2 * math.pi * giri * i / n; q = r * (1 - .5 * i / n); z = filo * 2.6 * giri * i / n
        file.append([bm.verts.new((q * math.cos(g), q * math.sin(g), z)), bm.verts.new((q * 1.06 * math.cos(g), q * 1.06 * math.sin(g), z + filo * 1.8))])
    for a, b in zip(file, file[1:]): bm.faces.new((a[0], b[0], b[1], a[1]))
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=filo * .14); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m, dove)

# Parete: pressofusione con le alette, segnata dal livello dell'olio. Guarda verso -Y.
p = Pezzo("coppa_parete")
lungo_x(p, [(MEZZA - 1.6, FONDO), (MEZZA - .5, FONDO + .5), (MEZZA - .1, FONDO + 1.7), (MEZZA, 0), (MEZZA + .15, 6.2), (MEZZA - .5, 6.5), (MEZZA - .5, 7.2), (MEZZA + 1.2, 7.2), (MEZZA + 1.2, FONDO)], "alluminio", -2.0, 2.0)
for x in (-1.5, -.5, .5, 1.5): lungo_x(p, [(MEZZA + .1, .4), (MEZZA - .32, .8), (MEZZA - .26, 5.4), (MEZZA + .15, 6.0)], "alluminio", x - .09, x + .09)
lungo_x(p, [(MEZZA + .02, -.25), (MEZZA - .05, -.2), (MEZZA - .03, .18), (MEZZA + .03, .3)], "scuro", -2.0, 2.0)
for x in (-1.0, 1.0): p.bullone(.24, T((x, MEZZA - .52, 6.85)) @ giro(90, 'X'), "acciaio")
fatto(p)
# Testa: la parete corta, dritta, larga quanto un modulo di quattro metri.
p = Pezzo("coppa_testa"); lungo_x(p, [(0, FONDO), (.12, 6.2), (-.5, 6.5), (-.5, 7.2), (1.2, 7.2), (1.2, FONDO)], "alluminio", -2.0, 2.0)
for x in (-1.5, -.5, .5, 1.5): lungo_x(p, [(.1, .4), (-.30, .8), (-.24, 5.4), (.15, 6.0)], "alluminio", x - .09, x + .09)
lungo_x(p, [(.02, -.25), (-.05, -.2), (-.03, .18), (.03, .3)], "scuro", -2.0, 2.0); fatto(p)

# Paratia: lamiera stampata, alta sopra l'olio, con i fori orlati; ferma le onde quando l'auto curva. Lunga quattro metri lungo Y.
p = Pezzo("coppa_paratia"); lungo_x(p, [(-.62, 1.08), (-.62, 1.2), (.62, 1.2), (.62, 1.08), (.16, 1.0), (.16, FONDO), (-.16, FONDO), (-.16, 1.0)], "metallo", -2.0, 2.0, dove=giro(90))
for y in (-1.0, 1.0):
    taglia(p, raggio=.48, alto=2, dove=T((0, y, -.05)) @ giro(90, 'Y')); p.tornito([(.48, -.24), (.56, -.28), (.62, -.2), (.62, .2), (.56, .28), (.48, .24)], "metallo", 40, T((0, y, -.05)) @ giro(90, 'Y'), chiuso=True)
for y in (-1.7, 0, 1.7): p.bullone(.12, T((0, y, 1.2)), "acciaio")
fatto(p, 1.5)
# Costa: la nervatura del fondo, sommersa di una spanna. Ci si cammina bagnandosi i piedi.
p = Pezzo("coppa_costa"); lungo_x(p, [(-1.3, -.45), (1.3, -.45), (1.45, -.6), (1.7, FONDO), (-1.7, FONDO), (-1.45, -.6)], "alluminio", -1.98, 1.98)
for x in (-1.2, 0, 1.2): p.blocco((.10, 2.4, .06), "alluminio", T((x, 0, -.44)), .02)
fatto(p)
# Fondo: visibile solo quando il lago si svuota. Morchia, trucioli, segni di fusione.
for n in range(2):
    p = Pezzo(f"coppa_fondo_{n}"); p.blocco((4.0, 4.0, .6), "alluminio", T((0, 0, FONDO - .3)), .02); p.blocco((4.0, .2, .22), "alluminio", T((0, 1.0, FONDO + .05)), .06)
    for k in range(26): r = caso.uniform(.12, .5); sasso(p, "scuro", T((caso.uniform(-1.8, 1.8), caso.uniform(-1.8, 1.8), FONDO)), r, (1.5, 1.1, .16))
    for k in range(14): ricciolo(p, T((caso.uniform(-1.8, 1.8), caso.uniform(-1.8, 1.8), FONDO + .06)) @ giro(caso.uniform(0, 360)) @ giro(caso.uniform(50, 110), 'X'), caso.uniform(.05, .16), caso.uniform(1, 2.5), .05)
    fatto(p)
# Il foro del tappo, nel fondo: due metri, filettato, con la rondella.
p = Pezzo("coppa_foro"); p.blocco((4.0, 4.0, .6), "alluminio", T((0, 0, FONDO - .3)), .02); taglia(p, raggio=1.5, alto=3, dove=T((0, 0, FONDO)))
p.tornito([(1.5, FONDO + .04), (1.5, FONDO + .10), (2.0, FONDO + .10), (2.1, FONDO)], "rame", 72); p.tornito([(1.5, FONDO + .1), (1.95, FONDO + .1), (1.95, FONDO - 2.4), (1.5, FONDO - 2.4)], "alluminio", 72, chiuso=True)
for k in range(6): p.tornito([(1.5, FONDO - .2 - .34 * k), (1.4, FONDO - .31 - .34 * k), (1.5, FONDO - .42 - .34 * k), (1.6, FONDO - .31 - .34 * k)], "acciaio", 72, chiuso=True)
fatto(p)
# Il tappo, con la calamita in punta coperta di limatura, irta come un riccio.
p = Pezzo("coppa_tappo"); p.tornito([(0, .5), (.55, .5), (.62, .42), (.62, 0), (1.38, -.02), (1.38, -2.2), (2.3, -2.25), (2.3, -2.5), (0, -2.5)], "acciaio", 64)
for k in range(5): p.tornito([(1.38, -.2 - .34 * k), (1.47, -.31 - .34 * k), (1.38, -.42 - .34 * k)], "acciaio", 64)
def spine(p, centro, raggio, quante, lunga, m, sopra=-1.0, largo=.11):
    for k in range(quante):
        z = 1 - 2 * (k + .5) / quante; g = k * 2.399963
        if z < sopra: continue
        d = Vector((math.sqrt(1 - z * z) * math.cos(g), math.sqrt(1 - z * z) * math.sin(g), z)); L = lunga * caso.uniform(.7, 1.15)
        p.tornito([(raggio * largo * 2.0, -raggio * .10), (raggio * largo * 1.1, L * .22), (raggio * largo * .5, L * .55), (0, L)], m, 10, T(centro + d * raggio * .96) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4())
spine(p, Vector((0, 0, .45)), .62, 150, .34, "metallo", -.15, .05); fatto(p, 1.0)

# Il Battito: olio e limatura che stanno su da soli, a punte. Tre forme, dalla quiete alla rabbia: il gioco passa dall'una all'altra.
for n, (L, alto) in enumerate(((.16, .55), (.42, .85), (.80, 1.15))):
    p = Pezzo(f"coppa_battito_{n}"); sasso(p, "acqua", Matrix.Diagonal((1, 1, alto, 1)), 1.0, storto=.02, liscio=4); spine(p, Vector((0, 0, 0)), 1.0, 190, L, "acqua", -.2, .085)
    for k in range(5): g = 2 * math.pi * k / 5 + .4; sasso(p, "acqua", T((1.25 * math.cos(g), 1.25 * math.sin(g), -.15)), .32, (1, 1, .5), .03, 3)
    fatto(p, 1.0)

# Il pescante: la campana della pompa, con la rete intasata, e il tubo che sale.
p = Pezzo("coppa_pescante"); p.tornito([(0, .60), (.9, .60), (1.0, .66), (2.5, .60), (2.62, .52), (2.7, .3), (2.7, -.9), (2.5, -1.1), (2.3, -1.1), (2.3, -.4), (0, -.4)], "metallo", 96)
p.tornito([(.62, .55), (.62, 9.0), (.78, 9.0), (.78, .9), (.95, .62)], "metallo", 64)
for z in (3.0, 6.0): p.tornito([(.76, -.14), (1.0, -.14), (1.0, .14), (.76, .14)], "scuro", 48, T((0, 0, z)), chiuso=True)
for k in range(8): g = 2 * math.pi * k / 8; p.bullone(.13, T((1.5 * math.cos(g), 1.5 * math.sin(g), .62)), "acciaio")
for k in range(3):  # le gambe
    g = 2 * math.pi * k / 3 + .5; p.tornito([(.16, FONDO), (.16, -.8)], "metallo", 20, T((2.2 * math.cos(g), 2.2 * math.sin(g), 0)))
fatto(p, 1.5)
# Le tre bocche intasate: griglia tonda e, a parte, il tappo di limatura che si strappa.
p = Pezzo("coppa_bocca"); p.tornito([(.95, -.25), (.95, .25), (1.15, .3), (1.2, .2), (1.2, -.25)], "acciaio", 64, chiuso=True)
for k in range(-5, 6): h = math.sqrt(max(0, .95 ** 2 - (.17 * k) ** 2)); p.tornito([(.025, -h), (.025, h)], "metallo", 8, T((.17 * k, 0, 0)) @ giro(90, 'X')); p.tornito([(.025, -h), (.025, h)], "metallo", 8, T((0, .17 * k, .03)) @ giro(90, 'Y'))
for k in range(6): g = 2 * math.pi * k / 6; p.bullone(.08, T((1.07 * math.cos(g), 1.07 * math.sin(g), .27)), "scuro")
fatto(p, 1.0)
p = Pezzo("coppa_limatura")
for k in range(150):
    r, g = .85 * math.sqrt(caso.random()), caso.uniform(0, 6.28); ricciolo(p, T((r * math.cos(g), r * math.sin(g), .1 + .35 * (1 - r) * caso.random())) @ giro(caso.uniform(0, 360)) @ giro(caso.uniform(0, 180), 'X'), caso.uniform(.05, .17), caso.uniform(.8, 2.6), .05, caso.choice(("metallo", "acciaio", "metallo", "rame")))
for k in range(18): r, g = .8 * math.sqrt(caso.random()), caso.uniform(0, 6.28); sasso(p, "scuro", T((r * math.cos(g), r * math.sin(g), .08)), caso.uniform(.1, .24), (1, 1, .6))
fatto(p, .5)

# Vite: dimenticata li da qualcuno. Lanciata, fa rumore dove cade.
p = Pezzo("coppa_vite"); p.bullone(.20, T((0, 0, 0)), "acciaio"); p.tornito([(.12, 0), (.12, -.75), (.09, -.82), (0, -.82)], "acciaio", 24)
for k in range(8): p.tornito([(.12, -.12 - .08 * k), (.145, -.15 - .08 * k), (.12, -.18 - .08 * k)], "acciaio", 24)
fatto(p, .5)
# Cerchio sull'olio.
p = Pezzo("coppa_cerchio"); p.tornito([(.90, -.01), (.96, .035), (1.0, .05), (1.04, .035), (1.12, -.01)], "acqua", 96); fatto(p)
# Il pelo dell'olio, a quadri di quattro metri che combaciano.
p = Pezzo("coppa_olio"); bm = bmesh.new(); n = 20
V = [[bm.verts.new((4 * (i / n - .5), 4 * (j / n - .5), .012 * math.sin(2 * math.pi * i / n) * math.cos(2 * math.pi * j / n))) for j in range(n + 1)] for i in range(n + 1)]
for i in range(n):
    for j in range(n): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
p.unisci(bm, "acqua"); fatto(p)

# L'albero motore, sopra la testa: un contrappeso con il suo perno. Gira attorno a X.
p = Pezzo("coppa_manovella"); X = giro(90, 'Y')
p.tornito([(1.5, -4.0), (1.5, -2.9), (1.6, -2.8), (1.6, -2.7), (0, -2.7)], "acciaio", 72, X); p.tornito([(0, 2.7), (1.6, 2.7), (1.6, 2.8), (1.5, 2.9), (1.5, 4.0)], "acciaio", 72, X)
for s in (-1, 1):
    prof = [(3.9 * math.sin(math.radians(g)), 3.9 * math.cos(math.radians(g))) for g in range(-72, 73, 8)] + [(1.9, -.4), (1.5, -2.6), (.9, -3.6), (0, -3.9), (-.9, -3.6), (-1.5, -2.6), (-1.9, -.4)]
    lungo_x(p, prof, "ghisa", s * 2.0 - .7, s * 2.0 + .7)
p.tornito([(1.25, -1.35), (1.25, 1.35)], "acciaio", 72, T((0, 0, -2.3)) @ X); p.tornito([(1.3, -.9), (1.3, .9), (2.1, .9), (2.1, -.9)], "ghisa", 72, T((0, 0, -2.3)) @ X, chiuso=True)
for y in (-1.75, 1.75): p.bullone(.3, T((0, y, -3.4)) @ giro(180, 'X'), "acciaio")
fatto(p, 3.0)
# Il basamento da sotto: cavalletti di banco e, tra loro, il buio dei cilindri.
p = Pezzo("coppa_banco"); p.blocco((1.8, 31, 3.0), "ghisa", T((0, 0, 11.6)), .2); p.blocco((8.0, 9.0, .6), "ghisa", T((4, -11.2, 12.6)), .1); p.blocco((8.0, 9.0, .6), "ghisa", T((4, 11.2, 12.6)), .1)
taglia(p, raggio=1.75, alto=4, dove=T((0, 0, 10.1)) @ X); p.blocco((1.6, 6.4, 1.6), "acciaio", T((0, 0, 8.2)), .25); taglia(p, raggio=1.62, alto=4, dove=T((0, 0, 10.1)) @ X)
for y in (-2.5, 2.5): p.bullone(.42, T((0, y, 7.4)) @ giro(180, 'X'), "acciaio")
fatto(p, 4.0)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x, y=0, z=0, g=0, s=1, gx=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g) @ giro(gx, 'X') @ Matrix.Scale(s, 4); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -500
    for k in range(15):
        x = 2 + 4 * k
        for g in (0, 180): metti("coppa_parete", x, g=g)
        for j in range(8): metti("coppa_olio", x, -14 + 4 * j); metti("coppa_foro" if (k, j) == (5, 3) else f"coppa_fondo_{(k + j) % 2}", x, -14 + 4 * j)
        for y in (-7, 7): metti("coppa_costa", x, y)
    for x in (15, 30, 45):
        for j in range(8): metti("coppa_paratia", x, -14 + 4 * j)
    for j in range(8): metti("coppa_testa", 0, -14 + 4 * j, g=90); metti("coppa_testa", 60, -14 + 4 * j, g=-90)
    for x in range(4, 60, 8): metti("coppa_manovella", x + 4, 0, 10.1, gx=x * 40)
    for x in range(4, 64, 8): metti("coppa_banco", x)
    metti("coppa_pescante", 37.5); metti("coppa_bocca", 37.5, -2.7, 1.6, gx=90); metti("coppa_limatura", 37.5, -2.9, 1.6, gx=90)
    for k in range(3): metti(f"coppa_battito_{k}", 18 + 3.4 * k, 1.5 - k)
    for r in (1.6, 2.6, 3.8): metti("coppa_cerchio", 18, 1.5, .01, s=r)
    metti("coppa_vite", 15, 1, 2.0); metti("coppa_tappo", 11, -3, 2.2)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((2, -5, 2.6), (30, 3, 3), 17), ((13, 4, 2.8), (22, 0, .3), 24), ((31, -6, 2.8), (37.5, -2.7, 2), 22), ((9, -6, 3.2), (11, -3, 2.6), 26))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"coppa_{k}.png"); bpy.ops.render.render(write_still=True)
