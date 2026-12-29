"""Le altre auto del gioco: python auto_altre.py <CarConcept.glb> [cartella foto|-] <OpenMATERIAL-3D/examples>
auto_coupe viene da "Car Concept" di Eric Chadwick / Darmstadt Graphics Group (Khronos, CC BY 4.0), senza loghi.
auto_berlina ("aiSimArcher", aiMotive) e auto_cabrio ("vehicle_example", BMW AG e Persival) vengono da ASAM OpenMATERIAL 3D, licenza MPL 2.0: https://github.com/asam-ev/OpenMATERIAL-3D
Muso verso -X, scala vera, stessi materiali di auto.glb."""
import bpy, bmesh, math, os, sys
from mathutils import Matrix, Vector
QUI = os.path.dirname(os.path.abspath(__file__))
PROP = dict(vernice=((.05, .06, .08), .32, .5, 1), vetro=((.012, .014, .016), .05, 0, .6), nero=((.014, .014, .015), .6, 0, 1), cerchio=((.32, .33, .35), .3, 1, 1), cromo=((.7, .71, .73), .15, 1, 1), gomma=((.016, .016, .017), .85, 0, 1), interno=((.022, .02, .019), .75, 0, 1), lampada=((.8, .85, .9), .1, 0, 1), stop=((.28, .008, .006), .15, 0, 1), freno=((.25, .25, .26), .4, 1, 1), telo=((.10, .12, .15), .7, 0, 1))
ASAM = os.path.abspath(sys.argv[3])
def materiali():
    M = {}
    for n, (c, r, m, a) in PROP.items():
        k = bpy.data.materials.new("auto_" + n); k.use_nodes = True; b = k.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (*c, 1); b.inputs["Roughness"].default_value = r; b.inputs["Metallic"].default_value = m
        if n in ("lampada", "stop"): b.inputs["Emission Color"].default_value = (1, .93, .8, 1) if n == "lampada" else (1, .03, .015, 1); b.inputs["Emission Strength"].default_value = 1
        if a < 1: b.inputs["Alpha"].default_value = a
        if n == "vernice": b.inputs["Coat Weight"].default_value = 1; b.inputs["Coat Roughness"].default_value = .06
        M[n] = k
    return M
def pulisci(): bpy.ops.wm.read_factory_settings(use_empty=True); return materiali()
def oggetto(nome, bm, M, nomi):
    me = bpy.data.meshes.new(nome); bm.to_mesh(me); bm.free(); [me.materials.append(M[n]) for n in nomi]; o = bpy.data.objects.new(nome, me); bpy.context.scene.collection.objects.link(o); return o
def liscia(o, g=38):
    for p in o.data.polygons: p.use_smooth = True
    bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.shade_auto_smooth(angle=math.radians(g))
    for m in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)
def curva(P, x):
    if x <= P[0][0]: return P[0][1]
    for (a, u), (b, v) in zip(P, P[1:]):
        if x <= b: k = (x - a) / (b - a); return u + (v - u) * k
    return P[-1][1]
N = ["vernice", "vetro", "nero", "lampada", "stop", "cromo", "gomma", "cerchio", "interno", "freno"]
def salva(nome, o, tieni=None):
    if tieni: d = o.modifiers.new("d", "DECIMATE"); d.ratio = tieni; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier="d")
    P = [v.co for v in o.data.vertices]; print("AUTO", nome, "facce", len(o.data.polygons), [round(max(p[i] for p in P) - min(p[i] for p in P), 2) for i in range(3)], flush=True)
    bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.ops.export_scene.gltf(filepath=f"{QUI}/{nome}.glb", export_format="GLB", use_selection=True, export_yup=True, export_image_format="NONE", export_animations=False)
    if len(sys.argv) > 2:
        S = bpy.context.scene; S.render.engine = "CYCLES"; S.cycles.samples = 16; S.render.resolution_x, S.render.resolution_y = 640, 360; w = bpy.data.worlds.new("w"); S.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.25, .28, .33, 1)
        for p, e in (((-6, 5, 5), 900), ((-3, -6, 4), 500)): l = bpy.data.objects.new("l", bpy.data.lights.new("l", "AREA")); l.data.energy = e; l.data.size = 3; l.location = p; l.rotation_euler = (-Vector(p)).to_track_quat("-Z", "Y").to_euler(); S.collection.objects.link(l)
        c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); S.collection.objects.link(c); S.camera = c; c.location = (-6.2, 4.6, 1.9); c.data.lens = 34; c.rotation_euler = (Vector((0, 0, .8)) - Vector(c.location)).to_track_quat("-Z", "Y").to_euler(); S.render.filepath = f"{sys.argv[2]}/{nome}.png"; bpy.ops.render.render(write_still=True)
# 1. Coupe
M = pulisci(); bpy.ops.import_scene.gltf(filepath=os.path.abspath(sys.argv[1])); bpy.context.view_layer.update()
MAT = {"Paint 1": "vernice", "Paint 2": "nero", "Glass": "vetro", "Mirror": "cromo", "Headlight": "lampada", "Brakelight": "stop", "Signallight": "stop", "Rim": "cerchio", "Tire": "gomma", "Disc": "freno", "Brake": "freno", "Hardware": "cromo", "Interior": "interno", "Panel": "interno", "Floormat": "interno", "Dashboard": "interno"}
b = bmesh.new(); T = Matrix.Rotation(-math.pi / 2, 4, "Z")
for o in list(bpy.data.objects):
    if o.type != "MESH" or any(k in o.name for k in ("License", "Emblem", "WindshieldWipers", "Pedal", "Gasket")): continue
    me = o.data.copy(); me.transform(T @ o.matrix_world); nomi = [next((v for k, v in MAT.items() if m and m.name.startswith(k)), "nero") for m in me.materials] or ["nero"]
    f = len(b.faces); b.from_mesh(me); b.faces.ensure_lookup_table()
    for q in b.faces[f:]: q.material_index = N.index(nomi[min(q.material_index, len(nomi) - 1)])
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
o = oggetto("auto_coupe", b, M, N); z = sorted(v.co.z for v in o.data.vertices)[40]; o.data.transform(Matrix.Translation((.24, 0, -z)))
for p in o.data.polygons: p.use_smooth = True
salva("auto_coupe", o, .30)
# 2 e 3. Due auto in scala reale, con interni, dalla raccolta ASAM OpenMATERIAL 3D
VERE = {"Paint": "vernice", "CarPaint": "vernice", "Glass": "vetro", "Mirror": "cromo", "Chrome": "cromo", "ReflectiveChrome": "cromo", "Metal": "cerchio", "Rubber": "gomma", "Plastic_Red": "stop", "Plastic_Orange": "stop", "Plastic": "interno", "Tissue": "interno", "Wood": "interno", "Head_Light": "lampada", "Light_Brake": "stop", "Light_Tail": "stop", "Light_Indicator": "stop", "Light_Corner": "vetro", "Light_Reverse": "vetro", "Light_Fog": "vetro", "Light_Day": "lampada", "Light_High": "lampada", "Light_Low": "lampada", "License": "nero"}
for nome, file, tieni in (("auto_berlina", "external_examples/aiSimArcher/aisim_archer.gltf", .42), ("auto_cabrio", "vehicle_example/vehicle_example.gltf", .9)):
    M = pulisci(); bpy.ops.import_scene.gltf(filepath=os.path.join(ASAM, file)); bpy.context.view_layer.update(); b = bmesh.new(); T = Matrix.Rotation(math.pi, 4, "Z")
    for o in list(bpy.data.objects):
        if o.type != "MESH": continue
        me = o.data.copy(); me.transform(T @ o.matrix_world); nomi = [max(((len(k), v) for k, v in VERE.items() if m and m.name.startswith(k)), default=(0, "nero"))[1] for m in me.materials] or ["nero"]; f = len(b.faces); b.from_mesh(me); b.faces.ensure_lookup_table()
        for q in b.faces[f:]: q.material_index = N.index(nomi[min(q.material_index, len(nomi) - 1)])
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    bmesh.ops.remove_doubles(b, verts=b.verts, dist=.0004); o = oggetto(nome, b, M, N); v = [q.co for q in o.data.vertices]; o.data.transform(Matrix.Translation((-(min(q.x for q in v) + max(q.x for q in v)) / 2, 0, -min(q.z for q in v)))); liscia(o); salva(nome, o, tieni)
