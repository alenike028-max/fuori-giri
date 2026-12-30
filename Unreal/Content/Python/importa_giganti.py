"""Porta in Unreal Bruno e Sara con il loro scheletro (creati da Strumenti/crea_giganti.py)."""
import os
import unreal
import importa_ambienti as ia

MEL, P = unreal.MaterialEditingLibrary, unreal.MaterialProperty
veri = ia.leggi("veri")["materiali"]


def nodo(m, classe, x, y, **v):
    e = MEL.create_material_expression(m, classe, x, y)
    for k, w in v.items():
        e.set_editor_property(k, w)
    return e


def lega(a, uscita, b, ingresso):
    if not MEL.connect_material_expressions(a, uscita, b, ingresso):
        raise RuntimeError(f"Collegamento non riuscito: {a.get_name()}.{uscita} -> {b.get_name()}.{ingresso}")


def custom(m, y, codice, uscita, **ingressi):
    e = nodo(m, unreal.MaterialExpressionCustom, -400, y, code=codice, output_type=uscita)
    voci = []
    for k in ingressi:
        v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
    e.set_editor_property("inputs", voci)
    for k, (da, u) in ingressi.items():
        lega(da, u, e, k)
    return e


def profilo(nome, scala):
    """Quanto la luce entra nella pelle: rossa in profondita, il resto si ferma prima. Scala: quanto e grande il gigante."""
    p = f"/Game/Motore/Giganti/{nome}"
    s = unreal.load_asset(p) if ia.EAL.does_asset_exist(p) else ia.AT.create_asset(nome, "/Game/Motore/Giganti", unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    v = s.get_editor_property("settings")
    ia.imposta(v, surface_albedo=unreal.LinearColor(.75, .48, .38, 1), mean_free_path_color=unreal.LinearColor(1, .46, .30, 1), mean_free_path_distance=.30, world_unit_scale=.1 * scala, enable_burley=True, roughness0=.8, roughness1=1.3, lobe_mix=.8)
    s.set_editor_property("settings", v)
    ia.EAL.save_loaded_asset(s)
    return s


def pelle(chi):
    """Pori, unto in fronte e sul naso, sangue sotto la superficie."""
    colore = unreal.load_asset(f"/Game/Motore/Texture/T_vero_{chi}_pelle_colore")
    rilievo, maschere = ia.superficie("pelle")
    m = ia.nuovo_materiale(f"vero_{chi}_pelle")
    ia.imposta(m, two_sided=False, shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE, subsurface_profile=profilo("SP_pelle", .5), used_with_skeletal_mesh=True)
    uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    fitto = nodo(m, unreal.MaterialExpressionMultiply, -1200, 200, const_b=9.0); lega(uv, "", fitto, "A")
    TS, ST = unreal.MaterialExpressionTextureSample, unreal.MaterialSamplerType
    c = nodo(m, TS, -1000, -200, texture=colore)
    n = nodo(m, TS, -1000, 100, texture=rilievo, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(fitto, "", n, "UVs")
    k = nodo(m, TS, -1000, 400, texture=maschere, sampler_type=ST.SAMPLERTYPE_MASKS); lega(fitto, "", k, "UVs")
    F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    MEL.connect_material_property(custom(m, -200, "float g = dot(C, float3(0.3, 0.59, 0.11)); return saturate(lerp(g.xxx, C, 0.92) * float3(0.93, 0.86, 0.82) * lerp(0.80, 1.05, K.r) * lerp(float3(0.96, 1.0, 1.0), float3(1.05, 0.95, 0.94), K.b));", F3, C=(c, "RGB"), K=(k, "RGB")), "", P.MP_BASE_COLOR)
    MEL.connect_material_property(custom(m, 100, "return normalize(float3(N.xy * 0.55, N.z));", F3, N=(n, "RGB")), "", P.MP_NORMAL)
    MEL.connect_material_property(custom(m, 400, "return lerp(0.36, 0.62, K.g);", F1, K=(k, "RGB")), "", P.MP_ROUGHNESS)
    ia.costante(m, .35, P.MP_SPECULAR, 600)
    ia.costante(m, 1.0, P.MP_OPACITY, 700)
    ia.finisci(m)
    # Lo stesso viso cinquanta volte piu grande: la luce deve entrare in proporzione.
    p = f"/Game/Motore/Giganti/MI_{chi}_pelle_grande"
    i = unreal.load_asset(p) if ia.EAL.does_asset_exist(p) else ia.AT.create_asset(f"MI_{chi}_pelle_grande", "/Game/Motore/Giganti", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(i, m)
    ia.imposta(i, override_subsurface_profile=True, subsurface_profile=profilo("SP_pelle_grande", 8))
    ia.EAL.save_loaded_asset(i)


def peli(chi, cosa):
    """Capelli, ciglia e sopracciglia: il bordo si sfuma a puntini, che l'antialias poi fonde."""
    m = unreal.load_asset(f"/Game/Motore/Materiali/M_vero_{chi}_{cosa}")
    ia.imposta(m, dither_opacity_mask=True, opacity_mask_clip_value=.33, used_with_skeletal_mesh=True)
    if cosa == "capelli":
        ia.imposta(m, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
        ia.costante(m, .62, P.MP_ROUGHNESS, 300); ia.costante(m, .3, P.MP_SPECULAR, 400); ia.costante(m, 0.0, P.MP_METALLIC, 500)
    ia.finisci(m)


def occhi(chi):
    """Umidi: sopra l'iride uno strato trasparente e lucido."""
    m = ia.nuovo_materiale(f"vero_{chi}_occhi")
    ia.imposta(m, two_sided=False, shading_model=unreal.MaterialShadingModel.MSM_CLEAR_COAT, used_with_skeletal_mesh=True)
    c = nodo(m, unreal.MaterialExpressionTextureSample, -900, 0, texture=unreal.load_asset(f"/Game/Motore/Texture/T_vero_{chi}_occhi_colore"))
    MEL.connect_material_property(custom(m, 0, "return C * lerp(float3(0.62, 0.56, 0.53), float3(1, 1, 1), saturate(length(C - dot(C, 0.333).xxx) * 6.0));", unreal.CustomMaterialOutputType.CMOT_FLOAT3, C=(c, "RGB")), "", P.MP_BASE_COLOR)
    for v, dove, y in ((.45, P.MP_ROUGHNESS, 200), (1.0, P.MP_CUSTOM_DATA0, 300), (.03, P.MP_CUSTOM_DATA1, 400)):
        ia.costante(m, v, dove, y)
    ia.finisci(m)


def stoffa(chi):
    """I vestiti: sotto il colore c'e la trama vera della tela, un filo alla volta, e la peluria che schiarisce i bordi."""
    m = ia.nuovo_materiale(f"vero_{chi}_vesti")
    ia.imposta(m, two_sided=True, used_with_skeletal_mesh=True)
    rilievo, maschere, foto = ia.superficie("foto_stoffa")
    TS, ST = unreal.MaterialExpressionTextureSample, unreal.MaterialSamplerType
    F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    fitto = nodo(m, unreal.MaterialExpressionMultiply, -1200, 200, const_b=16.0); lega(uv, "", fitto, "A")
    c = nodo(m, TS, -1000, -300, texture=unreal.load_asset(f"/Game/Motore/Texture/T_vero_{chi}_vesti_colore"))
    g = nodo(m, TS, -1000, 0, texture=unreal.load_asset(f"/Game/Motore/Texture/T_vero_{chi}_vesti_normale"), sampler_type=ST.SAMPLERTYPE_NORMAL)
    f = nodo(m, TS, -1000, 300, texture=foto, sampler_type=ST.SAMPLERTYPE_COLOR); lega(fitto, "", f, "UVs")
    n = nodo(m, TS, -1000, 600, texture=rilievo, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(fitto, "", n, "UVs")
    k = nodo(m, TS, -1000, 900, texture=maschere, sampler_type=ST.SAMPLERTYPE_MASKS); lega(fitto, "", k, "UVs")
    fr = nodo(m, unreal.MaterialExpressionFresnel, -1000, 1200)
    MEL.connect_material_property(custom(m, -200, "float3 t = C * lerp(1.0.xxx, dot(F, 0.333).xxx * 2.5, 0.75) * lerp(0.70, 1.0, K.r); return t * (1.0 + 0.55 * B);", F3, C=(c, "RGB"), F=(f, "RGB"), K=(k, "RGB"), B=(fr, "")), "", P.MP_BASE_COLOR)
    MEL.connect_material_property(custom(m, 100, "return normalize(float3(G.xy * 1.15 + N.xy * 0.75, 1.0));", F3, G=(g, "RGB"), N=(n, "RGB")), "", P.MP_NORMAL)
    MEL.connect_material_property(custom(m, 400, "return lerp(0.74, 0.96, K.g);", F1, K=(k, "RGB")), "", P.MP_ROUGHNESS)
    ia.costante(m, .22, P.MP_SPECULAR, 600)
    ia.finisci(m)


# L'Elia di allora, seduto al banco: stessa cura dei giganti, ma il corpo arriva con i pezzi della sala.
for cosa in (pelle, occhi, stoffa):
    cosa("elia")

for chi in ("bruno", "sara"):
    o = unreal.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=True, import_materials=False, import_textures=False, import_animations=False,
                     create_physics_asset=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH).items():
        o.set_editor_property(k, v)
    m = ia.importa(os.path.join(ia.MODELLI, "unreal", f"gigante_{chi}.fbx"), "/Game/Motore/Giganti", f"SKM_{chi}", o)
    nuovi = []
    for s in m.materials:
        nome = str(s.material_slot_name).split(".")[0]
        percorso = f"/Game/Motore/Materiali/M_vero_{nome}"
        mat = unreal.load_asset(percorso) if ia.EAL.does_asset_exist(percorso) else ia.materiali_veri({nome: veri[nome]})[nome]
        if not mat.get_editor_property("used_with_skeletal_mesh"):
            mat.set_editor_property("used_with_skeletal_mesh", True)
            ia.finisci(mat)
        s.set_editor_property("material_interface", mat)
        nuovi.append(s)
    m.set_editor_property("materials", nuovi)
    ia.EAL.save_loaded_asset(m)
    pelle(chi)
    occhi(chi)
    stoffa(chi)
    for cosa in ("capelli", "ciglia", "ciglia2"):
        peli(chi, cosa)
    b = m.get_bounds()
    unreal.log(f"GIGANTE {chi}: alto {2 * b.box_extent.z:.0f} cm, materiali {[s.material_interface.get_name() for s in m.materials]}")
