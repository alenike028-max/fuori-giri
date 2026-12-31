"""I pezzi del parabrezza: griglia, tergicristalli, velo d'acqua, gocce, adesivi, rametto, base dello specchietto, cofano, volta della galleria.

blender -b --factory-startup -P crea_vetro.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il vetro non ha un pezzo suo: lo si vede dalle gocce, cosi sotto restano visibili Bruno e Sara.
Quello che sta sul vetro nasce in piano: lo inclina il codice.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(58); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def goccia(p, x, y, r, m="goccia", lungo=1.0): p.tornito([(0, r * .42), (r * .45, r * .37), (r * .8, r * .2), (r, 0)], m, 14, T((x, y, 0)) @ Matrix.Diagonal((lungo, 1, 1, 1)))
# La griglia sotto il vetro: sei metri per sei, feritoie vere, viti e nervature.
p = Pezzo("vetro_griglia"); p.blocco((6.0, 6.0, .3), "nylon", T((0, 0, -.42)), .03)
for k in range(12): p.blocco((5.9, .26, .34), "plastica", T((0, -2.75 + .5 * k, -.17)), .06)
for x in (-2.9, 0, 2.9): p.blocco((.34, 6.0, .36), "plastica", T((x, 0, -.18)), .06)
for x in (-2.9, 2.9): [p.bullone(.10, T((x, y, .0)), "acciaio") for y in (-2, 2)]
for k in range(16): goccia(p, caso.uniform(-2.8, 2.8), -2.75 + .5 * caso.randrange(12), caso.uniform(.04, .09))
fatto(p)
# Il cofano davanti, bagnato, con la piega al centro.
p = Pezzo("vetro_cofano"); p.blocco((34, 14.9, .5), "verniciato", T((-17, 0, -1.0)), .2); p.blocco((34, .7, .3), "verniciato", T((-17, -3.5, -.75)), .14); p.blocco((.5, 14.9, .5), "gomma", T((.1, 0, -.55)), .2)
for k in range(150): goccia(p, -.6 - 22 * caso.random() ** 1.6, caso.uniform(-7.2, 7.2), caso.uniform(.06, .24), lungo=caso.uniform(1, 1.8))
fatto(p)
# Braccio e spazzola, lungo +X, con la gomma verso il basso.
p = Pezzo("vetro_tergi"); p.blocco((13.6, .62, .30), "scuro", T((6.6, 0, 1.25)), .10); p.blocco((3.0, .9, .8), "scuro", T((1.0, 0, 1.0)), .2); p.blocco((9.6, .34, .24), "scuro", T((13.4, .75, 1.05)), .08)
p.blocco((20.0, .42, .26), "acciaio", T((13.0, .75, .72)), .08); p.blocco((20.2, .22, .5), "gomma", T((13.0, .75, .36)), .05); p.blocco((20.2, .07, .22), "gomma", T((13.0, .75, .10)), .02)
for x in (4.2, 8.6, 13.0, 17.4, 21.8): p.blocco((.5, .62, .34), "scuro", T((x, .75, .80)), .08)
p.tornito([(.16, 0), (.2, .3), (.2, 7.5), (.16, 7.8)], "acciaio", 16, T((2.2, 0, 1.55)) @ X); fatto(p, 1)
# Il perno con il dado grande.
p = Pezzo("vetro_perno"); p.tornito([(1.15, 0), (1.15, .5), (.95, .7), (.7, .75), (.7, 1.3), (0, 1.3)], "scuro", 48); p.tornito([(.72, 0), (.72, .35), (.6, .42), (0, .42)], "acciaio", 6, T((0, 0, 1.3))); p.tornito([(.34, 0), (.34, .42), (.28, .5), (0, .5)], "ottone", 24, T((0, 0, 1.7))); fatto(p, 1)
# Il velo d'acqua: uno spicchio di sette gradi e mezzo dal perno in su, fitto di gocce di ogni misura; la spazzola lo porta via.
p = Pezzo("vetro_velo")
for k in range(190): r = 3.4 + 19 * caso.random() ** .62; a = math.radians(caso.uniform(.2, 7.3)); goccia(p, r * math.cos(a), r * math.sin(a), .04 + .17 * caso.random() ** 2.4, lungo=caso.uniform(1, 1.7))
fatto(p)
# Gocce sparse che restano: quattro metri per quattro.
for n in range(2):
    p = Pezzo(f"vetro_gocce_{n}")
    for k in range(70): goccia(p, caso.uniform(-2, 2), caso.uniform(-2, 2), .035 + .13 * caso.random() ** 3, lungo=caso.uniform(1, 1.5))
    fatto(p)
# Gli appigli: il bollo e l'adesivo, spessi una mano, con il bordo sollevato.
p = Pezzo("vetro_bollo"); p.blocco((3.0, 3.0, .10), "foglio", T((0, 0, .05)), .03); p.blocco((2.7, .5, .02), "azzurro", T((1.05, 0, .105)) @ giro(90), .005); [p.blocco((.10, caso.uniform(.9, 2.2), .012), "scuro", T((.4 - .34 * k, -.15, .104)), .003) for k in range(5)]; p.blocco((.8, .8, .14), "foglio", T((-1.35, 1.35, .16)) @ giro(24, 'Y') @ giro(45), .03); fatto(p)
p = Pezzo("vetro_adesivo"); p.tornito([(0, .10), (1.62, .10), (1.7, .05), (1.7, 0)], "rosso", 64); p.tornito([(1.36, .10), (1.36, .125), (1.48, .125), (1.48, .10)], "foglio", 64); p.tornito([(0, .125), (.42, .125), (.46, .10)], "foglio", 40); [p.blocco((.8, .16, .025), "foglio", giro(60 * k) @ T((.92, 0, .115)), .006) for k in range(6)]; fatto(p)
# Il rametto con una foglia, infilato sotto la spazzola.
p = Pezzo("vetro_rametto"); q = Vector((-1.5, -.5, .15)); d = Vector((1, .28, .22))
for k in range(9): l = .42; p.tornito([(.13 - .008 * k, 0), (.125 - .008 * k, l), (0, l)], "legno", 10, T(q) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4()); q = q + d.normalized() * (l - .03); d = d + Vector((0, caso.uniform(-.3, .3), caso.uniform(-.12, .16)))
for s, w in ((1, .9), (-1, .6)):
    bm = bmesh.new(); v = [bm.verts.new((x, y * w, .12 * abs(y) + .1 * x)) for x, y in ((0, 0), (.4, .42), (.9, .62), (1.4, .4), (1.95, 0), (1.4, -.4), (.9, -.62), (.4, -.42))]; c = bm.verts.new((.95, 0, .02)); [bm.faces.new((v[i], v[(i + 1) % 8], c)) for i in range(8)]
    r = bmesh.ops.duplicate(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:]); bmesh.ops.translate(bm, verts=[e for e in r["geom"] if isinstance(e, bmesh.types.BMVert)], vec=(0, 0, -.02)); bmesh.ops.reverse_faces(bm, faces=[e for e in r["geom"] if isinstance(e, bmesh.types.BMFace)]); p.unisci(bm, "foglia", T(q + Vector((-.6 * (s < 0), 0, 0))) @ giro(40 * s) @ giro(-14, 'Y'))
fatto(p, 1)
# La base dello specchietto incollata al vetro: un blocco che si e girato, da rimettere dritto.
p = Pezzo("vetro_specchio"); p.blocco((2.6, 3.0, .14), "scuro", T((0, 0, .07)), .05); p.blocco((1.0, 2.0, 2.3), "plastica", T((.3, 0, 1.2)), .22); p.blocco((.10, 1.3, 1.2), "nylon", T((-.22, 0, 1.45)), .04); p.tornito([(.2, 0), (.2, .06), (.12, .08), (0, .08)], "luce", 24, T((-.27, 0, 1.9)) @ giro(-90, 'Y')); [p.blocco((.16, 2.02, .06), "nylon", T((.3 + .24 * k, 0, 2.36)), .02) for k in range(-1, 2)]; [p.bullone(.10, T((-1.0, y, .14)), "acciaio") for y in (-1.2, 1.2)]; fatto(p, 1)
# Il bordo in alto e ai lati: guarnizione e lamiera del tetto, sei metri.
p = Pezzo("vetro_bordo"); p.blocco((.8, 6.0, .5), "gomma", T((0, 0, .1)), .2); p.blocco((3.0, 6.0, .7), "verniciato", T((1.8, 0, .2)), .3); [goccia(p, caso.uniform(.7, 3.0), caso.uniform(-2.9, 2.9), caso.uniform(.05, .14)) for k in range(24)]; fatto(p)
# Lo spruzzino.
p = Pezzo("vetro_spruzzo"); p.blocco((1.4, 1.1, .6), "plastica", T((0, 0, .2)), .2); p.tornito([(.34, 0), (.34, .3), (.24, .36), (0, .36)], "nylon", 24, T((.35, 0, .4)) @ giro(55, 'Y')); p.tornito([(.10, .3), (.10, .42), (.05, .43), (.05, .3)], "ottone", 16, T((.35, 0, .4)) @ giro(55, 'Y')); fatto(p, 1)
# Un anello della galleria: intonaco a lastre e il lampione a meta.
p = Pezzo("vetro_volta")
for k in range(9): a = 20 * k + 10; p.blocco((11.6, 14.0, 1.2), "pietra", giro(-(a - 90), 'X') @ T((0, 0, 38)), .25)
p.blocco((1.6, 1.2, .9), "scuro", T((0, 0, 36.6)), .2); p.blocco((1.3, .9, .2), "luce", T((0, 0, 36.1)), .05); p.blocco((12, .5, .5), "acciaio", T((0, 6, 36.6)), .1); fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 960, 540; per = {o.name: o for o in pezzi}; piano = T((7, 0, 0)) @ giro(-24, 'Y')
    def metti(n, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for k in range(9): metti("vetro_griglia", T((3.4, -24 + 6 * k, 0))); metti("vetro_bordo", piano @ T((26.5, -24 + 6 * k, 0)))
    for k in range(4): metti("vetro_cofano", T((0, -22.5 + 15 * k, 0)))
    for y in (-23, 1):
        w = piano @ T((-.4, y, 0)); metti("vetro_perno", w); metti("vetro_tergi", w @ giro(52) @ T((0, 0, .3)))
        for k in range(6): metti("vetro_velo", w @ giro(-90 + 7.5 * (k + 12.5)) @ giro(0))
    for k in range(20): metti(f"vetro_gocce_{k % 2}", piano @ T((2 + 5 * (k // 5), -20 + 9 * (k % 5), 0)))
    metti("vetro_bollo", piano @ T((7, -15, 0))); metti("vetro_adesivo", piano @ T((13.5, -7, 0))); metti("vetro_rametto", piano @ T((14.2, -7, .1))); metti("vetro_specchio", piano @ T((23, 10, 0))); metti("vetro_spruzzo", T((4, -3, 0)))
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((-8, -30, 12), (14, -4, 3), 20), ((3, -25, 1.8), (16, -12, 6), 18), ((15.6, -12, 6.4), (20, -5.6, 6.3), 22), ((24, 6, 11.5), (30, 11, 11.5), 22))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"vetro_{k}.png"); bpy.ops.render.render(write_still=True)
