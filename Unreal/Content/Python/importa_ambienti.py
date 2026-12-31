"""Importa texture, materiali e modelli, poi crea una mappa illuminata per ogni ambiente.
In Unreal: Strumenti > Esegui script Python. Si puo rilanciare: rifa materiali e mappe,
e reimporta solo i file cambiati (tutti, se la variabile d'ambiente FUORIGIRI_REIMPORTA vale 1)."""
import json, math, os
import unreal

RADICE = os.path.normpath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), ".."))
MODELLI, DATI = os.path.join(RADICE, "modelli"), os.path.join(RADICE, "dati")
AT, EAL, MEL = unreal.AssetToolsHelpers.get_asset_tools(), unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
ATTORI = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LIVELLI = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
EMISSIVI = {"luce_ambra": (1, .42, .10, 14), "luce_blu": (.12, .38, 1, 16), "luce_rossa": (1, .04, .015, 14), "luce_bianca": (.80, .90, 1, 14), "luce_verde": (.10, 1, .55, 9), "luce_calda": (1, .72, .40, 16)}
SEMPLICI = {"blu": (.02, .07, .30, .45, .1), "schermo": (.01, .03, .04, .15, 0), "benzina": (.05, .025, .06, .05, 0), "vetro_chiaro": (.02, .025, .035, .05, .1), "stoffa_rossa": (.22, .03, .03, .9, 0), "stoffa_blu": (.035, .06, .11, .9, 0), "stoffa": (.035, .06, .14, .9, 0), "pelle": (.48, .24, .14, .6, 0), "olio": (.012, .008, .004, .05, 0), "acqua": (.01, .075, .06, .06, 0), "vetro": (.015, .02, .025, .07, .2), "segno": (.95, .62, .02, .5, 0), "nero": (.008, .008, .009, .8, 0)}


def ue(p):
    """Da Blender (metri, Y a sinistra) a Unreal (centimetri, Y a destra)."""
    return unreal.Vector(p[0] * 100, -p[1] * 100, p[2] * 100)


def pulito(nome):
    """Unreal non accetta punti nei nomi: d1_alberi.001 diventa d1_alberi_001."""
    return nome.replace(".", "_")


def gia_importato(file, cartella, nome):
    salvato = os.path.join(RADICE, "Unreal", "Content", cartella[len("/Game/"):], nome + ".uasset")
    return os.environ.get("FUORIGIRI_REIMPORTA") != "1" and os.path.exists(salvato) and os.path.getmtime(salvato) >= os.path.getmtime(file)


def importa(file, cartella, nome, opzioni=None):
    nome = pulito(nome)
    if not os.path.exists(file):
        raise FileNotFoundError(file)
    if gia_importato(file, cartella, nome):
        return unreal.load_asset(f"{cartella}/{nome}")
    t = unreal.AssetImportTask()
    for k, v in dict(filename=file, destination_path=cartella, destination_name=nome, automated=True, replace_existing=True, save=True).items():
        t.set_editor_property(k, v)
    if opzioni:
        t.set_editor_property("options", opzioni)
    AT.import_asset_tasks([t])
    risorsa = unreal.load_asset(f"{cartella}/{nome}")
    if not risorsa:
        raise RuntimeError(f"Importazione non riuscita: {file}")
    return risorsa


def nuovo_materiale(nome):
    p = f"/Game/Motore/Materiali/M_{nome}"
    if EAL.does_asset_exist(p):
        m = unreal.load_asset(p)
        MEL.delete_all_material_expressions(m)
    else:
        m = AT.create_asset(f"M_{nome}", "/Game/Motore/Materiali", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    return m


def finisci(m):
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def costante(m, valore, uscita, y):
    if isinstance(valore, tuple):
        e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, y)
        e.set_editor_property("constant", unreal.LinearColor(*valore, 1))
    else:
        e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, y)
        e.set_editor_property("r", valore)
    MEL.connect_material_property(e, "", uscita)


def crea_materiali():
    P, fatti = unreal.MaterialProperty, {}
    cartella = os.path.join(MODELLI, "texture")
    for nome in sorted({f.rsplit("_", 1)[0] for f in os.listdir(cartella)}):
        m = nuovo_materiale(nome)
        for i, tipo in enumerate(("colore", "orm", "normale")):
            t = importa(os.path.join(cartella, f"{nome}_{tipo}.jpg"), "/Game/Motore/Texture", f"T_{nome}_{tipo}")
            if tipo != "colore":
                t.set_editor_property("srgb", False)
                t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if tipo == "normale" else unreal.TextureCompressionSettings.TC_MASKS)
            if tipo == "normale":
                t.set_editor_property("flip_green_channel", True)  # da OpenGL a DirectX
            EAL.save_loaded_asset(t)
            e = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -400, i * 280)
            e.set_editor_property("texture", t)
            if tipo == "colore":
                MEL.connect_material_property(e, "RGB", P.MP_BASE_COLOR)
            elif tipo == "orm":
                e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
                MEL.connect_material_property(e, "G", P.MP_ROUGHNESS)
                MEL.connect_material_property(e, "B", P.MP_METALLIC)
            else:
                e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                MEL.connect_material_property(e, "RGB", P.MP_NORMAL)
        fatti[nome] = finisci(m)

    for nome, (r, g, b, f) in EMISSIVI.items():
        m = nuovo_materiale(nome)
        costante(m, (r * f, g * f, b * f), P.MP_EMISSIVE_COLOR, 0)
        fatti[nome] = finisci(m)
    for nome, (r, g, b, ru, me) in SEMPLICI.items():
        m = nuovo_materiale(nome)
        costante(m, (r, g, b), P.MP_BASE_COLOR, 0)
        costante(m, ru, P.MP_ROUGHNESS, 200)
        costante(m, me, P.MP_METALLIC, 300)
        if nome in ("olio", "acqua", "benzina"):  # le onde scorrono piano
            scorre = MEL.create_material_expression(m, unreal.MaterialExpressionPanner, -900, 500)
            imposta(scorre, speed_x=.012 if nome == "olio" else .03, speed_y=.008 if nome == "olio" else .02)
            onde = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -650, 500)
            onde.set_editor_property("texture", unreal.load_asset("/Game/Motore/Texture/T_onde_normale"))
            onde.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            MEL.connect_material_expressions(scorre, "", onde, "UVs")
            MEL.connect_material_property(onde, "RGB", P.MP_NORMAL)
        if nome == "vetro_chiaro":
            m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
            costante(m, .15, P.MP_OPACITY, 400)
        fatti[nome] = finisci(m)
    return fatti


def importa_modello(nome, materiali):
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_as_skeletal", False)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.static_mesh_import_data.set_editor_property("combine_meshes", True)
    o.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    if nome == "a1_dyn_motore":  # nei colori dei vertici ci sono usura e sporco
        o.static_mesh_import_data.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    m = importa(os.path.join(MODELLI, "unreal", nome + ".fbx"), "/Game/Motore", nome, o)
    for i, s in enumerate(m.get_editor_property("static_materials")):
        slot = str(s.get_editor_property("imported_material_slot_name"))
        mat = materiali.get(slot)
        fine = f"/Game/Motore/Sala/MI_{slot}_fine"
        if nome == "a1_dyn_motore" and EAL.does_asset_exist(fine):  # il motore dell'officina ha i metalli di importa_sala.py
            mat = unreal.load_asset(fine)
        if mat:
            m.set_material(i, mat)
        else:
            unreal.log_warning(f"{nome}: materiale non trovato per lo slot {i}")
    m.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EAL.save_loaded_asset(m)
    return m


def imposta(o, **valori):
    """Imposta le proprieta una per una: se un nome e cambiato in questa versione di Unreal avvisa e va avanti."""
    for k, v in valori.items():
        try:
            o.set_editor_property(k, v)
        except Exception as e:
            unreal.log_warning(f"Proprieta {k} saltata: {e}")


def superficie(nome):
    """Le immagini di una superficie, con le impostazioni giuste per rilievo e maschere."""
    fatte = []
    for tipo, uso in (("rilievo", unreal.TextureCompressionSettings.TC_NORMALMAP), ("maschere", unreal.TextureCompressionSettings.TC_MASKS)) + ((("colore", unreal.TextureCompressionSettings.TC_DEFAULT),) if nome.startswith("foto_") else ()):
        file = nome if nome == "sporco" else f"{nome}_{tipo}"
        t = importa(os.path.join(MODELLI, "superfici", file + ".jpg"), "/Game/Motore/Texture", "T_sup_" + file)
        uso = unreal.TextureCompressionSettings.TC_MASKS if nome == "sporco" else uso
        if t.get_editor_property("compression_settings") != uso or t.get_editor_property("srgb") != (tipo == "colore"):
            imposta(t, srgb=tipo == "colore", compression_settings=uso)
            EAL.save_loaded_asset(t)
        fatte.append(t)
    return fatte


def formula(m, y, codice, uscita, proprieta, **ingressi):
    """Un pezzetto di calcolo grafico collegato a una proprieta del materiale."""
    e = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -400, y)
    voci = []
    for k in ingressi:
        v = unreal.CustomInput()
        v.set_editor_property("input_name", k)
        voci.append(v)
    imposta(e, code=codice, output_type=uscita, inputs=voci)
    for k, (da, canale) in ingressi.items():
        MEL.connect_material_expressions(da, canale, e, k)
    MEL.connect_material_property(e, "", proprieta)


# Sulla carrozzeria le coordinate UV sono la posizione nell'auto in metri: p.x lunghezza, p.y larghezza, p.z altezza.
POSTO = """float3 p = float3(A.x, 1.0 - A.y, B.x);
float polvere = saturate((0.42 - p.z) * 1.7) * 0.4;
"""
FIOCCHI = """float2 g = float2(p.x + p.z * 0.7, p.y + p.z) * 700.0; float vicino = saturate(1.2 - max(fwidth(g.x), fwidth(g.y)));
float3 c = C * (1.0 + vicino * 0.35 * (frac(sin(dot(floor(g), float2(12.9898, 78.233))) * 43758.5453) - 0.4));
return lerp(c, float3(0.075, 0.062, 0.05), polvere);"""


def materiali_veri(elenco):
    """Auto, persone, attrezzi e alberi: ogni materiale e descritto in veri.json."""
    P, fatti = unreal.MaterialProperty, {}
    for nome, d in elenco.items():
        m = nuovo_materiale("vero_" + nome)
        for i, tipo in enumerate(("colore", "orm", "normale")):
            if tipo not in d:
                continue
            t = importa(os.path.join(MODELLI, "unreal", d[tipo]), "/Game/Motore/Texture", f"T_vero_{nome}_{tipo}")
            if tipo != "colore":
                imposta(t, srgb=False, compression_settings=unreal.TextureCompressionSettings.TC_NORMALMAP if tipo == "normale" else unreal.TextureCompressionSettings.TC_MASKS)
            if tipo == "normale":
                imposta(t, flip_green_channel=True)
            EAL.save_loaded_asset(t)
            e = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -400, i * 280)
            e.set_editor_property("texture", t)
            if tipo == "colore":
                MEL.connect_material_property(e, "RGB", P.MP_BASE_COLOR)
                if d["ritaglio"]:
                    imposta(m, blend_mode=unreal.BlendMode.BLEND_MASKED)
                    MEL.connect_material_property(e, "A", P.MP_OPACITY_MASK)
            elif tipo == "orm":
                e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
                MEL.connect_material_property(e, "G", P.MP_ROUGHNESS)
                MEL.connect_material_property(e, "B", P.MP_METALLIC)
            else:
                e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                MEL.connect_material_property(e, "RGB", P.MP_NORMAL)
        F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
        if "vernice" in d:  # sotto uno strato di vernice trasparente
            imposta(m, shading_model=unreal.MaterialShadingModel.MSM_CLEAR_COAT)
            costante(m, 1.0, P.MP_CUSTOM_DATA0, 600)
            costante(m, .05, P.MP_CUSTOM_DATA1, 700)
            uno, due = [MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 200 * k) for k in (0, 1)]
            due.set_editor_property("coordinate_index", 1)
            base = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -900, 400)
            base.set_editor_property("constant", unreal.LinearColor(*d["base"], 1))
            costante(m, d["metallo"], P.MP_METALLIC, 400)
            formula(m, 0, POSTO + FIOCCHI, F3, P.MP_BASE_COLOR, A=(uno, ""), B=(due, ""), C=(base, ""))
            formula(m, 300, POSTO + f"return lerp({d['ruvido']}, 0.75, polvere * 1.6);", F1, P.MP_ROUGHNESS, A=(uno, ""), B=(due, ""))
            fatti[nome] = finisci(m)
            continue
        if "superficie" in d:
            uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 0)
            imposta(uv, u_tiling=1 / d["passo"], v_tiling=1 / d["passo"])
            for t, tipo, y in zip(superficie(d["superficie"]), ("NORMAL", "MASKS"), (0, 280)):
                e = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -650, y)
                e.set_editor_property("texture", t)
                e.set_editor_property("sampler_type", getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + tipo))
                MEL.connect_material_expressions(uv, "", e, "UVs")
                if tipo == "NORMAL":
                    MEL.connect_material_property(e, "RGB", P.MP_NORMAL)
                else:
                    formula(m, 300, f"return saturate({d['ruvido']} + (K.g - 0.5) * 0.3);", F1, P.MP_ROUGHNESS, K=(e, "RGB"))
        if "colore" not in d:
            costante(m, tuple(d["base"]), P.MP_BASE_COLOR, 0)
        if "superficie" in d:
            costante(m, d["metallo"], P.MP_METALLIC, 400)
        elif "orm" not in d:
            costante(m, d["ruvido"], P.MP_ROUGHNESS, 300)
            costante(m, d["metallo"], P.MP_METALLIC, 400)
        if d["vetro"]:
            imposta(m, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
            costante(m, .25, P.MP_OPACITY, 500)
        if nome == "auto_vernice":
            imposta(m, shading_model=unreal.MaterialShadingModel.MSM_CLEAR_COAT)
            costante(m, 1.0, P.MP_CUSTOM_DATA0, 600)
            costante(m, .06, P.MP_CUSTOM_DATA1, 700)
        fatti[nome] = finisci(m)
    return fatti


def metti(modello, etichetta, pos, giro=0, scala=1, cofano=0):
    a = ATTORI.spawn_actor_from_object(modello, ue(pos))
    a.set_actor_label(etichetta)
    a.set_actor_rotation(unreal.Rotator(roll=0, pitch=cofano, yaw=-giro), False)
    a.set_actor_scale3d(unreal.Vector(scala, scala, scala))
    return a


# I capitoli costruiti dal gioco: codice della mappa e nome della classe.
DAL_CODICE = {"a2": "Aspirazione", "a3": "Cilindro", "c1": "Testata", "e1": "Turbina", "a4": "Coppa", "a5": "Raffreddamento", "d3": "Ventola", "c2": "Serbatoio", "a6": "Impianto", "f1": "Radio", "a9": "Notte", "d4": "Banco", "c4": "Abitacolo", "d1": "Cambio", "d2": "Freni", "f2": "Parabrezza", "a7": "Distribuzione", "a8": "Bullone", "d5": "Sospensione", "d6": "Blocchetto"}


def crea_mappa(codice, d, pezzi, modelli, veri):
    percorso = f"/Game/Mappe/{codice}_{''.join(c if c.isalnum() and c.isascii() else '_' for c in d['nome'].lower())}"
    if EAL.does_asset_exist(percorso):  # new_level non sovrascrive: riapro la mappa e la svuoto
        pronta = LIVELLI.load_level(percorso)
        ATTORI.destroy_actors(ATTORI.get_all_level_actors())
    else:
        pronta = LIVELLI.new_level(percorso)
    if not pronta:
        raise RuntimeError(f"Mappa non creata: {percorso}")
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    dose = d.get("dose", 1)
    if codice not in DAL_CODICE:  # qui stanza e luci le crea il codice del gioco
        for p in pezzi:
            if codice == "b1" and "motore" in p["nome"]:
                continue  # qui il cofano e chiuso
            a = ATTORI.spawn_actor_from_object(modelli[p["nome"]], ue(p["pos"]))
            a.set_actor_label(p["nome"])
            if "_dyn_" in p["nome"]:
                a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        for nome, pos, giro, scala, cofano in veri.get(codice, []):
            a = metti(modelli[nome], nome, pos, giro, scala, cofano)
            if nome in ("auto_scura", "auto_cofano", "auto_dentro", "scheda", "mano_scheda"):  # li muove il gioco
                a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        for x, y, h, k in d.get("alberi", []):
            metti(modelli[f"vero_abete{k}"], "abete", (x, y, -.3), x * 40, h)
        for l in d["luci"]:
            faro = l["tipo"] == "faro"
            rot = unreal.MathLibrary.find_look_at_rotation(ue(l["pos"]), ue(l["mira"])) if faro else unreal.Rotator()
            a = ATTORI.spawn_actor_from_class(unreal.SpotLight if faro else unreal.PointLight, ue(l["pos"]), rot)
            c = a.light_component
            c.set_mobility(unreal.ComponentMobility.MOVABLE)
            # Sorgenti larghe: ombre morbide e niente punti accecanti
            imposta(c, intensity_units=unreal.LightUnits.CANDELAS, attenuation_radius=8000, volumetric_scattering_intensity=1.0, source_radius=6 if codice in ("a1", "b1") else 60, soft_source_radius=20 if codice in ("a1", "b1") else 160)
            c.set_intensity(l["watt"] * dose / (4 * math.pi))
            c.set_light_color(unreal.LinearColor(*l["colore"], 1))
            c.set_cast_shadows(bool(l.get("ombra", True)))
            if faro:
                c.set_outer_cone_angle(min(l["cono"] / 2, 80))
                c.set_inner_cone_angle(min(l["cono"] / 2, 80) * .5)
    modo = DAL_CODICE.get(codice, "Officina" if codice == "a1" else "Esplorazione")
    mondo.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, f"/Script/FuoriGiri.{modo}GameMode"))
    x, y, z, gradi = d["inizio"]
    ATTORI.spawn_actor_from_class(unreal.PlayerStart, ue((x, y, z + 1)), unreal.Rotator(roll=0, pitch=0, yaw=-gradi))
    # Nebbia: un velo ovunque e uno strato basso, piu denso, vicino al suolo o al liquido
    aria, tinta = d.get("aria", {}), d["tinta"]
    n = ATTORI.spawn_actor_from_class(unreal.ExponentialHeightFog, ue((0, 0, aria.get("base", z)))).component
    f, chiara = unreal.LinearColor(*[t * aria.get("chiara", .16) * .3 for t in tinta], 1), aria.get("quanta", .5)
    imposta(n, fog_density=d["nebbia"], fog_height_falloff=.02, enable_volumetric_fog=True, fog_inscattering_luminance=f)
    basso = unreal.ExponentialHeightFogData()
    imposta(basso, fog_density=chiara * .12, fog_height_falloff=min(2, aria.get("cala", .8)), fog_height_offset=0)
    imposta(n, second_fog_data=basso)
    v = ATTORI.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector())
    v.set_editor_property("unbound", True)
    s = v.get_editor_property("settings")
    for k, val in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=12.0, bloom_intensity=.3, vignette_intensity=.4, film_grain_intensity=.08, color_contrast=unreal.Vector4(1.06, 1.06, 1.06, 1), color_saturation=unreal.Vector4(.94, .94, .94, 1), scene_color_tint=unreal.LinearColor(*[.88 + .12 * t for t in tinta], 1)).items():
        imposta(s, **{"override_" + k: True, k: val})
    v.set_editor_property("settings", s)
    LIVELLI.save_current_level()
    unreal.log(f"Mappa pronta: {codice} {d['nome']}")


def leggi(nome):
    with open(os.path.join(MODELLI, "unreal", nome + ".json"), encoding="utf-8") as f:
        return json.load(f)


def tutto():
    livelli, veri = leggi("atmosfera"), leggi("veri")
    pezzi = {c: leggi({"b1": "a1", "c3": "a9", "b2": "a9", "f1": "a6", "f2": "a9", "d5": "a9", "d6": "a9"}.get(c, c)) for c in livelli}
    # L'auto principale puo mancare (licenza da chiarire): al suo posto va la coupe
    if not os.path.exists(os.path.join(MODELLI, "unreal", "vera_auto.fbx")):
        unreal.log_warning("Manca vera_auto.fbx: uso la coupe al suo posto")
        for c, L in veri["dove"].items():
            veri["dove"][c] = [["vera_coupe"] + v[1:] if v[0] == "vera_auto" else v for v in L if v[0] != "vera_cofano"]
    # FUORIGIRI_MAPPE="a1 a2" rifa solo quelle mappe e i loro modelli
    solo = os.environ.get("FUORIGIRI_MAPPE", "").split()
    if solo:
        livelli = {c: d for c, d in livelli.items() if c in solo}
        pezzi = {c: L for c, L in pezzi.items() if c in solo}
        veri["dove"] = {c: L for c, L in veri["dove"].items() if c in solo}
    mat = crea_materiali()
    mat.update(materiali_veri(veri["materiali"]))
    mat["condotto"] = mat["alluminio"]
    nomi = {p["nome"] for L in pezzi.values() for p in L} | {v[0] for L in veri["dove"].values() for v in L} | {f"vero_abete{k}" for k in range(4)}
    modelli = {n: importa_modello(n, mat) for n in sorted(nomi)}
    for codice, d in livelli.items():
        crea_mappa(codice, d, pezzi[codice], modelli, veri["dove"])
    unreal.log(f"Fuori Giri: create {len(livelli)} mappe in /Game/Mappe")


if __name__ == "__main__":
    tutto()
