"""I pezzi della radio: colonne dell'equalizzatore, il cono dell'altoparlante, la manopola, le onde, il nastro aggrovigliato.

blender -b --factory-startup -P crea_radio.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Basetta, torri, cavi e pareti sono quelli di crea_impianto.py.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(33); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def anello(p, r, filo, m, dove=Matrix.Identity(4), lati=96): p.tornito([(r + filo * math.cos(a), filo * math.sin(a)) for a in [2 * math.pi * i / 12 for i in range(12)]], m, lati, dove, chiuso=True)
def nastro(p, punti, largo, m):
    bm = bmesh.new(); F_ = []
    for i, q in enumerate(punti):
        d = (Vector(punti[min(i + 1, len(punti) - 1)]) - Vector(punti[max(i - 1, 0)])).normalized(); a = 2.2 * math.sin(.31 * i); lato = (d.cross(Vector((0, math.sin(a), math.cos(a)))) or Vector((1, 0, 0))).normalized(); n = lato.cross(d) * .012
        F_.append([bm.verts.new(Vector(q) + lato * s * largo / 2 + n * u) for s, u in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    for u, v in zip(F_, F_[1:]):
        for k in range(4): bm.faces.new((u[k], u[(k + 1) % 4], v[(k + 1) % 4], v[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

# Una colonna dell'equalizzatore: cima di vetro scuro con la cornice accesa, fianchi a tacche luminose. La cima e a quota zero.
p = Pezzo("rad_barra"); p.blocco((3.8, 3.8, .3), "nylon", T((0, 0, -.15)), .08); p.blocco((3.5, 3.5, 9.6), "scuro", T((0, 0, -5.1)), .06)
for s in (-1, 1): p.blocco((3.3, .09, .03), "luce", T((0, s * 1.68, .005)), .008); p.blocco((.09, 3.3, .03), "luce", T((s * 1.68, 0, .005)), .008)
for k in range(9):
    for g in (0, 90, 180, 270): p.blocco((2.9, .06, .34), "luce" if k < 3 else "bianco", giro(g) @ T((0, 1.77, -.75 - .62 * k)), .02)
for x in (-.9, 0, .9):
    for y in (-.9, 0, .9): p.tornito([(.16, .0), (.16, .02), (.22, .02), (.24, 0)], "acciaio", 20, T((x, y, 0)))
fatto(p)
# L'altoparlante: bordo di gomma, cono di carta a coste, cupola. Il cono si muove, il cestello no. Guarda in su, bordo a quota zero.
p = Pezzo("rad_cono"); p.tornito([(3.0, .02), (2.85, .16), (2.7, .18), (2.55, .10), (2.45, -.02)], "gomma", 96)
CONO = [(2.48, -.02), (2.3, -.14), (2.28, -.12), (2.0, -.32), (1.98, -.30), (1.7, -.50), (1.68, -.48), (1.05, -.86)]; p.tornito(CONO + [(r_, z - .06) for r_, z in reversed(CONO)], "carta", 96, chiuso=True); p.tornito([(1.08, -.86), (1.0, -.62), (.7, -.42), (.35, -.33), (0, -.30)], "nylon", 64); anello(p, 1.07, .04, "ottone", T((0, 0, -.84)))
for k in range(2): p.blocco((.9, .05, .05), "rame", giro(200 + 30 * k) @ T((1.5, 0, -.52)) @ giro(33, 'Y'), .01)
fatto(p, 1.0)
p = Pezzo("rad_cestello"); p.tornito([(3.0, 0), (3.0, .14), (3.1, .20), (3.6, .20), (3.7, .10), (3.7, 0), (3.6, -.1), (3.0, -.1)], "acciaio", 96, chiuso=True)
for k in range(8): p.bullone(.13, giro(45 * k + 22) @ T((3.34, 0, .19)))
p.tornito([(3.0, -.1), (1.6, -1.6), (1.6, -2.4), (0, -2.4)], "scuro", 64); fatto(p, 1.0)
# La manopola: zigrinata, con la tacca. Guarda verso -X: chi arriva la vede di fronte.
p = Pezzo("rad_manopola"); n = 72; bm = bmesh.new()
prof = [(0, 3.0), (5.6, 3.0), (6.1, 2.7), (6.2, 2.2), (6.2, .3), (6.5, 0)]; fila = []
for r_, z in prof: fila.append([bm.verts.new((0, 0, z))] if r_ == 0 else [bm.verts.new(((r_ + (.16 if i % 2 and .2 < z < 2.6 else 0)) * math.cos(2 * math.pi * i / (2 * n)), (r_ + (.16 if i % 2 and .2 < z < 2.6 else 0)) * math.sin(2 * math.pi * i / (2 * n)), z)) for i in range(2 * n)])
for a, b in zip(fila, fila[1:]):
    for i in range(2 * n):
        j = (i + 1) % (2 * n); bm.faces.new([a[0], b[i], b[j]] if len(a) == 1 else [a[i], b[i], b[j], a[j]])
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "nylon", giro(-90, 'Y'))
p.blocco((.12, .5, 2.6), "luce", T((-3.03, 0, 4.0)), .04); anello(p, 5.2, .10, "alluminio", T((-3.0, 0, 0)) @ X); fatto(p)
p = Pezzo("rad_scala"); p.blocco((.3, 24, 2.6), "nylon", smusso=.1)
for k in range(47): p.blocco((.06, .07, 1.3 if k % 5 == 0 else .7), "luce", T((-.17, -11.5 + .5 * k, .3 if k % 5 == 0 else 0)), .01)
fatto(p)
p = Pezzo("rad_lancetta"); p.blocco((.14, .22, 3.4), "rosso", smusso=.05); p.blocco((.05, .09, 3.0), "luce", T((-.09, 0, 0)), .01); fatto(p, 1.0)
# L'onda sonora: una cresta bassa che attraversa il pavimento.
p = Pezzo("rad_onda"); lati = 13.6
for s, h, m in ((0, .34, "luce"), (.55, .20, "acqua"), (1.0, .11, "acqua")): p.blocco((.16, lati, h), m, T((s, 0, h / 2)), .05)
fatto(p)
# Il nastro della cassetta, uscito e aggrovigliato intorno a un perno.
p = Pezzo("rad_nastro"); p.tornito([(0, -.2), (.5, -.2), (.5, .5), (.3, .6), (0, .6)], "bianco", 32, Y)
for k in range(6): p.blocco((.12, .3, .16), "bianco", giro(60 * k, 'Y') @ T((.34, -.62, 0)), .02)
for j in range(7):
    f = caso.uniform(0, 6.28); A = [caso.uniform(.35, .95) for _ in range(3)]
    nastro(p, [(A[0] * 1.25 * math.sin(.22 * i + f) + .2 * math.sin(.9 * i), -.42 - .28 * abs(math.sin(.17 * i + f)) , A[1] * math.cos(.27 * i + 1.3 * f) + .15 * math.cos(1.1 * i)) for i in range(64)], .13, "nylon" if j % 3 else "carta")
fatto(p, .8)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for i in range(4):
        for j in range(3): metti("rad_barra", 6 + 4 * i, 4 * j - 4, 0 if (i + j) % 3 else -2.6)
    metti("rad_cono", 25); metti("rad_cestello", 25); metti("rad_manopola", 46, 0, 9); metti("rad_scala", 46, 0, 18); metti("rad_lancetta", 45.7, 3, 18)
    for x in (32, 38): metti("rad_onda", x)
    metti("rad_nastro", 30, 5, 1.2)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((1.5, 0, 1.7), (16, 0, 0), 17), ((20.5, -3, 2.6), (25, 0, 0), 20), ((29, -2, 1.7), (44, 0, 8), 18), ((30, 3, 1.5), (30, 5, 1.2), 26))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"rad_{k}.png"); bpy.ops.render.render(write_still=True)
