import bpy,sys,glob,os,math
for f in sorted(sum((glob.glob(a) for a in sys.argv[sys.argv.index('--')+1:]),[])):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f)
    for o in bpy.data.objects:
        if o.type!='MESH': continue
        m=o.data; nan=sum(any(not math.isfinite(c) for c in v.co) for v in m.vertices); z=sum(p.area<1e-9 for p in m.polygons)
        uv=m.uv_layers.active; nu=sum(any(not math.isfinite(c) for c in d.uv) for d in uv.data) if uv else -1
        nn=sum(any(not math.isfinite(c) for c in n.vector) or n.vector.length<.5 for n in m.corner_normals)
        nome=os.path.basename(f)
        if nan or nu or nn or z or m.validate(): print("MALE",nome,"nan",nan,"uv",nu,"normali",nn,"facce nulle",z,"su",len(m.polygons))
print("CONTROLLO finito")
