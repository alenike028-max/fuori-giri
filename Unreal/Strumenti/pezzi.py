"""Attrezzi comuni per modellare i pezzi: forme smussate, bulloni, usura degli spigoli, esportazione."""
import math, os, sys
import bpy, bmesh
from mathutils import Matrix, Vector

ARG = sys.argv[sys.argv.index("--") + 1:]
USCITA = os.path.abspath(ARG[0]); os.makedirs(USCITA, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scena = bpy.context.scene
COLORI = {"metallo": (.55, .57, .6), "ottone": (.75, .5, .2), "scuro": (.12, .12, .14), "rame": (.7, .32, .16), "bianco": (.9, .88, .82), "luce": (1, .9, .7),
          "gomma": (.05, .05, .055), "carta": (.8, .62, .36), "alluminio": (.62, .64, .67), "plastica": (.03, .03, .035), "azzurro": (.05, .22, .5), "ghisa": (.2, .2, .21), "tela": (.45, .42, .36), "rosso": (.5, .05, .03),
          "acciaio": (.6, .61, .63), "nylon": (.04, .04, .045), "acqua": (.05, .07, .08), "pietra": (.3, .26, .22), "foglia": (.35, .17, .05), "olio": (.55, .28, .04), "ghiaccio": (.6, .8, .95), "brina": (.85, .9, .95),
          "legno": (.42, .27, .15), "pelle": (.05, .05, .055), "foglio": (.93, .92, .88), "verniciato": (.07, .08, .09), "giallo": (.80, .50, .02), "blu": (.02, .07, .28), "pelle_grande": (.06, .06, .065), "condensa": (.35, .42, .48), "goccia": (.55, .68, .78), "rosso_plastica": (.48, .03, .02)}

def mat(nome):
    m = bpy.data.materials.get(nome) or bpy.data.materials.new(nome)
    m.diffuse_color = (*COLORI.get(nome, (.8, .76, .66)), 1)
    return m

def usura(me, stretto=.12):
    """Colore dei vertici per i materiali: rosso dove uno spigolo sporge (si consuma), verde dove rientra (si sporca)."""
    bm = bmesh.new(); bm.from_mesh(me); c = bm.loops.layers.color.new("Usura")
    for f in bm.faces:
        piega = [e.calc_face_angle_signed(0) for e in f.edges if len(e.link_faces) == 2]
        q = sum(piega) / max(1, len(piega)) if min(e.calc_length() for e in f.edges) < stretto else 0
        v = (min(1, max(0, q * 3)), min(1, max(0, -q * 3)), 0, 1) if not f.smooth else (0, .12, 0, 1)  # i grumi hanno un colore solo: faccia per faccia si vedrebbero i triangoli
        for l in f.loops: l[c] = v
    bm.to_mesh(me); bm.free()

def pulisci(me, tagliato=False):
    """I tagli lasciano facce sottilissime o doppie, che Unreal rifiuta: si tolgono, e il resto si divide in triangoli."""
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=2e-5) if tagliato else None
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges[:], dist=1e-4 if tagliato else 1e-5)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if tagliato or len(f.verts) > 4])
    viste, via = set(), []
    for f in bm.faces:
        k = frozenset(v.index for v in f.verts)
        if f.calc_area() < (1e-7 if tagliato else 1e-9) or k in viste: via.append(f)
        viste.add(k)
    bmesh.ops.delete(bm, geom=via, context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(me); bm.free(); me.validate(clean_customdata=False)


class Pezzo:
    """Accumula forme in una sola mesh con piu materiali."""
    def __init__(s, nome): s.nome, s.bm, s.mats = nome, bmesh.new(), []
    def indice(s, m):
        if m not in s.mats: s.mats.append(m)
        return s.mats.index(m)
    def unisci(s, bm, m, dove=Matrix.Identity(4)):
        bm.transform(dove); i = s.indice(m)
        for f in bm.faces: f.material_index = i
        t = bpy.data.meshes.new("t"); bm.to_mesh(t); bm.free(); s.bm.from_mesh(t); bpy.data.meshes.remove(t)
    def tornito(s, profilo, m, lati=48, dove=Matrix.Identity(4), chiuso=False):
        """profilo: punti (raggio, altezza) fatti girare attorno a Z."""
        bm = bmesh.new(); file = []
        for r, z in profilo:
            file.append([bm.verts.new((0, 0, z))] if r < 1e-5 else [bm.verts.new((r * math.cos(2 * math.pi * i / lati), r * math.sin(2 * math.pi * i / lati), z)) for i in range(lati)])
        coppie = list(zip(file, file[1:])) + ([(file[-1], file[0])] if chiuso else [])
        for a, b in coppie:
            for i in range(lati):
                j = (i + 1) % lati
                v = [a[i % len(a)], a[j % len(a)], b[j % len(b)], b[i % len(b)]]
                v = list(dict.fromkeys(v))
                if len(v) > 2: bm.faces.new(v)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); s.unisci(bm, m, dove)
    def blocco(s, misure, m, dove=Matrix.Identity(4), smusso=.03):
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1, matrix=Matrix.Diagonal((*misure, 1)))
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(smusso, min(misure) * .45), segments=3, affect='EDGES', profile=.5); s.unisci(bm, m, dove)
    def bullone(s, r, dove, m="ottone"):
        """Testa esagonale smussata con rondella, asse Z verso chi guarda."""
        s.tornito([(0, 0), (r * 1.45, 0), (r * 1.45, r * .14), (r * 1.35, r * .24), (0, r * .24)], "metallo", 24, dove)
        bm = bmesh.new(); bmesh.ops.create_cone(bm, segments=6, cap_ends=True, radius1=r, radius2=r, depth=r * .8, matrix=Matrix.Translation((0, 0, r * .6)))
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=r * .12, segments=2, affect='EDGES', profile=.5); s.unisci(bm, m, dove)
    def quadro(s, immagine, largo, alto, dove):
        """Un rettangolo con un'immagine intera sopra (modelli/superfici/<immagine>.jpg): X a destra, Y in alto, Z verso chi guarda."""
        bm = bmesh.new(); bm.faces.new([bm.verts.new((x * largo / 2, y * alto / 2, 0)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]); s.unisci(bm, immagine, dove)
        s.__dict__.setdefault("quadri", {})[immagine] = (dove.inverted(), largo, alto)
    def salva(s, cubo=4.0):
        me = bpy.data.meshes.new(s.nome); s.bm.to_mesh(me); s.bm.free()
        for m in s.mats: me.materials.append(mat(m))
        pulisci(me, getattr(s, 'tagliato', False))
        usura(me)
        o = bpy.data.objects.new(s.nome, me); scena.collection.objects.link(o)
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
        morbide = [k for f in me.polygons if f.use_smooth for k in f.edge_keys]  # i grumi: mai a facce piatte
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(35))
        if morbide:
            morbide = set(morbide)
            for e in me.edges:
                if e.key in morbide: e.use_edge_sharp = False
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.cube_project(cube_size=cubo, correct_aspect=False, scale_to_bounds=False); bpy.ops.object.mode_set(mode='OBJECT')
        for f in me.polygons:  # le immagini riempiono il loro rettangolo
            q = getattr(s, 'quadri', {}).get(s.mats[f.material_index])
            if q:
                for i in f.loop_indices: v = q[0] @ me.vertices[me.loops[i].vertex_index].co; me.uv_layers[0].data[i].uv = (v.x / q[1] + .5, v.y / q[2] + .5)
        passo = getattr(s, 'listone', 0)  # ogni asse di legno ha la sua venatura
        if passo:
            for f in me.polygons:
                if s.mats[f.material_index] == "legno":
                    k = round((f.center.y + 10) / passo)
                    for i in f.loop_indices: me.uv_layers[0].data[i].uv += Vector((k * .37, k * .61))
        bpy.ops.export_scene.fbx(filepath=os.path.join(USCITA, s.nome + ".fbx"), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP', colors_type='LINEAR')
        print("SALA", s.nome, "facce", len(me.polygons), "misure", [round(x, 2) for x in o.dimensions])
        return o

def grumo(p, m, dove, r, scala=(1, 1, 1), seme=0., ruvido=.34, liscio=4):
    """Un grumo di sporco o di pietra: una palla deformata da un rumore a piu scale, mai a facce piatte."""
    from mathutils import noise
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=liscio, radius=1); o = Vector((seme * 3.17, seme * 1.71, seme * .93))
    for v in bm.verts:
        d = v.co.normalized(); v.co = d * (1 + ruvido * noise.fractal(d * 1.25 + o, 1.0, 2.0, 4) + ruvido * .24 * noise.noise(d * 5.2 + o) + ruvido * .08 * noise.noise(d * 13 + o))
    for f in bm.faces: f.smooth = True  # salva() non ci mette spigoli vivi
    p.unisci(bm, m, dove @ Matrix.Diagonal((r * scala[0], r * scala[1], r * scala[2], 1)))

T = Matrix.Translation
def giro(g, asse='Z'): return Matrix.Rotation(math.radians(g), 4, asse)
def arco(p, r1, r2, z1, z2, da, a, m, passi=16, smusso=.03):
    """Settore di anello, per cornici curve."""
    bm = bmesh.new(); file = []
    s = min(smusso, (z2 - z1) * .4)
    for i in range(passi + 1):
        g = math.radians(da + (a - da) * i / passi); c, n = math.cos(g), math.sin(g)
        file.append([bm.verts.new((r * c, r * n, z)) for r, z in ((r2, z1), (r1 + s, z1), (r1, z1 + s), (r1, z2 - s), (r1 + s, z2), (r2, z2))])
    for A, B in zip(file, file[1:]):
        for j in range(6): bm.faces.new((A[j], B[j], B[(j + 1) % 6], A[(j + 1) % 6]))
    bm.faces.new(file[0]); bm.faces.new(file[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)

def taglia(p, misure=None, dove=Matrix.Identity(4), raggio=None, alto=1):
    """Toglie da quello che c'e gia un blocco o un cilindro."""
    p.tagliato = True
    a = bpy.data.meshes.new("a"); p.bm.to_mesh(a); oa = bpy.data.objects.new("a", a); b = bpy.data.meshes.new("b"); bm = bmesh.new()
    if raggio: bmesh.ops.create_cone(bm, segments=64, cap_ends=True, radius1=raggio, radius2=raggio, depth=alto, matrix=dove)
    else: bmesh.ops.create_cube(bm, size=1, matrix=dove @ Matrix.Diagonal((*misure, 1)))
    bm.to_mesh(b); bm.free(); ob = bpy.data.objects.new("b", b)
    for o in (oa, ob): scena.collection.objects.link(o)
    for m in p.mats: a.materials.append(mat(m))
    k = oa.modifiers.new("k", 'BOOLEAN'); k.operation, k.object, k.solver, k.use_self = 'DIFFERENCE', ob, 'EXACT', True
    v = oa.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); p.bm.free(); p.bm = bmesh.new(); p.bm.from_mesh(v)
    for o in (oa, ob): bpy.data.objects.remove(o)


def lungo_x(p, profilo, m, x0, x1, chiuso=True, dove=Matrix.Identity(4)):
    """Un profilo (y, z) tirato lungo X."""
    bm = bmesh.new(); A, B = ([bm.verts.new((x, y, z)) for y, z in profilo] for x in (x0, x1)); n = len(profilo)
    for i in range(n if chiuso else n - 1): j = (i + 1) % n; bm.faces.new((A[i], A[j], B[j], B[i]))
    if chiuso: bm.faces.new(A); bm.faces.new(B[::-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m, dove)
