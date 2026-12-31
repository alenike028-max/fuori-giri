"""I pezzi della testata: una navata sotto due alberi a camme. Elia cammina sui piattelli delle molle, attorno agli steli.

blender -b --factory-startup -P crea_testata.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. La navata corre lungo X; le misure vanno d'accordo con LogicaTestata.h.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

FILA, ALBERO, BASE, CORSA = 2.3, 7.05, .85, 2.0  # distanza dal centro, altezza dell'albero, raggio della camma, alzata
MEZZA, FONDO, IMPOSTA = 7.0, -9.5, 10.5          # mezza larghezza, pavimento, dove comincia la volta
pezzi = []


def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))


# Piattello: il disco su cui si cammina, lo stelo della valvola che lo attraversa e in cima il bicchierino spinto dalla camma.
p = Pezzo("testata_piattello")
p.tornito([(.42, -.02), (.50, .0), (1.30, .0), (1.36, -.03), (1.40, -.03), (1.47, -.02), (1.50, -.06), (1.50, -.24), (1.44, -.30), (1.20, -.32), (1.12, -.62), (.70, -.72), (.42, -.72)], "acciaio", 96, chiuso=True)
for r in (.62, .80, .98, 1.16): p.tornito([(r, .001), (r + .012, .010), (r + .024, .001)], "acciaio", 96)  # i giri lasciati dal tornio: tengono il piede
for s in (0, 180): arco(p, .235, .41, -.10, .16, s + 4, s + 176, "ottone", 24, .02)                          # i due semiconi che bloccano lo stelo
p.tornito([(.225, -8.6), (.225, .40), (.19, .44), (.19, .56), (.225, .60), (.225, 5.0)], "metallo", 40)
p.tornito([(0, 5.95), (.95, 5.95), (1.0, 6.0), (1.04, 6.0), (1.10, 5.92), (1.10, 4.72), (1.06, 4.66), (.92, 4.66), (.92, 5.60), (.30, 5.62), (.26, 5.0), (0, 5.0)], "metallo", 72)
p.tornito([(0, 6.20), (.74, 6.20), (.80, 6.16), (.80, 5.96), (0, 5.96)], "acciaio", 64)
fatto(p, 1.5)

# Molle: alte un metro, il gioco le allunga e le schiaccia. Fuori quella grossa, dentro la piccola avvolta al contrario.
for nome, raggio, filo, giri, verso, m in (("testata_molla", 1.18, .135, 6.5, 1, "scuro"), ("testata_mollina", .78, .085, 9, -1, "metallo")):
    p = Pezzo(nome); bm = bmesh.new(); n, k = int(giri * 40), 14; file = []
    for i in range(n + 1):
        g = verso * 2 * math.pi * giri * i / n; z = i / n; piatta = min(1, min(i, n - i) / 34)
        file.append([bm.verts.new(((raggio + filo * math.cos(2 * math.pi * j / k)) * math.cos(g), (raggio + filo * math.cos(2 * math.pi * j / k)) * math.sin(g), z + filo * (.25 + .0 * piatta) * math.sin(2 * math.pi * j / k))) for j in range(k)])
    for a, b in zip(file, file[1:]):
        for j in range(k): bm.faces.new((a[j], a[(j + 1) % k], b[(j + 1) % k], b[j]))
    bm.faces.new(file[0]); bm.faces.new(file[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m); fatto(p, 1.0)

# Camma: lo stesso profilo di Altezza() in LogicaTestata.h, con la punta verso il basso ad angolo zero.
def alzata(g): c = math.cos(g); return CORSA * c * c * (3 - 2 * c) if c > 0 else 0
p = Pezzo("testata_camma"); prof = [((BASE + alzata(g)) * math.sin(g), -(BASE + alzata(g)) * math.cos(g)) for g in (2 * math.pi * i / 144 for i in range(144))]
bm = bmesh.new(); file = []
for x, s in ((-.62, .05), (-.57, 0), (.57, 0), (.62, .05)): file.append([bm.verts.new((x, y * (1 - s / math.hypot(y, z)), z * (1 - s / math.hypot(y, z)))) for y, z in prof])
for a, b in zip(file, file[1:]):
    for i in range(144): j = (i + 1) % 144; bm.faces.new((a[i], a[j], b[j], b[i]))
bm.faces.new(file[0]); bm.faces.new(file[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "acciaio"); fatto(p, 1.5)

# Albero: quattro metri, con il perno lucido in mezzo e un foro da cui passa l'olio.
p = Pezzo("testata_albero"); ax = giro(90, 'Y')
p.tornito([(.50, -2.0), (.50, -.92), (.56, -.88), (.74, -.86), (.78, -.80), (.78, .80), (.74, .86), (.56, .88), (.50, .92), (.50, 2.0)], "acciaio", 64, ax); fatto(p, 1.5)

# Cavalletto: un ponte da parete a parete e, sopra, due portali che reggono gli alberi. Le viti si serrano a un quarto di giro.
p = Pezzo("testata_cavalletto")
lungo_x(p, [(-MEZZA, -.0), (MEZZA, .0), (MEZZA, -1.5), (4.2, -1.9), (2.6, -3.4), (2.3, FONDO), (-2.3, FONDO), (-2.6, -3.4), (-4.2, -1.9), (-MEZZA, -1.5)], "alluminio", -3.0, 3.0)
for x in (-2.93, 2.93): p.blocco((.22, 2 * MEZZA, .16), "acciaio", T((x, 0, -.02)), .05)
for y in (-4.6, 0, 4.6): p.blocco((5.2, .10, .05), "scuro", T((0, y, .0)), .02)  # le gole dell'olio
for lato in (-1, 1):
    y = FILA * lato
    lungo_x(p, [(y - 1.5, 0), (y - 1.0, .35), (y - .95, 5.2), (y - 1.45, 5.7), (y - 1.45, 7.0), (y + 1.45, 7.0), (y + 1.45, 5.7), (y + .95, 5.2), (y + 1.0, .35), (y + 1.5, 0)], "alluminio", -.75, .75)
    lungo_x(p, [(y - 1.45, 7.04), (y + 1.45, 7.04), (y + 1.45, 7.5)] + [(y + 1.15 * math.cos(math.radians(g)), 7.35 + 1.0 * math.sin(math.radians(g))) for g in range(10, 171, 16)] + [(y - 1.45, 7.5)], "ghisa", -.72, .72)
    for k in (-1, 1):
        p.bullone(.17, T((0, y + 1.28 * k, 7.5)), "acciaio"); p.tornito([(.10, 0), (.10, 1.4)], "acciaio", 20, T((0, y + 1.28 * k, 5.9)))
        for z in (1.6, 3.4): p.blocco((.10, .9, 1.1), "alluminio", T((.76 * k, y, z)), .04)
    taglia(p, raggio=.80, alto=3, dove=T((0, y, ALBERO)) @ giro(90, 'Y'));
    p.tornito([(.785, -.74), (.785, .74), (.85, .74), (.85, -.74)], "ottone", 64, T((0, y, ALBERO)) @ giro(90, 'Y'), chiuso=True)
for y in (-6.3, 6.3):
    for x in (-2.0, 0, 2.0): p.bullone(.19, T((x, y, 0)), "acciaio")
fatto(p)

# Parete: quattro metri, guarda verso il centro (-Y). Fusa grezza, con le costole, le fasce lavorate e lo scolo dell'olio.
p = Pezzo("testata_parete")
lungo_x(p, [(MEZZA, FONDO), (MEZZA, -.5), (MEZZA + .25, -.2), (MEZZA + .25, 9.2), (MEZZA, 9.6), (MEZZA, IMPOSTA), (MEZZA + 1.2, IMPOSTA), (MEZZA + 1.2, FONDO)], "alluminio", -2.0, 2.0)
p.blocco((.55, .75, 12.4), "alluminio", T((-2.0, MEZZA + .1, 3.6)), .14); p.blocco((.95, 1.0, .7), "alluminio", T((-2.0, MEZZA + .05, 9.9)), .12)
p.blocco((4.0, .16, .5), "acciaio", T((0, MEZZA, 10.15)), .03)
for x in (-1.2, .4, 1.4): p.bullone(.15, T((x, MEZZA - .06, 10.15)) @ giro(90, 'X'), "acciaio")
p.tornito([(.55, -.02), (.55, .10), (.66, .16), (.86, .16), (.96, .06), (.96, -.05)], "alluminio", 40, T((.35, MEZZA + .22, 5.4)) @ giro(90, 'X')); p.tornito([(0, 0), (.56, 0)], "gomma", 40, T((.35, MEZZA + .20, 5.4)) @ giro(90, 'X'))
p.tornito([(.13, -5.0), (.13, 3.4)], "rame", 20, T((1.35, MEZZA - .02, 4.6)))
for z in (.6, 3.0, 5.6, 7.4): p.tornito([(.13, -.05), (.18, -.05), (.18, .05), (.13, .05)], "ottone", 20, T((1.35, MEZZA - .02, z))); p.blocco((.34, .10, .06), "ottone", T((1.35, MEZZA + .12, z)), .01)
fatto(p)

# Volta: il coperchio delle punterie visto da dentro, con le nervature come una cattedrale. Una sezione ha il foro del tappo.
def volta(nome, foro):
    p = Pezzo(nome); arcata = [(MEZZA * math.cos(g), IMPOSTA + 4.6 * math.sin(g)) for g in (math.pi * i / 40 for i in range(41))]
    lungo_x(p, arcata + [(y * 1.09, z + .55) for y, z in arcata[::-1]], "alluminio", -2.0, 2.0)
    if foro: taglia(p, raggio=1.9, alto=4, dove=T((.2, 0, IMPOSTA + 4.6)))
    lungo_x(p, [(y * .955, z - .30) for y, z in arcata] + [(y * 1.02, z + .1) for y, z in arcata[::-1]], "alluminio", -2.0, -1.75)
    if foro:
        p.tornito([(1.9, -.55), (2.12, -.55), (2.2, -.45), (2.2, 2.6), (2.05, 2.7), (1.9, 2.6)], "alluminio", 72, T((.2, 0, IMPOSTA + 4.6)), chiuso=True)
        for k in range(5): p.tornito([(1.9, .5 + k * .36), (1.80, .62 + k * .36), (1.9, .74 + k * .36)], "acciaio", 72, T((.2, 0, IMPOSTA + 4.6)))
    fatto(p)
volta("testata_volta", False); volta("testata_foro", True)
p = Pezzo("testata_tappo")
p.tornito([(0, 0), (1.72, 0), (1.78, .06), (1.78, 1.9), (2.6, 1.95), (2.7, 2.05), (2.7, 2.6), (2.5, 2.8), (0, 2.8)], "plastica", 72); p.tornito([(1.78, 1.55), (1.92, 1.60), (1.95, 1.74), (1.92, 1.88), (1.78, 1.93)], "gomma", 72); fatto(p)

# Fondo: tra le molle, i pozzetti e i canali dove l'olio torna giu.
p = Pezzo("testata_fondo"); p.blocco((4.0, 2 * MEZZA + .4, 1.0), "alluminio", T((0, 0, FONDO - .5)), .02)
for lato in (-1, 1):
    y = FILA * lato; p.tornito([(1.45, 0), (1.72, .0), (1.72, .42), (1.60, .52), (1.50, .52), (1.45, .44)], "acciaio", 64, T((0, y, FONDO)), chiuso=True); p.tornito([(.24, .0), (.62, .0), (.56, 1.3), (.42, 1.45), (.24, 1.45)], "ottone", 40, T((0, y, FONDO)))
    p.blocco((4.0, .5, .5), "alluminio", T((0, 5.6 * lato, FONDO + .15)), .16)
fatto(p)

# Mensola: la canalina alta dell'olio, lungo la parete destra. Ci si arriva solo lanciati da una punteria.
p = Pezzo("testata_mensola"); p.blocco((10.0, 2.2, .35), "alluminio", T((0, 0, -.175)), .08); p.blocco((10.0, .12, .22), "acciaio", T((0, -1.08, .02)), .03)
for x in (-4.2, -1.4, 1.4, 4.2): p.blocco((.35, 1.9, 1.1), "alluminio", T((x, .15, -.85)), .12); p.bullone(.13, T((x, .75, 0)), "acciaio")
p.tornito([(.20, -5.0), (.20, 5.0)], "rame", 28, T((0, .82, .75)) @ giro(90, 'Y'))
for x in (-3.4, 0, 3.4): p.tornito([(.20, -.10), (.27, -.10), (.27, .10), (.20, .10)], "ottone", 28, T((x, .82, .75)) @ giro(90, 'Y'))
fatto(p)

# Olio: la colata, alta un metro e larga due, e la pozza sul fondo.
p = Pezzo("testata_colata"); bm = bmesh.new(); file = []
for k in range(41):
    z = k / 40; file.append([bm.verts.new((r * math.cos(g), r * math.sin(g), z)) for g, r in ((2 * math.pi * i / 40, .92 + .06 * math.sin(3 * 2 * math.pi * i / 40 + 5 * z) + .04 * math.sin(7 * 2 * math.pi * i / 40 - 9 * z)) for i in range(40))])
for a, b in zip(file, file[1:]):
    for i in range(40): j = (i + 1) % 40; bm.faces.new((a[i], a[j], b[j], b[i]))
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "olio"); fatto(p)
p = Pezzo("testata_pozza"); p.blocco((4.0, 2 * MEZZA, .06), "olio", T((0, 0, FONDO + .30)), .005); fatto(p)

# Il filtrino dell'olio nella parete, e il fango che lo tappa: chi guarda sta dalla parte di -X.
import random
caso = random.Random(8); Q = giro(-90, 'Y')
p = Pezzo("testata_filtrino"); p.tornito([(.34, 0), (.34, .05), (.38, .07), (.52, .07), (.56, .04), (.56, 0)], "alluminio", 64, Q); p.tornito([(.0, .012), (.34, .012), (.34, 0), (0, 0)], "scuro", 48, Q)
for k in range(-7, 8):
    h = 2 * math.sqrt(max(.001, .335 ** 2 - (k * .045) ** 2)); p.blocco((.012, h, .012), "ottone", Q @ T((k * .045, 0, .030)), .003); p.blocco((h, .012, .012), "ottone", Q @ T((0, k * .045, .034)), .003)
for k in range(8): g = math.pi * (k + .5) / 4; p.bullone(.030, Q @ T((.45 * math.cos(g), .45 * math.sin(g), .07)), "acciaio")
fatto(p, 1.0)
p = Pezzo("testata_fango")
for k in range(58):
    d, g = .50 * caso.random() ** .6, caso.uniform(0, 6.283); r = caso.uniform(.07, .20) * (1.15 - .7 * d)
    grumo(p, ("scuro", "pietra", "scuro", "olio")[k % 4], Q @ T((d * math.cos(g), d * math.sin(g), .02 + caso.uniform(0, .10) * (1 - d))) @ giro(caso.uniform(0, 360)), r, (1.3, 1, .8), k, .45)
for k in range(11): y, l = caso.uniform(-.42, .42), caso.uniform(.25, .7); p.tornito([(0, 0), (.030, -.03), (.022, -.3 * l), (.013, -.75 * l), (.026, -.93 * l), (0, -l)], "olio" if k % 3 else "scuro", 14, T((-.07, y, caso.uniform(-.35, .05))))     # colature
fatto(p, 1.0)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x, y=0, z=0, giro_=0, scala=(1, 1, 1), gx=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(giro_) @ giro(gx, 'X') @ Matrix.Diagonal((*scala, 1)); return o
    for o in pezzi: o.hide_render = True; o.location.z = -500
    for x in range(-4, 40, 4):
        for g in (0, 180): metti("testata_parete", x, 0, 0, g).hide_render = False
        metti("testata_foro" if x == 20 else "testata_volta", x).hide_render = False; metti("testata_fondo", x).hide_render = False
        for l in (-1, 1): metti("testata_albero", x, FILA * l, ALBERO).hide_render = False
    for x in (0, 23): metti("testata_cavalletto", x).hide_render = False
    for i in range(4):
        for l in (-1, 1):
            g = .9 * i + (1.6 if l > 0 else 0); h = -alzata(-g); x = 5.5 + 4 * i
            metti("testata_piattello", x, FILA * l, h).hide_render = False; metti("testata_camma", x, FILA * l, ALBERO, 0, (1, 1, 1), math.degrees(-g)).hide_render = False
            for m in ("testata_molla", "testata_mollina"): metti(m, x, FILA * l, FONDO + .5, 0, (1, 1, h - .35 - FONDO - .5)).hide_render = False
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((-2.2, 0, 1.65), (12, 0, 1.6), 18), ((3, 6.2, 7), (14, -2, -2), 20), ((5.5, .4, 1.6), (9.5, -2.0, 1.0), 20), ((14, 0, -7.5), (20, 1, 4), 18))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"testata_{k}.png"); bpy.ops.render.render(write_still=True)
