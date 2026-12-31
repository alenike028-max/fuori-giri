"""I pezzi delle sospensioni: la molla rossa, l'ammortizzatore, il braccio, le staffe, la ruota che gira, il passaruota infangato.

blender -b --factory-startup -P crea_sospensione.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. L'asse della molla sta in mezzo, il filo comincia a quota .60 e sale di 3.30 a giro.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(2108); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
RAGGIO, FILO, PASSO, GIRI, BASE_Z = 6.2, .62, 3.30, 7.0, .60
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def tubo(p, punti, raggi, m, lati=18):
    bm = bmesh.new(); giri_ = []; a = None
    for i, q in enumerate(punti):
        d = (Vector(punti[min(i + 1, len(punti) - 1)]) - Vector(punti[max(i - 1, 0)])).normalized(); a = (d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))) if a is None else a - d * a.dot(d)).normalized(); b = d.cross(a); r = raggi[i] if isinstance(raggi, (list, tuple)) else raggi
        giri_.append([bm.verts.new(Vector(q) + (a * math.cos(2 * math.pi * k / lati) + b * math.sin(2 * math.pi * k / lati)) * r) for k in range(lati)])
    for u, v in zip(giri_, giri_[1:]):
        for k in range(lati): bm.faces.new((u[k], u[(k + 1) % lati], v[(k + 1) % lati], v[k]))
    bm.faces.new(giri_[0][::-1]); bm.faces.new(giri_[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)
def filo(g): a = math.radians(g); return (RAGGIO * math.cos(-a), RAGGIO * math.sin(-a), BASE_Z - FILO + PASSO * g / 360)  # in Unreal gira in senso orario salendo
# La molla: vernice rossa scheggiata dai sassi, il primo mezzo giro spianato come nelle molle vere, il fango secco sotto.
p = Pezzo("sosp_molla"); n = int(GIRI * 48); tubo(p, [filo(360 * GIRI * i / n) for i in range(n + 1)], [FILO * min(1, .45 + i / 14, .45 + (n - i) / 14) for i in range(n + 1)], "rosso", 20)
for k in range(150):
    g = caso.uniform(10, 360 * GIRI - 10); x, y, z = filo(g); f = caso.uniform(-40, 220); r = .02 + .13 * caso.random() ** 3; v = Vector((x, y, 0)).normalized()
    grumo(p, "pietra" if k % 4 else "scuro", T(Vector((x, y, z)) + v * FILO * .96 * math.cos(math.radians(f)) + Vector((0, 0, -FILO * .96 * abs(math.sin(math.radians(f)))))) @ giro(caso.uniform(0, 360)), r, (1.2, 1, .6), k, .3, 3)
fatto(p)
# Il segno di vernice che ogni molla porta: tre fasce gialle. Sta attorno al filo, sull'asse +X.
p = Pezzo("sosp_riga")
for d0, d1 in ((-9.5, -4.2), (-3.0, 3.0), (4.2, 9.5)): tubo(p, [(RAGGIO * math.cos(math.radians(g)), RAGGIO * math.sin(math.radians(g)), -PASSO * g / 360) for g in [d0 + (d1 - d0) * i / 6 for i in range(7)]], FILO + .012, "giallo", 24)
fatto(p, 1)
# L'ammortizzatore: corpo verniciato con la saldatura, il collare imbullonato, il soffietto di gomma, lo stelo cromato.
p = Pezzo("sosp_corpo"); p.tornito([(0, -9), (2.1, -9), (2.3, -8.7), (2.3, 11.4), (2.5, 11.6), (2.5, 12.3), (2.2, 12.6), (1.2, 12.7), (0, 12.7)], "verniciato", 72); p.tornito([(2.32, 6.2), (2.44, 6.24), (2.44, 6.40), (2.32, 6.44)], "acciaio", 72)
for k in range(2): p.tornito([(2.3, 1.2 + 6.8 * k), (2.75, 1.25 + 6.8 * k), (2.75, 2.35 + 6.8 * k), (2.3, 2.4 + 6.8 * k)], "ghisa", 72); [p.bullone(.24, giro(180 * s + 90) @ T((2.75, 0, 1.8 + 6.8 * k)) @ X, "acciaio") for s in range(2)]
tubo(p, [(2.2 * math.cos(a), -2.2 * math.sin(a) - .35, -6 + 1.1 * i) for i, a in ((i, .9 + .10 * i) for i in range(18))], .16, "gomma", 12); fatto(p)
p = Pezzo("sosp_stelo"); p.tornito([(0, 11), (.92, 11), (.92, 24.6), (0, 24.6)], "metallo", 56); prof = [(1.0, 13.0)]
for k in range(12): z = 13.2 + .52 * k; prof += [(1.75, z + .12), (1.75, z + .24), (1.15, z + .40)]
p.tornito(prof + [(1.0, 19.6)], "gomma", 56); fatto(p)
# In alto: il piattello con la gomma, il duomo con i tre dadi, il foro da cui si passa.
p = Pezzo("sosp_piatto"); p.tornito([(1.0, 23.9), (5.2, 23.9), (5.5, 23.5), (6.9, 23.5), (7.3, 23.8), (7.3, 24.3), (6.4, 24.6), (1.0, 24.7)], "ghisa", 96, chiuso=True); p.tornito([(5.6, 23.42), (6.8, 23.42), (6.8, 23.56), (5.6, 23.56)], "gomma", 96, chiuso=True); fatto(p)
# Il braccio in basso: fusione con le nervature, la boccola di gomma, il perno sferico. Piano a quota zero.
p = Pezzo("sosp_braccio"); p.blocco((9.4, 3.6, .7), "alluminio", T((-9.6, 0, -.36)), .22); [p.blocco((9.2, .34, .5), "alluminio", T((-9.6, s * 1.62, .10)), .12) for s in (-1, 1)]; [p.blocco((.30, 3.0, .10), "alluminio", T((-13.2 + 1.6 * k, 0, .02)), .04) for k in range(5)]
p.tornito([(1.0, -1.7), (1.0, 1.7), (1.55, 1.7), (1.7, 1.4), (1.7, -1.4), (1.55, -1.7)], "gomma", 48, T((-14.6, 0, -.4)) @ Y, chiuso=True); p.tornito([(.0, -2.0), (.9, -2.0), (.9, 2.0), (0, 2.0)], "acciaio", 40, T((-14.6, 0, -.4)) @ Y)
p.tornito([(0, -1.4), (7.2, -1.4), (7.5, -1.1), (7.5, -.5), (6.6, -.25), (5.4, -.20), (2.4, -.3), (0, -.3)], "ghisa", 96)
for k in range(26): grumo(p, "pietra", T((caso.uniform(-13, -5.6), caso.choice((-1.4, 1.4)) + caso.uniform(-.2, .2), .02)), .05 + .22 * caso.random() ** 2, (1.4, 1, .45), k, .3, 3)
fatto(p)
# Una staffa: lamiera piegata, con il tubo del freno che ci passa sotto. Piano a quota zero; +X e verso la molla.
p = Pezzo("sosp_staffa"); p.blocco((3.0, 3.2, .22), "acciaio", T((0, 0, -.11)), .05); p.blocco((.22, 3.2, 1.5), "acciaio", T((-1.42, 0, -.75)), .05); [p.blocco((2.6, .16, .7), "acciaio", T((0, s * 1.5, -.45)), .05) for s in (-1, 1)]; [p.bullone(.15, T((-1.05, y, .0)), "acciaio") for y in (-1.15, 1.15)]
for i in range(6): [p.blocco((.26, .05, .025), "acciaio", T((-.6 + .42 * j, -1.05 + .42 * i, .005)) @ giro(45 if (i + j) % 2 else -45), .01) for j in range(5)]
tubo(p, [(-.4 + .3 * math.sin(k * .5), -2.6 + .4 * k, -.75) for k in range(14)], .17, "gomma", 14); fatto(p)
# Le tre riparazioni, ognuna diversa: la fascetta del tubo, la biella della barra, il dado del duomo.
p = Pezzo("sosp_biella"); p.tornito([(.0, 0), (.42, 0), (.46, .06), (.46, .34), (.40, .42), (0, .42)], "gomma", 40, T((0, 0, 1.15)) @ X); p.tornito([(0, .42), (.24, .42), (.24, .60), (.18, .64), (0, .64)], "acciaio", 6, T((0, 0, 1.15)) @ X); p.tornito([(.10, .64), (.10, .86), (0, .88)], "acciaio", 20, T((0, 0, 1.15)) @ X); tubo(p, [(.2, 0, 1.1), (.2, .05, .2), (.2, .10, -1.6)], .15, "verniciato", 16); fatto(p, 1)
p = Pezzo("sosp_duomo"); p.tornito([(0, 0), (1.5, 0), (1.5, .16), (1.2, .30), (.6, .36), (.6, .5), (0, .5)], "ghisa", 64, X); p.tornito([(0, .5), (.36, .5), (.38, .54), (.38, .84), (.30, .90), (0, .90)], "acciaio", 6, X); p.tornito([(.16, .9), (.16, 1.2), (0, 1.22)], "metallo", 24, X); [p.bullone(.14, X @ giro(120 * k + 30) @ T((1.05, 0, .30)), "ottone") for k in range(3)]; fatto(p, 1)
# La ruota, vista da dentro: gomma con le nervature, canale, dieci razze, il disco del freno. Gira attorno a X.
p = Pezzo("sosp_ruota"); p.tornito([(12.6, -3.2), (13.2, -3.6), (16.5, -4.2), (19.2, -3.9), (20.3, -3.0), (20.6, 0), (20.3, 5), (12.6, 5)], "gomma", 144, X)
for k in range(120): p.blocco((.42, .86, 1.2), "gomma", X @ giro(3 * k) @ T((20.32, 0, -2.2)) @ giro(9), .07); p.blocco((1.5, .12, .10), "gomma", X @ giro(3 * k + 1.5) @ T((18.6, 0, -4.02)) @ giro(12), .03)
for r in (13.9, 16.4, 16.7): p.tornito([(r, -4.0), (r + .07, -4.16), (r + .14, -4.0)], "gomma", 144, X)  # i cordoli sul fianco
p.tornito([(11.6, -3.4), (12.7, -3.6), (12.9, -3.3), (12.7, 4.6), (11.9, 4.6), (11.5, 1.0)], "alluminio", 144, X, chiuso=True)
for k in range(10): p.blocco((9.4, 1.5, .9), "alluminio", X @ giro(36 * k) @ T((7.2, 0, .8)), .3); p.blocco((9.0, .35, 1.4), "alluminio", X @ giro(36 * k) @ T((7.2, 0, .3)), .12)
p.tornito([(0, -.4), (2.6, -.4), (3.0, 0), (3.0, 1.6), (0, 1.6)], "ghisa", 72, X); [p.bullone(.42, X @ giro(72 * k) @ T((1.7, 0, -.4)) @ giro(180, 'X'), "acciaio") for k in range(5)]; fatto(p, 4)
p = Pezzo("sosp_disco"); p.tornito([(4.2, -1.9), (9.6, -1.9), (9.6, -1.5), (4.2, -1.5)], "acciaio", 144, X, chiuso=True); [p.tornito([(4.6 + .5 * k, -1.91), (4.62 + .5 * k, -1.925), (4.64 + .5 * k, -1.91)], "acciaio", 144, X) for k in range(10)]; fatto(p, 4)
# Il passaruota: pannelli di plastica curva con le pieghe, le viti e il fango lanciato dalla ruota.
for v in (0, 1):
    p = Pezzo(f"sosp_passaruota_{v}"); p.blocco((8.05, .3, 8.05), "plastica", T((0, .15, 4)), .06); [p.blocco((.5, .30, 8.0), "plastica", T((x, -.08, 4)), .12) for x in (-2.6, 0, 2.6)]; [p.bullone(.17, T((x, -.02, z)) @ Y, "acciaio") for x in (-3.6, 3.6) for z in (1.2, 6.8)]
    for k in range(120): x, z = caso.uniform(-3.9, 3.9), 8 * caso.random() ** 1.5; grumo(p, "pietra" if k % 3 else "scuro", T((x, -.02, z)) @ Y, .03 + .26 * caso.random() ** 4, (1.0, 1.5, .4), 1000 * v + k, .32, 3)
    fatto(p)
# L'asfalto che corre sotto, con la riga.
p = Pezzo("sosp_asfalto"); p.blocco((60, 24.05, .5), "pietra", T((0, 0, -.25)), .02); p.blocco((2.0, 12, .03), "bianco", T((17, 0, .01)), .01)
for k in range(260): grumo(p, "scuro" if k % 3 else "pietra", T((caso.uniform(-29, 29), caso.uniform(-11.8, 11.8), 0)), caso.uniform(.10, .34), (1.2, 1, .4), k, .3, 2)
fatto(p, 4)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for n in ("sosp_molla", "sosp_corpo", "sosp_stelo", "sosp_piatto", "sosp_braccio"): metti(n)
    metti("sosp_ruota", 15, 0, 3); metti("sosp_disco", 15, 0, 3); [metti("sosp_asfalto", 0, 24 * k, -17) for k in range(-3, 4)]
    for g, n in ((60, 2), (200, 4), (320, 6)):
        z = BASE_Z + PASSO * (n + g / 360); metti("sosp_staffa", 9.0 * math.cos(math.radians(-g)), 9.0 * math.sin(math.radians(-g)), z, giro(180 - g)); metti("sosp_riga", 0, 0, z - 2 * PASSO - FILO, giro(-g))
    for k in range(7): [metti(f"sosp_passaruota_{(k + j) % 2}", 17 * math.cos(math.radians(105 + 25 * k)), 17 * math.sin(math.radians(105 + 25 * k)), 8 * j - 8, giro(105 + 25 * k - 90)) for j in range(4)]
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 600
    for k, (da, a, mm) in enumerate((((-13, .6, 1.8), (2, 0, 7), 18), ((-5.4, 3.2, 10.2), (8, -3, 6), 18), ((-10, 9, 24), (3, 0, 8), 18))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"sosp_{k}.png"); bpy.ops.render.render(write_still=True)
