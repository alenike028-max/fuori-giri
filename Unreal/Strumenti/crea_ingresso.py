"""L'ingresso dell'officina: la bussola tra la strada e la sala, e la porta con il vetro retinato che Elia spinge.

blender -b --factory-startup -P crea_ingresso.py -- cartella_uscita [cartella_foto]
La bussola ha l'origine a terra al centro del vano; la strada e verso -X. La porta ha l'origine sul cardine e si allunga verso +Y.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X'); FONDO, LARGO, ALTO, VANO, LUCE = 1.44, .88, 2.62, .52, 2.12
p = Pezzo("ingresso_bussola")
for s in (-1, 1):                                   # fianchi: lamiera piegata, dentro e fuori
    p.blocco((FONDO, .05, ALTO), "verniciato", T((-FONDO / 2, s * LARGO, ALTO / 2)), .01)
    for k in range(9): p.blocco((.07, .11, ALTO - .30), "verniciato", T((-.12 - .15 * k, s * LARGO, ALTO / 2 + .06)), .02)
    p.blocco((FONDO, .14, .16), "gomma", T((-FONDO / 2, s * LARGO, .08)), .015)
    p.blocco((.07, LARGO - VANO, ALTO), "verniciato", T((0, s * (LARGO + VANO) / 2, ALTO / 2)), .01)
    p.blocco((.13, .09, LUCE + .05), "alluminio", T((0, s * (VANO + .035), LUCE / 2)), .015)
    p.blocco((.03, .025, LUCE), "gomma", T((-.045, s * (VANO - .005), LUCE / 2)), .008)
    p.blocco((.10, .10, ALTO), "acciaio", T((0, s * LARGO, ALTO / 2)), .02)
p.blocco((.07, 2 * LARGO, ALTO - LUCE), "verniciato", T((0, 0, (ALTO + LUCE) / 2)), .01); p.blocco((.13, 2 * VANO + .16, .09), "alluminio", T((0, 0, LUCE + .045)), .015)
p.blocco((FONDO + .1, 2 * LARGO + .14, .08), "acciaio", T((-FONDO / 2, 0, ALTO + .02)), .02); [p.blocco((FONDO, .06, .05), "acciaio", T((-FONDO / 2, y, ALTO - .05)), .01) for y in (-.45, 0, .45)]
p.blocco((.16, 2 * VANO, .025), "acciaio", T((0, 0, .012)), .008); [p.blocco((.012, 2 * VANO - .06, .012), "scuro", T((-.05 + .025 * k, 0, .027)), .003) for k in range(5)]
# Lo zerbino, il quadretto elettrico, l'estintore, la porta sulla strada gia chiusa alle spalle.
p.blocco((.72, 1.05, .022), "gomma", T((-.62, 0, .012)), .008); [p.blocco((.022, .98, .012), "tela", T((-.93 + .056 * k, 0, .026)), .004) for k in range(12)]
p.blocco((.20, .07, .28), "bianco", T((-.55, LARGO - .07, 1.45)), .02); [p.blocco((.035, .03, .06), "scuro", T((-.61 + .06 * k, LARGO - .115, 1.47)), .006) for k in range(3)]; p.tornito([(.012, 0), (.012, 1.0), (0, 1.0)], "acciaio", 12, T((-.55, LARGO - .06, 1.6)))
p.tornito([(0, 0), (.075, 0), (.08, .02), (.08, .40), (.05, .46), (.025, .48), (.025, .54), (0, .54)], "rosso", 32, T((-.30, -LARGO + .13, .55))); p.blocco((.05, .03, .05), "scuro", T((-.30, -LARGO + .13, 1.11)), .008); p.blocco((.18, .02, .06), "acciaio", T((-.30, -LARGO + .06, .80)), .006)
p.blocco((.05, 1.12, 2.10), "alluminio", T((-FONDO + .03, 0, 1.06)), .02); p.blocco((.03, .96, 1.94), "verniciato", T((-FONDO + .06, 0, 1.05)), .02); p.tornito([(.018, -.42), (.018, .42)], "rosso", 16, T((-FONDO + .14, 0, 1.03)) @ Y)
fatti = pezzi.append; fatti(p.salva(1))

p = Pezzo("ingresso_porta"); L_, A_ = 2 * VANO - .02, LUCE - .02; c = L_ / 2
for y in (.055, L_ - .055): p.blocco((.045, .11, A_), "alluminio", T((0, y, A_ / 2 + .01)), .01)
for z, a in ((.13, .24), (1.02, .16), (A_ - .05, .12)): p.blocco((.045, L_ - .2, a), "alluminio", T((0, c, z)), .01)
p.blocco((.028, L_ - .2, .72), "verniciato", T((0, c, .60)), .008); [p.blocco((.040, .035, .62), "verniciato", T((0, .19 + .11 * k, .60)), .012) for k in range(7)]
for s in (-1, 1): p.blocco((.006, L_ - .06, .20), "acciaio", T((s * .026, c, .13)), .002); [p.bullone(.008, T((s * .030, y, z)) @ giro(s * 90, 'Y'), "metallo") for y in (.07, c, L_ - .07) for z in (.05, .21)]
# Il vetro e un vano aperto con la rete dentro: la luce dell'officina ci passa davvero.
z0, z1, y0, y1 = 1.10, A_ - .11, .11, L_ - .11
for k in range(19): y = y0 + (y1 - y0) * (k + .5) / 19; p.blocco((.0035, .0035, z1 - z0), "metallo", T((0, y, (z0 + z1) / 2)), .0008)
for k in range(20): z = z0 + (z1 - z0) * (k + .5) / 20; p.blocco((.0035, y1 - y0, .0035), "metallo", T((0, c, z)), .0008)
for y in (y0, y1): p.blocco((.052, .018, z1 - z0), "gomma", T((0, y, (z0 + z1) / 2)), .005)
for z in (z0, z1): p.blocco((.052, y1 - y0, .018), "gomma", T((0, c, z)), .005)
# Maniglione da spingere, dal lato della bussola, e maniglia dall'altro.
p.tornito([(.017, -.38), (.017, .38)], "rosso", 20, T((-.085, c, 1.03)) @ Y); [p.blocco((.10, .055, .075), "scuro", T((-.055, y, 1.03)), .012) for y in (c - .39, c + .39)]
p.tornito([(.014, -.16), (.014, .16)], "acciaio", 16, T((.075, L_ - .09, 1.08))); [p.blocco((.06, .022, .022), "acciaio", T((.045, L_ - .09, 1.08 + s * .13)), .005) for s in (-1, 1)]
p.blocco((.055, .24, .07), "scuro", T((-.045, .22, A_ - .06)), .012); p.blocco((.016, .42, .02), "acciaio", T((-.085, .38, A_ - .02)) @ giro(12), .004); [p.tornito([(.016, -.06), (.016, .06)], "acciaio", 14, T((0, -.004, z))) for z in (.25, 1.05, 1.88)]
fatti(p.salva(1))
if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_shadows = True; d.show_backface_culling = True
    scena.render.resolution_x, scena.render.resolution_y = 960, 540; pezzi[0].location = (0, 0, 0); pezzi[1].location = (0, -VANO + .01, 0)
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(cam); scena.camera = cam
    for k, (da, a, mm, g) in enumerate((((-1.25, .02, 1.62), (0, 0, 1.4), 18, 0), ((-.95, 0, 1.62), (3, 0, 1.4), 18, -70), ((3, -1.8, 1.7), (-.5, 0, 1.2), 26, -35))):
        pezzi[1].rotation_euler = (0, 0, math.radians(g)); cam.data.lens = mm; cam.location = da; cam.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"ingr_{k}.png"); bpy.ops.render.render(write_still=True)
