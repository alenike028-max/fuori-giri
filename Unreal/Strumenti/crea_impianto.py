"""I pezzi dell'impianto elettrico: una basetta come una citta di notte, piste come strade, rele come ponti levatoi.

blender -b --factory-startup -P crea_impianto.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. La basetta sta a quota zero ed e larga trentasei metri: si cammina nei sedici al centro, ai lati c'e la citta.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(97); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def anello(p, r, filo, m, dove=Matrix.Identity(4), lati=48): p.tornito([(r + filo * math.cos(a), filo * math.sin(a)) for a in [2 * math.pi * i / 12 for i in range(12)]], m, lati, dove, chiuso=True)
def sfera(p, r, m, dove, piatta=1.0): bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=12, radius=r); [setattr(v, 'co', Vector((v.co.x, v.co.y, v.co.z * piatta))) for v in bm.verts]; p.unisci(bm, m, dove)
def cavo(p, punti, r, m, lati=14):
    """Un tubo che segue una fila di punti."""
    bm = bmesh.new(); giri = []
    for i, q in enumerate(punti):
        d = (Vector(punti[min(i + 1, len(punti) - 1)]) - Vector(punti[max(i - 1, 0)])).normalized(); a = d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))).normalized(); b = d.cross(a)
        giri.append([bm.verts.new(Vector(q) + (a * math.cos(2 * math.pi * k / lati) + b * math.sin(2 * math.pi * k / lati)) * r) for k in range(lati)])
    for u, v in zip(giri, giri[1:]):
        for k in range(lati): bm.faces.new((u[k], u[(k + 1) % lati], v[(k + 1) % lati], v[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

# La basetta: strati di vetronite, vernice nera, piste sottili, piazzole di stagno. Due versioni, per non ripetersi.
for n in (0, 1):
    p = Pezzo(f"imp_basetta_{n}"); p.blocco((4.0, 36, .34), "plastica", T((0, 0, -.17)), .02)
    for z, m in ((-.42, "carta"), (-.52, "rame"), (-.70, "carta"), (-.88, "rame"), (-1.06, "carta")): p.blocco((3.98, 36, .10 if m == "rame" else .2), m, T((0, 0, z)), .01)
    for k in range(9):
        y = -17 + 4.1 * k + caso.uniform(-1, 1)
        if abs(y) < 1.4: continue
        p.blocco((4.0, .16, .05), "rame", T((0, y, .012)), .02); x = caso.uniform(-1.2, 1.2); l = caso.uniform(.8, 2.4)
        p.blocco((.16, l, .05), "rame", T((x, y + l / 2, .012)), .02); p.tornito([(0, .09), (.12, .08), (.2, .03), (.24, 0)], "acciaio", 20, T((x, y + l, 0)))
    for k in range(26):
        x, y = caso.uniform(-1.8, 1.8), caso.uniform(-17.5, 17.5); p.tornito([(.09, 0), (.09, .035), (.16, .035), (.18, 0)], "rame", 18, T((x, y, 0)))
    for k in range(10):
        x, y = caso.uniform(-1.6, 1.6), caso.choice((-1, 1)) * caso.uniform(8.6, 17); g = T((x, y, 0)) @ giro(caso.choice((0, 90)))
        p.blocco((.5, .3, .22), "scuro", g @ T((0, 0, .13)), .02)
        for s in (-1, 1): p.blocco((.1, .32, .24), "acciaio", g @ T((s * .28, 0, .13)), .02)
    fatto(p)
# Una pista larga, di traverso: la strada su cui corrono le scintille.
p = Pezzo("imp_pista"); p.blocco((1.3, 16, .06), "rame", T((0, 0, .02)), .02)
for s in (-1, 1): p.blocco((.07, 16, .10), "acciaio", T((s * .68, 0, .02)), .02)
for k in range(13): p.blocco((.07, .62, .02), "bianco", T((0, -7.5 + 1.25 * k, .055)), .004)
fatto(p)
# Il rele: base, rocchetto di rame, nucleo; e il braccio, che fa da ponte. La cerniera del braccio e nell'origine.
p = Pezzo("imp_rele"); p.blocco((2.6, 2.0, .5), "plastica", T((0, 0, .25)), .08)
for z in (.55, 2.75): p.blocco((1.9, 1.9, .14), "nylon", T((0, 0, z)), .04)
for k in range(17): anello(p, .72 + .03 * (k % 2), .066, "rame", T((0, 0, .68 + .122 * k)), 40)
p.tornito([(0, 3.05), (.34, 3.05), (.40, 2.98), (.40, .5)], "metallo", 32)
p.blocco((.16, 1.4, 3.3), "acciaio", T((-1.15, 0, 1.75)), .03); p.bullone(.17, T((-1.24, 0, 2.7)) @ giro(-90, 'Y'))
cavo(p, [(1.1, .8, .4), (1.4, .9, .5), (1.6, 1.0, .2), (1.7, 1.0, 0)], .08, "rosso"); cavo(p, [(1.1, -.8, .4), (1.4, -.9, .5), (1.6, -1.0, .2), (1.7, -1.0, 0)], .08, "azzurro"); fatto(p, 1.0)
for nome, tinta in (("imp_braccio_a", "ottone"), ("imp_braccio_b", "azzurro")):
    p = Pezzo(nome); p.blocco((5.3, 2.1, .14), "acciaio", T((2.6, 0, -.08)), .04)
    for s in (-1, 1): p.blocco((5.3, .14, .30), "metallo", T((2.6, s * 1.02, -.10)), .04); p.blocco((4.6, .16, .03), tinta, T((2.6, s * .78, 0)), .01)
    for k in range(12): p.blocco((.07, 1.3, .035), "metallo", T((.45 + .4 * k, 0, 0)), .012)
    for s in (-1, 1): p.tornito([(0, -.42), (.24, -.40), (.34, -.30), (.34, -.12), (0, -.12)], "rame", 28, T((5.02, s * .55, 0)))
    p.tornito([(0, -1.2), (.15, -1.2), (.15, 1.2), (0, 1.2)], "ottone", 24, T((0, 0, -.1)) @ Y)
    for s in (-1, 1): p.blocco((.5, .2, .7), "metallo", T((-.1, s * 1.18, -.12)), .05)
    fatto(p, 1.0)
# I pulsanti a cupola, da calcare con i piedi.
for nome, tinta, r in (("imp_tasto_a", "ottone", .95), ("imp_tasto_b", "azzurro", .95), ("imp_tasto_r", "rosso", 1.5)):
    p = Pezzo(nome); p.tornito([(0, .20), (r * .5, .19), (r * .8, .15), (r * .96, .08), (r, 0)], tinta, 64); p.tornito([(r * .52, .185), (r * .55, .21), (r * .58, .21), (r * .61, .175)], "metallo", 64); fatto(p, 1.0)
    p = Pezzo(nome + "_ghiera"); p.tornito([(r + .03, 0), (r + .03, .11), (r + .08, .14), (r + .26, .14), (r + .34, .02), (r + .34, 0)], "acciaio", 64)
    for k in range(6): p.bullone(.05, giro(60 * k) @ T((r + .17, 0, .13)))
    fatto(p, 1.0)
# La citta: condensatori come torri, chip come isolati, resistenze, diodi come lampioni.
p = Pezzo("imp_torre"); p.tornito([(1.9, 0), (2.05, .1), (2.05, .7), (1.9, .85), (1.9, 1.0), (2.05, 1.15), (2.05, 9.0), (1.95, 9.2), (1.8, 9.2)], "scuro", 72); p.tornito([(0, 9.12), (1.8, 9.12), (1.82, 9.2)], "alluminio", 72)
for g in (0, 60, 120): p.blocco((3.0, .07, .03), "scuro", T((0, 0, 9.125)) @ giro(g), .01)
for k in range(7): p.blocco((.04, .5, .16), "bianco", giro(40) @ T((2.05, 0, 2.0 + k)), .01)
p.blocco((.03, 1.1, 7.6), "tela", giro(40) @ T((2.03, 0, 5)), .01); fatto(p)
p = Pezzo("imp_chip"); p.blocco((6.0, 3.8, 1.1), "scuro", T((0, 0, .95)), .07); p.tornito([(0, 1.49), (.22, 1.49), (.25, 1.51)], "plastica", 24, T((-2.5, -1.4, 0)))
for k in range(12):
    for s in (-1, 1): x = -2.6 + .473 * k; p.blocco((.2, .5, .07), "acciaio", T((x, s * 2.1, .9)), .02); p.blocco((.2, .07, .9), "acciaio", T((x, s * 2.33, .48)), .02); p.blocco((.2, .4, .07), "acciaio", T((x, s * 2.5, .05)), .02)
for k in range(5): p.blocco((caso.uniform(.4, 1.1), .1, .01), "bianco", T((-1.4 + .9 * k, .3 - .5 * (k % 2), 1.505)), .003)
fatto(p)
p = Pezzo("imp_resistenza"); p.tornito([(0, -1.6), (.5, -1.55), (.62, -1.3), (.62, -1.0), (.5, -.8), (.5, .8), (.62, 1.0), (.62, 1.3), (.5, 1.55), (0, 1.6)], "carta", 40, T((0, 0, .95)) @ X)
for x, m in ((-1.15, "ottone"), (-.4, "rosso"), (0, "scuro"), (.4, "azzurro"), (1.15, "ottone")): r = .635 if abs(x) > 1 else .515; p.tornito([(r - .03, -.11), (r, -.10), (r, .10), (r - .03, .11)], m, 40, T((x, 0, .95)) @ X)
for s in (-1, 1): cavo(p, [(s * 1.5, 0, .95), (s * 2.1, 0, .95), (s * 2.3, 0, .8), (s * 2.35, 0, 0)], .07, "acciaio")
fatto(p, 1.0)
p = Pezzo("imp_lampione")
for s in (-1, 1): cavo(p, [(s * .22, 0, 0), (s * .22, 0, 1.6), (s * .16, 0, 2.5)], .05, "acciaio", 10)
p.tornito([(0, 2.45), (.50, 2.45), (.50, 2.62), (.42, 2.62)], "bianco", 32); p.tornito([(.41, 2.6), (.41, 3.0), (.36, 3.2), (.22, 3.34), (0, 3.38)], "luce", 32); fatto(p, 1.0)
# I fusibili a lama: quelli che Bruno sfila.
for nome, tinta in (("imp_fusibile_a", "ottone"), ("imp_fusibile_b", "azzurro")):
    p = Pezzo(nome); p.blocco((3.8, 1.0, 1.5), tinta, T((0, 0, 3.6)), .16); p.blocco((3.0, .8, 1.5), tinta, T((0, 0, 2.3)), .1); p.blocco((1.0, 1.06, .8), "bianco", T((0, 0, 3.7)), .02)
    for s in (-1, 1): p.blocco((.75, .16, 2.6), "acciaio", T((s * .95, 0, .7)), .04); p.blocco((.3, .3, .06), "acciaio", T((s * 1.3, 0, 4.36)), .02)
    fatto(p, 1.0)
p = Pezzo("imp_sede"); p.blocco((4.6, 2.2, 1.0), "plastica", T((0, 0, .5)), .12)
for s in (-1, 1): taglia(p, (.95, .4, 1.2), T((s * .95, 0, .9))); p.blocco((.08, .5, .7), "ottone", T((s * .95 - .5, 0, .7)), .02)
fatto(p, 1.0)
# I cavi sopra la testa, legati a fasci.
p = Pezzo("imp_cavi")
for k, m in enumerate(("rosso", "azzurro", "plastica", "plastica", "ottone", "nylon", "bianco", "plastica", "rosso", "nylon", "plastica")):
    a = 2 * math.pi * k / 10; r = 0 if k == 10 else .62; cavo(p, [(-4 + .5 * i, r * math.cos(a + .12 * i) + .4 * math.sin(math.pi * i / 8), r * math.sin(a + .12 * i) + .35 * math.cos(math.pi * i / 8)) for i in range(17)], .24, m)
for x in (-2.0, 2.0): anello(p, .93, .07, "nylon", T((x, .4 * math.sin(math.pi * (x + 4) / 4), .35 * math.cos(math.pi * (x + 4) / 4))) @ X, 40)
fatto(p)
p = Pezzo("imp_coperchio"); p.blocco((4.0, 37, .5), "plastica", T((0, 0, .25)), .03)
for y in range(-16, 17, 4): p.blocco((4.0, .3, .9), "plastica", T((0, y, -.4)), .05)
p.blocco((.3, 37, .7), "plastica", T((0, 0, -.3)), .05); fatto(p)
p = Pezzo("imp_muro"); p.blocco((.6, 37, 19), "plastica", T((0, 0, 7.5)), .04)
for y in range(-16, 17, 4): p.blocco((.9, .4, 18), "plastica", T((0, y, 7.5)), .06)
for z in (3, 12): p.blocco((.8, 37, .3), "plastica", T((0, 0, z)), .05)
fatto(p)
p = Pezzo("imp_sponda"); p.blocco((4.0, .6, 19), "plastica", T((0, 18.2, 7.5)), .04); p.blocco((.4, .9, 18), "plastica", T((0, 18, 7.5)), .06); fatto(p)
# Una scintilla a forma di macchina: due fari davanti, due luci dietro. Corre verso +Y.
p = Pezzo("imp_faro"); p.blocco((.95, 1.5, .28), "scuro", T((0, 0, .26)), .12); p.blocco((.75, .7, .2), "scuro", T((0, -.1, .48)), .09)
for s in (-1, 1): sfera(p, .13, "luce", T((s * .33, .74, .28))); p.blocco((.2, .06, .08), "rosso", T((s * .33, -.76, .30)), .02)
fatto(p, 1.0)
p = Pezzo("imp_tratto"); p.blocco((1.3, .16, .04), "luce", T((0, 0, .02)), .01); fatto(p, 1.0)
# La guaina bruciata, da strappare.
p = Pezzo("imp_bruciato"); cavo(p, [(-1.6, 0, .0), (-.8, .05, .1), (0, 0, .12), (.8, -.05, .1), (1.6, 0, 0)], .24, "rame")
for k in range(46):
    x, a = caso.uniform(-1.0, 1.0), caso.uniform(0, 6.28); l = caso.uniform(.25, .7); p.blocco((l, .20, .035), "nylon", T((x, 0, .1)) @ giro(math.degrees(a), 'X') @ T((0, 0, caso.uniform(.26, .40))) @ giro(caso.uniform(-35, 35), 'Y') @ giro(caso.uniform(-40, 40)), .01)
for s in (-1, 1): p.tornito([(.26, 0), (.40, .02), (.40, .8), (.26, .8)], "nylon", 28, T((s * 1.25, 0, .03)) @ (X if s > 0 else giro(-90, 'Y')), chiuso=True)
fatto(p, .6)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, g=0, su=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g) @ giro(-su, 'Y'); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for i in range(3):
        for k in range(2): metti(f"imp_basetta_{k}", 13 * i + 2 + 4 * k)
        metti("imp_braccio_a" if i % 2 == 0 else "imp_braccio_b", 13 * i + 7.9, su=0 if i == 0 else 60); metti("imp_rele", 13 * i + 7.2, 2.4)
        metti("imp_pista", 13 * i + 2.5); metti("imp_faro", 13 * i + 2.5, 2); metti("imp_tasto_a", 13 * i + 4.2, 3); metti("imp_tasto_a_ghiera", 13 * i + 4.2, 3); metti("imp_tasto_b", 13 * i + 4.2, -3); metti("imp_tasto_b_ghiera", 13 * i + 4.2, -3)
        metti("imp_torre", 13 * i + 2.5, 11); metti("imp_torre", 13 * i + 6.5, 13.5); metti("imp_chip", 13 * i + 4, -12, g=90); metti("imp_resistenza", 13 * i + 4, -9); metti("imp_lampione", 13 * i + 1, 8.6); metti("imp_lampione", 13 * i + 7, -8.6)
    metti("imp_fusibile_a", 30, 10, 1); metti("imp_sede", 30, 10); metti("imp_fusibile_b", 34, 10, 1); metti("imp_sede", 34, 10); metti("imp_muro", 40); metti("imp_cavi", 10, 5, 9); metti("imp_cavi", 18, 5, 9); metti("imp_bruciato", 17, 7, 1); metti("imp_tratto", 6)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((.6, 0, 1.7), (14, 1, 2), 17), ((4, -5, 3), (8, 3, 1), 18), ((26, 3, 1.7), (32, 10, 3), 18), ((17, 4, 1.8), (17, 7, 1), 24))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"imp_{k}.png"); bpy.ops.render.render(write_still=True)
