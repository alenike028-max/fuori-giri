"""Il ponte sollevatore che regge davvero l'auto (carrelli, bracci telescopici, tamponi) e il fondo dell'auto.

blender -b --factory-startup -P crea_ponte.py -- cartella_uscita [cartella_foto] [statico_vecchio.fbx statico_nuovo.fbx]
Tutto e nella posizione a terra, con l'auto al centro della stanza e il muso verso -X: nel gioco bracci e fondo salgono insieme all'auto.
Con i due file in fondo toglie dalla stanza i bracci di prima, che restavano sul pavimento.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def tubo(p, punti, r, m, lati=14):
    """Un tubo che passa per i punti, con le curve raccordate."""
    v = [Vector(q) for q in punti]; giri = []
    fitti = []
    for i in range(len(v) - 1):
        a, b, c, d = v[max(0, i - 1)], v[i], v[i + 1], v[min(len(v) - 1, i + 2)]
        for k in range(8):
            t = k / 8; fitti.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    fitti.append(v[-1]); bm = bmesh.new(); su = Vector((0, 0, 1))
    for i, q in enumerate(fitti):
        d = (fitti[min(i + 1, len(fitti) - 1)] - fitti[max(0, i - 1)]).normalized(); l = d.cross(su); l = (l if l.length > .05 else d.cross(Vector((0, 1, 0)))).normalized(); n = l.cross(d)
        giri.append([bm.verts.new(q + (l * math.cos(g) + n * math.sin(g)) * r) for g in (2 * math.pi * j / lati for j in range(lati))])
    for A, B in zip(giri, giri[1:]):
        for j in range(lati): bm.faces.new((A[j], A[(j + 1) % lati], B[(j + 1) % lati], B[j]))
    bm.faces.new(giri[0][::-1]); bm.faces.new(giri[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

# ------------------------------------------------------------------ bracci e carrelli
p = Pezzo("garage_ponte")
CX = .10                                                  # le colonne: x .10, y +-1.75, faccia interna a y +-1.62
for s in (-1, 1):
    # il carrello: piastra che scorre nella colonna, costole, cuscinetti di nylon, bulloni
    p.blocco((.27, .05, .86), "azzurro", T((CX, s * 1.585, .50)), .008); p.blocco((.34, .035, .30), "azzurro", T((CX, s * 1.545, .24)), .008)
    for x in (-.115, .115): p.blocco((.022, .10, .80), "azzurro", T((CX + x, s * 1.555, .50)), .005); [p.blocco((.05, .03, .10), "nylon", T((CX + x, s * 1.615, z)), .006) for z in (.16, .84)]
    for z in (.42, .60, .78): p.blocco((.24, .055, .02), "azzurro", T((CX, s * 1.555, z)), .004); [p.bullone(.011, T((CX + x, s * 1.557, z + .07)) @ giro(s * 90, 'X'), "metallo") for x in (-.07, .07)]
    p.blocco((.42, .26, .035), "azzurro", T((CX, s * 1.47, .165)), .008); p.blocco((.42, .26, .035), "azzurro", T((CX, s * 1.47, .045)), .008)   # le due piastre che stringono i perni
    p.blocco((.16, .05, .085), "scuro", T((CX, s * 1.56, .105)), .008)
    # la catena e il tubo dell'olio che salgono nella colonna
    for k in range(16): p.blocco((.012, .016, .026), "acciaio", T((CX - .03, s * 1.622, .94 + .034 * k)) @ giro(90 * (k % 2)), .003)
    tubo(p, [(CX + .06, s * 1.60, .92), (CX + .085, s * 1.585, 1.05), (CX + .07, s * 1.60, 1.2), (CX + .05, s * 1.625, 1.42)], .009, "gomma")
    for d in (-1, 1):
        P, Q = Vector((CX + d * .13, s * 1.45, .105)), Vector((d * .84 - (.03 if d < 0 else 0), s * .80, .105)); v = Q - P; L = v.length; M = T(P) @ giro(math.degrees(math.atan2(v.y, v.x)))
        p.tornito([(0, -.095), (.036, -.095), (.036, .092), (.03, .10), (0, .10)], "acciaio", 24, T(P)); p.tornito([(.052, .078), (.052, .088), (0, .088)], "metallo", 24, T(P))
        p.tornito([(.085, -.040), (.085, .040), (.03, .040), (.03, -.040)], "azzurro", 32, T(P), True)
        for k in range(11): p.blocco((.016, .013, .03), "acciaio", T(P) @ giro(math.degrees(math.atan2(v.y, v.x)) - 180 + (k - 5) * 11) @ T((.088, 0, 0)), .003)   # il settore dentato che blocca il braccio
        p.blocco((L * .60, .115, .080), "azzurro", M @ T((L * .33, 0, 0)), .010); p.blocco((L * .56, .085, .012), "azzurro", M @ T((L * .32, 0, .044)), .003)
        p.blocco((L * .56, .080, .056), "acciaio", M @ T((L * .70, 0, 0)), .007); p.blocco((.022, .128, .092), "azzurro", M @ T((L * .625, 0, 0)), .006)
        for y in (-.052, .052): p.blocco((L * .30, .012, .052), "azzurro", M @ T((L * .17, y * 1.18, -.004)), .003)
        p.bullone(.010, M @ T((L * .56, 0, .050)), "metallo"); p.bullone(.010, M @ T((L * .44, 0, .050)), "metallo")
        for k in range(4): p.blocco((.020, .1165, .0815), "scuro" if k % 2 else "bianco", M @ T((L * .60 - .020 * k - .03, 0, 0)), .0105)       # fasce che segnano la fine del braccio
        # il tampone: vite, ghiera e disco di gomma, che toccano il longherone sotto la porta
        N = T(Q); p.tornito([(.052, -.045), (.052, .040), (.030, .046), (0, .046)], "acciaio", 32, N); p.tornito([(0, .0), (.022, .0)] + [(.022 + (.002 if k % 2 else 0), .05 + .006 * k) for k in range(15)] + [(0, .135)], "metallo", 20, N)
        p.tornito([(.040, .078), (.044, .082), (.044, .094), (.040, .098), (0, .098)], "scuro", 24, N); p.tornito([(.060, .128), (.064, .134), (.064, .140), (0, .140)], "acciaio", 32, N)
        p.tornito([(.058, .138), (.063, .146), (.063, .178), (.057, .186), (.046, .186), (.044, .181), (0, .181)], "gomma", 32, N); [p.blocco((.10, .006, .006), "gomma", N @ giro(60 * k) @ T((0, 0, .184)), .002) for k in range(3)]
# la barra di sincronismo che passa sotto e tiene pari le due colonne resta a terra, nella stanza
pezzi.append(p.salva(1))

# ------------------------------------------------------------------ il fondo dell'auto
p = Pezzo("garage_fondo")
def pannello(x0, x1, y0, y1, z, m="scuro", costole=6):
    p.blocco((x1 - x0, y1 - y0, .012), m, T(((x0 + x1) / 2, (y0 + y1) / 2, z)), .004)
    for k in range(costole): p.blocco(((x1 - x0) * .84, .030, .016), m, T(((x0 + x1) / 2, y0 + (y1 - y0) * (k + .5) / costole, z - .008)), .007)
for s in (-1, 1):
    a, b = sorted((s * .17, s * .78)); pannello(-1.02, .10, a, b, .285); pannello(.14, .98, a, b, .285)
    p.blocco((.04, b - a, .05), "scuro", T((.12, (a + b) / 2, .265)), .01); p.blocco((2.02, .10, .085), "scuro", T((-.02, s * .80, .318)), .02)      # traversa e longherone
    p.blocco((1.98, .010, .040), "scuro", T((-.02, s * .80, .268)), .003); [p.tornito([(.017, 0), (.017, .004), (0, .004)], "metallo", 12, T((-.95 + .1 * k, s * .806, .268)) @ giro(-s * 90, 'X')) for k in range(20)]
    for x in (-.87, .84): p.blocco((.13, .10, .016), "gomma", T((x, s * .80, .283)), .005)                                                          # dove appoggia il ponte
    for x, y in ((-.72, .34), (-.30, .52), (.42, .34), (.72, .55)): p.tornito([(.032, 0), (.032, .008), (.024, .012), (0, .012)], "gomma", 20, T((x, s * y, .279)) @ giro(180, 'X'))   # tappi
    # bracci oscillanti, tiranti, semiasse, ammortizzatore, disco del freno visto da dietro
    for ax in (-1.555, 1.385):
        tubo(p, [(ax - .20, s * .30, .27), (ax - .10, s * .50, .235), (ax, s * .70, .215)], .021, "ghisa"); tubo(p, [(ax + .22, s * .30, .27), (ax + .11, s * .50, .235), (ax, s * .70, .215)], .021, "ghisa")
        p.tornito([(0, -.03), (.034, -.03), (.034, .03), (0, .03)], "scuro", 18, T((ax, s * .70, .215))); tubo(p, [(ax + .13, s * .28, .345), (ax + .14, s * .68, .33)], .010, "acciaio")
        p.tornito([(.034, 0), (.034, .20), (.018, .21), (.018, .33)], "acciaio", 18, T((ax + .03, s * .56, .26)) @ giro(s * 12, 'X')); [p.tornito([(.062, 0), (.070, .008), (.062, .016), (.054, .008)], "scuro", 24, T((ax + .03, s * (.555 - .008 * k), .34 + .034 * k)) @ giro(s * 12, 'X'), True) for k in range(7)]
    tubo(p, [(1.385, s * .15, .36), (1.385, s * .68, .38)], .019, "acciaio"); [p.tornito([(.030 + .012 * (k % 2), .0 + .014 * k) for k in range(8)], "gomma", 18, T((1.385, s * y, .36 + .0375 * (y - .15))) @ giro(-s * 90, 'X')) for y in (.17, .54)]
# tunnel, scarico, albero, differenziale, serbatoio, coppa e cambio
p.blocco((2.0, .022, .15), "alluminio", T((-.02, .165, .345)), .008); p.blocco((2.0, .022, .15), "alluminio", T((-.02, -.165, .345)), .008); p.blocco((2.0, .33, .014), "alluminio", T((-.02, 0, .415)), .005)
for k in range(26): p.blocco((.045, .20, .006), "alluminio", T((-.98 + .077 * k, 0, .406)), .003)
tubo(p, [(-1.12, -.17, .33), (-1.0, -.12, .28), (-.80, -.07, .272), (-.62, -.06, .272)], .030, "ghisa"); p.tornito([(.030, 0), (.068, .05), (.070, .06), (.070, .30), (.068, .31), (.030, .36)], "ghisa", 32, T((-.62, -.06, .285)) @ X)
tubo(p, [(-.27, -.06, .285), (.15, -.05, .285), (.42, -.05, .285)], .030, "ghisa"); p.tornito([(.030, 0), (.075, .02), (.078, .03), (.078, .42), (.075, .43), (.030, .45)], "acciaio", 32, T((.42, -.05, .305)) @ X)
tubo(p, [(.86, -.05, .305), (1.02, -.10, .29), (1.16, -.24, .235), (1.42, -.27, .225), (1.66, -.24, .27), (1.74, -.18, .29)], .030, "ghisa")
p.blocco((.30, 1.02, .17), "acciaio", T((1.90, 0, .30)), .07); [p.blocco((.012, 1.03, .178), "metallo", T((1.90 + x, 0, .30)), .005) for x in (-.09, .09)]
for s in (-1, 1): tubo(p, [(2.02, s * .40, .29), (2.10, s * .43, .285), (2.21, s * .44, .285)], .036, "metallo", 20); [p.blocco((.03, .03, .10), "gomma", T((1.90, s * y, .42)), .008) for y in (.18, .42)]
for x in (-.90, -.18, .30, .92): p.blocco((.026, .09, .07), "gomma", T((x, -.055, .372)), .008); p.tornito([(.036, -.014), (.036, .014)], "metallo", 24, T((x, -.056, .285)) @ X)
tubo(p, [(-.52, .07, .335), (.35, .07, .335), (1.14, .02, .345)], .028, "acciaio", 20); [p.tornito([(0, -.03), (.044, -.03), (.048, 0), (.044, .03), (0, .03)], "ghisa", 16, T((x, .07 - .05 * max(0, x) / 1.14, .335)) @ X) for x in (-.50, .30, 1.12)]
p.tornito([(0, -.17), (.06, -.17), (.10, -.10), (.125, -.03), (.125, .03), (.10, .10), (.06, .17), (0, .17)], "ghisa", 28, T((1.30, 0, .345)) @ Y); p.blocco((.10, .16, .16), "alluminio", T((1.40, 0, .345)), .03); [p.bullone(.010, T((1.452, .06 * math.cos(g), .345 + .06 * math.sin(g))) @ X, "metallo") for g in (k * math.pi / 4 for k in range(8))]
p.blocco((.30, 1.10, .11), "scuro", T((.98, 0, .335)), .04) ; p.blocco((.05, .03, .02), "acciaio", T((.98, .30, .278)), .005); [p.blocco((.34, .03, .006), "acciaio", T((.98, y, .278)), .002) for y in (-.40, .40)]
p.blocco((.62, .34, .15), "alluminio", T((-1.42, 0, .285)), .04); [p.blocco((.56, .010, .03), "alluminio", T((-1.42, -.12 + .04 * k, .205)), .003) for k in range(7)]; p.bullone(.013, T((-1.20, .08, .212)) @ giro(180, 'X'), "ottone")
p.tornito([(.19, 0), (.19, .04), (.15, .12), (.11, .30), (.085, .56), (.07, .60), (0, .60)], "alluminio", 32, T((-1.10, 0, .39)) @ X); [p.blocco((.05, .01, .05), "alluminio", T((-.95, .15 * math.cos(g), .39 + .15 * math.sin(g))) @ giro(math.degrees(g), 'X'), .003) for g in (k * math.pi / 5 for k in range(10))]
p.blocco((.12, 1.0, .06), "ghisa", T((-1.60, 0, .245)), .015); p.blocco((.10, .92, .05), "ghisa", T((1.58, 0, .285)), .015)
for y, r in ((.135, .0045), (.147, .0035), (-.150, .0045)): tubo(p, [(-1.05, y, .31), (-.6, y, .276), (0, y * 1.02, .276), (.7, y, .276), (1.05, y, .30)], r, "rame" if r > .004 else "nylon", 8)
pezzi.append(p.salva(1))

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_shadows = True; d.show_backface_culling = True
    scena.render.resolution_x, scena.render.resolution_y = 960, 540; cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(cam); scena.camera = cam
    for k, (da, a, mm) in enumerate((((-2.6, -2.9, 1.5), (0, -.3, .2), 26), ((-1.4, -2.6, -.55), (.1, -.1, .3), 24), ((-.55, -1.75, .55), (.12, -1.35, .15), 32))):
        cam.data.lens = mm; cam.location = da; cam.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"ponte_{k}.png"); bpy.ops.render.render(write_still=True)

if len(ARG) > 3:
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for m in list(bpy.data.materials): bpy.data.materials.remove(m)          # se no i nomi si doppiano: ghisa.001
    bpy.ops.import_scene.fbx(filepath=ARG[2]); o = [o for o in bpy.data.objects if o.type == 'MESH'][0]
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    me = o.data; nomi = [m.name for m in me.materials]; bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); prima = len(bm.faces); visti, via = set(), []
    for f in bm.faces:
        if f.index in visti: continue
        pila, isola = [f], []; visti.add(f.index)
        while pila:
            g = pila.pop(); isola.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h.index not in visti: visti.add(h.index); pila.append(h)
        v = [q.co for g in isola for q in g.verts]; a, b = [min(q[i] for q in v) for i in range(3)], [max(q[i] for q in v) for i in range(3)]; m = nomi[isola[0].material_index]
        vicino = abs((a[1] + b[1]) / 2) < 1.62 and abs((a[1] + b[1]) / 2) > .6 and a[0] > -1.1 and b[0] < 1.1
        if vicino and (m == "ghisa" and .1 < a[2] and b[2] < .7 or m == "blu" and .25 < a[2] and b[2] < .45 or m == "gomma" and .3 < a[2] and b[2] < .55): via += isola; print("TOLTO", m, [round(q, 2) for q in a], [round(q, 2) for q in b])
    bmesh.ops.delete(bm, geom=via, context='FACES'); bm.to_mesh(me); print("STATICO facce", prima, "->", len(bm.faces), nomi == [m.name for m in me.materials]); bm.free()
    bpy.ops.export_scene.fbx(filepath=ARG[3], use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP', colors_type='LINEAR')
