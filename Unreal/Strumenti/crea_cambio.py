"""I pezzi del cambio: ingranaggi sdraiati come giostre, i bracci rossi, le forcelle, la leva, la scatola fusa.

blender -b --factory-startup -P crea_cambio.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il piano su cui si cammina sta a quota zero.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(1613); pezzi = []
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def dente(p, r, n, alto, basso, m, inclina=0):
    for k in range(n):
        a = 360 * k / n; largo = 2 * math.pi * r / n * .46
        p.blocco((.42, largo, alto - basso), m, giro(a) @ T((r + .14, 0, (alto + basso) / 2)) @ giro(inclina, 'X'), .05)

# Tre giostre diverse, per numero di denti e lavorazione della faccia.
for n, (denti, fori, corona) in enumerate(((44, 6, "acciaio"), (36, 8, "metallo"), (52, 5, "acciaio"))):
    p = Pezzo(f"cambio_giostra_{n}")
    p.tornito([(.75, -.02), (3.98, -.02), (4.0, -.06), (4.0, -1.1), (.75, -1.1)], corona, 128, chiuso=True)
    p.tornito([(1.02, 0), (1.06, .05), (1.46, .05), (1.50, 0)], "ottone", 96)            # l'anello del sincronizzatore
    p.tornito([(3.52, -.015), (3.54, .025), (3.62, .025), (3.64, -.015)], "metallo", 128)
    dente(p, 4.0, denti, -.03, -1.07, corona, 14)
    dente(p, 1.44, 36, .09, 0, "ottone")
    for k in range(fori):
        g = giro(360 * k / fori + 11); p.tornito([(.34, .004), (.36, .03), (.50, .03), (.52, .0)], "metallo", 40, g @ T((2.5, 0, 0))); p.tornito([(0, .006), (.34, .006)], "nylon", 40, g @ T((2.5, 0, 0)))
    for k in range(26): a = caso.uniform(0, 360); p.blocco((caso.uniform(.3, 1.1), .02, .01), "nylon", giro(a) @ T((caso.uniform(1.8, 3.3), 0, -.012)) @ giro(90), .002)  # segni di lavoro
    for k in range(3): p.blocco((.7, .34, .012), "luce", giro(120 * k) @ T((3.15, 0, .0)) @ giro(90), .004)
    fatto(p)
# L'albero che le fa girare, con le scanalature.
p = Pezzo("cambio_albero"); p.tornito([(.62, -9), (.62, .1), (.66, .16), (.66, 2.2), (.52, 2.35), (.52, 14)], "acciaio", 64)
for k in range(18): p.blocco((.10, .12, 2.0), "acciaio", giro(20 * k) @ T((.68, 0, 1.15)), .03)
p.tornito([(.7, 2.0), (.95, 2.05), (.95, 2.3), (.7, 2.35)], "ottone", 64); fatto(p)
# Il braccio rosso, basso: si salta.
p = Pezzo("cambio_braccio"); p.tornito([(.78, .22), (1.0, .22), (1.0, .60), (.78, .60)], "rosso", 48, chiuso=True)
p.blocco((2.9, .24, .20), "rosso", T((2.42, 0, .41)), .06); p.tornito([(0, .30), (.24, .30), (.24, .52), (0, .52)], "gomma", 32, T((3.9, 0, 0)))
for k in range(5): p.blocco((.22, .25, .21), "bianco", T((1.35 + .52 * k, 0, .41)) @ giro(0), .05)
fatto(p, 1)
# Le isole ferme: la nervatura fusa della scatola, con la lamiera antiscivolo e i bulloni.
p = Pezzo("cambio_isola"); p.blocco((3.2, 4.4, .5), "alluminio", T((0, 0, -.25)), .12); p.blocco((2.9, 4.0, .04), "metallo", T((0, 0, .0)), .015)
for i in range(7):
    for j in range(10): p.blocco((.24, .05, .025), "metallo", T((-1.2 + .4 * i, -1.75 + .39 * j, .025)) @ giro(45 if (i + j) % 2 else -45), .01)
for x in (-1.4, 1.4):
    for y in (-1.95, 1.95): p.tornito([(0, .12), (.13, .12), (.15, .09), (.15, 0)], "acciaio", 6, T((x, y, 0)))
p.blocco((.7, 3.6, 8), "alluminio", T((0, 0, -4.4)), .2); fatto(p)
# La forcella che sposta gli ingranaggi, e il bullone allentato.
p = Pezzo("cambio_forcella"); p.blocco((.7, 1.1, 2.4), "ghisa", T((0, 0, 1.2)), .18); p.tornito([(0, -3.4), (.24, -3.4), (.24, 3.4), (0, 3.4)], "acciaio", 40, T((0, 0, 2.05)) @ giro(90, 'X'))
for s in (-1, 1): p.blocco((.34, .5, 1.5), "ghisa", T((-.1, s * 1.1, 1.0)) @ giro(s * 26, 'X'), .12); p.blocco((.40, .42, .5), "ottone", T((-.1, s * 1.42, .35)), .08)
p.tornito([(0, .34), (.27, .34), (.31, .28), (.31, 0)], "acciaio", 6, T((-.35, 0, 1.22)) @ giro(-90, 'Y')); p.tornito([(.30, .0), (.42, .0), (.42, .05), (.30, .05)], "metallo", 40, T((-.35, 0, 1.22)) @ giro(-90, 'Y')); fatto(p, 1)
# La scheggia di metallo incastrata tra i denti.
p = Pezzo("cambio_scheggia"); bm = bmesh.new(); L = [(0, 0, 0), (.5, .12, .02), (.62, .5, .05), (.38, 1.0, .1), (.44, 1.5, .06), (.16, 1.95, .02), (-.1, 1.3, .08), (-.02, .7, .02), (-.22, .3, .06)]
su = [bm.verts.new((x, z * .35 + .09, y)) for x, y, z in L]; giu = [bm.verts.new((x * .9, z * .35 - .09, y)) for x, y, z in L]; bm.faces.new(su); bm.faces.new(giu[::-1])
for i in range(len(L)): j = (i + 1) % len(L); bm.faces.new((su[j], su[i], giu[i], giu[j]))
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "metallo"); [p.blocco((.02, .20, .5), "scuro", T((.12 + .1 * k, 0, .5 + .3 * k)) @ giro(12, 'Y'), .004) for k in range(3)]; fatto(p, 1)
# Il piede della leva, che entra dal soffitto e pesca la forcella.
p = Pezzo("cambio_leva"); p.tornito([(0, -.55), (.35, -.5), (.55, -.2), (.55, .1), (.36, .45), (.30, .8), (.30, 14)], "acciaio", 48); p.tornito([(.4, 9.0), (1.5, 8.9), (1.6, 9.1), (1.3, 9.8), (.4, 10.0)], "gomma", 48); fatto(p)
# La parete della scatola: fusione ruvida, costole, un cuscinetto, il tappo del livello.
p = Pezzo("cambio_parete"); p.blocco((8, .5, 26), "alluminio", T((0, .25, 4)), .05)
for k in range(5): p.blocco((.28, .5, 26), "alluminio", T((-3.4 + 1.7 * k, -.2, 4)), .10)
for z in (-3.5, 2.6, 9): p.blocco((8, .34, .3), "alluminio", T((0, -.12, z)), .10)
g = T((.2, -.42, 5.6)) @ giro(90, 'X'); p.tornito([(1.0, 0), (1.0, .3), (1.25, .34), (1.7, .34), (1.8, .28), (1.8, 0)], "acciaio", 72, g); p.tornito([(0, .1), (1.0, .1)], "nylon", 48, g)
for k in range(11): a = 2 * math.pi * k / 11; p.tornito([(0, .42), (.10, .40), (.19, .30), (.2, .2)], "metallo", 24, g @ T((1.12 * math.cos(a), 1.12 * math.sin(a), 0)))
p.tornito([(0, .3), (.32, .3), (.36, .24), (.36, 0)], "ottone", 6, T((-2.6, -.4, .7)) @ giro(90, 'X')); fatto(p)
# L'olio in fondo, e il soffitto con il foro della leva a parte.
p = Pezzo("cambio_olio"); p.blocco((8, 26, .3), "olio", smusso=.0); fatto(p)
p = Pezzo("cambio_coperchio"); p.blocco((8, 26, .5), "alluminio", smusso=.05); [p.blocco((.3, 26, .5), "alluminio", T((-3 + 2 * k, 0, -.35)), .1) for k in range(4)]; fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    metti("cambio_isola", 2)
    for k, (x, y) in enumerate(((7.9, 0), (16.7, -2.6), (30.1, 0), (38.9, 2.6))): metti(f"cambio_giostra_{k % 3}", x, y); metti("cambio_albero", x, y); metti("cambio_braccio", x, y, 0, giro(70 * k + 40))
    metti("cambio_isola", 23.4, -2.6); metti("cambio_forcella", 24.2, -2.6); metti("cambio_leva", 24.2, -2.6, 3.2); metti("cambio_scheggia", 21.5, -.8)
    for k in range(6): metti("cambio_parete", 4 + 8 * k, 11); metti("cambio_parete", 4 + 8 * k, -11, 0, giro(180)); metti("cambio_olio", 4 + 8 * k, 0, -6)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((.8, 0, 1.8), (12, -1, .6), 18), ((20, -1, 1.8), (24.2, -2.6, 1.4), 20), ((12, 8, 9), (24, -1, 0), 20))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"cambio_{k}.png"); bpy.ops.render.render(write_still=True)
