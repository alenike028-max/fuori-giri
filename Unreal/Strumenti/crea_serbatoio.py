"""I pezzi del serbatoio: una vasca di lamiera al buio, le paratie, la pompa, il galleggiante, il bocchettone.

blender -b --factory-startup -P crea_serbatoio.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il fondo sta a quota zero, il cielo a tredici, le pareti a undici dal centro.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

MEZZA, ALTO = 11.0, 13.0
caso = random.Random(41); pezzi = []; X = giro(90, 'Y')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def anello(p, r, filo, m, dove=Matrix.Identity(4), lati=48): p.tornito([(r + filo * math.cos(a), filo * math.sin(a)) for a in [2 * math.pi * i / 12 for i in range(12)]], m, lati, dove, chiuso=True)

# Parete di lamiera imbutita: nervature a cuscino e il cordone di saldatura a mezza altezza. Guarda verso -Y.
p = Pezzo("serb_parete"); lungo_x(p, [(MEZZA - 1.4, 0), (MEZZA - .5, .25), (MEZZA - .1, 1.0), (MEZZA, 2.0), (MEZZA, ALTO - 2), (MEZZA - .1, ALTO - 1), (MEZZA - .5, ALTO - .25), (MEZZA - 1.4, ALTO), (MEZZA + .5, ALTO), (MEZZA + .5, 0)], "metallo", -2.0, 2.0)
for x in (-1.0, 1.0): p.blocco((1.3, .3, 3.6), "metallo", T((x, MEZZA, 3.8)), .12); p.blocco((1.3, .3, 3.6), "metallo", T((x, MEZZA, 9.2)), .12)
lungo_x(p, [(MEZZA + .1, 6.2), (MEZZA - .34, 6.35), (MEZZA - .34, 6.65), (MEZZA + .1, 6.8)], "metallo", -2.0, 2.0)
for k in range(26): p.tornito([(0, .05), (.10, .03), (.14, 0)], "scuro", 12, T((-1.92 + .154 * k, MEZZA - .33, 6.5)) @ giro(90, 'X'))
fatto(p)
p = Pezzo("serb_fondo"); p.blocco((4.0, 2 * MEZZA, .5), "metallo", T((0, 0, -.25)), .02)
for y in (-8.0, -4.0, 0, 4.0, 8.0): p.blocco((3.0, 1.2, .16), "metallo", T((0, y, 0)), .07)
for k in range(30): p.blocco((caso.uniform(.1, .4), caso.uniform(.1, .3), .05), "pietra", T((caso.uniform(-1.8, 1.8), caso.uniform(-10, 10), .02)) @ giro(caso.uniform(0, 90)), .02)
fatto(p)
p = Pezzo("serb_volta"); p.blocco((4.0, 2 * MEZZA, .5), "metallo", T((0, 0, ALTO + .25)), .02)
for y in (-8.0, -4.0, 4.0, 8.0): p.blocco((3.0, 1.6, .3), "metallo", T((0, y, ALTO)), .1)
fatto(p)
# Paratia frangiflutti: tre fori tondi orlati, per lasciar passare la benzina piano. Sta di traverso.
p = Pezzo("serb_paratia"); p.blocco((.3, 2 * MEZZA, ALTO), "metallo", T((0, 0, ALTO / 2)), .02)
for y, z, r in ((-6.5, 2.9, 1.7), (0, 2.9, 1.7), (6.5, 2.9, 1.7), (-3.2, 8.5, 1.2), (3.2, 8.5, 1.2)):
    taglia(p, raggio=r, alto=2, dove=T((0, y, z)) @ X); anello(p, r + .12, .24, "metallo", T((0, y, z)) @ X)
for y in (-9.5, -3.3, 3.3, 9.5): p.blocco((.7, .3, 5.0), "metallo", T((0, y, 3.4)), .1)
fatto(p)
# Setto: una lamiera bassa puntata sul fondo, lunga quattro metri.
p = Pezzo("serb_setto"); p.blocco((4.0, .22, 3.6), "metallo", T((0, 0, 1.8)), .05); p.blocco((4.0, .9, .14), "metallo", T((0, .3, .07)), .04); anello(p, .01, .16, "metallo")
for x in (-1.5, -.5, .5, 1.5): p.tornito([(0, .06), (.14, .05), (.2, 0)], "scuro", 16, T((x, .45, .14)))
for x in (-1.2, 0, 1.2): p.blocco((.5, .4, 2.6), "metallo", T((x, 0, 1.8)), .1)
fatto(p)

# La pompa: bicchiere di plastica, il corpo d'acciaio, i tubi, e sotto la calza che filtra.
p = Pezzo("serb_pompa"); p.tornito([(0, .7), (2.7, .7), (2.8, .8), (2.8, 3.0), (2.6, 3.0), (2.6, .95), (0, .95)], "plastica", 80); p.tornito([(1.5, .95), (1.55, 1.1), (1.55, 7.6), (1.4, 7.9), (.6, 8.0), (.6, 8.6), (0, 8.6)], "acciaio", 72)
for g in (40, 160, 280): p.tornito([(.16, 1.0), (.16, ALTO)], "metallo", 20, giro(g) @ T((2.3, 0, 0))); p.blocco((.8, .8, .5), "plastica", giro(g) @ T((2.4, 0, .45)), .08)
p.tornito([(.38, 8.4), (.38, ALTO)], "nylon", 32); p.tornito([(.38, 0), (.5, 0), (.5, .5), (.38, .5)], "acciaio", 32, T((0, 0, 8.7)), chiuso=True)
for z in (2.4, 5.0, 7.2): p.tornito([(1.56, -.1), (1.66, -.1), (1.66, .1), (1.56, .1)], "scuro", 72, T((0, 0, z)), chiuso=True)
fatto(p)
p = Pezzo("serb_calza"); bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=40, v_segments=20, radius=1)
for v in bm.verts: v.co = Vector((v.co.x * 1.9, v.co.y * 1.05, v.co.z * .55 + .05 * math.sin(9 * v.co.x) * math.cos(7 * v.co.y)))
p.unisci(bm, "tela", T((0, 0, .6)))
for k in range(-6, 7): h = math.sqrt(1 - (k / 7) ** 2); anello(p, .01, .001, "tela"); p.blocco((.03, 2.1 * h, 1.12 * h), "tela", T((1.9 * k / 7, 0, .6)), .01)
for k in range(40): bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=1, radius=caso.uniform(.06, .2)); a, b = caso.uniform(0, 6.28), caso.uniform(.2, 1.3); p.unisci(bm, "scuro", T((1.9 * math.cos(a) * math.cos(b), 1.05 * math.sin(a) * math.cos(b), .6 + .55 * math.sin(b))))
fatto(p, 1.0)
# Il galleggiante: spugna nera, abbastanza larga da portare qualcuno, con le graffe di filo.
p = Pezzo("serb_galleggiante"); p.blocco((6.0, 4.0, 1.6), "gomma", T((0, 0, -.8)), .3)
for x in (-1.6, 1.6): p.blocco((.16, 4.2, .12), "acciaio", T((x, 0, .04)), .04); p.blocco((.16, .12, 1.8), "acciaio", T((x, 2.06, -.8)), .04); p.blocco((.16, .12, 1.8), "acciaio", T((x, -2.06, -.8)), .04)
fatto(p, 1.0)
p = Pezzo("serb_perno"); p.blocco((1.8, .8, 2.6), "plastica", smusso=.1); p.bullone(.30, T((0, -.42, .5)) @ giro(90, 'X'), "ottone"); p.blocco((1.2, .1, .8), "bianco", T((0, -.42, -.7)), .02)
for k in range(9): p.blocco((.05, .04, .6), "rame", T((-.48 + .12 * k, -.48, -.7)), .008)
fatto(p, 1.0)
# La flangia nel cielo, da cui escono il tubo e il cavo.
p = Pezzo("serb_flangia"); p.tornito([(0, ALTO - .5), (3.6, ALTO - .5), (3.7, ALTO - .4), (3.7, ALTO + .1), (0, ALTO + .1)], "plastica", 96)
for k in range(8): p.bullone(.2, giro(45 * k) @ T((3.3, 0, ALTO - .5)) @ giro(180, 'X'), "acciaio")
fatto(p)
# Il bocchettone: un modulo di volta con il foro e il collo, filettato.
p = Pezzo("serb_collo"); p.blocco((8.0, 2 * MEZZA, .5), "metallo", T((0, 0, ALTO + .25)), .02); taglia(p, raggio=2.4, alto=3, dove=T((0, 0, ALTO)))
p.tornito([(2.4, ALTO - .7), (2.6, ALTO - .7), (2.7, ALTO - .5), (2.7, ALTO + 6), (2.4, ALTO + 6)], "metallo", 80, chiuso=True)
for k in range(5): p.tornito([(2.41, ALTO + 3 + .5 * k), (2.26, ALTO + 3.2 + .5 * k), (2.41, ALTO + 3.4 + .5 * k)], "metallo", 80, chiuso=True)
fatto(p)
p = Pezzo("serb_tappo"); p.tornito([(0, 0), (2.1, 0), (2.2, .1), (2.2, 2.6), (3.2, 2.7), (3.2, 3.8), (0, 3.8)], "plastica", 80); p.tornito([(2.2, 2.2), (2.38, 2.3), (2.38, 2.5), (2.2, 2.6)], "gomma", 80, chiuso=True); p.blocco((3.6, .6, .3), "plastica", T((0, 0, -.1)), .1); fatto(p)
# La pistola: il becco d'acciaio, tagliato di sbieco, con la molla. La punta sta nell'origine, il resto sale.
p = Pezzo("serb_pistola"); p.tornito([(1.0, 0), (1.18, .05), (1.2, .2), (1.2, 22), (1.0, 22)], "alluminio", 64, chiuso=True); taglia(p, (6, 6, 2.4), T((1.6, 0, -.2)) @ giro(35, 'Y'))
for k in range(26): anello(p, 1.34, .1, "acciaio", T((0, 0, 7 + .42 * k)), 40)
fatto(p)
# La superficie della benzina.
p = Pezzo("serb_pelo"); bm = bmesh.new(); n, k0 = 16, 44
V = [[bm.verts.new((4 * (i / n - .5), 2 * MEZZA * (j / k0 - .5), .015 * math.sin(2 * math.pi * i / n) * math.cos(12 * math.pi * j / k0))) for j in range(k0 + 1)] for i in range(n + 1)]
for i in range(n):
    for j in range(k0): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
p.unisci(bm, "olio"); fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, g=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -500
    for k in range(11):
        x = 2 + 4 * k; metti("serb_fondo", x); metti("serb_parete", x); metti("serb_parete", x, g=180)
        if k not in (4, 5): metti("serb_volta", x)
    metti("serb_collo", 20); metti("serb_tappo", 24, -6, 0); metti("serb_pistola", 20, 0, 6)
    for x in (12, 28): metti("serb_paratia", x)
    for x, y in ((4, -3), (8, 4), (18, -4), (22, 5)): metti("serb_setto", x, y)
    metti("serb_pompa", 36, 3); metti("serb_calza", 33, 1); metti("serb_galleggiante", 34, -5, 2.2); metti("serb_perno", 32, 9.6, 2); metti("serb_flangia", 36, 3)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((1, 0, 1.7), (14, 1, 4), 16), ((13, -5, 1.7), (20, 1, 8), 16), ((29, -8, 3), (36, 2, 4), 17), ((30, 6, 1.7), (33, 1, 1), 22))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"serb_{k}.png"); bpy.ops.render.render(write_still=True)
