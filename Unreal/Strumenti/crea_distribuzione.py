"""I pezzi della distribuzione: mensole, carrelli su rotaia, pulegge dentate, cinghia, parete del carter, guida, tenditore.

blender -b --factory-startup -P crea_distribuzione.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Mensole e carrelli hanno il piano a quota zero.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(1815); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def rombi(p, lx, ly, m="alluminio"):
    for i in range(int(lx / .42)):
        for j in range(int(ly / .42)): p.blocco((.22, .05, .025), m, T((-lx / 2 + .21 + .42 * i, -ly / 2 + .21 + .42 * j, .005)) @ giro(45 if (i + j) % 2 else -45), .01)
def ruota_dentata(p, r, denti, largo, m, dove):
    p.tornito([(r * .30, -largo / 2), (r * .42, -largo / 2), (r * .46, -largo * .3), (r * .80, -largo * .3), (r * .84, -largo / 2), (r, -largo / 2), (r, largo / 2), (r * .84, largo / 2), (r * .80, largo * .3), (r * .46, largo * .3), (r * .42, largo / 2), (r * .30, largo / 2)], m, 96, dove, chiuso=True)
    for k in range(denti): p.blocco((r * .10, 2 * math.pi * r / denti * .5, largo * .98), m, dove @ giro(360 * k / denti) @ T((r * 1.03, 0, 0)), .04)
    for k in range(6): p.tornito([(r * .09, -largo * .31), (r * .12, -largo * .31), (r * .12, largo * .31), (r * .09, largo * .31)], "scuro", 32, dove @ giro(60 * k) @ T((r * .63, 0, 0)), chiuso=True)
p = Pezzo("distr_mensola"); p.blocco((3.0, 3.0, .30), "ghisa", T((0, 0, -.16)), .08); p.blocco((2.8, 2.8, .04), "alluminio", T((0, 0, -.02)), .01); rombi(p, 2.6, 2.6)
for s in (-1, 1): p.blocco((.22, 2.8, .7), "ghisa", T((s * 1.1, 0, -.6)), .07)
for x in (-1.25, 1.25): [p.bullone(.10, T((x, y, .0)), "ottone") for y in (-1.25, 1.25)]
fatto(p)
# Il carrello scorre sulla rotaia: bordo rosso, ruote vere, un contrappeso sotto.
p = Pezzo("distr_carrello"); p.blocco((3.0, 3.0, .22), "acciaio", T((0, 0, -.12)), .06); rombi(p, 2.4, 2.4, "acciaio")
for s in (-1, 1): p.blocco((3.1, .22, .30), "rosso", T((0, s * 1.46, -.10)), .06); p.blocco((.22, 3.1, .30), "rosso", T((s * 1.46, 0, -.10)), .06)
for x in (-.9, .9): [p.tornito([(0, -.12), (.30, -.12), (.36, -.16), (.36, .16), (.30, .12), (0, .12)], "ottone", 32, T((x, y, -.50)) @ X) for y in (-1, 1)]
p.blocco((1.3, 1.3, .9), "ghisa", T((0, 0, -1.25)), .14); fatto(p)
p = Pezzo("distr_rotaia"); [p.blocco((.30, 16, .12), "metallo", T((x, 0, -.92)), .03) for x in (-.9, .9)]; [p.blocco((.12, 16, .30), "acciaio", T((x, 0, -1.12)), .03) for x in (-.9, .9)]; [p.blocco((2.6, .24, .16), "ghisa", T((0, -7.5 + 2.5 * k, -1.32)), .05) for k in range(7)]; [p.blocco((2.4, .4, .7), "gomma", T((0, s * 7.8, -.7)), .1) for s in (-1, 1)]; fatto(p)
p = Pezzo("distr_puleggia"); ruota_dentata(p, 5.0, 40, 1.6, "acciaio", X); p.tornito([(0, 1.1), (.9, 1.1), (1.2, .9), (1.6, .8), (1.6, -.8), (0, -.8)], "metallo", 48, X); p.tornito([(.75, 1.1), (.75, 1.6), (.65, 1.7), (0, 1.7)], "ottone", 6, X); p.blocco((.03, .5, .12), "bianco", X @ T((3.9, 0, .52)), .01); fatto(p)
p = Pezzo("distr_ruota"); ruota_dentata(p, 2.4, 22, 1.2, "ghisa", X); p.tornito([(0, .8), (.8, .8), (.9, .6), (.9, -.6), (0, -.6)], "acciaio", 40, X); fatto(p)
# La cinghia, quattro metri in altezza: dorso liscio con la tela, denti davanti; il dente grande e il gradino che porta su.
p = Pezzo("distr_cinghia"); p.blocco((.24, 3.6, 4.02), "gomma", smusso=.02); [p.blocco((.22, 3.6, .22), "gomma", T((-.20, 0, -1.8 + .4 * k)), .07) for k in range(10)]; [p.blocco((.03, .05, 4.02), "tela", T((-.125, -1.6 + .4 * k, 0)), .005) for k in range(9)]; p.blocco((.02, .5, 1.6), "foglio", T((.125, .7, .4)), .004); fatto(p)
p = Pezzo("distr_gradino"); p.blocco((2.4, 3.4, .34), "gomma", T((-1.2, 0, -.18)), .10); rombi(p, 2.0, 3.0, "gomma"); p.blocco((2.5, .16, .40), "rosso", T((-1.2, 1.66, -.17)), .05); p.blocco((2.5, .16, .40), "rosso", T((-1.2, -1.66, -.17)), .05); [p.blocco((1.6, .3, .9), "acciaio", T((-.8, s * 1.2, -.7)), .08) for s in (-1, 1)]; fatto(p)
p = Pezzo("distr_parete"); p.blocco((8.02, .3, 8.02), "alluminio", T((0, -.15, 4)), .04); [p.blocco((.24, .40, 8.0), "alluminio", T((-3 + 2 * k, .12, 4)), .09) for k in range(4)]; [p.blocco((8.0, .30, .22), "alluminio", T((0, .1, .9 + 2.6 * k)), .08) for k in range(3)]; p.tornito([(.9, 0), (.9, .16), (.62, .20), (.62, .05)], "ghisa", 40, T((-2, .02, 4.8)) @ giro(-90, 'X')); p.tornito([(0, .06), (.62, .06)], "nylon", 40, T((-2, .02, 4.8)) @ giro(-90, 'X')); [p.bullone(.10, T((x, .05, z)) @ giro(-90, 'X'), "acciaio") for x in (-3.7, 3.7) for z in (.4, 4, 7.6)]; fatto(p)
# Da riparare: la guida allentata, il lembo sfilacciato, il tenditore con la molla.
p = Pezzo("distr_guida"); p.blocco((.5, .6, 1.9), "ghisa", T((0, 0, .95)), .12); p.tornito([(0, .22), (.24, .22), (.24, .08), (.34, .08), (.36, 0)], "ottone", 6, T((-.25, 0, 1.24)) @ giro(-90, 'Y')); p.tornito([(.10, .22), (.10, .42), (.06, .45), (0, .45)], "acciaio", 20, T((-.25, 0, 1.24)) @ giro(-90, 'Y')); p.blocco((.9, .9, .14), "acciaio", T((0, 0, .07)), .04); fatto(p, 1)
p = Pezzo("distr_lembo"); [p.blocco((.10, .5, .46), "gomma", T((.12 * math.sin(1.3 * k), 0, .24 + .42 * k)) @ giro(18 * math.cos(1.3 * k), 'Y'), .03) for k in range(4)]; [p.blocco((.018, .018, caso.uniform(.3, .8)), "tela", T((caso.uniform(-.1, .1), caso.uniform(-.24, .24), 1.75)) @ giro(caso.uniform(-35, 35), 'X') @ giro(caso.uniform(-35, 35), 'Y'), .004) for k in range(46)]; p.blocco((.6, .7, .16), "ghisa", T((0, 0, .08)), .05); fatto(p, 1)
p = Pezzo("distr_tenditore"); p.blocco((.6, 2.2, 2.3), "ghisa", T((.5, 0, 1.15)), .16); g = T((.2, 0, 1.25)) @ giro(-90, 'Y'); p.tornito([(.95, 0), (.95, .10), (.84, .14), (.84, .34), (.95, .38), (.95, .48), (0, .48)], "acciaio", 64, g); p.tornito([(.30, .48), (.30, .60), (.24, .64), (0, .64)], "ottone", 6, g)
for k in range(60): a = k * .62; p.tornito([(.05, 0), (.05, .17), (0, .17)], "metallo", 8, T((.5 + .22 * math.cos(a), 1.2 + .028 * k, 1.25 + .22 * math.sin(a))) @ giro(-a * 57.3, 'Y'))
p.blocco((.7, .3, 1.0), "ghisa", T((.5, 3.0, 1.0)), .08); fatto(p, 1)
if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 960, 540; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, g=0): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for k in range(7): [metti("distr_parete", 4 + 8 * k, s * 10, z, 0 if s < 0 else 180) for s in (-1, 1) for z in (-8, 0, 8)]
    for x, y, z in ((2, 5.5, 0), (10.5, -5.5, 1.3), (19, 5.5, 2.6), (27.5, -5.5, 3.9), (47, -5.5, 5.2)): metti("distr_mensola", x, y, z)
    for x, y, z in ((6.25, 5.5, 0), (14.75, -5.5, 1.3), (23.25, 5.5, 2.6)): metti("distr_carrello", x, y, z); metti("distr_rotaia", x, 0, z)
    metti("distr_guida", 11.4, -6.6, 1.3); metti("distr_lembo", 28.4, -6.6, 3.9); metti("distr_puleggia", 34, 3, 9); metti("distr_ruota", 34, -5, 10)
    for k in range(7): metti("distr_cinghia", 48.4, 1, 2 + 4 * k)
    for k in range(4): metti("distr_gradino", 48.2, 1, 5.2 + 6 * k)
    metti("distr_tenditore", 12, -4.8, 1.3)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((.6, 5.5, 1.8), (20, -1, 4), 18), ((9.2, -5.8, 3.2), (14, -5.4, 2.4), 22), ((28, -4, 6), (48, 1, 9), 20), ((20, 3, 5), (34, 1, 9.5), 22))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"distr_{k}.png"); bpy.ops.render.render(write_still=True)
