"""Porta Elia in Unreal con lo scheletro e le animazioni del manichino.

FUORIGIRI_ELIA=esporta  scrive lo scheletro del manichino in Intermediate/Elia/manichino.fbx
FUORIGIRI_ELIA=importa  importa corpo, braccio e gesti creati da Strumenti/crea_corpo.py, crea_tuta.py e crea_gesti.py
"""
import os
import unreal
import importa_ambienti as ia

MEL, P = unreal.MaterialEditingLibrary, unreal.MaterialProperty
LAVORO = os.path.join(ia.RADICE, "Unreal", "Intermediate", "Elia").replace("\\", "/")
MANICHINO = "/Game/Characters/Mannequins/Meshes/"
GESTI = ("Ripara", "Preme", "Tocca", "Solleva", "Foglio", "Aggrappa", "Strappa", "Spinge")


def esporta():
    os.makedirs(LAVORO, exist_ok=True)
    t = unreal.AssetExportTask()
    t.object = unreal.load_asset(MANICHINO + "SKM_Manny_Simple")
    t.filename = LAVORO + "/manichino.fbx"
    t.automated, t.prompt, t.replace_identical = True, False, True
    t.exporter = unreal.SkeletalMeshExporterFBX()
    t.options = unreal.FbxExportOption()
    if not unreal.Exporter.run_asset_export_task(t):
        raise RuntimeError("Esportazione del manichino non riuscita")


def nodo(m, classe, x, y, **v):
    e = MEL.create_material_expression(m, classe, x, y)
    for k, w in v.items():
        e.set_editor_property(k, w)
    return e


def lega(a, uscita, b, ingresso):
    if not MEL.connect_material_expressions(a, uscita, b, ingresso):
        raise RuntimeError(f"Collegamento non riuscito: {a.get_name()}.{uscita} -> {b.get_name()}.{ingresso}")


def custom(m, y, codice, dove, uno=False, **ingressi):
    """Un calcolo collegato a una proprieta; uno=True se rende un numero solo."""
    T = unreal.CustomMaterialOutputType
    e = nodo(m, unreal.MaterialExpressionCustom, -400, y, code=codice, output_type=T.CMOT_FLOAT1 if uno else T.CMOT_FLOAT3)
    voci = []
    for k in ingressi:
        v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
    e.set_editor_property("inputs", voci)
    for k, (da, u) in ingressi.items():
        lega(da, u, e, k)
    if not MEL.connect_material_property(e, "", dove):
        raise RuntimeError(f"Uscita non riuscita: {dove}")


def immagine(file, nome, uso):
    t = ia.importa(os.path.join(LAVORO, file), "/Game/Characters/Elia", nome)
    T = unreal.TextureCompressionSettings
    if uso == "normale": ia.imposta(t, srgb=False, compression_settings=T.TC_NORMALMAP, flip_green_channel=True)
    if uso == "maschere": ia.imposta(t, srgb=False, compression_settings=T.TC_MASKS)
    ia.EAL.save_loaded_asset(t)
    return t


def braccia():
    """Pelle vera: la luce entra di qualche millimetro, piu rossa dove e sottile; i pori restano a un palmo dagli occhi."""
    p = "/Game/Characters/Elia/SP_Elia"
    s = unreal.load_asset(p) if ia.EAL.does_asset_exist(p) else ia.AT.create_asset("SP_Elia", "/Game/Characters/Elia", unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    v = s.get_editor_property("settings")
    ia.imposta(v, surface_albedo=unreal.LinearColor(.75, .48, .38, 1), mean_free_path_color=unreal.LinearColor(1, .40, .25, 1), mean_free_path_distance=.28, world_unit_scale=.1, enable_burley=True, roughness0=.75, roughness1=1.25, lobe_mix=.85)
    s.set_editor_property("settings", v); ia.EAL.save_loaded_asset(s)
    m = ia.nuovo_materiale("elia_braccia")
    ia.imposta(m, two_sided=False, shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE, subsurface_profile=s, used_with_skeletal_mesh=True)
    TS, ST = unreal.MaterialExpressionTextureSample, unreal.MaterialSamplerType
    c = nodo(m, TS, -1000, -200, texture=immagine("pelle_colore.png", "T_elia_braccia_colore", "colore"))
    n = nodo(m, TS, -1000, 100, texture=immagine("pelle_normale.png", "T_elia_braccia_normale", "normale"), sampler_type=ST.SAMPLERTYPE_NORMAL)
    k = nodo(m, TS, -1000, 400, texture=immagine("pelle_orm.png", "T_elia_braccia_orm", "maschere"), sampler_type=ST.SAMPLERTYPE_MASKS)
    rilievo, maschere = ia.superficie("pelle")
    uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1500, 200, u_tiling=26.0, v_tiling=26.0)
    f = nodo(m, TS, -1250, 200, texture=rilievo, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(uv, "", f, "UVs")
    custom(m, -200, "return C * lerp(0.86, 1.0, K.r);", P.MP_BASE_COLOR, C=(c, "RGB"), K=(k, "RGB"))
    custom(m, 100, "return normalize(float3(N.xy + F.xy * 0.22, N.z));", P.MP_NORMAL, N=(n, "RGB"), F=(f, "RGB"))
    custom(m, 300, "return clamp(K.g, 0.22, 0.95);", P.MP_ROUGHNESS, True, K=(k, "RGB"))
    custom(m, 400, "return K.r;", P.MP_AMBIENT_OCCLUSION, True, K=(k, "RGB"))
    ia.costante(m, .42, P.MP_SPECULAR, 600); ia.costante(m, 1.0, P.MP_OPACITY, 700)
    return ia.finisci(m)


# Colore pulito, colore consumato, superficie, ripetizioni al metro, ruvido minimo e massimo, forza del rilievo, metallo, peluria.
STOFFE = {
    "elia_tuta": ((.030, .056, .105), (.115, .155, .21), "fibrosa", 9.0, .72, .98, .75, 0, .35),
    "elia_maglia": ((.20, .195, .185), (.30, .29, .27), "fibrosa", 13.0, .80, .98, .9, 0, .5),
    "elia_cuoio": ((.060, .026, .012), (.19, .095, .045), "gommosa", 7.0, .34, .66, .9, 0, 0),
    "elia_ferro": ((.46, .45, .43), (.72, .71, .69), "spazzolata", 6.0, .20, .46, .4, 1, 0),
}


def stoffa(nome):
    """Nei vertici: rosso la piega in ombra, verde quanto e consumato, blu le cuciture."""
    pulito, liso, sup, passo, r0, r1, forza, ferro, pelo = STOFFE[nome]
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, two_sided=True, used_with_skeletal_mesh=True)
    if pelo: ia.imposta(m, shading_model=unreal.MaterialShadingModel.MSM_CLOTH)
    TS, ST = unreal.MaterialExpressionTextureSample, unreal.MaterialSamplerType
    rilievo, maschere = ia.superficie(sup); sporco = ia.superficie("sporco")[0]
    uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1500, 0); fitto = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1500, 200, u_tiling=passo, v_tiling=passo)
    largo = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1500, 400, u_tiling=1.7, v_tiling=1.7)
    n = nodo(m, TS, -1100, 200, texture=rilievo, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(fitto, "", n, "UVs")
    k = nodo(m, TS, -1100, 450, texture=maschere, sampler_type=ST.SAMPLERTYPE_MASKS); lega(fitto, "", k, "UVs")
    d = nodo(m, TS, -1100, 700, texture=sporco, sampler_type=ST.SAMPLERTYPE_MASKS); lega(largo, "", d, "UVs")
    v = nodo(m, unreal.MaterialExpressionVertexColor, -1100, 950)
    I = dict(U=(uv, ""), K=(k, "RGB"), D=(d, "RGB"), R=(v, "R"), G=(v, "G"), B=(v, "B"))
    # La saia: righe diagonali fitte un millimetro e mezzo, che svaniscono da lontano prima di fare onde sullo schermo.
    trama = """float2 q = U * 650.0; float f = q.x + q.y; float w = fwidth(f); float s = lerp(0.5 + 0.5 * sin(f * 6.2832), 0.5, saturate(w * 1.6 - 0.2));
""" if pelo else "float s = 0.5;\n"
    custom(m, -200, trama + f"""float liso = saturate(G * 1.1 * (0.55 + 0.9 * D.r) + (K.r - 0.7) * 0.35);
float3 c = lerp(float3{pulito}, float3{liso}, liso) * lerp(0.80, 1.16, s) * lerp(0.42, 1.0, saturate(R));
float unto = smoothstep(0.62, 0.88, D.g) * 0.55; c = lerp(c, c * float3(0.34, 0.30, 0.26), unto);
return c * lerp(1.0, 0.62, saturate(B));""", P.MP_BASE_COLOR, **I)
    custom(m, 100, f"return normalize(float3(N.xy * {forza}, N.z));", P.MP_NORMAL, N=(n, "RGB"))
    custom(m, 300, f"return lerp({r0}, {r1}, saturate(K.g + (D.r - 0.5) * 0.4)) - smoothstep(0.62, 0.88, D.g) * 0.16;", P.MP_ROUGHNESS, True, K=(k, "RGB"), D=(d, "RGB"))
    custom(m, 420, "return saturate(R) * lerp(0.7, 1.0, K.r);", P.MP_AMBIENT_OCCLUSION, True, R=(v, "R"), K=(k, "RGB"))
    ia.costante(m, float(ferro), P.MP_METALLIC, 520); ia.costante(m, .3 if pelo else .5, P.MP_SPECULAR, 600)
    if pelo:
        ia.costante(m, tuple(x * 1.5 + .02 for x in liso), P.MP_SUBSURFACE_COLOR, 700); ia.costante(m, pelo, P.MP_CUSTOM_DATA0, 800)
    return ia.finisci(m)


def materiali():
    """Pelle del viso, scarpe e capelli sono quelli di prima; braccia, tuta, cuoio e ferro si creano qui."""
    veri = {n: d for n, d in ia.leggi("veri")["materiali"].items() if n.startswith("elia_") and n != "elia_vesti"}
    mancano = {n: d for n, d in veri.items() if not ia.EAL.does_asset_exist(f"/Game/Motore/Materiali/M_vero_{n}")}
    fatti = dict(ia.materiali_veri(mancano)) if mancano else {}
    fatti.update({n: unreal.load_asset(f"/Game/Motore/Materiali/M_vero_{n}") for n in veri if n not in fatti})
    base = {"vetro": False, "ritaglio": False}
    fatti["elia_chiave"] = ia.materiali_veri({"elia_chiave": dict(base, base=[.75, .76, .78], ruvido=.3, metallo=1.0)})["elia_chiave"]
    fatti["elia_peli"] = ia.materiali_veri({"elia_peli": dict(base, base=[.055, .032, .020], ruvido=.55, metallo=0.0)})["elia_peli"]
    for m in fatti.values():
        if not m.get_editor_property("used_with_skeletal_mesh"):
            m.set_editor_property("used_with_skeletal_mesh", True)
            ia.finisci(m)
    fatti["elia_braccia"] = braccia()
    fatti.update({n: stoffa(n) for n in STOFFE})
    return fatti


def ossa(mesh):
    attore = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector())
    c = attore.skeletal_mesh_component
    c.set_skeletal_mesh_asset(mesh)
    r = {}
    for i in range(c.get_num_bones()):
        n = c.get_bone_name(i)
        r[str(n)] = c.get_socket_transform(n, unreal.RelativeTransformSpace.RTS_COMPONENT)
    attore.destroy_actor()
    return r


def importa_corpo(file, nome, mat):
    o = unreal.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=True, import_materials=False, import_textures=False, import_animations=False,
                     create_physics_asset=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH,
                     skeleton=unreal.load_asset(MANICHINO + "SK_Mannequin")).items():
        o.set_editor_property(k, v)
    ia.imposta(o.skeletal_mesh_import_data, vertex_color_import_option=unreal.VertexColorImportOption.REPLACE)
    m = ia.importa(f"{LAVORO}/{file}", "/Game/Characters/Elia", nome, o)
    nuovi = []
    for s in m.materials:
        voce = str(s.material_slot_name).split(".")[0]
        if voce not in mat:
            unreal.log_warning(f"ELIA: nessun materiale per {voce}")
        s.set_editor_property("material_interface", mat.get(voce))
        nuovi.append(s)
    m.set_editor_property("materials", nuovi)
    ia.EAL.save_loaded_asset(m)
    return m


def gesti():
    for nome in GESTI:
        o = unreal.FbxImportUI()
        for k, v in dict(import_mesh=False, import_as_skeletal=True, import_animations=True, import_materials=False, import_textures=False,
                         mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION, skeleton=unreal.load_asset(MANICHINO + "SK_Mannequin")).items():
            o.set_editor_property(k, v)
        a = ia.importa(f"{LAVORO}/AS_Elia_{nome}.fbx", "/Game/Characters/Elia", f"AS_Elia_{nome}", o)
        unreal.log(f"ELIA gesto {nome} {a.get_class().get_name()} {a.get_play_length():.2f} s")


def importa():
    mat = materiali()
    m = importa_corpo("SKM_Elia_nuovo.fbx", "SKM_Elia", mat)
    importa_corpo("SKM_Elia_Braccio.fbx", "SKM_Elia_Braccio", mat)
    gesti()

    # Se una sola delle ossa fosse girata, le animazioni storcerebbero il corpo.
    a, b = ossa(unreal.load_asset(MANICHINO + "SKM_Manny_Simple")), ossa(m)
    storte = []
    for n, t in b.items():
        if n not in a:
            storte.append(f"{n} in piu")
            continue
        passo = (a[n].translation - t.translation).length()
        angolo = unreal.MathLibrary.quat_angular_distance(a[n].rotation, t.rotation) * 57.3 if hasattr(unreal.MathLibrary, "quat_angular_distance") else 0
        if passo > .5 or angolo > 1 or abs(t.scale3d.x - 1) > .01:
            storte.append(f"{n}: {passo:.1f} cm, {angolo:.0f} gradi, scala {t.scale3d.x:.2f}")
    unreal.log(f"ELIA ossa {len(b)} su {len(a)}, scheletro {m.skeleton.get_name()}, fuori posto {len(storte)}: {storte[:8]}")
    unreal.log(f"ELIA materiali {[(str(s.material_slot_name), s.material_interface.get_name() if s.material_interface else None) for s in m.materials]}")
    if storte:
        raise RuntimeError("Lo scheletro di Elia non combacia col manichino")


{"esporta": esporta, "importa": importa}[os.environ.get("FUORIGIRI_ELIA", "importa")]()
