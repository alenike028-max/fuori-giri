"""Icona del gioco: la candela su un disco arancio. blender -b --factory-startup -P crea_icona.py -- sala_candela.fbx Application.ico"""
import math, os, struct, sys, tempfile
import bpy
from mathutils import Vector
FBX, ICO = [os.path.abspath(a) for a in sys.argv[sys.argv.index("--") + 1:]][:2]
bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene
bpy.ops.import_scene.fbx(filepath=FBX); o = next(x for x in s.objects if x.type == 'MESH')
def mat(nome, colore, forza=0, met=0, ru=.35):
    m = bpy.data.materials.new(nome); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*colore, 1); b.inputs["Metallic"].default_value = met; b.inputs["Roughness"].default_value = ru
    b.inputs["Emission Color"].default_value = (*colore, 1); b.inputs["Emission Strength"].default_value = forza; return m
for k, sl in enumerate(o.material_slots):
    n = sl.material.name.split(".")[0]
    sl.material = mat("i" + n, {"bianco": (.95, .93, .88), "ottone": (.95, .6, .15), "metallo": (.6, .63, .68)}[n], 0, 0 if n == "bianco" else .6)
o.rotation_mode = 'XYZ'; bpy.context.view_layer.update()
lo = [min((o.matrix_world @ Vector(c))[j] for c in o.bound_box) for j in range(3)]; hi = [max((o.matrix_world @ Vector(c))[j] for c in o.bound_box) for j in range(3)]
C = Vector([(a + b) / 2 for a, b in zip(lo, hi)]); H = hi[2] - lo[2]
v = Vector((0, -1, .25)).normalized()
bpy.ops.mesh.primitive_circle_add(vertices=96, radius=H * .66, fill_type='NGON', location=C - v * H * .9); d = bpy.context.object
d.rotation_euler = v.to_track_quat('Z', 'Y').to_euler(); d.data.materials.append(mat("disco", (.85, .16, .02), .9))
c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); s.collection.objects.link(c); s.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = H * 1.36; c.data.clip_end = 1e5
c.location = C + v * H * 4; c.rotation_euler = v.to_track_quat('Z', 'Y').to_euler()
for e, g in ((3.5, (.9, -.3, .5)), (1.2, (-.4, .8, .2))):
    l = bpy.data.objects.new("l", bpy.data.lights.new("l", 'SUN')); l.data.energy = e; l.rotation_euler = g; s.collection.objects.link(l)
s.render.engine = 'CYCLES'; s.cycles.samples = 48; s.cycles.device = 'CPU'; s.render.film_transparent = True; s.view_settings.view_transform = 'Standard'
s.render.image_settings.file_format = 'PNG'; s.render.image_settings.color_mode = 'RGBA'; dati = []
for L in (256, 64, 48, 32, 16):
    s.render.resolution_x = s.render.resolution_y = L; f = os.path.join(tempfile.gettempdir(), f"icona_{L}.png"); s.render.filepath = f; bpy.ops.render.render(write_still=True); dati.append((L, open(f, "rb").read()))
pos = 6 + 16 * len(dati); testa = struct.pack("<HHH", 0, 1, len(dati)); corpo = b""
for L, p in dati: testa += struct.pack("<BBBBHHII", L % 256, L % 256, 0, 0, 1, 32, len(p), pos + len(corpo)); corpo += p
os.makedirs(os.path.dirname(ICO), exist_ok=True); open(ICO, "wb").write(testa + corpo); open(ICO[:-4] + ".png", "wb").write(dati[0][1]); print("ICONA", ICO, len(corpo))
