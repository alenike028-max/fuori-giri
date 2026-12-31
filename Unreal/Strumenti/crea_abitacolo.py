"""I pezzi dell'abitacolo: il cruscotto grande come una piazza, il volante, le bocchette, l'autoradio, il parabrezza appannato.

blender -b --factory-startup -P crea_abitacolo.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il piano del cruscotto sta a quota zero; +Y e verso il parabrezza, -Y verso i sedili.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(1412); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def tubo(p, punti, r, m, lati=16):
    bm = bmesh.new(); giri = []; a = None
    for i, q in enumerate(punti):
        d = (Vector(punti[min(i + 1, len(punti) - 1)]) - Vector(punti[max(i - 1, 0)])).normalized(); a = (d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))) if a is None else a - d * a.dot(d)).normalized(); b = d.cross(a)
        giri.append([bm.verts.new(Vector(q) + (a * math.cos(2 * math.pi * k / lati) + b * math.sin(2 * math.pi * k / lati)) * r) for k in range(lati)])
    for u, v in zip(giri, giri[1:]):
        for k in range(lati): bm.faces.new((u[k], u[(k + 1) % lati], v[(k + 1) % lati], v[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

# Il piano morbido, con la cucitura e la polvere; scende verso i sedili.
for n in (0, 1):
    p = Pezzo(f"abit_piano_{n}"); lungo_x(p, [(9.0, -.3), (8.6, 0), (-6.4, 0), (-7.4, -.25), (-8.1, -.9), (-8.4, -2.2), (-8.2, -9.0), (-7.0, -9.0), (-7.0, -1.2), (9.0, -1.2)], "pelle_grande", -4.0, 4.0)
    for k in range(20): p.blocco((.26, .05, .05), "tela", T((-3.8 + .4 * k, -6.0, .015)) @ giro(12), .02)
    p.blocco((8.0, .05, .03), "nylon", T((0, -6.12, .0)), .01)
    for k in range(60): r = caso.uniform(.01, .035); p.blocco((r * 2, r, r), "bianco", T((caso.uniform(-3.9, 3.9), caso.uniform(-5.5, 8), .005)) @ giro(caso.uniform(0, 180)), .004)
    fatto(p)
# La griglia dello sbrinatore, ai piedi del vetro.
p = Pezzo("abit_sbrina"); p.blocco((8.0, 1.5, .1), "plastica", T((0, 0, .03)), .03); [p.blocco((.12, 1.2, .16), "nylon", T((-3.8 + .4 * k, 0, .07)) @ giro(18, 'Y'), .03) for k in range(20)]; fatto(p)
# Il parabrezza: vetro inclinato con il velo di condensa e le gocce che colano. Si vede dal lato dei sedili.
p = Pezzo("abit_vetro"); inc = giro(-58, 'X')
p.blocco((8.0, .12, 24), "condensa", inc @ T((0, 0, 12)), .02)
for k in range(230):  # gocce vere: quasi tutte minuscole, le piu pesanti allungate
    r = .012 + .055 * caso.random() ** 3; p.tornito([(0, -.02), (r, -.02), (r * .92, r * .35), (r * .6, r * .62), (0, r * .74)], "goccia", 12, inc @ T((caso.uniform(-3.9, 3.9), -.06, caso.uniform(.3, 13))) @ giro(90, 'X') @ Matrix.Diagonal((1, 1 + 14 * r, 1, 1)))
fatto(p)
# Le lettere scritte col dito: il vetro pulito, piu scuro. Alte quasi tre metri.
def lettera(nome, tratti):
    p = Pezzo(nome)
    for (x0, z0), (x1, z1) in tratti:
        d = Vector((x1 - x0, 0, z1 - z0)); p.blocco((d.length + .34, .05, .36), "nylon", T(((x0 + x1) / 2, 0, (z0 + z1) / 2)) @ giro(-math.degrees(math.atan2(d.z, d.x)), 'Y'), .02)
    for k in range(4): x, z = caso.choice(tratti)[0]; l = caso.uniform(.3, .9); p.blocco((.07, .04, l), "nylon", T((x + caso.uniform(-.1, .1), 0, z - l / 2)), .015)
    fatto(p, 1)
lettera("abit_l_b", (((-.7, 0), (-.7, 2.8)), ((-.7, 2.8), (.4, 2.6)), ((.4, 2.6), (.45, 1.7)), ((.45, 1.7), (-.7, 1.5)), ((-.7, 1.5), (.6, 1.25)), ((.6, 1.25), (.65, .25)), ((.65, .25), (-.7, 0))))
lettera("abit_l_u", (((-.7, 2.8), (-.65, .5)), ((-.65, .5), (0, 0)), ((0, 0), (.65, .5)), ((.65, .5), (.7, 2.8))))
lettera("abit_l_l", (((-.6, 2.8), (-.55, 0)), ((-.55, 0), (.65, .08))))
lettera("abit_l_o", (((0, 2.8), (-.75, 2.0)), ((-.75, 2.0), (-.7, .6)), ((-.7, .6), (0, 0)), ((0, 0), (.7, .6)), ((.7, .6), (.75, 2.0)), ((.75, 2.0), (0, 2.8))))
lettera("abit_l_n", (((-.7, 0), (-.7, 2.8)), ((-.7, 2.8), (.7, .05)), ((.7, .05), (.7, 2.8))))
lettera("abit_l_e", (((-.6, 0), (-.6, 2.8)), ((-.6, 2.8), (.65, 2.75)), ((-.6, 1.45), (.4, 1.45)), ((-.6, 0), (.7, .05))))
# La palpebra degli strumenti con i quadranti accesi, girati verso chi guida.
p = Pezzo("abit_strumenti"); lungo_x(p, [(3.0, 0), (2.4, 2.4), (.2, 3.4), (-3.0, 3.6), (-3.2, 3.4), (.2, 3.1), (1.0, 2.6), (1.4, 0)], "pelle_grande", -7.5, 7.5)
for s in (-1, 1): p.blocco((.5, 5.2, 3.2), "pelle_grande", T((s * 7.4, 0, 1.5)), .3)
for x, r in ((-3.4, 2.0), (3.4, 2.0), (0, 1.1)):
    g = T((x, .9, 1.35)) @ giro(78, 'X'); p.tornito([(r, 0), (r, .22), (r + .14, .22), (r + .14, 0)], "alluminio", 64, g, chiuso=True); p.tornito([(0, .02), (r, .02)], "nylon", 64, g)
    for k in range(25): p.blocco((.05 if k % 4 else .10, .34 if k % 4 else .5, .04), "luce", g @ giro(-120 + 10 * k) @ T((0, r - .32, .05)), .01)
    p.blocco((.10, r * .85, .06), "rosso", g @ giro(caso.uniform(-60, 40)) @ T((0, r * .35, .10)), .02)
fatto(p)
# Il volante: la corona, cucita, che spunta davanti agli strumenti.
p = Pezzo("abit_volante"); R = 8.6; p.tornito([(R + .72 * math.cos(2 * math.pi * i / 22), .72 * math.sin(2 * math.pi * i / 22)) for i in range(22)], "pelle", 96, giro(90, 'X'), chiuso=True)
for k in range(72): p.blocco((.10, .5, .06), "tela", giro(-5 * k, 'Y') @ T((R - .70, 0, 0)) @ giro(90, 'Y') @ giro(18), .015)
for a in (0, 180, 270): p.blocco((R - 2.4, .5, 1.5), "alluminio" if a != 270 else "gomma", giro(-a, 'Y') @ T(((R + 1.4) / 2, .2, 0)), .2)
p.tornito([(0, .9), (1.9, .8), (2.5, .2), (2.5, -.6), (0, -.6)], "pelle", 64, giro(90, 'X')); fatto(p, 1)
# La bocchetta d'aria: riparo basso, con le alette.
p = Pezzo("abit_bocchetta")
for a, b, c, d in ((6.4, .4, 0, 1.0), (6.4, .4, 0, -1.0)): p.blocco((a, b, 2.3), "plastica", T((c, d, 1.15)), .12)
for s in (-1, 1): p.blocco((.4, 2.4, 2.3), "plastica", T((s * 3.1, 0, 1.15)), .12)
p.blocco((6.2, 2.2, .25), "plastica", T((0, 0, 2.2)), .08); [p.blocco((5.8, .5, .10), "nylon", T((0, -1.05, .45 + .42 * k)) @ giro(24, 'X'), .03) for k in range(4)]; p.tornito([(.0, .30), (.34, .26), (.36, 0)], "alluminio", 32, T((0, -1.3, 1.1)) @ giro(90, 'X')); fatto(p)
# L'autoradio: display, tasti, la manopola a parte.
p = Pezzo("abit_radio"); p.blocco((9.0, 2.4, 2.6), "plastica", T((0, 0, 1.3)), .14); p.blocco((4.6, .06, 1.0), "nylon", T((.9, -1.21, 1.75)), .02)
for k in range(6): p.blocco((.62, .16, .34), "scuro", T((-.95 + .75 * k, -1.24, .62)), .05); p.blocco((.3, .03, .04), "luce", T((-.95 + .75 * k, -1.33, .62)), .008)
p.tornito([(1.25, 0), (1.25, .08), (1.42, .08), (1.45, 0)], "alluminio", 64, T((-3.1, -1.2, 1.3)) @ giro(90, 'X')); fatto(p)
p = Pezzo("abit_barra"); [p.blocco((.21, .03, .085), "luce", T((0, 0, .05 + .1 * k)), .01) for k in range(10)]; fatto(p, 1)  # una colonnina del display: il gioco la allunga a tempo
p = Pezzo("abit_manopola"); prof = [(0, .70)]  # tornita, con i cerchi dell'utensile, il segno e il tasto in mezzo
for q in range(11): r = .30 + .055 * q; prof += [(r, .70), (r + .012, .712), (r + .043, .712)]
p.tornito(prof + [(.93, .75), (.99, .72), (1.02, .64), (1.03, 0)], "acciaio", 72); [p.blocco((.075, .07, .50), "scuro", giro(6 * k) @ T((1.04, 0, .32)), .024) for k in range(60)]
p.tornito([(0, .78), (.20, .77), (.25, .73), (.26, .68)], "scuro", 48); p.tornito([(.085, .782), (.105, .79), (.125, .782)], "luce", 40); p.blocco((.030, .11, .02), "luce", T((0, .11, .782)), .006); p.blocco((.10, .42, .03), "luce", T((0, .70, .745)), .012); p.blocco((.15, .48, .02), "scuro", T((0, .70, .735)), .01); fatto(p, 1)
# Il triangolo delle quattro frecce.
p = Pezzo("abit_frecce"); p.blocco((2.2, 2.2, .4), "scuro", T((0, 0, .05)), .15)
for a in (0, 120, 240): p.blocco((1.25, .14, .06), "rosso_plastica", giro(a) @ T((0, -.36, .27)), .02); p.blocco((.62, .08, .06), "rosso_plastica", giro(a) @ T((0, -.18, .27)), .015)
fatto(p, 1)
# Cose lasciate sul cruscotto: ripari.
p = Pezzo("abit_occhiali")
for s in (-1, 1): tubo(p, [(s * 2.1 + 1.6 * math.copysign(abs(math.cos(a)) ** .7, math.cos(a)), 0, 1.35 + 1.25 * math.copysign(abs(math.sin(a)) ** .8, math.sin(a))) for a in [2 * math.pi * i / 40 for i in range(41)]], .16, "nylon", 12); p.tornito([(0, -.03), (1.42, -.03), (1.42, .03), (0, .03)], "olio", 48, T((s * 2.1, 0, 1.35)) @ giro(90, 'X') @ Matrix.Diagonal((1.05, .82, 1, 1))); tubo(p, [(s * 3.7, 0, 1.9), (s * 3.8, 2.0, 1.8), (s * 3.75, 4.6, 1.5), (s * 3.7, 5.4, .3)], .13, "nylon", 10)
tubo(p, [(-.55, 0, 1.6), (0, -.1, 1.85), (.55, 0, 1.6)], .12, "alluminio", 10); fatto(p, 1)
p = Pezzo("abit_fazzoletti"); p.blocco((4.6, 2.4, 1.7), "azzurro", T((0, 0, .85)), .35); p.blocco((2.6, .5, .05), "bianco", T((0, 0, 1.71)), .02); bm = bmesh.new(); N = 14; G = [[bm.verts.new((-1.3 + 2.6 * i / N, .04 * f + .5 * math.sin(3 * i / N + j) * (j / 8) + .1 * math.sin(i), 1.6 + 1.4 * j / 8 + .25 * math.sin(i * .9) * j / 8)) for i in range(N + 1)] for f in (0, 1) for j in range(9)]
for j in range(8):
    for i in range(N): bm.faces.new((G[j][i], G[j][i + 1], G[j + 1][i + 1], G[j + 1][i])); bm.faces.new((G[j + 10][i], G[j + 10][i + 1], G[j + 9][i + 1], G[j + 9][i]))
p.unisci(bm, "bianco"); fatto(p, 1)
p = Pezzo("abit_disco"); p.blocco((5.2, 5.2, .10), "azzurro", smusso=.03); p.tornito([(0, .08), (1.9, .08), (1.9, .04)], "bianco", 64); [p.blocco((.10, .34, .02), "azzurro", giro(30 * k) @ T((0, 1.6, .09)), .005) for k in range(12)]; p.blocco((.16, 1.2, .03), "rosso", giro(-130) @ T((0, .5, .10)), .008); fatto(p, 1)
p = Pezzo("abit_moneta"); p.tornito([(0, .10), (.95, .10), (1.02, .16), (1.12, .16), (1.14, .13), (1.14, -.13), (1.12, -.16), (1.02, -.16), (.95, -.10), (0, -.10)], "ottone", 72); p.tornito([(0, .105), (.66, .105), (.68, .09)], "alluminio", 64); fatto(p, 1)
# Lo specchietto, con l'alberello profumato appeso.
p = Pezzo("abit_specchio"); p.blocco((11.0, 1.4, 3.4), "plastica", smusso=.6); p.blocco((10.2, .06, 2.8), "alluminio", T((0, -.70, 0)), .02); tubo(p, [(0, .5, .8), (0, 1.6, 2.6), (0, 4.0, 4.0)], .36, "plastica"); tubo(p, [(2.2, -.4, -1.7), (2.25, -.4, -3.4), (2.2, -.4, -5.0)], .03, "tela", 6)
for k in range(4): w = 1.7 - .36 * k; p.blocco((w, .12, .75), "foglia", T((2.2, -.4, -7.6 + .62 * k)), .06)
p.blocco((.4, .12, .8), "foglia", T((2.2, -.4, -8.2)), .04); fatto(p)
# La console in mezzo, con la cuffia della leva.
p = Pezzo("abit_console"); p.blocco((9.0, 9.0, .8), "plastica", T((0, 0, -.4)), .2); p.tornito([(3.4, 0), (3.4, .16), (3.1, .22), (3.0, .10)], "alluminio", 64)
prof = [(3.05, .05), (2.7, .7), (2.85, .95), (2.2, 1.6), (2.35, 1.85), (1.6, 2.5), (1.7, 2.75), (1.0, 3.4), (.45, 3.9), (.35, 4.2)]; p.tornito(prof, "gomma", 40); p.tornito([(.30, 4.0), (.30, 8.4)], "alluminio", 32); p.tornito([(0, 11.2), (.9, 11.0), (1.35, 10.2), (1.2, 9.2), (.6, 8.4), (.3, 8.3)], "gomma", 48); fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for i in range(8): metti(f"abit_piano_{i % 2}", 4 + 8 * i); metti("abit_sbrina", 4 + 8 * i, 7.2); metti("abit_vetro", 4 + 8 * i, 8.6)
    metti("abit_strumenti", 14, -4); metti("abit_volante", 14, -11, -2, giro(-22, 'X')); metti("abit_bocchetta", 26, -2); metti("abit_radio", 33, 2); metti("abit_manopola", 29.9, .8, 1.3, giro(90, 'X')); metti("abit_occhiali", 41, -2); metti("abit_fazzoletti", 47, 2); metti("abit_disco", 22, 4, .1); metti("abit_moneta", 37, -1, .16); metti("abit_frecce", 38, 3); metti("abit_specchio", 32, 4, 13); metti("abit_console", 33, -14, -6)
    for k, l in enumerate("bullone"): metti(f"abit_l_{l}", 48 + 2.1 * k, 8.4 + 1.6 * 1.0, 1.4, giro(-58, 'X'))
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((1.5, 2, 1.8), (20, 1, 2), 18), ((17, 4, 1.8), (36, 0, 3), 18), ((44, -3, 1.8), (55, 9, 3), 18), ((31, -5, 3), (33, -14, -4), 18))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"abit_{k}.png"); bpy.ops.render.render(write_still=True)
