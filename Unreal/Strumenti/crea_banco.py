"""I pezzi del banco di tre anni fa, visto da chi e alto quattro centimetri, e l'Elia di allora diviso in corpo, testa e braccia.

blender -b --factory-startup -P crea_banco.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il piano sta a quota zero. L'Elia di allora viene da vera_elia_banco.fbx (MakeHuman, CC0), a grandezza vera.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(2100); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def cavo(p, punti, r, m, lati=14):
    bm = bmesh.new(); giri = []
    for i, q in enumerate(punti):
        d = (Vector(punti[min(i + 1, len(punti) - 1)]) - Vector(punti[max(i - 1, 0)])).normalized(); a = d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))).normalized(); b = d.cross(a)
        giri.append([bm.verts.new(Vector(q) + (a * math.cos(2 * math.pi * k / lati) + b * math.sin(2 * math.pi * k / lati)) * r) for k in range(lati)])
    for u, v in zip(giri, giri[1:]):
        for k in range(lati): bm.faces.new((u[k], u[(k + 1) % lati], v[(k + 1) % lati], v[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

# Il piano: listoni consumati, graffi, viti affogate. Due versioni da otto metri.
for n in (0, 1):
    p = Pezzo(f"banco_piano_{n}"); p.listone = 2.5
    for k in range(9): p.blocco((7.98, 2.46, 1.6), "legno", T((0, -10 + 2.5 * k, -.8 - caso.uniform(0, .025))), .05)
    for k in range(26): p.blocco((caso.uniform(.5, 2.6), caso.uniform(.012, .04), .012), "scuro", T((caso.uniform(-2.6, 2.6), caso.uniform(-10, 10), -.004)) @ giro(caso.uniform(-35, 35)), .004)
    for k in range(5): p.tornito([(.0, -.05), (.30, -.05), (.34, .01), (.40, -.01), (.42, -.05)], "acciaio", 28, T((caso.uniform(-3, 3), -10 + 2.5 * caso.randrange(9), 0)))
    for k in range(3): r = caso.uniform(.5, 1.1); p.tornito([(0, .004), (r, .004), (r + .05, -.03)], "olio", 40, T((caso.uniform(-2.4, 2.4), caso.uniform(-9, 9), 0)))
    fatto(p)
p = Pezzo("banco_bordo"); p.blocco((8.0, .7, 2.6), "acciaio", T((0, 11.6, -1.0)), .08); [p.bullone(.22, T((x, 11.97, -.6)) @ giro(-90, 'X'), "ottone") for x in (-3, 0, 3)]; fatto(p)
# La custodia della dinamometrica: fondo, coperchio (perno sul lato lungo +Y), i due scatti da premere.
p = Pezzo("banco_custodia"); L, W = 15.0, 5.4
for a, b, c, d in ((L, .3, 0, -W / 2 + .15), (L, .3, 0, W / 2 - .15)): p.blocco((a, b, 1.5), "plastica", T((c, d, .75)), .1)
for s in (-1, 1): p.blocco((.3, W, 1.5), "plastica", T((s * (L / 2 - .15), 0, .75)), .1)
for x in range(-6, 7, 2): [p.blocco((.22, .14, 1.2), "plastica", T((x + .5, s * (W / 2 + .03), .70)), .05) for s in (-1, 1)]     # costole
for x in (-5.2, 5.2):                                                                                     # chiusure a leva e cerniere
    p.blocco((1.1, .16, .8), "acciaio", T((x, -W / 2 - .10, 1.05)), .05); p.blocco((.8, .14, .5), "verniciato", T((x, -W / 2 - .20, .90)) @ giro(12, 'X'), .05); [p.bullone(.07, T((x + s * .42, -W / 2 - .19, 1.32)) @ giro(90, 'X'), "acciaio") for s in (-1, 1)]
    p.blocco((1.3, .10, .7), "acciaio", T((x, W / 2 + .06, 1.05)), .03); p.tornito([(0, -.7), (.13, -.7), (.13, .7), (0, .7)], "acciaio", 20, T((x, W / 2 + .12, 1.46)) @ Y); [p.bullone(.07, T((x + s * .45, W / 2 + .12, .92)) @ giro(-90, 'X'), "acciaio") for s in (-1, 1)]
cavo(p, [(-1.6, -W / 2 - .1, .75), (-1.55, -W / 2 - .55, .75), (-1.1, -W / 2 - .75, .75), (1.1, -W / 2 - .75, .75), (1.55, -W / 2 - .55, .75), (1.6, -W / 2 - .1, .75)], .15, "gomma", 16)
for x in (-L / 2, L / 2): [p.tornito([(0, -.02), (.34, -.02), (.36, .06), (.36, 1.44), (.34, 1.5), (0, 1.5)], "plastica", 24, T((x * .985, s * W / 2 * .96, 0))) for s in (-1, 1)]
p.blocco((2.6, .04, .62), "foglio", T((2.9, W / 2 + .02, .72)), .01); [p.blocco((l, .02, .05), "scuro", T((1.75 + l / 2, W / 2 + .045, .92 - .13 * k)), .004) for k, l in enumerate((1.6, 2.1, 1.2, 1.9))]
p.blocco((L - .4, W - .4, .8), "gomma", T((0, 0, .4)), .04); p.tornito([(.42, -5.6), (.42, -2.0), (.30, -1.9), (.30, 4.4), (.5, 4.5), (.5, 5.0), (0, 5.05)], "acciaio", 40, T((0, 0, 1.0)) @ X); p.tornito([(0, -6.6), (.5, -6.6), (.55, -6.4), (.55, -3.6), (.42, -3.5)], "rosso", 40, T((0, 0, 1.0)) @ X)
for k in range(9): p.tornito([(.55, 0), (.60, .04), (.60, .12), (.55, .16)], "nylon", 40, T((-6.2 + .3 * k, 0, 1.0)) @ X)
p.tornito([(0, -.45), (.95, -.45), (1.0, -.3), (1.0, .3), (.95, .45), (0, .45)], "acciaio", 48, T((5.6, 0, 1.0))); p.blocco((.5, .5, .5), "acciaio", T((5.6, 0, 1.6)), .04)
for k in range(24): p.blocco((.03, .012 + .1 * (k % 4 == 0), .02), "luce", T((-1.7 + .1 * k, 0, 1.425)), .003)
fatto(p)
p = Pezzo("banco_coperchio"); p.blocco((L, W, .35), "plastica", T((0, -W / 2, .17)), .14)
for k in range(7): p.blocco((.3, W - .8, .10), "plastica", T((-6 + 2 * k, -W / 2, .38)), .04)
p.blocco((3.2, 1.2, .06), "rosso", T((0, -W / 2, .44)), .02); p.blocco((3.4, .5, .6), "plastica", T((0, -W - .2, .1)), .12); fatto(p)
p = Pezzo("banco_scatto"); p.tornito([(0, .12), (.75, .12), (.85, .06), (.85, -.3)], "ottone", 56); p.tornito([(1.0, -.02), (1.0, .05), (1.2, .05), (1.28, -.02)], "scuro", 56)
for k in range(5): p.blocco((1.1, .05, .02), "scuro", T((0, -.4 + .2 * k, .125)), .006)
fatto(p, 1)
# Il righello d'acciaio che fa da altalena, e il dado su cui sta in bilico.
p = Pezzo("banco_righello"); p.blocco((2.0, 10.4, .07), "alluminio", smusso=.02)
for k in range(101): p.blocco((.55 if k % 10 == 0 else .38 if k % 5 == 0 else .24, .014, .008), "scuro", T((-.98 + (.55 if k % 10 == 0 else .38 if k % 5 == 0 else .24) / 2, -5 + .1 * k, .036)), .002)
p.tornito([(.24, -.05), (.24, .05)], "scuro", 24, T((.5, 4.8, 0))); fatto(p, 1)
p = Pezzo("banco_dado"); p.tornito([(.62, -1.2), (1.25, -1.2), (1.38, -1.05), (1.38, 1.05), (1.25, 1.2), (.62, 1.2)], "acciaio", 6, X, chiuso=True); p.tornito([(.62 + .05 * (i % 2), -1.15 + .1 * i) for i in range(24)], "scuro", 32, X); fatto(p, 1)
# Il catalogo dei ricambi: un muro di carta.
p = Pezzo("banco_catalogo"); p.blocco((8.6, 21.4, .16), "rosso", T((0, 0, 4.22)), .05); p.blocco((8.6, 21.4, .16), "rosso", T((0, 0, .08)), .05); p.blocco((.16, 21.4, 4.2), "rosso", T((4.25, 0, 2.15)), .05)
for k in range(66): p.blocco((8.3 + caso.uniform(-.05, .05), 21.0 + caso.uniform(-.08, .08), .058), "foglio" if k % 7 else "carta", T((-.05, 0, .20 + .06 * k)), .004)
for k in range(4): p.blocco((.9, .5, .03), ("azzurro", "rosso", "ottone", "foglia")[k], T((-4.4, -7 + 4 * k, 1.2 + .7 * k)), .005)
fatto(p)
# Cose sul banco.
p = Pezzo("banco_tazza"); p.tornito([(0, .15), (1.7, .15), (1.75, 0), (1.85, 0), (2.0, .3), (2.05, 4.3), (1.98, 4.4), (1.88, 4.3), (1.82, .5), (0, .4)], "bianco", 72); p.tornito([(0, 3.1), (1.83, 3.1), (1.84, 3.05)], "olio", 72); cavo(p, [(1.95 + 1.3 * math.sin(a), 0, 2.3 - 1.2 * math.cos(a)) for a in [math.pi * i / 18 for i in range(19)]], .24, "bianco"); fatto(p)
p = Pezzo("banco_matita"); p.tornito([(0, -5.4), (.07, -5.2), (.32, -4.5), (.34, -4.45)], "carta", 6, X); p.tornito([(.34, -4.45), (.34, 3.9)], "rosso", 6, X); p.tornito([(.34, 3.9), (.36, 3.95), (.36, 4.5), (.33, 4.55), (.33, 5.1), (0, 5.2)], "alluminio", 32, X); fatto(p, 1)
p = Pezzo("banco_pennarello"); p.tornito([(0, -3.2), (.55, -3.2), (.6, -3.1), (.6, 1.4), (.52, 1.5), (.52, 1.6), (.64, 1.62), (.66, 3.5), (.5, 3.9), (0, 3.95)], "ottone", 48, X); p.tornito([(.605, -1.8), (.605, .6)], "bianco", 48, X); fatto(p, 1)
p = Pezzo("banco_scatola"); [p.blocco((a, b, 1.8), "azzurro", T((c, d, .9)), .06) for a, b, c, d in ((4.4, .14, 0, 1.6), (4.4, .14, 0, -1.6), (.14, 3.3, 2.2, 0), (.14, 3.3, -2.2, 0), (.10, 3.2, 0, 0))]; p.blocco((4.3, 3.2, .12), "azzurro", T((0, 0, .06)), .02)
for k in range(44): g = T((caso.uniform(-1.9, 1.9), caso.uniform(-1.3, 1.3), caso.uniform(.3, 1.35))) @ giro(caso.uniform(0, 360)) @ giro(caso.uniform(20, 160), 'X'); p.tornito([(.11, -.5), (.11, .35), (.26, .36), (.26, .52), (0, .54)], "acciaio" if k % 3 else "ottone", 6, g)
fatto(p)
p = Pezzo("banco_scheda"); p.blocco((6.2, 8.8, .03), "foglio", smusso=.008); p.tornito([(.18, .0), (.18, .03), (.26, .03), (.26, .0)], "acciaio", 28, T((0, 4.15, .015))); p.blocco((5.4, .5, .01), "azzurro", T((0, 3.7, .02)), .002)
for k in range(13): [p.blocco((l, .045, .006), "azzurro", T((-2.7 + x + l / 2, 2.7 - .5 * k, .018)), .002) for x, l in ((0, caso.uniform(.8, 1.8)), (2.0, caso.uniform(.6, 1.6)), (3.9, caso.uniform(.3, 1.3)))]
fatto(p)
p = Pezzo("banco_lampada"); p.tornito([(0, 1.6), (.5, 1.6), (.6, 1.4), (.7, .9), (2.3, -1.1), (2.4, -1.15), (2.3, -1.2), (.6, .75), (0, .75)], "rosso", 64); p.tornito([(0, -.7), (.5, -.55), (.62, -.1), (.4, .5), (.3, .8)], "luce", 40); cavo(p, [(0, 0, 1.6), (0, .6, 3.2), (0, 2.4, 6.4), (0, 4.4, 9.0)], .16, "acciaio"); cavo(p, [(.3, 0, 1.6), (.3, .6, 3.2), (.3, 2.4, 6.4), (.3, 4.4, 9.0)], .05, "gomma"); fatto(p)
p = Pezzo("banco_filo"); cavo(p, [(4.0 - .5 * i, .5 * math.sin(.9 * i), .24) for i in range(17)], .24, "gomma", 20)
for k in range(7): a = 60 * k; cavo(p, [(.1 * math.cos(a), .14 * math.sin(a), .26), (.25, .18 * math.cos(a), .42 + .05 * k), (.15 * k - .3, .3 * math.sin(a), .7 + .06 * k)], .035, "rame", 8)
fatto(p, 1)
# Il telefono: base, tastiera, forcella; la cornetta a parte, di traverso.
p = Pezzo("banco_telefono"); lungo_x(p, [(-4.6, 0), (-4.6, 1.0), (-4.2, 1.35), (1.0, 2.7), (1.6, 3.6), (4.2, 3.6), (4.6, 3.2), (4.6, 0)], "rosso", -4.4, 4.4)
for i in range(3):
    for j in range(4): p.blocco((1.0, .85, .3), "bianco", T((-1.5 + 1.5 * i, -3.3 + 1.1 * j, 1.72 + .285 * j)) @ giro(14.5, 'X'), .09)
for s in (-1, 1): p.blocco((.5, 2.2, .7), "scuro", T((s * 2.4, 2.9, 3.85)), .1)
p.blocco((1.2, .3, .16), "luce", T((3.0, -3.6, 1.56)) @ giro(14.5, 'X'), .04); fatto(p)
p = Pezzo("banco_cornetta"); cavo(p, [(-4.2 + .6 * i, 0, .55 + 1.0 * math.sin(math.pi * i / 14)) for i in range(15)], .62, "rosso", 28)
for s in (-1, 1):
    p.tornito([(0, .7), (.9, .65), (1.3, .3), (1.35, -.4), (1.2, -.55), (1.1, -.5), (0, -.45)], "rosso", 56, T((s * 4.3, 0, .35)))
    for a in range(0, 360, 45): p.tornito([(0, -.02), (.11, -.02), (.11, .03), (0, .03)], "nylon", 14, T((s * 4.3 + .6 * math.cos(math.radians(a)), .6 * math.sin(math.radians(a)), -.115)))
cavo(p, [(-5.4 - .035 * i, .32 * math.cos(1.1 * i), -.1 + .32 * math.sin(1.1 * i)) for i in range(120)], .09, "gomma", 8); fatto(p)
# La parete degli attrezzi, in fondo: pannello forato e sagome appese.
p = Pezzo("banco_parete"); p.blocco((8.0, .3, 26), "alluminio", T((0, 0, 11)), .05); [p.bullone(.14, T((x, -.15, z)) @ giro(90, "X"), "acciaio") for x in (-3.75, 3.75) for z in (.8, 7.2, 13.8, 20.4)]; [p.blocco((.10, .10, 26), "alluminio", T((x, -.17, 11)), .03) for x in (-3.96, 3.96)]
for i in range(8):
    for j in range(22): p.tornito([(0, -.02), (.12, -.02), (.12, .01), (0, .01)], "nylon", 10, T((-3.5 + i, -.15, 1.5 + 1.0 * j)) @ giro(90, 'X'))
for k in range(4):  # chiavi combinate, dalla piu grande: occhio a dodici punte, manico incavato, forchetta
    h = 5.5 - .8 * k; q = 1 - .12 * k; g = T((-2.9 + 1.9 * k, -.45, 9.5)); p.blocco((.42 * q, .17, h), "acciaio", g, .06); p.blocco((.20 * q, .19, h * .72), "scuro", g, .03)
    p.tornito([(.40 * q, -.17), (.70 * q, -.17), (.76 * q, -.10), (.76 * q, .10), (.70 * q, .17), (.40 * q, .17)], "acciaio", 12, g @ T((0, 0, h / 2 + .55 * q)) @ Y, chiuso=True)
    p.tornito([(0, -.15), (.66 * q, -.15), (.72 * q, -.08), (.72 * q, .08), (.66 * q, .15), (0, .15)], "acciaio", 32, g @ T((0, 0, -h / 2 - .1)) @ Y); [p.blocco((.26 * q, .28, .95 * q), "acciaio", g @ T((s * .42 * q, 0, -h / 2 - .65 * q)) @ giro(s * -8, 'Y'), .07) for s in (-1, 1)]
    p.tornito([(0, 0), (.06, 0), (.06, .7), (.10, .72), (.10, .8), (0, .8)], "acciaio", 14, g @ T((0, .3, h / 2 + .9 * q)) @ giro(90, 'X'))
fatto(p)

# L'Elia di allora: isole separate dal modello seduto al banco, con il perno dove serve.
def diviso():
    prima = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "modelli", "unreal", "vera_elia_banco.fbx"))
    nuovi = [o for o in bpy.data.objects if o not in prima]; o = next(q for q in nuovi if q.type == 'MESH'); me = o.data; me.transform(o.matrix_world); o.parent = None; o.matrix_world = Matrix.Identity(4)
    par = list(range(len(me.vertices)))
    def r(a):
        while par[a] != a: par[a] = par[par[a]]; a = par[a]
        return a
    for e in me.edges: par[r(e.vertices[0])] = r(e.vertices[1])
    g = {}
    for v in me.vertices: g.setdefault(r(v.index), []).append(v.co)
    def parte(L):
        z0, z1, y0, y1, x1 = min(c.z for c in L), max(c.z for c in L), min(c.y for c in L), max(c.y for c in L), max(c.x for c in L)
        if z0 > 1.36: return "testa"
        if x1 > .35 and z0 > .9: return "destro" if y1 < 0 else "sinistro"
        return "corpo"
    di = {k: parte(L) for k, L in g.items()}; perni = {"corpo": Vector((0, 0, 0)), "testa": Vector((.09, 0, 1.45))}
    for lato in ("destro", "sinistro"): L = sorted((c for k, l in g.items() if di[k] == lato for c in l), key=lambda c: c.x)[:60]; perni[lato] = sum(L, Vector()) / len(L)
    for nome in ("corpo", "testa", "destro", "sinistro"):
        q = o.copy(); q.data = me.copy(); scena.collection.objects.link(q); q.name = q.data.name = f"banco_elia_{nome}"; bm = bmesh.new(); bm.from_mesh(q.data); bm.verts.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if di[r(v.index)] != nome], context='VERTS'); bmesh.ops.translate(bm, verts=bm.verts, vec=-perni[nome]); bm.to_mesh(q.data); bm.free()
        bpy.ops.object.select_all(action='DESELECT'); q.select_set(True); bpy.context.view_layer.objects.active = q
        bpy.ops.export_scene.fbx(filepath=os.path.join(ARG[0], q.name + ".fbx"), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP', colors_type='LINEAR')
        print("PERNO", nome, [round(c, 3) for c in perni[nome]], len(q.data.vertices)); q.location = perni[nome]; elia.append((q, perni[nome].copy()))
    for n in nuovi: bpy.data.objects.remove(n)
elia = []; diviso()

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, g=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ giro(g) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for q, c in elia: q.matrix_world = T((23, -23, -41.85)) @ giro(90) @ Matrix.Scale(45, 4) @ T(c)
    for i in range(8): metti(f"banco_piano_{i % 2}", 4 + 8 * i); metti("banco_parete", 4 + 8 * i, 11.4)
    metti("banco_custodia", 16, 5); metti("banco_coperchio", 16, 7.7, 1.5, 0, giro(-75, 'X')); metti("banco_scatto", 7, 0); metti("banco_scatto", 13, -5); metti("banco_dado", 26, 0, 1.2); metti("banco_righello", 26, 0, 2.6); metti("banco_catalogo", 32.6); metti("banco_tazza", 4, 6); metti("banco_matita", 10, -7, .35, 30)
    metti("banco_pennarello", 40, -6, .7, 60); metti("banco_scatola", 43, 5.5); metti("banco_scheda", 45, 0, .02, 90); metti("banco_lampada", 39, 6, 13); metti("banco_telefono", 53, 4); metti("banco_cornetta", 53, 6.5, 4.0); metti("banco_filo", 41, 0)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((1.5, 0, 1.8), (20, 0, 4), 18), ((6, 6, 2), (23, -14, 24), 16), ((22, -3, 2.0), (27, 1, 2.5), 18), ((37.5, 0, 6.0), (53, 3, 2), 20))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"banco_{k}.png"); bpy.ops.render.render(write_still=True)
