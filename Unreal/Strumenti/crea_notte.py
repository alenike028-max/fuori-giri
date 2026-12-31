"""I pezzi della notte: la statale di tre anni fa, la pioggia ferma a mezz'aria, il ciglio crollato e i pezzi dell'auto sospesi.

blender -b --factory-startup -P crea_notte.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. La strada corre lungo X, a quota zero, larga nove metri.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import random
from pezzi import *

caso = random.Random(2240); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def lastra(p, punti, z0, z1, m, dove=Matrix.Identity(4)):
    """Un contorno qualsiasi con il suo spessore."""
    bm = bmesh.new(); su = [bm.verts.new((x, y, z1)) for x, y in punti]; giu = [bm.verts.new((x, y, z0)) for x, y in punti]; n = len(punti)
    bm.faces.new(su); bm.faces.new(giu[::-1])
    for i in range(n): bm.faces.new((su[i], giu[i], giu[(i + 1) % n], su[(i + 1) % n]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); p.unisci(bm, m, dove)
def macchia(r, n=22, storto=.35): return [(r * (1 + storto * caso.uniform(-1, 1)) * 1.7 * math.cos(2 * math.pi * i / n), r * (1 + storto * caso.uniform(-1, 1)) * math.sin(2 * math.pi * i / n)) for i in range(n)]

# La strada, otto metri per volta: asfalto, righe consumate, rattoppi, pozzanghere. Tre versioni.
for n in range(3):
    p = Pezzo(f"notte_strada_{n}"); p.blocco((8.0, 9.4, .5), "gomma", T((0, 0, -.25)), .01)
    for y in (-3.95, 3.95): p.blocco((7.99, .14, .012), "bianco", T((0, y, .003)), .003)
    for x in (-2.4, 2.4): p.blocco((2.6, .14, .012), "bianco", T((x, 0, .003)), .003)
    for k in range(3): lastra(p, macchia(caso.uniform(.35, .8)), -.02, .006, "nylon", T((caso.uniform(-2.5, 2.5), caso.uniform(-3.2, 3.2), 0)))
    for k in range(4): lastra(p, macchia(caso.uniform(.3, .75), 30, .22), -.02, .010, "acqua", T((caso.uniform(-2.6, 2.6), caso.choice((-1, 1)) * caso.uniform(1.2, 3.5), 0)))
    for k in range(150): x, y, r = caso.uniform(-3.9, 3.9), caso.uniform(-4.6, 4.6), caso.uniform(.008, .022); p.blocco((r * 2, r * 1.5, r), "pietra", T((x, y, .002)) @ giro(caso.uniform(0, 180)), .003)
    fatto(p)
# Il bordo: ghiaia, erba bassa, il terreno che scende verso il bosco. Sta sul lato +Y; l'altro e lo stesso, girato.
p = Pezzo("notte_bordo"); lungo_x(p, [(4.7, 0), (5.6, -.06), (8.0, -.7), (14, -1.5), (26, -1.0), (26, -3.5), (4.7, -3.5)], "pietra", -4.0, 4.0)
for k in range(260):
    x, y = caso.uniform(-3.9, 3.9), 5.3 + 7.5 * caso.random() ** 1.6; z = -.06 - .64 * max(0, y - 5.6) / 2.4 if y < 8 else -.7 - .8 * (y - 8) / 6; h = caso.uniform(.16, .5)
    for j in range(3): lastra(p, [(-.012, 0), (.012, 0), (.002, h)], -.003, .003, "foglia", T((x + .05 * j, y, z - .02)) @ giro(caso.uniform(0, 360)) @ giro(90 + caso.uniform(-24, 24), 'X'))
for k in range(30): r = caso.uniform(.05, .16); p.blocco((r * 2, r * 1.6, r * 1.2), "pietra", T((caso.uniform(-3.8, 3.8), caso.uniform(4.9, 6.2), -.03)) @ giro(caso.uniform(0, 180)), r * .4)
fatto(p)
# Il guardrail: il nastro a due onde, i paletti, il catarifrangente.
def rail(p, lungo, dove=Matrix.Identity(4)):
    f = [(.0, .46), (.045, .49), (.045, .54), (-.035, .585), (-.035, .625), (.045, .67), (.045, .72), (.0, .75)]
    lungo_x(p, f + [(y + .012, z) for y, z in reversed(f)], "acciaio", -lungo / 2, lungo / 2, dove=dove)
p = Pezzo("notte_guardrail"); rail(p, 4.0)
for x in (-1.0, 1.0): p.blocco((.10, .06, 1.1), "acciaio", T((x, .10, .20)), .01); p.blocco((.16, .07, .22), "acciaio", T((x, .05, .60)), .01); [p.bullone(.022, T((x, -.045, .605)) @ giro(90, 'X'), "ottone")]
p.blocco((.10, .02, .06), "rosso", T((0, -.045, .605)), .008); fatto(p)
p = Pezzo("notte_rail_rotto"); rail(p, 2.2, giro(24) @ giro(-14, 'Y')); rail(p, 1.6, T((1.7, 1.3, -.35)) @ giro(62) @ giro(-38, 'Y')); p.blocco((.10, .06, 1.1), "acciaio", T((-.6, 0, .15)) @ giro(28, 'X'), .01); fatto(p)
# Il lampione della statale.
p = Pezzo("notte_lampione"); p.tornito([(.16, 0), (.16, .5), (.10, .56), (.055, 7.2)], "acciaio", 24); p.blocco((.12, 1.9, .07), "acciaio", T((0, -.9, 7.25)) @ giro(-7, 'X'), .02); p.blocco((.26, .78, .13), "scuro", T((0, -1.9, 7.36)), .04); p.blocco((.18, .55, .03), "luce", T((0, -1.92, 7.285)), .01); p.blocco((.13, .02, .30), "scuro", T((0, -.16, 1.1)), .01); fatto(p)
# Una goccia ferma: lunga come la vede chi corre.
p = Pezzo("notte_goccia"); p.tornito([(0, -.13), (.006, -.115), (.008, -.09), (.004, .02), (0, .15)], "ghiaccio", 8); fatto(p, .5)
# La colonnina SOS, con la cornetta.
p = Pezzo("notte_sos"); p.blocco((.34, .30, 1.5), "rosso", T((0, 0, .75)), .05); p.blocco((.40, .36, .06), "scuro", T((0, 0, 1.53)), .02); p.blocco((.02, .22, .42), "nylon", T((-.172, 0, 1.18)), .01); p.blocco((.012, .20, .10), "bianco", T((-.178, 0, 1.44)), .004)
p.blocco((.05, .055, .26), "scuro", T((-.215, .05, 1.18)), .02); [p.tornito([(0, -.03), (.036, -.03), (.042, .02), (0, .03)], "scuro", 20, T((-.215, .05, z)) @ giro(-90, 'Y')) for z in (1.06, 1.30)]
for k in range(12): p.blocco((.01, .016, .016), "acciaio", T((-.184, -.05 + .025 * (k % 3), 1.10 + .028 * (k // 3))), .003)
p.tornito([(.30, 0), (.30, .06), (.24, .08), (0, .08)], "pietra", 32); fatto(p, 1)
# Il cartello con le frecce della curva: solo il disegno, niente scritte.
p = Pezzo("notte_curva"); p.blocco((.03, 1.5, .5), "nylon", T((0, 0, 1.45)), .01)
for k in range(3):
    for s in (-1, 1): p.blocco((.012, .30, .11), "bianco", T((-.018, .48 - .44 * k, 1.45 + s * .10)) @ giro(s * 45, 'X'), .003)
for y in (-.5, .5): p.blocco((.05, .05, 1.7), "acciaio", T((.04, y, .85)), .01)
fatto(p, 1)
# Il ciglio crollato: l'asfalto spezzato, con gli strati a vista. La rottura guarda verso +X.
p = Pezzo("notte_ciglio"); ys = [-4.7 + .47 * i for i in range(21)]; bordo = [(caso.uniform(-.1, .55), y) for y in ys]
for z0, z1, m, r in ((-.16, .004, "gomma", 0), (-.5, -.16, "pietra", -.14), (-1.5, -.5, "pietra", -.34), (-4.0, -1.5, "pietra", -.62)): lastra(p, [(-2.0, -4.7)] + [(x + r + caso.uniform(-.06, .06), y) for x, y in bordo] + [(-2.0, 4.7)], z0, z1, m)
for k in range(7): y = caso.uniform(-4.2, 4.2); p.tornito([(.012, 0), (.012, caso.uniform(.3, .9))], "acciaio", 8, T((-.1, y, -.3)) @ giro(90 + caso.uniform(-25, 25), 'Y'))
fatto(p)
# I pezzi dell'auto sospesi: abbastanza grandi da starci in piedi. La cima e a quota zero.
def schegge(p, n, rx, ry, m="ghiaccio"):
    for k in range(n): r = caso.uniform(.03, .11); lastra(p, macchia(r, 5, .5), -.008, .008, m, T((caso.uniform(-rx, rx), caso.uniform(-ry, ry), caso.uniform(-.5, .25))) @ giro(caso.uniform(0, 180), 'X') @ giro(caso.uniform(0, 180)))
p = Pezzo("notte_cofano"); lungo_x(p, [(-1.05, -.16), (-1.0, -.05), (-.6, 0), (.6, 0), (1.0, -.05), (1.05, -.16), (1.0, -.18), (.6, -.05), (-.6, -.05), (-1.0, -.18)], "azzurro", -1.3, 1.3); p.blocco((2.2, .06, .05), "scuro", T((0, .5, -.07)), .01); p.blocco((2.2, .06, .05), "scuro", T((0, -.5, -.07)), .01)
for s in (-1, 1): p.blocco((2.4, .05, .02), "azzurro", T((0, s * .62, .005)) @ giro(s * 4), .008)
schegge(p, 26, 1.7, 1.5); fatto(p, 1)
p = Pezzo("notte_porta"); lastra(p, [(-1.2, -.75), (1.1, -.75), (1.25, -.1), (1.0, .55), (.2, 1.0), (-1.0, .95), (-1.25, .2)], -.14, 0, "azzurro"); lastra(p, [(-1.0, .25), (.85, .25), (.75, .5), (.15, .86), (-.85, .82)], -.02, .012, "ghiaccio"); p.blocco((.3, .05, .04), "acciaio", T((-.85, .02, .02)), .015); p.blocco((1.7, .3, .08), "scuro", T((0, -.35, -.17)), .03); schegge(p, 22, 1.7, 1.4); fatto(p, 1)
p = Pezzo("notte_ruota"); p.tornito([(.55, -.30), (.95, -.34), (1.12, -.26), (1.15, -.12), (1.12, -.02), (.95, 0), (.72, -.02), (.70, -.10), (.55, -.10)], "gomma", 72, chiuso=True)
for k in range(48): p.blocco((.05, .10, .26), "gomma", giro(7.5 * k) @ T((1.13, 0, -.17)) @ giro(16, 'X'), .01)
p.tornito([(0, -.06), (.20, -.06), (.24, -.12), (.60, -.12), (.72, -.05), (.72, -.28), (0, -.28)], "alluminio", 64); [p.blocco((.42, .16, .07), "alluminio", giro(72 * k) @ T((.43, 0, -.07)), .03) for k in range(5)]; [p.bullone(.05, giro(72 * k + 36) @ T((.16, 0, -.06)), "ottone") for k in range(5)]; schegge(p, 14, 1.5, 1.5); fatto(p, 1)
p = Pezzo("notte_vetro"); vn = 9
for i in range(vn):
    for j in range(6):
        a = [(-1.35 + 2.7 * (i + u) / vn + caso.uniform(-.05, .05), -.85 + 1.7 * (j + v) / 6 + caso.uniform(-.05, .05)) for u, v in ((.04, .05), (.96, .05), (.96, .95), (.04, .95))]; h = caso.uniform(-.015, .0); lastra(p, a, h - .05, h, "ghiaccio")
p.blocco((2.8, .06, .07), "gomma", T((0, .9, -.03)), .02); p.blocco((2.8, .06, .07), "gomma", T((0, -.9, -.03)), .02); schegge(p, 34, 1.8, 1.5); fatto(p, 1)
# Lo specchietto, enorme, sospeso sopra la strada: dentro ci sono gli occhi di chi guida.
p = Pezzo("notte_specchio"); q = [(3.1 * math.copysign(abs(math.cos(a)) ** .45, math.cos(a)), 1.0 * math.copysign(abs(math.sin(a)) ** .6, math.sin(a))) for a in [2 * math.pi * i / 64 for i in range(64)]]
lastra(p, q, -.02, .36, "scuro", giro(90) @ giro(90, 'X')); lastra(p, [(x * .95, y * .90) for x, y in q], .33, .375, "alluminio", giro(90) @ giro(90, 'X')); p.blocco((.5, .24, 1.6), "nylon", T((.25, 0, 1.4)) @ giro(-14, 'Y'), .08); fatto(p, 2)
# L'abete: rami a frange, piu radi in alto.
p = Pezzo("notte_abete"); p.tornito([(.22, -1.0), (.17, .8), (.05, 8.2), (0, 9)], "pietra", 14)
for j in range(15):
    z = 1.2 + .52 * j; r = 2.5 * (1 - j / 16.5); n = 11 if j < 9 else 8
    for k in range(n):
        g = T((0, 0, z)) @ giro(360 * k / n + 17 * j + caso.uniform(-7, 7)) @ giro(16 + caso.uniform(-5, 7), 'Y'); l = r * caso.uniform(.82, 1.1)
        lastra(p, [(0, .02)] + [(l * u, w * r * .17 * (1 - u) + (.05 if i % 2 else 0)) for i, (u, w) in enumerate(((.2, 1), (.32, .8), (.45, 1), (.58, .8), (.72, 1), (.86, .8)))] + [(l, 0)] + [(l * u, -w * r * .17 * (1 - u) - (.05 if i % 2 else 0)) for i, (u, w) in enumerate(((.86, .8), (.72, 1), (.58, .8), (.45, 1), (.32, .8), (.2, 1)))] + [(0, -.02)], -.03, .01, "foglia", g)
fatto(p, 2)

# Il sogno che torna negli altri luoghi: una goccia ferma a mezz'aria e una candelina di compleanno. Quella sera Nina compiva sette anni.
p = Pezzo("notte_sospesa"); p.tornito([(0, -.0135), (.0070, -.0118), (.0112, -.0060), (.0118, .0005), (.0098, .0070), (.0058, .0135), (.0022, .0200), (0, .0245)], "goccia", 24); fatto(p, .3)
p = Pezzo("notte_candelina"); p.tornito([(0, -.075), (.0078, -.075), (.0082, -.072), (.0080, .066), (.0066, .073), (0, .071)], "bianco", 28)
for s in (0, math.pi):          # le righe a spirale
    bm = bmesh.new(); f = []
    for i in range(73): g = s + i * .2; z = -.070 + .134 * i / 72; f.append([bm.verts.new((r * math.cos(g + d), r * math.sin(g + d), z + h)) for r, d, h in ((.0079, -.24, 0), (.0089, 0, .0014), (.0079, .24, .0028))])
    for a, b in zip(f, f[1:]): [bm.faces.new((a[j], b[j], b[j + 1], a[j + 1])) for j in range(2)]
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "rosso")
p.tornito([(0, .070), (.0010, .070), (.0009, .083), (0, .084)], "scuro", 8); p.tornito([(0, .080), (.0030, .083), (.0046, .089), (.0040, .097), (.0020, .107), (0, .117)], "luce", 20)
for k in range(5): g = k * 1.9; p.tornito([(0, .010), (.0016, .006), (.0022, -.004), (.0016, -.012), (0, -.014)], "bianco", 10, T((.0080 * math.cos(g), .0080 * math.sin(g), .050 - .011 * k)))      # la cera che cola
fatto(p, .3)

# Le visioni della notte: la luna e la testa di un bullone, sette candeline segnano la strada, i fulmini restano appesi.
p = Pezzo("notte_luna"); p.tornito([(0, .16), (.36, .16), (.40, .145), (.435, .10), (.44, .02), (.44, -.12), (0, -.12)], "acciaio", 6, giro(-90, 'Y')); p.tornito([(.40, -.13), (.53, -.13), (.56, -.10), (.56, -.02), (.53, .0), (.40, .01)], "metallo", 96, giro(-90, 'Y'), chiuso=True)
p.tornito([(0, .155), (.150, .155), (.165, .163), (.150, .166), (0, .166)], "metallo", 48, giro(-90, 'Y')); p.blocco((.012, .055, .36), "giallo", T((-.168, 0, .17)) @ giro(4, 'X'), .004)
c_ = bpy.data.curves.new("t", "FONT"); c_.body, c_.size, c_.extrude, c_.align_x, c_.align_y = "8.8", .13, .006, "CENTER", "CENTER"; o_ = bpy.data.objects.new("t", c_); scena.collection.objects.link(o_); bm = bmesh.new(); bm.from_mesh(o_.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()); p.unisci(bm, "scuro", T((-.166, 0, -.235)) @ giro(-90) @ giro(90, 'X')); bpy.data.objects.remove(o_)
for k in range(26): g, r = caso.uniform(0, 6.283), caso.uniform(.03, .36); grumo(p, "pietra", T((-.160, r * math.cos(g), r * math.sin(g))) @ giro(90, 'Y'), caso.uniform(.008, .035), (1, 1, .12), k, .4)      # crateri di ruggine
fatto(p, .5)
p = Pezzo("notte_cera"); p.tornito([(0, -.075), (.0078, -.075), (.0082, -.072), (.0080, .066), (.0066, .073), (0, .071)], "bianco", 28); p.tornito([(0, .070), (.0010, .070), (.0009, .083), (0, .084)], "scuro", 8)
for s in (0, math.pi):
    bm = bmesh.new(); f = []
    for i_ in range(73): g = s + i_ * .2; z = -.070 + .134 * i_ / 72; f.append([bm.verts.new((r * math.cos(g + d), r * math.sin(g + d), z + h)) for r, d, h in ((.0079, -.24, 0), (.0089, 0, .0014), (.0079, .24, .0028))])
    for a, b in zip(f, f[1:]): [bm.faces.new((a[j], b[j], b[j + 1], a[j + 1])) for j in range(2)]
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "azzurro")
fatto(p, .3)
p = Pezzo("notte_fiamma"); p.tornito([(0, 0), (.0030, .003), (.0046, .009), (.0040, .017), (.0020, .027), (0, .037)], "luce", 20); fatto(p, .3)
for n in range(3):
    p = Pezzo(f"notte_saetta_{n}"); r_ = random.Random(40 + n)
    def ramo(a, d, l, r, liv):
        q = [Vector(a)]
        for _ in range(int(l / 2.2)): d = (d + Vector((r_.uniform(-.5, .5), r_.uniform(-.5, .5), r_.uniform(-.28, .12)))).normalized(); q.append(q[-1] + d * r_.uniform(1.2, 3.0))
        for i_, (A, B) in enumerate(zip(q, q[1:])):
            e = B - A; k = r * (1 - .75 * i_ / len(q)); p.tornito([(k, 0), (k * .94, e.length)], "luce", 5, T(A) @ e.to_track_quat('Z', 'Y').to_matrix().to_4x4())
            if liv < 2 and r_.random() < .20: ramo(B, (d + Vector((r_.uniform(-1, 1), r_.uniform(-1, 1), -.1))).normalized(), l * .38, r * .45, liv + 1)
    ramo((0, 0, 0), Vector((0, 0, -1)), 74, .26, 0); fatto(p, 4)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, g=0): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for i in range(5):
        metti(f"notte_strada_{i % 3}", 4 + 8 * i); metti("notte_bordo", 4 + 8 * i); metti("notte_bordo", 4 + 8 * i, 0, 0, 180)
        for k in (0, 1): metti("notte_guardrail", 2 + 8 * i + 4 * k, 4.9); metti("notte_guardrail", 2 + 8 * i + 4 * k, -4.9, 0, 180)
        metti("notte_abete", 6 + 8 * i, 11 + i % 3); metti("notte_abete", 3 + 8 * i, -12 - i % 2)
    metti("notte_lampione", 16, 5.2); metti("notte_sos", 9, -4.4); metti("notte_curva", 30, 4.4); metti("notte_ciglio", 42); metti("notte_specchio", 36, 0, 5)
    for k, (n, y) in enumerate((("notte_cofano", 0), ("notte_porta", 1), ("notte_ruota", -1), ("notte_vetro", .5))): metti(n, 46 + 3.6 * k, y, .3 * k)
    for k in range(700): metti("notte_goccia", caso.uniform(1, 40), caso.uniform(-6, 6), caso.uniform(0, 6))
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((1.5, 0, 1.7), (20, 0, 1.6), 20), ((7.2, -3.4, 1.6), (9, -4.4, 1.1), 28), ((40.5, 0, 1.8), (50, 0, 0), 22), ((26, 0, 1.7), (36, 0, 4.6), 26))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"notte_{k}.png"); bpy.ops.render.render(write_still=True)
