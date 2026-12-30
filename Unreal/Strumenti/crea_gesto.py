"""Anima Elia che stringe un dado con la chiave, sullo scheletro del manichino (ciclo di un secondo).

blender -b --factory-startup -P crea_gesto.py -- manichino.fbx uscita.fbx [cartella_foto]
Contiene lo scheletro di Epic: resta sul PC, non va in Git.
"""
import math, os, sys
import bpy
from mathutils import Matrix, Vector

ARG = [os.path.abspath(a) for a in sys.argv[sys.argv.index("--") + 1:]]
bpy.ops.wm.read_factory_settings(use_empty=True)
scena = bpy.context.scene
bpy.ops.import_scene.fbx(filepath=ARG[0])
ossa = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
corpo = next(o for o in bpy.data.objects if o.type == 'MESH')
def attiva(o):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
# In centimetri e senza scale nascoste, come crea_elia.py.
for o in (ossa, corpo):
    attiva(o); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    o.data.transform(Matrix.Scale(100, 4))
corpo.modifiers.clear(); corpo.modifiers.new("ossa", 'ARMATURE').object = ossa
bpy.context.view_layer.update()
scena.unit_settings.scale_length = .01; scena.render.fps = 30; scena.frame_start, scena.frame_end = 1, 31

def bersaglio(nome, pos):
    e = bpy.data.objects.new(nome, None); scena.collection.objects.link(e); e.location = pos; return e
def testa(n): return (ossa.pose.bones[n].head if ossa.mode == "POSE" or scena.frame_current > 1 else ossa.data.bones[n].head_local).copy()
# Guarda verso -Y; la sua destra e -X. Il dado sta a 47 cm, all'altezza del petto.
DADO = Vector((-4, -47, 120)); BRACCIO = 25
posti = {"hand_r": bersaglio("mano_r", DADO), "hand_l": bersaglio("mano_l", (26, -46, 130)),
         "foot_l": bersaglio("piede_l", testa("foot_l") + Vector((4, -14, 0))), "foot_r": bersaglio("piede_r", testa("foot_r") + Vector((-5, 12, 0)))}
GOMITI = {"hand_r": (-55, 30, 95), "hand_l": (60, 30, 95), "foot_l": (22, -120, 50), "foot_r": (-24, -120, 50)}
def punta(osso, da, verso):
    """Gira l'osso, senza spostarlo, finche il figlio sta nella direzione voluta."""
    m = osso.matrix.copy(); testa_ = m.translation.copy(); q = (da - testa_).rotation_difference(verso - testa_)
    osso.matrix = Matrix.Translation(testa_) @ q.to_matrix().to_4x4() @ Matrix.Translation(-testa_) @ m
    bpy.context.view_layer.update()
def arto(n, f):
    """Due ossa e un bersaglio: triangolo con il gomito dalla parte indicata."""
    fine = ossa.pose.bones[n]; basso = fine.parent; alto = basso.parent; mira = posti[n].location.copy(); piano = Vector(GOMITI[n])
    orient = fine.matrix.to_3x3() if n.startswith("foot") else None
    A, l1, l2 = alto.head.copy(), (basso.head - alto.head).length, (fine.head - basso.head).length
    d = mira - A; L = min(d.length, (l1 + l2) * .995); u = d.normalized(); mira = A + u * L
    fuori = (piano - A) - u * (piano - A).dot(u); fuori.normalize()
    c = (l1 * l1 + L * L - l2 * l2) / (2 * l1 * L); gomito = A + u * l1 * c + fuori * l1 * math.sqrt(max(0, 1 - c * c))
    punta(alto, basso.head.copy(), gomito); punta(basso, fine.head.copy(), mira)
    if orient: fine.matrix = Matrix.Translation(fine.head) @ PIEDI[n].to_4x4(); bpy.context.view_layer.update()
    for o in (alto, basso, fine): o.rotation_mode = 'QUATERNION'; o.keyframe_insert("rotation_quaternion", frame=f)
PIEDI = {n: ossa.pose.bones[n].matrix.to_3x3() for n in ("foot_l", "foot_r")}
attiva(ossa); bpy.ops.object.mode_set(mode='POSE')
def ruota(n, asse, gradi, f):
    """Rotazione attorno a un asse del mondo, aggiunta alla posa di riposo."""
    b = ossa.pose.bones[n]; b.rotation_mode = 'QUATERNION'
    r = b.bone.matrix_local.to_3x3(); b.rotation_quaternion = (r.inverted() @ Matrix.Rotation(math.radians(gradi), 3, asse) @ r).to_quaternion(); b.keyframe_insert("rotation_quaternion", frame=f)
bacino = ossa.pose.bones["pelvis"]; base = bacino.bone.matrix_local.to_3x3().inverted()
for f in range(1, 32):
    t = (f - 1) / 30
    # Spinge piano, torna di scatto.
    q = (1 - math.cos(math.pi * t / .62)) / 2 if t < .62 else (1 + math.cos(math.pi * (t - .62) / .38)) / 2
    a = math.radians(205 + 65 * q)
    posti["hand_r"].location = DADO + Vector((math.cos(a) * BRACCIO, 0, math.sin(a) * BRACCIO)); posti["hand_r"].keyframe_insert("location", frame=f)
    bacino.location = base @ Vector((0, 3, -7 - 2.5 * q)); bacino.keyframe_insert("location", frame=f)
    ruota("spine_02", 'X', 7 + 3 * q, f); ruota("spine_04", 'X', 5 + 2 * q, f); ruota("spine_05", 'Z', -4 + 8 * q, f)
    ruota("neck_01", 'X', 3, f); ruota("head", 'X', 6 - 2 * q, f)
    scena.frame_set(f); bpy.context.view_layer.update()
    for n in posti: arto(n, f)
bpy.ops.object.mode_set(mode='OBJECT')
scena.frame_set(20); bpy.context.view_layer.update()
print("GESTO mano a", [round(x) for x in testa("hand_r")], "voluta", [round(x) for x in posti["hand_r"].matrix_world.translation], "piede", [round(x) for x in testa("foot_l")], "voluto", [round(x) for x in posti["foot_l"].location])

if len(ARG) > 2:
    scena.render.engine = 'BLENDER_WORKBENCH'; scena.display.shading.show_cavity = True; scena.render.resolution_x = scena.render.resolution_y = 420
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = 210; c.data.clip_end = 5000
    k = 0
    for g in (60, 180):
        for f in (1, 12, 20, 27):
            scena.frame_set(f); a = math.radians(g); m = Vector((0, -20, 92)); c.location = m + Vector((math.cos(a), math.sin(a), .15)) * 800
            c.rotation_euler = (m - c.location).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[2], f"gesto_{k}.png"); bpy.ops.render.render(write_still=True); k += 1
bpy.data.objects.remove(corpo); attiva(ossa)
bpy.ops.export_scene.fbx(filepath=ARG[1], use_selection=True, object_types={'ARMATURE'}, axis_forward='Y', axis_up='Z', add_leaf_bones=False,
    bake_anim=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_simplify_factor=0)
print("GESTO creato", ARG[1])
