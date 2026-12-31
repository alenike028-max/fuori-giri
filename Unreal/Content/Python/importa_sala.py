"""Importa i pezzi di cilindro e condotto (Strumenti/crea_sala.py e crea_condotto.py), e i loro materiali."""
import glob
import os
import unreal
import attiva_nanite
import importa_ambienti as ia

MEL, P = unreal.MaterialEditingLibrary, unreal.MaterialProperty
CARTELLA = "/Game/Motore/Sala"
FUNZ = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/"
RIFAI = os.environ.get("FUORIGIRI_REIMPORTA") == "1"
# Superficie (Strumenti/crea_superfici.py), tinta, ruvido minimo e massimo, metallo, sporco, usura degli spigoli, centimetri per ripetizione.
MOTORE = {
    "canna": ("levigata", (.62, .49, .40), .18, .42, 1.0, .16, .5, 260),
    "pistone": ("fusa", (.56, .55, .54), .28, .55, 1.0, .40, .8, 90),
    "metallo": ("spazzolata", (.58, .59, .62), .20, .48, 1.0, .35, .7, 170),
    "acciaio": ("spazzolata", (.50, .51, .53), .22, .52, 1.0, .45, .8, 170),
    "alluminio": ("fusa", (.62, .63, .65), .33, .46, 1.0, .14, .35, 75),
    "ghisa": ("fusa", (.17, .165, .16), .45, .80, .85, .45, .9, 260),
    "ottone": ("spazzolata", (.80, .56, .27), .18, .42, 1.0, .22, .7, 170),
    "rame": ("spazzolata", (.80, .43, .30), .18, .46, 1.0, .4, .7, 170),
    "scuro": ("stampata", (.030, .031, .034), .35, .65, .0, .3, .3, 130),
    "plastica": ("stampata", (.026, .027, .030), .34, .62, .0, .45, .35, 130),
    "nylon": ("stampata", (.040, .041, .045), .25, .50, .0, .30, .4, 130),
    "gomma": ("gommosa", (.030, .030, .032), .55, .88, .0, .50, .15, 150),
    "carta": ("fibrosa", (.74, .56, .33), .75, .98, .0, .55, .0, 130),
    "bianco": ("stampata", (.82, .80, .74), .10, .28, .0, .25, .0, 200),
    "azzurro": ("gommosa", (.020, .13, .36), .28, .55, .0, .20, .1, 150),
    "rosso": ("gommosa", (.36, .028, .020), .35, .60, .0, .35, .1, 300),
    "giallo": ("gommosa", (.72, .42, .012), .30, .60, .0, .2, .1, 200),
    "rosso_plastica": ("stampata", (.40, .022, .016), .16, .42, .0, .15, .1, 170),
    "blu": ("gommosa", (.012, .045, .22), .28, .55, .0, .20, .1, 150),
    "tela": ("fibrosa", (.50, .45, .36), .8, .98, .0, .3, .0, 60),
    "olio": ("stampata", (.42, .17, .018), .02, .07, .25, .0, .0, 1200),
    "acqua": ("stampata", (.012, .014, .015), .015, .05, .0, .0, .0, 900),
    "ghiaccio": ("stampata", (.42, .62, .74), .04, .30, .0, .0, .0, 420),
    "brina": ("fibrosa", (.74, .82, .88), .60, .92, .0, .05, .0, 80),
    "pietra": ("fusa", (.30, .25, .20), .75, .98, .0, .4, .0, 90),
    "foglia": ("fibrosa", (.33, .16, .055), .55, .85, .0, .5, .0, 120),
    "condensa": ("stampata", (.12, .14, .16), .05, .60, .0, .0, .0, 300),
    "goccia": ("stampata", (.02, .03, .04), .03, .05, .0, .0, .0, 900),
}
# Superfici fotografate (Strumenti/prepara_superfici.py): superficie, tinta, ruvido minimo e massimo, sporco, usura, centimetri, vernice che salta.
# L'alluminio e la carta del filtro restano quelli dell'aspirazione, che al proprietario piacciono (30/12/2026).
FOTO = {
    "metallo": ("foto_graffiato", (.56, .57, .59), .20, .50, .16, .7, 130, 0),
    "acciaio": ("foto_spazzolato", (.52, .53, .55), .22, .46, .18, .8, 150, 0),
    "ghisa": ("foto_ghisa", (.20, .195, .19), .34, .74, .22, .9, 170, 0),
    "ottone": ("foto_ottone", (.78, .54, .25), .16, .42, .12, .7, 160, 0),
    "rame": ("foto_ottone", (.78, .40, .27), .16, .44, .18, .7, 140, 0),
    "scuro": ("foto_polvere", (.036, .037, .040), .42, .70, .14, .5, 110, 0),
    "verniciato": ("foto_polvere", (.050, .056, .062), .34, .62, .16, .7, 140, 0),
    "plastica": ("foto_plastica", (.030, .031, .034), .28, .66, .16, .35, 150, 0),
    "nylon": ("foto_plastica", (.040, .041, .045), .24, .56, .14, .4, 120, 0),
    "gomma": ("foto_gomma", (.030, .030, .032), .52, .86, .22, .15, 130, 0),
    "bianco": ("foto_plastica", (.78, .76, .70), .14, .42, .12, .0, 170, 0),
    "azzurro": ("foto_vernice", (.018, .11, .34), .14, .46, .14, .5, 330, 1),
    "rosso": ("foto_vernice", (.40, .022, .014), .14, .46, .14, .5, 330, 1),
    "giallo": ("foto_vernice", (.74, .43, .010), .20, .50, .12, .5, 240, 1),
    "rosso_plastica": ("foto_plastica", (.42, .022, .016), .14, .42, .10, .25, 170, 0),
    "blu": ("foto_vernice", (.012, .045, .22), .18, .48, .14, .5, 330, 1),
    "tela": ("foto_stoffa", (.50, .45, .36), .80, .98, .15, .0, 45, 0),
    "legno": ("foto_legno", (.36, .215, .115), .34, .72, .22, .3, 420, 0),
    "pelle": ("foto_pelle", (.034, .034, .037), .36, .60, .10, .2, 95, 0),
    "pelle_grande": ("foto_pelle", (.075, .073, .076), .42, .70, .16, .2, 520, 0),  # la grana vista da chi e alto otto millimetri
    "foglio": ("foto_foglio", (.80, .77, .69), .60, .90, .12, .0, 240, 0),
}
for k, (sup, tinta, r0, r1, sporco, usura, passo, salta) in FOTO.items():
    MOTORE[k] = (sup, tinta, r0, r1, MOTORE[k][4] if k in MOTORE else 0.0, sporco, usura, passo)
# Quello che si guarda a mezzo metro vuole una grana piu fine.
for k in ("metallo", "ottone", "rame", "alluminio", "acciaio", "ghisa", "gomma", "plastica"):
    MOTORE[k + "_fine"] = MOTORE[k][:-1] + (38,)
# Quanto si vede la grana fine da vicino: i liquidi e il ghiaccio non ne hanno, la carta e la gomma poca.
GRANA = {"olio": 0.0, "acqua": 0.0, "ghiaccio": .15, "brina": .4, "foglio": .25, "carta": .5, "gomma": .6, "nylon": .5, "plastica": .5, "bianco": .3, "tela": .5, "pelle": .5, "foglia": .5}
FAMIGLIE = ("sala", "varco", "condotto", "testata", "turbina", "coppa", "raffr", "vent", "serb", "imp", "rad", "notte", "banco", "abit", "cambio", "freni", "vetro", "ingresso", "garage", "guasto", "distr", "bull", "sosp", "bloc")
# Questi si toccano per come sono fatti: la collisione e la loro forma (ABancoGameMode::Vero e simili).
TOCCABILI = {"banco_" + k for k in ("batteria", "bussole", "foto", "tazza", "straccio", "oliatore", "nastro", "morsa", "scatola", "fiammiferi", "radiolina", "pennarello")}
SPECIALI = {("sala_parete", "metallo"): "canna", ("sala_pistone", "metallo"): "pistone"}
SPECIALI.update({(pezzo, k): k + "_fine" for pezzo in ("sala_chiave", "sala_guasto", "sala_candela", "sala_tubo") for k in ("metallo", "ottone", "rame")})


def nodo(m, classe, x, y, **v):
    e = MEL.create_material_expression(m, classe, x, y)
    for k, w in v.items():
        e.set_editor_property(k, w)
    return e


def lega(a, uscita, b, ingresso):
    if not MEL.connect_material_expressions(a, uscita, b, ingresso):
        raise RuntimeError(f"Collegamento non riuscito: {a.get_name()}.{uscita} -> {b.get_name()}.{ingresso}")


def esce(a, uscita, dove):
    if not MEL.connect_material_property(a, uscita, dove):
        raise RuntimeError(f"Uscita non riuscita: {a.get_name()}.{uscita} -> {dove}")


def numero(m, nome, valore, y):
    return nodo(m, unreal.MaterialExpressionScalarParameter, -1300, y, parameter_name=nome, default_value=valore)


def colore(m, nome, valore, y):
    return nodo(m, unreal.MaterialExpressionVectorParameter, -1300, y, parameter_name=nome, default_value=unreal.LinearColor(*valore, 1))


FORO = """// Dentro il cunicolo dell'uscita la parete non si disegna; davanti al bordo si libera anche lo spazio della flangia.
float3 d = Posto - Dove; float avanti = dot(d.xy, Verso.xy), lato = dot(d.xy, float2(-Verso.y, Verso.x));
float2 mezzo = avanti < -4.0 ? float2(88.0, 62.0) : float2(62.0, 40.0);
float2 q = abs(float2(lato, d.z - 56.0)) - mezzo; float fuori = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 26.0;
return (Aperto > 0.5 && avanti > -95.0 && avanti < 385.0 && fuori < 0.0) ? 0.0 : 1.0;"""


def foro(m):
    """L'apertura dell'uscita: conta solo nelle istanze MI_<nome>_foro, che sono ritagliate. Le altre restano opache e non costano di piu."""
    e = nodo(m, unreal.MaterialExpressionCustom, -500, 2300, code=FORO, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, description="Foro")
    ingressi = {"Posto": nodo(m, unreal.MaterialExpressionWorldPosition, -1300, 2300), "Dove": colore(m, "ForoDove", (0, 0, 0), 2400), "Verso": colore(m, "ForoVerso", (1, 0, 0), 2550), "Aperto": numero(m, "Foro", 0.0, 2700)}
    voci = []
    for k in ingressi:
        v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
    e.set_editor_property("inputs", voci)
    for k, da in ingressi.items():
        lega(da, "", e, k)
    esce(e, "", P.MP_OPACITY_MASK)


def forate(nomi):
    """Di ogni materiale la copia ritagliata, che il gioco usa solo attorno all'uscita (CapitoloGameMode::ApriParete)."""
    for nome in nomi:
        p = f"{CARTELLA}/MI_{nome}_foro"
        if ia.EAL.does_asset_exist(p) and not RIFAI:
            continue
        i = unreal.load_asset(p) if ia.EAL.does_asset_exist(p) else ia.AT.create_asset(f"MI_{nome}_foro", CARTELLA, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(i, unreal.load_asset(f"{CARTELLA}/MI_{nome}"))
        o = i.get_editor_property("base_property_overrides")
        o.set_editor_property("override_blend_mode", True)
        o.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        i.set_editor_property("base_property_overrides", o)
        MEL.update_material_instance(i)
        ia.EAL.save_loaded_asset(i)


def metallo(nome, mondo):
    """Metallo graffiato e colorabile. mondo=True proietta i graffi nello spazio, per i blocchi stirati."""
    m = ia.nuovo_materiale(nome)
    m.set_editor_property("two_sided", False)
    grana, rilievo = (unreal.load_asset(f"/Game/Motore/Texture/T_acciaio_{t}") for t in ("colore", "normale"))
    passo = numero(m, "Passo", 400, 0)
    if mondo:
        misura = nodo(m, unreal.MaterialExpressionAppendVector, -1100, 0); lega(passo, "", misura, "A"); lega(passo, "", misura, "B")
        misura3 = nodo(m, unreal.MaterialExpressionAppendVector, -1000, 0); lega(misura, "", misura3, "A"); lega(passo, "", misura3, "B")
        o = nodo(m, unreal.MaterialExpressionTextureObject, -1100, 150, texture=grana)
        g = nodo(m, unreal.MaterialExpressionMaterialFunctionCall, -800, 0, material_function=unreal.load_asset(FUNZ + "WorldAlignedTexture"))
        lega(o, "", g, "TextureObject"); lega(misura3, "", g, "TextureSize")
        graffi = (g, "XYZ Texture")
    else:
        uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1300, 100)
        # Le UV di Blender ripetono ogni 4 metri.
        q = nodo(m, unreal.MaterialExpressionConstant, -1300, 50, r=400.0); rap = nodo(m, unreal.MaterialExpressionDivide, -1150, 50); lega(q, "", rap, "A"); lega(passo, "", rap, "B")
        k = nodo(m, unreal.MaterialExpressionMultiply, -1000, 80); lega(uv, "", k, "A"); lega(rap, "", k, "B")
        t = nodo(m, unreal.MaterialExpressionTextureSample, -800, 0, texture=grana); lega(k, "", t, "UVs")
        n = nodo(m, unreal.MaterialExpressionTextureSample, -800, 600, texture=rilievo, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL); lega(k, "", n, "UVs")
        esce(n, "RGB", P.MP_NORMAL)
        graffi = (t, "RGB")
    grigio = nodo(m, unreal.MaterialExpressionDesaturation, -600, 0); lega(*graffi, grigio, "")
    r = nodo(m, unreal.MaterialExpressionComponentMask, -500, 0, r=True, g=False, b=False, a=False); lega(grigio, "", r, "")
    doppio = nodo(m, unreal.MaterialExpressionMultiply, -400, 0, const_b=2.4); lega(r, "", doppio, "A")
    sporco = nodo(m, unreal.MaterialExpressionLinearInterpolate, -250, 0, const_a=1.0); lega(doppio, "", sporco, "B"); lega(numero(m, "Graffi", .5, 250), "", sporco, "Alpha")
    # Dal colore basso al colore alto secondo l'altezza nella sala.
    pos = nodo(m, unreal.MaterialExpressionWorldPosition, -1300, 800)
    z = nodo(m, unreal.MaterialExpressionComponentMask, -1150, 800, r=False, g=False, b=True, a=False); lega(pos, "", z, "")
    quota = nodo(m, unreal.MaterialExpressionDivide, -1000, 800, const_b=1150.0); lega(z, "", quota, "A")
    sat = nodo(m, unreal.MaterialExpressionSaturate, -900, 800); lega(quota, "", sat, "")
    tinta = nodo(m, unreal.MaterialExpressionLinearInterpolate, -400, 400)
    lega(colore(m, "TintaBassa", (.5, .5, .5), 350), "", tinta, "A"); lega(colore(m, "Tinta", (.5, .5, .5), 550), "", tinta, "B"); lega(sat, "", tinta, "Alpha")
    base = nodo(m, unreal.MaterialExpressionMultiply, -100, 200); lega(sporco, "", base, "A"); lega(tinta, "", base, "B")
    esce(base, "", P.MP_BASE_COLOR)
    esce(numero(m, "Ruvido", .4, 1000), "", P.MP_ROUGHNESS)
    esce(numero(m, "Metallo", .8, 1100), "", P.MP_METALLIC)
    foro(m)
    return ia.finisci(m)


BASE = """
// Lo sporco sta dove si ferma davvero: nelle pieghe e nei pori. Le macchie grandi contano poco, se no da vicino sembrano nuvole.
// Le chiazze larghe delle fotografie si tolgono confrontandole con la stessa foto, sfocata: resta la grana, che e quella che si guarda.
float3 F = Foto * lerp(1.0, clamp(0.40 / max(0.06, dot(FotoLarga, float3(0.333, 0.333, 0.333))), 0.55, 1.8), 0.78);
float mb = saturate(0.5 + (Masc.b - Larga.b) * 1.25 + (Larga.b - 0.5) * 0.28), mg = saturate(0.5 + (Masc.g - Larga.g) * 1.15 + (Larga.g - 0.5) * 0.35), mr = saturate(Masc.r + (1.0 - Larga.r) * 0.65);
float nuv = Sporco.r * 0.35 + Sporco2.r * 0.65, cola = Sporco.g, fine = lerp(0.5, Micro.g, Vicino), graffio = lerp(0.5, Micro.b, Vicino);
float s = saturate((nuv * 0.13 + cola * 0.26 + Usura.g * 1.00 + (1.0 - mr) * 1.0 + (0.5 - fine) * 0.60 - 0.37) * 2.1) * QuantoSporco * 0.85;
float u = saturate((Usura.r * 1.7 + nuv * 0.25 + graffio * 0.60 - 0.80) * 3.0) * QuantaUsura * saturate(Usura.r * 6.0);
float salta = Masc.b * Schegge;
float3 c = lerp(Tinta * lerp(0.74, 1.16, mb), Tinta * F * 2.5, QuantaFoto) * lerp(0.55, 1.0, mr) * lerp(1.0, lerp(0.80, 1.20, graffio), Grana);
c = lerp(c, float3(0.50, 0.50, 0.51), salta);
c = lerp(c, c * float3(0.34, 0.27, 0.20) + float3(0.010, 0.007, 0.004), s);
float metallo = lerp(Metallo, 1.0, salta) * (1.0 - 0.75 * s);
c = lerp(c, Metallo > 0.5 ? saturate(Tinta * 1.35 + 0.05) : saturate(Tinta * 2.2 + 0.03), u);
float r = saturate(lerp(RuvidoMin, RuvidoMax, mg) + (fine - 0.5) * 0.34 * Grana);
r = lerp(r, 0.86, s * 0.85); r = max(lerp(r, RuvidoMin * 0.9, u), 0.02);
"""


def misto(m, x, y, codice, uscita, ingressi):
    e = nodo(m, unreal.MaterialExpressionCustom, x, y, code=BASE + codice, output_type=uscita, description="Motore")
    voci = []
    for k in ingressi:
        v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
    e.set_editor_property("inputs", voci)
    for k, (da, u) in ingressi.items():
        lega(da, u, e, k)
    return e


def motore(nome):
    """Metalli, gomma, carta e plastica di un motore vero: rilievo a due scale, sporco nelle pieghe, spigoli consumati."""
    rilievo, maschere = ia.superficie("spazzolata"); sporco = ia.superficie("sporco")[0]
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, used_with_instanced_static_meshes=True)
    uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1900, 0)
    q = nodo(m, unreal.MaterialExpressionConstant, -1900, 100, r=400.0)  # le UV di Blender ripetono ogni 4 metri
    rap = nodo(m, unreal.MaterialExpressionDivide, -1750, 50); lega(q, "", rap, "A"); lega(numero(m, "Passo", 170, 1400), "", rap, "B")
    k = nodo(m, unreal.MaterialExpressionMultiply, -1600, 0); lega(uv, "", k, "A"); lega(rap, "", k, "B")
    k2 = nodo(m, unreal.MaterialExpressionMultiply, -1600, 200, const_b=4.3); lega(k, "", k2, "A")
    k3 = nodo(m, unreal.MaterialExpressionMultiply, -1600, 400, const_b=.37); lega(uv, "", k3, "A")
    TS, ST = unreal.MaterialExpressionTextureSampleParameter2D, unreal.MaterialSamplerType
    n1 = nodo(m, TS, -1300, -600, parameter_name="Rilievo", texture=rilievo, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(k, "", n1, "UVs")
    n2 = nodo(m, TS, -1300, -350, parameter_name="Rilievo", texture=rilievo, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(k2, "", n2, "UVs")
    ma = nodo(m, TS, -1300, -100, parameter_name="Maschere", texture=maschere, sampler_type=ST.SAMPLERTYPE_MASKS); lega(k, "", ma, "UVs")
    sp = nodo(m, TS, -1300, 150, parameter_name="Macchie", texture=sporco, sampler_type=ST.SAMPLERTYPE_MASKS); lega(k3, "", sp, "UVs")
    # A due palmi dagli occhi compare una grana undici volte piu fitta: graffi, pori, spazzolatura. Da lontano svanisce, e non frigge.
    k4 = nodo(m, unreal.MaterialExpressionMultiply, -1600, 600, const_b=10.7); lega(k, "", k4, "A")
    k5 = nodo(m, unreal.MaterialExpressionMultiply, -1600, 800, const_b=1.93); lega(uv, "", k5, "A")
    micro_r, micro_m, *_ = ia.superficie("foto_graffiato")
    n3 = nodo(m, TS, -1300, 1150, parameter_name="MicroRilievo", texture=micro_r, sampler_type=ST.SAMPLERTYPE_NORMAL); lega(k4, "", n3, "UVs")
    mi = nodo(m, TS, -1300, 1400, parameter_name="MicroMaschere", texture=micro_m, sampler_type=ST.SAMPLERTYPE_MASKS); lega(k4, "", mi, "UVs")
    sp2 = nodo(m, TS, -1300, 1650, parameter_name="Macchie", texture=sporco, sampler_type=ST.SAMPLERTYPE_MASKS); lega(k5, "", sp2, "UVs")
    fondo = nodo(m, unreal.MaterialExpressionPixelDepth, -1700, 1000)
    vicino = nodo(m, unreal.MaterialExpressionCustom, -1500, 1000, code="return saturate(1.15 - D / 330.0);", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, description="Vicino")
    vd = unreal.CustomInput(); vd.set_editor_property("input_name", "D"); vicino.set_editor_property("inputs", [vd]); lega(fondo, "", vicino, "D")
    vc = nodo(m, unreal.MaterialExpressionVertexColor, -1300, 400)
    foto = nodo(m, TS, -1300, 900, parameter_name="Foto", texture=ia.superficie("foto_graffiato")[2], sampler_type=ST.SAMPLERTYPE_COLOR); lega(k, "", foto, "UVs")
    larghi = dict(mip_value_mode=unreal.TextureMipValueMode.TMVM_MIP_BIAS, const_mip_value=5)
    foto_l = nodo(m, TS, -1300, 1900, parameter_name="Foto", texture=ia.superficie("foto_graffiato")[2], sampler_type=ST.SAMPLERTYPE_COLOR, **larghi); lega(k, "", foto_l, "UVs")
    ma_l = nodo(m, TS, -1300, 2150, parameter_name="Maschere", texture=maschere, sampler_type=ST.SAMPLERTYPE_MASKS, **larghi); lega(k, "", ma_l, "UVs")
    ing = {"Foto": (foto, "RGB"), "FotoLarga": (foto_l, "RGB"), "Masc": (ma, "RGB"), "Larga": (ma_l, "RGB"), "Sporco": (sp, "RGB"), "Sporco2": (sp2, "RGB"), "Micro": (mi, "RGB"), "Vicino": (vicino, ""), "Usura": (vc, ""), "Tinta": (colore(m, "Tinta", (.5, .5, .5), 600), "")}
    for i, (nome_, v) in enumerate((("RuvidoMin", .3), ("RuvidoMax", .6), ("Metallo", 1.0), ("QuantoSporco", .4), ("QuantaUsura", .5), ("QuantaFoto", 0.0), ("Schegge", 0.0), ("Grana", 1.0))):
        ing[nome_] = (numero(m, nome_, v, 750 + 110 * i), "")
    F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    esce(misto(m, -500, 0, "return c;", F3, ing), "", P.MP_BASE_COLOR)
    esce(misto(m, -500, 250, "return r;", F1, ing), "", P.MP_ROUGHNESS)
    esce(misto(m, -500, 500, "return metallo;", F1, ing), "", P.MP_METALLIC)
    # Calore, da 0 a 1: il metallo si accende, rosso cupo e poi arancio. Lo muove il gioco (turbina, freni, scarico).
    caldo = {**ing, "Calore": (numero(m, "Calore", 0.0, 1650), "")}
    esce(misto(m, -500, 750, "float h = saturate(saturate(Calore) * 1.16 - (1.0 - nuv) * 0.13 - (1.0 - mb) * 0.17 - s * 0.22); return float3(1.0, 0.050, 0.004) * h * h * 1.7 + float3(1.0, 0.27, 0.035) * pow(h, 4.0) * 1.25;", F3, caldo), "", P.MP_EMISSIVE_COLOR)
    esce(ma, "R", P.MP_AMBIENT_OCCLUSION)
    foro(m)
    e = nodo(m, unreal.MaterialExpressionCustom, -500, -450, code="return normalize(float3(0.6 * A.xy + 0.4 * B.xy + 0.85 * M.xy * V * G, 1.0));", output_type=F3, description="Rilievo")
    voci = []
    for k_ in "ABMVG":
        v = unreal.CustomInput(); v.set_editor_property("input_name", k_); voci.append(v)
    e.set_editor_property("inputs", voci); lega(n1, "RGB", e, "A"); lega(n2, "RGB", e, "B"); lega(n3, "RGB", e, "M"); lega(vicino, "", e, "V"); lega(ing["Grana"][0], "", e, "G")
    esce(e, "", P.MP_NORMAL)
    return ia.finisci(m)


def liquido(nome):
    """Olio e acqua veri: due onde che scorrono, nero se si guarda dentro, ambra ai bordi, e sull'olio un velo d'arcobaleno."""
    m = ia.nuovo_materiale(nome)
    m.set_editor_property("two_sided", False)
    ia.imposta(m, used_with_instanced_static_meshes=True)
    F1, F2, F3 = (getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT" + k) for k in "123")

    def conto(x, y, codice, uscita, **ingressi):
        e = nodo(m, unreal.MaterialExpressionCustom, x, y, code=codice, output_type=uscita, description="Liquido")
        voci = []
        for k in ingressi:
            v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
        e.set_editor_property("inputs", voci)
        for k, (da, u) in ingressi.items():
            lega(da, u, e, k)
        return e
    posto, tempo = nodo(m, unreal.MaterialExpressionWorldPosition, -1700, 0), nodo(m, unreal.MaterialExpressionTime, -1700, 150)
    onde = unreal.load_asset("/Game/Motore/Texture/T_onde_normale")
    n = []
    for i, codice in enumerate(("return P.xy / 520.0 + T * float2(0.0090, 0.0050);", "return P.yx / 190.0 - T * float2(0.0070, 0.0110);")):
        uv = conto(-1450, 260 * i, codice, F2, P=(posto, ""), T=(tempo, ""))
        s = nodo(m, unreal.MaterialExpressionTextureSample, -1150, 260 * i, texture=onde, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL); lega(uv, "", s, "UVs"); n.append(s)
    onda = conto(-800, 0, "return normalize(float3((A.xy + 0.7 * B.xy) * Onda, 1.0));", F3, A=(n[0], "RGB"), B=(n[1], "RGB"), Onda=(numero(m, "Onda", .35, 700), ""))
    esce(onda, "", P.MP_NORMAL)
    f = nodo(m, unreal.MaterialExpressionFresnel, -800, 400, exponent=2.6, base_reflect_fraction=.02)
    esce(conto(-450, 300, "float k = saturate(4.0 * F * (1.0 - F)); return lerp(Dentro, Bordo, saturate(F * 0.85 + 0.04 * A.x)) + Velo * k * (0.5 + 0.5 * cos(6.283 * (F * 2.6 + A.x * 0.9 + B.y * 0.7 + float3(0.0, 0.33, 0.67)))) * 0.16;", F3, B=(n[1], "RGB"), Velo=(numero(m, "Velo", 1.0, 1150), ""), F=(f, ""), A=(n[0], "RGB"), Dentro=(colore(m, "Dentro", (.006, .004, .002), 850), ""), Bordo=(colore(m, "Bordo", (.20, .075, .010), 1000), "")), "", P.MP_BASE_COLOR)
    esce(numero(m, "Ruvido", .035, 1300), "", P.MP_ROUGHNESS)
    esce(numero(m, "Riflesso", .9, 1400), "", P.MP_SPECULAR)
    return ia.finisci(m)


def conto(m, x, y, codice, uscita, **ingressi):
    e = nodo(m, unreal.MaterialExpressionCustom, x, y, code=codice, output_type=uscita, description="Conto")
    voci = []
    for k in ingressi:
        v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
    e.set_editor_property("inputs", voci)
    for k, (da, u) in ingressi.items():
        lega(da, u, e, k)
    return e


def condensa(nome):
    """Il parabrezza appannato visto da dentro: dietro, sfocate, le luci dell'officina; le colature tolgono il velo."""
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, used_with_instanced_static_meshes=True)
    F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    posto, tempo = nodo(m, unreal.MaterialExpressionWorldPosition, -1700, 0), nodo(m, unreal.MaterialExpressionTime, -1700, 150)
    macchie = ia.superficie("sporco")[0]
    s = []
    for i, codice in enumerate(("return float2(P.x, P.z * 1.89) / 900.0;", "return float2(P.x, P.z * 1.89) / 210.0;")):
        uv = conto(m, -1450, 260 * i, codice, unreal.CustomMaterialOutputType.CMOT_FLOAT2, P=(posto, ""))
        t = nodo(m, unreal.MaterialExpressionTextureSample, -1150, 260 * i, texture=macchie, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS); lega(uv, "", t, "UVs"); s.append(t)
    velo = conto(m, -800, 0, """float v = saturate(0.62 + 0.8 * (A.r - 0.5) + 0.5 * (B.r - 0.5));
v *= 1.0 - 0.8 * smoothstep(0.46, 0.74, A.g);
return v * saturate(1.15 - P.z / 1500.0);""", F1, A=(s[0], "RGB"), B=(s[1], "RGB"), P=(posto, ""))
    esce(conto(m, -450, 0, "return float3(0.020, 0.026, 0.031) * V + 0.002;", F3, V=(velo, "")), "", P.MP_BASE_COLOR)
    esce(conto(m, -450, 200, "return lerp(0.12, 0.70, V);", F1, V=(velo, "")), "", P.MP_ROUGHNESS)
    esce(numero(m, "Riflesso", .12, 1000), "", P.MP_SPECULAR)
    esce(conto(m, -450, 400, """float2 q = float2(P.x, P.z * 1.89) + (B.rg - 0.5) * 70.0;
const float4 L[9] = { float4(650, 980, 150, 1), float4(1330, 1360, 95, 0), float4(2050, 820, 185, 0), float4(2480, 1260, 120, 1), float4(3420, 1010, 165, 0), float4(3950, 1450, 105, 1), float4(4700, 860, 190, 0), float4(5420, 1230, 125, 1), float4(6050, 900, 150, 0) };
float3 c = float3(0.030, 0.046, 0.066) * (0.35 + V);
[unroll] for (int i = 0; i < 9; i++)
{
    float d = length(q - L[i].xy) / L[i].z, tremola = 0.94 + 0.06 * sin(T * (1.3 + 0.37 * i) + i * 2.1);
    float m = smoothstep(1.08, 0.90, d) * (0.55 + 0.45 * smoothstep(0.5, 0.95, d));
    c += m * tremola * lerp(float3(0.34, 0.52, 0.80), float3(0.95, 0.52, 0.20), L[i].w) * (0.10 + 0.55 * V);
}
return c * Forza;""", F3, P=(posto, ""), T=(tempo, ""), B=(s[1], "RGB"), V=(velo, ""), Forza=(numero(m, "Forza", 1.0, 900), "")), "", P.MP_EMISSIVE_COLOR)
    return ia.finisci(m)


def caustica(nome):
    """La luce che passa dall'acqua mossa: una rete chiara che corre sulle pareti. E una maschera per i fari."""
    m = ia.nuovo_materiale(nome)
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    posto, tempo = nodo(m, unreal.MaterialExpressionWorldPosition, -1200, 0), nodo(m, unreal.MaterialExpressionTime, -1200, 150)
    esce(conto(m, -500, 0, """float2 p = fmod((P.xy + P.z * float2(0.62, 0.41)) / 330.0 * 6.2832 + 6283.2, 6.2832) - 250.0, i = p;
float c = 1.0, t = T * 0.42;
[unroll] for (int n = 0; n < 4; n++)
{
    float k = t * (1.0 - 3.5 / float(n + 1));
    i = p + float2(cos(k - i.x) + sin(k + i.y), sin(k - i.y) + cos(k + i.x));
    c += 1.0 / length(float2(p.x / (sin(i.x + k) / 0.005), p.y / (cos(i.y + k) / 0.005)));
}
c = 1.17 - pow(c / 4.0, 1.4);
float r = saturate(pow(abs(c), 8.0));
return float3(1, 1, 1) * lerp(0.05, 1.0, r);""", unreal.CustomMaterialOutputType.CMOT_FLOAT3, P=(posto, ""), T=(tempo, "")), "", P.MP_EMISSIVE_COLOR)
    return ia.finisci(m)


def goccia(nome):
    """Una goccia vera: al centro si vede attraverso, il bordo riflette, e in basso raccoglie la luce come una lente."""
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, used_with_instanced_static_meshes=True)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    f = nodo(m, unreal.MaterialExpressionFresnel, -900, 0, exponent=2.4, base_reflect_fraction=.03)
    n = nodo(m, unreal.MaterialExpressionVertexNormalWS, -900, 250)
    esce(colore(m, "Colore", (.10, .13, .16), 500), "", P.MP_BASE_COLOR)
    esce(conto(m, -450, 0, "return saturate(0.03 + 0.34 * F * F);", F1, F=(f, "")), "", P.MP_OPACITY)
    esce(conto(m, -450, 250, "float b = saturate(0.5 - 0.5 * N.z); return float3(0.62, 0.78, 1.0) * Lume * pow(b, 3.0) * (0.25 + 0.75 * F);", F3, F=(f, ""), N=(n, ""), Lume=(numero(m, "Lume", .10, 700), "")), "", P.MP_EMISSIVE_COLOR)
    esce(numero(m, "Ruvido", .04, 850), "", P.MP_ROUGHNESS)
    esce(numero(m, "Riflesso", 1.0, 950), "", P.MP_SPECULAR)
    return ia.finisci(m)


# Pezzi con un materiale tutto loro: non i metalli e le plastiche del motore.
PROPRI = {"condensa": "M_sala_condensa", "goccia": "M_sala_goccia"}
# Dentro, bordo, onda, velo d'arcobaleno, ruvido.
LIQUIDI = {"olio": ((.016, .0065, .0012), (.38, .135, .014), .16, .55, .03), "acqua": ((.004, .007, .008), (.040, .060, .064), .40, 0.0, .02)}


def luminoso(nome, istanze):
    m = ia.nuovo_materiale(nome)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    c = colore(m, "Colore", (1.0, .42, .10), 0)
    f = numero(m, "Forza", 14.0, 200)
    x = nodo(m, unreal.MaterialExpressionMultiply, -600, 0); lega(c, "", x, "A"); lega(f, "", x, "B")
    if istanze:
        m.set_editor_property("used_with_instanced_static_meshes", True)
        d = nodo(m, unreal.MaterialExpressionPerInstanceCustomData, -600, 300, data_index=0, const_default_value=1.0)
        # Nasce quasi bianca, poi si raffredda: gialla, arancio, rosso cupo.
        y = nodo(m, unreal.MaterialExpressionCustom, -300, 0, code="return C * D * lerp(float3(0.55, 0.16, 0.05), float3(1.25, 1.9, 3.2), D * D);", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        voci = []
        for k in ("C", "D"):
            v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
        y.set_editor_property("inputs", voci)
        lega(x, "", y, "C"); lega(d, "", y, "D"); x = y
    esce(x, "", P.MP_EMISSIVE_COLOR)
    return ia.finisci(m)


FUMO = """// Fili e volute: rumore a piu scale che si consuma mentre lo sbuffo si apre.
struct R {
    float h(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
    float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); }
    float f(float2 p) { return n(p) * 0.5 + n(p * 2.1 + 7.3) * 0.28 + n(p * 4.3 + 3.1) * 0.15 + n(p * 8.9) * 0.07; }
} r;
float2 q = UV * 3.2 + frac(Caso * 13.7) * 60.0; q += 1.4 * (float2(r.f(q + Tempo * 0.25), r.f(q + 9.0 - Tempo * 0.2)) - 0.5);
float d = saturate(1.0 - length(UV - 0.5) * 2.0);
return saturate(smoothstep(0.0, 0.75, d + (r.f(q) - 0.5) * 1.1) * smoothstep(0.0, 0.35, d) * 1.5 * D);
"""


def nuvola(nome, fumo=True):
    """Sbuffo morbido, rivolto alla visuale dal codice: opacita diversa per ogni sbuffo."""
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, used_with_instanced_static_meshes=True,
               translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    esce(colore(m, "Tinta", (.85, .85, .85), 0), "", P.MP_BASE_COLOR)
    esce(colore(m, "Chiarore", (.10, .10, .11), 150), "", P.MP_EMISSIVE_COLOR)  # si legge anche in ombra
    uv = nodo(m, unreal.MaterialExpressionTextureCoordinate, -1000, 300)
    c = nodo(m, unreal.MaterialExpressionConstant2Vector, -1000, 400, r=.5, g=.5)
    s = nodo(m, unreal.MaterialExpressionSphereMask, -800, 300, attenuation_radius=.48, hardness_percent=0.0); lega(uv, "", s, "A"); lega(c, "", s, "B")
    d = nodo(m, unreal.MaterialExpressionPerInstanceCustomData, -800, 500, data_index=0, const_default_value=.3)
    if fumo:
        x = nodo(m, unreal.MaterialExpressionCustom, -600, 300, code=FUMO, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        ingressi = {"UV": uv, "D": d, "Caso": nodo(m, unreal.MaterialExpressionPerInstanceRandom, -800, 600), "Tempo": nodo(m, unreal.MaterialExpressionTime, -800, 700)}
        voci = []
        for k in ingressi:
            v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
        x.set_editor_property("inputs", voci)
        for k, e in ingressi.items():
            lega(e, "", x, k)
    else:
        x = nodo(m, unreal.MaterialExpressionMultiply, -600, 300); lega(s, "", x, "A"); lega(d, "", x, "B")
    f = nodo(m, unreal.MaterialExpressionDepthFade, -400, 300, fade_distance_default=12.0); lega(x, "", f, "Opacity")
    esce(f, "", P.MP_OPACITY)
    return ia.finisci(m)


VISIONE = """
float2 c = UV - 0.5;
float r = length(c * float2(1.6, 1.0));
float spinta = Risucchio * 0.6 + Vento * 0.09 * smoothstep(0.2, 0.85, r);
float separa = Colpo * 0.02 + Risucchio * 0.03 + Vento * 0.004 * r;
// L'aria che corre piega appena quello che si vede ai lati: si sente, non si disegna.
if (Vento > 0.01)
{
    float2 d = c / max(r, 0.001); float a = atan2(c.y, c.x), corre = r * 9.0 - Tempo * 5.0;
    float onda = sin(a * 7.0 + corre) * 0.5 + sin(a * 13.0 - corre * 1.7 + 2.0) * 0.3 + sin(a * 23.0 + corre * 2.6) * 0.2;
    c += d * onda * Vento * 0.0028 * smoothstep(0.25, 0.9, r);
}
float2 QUI = 0.5 + c;
float3 s = SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(QUI), 14), 14, true).rgb;
if (spinta + separa > 0.0005)
{
    // Lo schermo si avvita e corre verso il centro.
    float g = Risucchio * Risucchio * 2.6 * saturate(1.0 - r);
    float2 q = float2(c.x * cos(g) - c.y * sin(g), c.x * sin(g) + c.y * cos(g));
    float grana = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy, float2(0.06711056, 0.00583715))));
    s = 0;
    for (int i = 0; i < 12; ++i)
    {
        float k = 1.0 - spinta * (i + grana) / 12.0;
        s.r += SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(0.5 + q * k * (1.0 - separa * r)), 14), 14, true).r;
        s.g += SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(0.5 + q * k), 14), 14, true).g;
        s.b += SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(0.5 + q * k * (1.0 + separa * r) ), 14), 14, true).b;
    }
    s /= 12.0;
}
s *= 1.0 - saturate(Risucchio * 1.2 + Vento * 0.35) * smoothstep(0.25, 1.0, r);
s = lerp(s, float3(1.0, 0.88, 0.65), Lampo);
if (Palpebre > 0.001)
{
    float luce = (1.0 - Palpebre) * 0.75;
    float bordo = abs(c.y) + 0.35 * c.x * c.x;
    s *= smoothstep(luce, luce - 0.14, bordo);
}
return s;
"""


def visione(nome):
    """Quello che succede agli occhi di Elia: risucchio, vento, colpi, lampi e palpebre. A riposo il codice la spegne."""
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    scena = nodo(m, unreal.MaterialExpressionSceneTexture, -900, -300, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    uv = nodo(m, unreal.MaterialExpressionScreenPosition, -900, 0)
    ingressi = [("Scena", scena, "Color"), ("UV", uv, "ViewportUV"), ("Tempo", nodo(m, unreal.MaterialExpressionTime, -900, 150), "")]
    ingressi += [(k, numero(m, k, 0.0, 300 + 100 * i), "") for i, k in enumerate(("Risucchio", "Vento", "Colpo", "Lampo", "Palpebre"))]
    x = nodo(m, unreal.MaterialExpressionCustom, -400, 0, code=VISIONE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, description="Visione")
    voci = []
    for k, _, _ in ingressi:
        v = unreal.CustomInput()
        v.set_editor_property("input_name", k)
        voci.append(v)
    x.set_editor_property("inputs", voci)
    for k, e, uscita in ingressi:
        lega(e, uscita, x, k)
    esce(x, "", P.MP_EMISSIVE_COLOR)
    return ia.finisci(m)


QUADRANTE = """
// Tutto cio che si disegna sullo schermo. Modo 0: contagiri, 1: velo scuro sfumato, 2: tasto, 3: punto, 4: filo.
float2 p = (UV - 0.5) * 2.0; float px = max(fwidth(p.x), 0.0001); float3 c = Colore; float a = 0.0;
if (Modo < 0.5)
{
    float r = length(p), giro = atan2(p.x, -p.y) / 3.14159265; // -1..1, zero in alto
    float t = giro / 0.75 * 0.5 + 0.5; float quante = 40.0; float dentro = step(0.0, t) * step(t, 1.0);
    float n = floor(t * quante), via = abs(frac(t * quante) - 0.5) / quante * 0.75 * 6.2831853 * r;
    float grossa = step(abs(fmod(n, 5.0) - 2.0), 0.1);
    float tacca = (1.0 - smoothstep(0.012, 0.012 + px * 1.5, via)) * smoothstep(px, 0.0, abs(r - lerp(0.855, 0.835, grossa)) - lerp(0.045, 0.065, grossa)) * dentro;
    float acceso = smoothstep(-0.5, 0.5, Riempi * (quante + 1.0) - n - 0.5) * step(0.001, Riempi); float rossa = smoothstep(0.80, 0.86, t);
    float3 calda = lerp(float3(1.0, 0.66, 0.30), float3(1.0, 0.13, 0.05), rossa);
    float vetro = smoothstep(1.0, 0.55, r) * 0.55; c = 0; a = vetro;
    float bordo = smoothstep(px * 1.5, 0.0, abs(r - 0.955) - 0.004) * dentro * 0.35 * lerp(1.0, 1.0 + rossa, 1.0);
    float3 spenta = lerp(float3(0.85, 0.86, 0.88), float3(0.95, 0.25, 0.18), rossa);
    float luce = tacca * lerp(0.38, 1.0, acceso); c = lerp(c, lerp(spenta, calda, acceso), saturate(luce / max(luce + a * (1.0 - luce), 0.001))); a = luce + a * (1.0 - luce);
    c = lerp(c, spenta, bordo / max(bordo + a, 0.001)); a = max(a, bordo);
    float alone = exp(-pow((r - 0.85) / 0.10, 2.0)) * acceso * dentro * 0.35 + exp(-pow((t - Riempi) * 26.0, 2.0) - pow((r - 0.85) / 0.09, 2.0)) * 0.6 * step(0.001, Riempi) * step(Riempi, 0.999);
    c += calda * alone * 0.8; a = saturate(a + alone * 0.6);
}
else if (Modo < 1.5) { a = pow(saturate(1.0 - p.x * p.x), 1.5) * pow(saturate(1.0 - p.y * p.y), 1.5); }
else if (Modo < 2.5)
{
    float2 lato = float2(Riempi, 1.0), q = abs(p * lato) - (lato - 0.40); float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 0.30; float w = fwidth(d);
    float pieno = smoothstep(w, -w, d), filo = smoothstep(w, -w, abs(d + 0.03) - 0.025);
    c = lerp(float3(0.03, 0.032, 0.036) + 0.05 * saturate(-p.y), Colore, filo); a = max(pieno * 0.72, filo * 0.85);
}
else if (Modo < 3.5) { float r = length(p); a = smoothstep(0.42 + px, 0.42 - px, r) + 0.35 * exp(-r * r * 7.0); }
else { a = smoothstep(0.0, 0.25, UV.x) * smoothstep(1.0, 0.75, UV.x); }
return float4(c, saturate(a) * Alfa);
"""


def quadrante(nome):
    """Interfaccia: un solo materiale per il contagiri, i tasti e i veli, nitido a ogni grandezza."""
    m = ia.nuovo_materiale(nome)
    ia.imposta(m, material_domain=unreal.MaterialDomain.MD_UI, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    ingressi = {"UV": nodo(m, unreal.MaterialExpressionTextureCoordinate, -900, 0), "Modo": numero(m, "Modo", 0.0, 100), "Riempi": numero(m, "Riempi", 0.0, 200), "Alfa": numero(m, "Alfa", 1.0, 300), "Colore": colore(m, "Colore", (1, 1, 1), 400)}
    x = nodo(m, unreal.MaterialExpressionCustom, -500, 0, code=QUADRANTE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT4, description="Quadrante"); voci = []
    for k in ingressi:
        v = unreal.CustomInput(); v.set_editor_property("input_name", k); voci.append(v)
    x.set_editor_property("inputs", voci)
    for k, e in ingressi.items():
        lega(e, "", x, k)
    for i, (canali, dove) in enumerate((("rgb", P.MP_EMISSIVE_COLOR), ("a", P.MP_OPACITY))):
        f = nodo(m, unreal.MaterialExpressionComponentMask, -200, 200 * i, r="r" in canali, g="g" in canali, b="b" in canali, a="a" in canali); lega(x, "", f, ""); esce(f, "", dove)
    return ia.finisci(m)


def immagine(nome):
    """Una stampa vera: fotografia, giornale, calendario. Il disegno sta in modelli/superfici/<nome>.jpg."""
    p = f"{CARTELLA}/M_{nome}"
    t = ia.importa(os.path.join(ia.MODELLI, "superfici", nome + ".jpg"), "/Game/Motore/Texture", "T_" + nome)
    ia.EAL.save_loaded_asset(t)
    if ia.EAL.does_asset_exist(p):
        m = unreal.load_asset(p)
        MEL.delete_all_material_expressions(m)
    else:
        m = ia.AT.create_asset("M_" + nome, CARTELLA, unreal.Material, unreal.MaterialFactoryNew())
    e = nodo(m, unreal.MaterialExpressionTextureSample, -400, 0, texture=t)
    esce(e, "RGB", P.MP_BASE_COLOR)
    esce(nodo(m, unreal.MaterialExpressionConstant, -400, 300, r=.86 if "giornale" in nome or "calendario" in nome else .34), "", P.MP_ROUGHNESS)
    esce(nodo(m, unreal.MaterialExpressionConstant, -400, 400, r=.35), "", P.MP_SPECULAR)
    MEL.recompile_material(m)
    ia.EAL.save_loaded_asset(m)
    return m


def pronto(percorso):
    return not RIFAI and ia.EAL.does_asset_exist(percorso)


def materiali():
    base = "/Game/Motore/Materiali/"
    for nome, crea in (("sala_motore", lambda: motore("sala_motore")), ("sala_mondo", lambda: metallo("sala_mondo", True)),
                       ("sala_luce", lambda: luminoso("sala_luce", False)), ("sala_liquido", lambda: liquido("sala_liquido")), ("sala_condensa", lambda: condensa("sala_condensa")), ("sala_caustica", lambda: caustica("sala_caustica")), ("sala_goccia", lambda: goccia("sala_goccia")), ("sala_scintilla", lambda: luminoso("sala_scintilla", True)), ("sala_nuvola", lambda: nuvola("sala_nuvola")), ("sala_polvere", lambda: nuvola("sala_polvere", False)), ("sala_visione", lambda: visione("sala_visione")), ("sala_quadrante", lambda: quadrante("sala_quadrante"))):
        # FUORIGIRI_MATERIALI="nuvola visione" rifa solo quei materiali.
        if not pronto(base + "M_" + nome) or nome[5:] in os.environ.get("FUORIGIRI_MATERIALI", "").split():
            crea()
    fatti = {"luce": unreal.load_asset(base + "M_sala_luce")}
    for nome, (sup, tinta, r0, r1, met, sporco, usura, passo) in MOTORE.items():
        p = f"{CARTELLA}/MI_{nome}"
        i = unreal.load_asset(p) if ia.EAL.does_asset_exist(p) else ia.AT.create_asset(f"MI_{nome}", CARTELLA, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(i, unreal.load_asset(base + "M_sala_motore"))
        rilievo, maschere, *colore_ = ia.superficie(sup)
        if colore_:
            MEL.set_material_instance_texture_parameter_value(i, "Foto", colore_[0])
        MEL.set_material_instance_texture_parameter_value(i, "Rilievo", rilievo)
        MEL.set_material_instance_texture_parameter_value(i, "Maschere", maschere)
        MEL.set_material_instance_vector_parameter_value(i, "Tinta", unreal.LinearColor(*tinta, 1))
        for k, v in {"RuvidoMin": r0, "RuvidoMax": r1, "Metallo": met, "QuantoSporco": sporco, "QuantaUsura": usura, "Passo": passo, "QuantaFoto": 1.0 if colore_ else 0.0, "Grana": GRANA.get(nome.replace("_fine", ""), 1.0), "Schegge": 1.0 if sup == "foto_vernice" else 0.0}.items():
            MEL.set_material_instance_scalar_parameter_value(i, k, v)
        if nome in LIQUIDI:
            dentro, bordo, onda, velo, ruvido = LIQUIDI[nome]
            MEL.set_material_instance_parent(i, unreal.load_asset(base + "M_sala_liquido"))
            for k, v in (("Dentro", dentro), ("Bordo", bordo)):
                MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(*v, 1))
            for k, v in (("Onda", onda), ("Velo", velo), ("Ruvido", ruvido)):
                MEL.set_material_instance_scalar_parameter_value(i, k, v)
        if nome in PROPRI: MEL.set_material_instance_parent(i, unreal.load_asset(base + PROPRI[nome]))
        ia.EAL.save_loaded_asset(i)
        fatti[nome] = i
    # Quelli chiamati per nome dal gioco stanno con i pezzi: la cartella Sala entra intera nel gioco impacchettato.
    for nome in ("mondo", "scintilla", "nuvola", "polvere", "visione", "quadrante", "caustica"):
        p = f"{CARTELLA}/MI_{nome}"
        i = unreal.load_asset(p) if ia.EAL.does_asset_exist(p) else ia.AT.create_asset(f"MI_{nome}", CARTELLA, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(i, unreal.load_asset(f"{base}M_sala_{nome}"))
        if nome == "polvere":  # solo la luce la fa vedere
            MEL.set_material_instance_vector_parameter_value(i, "Chiarore", unreal.LinearColor(.004, .004, .004, 1))
        ia.EAL.save_loaded_asset(i)
    forate(list(MOTORE) + ["mondo"])
    return fatti


def modelli(mat):
    # FUORIGIRI_PEZZI="testata varco" importa solo quelle famiglie.
    famiglie = os.environ.get("FUORIGIRI_PEZZI", "").split() or FAMIGLIE
    for file in sorted(f for k in famiglie for f in glob.glob(os.path.join(ia.MODELLI, "unreal", k + "_*.fbx"))):
        nome = os.path.basename(file)[:-4]
        o = unreal.FbxImportUI()
        for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False).items():
            o.set_editor_property(k, v)
        o.static_mesh_import_data.set_editor_property("combine_meshes", True)
        o.static_mesh_import_data.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
        o.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
        m = ia.importa(file, CARTELLA, nome, o)
        for i, s in enumerate(m.get_editor_property("static_materials")):
            slot = str(s.get_editor_property("imported_material_slot_name")).split(".")[0]
            if slot.startswith("elia_"):  # l'Elia di allora porta la pelle e i vestiti di importa_ambienti.py
                grande = "/Game/Motore/Giganti/MI_elia_pelle_grande"
                m.set_material(i, unreal.load_asset(grande if slot == "elia_pelle" and ia.EAL.does_asset_exist(grande) else f"/Game/Motore/Materiali/M_vero_{slot}"))
                continue
            if slot.startswith("ricordo_") and slot not in mat:
                mat[slot] = immagine(slot)
            m.set_material(i, mat[SPECIALI.get((nome, slot), slot)])
        if m.get_num_triangles(0) >= 60:
            attiva_nanite.nanite(m)
        if nome in TOCCABILI:
            m.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        ia.EAL.save_loaded_asset(m)
        b = m.get_bounding_box()
        unreal.log(f"SALA {nome} da {[round(x) for x in b.min.to_tuple()]} a {[round(x) for x in b.max.to_tuple()]}")


def abeti():
    """Gli alberi veri (fotografati) servono a decine: il loro materiale deve valere anche per le copie."""
    m = unreal.load_asset("/Game/Motore/Materiali/M_vero_abeti")
    if m and not m.get_editor_property("used_with_instanced_static_meshes"):
        m.set_editor_property("used_with_instanced_static_meshes", True)
        ia.finisci(m)


modelli(materiali())
abeti()
import importa_suoni  # noqa: E402,F401  i suoni seguono la sala
unreal.log("SALA pronta")
