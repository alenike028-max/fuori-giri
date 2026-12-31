"""I pezzi del raffreddamento: i passaggi allagati attorno ai cilindri, la vaschetta, il termostato.

blender -b --factory-startup -P crea_raffr.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il corridoio corre lungo X, largo 8 e alto 9.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

MEZZA, ALTO = 4.0, 9.0
caso = random.Random(21); pezzi = []; X = giro(90, 'Y')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
_grumo = grumo; _quanti = [0]
def grumo(p, m, dove, r, scala=(1, 1, .4), storto=.16):
    _quanti[0] += 1; _grumo(p, m, dove @ giro(caso.uniform(0, 360)), r, scala, _quanti[0], storto * 2.4, 3)

# Parete grezza di fonderia: ondulata dalla sabbia dell'anima, con le croste di calcare. Guarda verso -Y; combacia ogni quattro metri.
for n in range(2):
    p = Pezzo(f"raffr_parete_{n}"); bm = bmesh.new(); nx, nz = 32, 60
    def fuori(x, z): a = math.pi * x / 2; w = math.cos(a / 2) ** 2; return MEZZA + .10 * math.sin(1.1 * z) + .06 * math.sin(2 * a + 2.1 * z) + w * (.16 * math.sin(a + 1 + 2 * n) * math.sin(1.3 * z + n) + .05 * math.sin(3 * a - 4.7 * z + n)) - .5 * max(0, 1 - z / .9) ** 2 - .5 * max(0, 1 - (ALTO - z) / .9) ** 2
    V = [[bm.verts.new((4 * i / nx - 2, fuori(4 * i / nx - 2, ALTO * j / nz), ALTO * j / nz)) for j in range(nz + 1)] for i in range(nx + 1)]
    for i in range(nx):
        for j in range(nz): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))  # guarda dentro il corridoio
    p.unisci(bm, "ghisa")
    for k in range(170):
        x, z = caso.uniform(-1.8, 1.8), ALTO * caso.random() ** 2.2; grumo(p, "pietra" if k % 9 else "brina", T((x, fuori(x, z) + .02, z)) @ giro(90, 'X'), .025 + .17 * caso.random() ** 4, (1.3, 1, .45))
    # La ruggine cola: parte da un punto e scende assottigliandosi.
    for k in range(17):
        x, z = caso.uniform(-1.8, 1.8), caso.uniform(2.2, ALTO - .6); l = caso.uniform(.8, 2.6); r = caso.uniform(.05, .16)
        for q in range(9): zz = z - l * q / 8; grumo(p, "foglia", T((x + .05 * math.sin(q * 1.7 + k), fuori(x, zz) + .015, zz)) @ giro(90, 'X'), r * (1 - .085 * q), (.8, 1.9, .22))
    fatto(p)
# Canna: la schiena di un cilindro che sporge nel corridoio, con i segni del tornio e la ruggine a colature.
p = Pezzo("raffr_canna"); prof = [(3.2, 0)]
for k in range(18): z = .3 + .48 * k; prof += [(3.2, z), (3.16, z + .05), (3.16, z + .10), (3.2, z + .15)]
p.tornito(prof + [(3.2, ALTO)], "ghisa", 96); p.tornito([(3.2, .0), (3.55, .0), (3.45, .25), (3.2, .5)], "ghisa", 96); p.tornito([(3.2, ALTO - .5), (3.45, ALTO - .25), (3.55, ALTO)], "ghisa", 96)
for k in range(60): g, z = caso.uniform(0, 6.28), ALTO * caso.random(); grumo(p, "pietra", T((3.18 * math.cos(g), 3.18 * math.sin(g), z)) @ giro(math.degrees(g)) @ giro(90, 'Y'), .04 + .18 * caso.random() ** 3, (2.0, .8, .22))
fatto(p)
# Fondo e volta, quattro per otto.
p = Pezzo("raffr_fondo"); p.blocco((4.0, 9.0, .6), "ghisa", T((0, 0, -.3)), .02)
for k in range(210): x = caso.uniform(-1.9, 1.9); y = 3.9 * math.copysign(caso.random() ** .55, caso.uniform(-1, 1)); grumo(p, caso.choice(("pietra",) * 7 + ("scuro", "scuro", "brina")), T((x, y, 0)), .025 + .20 * caso.random() ** 4, (1.4, 1.1, .42))  # si ferma contro le pareti
fatto(p)
p = Pezzo("raffr_volta"); p.blocco((4.0, 9.0, .7), "ghisa", T((0, 0, ALTO + .35)), .02); taglia(p, raggio=1.1, alto=3, dove=T((0, 0, ALTO + .4)))
p.tornito([(1.1, ALTO - .12), (1.4, ALTO - .12), (1.5, ALTO + .02), (1.1, ALTO + .7)], "acciaio", 64)
fatto(p)
# Ripiano: una mensola della fusione su cui salire.
p = Pezzo("raffr_ripiano"); p.blocco((3.4, 2.6, .5), "ghisa", T((0, 0, -.25)), .16); lungo_x(p, [(1.3, -.1), (1.3, -2.2), (1.1, -2.1), (-.9, -.45), (-.9, -.1)], "ghisa", -.35, .35)
for k in range(14): grumo(p, "brina", T((caso.uniform(-1.5, 1.5), caso.uniform(-1.1, 1.1), 0)), caso.uniform(.06, .22), (1.4, 1.1, .2))
fatto(p)
# Tappo a scodella: chiude i fori di fonderia; quando arrugginisce, piange. E la guarnizione che ci si preme sopra.
p = Pezzo("raffr_tappo"); p.tornito([(0, -.10), (.62, -.10), (.74, -.04), (.80, .12), (.88, .14), (.94, .08), (.94, -.2)], "ottone", 64); p.tornito([(.94, -.2), (.94, .06), (1.2, .10), (1.3, 0), (1.3, -.2)], "ghisa", 64)
for k in range(24): g = caso.uniform(0, 6.28); r = caso.uniform(.75, 1.2); grumo(p, "pietra", T((r * math.cos(g), r * math.sin(g), .08)), caso.uniform(.05, .16), (1, 1, .5))
fatto(p, 1.0)
# Manicotto: tubo di gomma con la fascetta a vite, quattro metri.
p = Pezzo("raffr_manicotto"); PR = [(3.7, -2.0)]
for k in range(8): x = -1.75 + .5 * k; PR += [(3.7, x - .1), (3.62, x), (3.62, x + .15), (3.7, x + .25)]
p.tornito(PR + [(3.7, 2.0), (4.1, 2.0), (4.1, -2.0)], "gomma", 96, X, chiuso=True); fatto(p)
p = Pezzo("raffr_fascetta"); p.tornito([(3.7, -.35), (3.52, -.35), (3.48, -.28), (3.48, .28), (3.52, .35), (3.7, .35)], "acciaio", 96, X, chiuso=True)
for k in range(48): g = 2 * math.pi * k / 48; p.blocco((.34, .16, .03), "scuro", T((0, 3.47 * math.sin(g), 3.47 * math.cos(g))) @ giro(-math.degrees(g), 'X') @ giro(14), .008)
fatto(p)

# Vaschetta: plastica bianca, costole, il segno del massimo e il collo filettato in alto. Moduli di quattro metri.
p = Pezzo("raffr_vasca"); lungo_x(p, [(7.0, -.4), (6.6, .1), (6.8, .6), (6.9, 9.0), (6.4, 10.4), (5.4, 11.0), (5.4, 11.4), (7.4, 11.4), (7.4, -.4)], "bianco", -2.0, 2.0)
for z in (2.6, 5.2, 7.8): lungo_x(p, [(6.95, z - .22), (6.62, z - .12), (6.62, z + .12), (6.95, z + .22)], "bianco", -2.0, 2.0)
fatto(p)
p = Pezzo("raffr_vasca_volta"); p.blocco((4.0, 14.2, .4), "bianco", T((0, 0, 11.2)), .02); fatto(p)
p = Pezzo("raffr_collo"); p.blocco((8.0, 14.2, .4), "bianco", T((0, 0, 11.2)), .02); taglia(p, raggio=2.3, alto=4, dove=T((0, 0, 11.2)))
p.tornito([(2.3, 10.7), (2.55, 10.7), (2.7, 10.9), (2.7, 14.0), (2.5, 14.1), (2.3, 14.0)], "bianco", 80, chiuso=True)
for k in range(5): p.tornito([(2.3, 11.6 + .45 * k), (2.18, 11.75 + .45 * k), (2.3, 11.9 + .45 * k), (2.4, 11.75 + .45 * k)], "bianco", 80, chiuso=True)
fatto(p)
p = Pezzo("raffr_tappo_vasca"); p.tornito([(0, 0), (2.1, 0), (2.16, .06), (2.16, 2.4), (3.0, 2.45), (3.1, 2.55), (3.1, 3.4), (2.9, 3.6), (0, 3.6)], "azzurro", 80); p.tornito([(2.16, .5), (2.28, .55), (2.30, .7), (2.28, .85), (2.16, .9)], "gomma", 80); fatto(p)

# Termostato: telaio, molla, capsula di cera; il piattello si muove da solo.
p = Pezzo("raffr_termostato"); p.tornito([(4.6, -.35), (4.6, .35), (2.95, .35), (2.75, .15), (2.75, -.15), (2.95, -.35)], "ottone", 96, X, chiuso=True); p.tornito([(3.1, .34), (3.1, .55), (3.5, .55), (3.5, .34)], "gomma", 96, X)
for s in (-1, 1): lungo_x(p, [(s * 2.9, -.3), (s * 2.5, -.3), (s * .5, -.3), (s * .5, .3), (s * 2.5, .3), (s * 2.9, .3)], "acciaio", 2.4, 2.6)
for s in (-1, 1): p.blocco((2.6, .5, .24), "acciaio", T((1.25, s * 2.75, 0)), .05)
p.tornito([(0, 2.2), (.55, 2.2), (.62, 2.3), (.62, 3.6), (.5, 3.8), (0, 3.85)], "rame", 48, X); fatto(p)
p = Pezzo("raffr_piattello"); p.tornito([(0, -.30), (.4, -.30), (.55, -.2), (2.3, -.1), (2.78, .05), (2.80, .16), (2.5, .22), (.4, .3), (.35, 2.2), (0, 2.2)], "ottone", 96, X)
bm = bmesh.new(); n, k0 = 200, 12; file = []
for i in range(n + 1):
    g = 2 * math.pi * 4.5 * i / n; file.append([bm.verts.new((.35 + 1.75 * i / n, (1.2 + .1 * math.cos(2 * math.pi * j / k0)) * math.cos(g), (1.2 + .1 * math.cos(2 * math.pi * j / k0)) * math.sin(g))) for j in range(k0)])
    for j, v in enumerate(file[-1]): v.co.x += .1 * math.sin(2 * math.pi * j / k0)
for a, b in zip(file, file[1:]):
    for j in range(k0): bm.faces.new((a[j], a[(j + 1) % k0], b[(j + 1) % k0], b[j]))
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "acciaio"); fatto(p)
# Una bolla: serve lucida e chiara, piccola e in tanti pezzi.
p = Pezzo("raffr_bolla"); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=2, radius=.5); p.unisci(bm, "ghiaccio", Matrix.Diagonal((1, 1, .8, 1))); fatto(p)
# La superficie dell'acqua vista da sotto e da sopra.
p = Pezzo("raffr_pelo"); bm = bmesh.new(); n = 16
V = [[bm.verts.new((4 * (i / n - .5), 14 * (j / n - .5), .05 * math.sin(2 * math.pi * i / n) * math.cos(6 * math.pi * j / n))) for j in range(n + 1)] for i in range(n + 1)]
for i in range(n):
    for j in range(n): bm.faces.new((V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]))
bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.02); p.unisci(bm, "ghiaccio"); fatto(p)

# Il termometro della vaschetta: dice da lontano quanto manca perche la valvola si apra. Guarda verso -X; la colonna rossa la allunga il gioco.
def cifra(p, testo, alto, dove, m="scuro"):
    c = bpy.data.curves.new("t", "FONT"); c.body, c.size, c.extrude, c.align_x, c.align_y = testo, alto, .008, "CENTER", "CENTER"; f = "C:/Windows/Fonts/arialbd.ttf"; c.font = bpy.data.fonts.load(f, check_existing=True) if os.path.exists(f) else c.font
    o = bpy.data.objects.new("t", c); scena.collection.objects.link(o); bm = bmesh.new(); bm.from_mesh(o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()); p.unisci(bm, m, dove @ giro(-90) @ giro(90, 'X')); bpy.data.objects.remove(o)
p = Pezzo("raffr_termometro"); p.blocco((.16, 2.5, 6.6), "bianco", T((.09, 0, 3.3)), .10); p.blocco((.06, 2.7, 6.8), "acciaio", T((.15, 0, 3.3)), .08); p.blocco((.03, 2.1, .95), "rosso", T((-.005, 0, 5.05 + .30)), .02)
for g in range(20, 111, 2): z = .70 + (g - 20) * .052; p.blocco((.03, .46 if g % 10 == 0 else .24, .030), "scuro", T((-.01, -.42, z)), .004); cifra(p, str(g), .30, T((-.012, -.92, z))) if g % 20 == 0 else None
z = .70 + (88 - 20) * .052; p.blocco((.05, 1.3, .06), "rosso", T((-.03, .52, z)), .01); cifra(p, "APRE", .40, T((-.03, .78, z + .30)), "bianco"); cifra(p, "88\u00b0", .34, T((-.03, .80, z - .26)), "rosso")
p.tornito([(.20, .50), (.24, .50), (.24, 5.75), (.20, 5.80), (0, 5.82)], "ghiaccio", 32, T((-.06, 0, 0))); p.tornito([(0, .06), (.22, .10), (.32, .26), (.32, .42), (.20, .60), (0, .62)], "rosso", 40, T((-.10, 0, 0))); [p.tornito([(.25, z), (.29, z + .02), (.29, z + .10), (.25, z + .12)], "acciaio", 32, T((-.06, 0, 0)), chiuso=True) for z in (.78, 3.1, 5.55)]
[p.bullone(.10, T((.0, y, z)) @ giro(-90, 'Y'), "acciaio") for y in (-1.08, 1.08) for z in (.25, 6.35)]; fatto(p, 1.0)
p = Pezzo("raffr_mercurio"); p.tornito([(0, 0), (.215, 0), (.215, 1), (0, 1)], "rosso", 32); fatto(p, 1.0)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x, y=0, z=0, g=0, gx=0):
        o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g) @ giro(gx, 'X'); o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -500
    for k in range(9):
        x = 2 + 4 * k; metti("raffr_fondo", x); metti("raffr_volta", x)
        for g in (0, 180): metti(f"raffr_parete_{(k + g // 180) % 2}", x, g=g)
    metti("raffr_canna", 10, 5.4); metti("raffr_canna", 20, -5.4); metti("raffr_ripiano", 26, 2.6, 2.4); metti("raffr_ripiano", 30, -2.6, 4.6, 180); metti("raffr_tappo", 14.5, -3.8, 1.5, gx=-90)
    for k in range(5): metti("raffr_vasca", 42 + 4 * k); metti("raffr_vasca", 42 + 4 * k, g=180)
    for x in (42, 46, 58): metti("raffr_vasca_volta", x)
    metti("raffr_collo", 52); metti("raffr_tappo_vasca", 57, 2, 3)
    for k in range(3): metti("raffr_manicotto", 66 + 4 * k, z=3.7)
    metti("raffr_fascetta", 69, z=3.7); metti("raffr_termostato", 78, z=3.7); metti("raffr_piattello", 78, z=3.7)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 300
    for k, (da, a, mm) in enumerate((((1, 1, 1.7), (20, 0, 3.4), 17), ((22, -1, 1.7), (31, 0, 5), 17), ((41, 2, 1.7), (56, 0, 7), 17), ((65, 0, 1.7), (78, 0, 3.8), 20))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"raffr_{k}.png"); bpy.ops.render.render(write_still=True)
