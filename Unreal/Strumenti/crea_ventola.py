"""I pezzi della ventola: un pozzo d'aria tra il radiatore e il motore, con la ventola in fondo che soffia verso l'alto.

blender -b --factory-startup -P crea_ventola.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il pozzo ha raggio nove; la griglia, su cui si cammina, sta a quota zero.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

R = 9.0
caso = random.Random(33); pezzi = []; X = giro(90, 'Y')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def tubo(p, punti, r, m, lati=20):
    """Un tubo che segue i punti."""
    P = [Vector(q) for q in punti]; bm = bmesh.new(); file = []; n = Vector((0, 0, 1))
    for i, q in enumerate(P):
        d = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized(); n = (n - d * n.dot(d)); n = n.normalized() if n.length > 1e-3 else d.orthogonal().normalized(); b = d.cross(n)
        file.append([bm.verts.new(q + r * (math.cos(2 * math.pi * k / lati) * n + math.sin(2 * math.pi * k / lati) * b)) for k in range(lati)])
    for a, b in zip(file, file[1:]):
        for k in range(lati): bm.faces.new((a[k], a[(k + 1) % lati], b[(k + 1) % lati], b[k]))
    bm.faces.new(file[0]); bm.faces.new(file[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

# Il convogliatore: plastica nera stampata, con costole e gradini. Alto quattro metri, si impila.
p = Pezzo("vent_parete"); p.tornito([(R, 0), (R, .1), (R - .12, .16), (R - .12, .34), (R, .4), (R, 2.1), (R - .08, 2.16), (R - .08, 2.26), (R, 2.32), (R, 4.0), (R + .5, 4.0), (R + .5, 0)], "scuro", 96, chiuso=True)
for k in range(24):
    g = 360 * k / 24; p.blocco((.34, .14, 4.0), "scuro", giro(g) @ T((R - .1, 0, 2.0)), .03)
    if k % 6 == 0: p.bullone(.16, giro(g + 7.5) @ T((R - .02, 0, 1.2)) @ giro(-90, 'Y'), "acciaio")
fatto(p)
# Il radiatore: tubi piatti e lamelle a zigzag. Una parete dritta, larga undici metri e alta quattro. Guarda verso -Y.
p = Pezzo("vent_radiatore"); p.blocco((11.0, .1, 4.0), "scuro", T((0, .5, 2.0)), .01)
for k in range(8): p.blocco((11.0, .46, .10), "alluminio", T((0, .2, .25 + .5 * k)), .03)
for k in range(8):
    n = 88; z0, z1 = .30 + .5 * k, .70 + .5 * k; bm = bmesh.new(); righe = [[bm.verts.new((-5.5 + 11 * i / n, y, z0 if i % 2 else z1)) for y in (0, .42)] for i in range(n + 1)]
    for a, b in zip(righe, righe[1:]): bm.faces.new((a[0], b[0], b[1], a[1]))
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.018); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "alluminio")
for k in range(5): p.blocco((.25, .1, .35), "pietra", T((caso.uniform(-5, 5), -.02, caso.uniform(.4, 3.6))) @ giro(caso.uniform(-40, 40), 'Y'), .04)  # fango e moscerini
fatto(p)
# La ventola: sette pale a falce unite da un anello, il mozzo con il motorino.
p = Pezzo("vent_pale"); p.tornito([(0, .9), (1.6, .85), (2.1, .6), (2.2, .2), (2.2, -.9), (0, -.9)], "scuro", 72); p.tornito([(8.3, -.5), (8.3, .5), (8.45, .5), (8.45, -.5)], "scuro", 120, chiuso=True)
for k in range(7):
    bm = bmesh.new(); g0 = 2 * math.pi * k / 7; N, M_ = 18, 8; V = []
    for i in range(N + 1):
        t = i / N; r = 2.1 + 6.25 * t; falce = -.55 * t * t + .25 * t; corda = 1.5 + 1.3 * t - .5 * t * t; inc = math.radians(38 - 18 * t)
        riga = []
        for j in range(M_ + 1):
            u = j / M_ - .5; s = u * corda; z = -s * math.sin(inc) + .18 * (1 - 4 * u * u); a = g0 + falce + s * math.cos(inc) / r
            riga.append(bm.verts.new((r * math.cos(a), r * math.sin(a), z)))
        V.append(riga)
    for i in range(N):
        for j in range(M_): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.09); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "scuro")
for k in range(8): g = 360 * k / 8; p.bullone(.12, giro(g) @ T((1.2, 0, .86)), "acciaio")
fatto(p, 3.0)
# La griglia: anelli e raggi di filo d'acciaio.
p = Pezzo("vent_griglia")
for k in range(1, 23): r = .4 * k; p.tornito([(r + .035 * math.cos(a), -.035 + .035 * math.sin(a)) for a in [2 * math.pi * i / 8 for i in range(8)]], "acciaio", 96, chiuso=True)
for k in range(12): p.blocco((R, .12, .10), "acciaio", giro(30 * k) @ T((R / 2, 0, -.12)), .03)
p.tornito([(0, .02), (1.0, .02), (1.05, -.02), (1.05, -.16), (0, -.16)], "acciaio", 64); fatto(p)
# Ripiano: una mensola stampata del convogliatore. La radice sta a +Y, il bordo libero a -Y.
p = Pezzo("vent_ripiano"); p.blocco((4.4, 3.4, .28), "scuro", T((0, 0, -.14)), .08)
for x in (-1.6, 0, 1.6): lungo_x(p, [(1.7, -.2), (1.7, -1.9), (-1.4, -.35), (-1.4, -.2)], "scuro", x - .08, x + .08)
for k in range(9): p.blocco((4.0, .07, .05), "scuro", T((0, -1.4 + .35 * k, .0)), .02)
for x in (-1.9, 1.9): p.bullone(.15, T((x, 1.35, .0)), "acciaio")
fatto(p, 1.5)
# Connettore a due poli, con la linguetta e i fili inguainati.
p = Pezzo("vent_presa"); p.blocco((1.5, .7, 1.1), "scuro", smusso=.08); taglia(p, (1.2, .6, .8), T((0, -.25, 0)))
for x in (-.3, .3): p.blocco((.16, .6, .3), "rame", T((x, -.02, 0)), .02)
for x in (-.3, .3): tubo(p, [(x, .3, 0), (x, .8, 0), (x * 1.4, 1.3, .2), (x * 1.2, 1.8, .9), (x, 2.0, 2.2)], .13, "rosso" if x < 0 else "gomma")
fatto(p, 1.0)
p = Pezzo("vent_spina"); p.blocco((1.14, .8, .74), "bianco", smusso=.05); p.blocco((1.6, .25, 1.2), "bianco", T((0, -.42, 0)), .06); p.blocco((.5, .7, .1), "bianco", T((0, .05, .55)), .03)
for x in (-.3, .3): tubo(p, [(x, -.5, 0), (x, -.9, -.1), (x * 1.3, -1.2, -.7), (x * 1.6, -1.3, -2.0)], .13, "rosso" if x < 0 else "gomma")
fatto(p, 1.0)
# La foglia secca che tappa la bocchetta: due metri e mezzo, accartocciata, con le nervature.
p = Pezzo("vent_foglia"); bm = bmesh.new(); N, M_ = 26, 14; V = []
for i in range(N + 1):
    t = i / N; mezza = 1.15 * math.sin(math.pi * t ** .8) ** .8 * (1 + .16 * math.sin(26 * t)) + .02; V.append([])
    for j in range(M_ + 1): u = 2 * j / M_ - 1; V[i].append(bm.verts.new((mezza * u, 2.8 * t - 1.4, .5 * abs(u) ** 1.5 * mezza + .25 * math.sin(3 * t) + .06 * math.sin(9 * u + 14 * t))))
for i in range(N):
    for j in range(M_): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.025); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "foglia")
tubo(p, [(0, -2.2, -.2), (0, -1.4, .02), (0, 0, .25), (0, 1.2, .10)], .045, "pietra", 10)
for k in range(5):
    for s in (-1, 1): y = -1.0 + .42 * k; tubo(p, [(0, y, .20), (s * .4, y + .3, .24), (s * .8, y + .5, .40)], .022, "pietra", 8)
fatto(p, 1.0)
# Bocchetta con le alette, nella parete: soffia dove la si orienta.
p = Pezzo("vent_bocchetta"); p.blocco((3.0, .5, 2.4), "scuro", smusso=.08); taglia(p, (2.6, 1, 2.0))
for k in range(5): p.blocco((2.6, .55, .07), "alluminio", T((0, 0, -.8 + .4 * k)) @ giro(35, 'X'), .02)
fatto(p)
# La staffa che regge il motorino: lamiera piegata con un dado che si e allentato.
p = Pezzo("vent_staffa"); p.blocco((1.8, .16, 1.4), "metallo", smusso=.05); p.blocco((.3, 1.0, 1.2), "metallo", T((-.8, -.5, 0)), .05); p.blocco((.3, 1.0, 1.2), "metallo", T((.8, -.5, 0)), .05); p.bullone(.26, T((0, -.1, 0)) @ giro(90, 'X'), "acciaio"); fatto(p, 1.0)
# La striscia di carta di Sara: larga tre metri, lunga sedici, pende e ondeggia.
p = Pezzo("vent_striscia"); bm = bmesh.new(); N = 64; V = [[bm.verts.new((x, .35 * math.sin(5 * i / N) * (i / N) ** .7 + .10 * math.sin(17 * i / N), -16.0 * i / N)) for x in (-1.5, -.5, .5, 1.5)] for i in range(N + 1)]
for a, b in zip(V, V[1:]):
    for j in range(3): bm.faces.new((a[j], a[j + 1], b[j + 1], b[j]))
bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.02); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "carta")
for k in range(9): p.blocco((2.4 if k % 3 else 1.6, .03, .10), "scuro", T((0 if k % 3 else -.4, .35 * math.sin(5 * (.35 + .06 * k)) * (.35 + .06 * k) ** .7 + .10 * math.sin(17 * (.35 + .06 * k)) - .02, -16 * (.35 + .06 * k))), .008)  # righe scritte: e uno scontrino
fatto(p)
# Il tubicino della benzina, con la clip, che passa sul bordo del pozzo.
p = Pezzo("vent_tubicino"); tubo(p, [(-4, 0, 0), (-2, 0, .05), (0, 0, 0), (2, 0, -.05), (4, 0, 0)], .85, "metallo", 40)
for x in (-1.5, 1.5): p.tornito([(.86, -.35), (1.05, -.3), (1.05, .3), (.86, .35)], "scuro", 48, T((x, 0, .02)) @ X, chiuso=True); p.blocco((.5, .5, 1.0), "scuro", T((x, 0, -1.2)), .06)
fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, g=0, gx=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g) @ giro(gx, 'X'); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -500
    metti("vent_pale", z=-2.4); metti("vent_griglia")
    for k in range(-1, 9): metti("vent_parete", z=4 * k); metti("vent_radiatore", 0, 7.0, 4 * k)
    for a, z in ((200, 3.5), (320, 8), (250, 13.5), (180, 19), (300, 24)): g = math.radians(a); metti("vent_ripiano", 7.3 * math.cos(g), 7.3 * math.sin(g), z, a - 90)
    metti("vent_presa", -6.5, -2, 1.3, 110); metti("vent_spina", -5.6, -1.7, 1.3, 110); metti("vent_bocchetta", 3, -8.2, 3.2, 200); metti("vent_foglia", 3, -7.6, 3.2, 20, 90); metti("vent_staffa", 5, 6.6, 1.5); metti("vent_striscia", -1, 1, 34); metti("vent_tubicino", 0, -8.4, 31)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((-1, -4, 1.7), (3, 6, 7), 16), ((-3, 2, 1.7), (3, -8, 2.8), 20), ((0, -5, 25), (0, 2, 0), 15), ((-2, -1, 1.7), (-6, -2, 1.3), 22))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"vent_{k}.png"); bpy.ops.render.render(write_still=True)
