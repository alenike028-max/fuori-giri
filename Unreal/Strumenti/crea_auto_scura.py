"""L'auto della storia: una coupe scura, sobria, con il cofano che si apre. Niente scritte ne pezzi da corsa.

blender -b --factory-startup -P crea_auto_scura.py -- modelli/unreal percorso/scene.gltf [prova.blend]
Da "Generic Sport Coupe Car" di Marcio Meireles (CC BY 4.0), da scaricare in glTF da
https://sketchfab.com/3d-models/generic-sport-coupe-car-820a13c4831c41959ce75e6c2014e882
Crea auto_scura (carrozzeria e vetri), auto_cofano e auto_dentro (interni, vano motore, ruote, con le immagini dell'autore).
"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *  # noqa: E402,F403

NERO, PLASTICA = "auto_nero", "auto_plastica"
COLORI.update({"auto_vernice_scura": (.012, .025, .07), PLASTICA: (.03, .03, .032), "auto_lampada": (.4, .42, .45), "auto_cromo": (.7, .7, .72), NERO: (.02, .02, .02),
               "auto_vetro": (.05, .06, .06), "auto_vetro_faro": (.5, .52, .55), "auto_stop": (.4, .01, .01)})
SPOSTA = -.40  # il motore del gioco sta sotto il cofano
bpy.ops.import_scene.gltf(filepath=os.path.abspath(ARG[1]))
VERSO = T((SPOSTA, 0, 0)) @ giro(-90)  # il muso guarda verso -X
colori = bpy.data.images["car-body_baseColor"] if "car-body_baseColor" in bpy.data.images else next(i for i in bpy.data.images if "car-body" in i.name and "ase" in i.name)
L, H = colori.size; px = np.empty(L * H * 4, np.float32); colori.pixels.foreach_get(px); px = px.reshape(H, L, 4)[..., :3]
NOMI = {"black-metal": NERO, "mirror": "auto_cromo", "Rubber_-_Black": NERO, "wipers": NERO, "Glass_ext": "auto_vetro", "Glass_ext-tinted": "auto_vetro", "Glass_-_Red": "auto_stop", "Glass_-_Red_-_Rough": "auto_stop"}
DENTRO = {"interior": "auto_abitacolo", "media": "auto_schermo", "mechanics": "auto_meccanica", "front-grille-texture": "auto_griglia", "tire-low": "auto_gomma_vera", "wheel-brake-disc": "auto_ruota"}
SCARTA = ("engine_", "filters_", "engine-bay.001", "Icosphere")


def tinta(uv):
    r, g, b = px[int(uv.y % 1 * (H - 1)), int(uv.x % 1 * (L - 1))]
    if r > .12 and g < r * .3: return "auto_vernice_scura"
    return "auto_lampada" if r > .45 else "auto_cromo" if b > .2 and r < .45 and b > r * 1.1 else PLASTICA


fuori, cofano, dentro = bmesh.new(), bmesh.new(), []
nomi = ["auto_vernice_scura", PLASTICA, "auto_lampada", "auto_cromo", NERO, "auto_vetro", "auto_vetro_faro", "auto_stop"]
for o in [o for o in scena.objects if o.type == "MESH"]:
    if any(k in o.name for k in SCARTA): continue
    n = o.data.materials[0].name.split(".")[0]
    if n in DENTRO: dentro.append(o); continue
    bm = bmesh.new(); bm.from_mesh(o.data); uv = bm.loops.layers.uv[0] if bm.loops.layers.uv else None
    for f in bm.faces:
        if n == "car-body": q = tinta(sum((l[uv].uv for l in f.loops), Vector((0, 0))) / len(f.loops))
        else: q = NOMI.get(n, "auto_vetro_faro")
        f.material_index = nomi.index(q)
    bm.transform(VERSO @ o.matrix_world)
    if o.matrix_world.determinant() < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
    for k in list(bm.loops.layers.uv.values()): bm.loops.layers.uv.remove(k)
    t = bpy.data.meshes.new("t"); bm.to_mesh(t); (cofano if o.name.startswith("hood_") else fuori).from_mesh(t); bpy.data.meshes.remove(t)
# Interni, vano motore e griglia restano come li ha fatti l'autore, con le loro immagini.
bpy.ops.object.select_all(action='DESELECT')
for o in dentro:
    o.data = o.data.copy(); o.data.transform(VERSO @ o.matrix_world); o.parent = None; o.matrix_world = Matrix.Identity(4)
    if o.data.uv_layers:
        while len(o.data.uv_layers) > 1: o.data.uv_layers.remove(o.data.uv_layers[-1])
        o.data.uv_layers[0].name = "UVMap"
    for i, mt in enumerate(o.data.materials):
        k = DENTRO[mt.name.split(".")[0]]; COLORI.setdefault(k, (.1, .1, .1)); o.data.materials[i] = mat(k)
    o.select_set(True)
bpy.context.view_layer.objects.active = dentro[0]; bpy.ops.object.join(); od = bpy.context.object; od.name = "auto_dentro"
bpy.ops.export_scene.fbx(filepath=os.path.join(USCITA, "auto_dentro.fbx"), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP')
for o in [o for o in scena.objects if o is not od]: bpy.data.objects.remove(o)


def esporta(nome, bm, cerniera=Vector((0, 0, 0))):
    """Sulla vernice le UV sono la posizione nell'auto in metri: UV0 lunghezza e larghezza, UV1 altezza e lunghezza."""
    me = bpy.data.meshes.new(nome); bm.to_mesh(me)
    for n in nomi: me.materials.append(mat(n))
    uno, due = me.uv_layers.new(name="UVMap"), me.uv_layers.new(name="Posto")
    for p in me.polygons:
        for l in p.loop_indices:
            c = me.vertices[me.loops[l].vertex_index].co; uno.data[l].uv = (c.x, c.y); due.data[l].uv = (c.z, c.x)
    me.transform(T(-cerniera)); o = bpy.data.objects.new(nome, me); scena.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(32))
    m = o.modifiers.new("n", 'WEIGHTED_NORMAL'); m.keep_sharp = True; bpy.ops.object.modifier_apply(modifier="n")
    bpy.ops.export_scene.fbx(filepath=os.path.join(USCITA, nome + ".fbx"), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP')
    o.location = cerniera; print("AUTO", nome, "facce", len(me.polygons), "misure", [round(v, 2) for v in o.dimensions])


CERNIERA = Vector((-.33 + SPOSTA, 0, .95))
esporta("auto_scura", fuori); esporta("auto_cofano", cofano, CERNIERA)
if len(ARG) > 2: bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(ARG[2]))
