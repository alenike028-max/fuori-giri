"""I pezzi dei freni: la pista del disco forato, la pinza, i bracci fermi, il pistoncino, il pedale con la scarpa di Bruno, il cerchio.

blender -b --factory-startup -P crea_freni.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. La pista sta a quota zero e scorre lungo X.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(1714); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
# Otto metri di disco: due piste, le alette di ventilazione in mezzo, fori svasati, baffature e segni delle pastiglie.
p = Pezzo("freni_disco"); p.blocco((8.02, 9.4, .5), "acciaio", T((0, 0, -.25)), .02); p.blocco((8.02, 9.4, .5), "ghisa", T((0, 0, -1.95)), .02)
for k in range(16): p.blocco((.16, 9.0, 1.3), "ghisa", T((-3.75 + .5 * k, 0, -1.1)) @ giro(9), .04)
for i in range(4):
    for j in range(5): g = T((-3.0 + 2 * i + .32 * j, -3.4 + 1.7 * j, 0)); p.tornito([(0, .004), (.21, .004)], "nylon", 28, g); p.tornito([(.21, .003), (.22, .012), (.33, .012), (.35, .001)], "metallo", 28, g)
for k in range(2): p.blocco((.16, 9.0, .012), "nylon", T((-2.1 + 4 * k, 0, .001)) @ giro(20), .004)
for k in range(34): p.blocco((caso.uniform(2, 7.8), caso.uniform(.01, .05), .008), "metallo" if k % 3 else "nylon", T((0, caso.uniform(-4.5, 4.5), .0)), .002)
for s in (-1, 1): p.blocco((8.02, .22, .10), "ghisa", T((0, s * 4.62, .02)), .04)
fatto(p)
# I bracci fermi: orecchie fuse del portapinza, con la lamiera sopra e la vite.
p = Pezzo("freni_isola"); p.blocco((3.0, 3.0, .34), "ghisa", T((0, 0, .20)), .10); p.blocco((2.7, 2.7, .05), "alluminio", T((0, 0, .385)), .015)
for i in range(6):
    for j in range(6): p.blocco((.22, .05, .025), "alluminio", T((-1.05 + .42 * i, -1.05 + .42 * j, .415)) @ giro(45 if (i + j) % 2 else -45), .01)
p.blocco((1.5, 5.0, .5), "ghisa", T((0, 3.6, .12)), .14); p.blocco((.24, 4.6, .8), "ghisa", T((0, 3.7, .45)), .08)
for x in (-1.25, 1.25): [p.bullone(.11, T((x, y, .40)), "ottone") for y in (-1.25, 1.25)]
fatto(p)
# La pinza: due ganasce rosse, i pistoni, le pastiglie consumate, il tubo in treccia. Si apre verso +X.
p = Pezzo("freni_pinza")
for s in (-1, 1): p.blocco((9.0, 2.2, 5.6), "rosso", T((-4.6, s * 6.0, 2.0)), .5); p.blocco((6.5, .5, 4.2), "ghisa", T((-3.6, s * 4.75, 2.1)), .10); p.blocco((6.2, .4, 3.8), "scuro", T((-3.6, s * 4.4, 2.1)), .10); [p.tornito([(0, 0), (1.0, 0), (1.05, .1), (1.05, 1.0)], "acciaio", 48, T((-5.4 + 3.4 * k, s * 5.0, 2.1)) @ giro(s * -90, 'X')) for k in (0, 1)]
p.blocco((9.0, 14.0, 1.8), "rosso", T((-4.6, 0, 7.2)), .5); [p.bullone(.42, T((-7.6 + 2 * k, s * 6.0, 8.1)), "acciaio") for k in range(4) for s in (-1, 1)]
p.blocco((3.6, .9, .10), "foglio", T((-1.6, 0, 8.12)), .02); p.tornito([(.42, 0), (.42, 6)], "gomma", 32, T((-5, 5.4, 8.0))); [p.tornito([(.44, .12 * k), (.48, .12 * k + .05), (.44, .12 * k + .10)], "alluminio", 24, T((-5, 5.4, 8.0))) for k in range(50)]; fatto(p)
# Lo spurgo, il sasso incastrato, il pistoncino da rimettere in sede.
p = Pezzo("freni_spurgo"); p.blocco((.9, .8, 2.2), "ghisa", T((0, 0, 1.1)), .16); g = T((0, -.42, 1.24)) @ Y; p.tornito([(.0, .0), (.36, .0), (.36, .12), (.28, .14)], "metallo", 32, g); p.tornito([(.28, .12), (.28, .50), (.24, .54), (0, .54)], "ottone", 6, g); p.tornito([(.12, .54), (.12, .80), (.17, .84), (.15, .96), (.07, .98), (.07, .6)], "ottone", 24, g); p.tornito([(.5, 0), (.5, .10), (.36, .12)], "gomma", 32, g); fatto(p, 1)
p = Pezzo("freni_sasso"); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=3, radius=.8)
for v in bm.verts: q = v.co.normalized(); v.co *= 1 + .22 * math.sin(3.1 * q.x + 1) * math.cos(4.3 * q.y) + .10 * math.sin(9 * q.z + 5 * q.x)
p.unisci(bm, "pietra", T((0, 0, 1.0)) @ Matrix.Diagonal((1, .8, 1.15, 1))); [p.blocco((.03, .03, caso.uniform(.3, .8)), "acciaio", T((caso.uniform(-.7, .7), caso.uniform(-.5, .5), .3)) @ giro(caso.uniform(-40, 40), 'X'), .008) for k in range(12)]; fatto(p, 1)
p = Pezzo("freni_pistone"); p.blocco((.7, 3.0, 2.6), "rosso", T((.45, 0, 1.3)), .18); g = T((.12, 0, 1.25)) @ giro(-90, 'Y'); p.tornito([(1.0, 0), (1.0, .06), (1.16, .06), (1.2, 0)], "gomma", 64, g); p.tornito([(0, .16), (.62, .16), (.66, .34), (.90, .34), (.94, .28), (.94, 0)], "acciaio", 64, g); [p.bullone(.10, T((.10, s * 1.32, z)) @ giro(-90, 'Y'), "acciaio") for s in (-1, 1) for z in (.35, 2.25)]; fatto(p, 1)
# Il pedale e la scarpa di Bruno, grandi come una casa.
p = Pezzo("freni_pedale"); p.blocco((.7, 5.4, 4.4), "acciaio", smusso=.2); p.blocco((.4, 5.0, 4.0), "gomma", T((-.5, 0, 0)), .16); [p.blocco((.22, 4.6, .26), "gomma", T((-.76, 0, -1.6 + .53 * k)), .07) for k in range(7)]; p.blocco((.9, .7, 11), "acciaio", T((.7, 0, 6.6)) @ giro(8, 'Y'), .15); fatto(p)
p = Pezzo("freni_scarpa"); prof = [(-6.4, 0), (4.2, 0), (5.4, .35), (5.9, 1.1), (5.5, 2.0), (3.8, 2.7), (1.6, 3.5), (-.6, 5.4), (-1.2, 8.6), (-5.9, 8.8), (-6.7, 4.0), (-6.8, 1.0)]
bm = bmesh.new(); giri = []
for w, r in ((-2.3, .80), (-2.05, .93), (-1.3, 1.0), (0, 1.02), (1.3, 1.0), (2.05, .93), (2.3, .80)): giri.append([bm.verts.new((x * (r if x > 0 else 1), w, .5 + z * r)) for x, z in prof])
for a, b in zip(giri, giri[1:]): [bm.faces.new((a[i], a[(i + 1) % 12], b[(i + 1) % 12], b[i])) for i in range(12)]
bm.faces.new(giri[0]); bm.faces.new(giri[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.18, segments=3, affect='EDGES', profile=.5); p.unisci(bm, "pelle")
p.blocco((12.6, 4.9, .55), "gomma", T((-.5, 0, .22)), .2); [p.blocco((.5, 4.6, .3), "gomma", T((-6 + .9 * k, 0, -.10)), .08) for k in range(13)]
for k in range(5): p.blocco((.22, 2.6, .16), "tela", T((2.9 - .85 * k, 0, 3.75 + .62 * k)) @ giro(-28, 'Y'), .07); [p.tornito([(.10, 0), (.10, .08), (.19, .08), (.21, 0)], "ottone", 20, T((2.9 - .85 * k, s * 1.35, 3.68 + .62 * k)) @ giro(-28, 'Y')) for s in (-1, 1)]
p.tornito([(2.2, 8.6), (2.35, 9.6), (2.5, 20)], "tela", 40, T((-3.5, 0, 0)) @ Matrix.Diagonal((1.05, 1, 1, 1))); fatto(p)
# Il cerchio della ruota, che gira a lato, e il riparo di lamiera dall'altra parte.
p = Pezzo("freni_cerchio"); g = Y; p.tornito([(19, -2), (19, 3), (20.5, 3.4), (20.8, 2.6), (20.2, 2.0), (20.2, -2)], "alluminio", 96, g, chiuso=True); p.tornito([(0, 1.4), (3.4, 1.2), (4.4, .4), (4.4, -1)], "alluminio", 64, g)
for k in range(5):
    for s in (-1, 1): p.blocco((15.6, 1.3, 1.2), "alluminio", g @ giro(72 * k + s * 6) @ T((11.4, 0, .4)), .4)
    p.bullone(.5, g @ giro(72 * k + 36) @ T((2.5, 0, 1.2)), "acciaio")
fatto(p)
p = Pezzo("freni_riparo"); p.blocco((8, .16, 15), "alluminio", T((0, 0, 4.0)), .03); [p.blocco((8, .22, .5), "alluminio", T((0, -.12, -1.5 + 2.6 * k)), .09) for k in range(6)]; [p.blocco((2.6, .1, .30), "nylon", T((-2 + 4 * (k % 2), -.10, 0 + 2.6 * k)), .04) for k in range(5)]; [p.bullone(.16, T((x, -.10, z)) @ Y, "acciaio") for x in (-3.7, 3.7) for z in (-1, 4, 9)]; fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 960, 540; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for k in range(9): metti("freni_disco", 8 * k); metti("freni_riparo", 8 * k, 7.6)
    metti("freni_pinza", 1); [metti("freni_isola", 9 + 10 * k, 2.4 * (1 if k % 2 else -1), 0, giro(0 if k % 2 else 180)) for k in range(5)]
    metti("freni_spurgo", 9.8, -2.4, .4); metti("freni_sasso", 29, -3.5, .4); metti("freni_pistone", 58, 0, .4); metti("freni_pedale", 64, 0, 6); metti("freni_scarpa", 58.5, 0, 9.5, giro(38, 'Y')); metti("freni_cerchio", 32, -16, 4)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((3, 0, 2), (30, 0, 2), 18), ((16, 1, 2.4), (-2, 0, 3), 18), ((42, 1.5, 2.2), (62, 0, 6), 18), ((6.5, -.6, 1.9), (9.8, -2.9, 1.6), 22))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"freni_{k}.png"); bpy.ops.render.render(write_still=True)
