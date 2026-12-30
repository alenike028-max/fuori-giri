"""Ritaglia il cofano della berlina, cosi nell'officina si apre. Da vera_berlina.fbx (MPL 2.0, vedi licenze/) nascono
officina_berlina.fbx e officina_cofano.fbx, che restano sotto la stessa licenza.
Uso: blender -b --factory-startup -P crea_berlina.py"""
import os
import bpy, bmesh
from mathutils import Vector

QUI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "modelli", "unreal")
DAVANTI, DIETRO, LATO, SOTTO = -2.10, -1.24, .58, .55  # metri, nello spazio dell'auto
CERNIERA = Vector((DIETRO, 0, .93))

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(QUI, "vera_berlina.fbx"))
auto = next(o for o in bpy.data.objects if o.type == "MESH")
bpy.context.view_layer.objects.active = auto
auto.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
vernice = next(i for i, m in enumerate(auto.data.materials) if "vernice" in m.name)


def nel_vano(f):
    c = f.calc_center_median()
    return DAVANTI < c.x < DIETRO and abs(c.y) < LATO and c.z > SOTTO


def dentro(f):
    return nel_vano(f) and f.normal.z > .3 and f.material_index == vernice


bm = bmesh.new()
bm.from_mesh(auto.data)
for punto, verso in (((DAVANTI, 0, 0), (1, 0, 0)), ((DIETRO, 0, 0), (1, 0, 0)), ((0, LATO, 0), (0, 1, 0)), ((0, -LATO, 0), (0, 1, 0))):
    vicine = [f for f in bm.faces if f.calc_center_median().x < -1 and f.calc_center_median().z > .5]
    parti = list({e for f in vicine for e in f.edges} | {v for f in vicine for v in f.verts}) + vicine
    bmesh.ops.bisect_plane(bm, geom=parti, plane_co=punto, plane_no=verso)
bm.normal_update()
bm.faces.index_update()
quali = {f.index for f in bm.faces if dentro(f)}
# Sotto il cofano il modello ha una seconda lamiera, che coprirebbe il motore: si toglie.
via = {f.index for f in bm.faces if nel_vano(f)} - quali

for nome, tieni, origine in (("officina_berlina", False, Vector()), ("officina_cofano", True, CERNIERA)):
    b = bm.copy()
    b.faces.ensure_lookup_table()
    bmesh.ops.delete(b, geom=[f for f in b.faces if (f.index not in quali if tieni else f.index in quali or f.index in via)], context="FACES")
    if tieni:  # solo il pezzo grande: via le schegge staccate
        libere, pezzi = set(b.verts), []
        while libere:
            pila, pezzo = [libere.pop()], set()
            while pila:
                v = pila.pop()
                pezzo.add(v)
                vicini = {e.other_vert(v) for e in v.link_edges} & libere
                libere -= vicini
                pila += vicini
            pezzi.append(pezzo)
        grande = max(pezzi, key=len)
        bmesh.ops.delete(b, geom=[v for v in b.verts if v not in grande], context="VERTS")
    bmesh.ops.translate(b, verts=b.verts, vec=-origine)
    m = bpy.data.meshes.new(nome)
    b.to_mesh(m)
    for mat in auto.data.materials:
        m.materials.append(mat)
    o = bpy.data.objects.new(nome, m)
    bpy.context.collection.objects.link(o)
    if tieni:
        s = o.modifiers.new("spessore", "SOLIDIFY")
        s.thickness = .02
        s.offset = -1
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=os.path.join(QUI, nome + ".fbx"), use_selection=True, mesh_smooth_type="FACE", add_leaf_bones=False)
    print("BERLINA", nome, len(m.polygons), [round(v, 2) for v in o.dimensions])
