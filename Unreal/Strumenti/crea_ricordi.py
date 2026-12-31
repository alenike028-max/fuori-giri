"""La parete dei ricordi in officina: la mensola con le coppe e il casco, le fotografie, il ritaglio di giornale, il calendario fermo.

blender -b --factory-startup -P crea_ricordi.py -- cartella_uscita [cartella_foto cartella_stampe]
Tutto al suo posto nella stanza (metri, muro a y -5): nel gioco il pezzo va messo nell'origine. Le immagini vengono da crea_ricordi.ps1.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

MURO = -5.0; X, Y = giro(90, 'Y'), giro(90, 'X'); caso = random.Random(4)
def parete(x, z, fuori=0., gira=0.): return T((x, MURO + fuori, z)) @ giro(180) @ giro(90, 'X') @ giro(gira)      # X a destra per chi guarda, Y in alto, Z verso la stanza
p = Pezzo("garage_ricordi"); p.listone = .24

def scritta(testo, alto, m, dove, spesso=.0015, tipo="arialbd.ttf"):
    c = bpy.data.curves.new("t", "FONT"); c.body, c.size, c.extrude, c.align_x, c.align_y, c.resolution_u = testo, alto, spesso, "CENTER", "CENTER", 3; f = os.path.join("C:/Windows/Fonts", tipo); c.font = bpy.data.fonts.load(f, check_existing=True) if os.path.exists(f) else c.font
    o = bpy.data.objects.new("t", c); scena.collection.objects.link(o); me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); bm = bmesh.new(); bm.from_mesh(me); p.unisci(bm, m, dove); bpy.data.objects.remove(o)
def tubo(punti, r, m, lati=12, dove=Matrix.Identity(4)):
    v = [Vector(q) for q in punti]; fitti = []
    for i in range(len(v) - 1):
        a, b, c, d = v[max(0, i - 1)], v[i], v[i + 1], v[min(len(v) - 1, i + 2)]
        for k in range(8): t = k / 8; fitti.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    fitti.append(v[-1]); bm = bmesh.new(); giri = []
    for i, q in enumerate(fitti):
        d = (fitti[min(i + 1, len(fitti) - 1)] - fitti[max(0, i - 1)]).normalized(); l = d.cross(Vector((0, 1, .01))).normalized(); n = l.cross(d); giri.append([bm.verts.new(q + (l * math.cos(g) + n * math.sin(g)) * r) for g in (2 * math.pi * j / lati for j in range(lati))])
    for A, B in zip(giri, giri[1:]):
        for j in range(lati): bm.faces.new((A[j], A[(j + 1) % lati], B[(j + 1) % lati], B[j]))
    bm.faces.new(giri[0][::-1]); bm.faces.new(giri[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m, dove)

# ------------------------------------------------------------------ la mensola
Z = 1.30; piano = Z + .018
p.blocco((1.34, .235, .034), "legno", T((-.95, MURO + .120, Z)), .006); p.blocco((1.34, .012, .050), "legno", T((-.95, MURO + .012, Z + .040)), .004)
for x in (-.42, -.95, -1.48):
    p.blocco((.026, .008, .20), "acciaio", T((x, MURO + .006, Z - .115)), .002); p.blocco((.026, .205, .008), "acciaio", T((x, MURO + .112, Z - .021)), .002); tubo([(x, MURO + .012, Z - .20), (x, MURO + .075, Z - .13), (x, MURO + .19, Z - .03)], .007, "acciaio"); [p.bullone(.006, T((x, MURO + .010, Z - q)) @ giro(-90, 'X'), "metallo") for q in (.06, .19)]

# ------------------------------------------------------------------ le coppe
def coppa(x, y, s, m, base, gira=0.):
    M = T((x, MURO + y, piano)) @ giro(gira) @ Matrix.Scale(s, 4)
    p.blocco((.135, .135, .016), base, M @ T((0, 0, .008)), .003); p.blocco((.116, .116, .085), base, M @ T((0, 0, .058)), .004)
    p.tornito([(.0, .100), (.034, .100), (.040, .104), (.040, .110), (.030, .118), (.016, .130), (.0115, .150), (.0190, .160), (.0195, .166), (.0115, .176), (.0130, .198), (.030, .212), (.052, .232), (.068, .262), (.076, .300), (.080, .345), (.084, .3495), (.0845, .3535), (.080, .355), (.076, .350), (.071, .300), (.063, .266), (.047, .238), (.026, .220), (.0, .214)], m, 56, M)
    for q in (.249, .256): p.tornito([(.0615 + (q - .249) * .6, q), (.0650 + (q - .249) * .6, q + .002), (.0625 + (q - .249) * .6, q + .004)], m, 56, M)
    for l in (-1, 1): tubo([(l * .074, 0, .338), (l * .104, 0, .352), (l * .130, 0, .334), (l * .128, 0, .300), (l * .104, 0, .268), (l * .072, 0, .254), (l * .050, 0, .236)], .0055, m, 12, M); tubo([(l * .128, 0, .334), (l * .143, 0, .348), (l * .136, 0, .362)], .0038, m, 10, M)
    return M
M = coppa(-.50, .118, 1.26, "ottone", "scuro", -9); p.blocco((.094, .0022, .058), "ottone", M @ T((0, .0590, .058)), .001)
for r, (testo, a) in enumerate((("SALITA DEL PASSO", .0088), ("1\u00b0", .024), ("ASSOLUTO", .0088))): scritta(testo, a, "scuro", M @ T((0, .0602, .077 - .019 * r)) @ giro(180) @ giro(90, 'X'), .0004)
coppa(-.735, .100, .62, "metallo", "scuro", 14); coppa(-1.115, .092, .50, "ottone", "legno", -22)
# le medaglie, appese sotto la mensola
for x, nastro, m, g in ((-.655, "rosso", "ottone", 4), (-.735, "azzurro", "metallo", -7)):
    A = T((x, MURO + .232, Z - .012)) @ giro(g, 'Y'); tubo([(0, .002, .004), (0, .014, .004), (0, .016, .014)], .0022, "acciaio", 8, A)
    for l in (-1, 1): p.blocco((.013, .0014, .150), nastro, A @ T((l * .0085, .008 + .0012 * l, -.074)) @ giro(l * 5.5, 'Y'), .0005)
    p.tornito([(.0, -.0022), (.0225, -.0022), (.0240, -.0008), (.0240, .0008), (.0225, .0022), (.019, .0015), (.0, .0015)], m, 40, A @ T((0, .010, -.168)) @ giro(-90, 'X')); p.tornito([(.0040, -.001), (.0056, 0), (.0040, .001), (.0026, 0)], m, 16, A @ T((0, .010, -.1425)) @ giro(90, 'X'), True); scritta("1", .024, m, A @ T((0, .0120, -.168)) @ giro(180) @ giro(90, 'X'), .0006)

# ------------------------------------------------------------------ il casco aperto, blu con la riga gialla
C = T((-1.365, MURO + .150, piano + .128)) @ giro(24); bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=72, v_segments=44, radius=1)
for v in bm.verts: v.co = Vector((v.co.x * .124, v.co.y * .150, v.co.z * (.136 if v.co.z > 0 else .142)))
bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.calc_center_median().z < -.112 or (f.calc_center_median().y > .046 + .10 * max(0, -f.calc_center_median().z - .02) and -.2 < f.calc_center_median().z < .038)], context='FACES'); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
for s in (-1, 1): bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(s * .0165, 0, 0), plane_no=(1, 0, 0), dist=1e-5)      # la riga ha i bordi netti
bordo = [e for e in bm.edges if e.is_boundary]; orlo = [((e.verts[0].co.copy(), e.verts[1].co.copy())) for e in bordo]; riga = bm.copy(); interno = bm.copy(); bmesh.ops.reverse_faces(interno, faces=interno.faces); [setattr(v, 'co', v.co * .93) for v in interno.verts]
bmesh.ops.delete(bm, geom=[f for f in bm.faces if abs(f.calc_center_median().x) < .0165 and f.calc_center_median().z > -.10], context='FACES'); bmesh.ops.delete(riga, geom=[f for f in riga.faces if not (abs(f.calc_center_median().x) < .0165 and f.calc_center_median().z > -.10)], context='FACES'); p.unisci(bm, "blu", C); p.unisci(riga, "giallo", C); p.unisci(interno, "tela", C)
for a, b in orlo: d = b - a; p.tornito([(0, -.0005), (.0048, -.0005), (.0048, d.length + .0005), (0, d.length + .0005)], "gomma", 8, C @ T(a) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4()) if d.length > 1e-5 else None
for l in (-1, 1): p.tornito([(.011, 0), (.011, .004), (.007, .006), (0, .006)], "metallo", 20, C @ T((l * .121, .030, .012)) @ giro(l * 90, 'Y')); tubo([(l * .112, .02, -.085), (l * .106, .055, -.112), (l * .080, .100, -.1195)], .0052, "nylon", 8, C)
bm = bmesh.new(); f1 = []
for i in range(17):
    g = math.radians(-66 + 132 * i / 16); f1.append([bm.verts.new((.121 * math.sin(g) * k, .138 * math.cos(g) * k + q, z)) for k, q, z in ((1.0, .004, .044), (1.05, .050 * math.cos(g), .034), (1.05, .050 * math.cos(g), .031), (1.0, .004, .040))])
for A, B in zip(f1, f1[1:]): [bm.faces.new((A[j], B[j], B[(j + 1) % 4], A[(j + 1) % 4])) for j in range(4)]
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "scuro", C)                                                                             # la visiera

# ------------------------------------------------------------------ quello che sta appeso
def cornice(img, x, z, w, h, legno="legno", largo=.024, gira=0., passe=.022):
    A = parete(x, z, .004, gira); W, H = w + 2 * passe, h + 2 * passe
    p.blocco((W + .01, H + .01, .006), "scuro", A @ T((0, 0, .003)), .001); p.blocco((W, H, .002), "foglio", A @ T((0, 0, .0075)), .0004); p.quadro(img, w, h, A @ T((0, 0, .0092)))
    for s in (-1, 1): p.blocco((W + 2 * largo, largo, .020), legno, A @ T((0, s * (H + largo) / 2, .010)), .004); p.blocco((largo, H, .020), legno, A @ T((s * (W + largo) / 2, 0, .010)), .004)
def puntato(img, x, z, w, h, gira=0., puntine=((0, 1),), col="rosso"):
    A = parete(x, z, .0035, gira); p.blocco((w, h, .0008), "foglio", A, .0002); p.quadro(img, w, h, A @ T((0, 0, .0006)))
    for a, b in puntine: p.tornito([(.0055, 0), (.0035, .002), (.0030, .007), (.0050, .009), (.0045, .0105), (0, .011)], col, 16, A @ T((a * w * .44, b * (h / 2 - .014), .0005)))
cornice("ricordo_vittoria", -.985, 1.985, .470, .349); cornice("ricordo_inaugurazione", -1.500, 2.075, .240, .190, "metallo", .012, 1.6, .012)
puntato("ricordo_giornale", -.455, 1.995, .272, .370, -1.8, ((-1, 1), (1, 1))); puntato("ricordo_notte", -1.500, 1.815, .112, .1326, 4.5, ((0, 1),), "giallo")
# la corona d'alloro della premiazione, secca da anni, infilata nell'angolo della cornice
K = parete(-.735, 2.150, .034, 12)
for i in range(74):
    g = 2 * math.pi * i / 74; f = K @ T((.098 * math.cos(g), .098 * math.sin(g), .004 * (i % 3))) @ giro(math.degrees(g) + 90 + caso.uniform(-26, 26) + (28 if i % 2 else -28)) @ giro(caso.uniform(-24, 24), 'X') @ giro(caso.uniform(-14, 26), 'Y'); bm = bmesh.new(); q = [(-.0, 0, 0), (.016, .0066, .0015), (.034, .0050, .003), (.046, 0, .002), (.034, -.0050, .003), (.016, -.0066, .0015)]; c = [bm.verts.new((x, 0, -.0015 + .001 * (x > .03))) for x in (.016, .034)]; v = [bm.verts.new(a) for a in q]
    for a in ((v[0], c[0], v[1]), (v[1], c[0], c[1], v[2]), (v[2], c[1], v[3]), (v[3], c[1], v[4]), (v[4], c[1], c[0], v[5]), (v[5], c[0], v[0])): bm.faces.new(a)
    p.unisci(bm, "foglia", f)
    if i % 11 == 0: p.tornito([(0, -.0035), (.003, -.002), (.0035, 0), (.003, .002), (0, .0035)], "ghisa", 8, f @ T((.004, .006, .004)))
tubo([(.098 * math.cos(2 * math.pi * i / 20), .098 * math.sin(2 * math.pi * i / 20), 0) for i in range(21)], .0032, "foglia", 6, K)
# il calendario, sul pilastro: due occhielli e un gancio
MURO = -4.822; A = parete(-.0, 1.640, .0045, .8); W, H = .262, .3726; p.blocco((W, H, .004), "foglio", A, .0006); p.quadro("ricordo_calendario", W, H, A @ T((0, 0, .0024))); p.blocco((W + .006, .012, .008), "scuro", A @ T((0, H / 2, .001)), .002); tubo([(-.03, H / 2 + .004, .002), (0, H / 2 + .024, .002), (.03, H / 2 + .004, .002)], .0012, "acciaio", 6, A); p.tornito([(.004, 0), (.003, .012), (.0055, .013), (0, .015)], "acciaio", 12, A @ T((0, H / 2 + .023, -.002)))
o = p.salva(1)

if len(ARG) > 1:
    for m in o.data.materials:
        f = os.path.abspath(os.path.join(ARG[2], m.name + ".jpg")) if len(ARG) > 2 else ""
        if os.path.exists(f): m.use_nodes = True; n = m.node_tree.nodes.new("ShaderNodeTexImage"); n.image = bpy.data.images.load(f); m.node_tree.nodes.active = n
    for o_ in ("sfondo",): bpy.ops.mesh.primitive_plane_add(size=6, location=(-1, -5.0005, 1.6), rotation=(math.radians(-90), 0, 0)); bpy.context.object.data.materials.append(mat("foglio"))
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'TEXTURE'; d.show_cavity = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 860; cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(cam); scena.camera = cam; cam.data.clip_start = .02
    for k, (da, a, mm) in enumerate((((-1.0, -2.75, 1.66), (-.92, -5, 1.72), 34), ((-.75, -4.25, 1.62), (-.86, -5, 1.45), 30), ((-1.30, -4.35, 1.60), (-1.36, -5, 1.50), 40))):
        cam.data.lens = mm; cam.location = da; cam.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.abspath(os.path.join(ARG[1], f"parete_{k}.png")); bpy.ops.render.render(write_still=True)
