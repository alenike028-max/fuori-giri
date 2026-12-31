"""I pezzi del fanale: guscio, parabola in due gusci, lente, lampada con la ghiera, piani, ragnatela, falena, registro; fuori, cartello con i fiori, paracarro e le due ombre.

blender -b --factory-startup -P crea_fanale.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. I piani hanno la faccia di sopra a quota zero e le misure di LogicaFanale.h. Y di Blender e Y del gioco sono opposte.
BOZZA: mai passata in Blender. Quando il capitolo si costruisce, spostarla in Unreal/Strumenti.
"""
import os, random, sys
QUI = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [QUI, os.path.join(QUI, "..", "..")]
from pezzi import *

caso = random.Random(1024); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def rombi(p, lx, ly, m="alluminio"):
    for i in range(int(lx / .42)):
        for j in range(int(ly / .42)): p.blocco((.22, .05, .025), m, T((-lx / 2 + .21 + .42 * i, -ly / 2 + .21 + .42 * j, .005)) @ giro(45 if (i + j) % 2 else -45), .01)
def filo(p, a, b, r, m):
    """Un filo teso tra due punti."""
    a, b = Vector(a), Vector(b); d = b - a
    p.tornito([(r, 0), (r, d.length)], m, 6, T(a) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4())
def sagoma(p, punti, m, spesso, dove=Matrix.Identity(4)): lungo_x(p, punti, m, -spesso / 2, spesso / 2, dove=dove)

# Il guscio: plastica nera con le nervature, aperto davanti. Dietro, il foro del tappo di gomma.
p = Pezzo("fanale_guscio")
for s in (-1, 1):
    p.blocco((28.6, .5, 21.5), "plastica", T((13.0, s * 12.75, 6.4)), .08)
    for k in range(9): p.blocco((.30, .36, 21), "plastica", T((.8 + 3.1 * k, s * 12.42, 6.4)), .08)
    for z in (-1.5, 10.5): p.blocco((28, .30, .34), "plastica", T((13, s * 12.44, z)), .08)
p.blocco((28.6, 25.6, .5), "plastica", T((13, 0, -4.2)), .08); p.blocco((28.6, 25.6, .5), "plastica", T((13, 0, 17.1)), .08); p.blocco((.5, 25.6, 21.5), "plastica", T((-1.3, 0, 6.4)), .08)
for k in range(7): p.blocco((.36, 25, .36), "plastica", T((1.5 + 3.8 * k, 0, 16.7)), .08); p.blocco((.36, 25, .36), "plastica", T((1.5 + 3.8 * k, 0, -3.8)), .08)
for y in (-9.5, -3, 3, 9.5): [p.bullone(.34, T((-1.04, y, z)) @ X, "acciaio") for z in (-1.5, 14)]
fatto(p, 4)
# La parabola: y^2+z^2 = 15.2 (x - 3.8), lucida dentro. In mezzo una fessura alta quasi cinque metri: ci passano la lampada, la lamina ed Elia.
p = Pezzo("fanale_parabola"); bm = bmesh.new(); RAGGI, LATI, ASSE, MEZZA = 14, 40, 6.2, 2.4
for s in (-1, 1):
    righe = []
    for i in range(RAGGI + 1):
        r = MEZZA + .25 + (12.0 - MEZZA - .25) * i / RAGGI; da = math.asin(MEZZA / r)
        righe.append([bm.verts.new((3.8 + r * r / 15.2, r * math.cos(a), ASSE + s * r * math.sin(a))) for a in (da + (math.pi - 2 * da) * j / LATI for j in range(LATI + 1))])
    for A, B in zip(righe, righe[1:]):
        for j in range(LATI): bm.faces.new((A[j], A[j + 1], B[j + 1], B[j]))
bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.12); p.unisci(bm, "metallo")
for s in (-1, 1): p.blocco((9.3, .20, .24), "acciaio", T((8.6, 11.6, ASSE + s * MEZZA)), .05); p.blocco((9.3, .20, .24), "acciaio", T((8.6, -11.6, ASSE + s * MEZZA)), .05)
fatto(p, 4)
# La lente: solo la cornice, le costole verticali che rompono la luce e qualche goccia. Il vetro intero toglierebbe la vista della strada.
p = Pezzo("fanale_lente")
for z, h in ((-1.7, 4.6), (15.0, 4.0)): p.blocco((.7, 25.4, h), "plastica", T((.35, 0, z)), .12)
for s in (-1, 1): p.blocco((.7, .8, 21), "plastica", T((.35, s * 12.3, 6.4)), .12)
p.blocco((.30, 24.6, .30), "gomma", T((-.05, 0, .75)), .10); p.blocco((.30, 24.6, .30), "gomma", T((-.05, 0, 12.85)), .10)
for k in range(9): p.tornito([(.055, .6), (.055, 13)], "ghiaccio", 10, T((.30, -10.8 + 2.7 * k, 0)))
for k in range(60): grumo(p, "goccia", T((.62, caso.uniform(-11.6, 11.6), caso.uniform(1, 12.6))), caso.uniform(.05, .16), (.5, 1, 1.15), k, .10, 2)
fatto(p, 2)

# Dove si cammina.
p = Pezzo("fanale_tappo"); p.blocco((5.0, 4.6, .40), "gomma", T((0, 0, -.20)), .12); rombi(p, 4.4, 4.0, "gomma")
for k in range(3): p.tornito([(2.0 - .18 * k, 0), (2.2 - .18 * k, .10), (2.2 - .18 * k, .24), (2.0 - .18 * k, .30)], "gomma", 48, T((-2.1 + .05 * k, 0, 1.9)) @ giro(-90, 'Y') @ T((0, 0, .30 * k)), chiuso=True)
fatto(p)
p = Pezzo("fanale_connettore"); p.blocco((2.6, 2.2, 1.5), "plastica", T((0, 0, -.75)), .14); p.blocco((1.0, .5, .34), "rosso_plastica", T((-.4, .9, -.35)), .08)
for k in range(3): p.blocco((.16, .34, .9), "ottone", T((1.36, -.6 + .6 * k, -.7)), .04)
for k in range(5): p.tornito([(.11, 0), (.11, 3.4)], ("rosso", "scuro", "blu", "giallo", "scuro")[k], 12, T((-1.2, -.7 + .35 * k, -.8)) @ giro(-112, 'Y'))
fatto(p, 1)
p = Pezzo("fanale_centralina"); p.blocco((2.6, 2.4, 1.0), "alluminio", T((0, 0, -.50)), .10); rombi(p, 2.2, 2.0)
for k in range(8): p.blocco((2.5, .10, .5), "alluminio", T((0, -1.05 + .30 * k, -1.2)), .03)
for x in (-1.1, 1.1): [p.bullone(.09, T((x, y, 0)), "acciaio") for y in (-1, 1)]
fatto(p, 1)
p = Pezzo("fanale_mensola"); p.blocco((3.0, 3.0, .36), "acciaio", T((0, 0, -.18)), .07); rombi(p, 2.5, 2.5, "acciaio")
for s in (-1, 1): p.blocco((.18, 2.7, .6), "ghisa", T((s * 1.1, 0, -.6)), .06); p.blocco((3.04, .10, .12), "giallo", T((0, s * 1.47, -.06)), .03)
fatto(p)
p = Pezzo("fanale_passerella"); p.blocco((8.6, 5.0, .36), "acciaio", T((0, 0, -.18)), .07); rombi(p, 8.0, 4.4, "acciaio")
for k in range(6): p.blocco((.20, 4.8, .5), "ghisa", T((-3.75 + 1.5 * k, 0, -.55)), .06)
for x in (-4.0, 4.0): [p.bullone(.13, T((x, y, 0)), "ottone") for y in (-2.2, 2.2)]
fatto(p)
p = Pezzo("fanale_lamina"); p.blocco((14.4, 5.2, .30), "metallo", T((0, 0, -.15)), .06); rombi(p, 13.8, 4.6, "metallo")
for s in (-1, 1): p.blocco((14.4, .16, .40), "acciaio", T((0, s * 2.54, -.22)), .05)
for k in range(5): p.blocco((.24, 5.0, .6), "acciaio", T((-6 + 3 * k, 0, -.6)), .07)
fatto(p)

# La lampada: il filamento sta nell'origine, la luce esce verso +X. Il vetro si intuisce dal fondo e dalla punta.
p = Pezzo("fanale_lampada")
for k in range(44): a = k * .72; p.tornito([(.030, 0), (.030, .115)], "luce", 8, T((-.55 + .025 * k, .13 * math.cos(a), .13 * math.sin(a))) @ giro(-math.degrees(a), 'X'))
for s in (-1, 1): filo(p, (-2.1, s * .22, -.10), (s * .55, 0, 0), .035, "metallo")
p.tornito([(.60, -2.0), (.60, -1.55), (.57, -1.50)], "ghiaccio", 40, X); p.tornito([(.58, 1.45), (.60, 1.40), (.60, 1.75), (.48, 1.95), (.22, 2.06), (0, 2.08)], "ghiaccio", 40, X)
for k in range(4): filo(p, (-1.5, .58 * math.cos(1.571 * k + .78), .58 * math.sin(1.571 * k + .78)), (1.45, .58 * math.cos(1.571 * k + .78), .58 * math.sin(1.571 * k + .78)), .022, "metallo")
fatto(p, 1)
p = Pezzo("fanale_ghiera"); p.tornito([(0, -1.0), (.95, -1.0), (1.05, -.9), (1.05, -.3), (1.15, -.25), (1.15, .35), (1.05, .40), (.80, .45), (.66, 1.0), (0, 1.0)], "alluminio", 48, X)
for k in range(24): p.blocco((.5, .12, .10), "acciaio", giro(15 * k, 'X') @ T((.05, 0, 1.16)), .03)
p.blocco((.7, .30, .8), "acciaio", T((0, -1.12, .20)), .06); p.bullone(.17, T((0, -1.28, .20)) @ Y, "ottone"); fatto(p, 1)  # il dado guarda verso Elia: Y del gioco positiva
# Il registro: una vite zigrinata grande quanto lui, sulla parete di destra, con la sua madrevite.
p = Pezzo("fanale_registro"); G = giro(-90, 'X')
p.tornito([(0, -.55), (1.25, -.55), (1.35, -.45), (1.35, -.05), (1.25, 0), (0, 0)], "ghisa", 48, G); p.tornito([(0, 0), (.95, 0), (1.02, .06), (1.02, .34), (.95, .40), (.55, .42), (0, .42)], "nylon", 48, G)
for k in range(30): p.blocco((.10, .09, .32), "nylon", G @ giro(12 * k) @ T((1.03, 0, .20)), .02)
p.blocco((1.1, .20, .10), "rosso", G @ T((0, 0, .44)), .03); p.blocco((.20, 1.1, .10), "rosso", G @ T((0, 0, .44)), .03); fatto(p, 1)

# La ragnatela, da parete a parete: raggi lunghi, spirale fitta al centro, qualche goccia. Sta nel piano YZ.
p = Pezzo("fanale_ragnatela"); N = 16; RAG = [(2 * math.pi * k / N + caso.uniform(-.07, .07)) for k in range(N)]
def orlo(a):  # fin dove arriva un raggio prima di toccare il guscio
    c, s = math.cos(a), math.sin(a); return min(12.3 / max(1e-3, abs(c)), (10.4 if s > 0 else 9.9) / max(1e-3, abs(s)))
for a in RAG: filo(p, (0, 0, 0), (0, orlo(a) * math.cos(a), orlo(a) * math.sin(a)), .016, "tela")
for g in range(13):
    r = .35 + .26 * g + .012 * g * g
    for k in range(N): a, b = RAG[k], RAG[(k + 1) % N] + (2 * math.pi if k == N - 1 else 0); q = r * (1 + .02 * ((g * 7 + k) % 3)); filo(p, (0, q * math.cos(a), q * math.sin(a)), (0, q * math.cos(b), q * math.sin(b)), .010, "tela")
for k in range(34): a, r = caso.choice(RAG), caso.uniform(.5, 5); p.tornito([(0, -.035), (.030, -.012), (.032, .012), (0, .035)], "goccia", 10, T((0, r * math.cos(a), r * math.sin(a))))
fatto(p, 1)
# La falena: il corpo guarda +X, l'ala parte dall'origine e si apre di lato; l'altra e la stessa allo specchio.
p = Pezzo("fanale_falena"); p.tornito([(0, -.42), (.05, -.40), (.10, -.24), (.12, -.02), (.10, .10), (.13, .18), (.12, .32), (.07, .40), (0, .43)], "foglia", 24, X)
for s in (-1, 1):
    grumo(p, "scuro", T((.36, s * .075, .03)), .04, seme=s + 2, ruvido=.02, liscio=2); filo(p, (.40, s * .03, .05), (.62, s * .20, .16), .008, "tela")
    for k in range(3): filo(p, (.22 - .14 * k, s * .07, -.05), (.30 - .24 * k, s * .26, -.20), .009, "foglia")
for k in range(40): a = caso.uniform(0, 6.28); filo(p, (.24, .09 * math.cos(a), .09 * math.sin(a)), (.20 + caso.uniform(-.06, .06), .17 * math.cos(a), .17 * math.sin(a)), .006, "tela")
fatto(p, .5)
p = Pezzo("fanale_ala"); PIANO = giro(-90, 'Y')  # il profilo (y, z) si corica: z diventa -x del gioco... e lo spessore va in alto
sagoma(p, [(-.04, -.20), (-.30, -.38), (-.60, -.34), (-.68, -.20), (-.58, .02), (-.40, .10), (-.04, .06)], "foglia", .014, PIANO); sagoma(p, [(-.04, -.04), (-.34, .04), (-.50, .20), (-.40, .36), (-.20, .36), (-.04, .20)], "tela", .012, T((0, 0, -.012)) @ PIANO)
for k, (y, x) in enumerate(((-.34, .20), (-.52, .24), (-.44, .06))): p.tornito([(0, .012), (.045 - .008 * k, .012), (.05 - .008 * k, 0), (0, 0)], "scuro", 16, T((x, y, .004)))
fatto(p, .5)

# Fuori, a grandezza vera (quarantacinque volte). Il palo del cartello passa davanti al fanale: i fiori sono legati a ottanta centimetri veri da terra.
p = Pezzo("fanale_cartello"); p.tornito([(1.35, -2), (1.35, 132), (1.2, 132.6), (0, 132.8)], "acciaio", 40)
for z, s in ((118, 1), (101, -1)): p.blocco((.9, 46, 13), "blu" if s > 0 else "bianco", T((-1.9, s * 6, z)), .3); p.blocco((1.0, 7, 7), "blu" if s > 0 else "bianco", T((-1.9, s * 29.4, z)) @ giro(45, 'X'), .3)
for z in (33.5, 35.0, 36.4): p.tornito([(1.42, z), (1.62, z + .1), (1.62, z + .9), (1.42, z + 1)], "rosso", 40)
for k in range(22):
    u, q = caso.uniform(-1, 1), caso.uniform(0, 1); testa = Vector((-3.0 - 1.6 * q, 4.2 * u, 39.5 + 4.6 * (1 - u * u) * q + caso.uniform(-.8, .8))); filo(p, (-1.7 - .5 * q, .9 * u, 30.5 + caso.uniform(-1.2, 1)), testa, .13, "foglia")
    D = T(testa) @ giro(-90 + caso.uniform(-24, 24), 'Y') @ giro(caso.uniform(-24, 24), 'X'); m = caso.choice(("bianco", "bianco", "giallo", "rosso"))
    for j in range(11): p.blocco((1.05, .44, .07), m, D @ giro(360 / 11 * j) @ T((.85, 0, .05)) @ giro(-14, 'Y'), .03)
    p.tornito([(0, .30), (.28, .24), (.38, .08), (.36, -.04), (0, -.10)], "giallo" if m != "giallo" else "foglia", 20, D)
for s in (-1, 1): p.blocco((.10, .9, 4.6), "rosso", T((-1.75, s * .9, 32.2)) @ giro(s * 16, 'X'), .03)
fatto(p, 4)
p = Pezzo("fanale_paracarro"); p.blocco((3.4, 5.4, 45), "bianco", T((0, 0, 21)), .5); p.blocco((3.5, 5.5, 9), "scuro", T((0, 0, 33)), .5); p.blocco((3.7, 2.6, 6), "rosso", T((0, 0, 33)), .3); fatto(p, 4)
# Le ombre: sagome piatte, nere, nel piano YZ. Un uomo con un braccio alzato, piedi a quota zero; una falena con le ali aperte, centro nell'origine.
p = Pezzo("fanale_ombra"); NERO = "gomma"  # il nero piu opaco che c'e
sagoma(p, [(-.17, .84), (-.20, 1.10), (-.23, 1.40), (-.17, 1.47), (-.06, 1.50), (.06, 1.50), (.17, 1.47), (.23, 1.40), (.20, 1.10), (.17, .84)], NERO, .02)
for s in (-1, 1): sagoma(p, [(s * .01, .86), (s * .17, .86), (s * .19, .45), (s * .20, .06), (s * .27, .02), (s * .27, 0), (s * .11, 0), (s * .10, .06), (s * .08, .45)], NERO, .02)
p.tornito([(0, -.01), (.115, -.01), (.115, .01), (0, .01)], NERO, 40, T((0, 0, 1.655)) @ X); sagoma(p, [(-.05, 1.46), (.05, 1.46), (.05, 1.58), (-.05, 1.58)], NERO, .02)
sagoma(p, [(.18, 1.44), (.24, 1.36), (.40, 1.52), (.52, 1.80), (.46, 1.83), (.34, 1.60)], NERO, .02); sagoma(p, [(-.18, 1.44), (-.24, 1.38), (-.31, 1.12), (-.33, .84), (-.27, .83), (-.23, 1.10)], NERO, .02)
for k in range(4): p.blocco((.02, .024, .12), NERO, T((0, .47 + .022 * k, 1.87)) @ giro(-14 + 8 * k, 'X'), .004)
fatto(p, 1)
p = Pezzo("fanale_ombra_falena"); p.tornito([(0, -.40), (.10, -.24), (.13, .10), (.12, .30), (0, .42)], NERO, 24)
for s in (-1, 1): sagoma(p, [(s * .04, .22), (s * .30, .40), (s * .62, .36), (s * .68, .20), (s * .55, -.04), (s * .40, -.08), (s * .48, -.24), (s * .36, -.38), (s * .18, -.34), (s * .04, -.10)], NERO, .02)
fatto(p, 1)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 960, 540; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, s=(1, 1, 1)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, -y, z)) @ Matrix.Diagonal((*s, 1)); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    metti("fanale_guscio"); metti("fanale_parabola"); metti("fanale_lente", 27); metti("fanale_lampada", 8, 0, 6.2); metti("fanale_ghiera", 5, 0, 6.2); metti("fanale_registro", 19, 11.7, 7.15); metti("fanale_ragnatela", 15.6, 0, 6.2)
    metti("fanale_tappo", 1.5, -8, 2); metti("fanale_connettore", 2, -3.6, 2.8); metti("fanale_centralina", 2, .4, 3.6); metti("fanale_mensola", 2, 4.8, 4.4, (.87, .87, 1)); metti("fanale_passerella", 7.6, 4.1, 5.2); metti("fanale_lamina", 18.4, 0, 5.2)
    for x, y, z, a, b in ((19, 5.6, 5.6, .8, 1), (19, 10.3, 6, 1.07, 1.13), (22.5, -6.2, 5.6, 1, 1.13), (22.5, -10.8, 6, 1.07, 1)): metti("fanale_mensola", x, y, z, (a, b, 1))
    metti("fanale_falena", 13, 2, 8); metti("fanale_ala", 13, 2, 8); metti("fanale_ala", 13, 2, 8, (1, -1, 1)); metti("fanale_cartello", 72, 33, -22.8); metti("fanale_paracarro", 160, 86, -22.8); metti("fanale_ombra", 400, 0, -40, (1, 90, 90))
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 900
    for k, (da, a, mm) in enumerate((((1, 8.6, 3.9), (3, -5, 6), 18), ((9, -5, 7), (20, 0, 6), 18), ((13, 0, 7), (60, -10, 9), 20), ((25, 9, 9), (8, 0, 6), 18))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"fanale_{k}.png"); bpy.ops.render.render(write_still=True)
