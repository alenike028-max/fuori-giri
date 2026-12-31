"""Da vita a Bruno e Sara: uno scheletro nostro (niente di Epic) con occhi, palpebre, mandibola, fronte e dita.

blender -b --factory-startup -P crea_giganti.py -- [cartella_foto]
Parte dai modelli MakeHuman (CC0) di modelli/unreal e scrive gigante_bruno.fbx e gigante_sara.fbx.
Le posizioni delle ossa servono al gioco, che le muove da codice (Gigante.cpp).
"""
import heapq, math, os, sys
import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector

ARG = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
MODELLI = os.environ.get("GIGANTI_MODELLI") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "modelli", "unreal")
USCITA = os.environ.get("GIGANTI_USCITA") or MODELLI

# Giunture misurate sul modello: x a sinistra, -y in avanti, z in alto. Polso: da dove comincia la mano.
CHI = {
    "bruno": dict(pelvis=(0, .04, .98), spine_01=(0, .05, 1.12), spine_02=(0, .06, 1.28), neck=(0, -.005, 1.50), head=(0, -.045, 1.59),
                  clavicle_l=(.03, .03, 1.44), upperarm_l=(.185, .035, 1.45), lowerarm_l=(.25, .01, 1.18), hand_l=(.262, -.255, 1.04), polso=-.25, dito=1.),
    "sara": dict(pelvis=(0, -.01, .92), spine_01=(0, -.01, 1.03), spine_02=(0, 0, 1.17), neck=(0, -.045, 1.37), head=(0, -.07, 1.45),
                 clavicle_l=(.025, -.02, 1.29), upperarm_l=(.15, -.01, 1.295), lowerarm_l=(.19, -.015, 1.055), hand_l=(.205, -.185, .945), polso=-.175, dito=.92)}
PADRE = {"pelvis": None, "spine_01": "pelvis", "spine_02": "spine_01", "neck": "spine_02", "head": "neck", "mandibola": "head", "fronte": "head"}
for q in "lr":
    PADRE |= {f"occhio_{q}": "head", f"palpebra_{q}": "head", f"clavicle_{q}": "spine_02", f"upperarm_{q}": f"clavicle_{q}", f"lowerarm_{q}": f"upperarm_{q}", f"hand_{q}": f"lowerarm_{q}"}
    for d in ("pollice", "indice", "medio", "anulare", "mignolo"):
        PADRE |= {f"{d}_1_{q}": f"hand_{q}", f"{d}_2_{q}": f"{d}_1_{q}", f"{d}_3_{q}": f"{d}_2_{q}"}
gradino = lambda x, da, a: (lambda t: t * t * (3 - 2 * t))(np.clip((x - da) / (a - da), 0, 1))


def cammina(partenze, vicini, dentro):
    """Distanze lungo la pelle."""
    dist = {i: 0. for i in partenze}
    coda = [(0., i) for i in partenze]
    heapq.heapify(coda)
    while coda:
        d, i = heapq.heappop(coda)
        if d > dist[i]: continue
        for j, l in vicini[i].items():
            if j in dentro and d + l < dist.get(j, 9.): dist[j] = d + l; heapq.heappush(coda, (d + l, j))
    return dist


def crea(chi):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scena = bpy.context.scene
    bpy.ops.import_scene.fbx(filepath=os.path.join(MODELLI, f"vera_{chi}_fermo.fbx"))
    corpo = next(o for o in bpy.data.objects if o.type == 'MESH')
    me = corpo.data; mw = corpo.matrix_world.copy(); corpo.parent = None; corpo.matrix_world = Matrix.Identity(4)
    V = np.array([mw @ v.co for v in me.vertices]); V = np.stack([V[:, 1], -V[:, 0], V[:, 2]], 1)
    bpy.context.view_layer.objects.active = corpo; corpo.select_set(True)
    if me.has_custom_normals: bpy.ops.mesh.customdata_custom_splitnormals_clear()
    me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    me.vertices.foreach_set("co", V.astype(np.float32).ravel()); me.update()
    pezzi = {}
    for f in me.polygons: pezzi.setdefault(me.materials[f.material_index].name.split(".")[0].split("_", 1)[1], set()).update(f.vertices)
    pezzi = {n: np.array(sorted(v)) for n, v in pezzi.items()}

    dati = CHI[chi]
    G = {n: np.array(v, float) for n, v in dati.items() if isinstance(v, tuple)}
    for n in [n for n in G if n.endswith("_l")]: G[n[:-1] + "r"] = G[n] * [-1, 1, 1]

    # --- pelle senza vertici doppi, per camminarci sopra
    numero, unico = {}, np.zeros(len(V), int)
    for i, v in enumerate(V): unico[i] = numero.setdefault(tuple(np.round(v, 5)), len(numero))
    P = np.array(list(numero)); vicini = [{} for _ in P]
    pelle = next(i for i, m in enumerate(me.materials) if m.name.endswith("pelle"))
    for f in me.polygons:
        if f.material_index != pelle: continue
        vs = [int(unico[v]) for v in f.vertices]
        for a, b in zip(vs, vs[1:] + vs[:1]):
            if a != b: vicini[a][b] = vicini[b][a] = float(np.linalg.norm(P[a] - P[b]))

    # --- dita: le cinque punte piu lontane dal polso; le nocche a distanze fisse dalla punta
    fine = {}
    for q, s in (("l", 1), ("r", -1)):
        mano = {i for i in range(len(P)) if vicini[i] and P[i, 0] * s > .1 and P[i, 1] < dati["polso"] and P[i, 2] < 1.2}
        d = cammina([i for i in mano if P[i, 1] > dati["polso"] - .012], vicini, mano)
        punte = []
        for i in sorted(d, key=lambda i: -d[i]):
            if len(punte) < 5 and all(np.linalg.norm(P[i] - P[j]) > .016 for j in punte) and all(d[j] <= d[i] for j in d if np.linalg.norm(P[j] - P[i]) < .012): punte.append(i)
        punte.sort(key=lambda i: -P[i, 2])  # dal pollice, in alto, al mignolo
        for nome, i, lungo in zip(("pollice", "indice", "medio", "anulare", "mignolo"), punte, (.036, .040, .044, .040, .032)):
            t = cammina([i], vicini, mano); L = lungo * dati["dito"]
            anello = lambda r: np.mean([P[j] for j in t if abs(t[j] - r) < .004], 0)
            fine[f"{nome}_{q}"] = P[i]
            G[f"{nome}_3_{q}"] = anello(.024 * dati["dito"]); G[f"{nome}_2_{q}"] = anello(.047 * dati["dito"])
            v = G[f"{nome}_2_{q}"] - G[f"{nome}_3_{q}"]
            v = v / np.linalg.norm(v) + .8 * (G[f"hand_{q}"] - G[f"{nome}_2_{q}"]) / np.linalg.norm(G[f"hand_{q}"] - G[f"{nome}_2_{q}"])
            G[f"{nome}_1_{q}"] = G[f"{nome}_2_{q}"] + v / np.linalg.norm(v) * L
        occhio = V[pezzi["occhi"]]; occhio = occhio[occhio[:, 0] * s > 0]
        G[f"occhio_{q}"] = G[f"palpebra_{q}"] = np.array([occhio[:, 0].mean(), occhio[:, 1].min() + .0148, (occhio[:, 2].min() + occhio[:, 2].max()) / 2])

    # La mandibola gira attorno a un punto davanti all'orecchio; la fronte attorno al centro della testa.
    occhi = (G["occhio_l"] + G["occhio_r"]) / 2
    G["mandibola"] = occhi + [0, .068, -.030]; G["fronte"] = occhi + [0, .095, 0]

    # --- pesi: distanza dai segmenti delle ossa
    nomi = list(PADRE); W = np.zeros((len(V), len(nomi))); K = {n: i for i, n in enumerate(nomi)}
    coda = {"spine_01": G["spine_02"], "spine_02": G["neck"], "neck": G["head"], "head": G["head"] + [0, -.02, .15], "pelvis": G["spine_01"]}
    for q in "lr":
        coda |= {f"clavicle_{q}": G[f"upperarm_{q}"], f"upperarm_{q}": G[f"lowerarm_{q}"], f"lowerarm_{q}": G[f"hand_{q}"], f"hand_{q}": (G[f"indice_1_{q}"] + G[f"anulare_1_{q}"]) / 2}
        for d in ("pollice", "indice", "medio", "anulare", "mignolo"): coda |= {f"{d}_1_{q}": G[f"{d}_2_{q}"], f"{d}_2_{q}": G[f"{d}_3_{q}"], f"{d}_3_{q}": fine[f"{d}_{q}"]}
    def distanza(X, a, b):
        ab = b - a; t = np.clip((X - a) @ ab / (ab @ ab), 0, 1)
        return np.linalg.norm(X - a - t[:, None] * ab, axis=1)
    SPESSORE = {"pelvis": .14, "spine": .15, "neck": .065, "head": .11, "clavicle": .075, "upperarm": .065, "lowerarm": .05, "hand": .05}
    for n in nomi:
        capo = n.split("_")[0]
        if capo not in SPESSORE: continue
        W[:, K[n]] = (distanza(V, G[n], coda[n]) / SPESSORE[capo] + .15) ** -7
        if n.endswith("_l"): W[:, K[n]] *= V[:, 0] > 0
        if n.endswith("_r"): W[:, K[n]] *= V[:, 0] < 0
    W /= W.sum(1, keepdims=True); W[W < .03] = 0; W /= W.sum(1, keepdims=True)
    def solo(n, t):
        nonlocal W
        W = W * (1 - t)[:, None]; W[:, K[n]] += t
    braccia = sum(W[:, K[f"{o}_{q}"]] for o in ("upperarm", "lowerarm", "hand") for q in "lr")
    solo("pelvis", gradino(-V[:, 2], -G["pelvis"][2] - .02, -G["pelvis"][2] + .08) * (braccia < .5))
    solo("head", gradino((V - G["head"]) @ np.array([0, -.5, .87]), -.03, .01) * (V[:, 2] > G["neck"][2]) * (abs(V[:, 0]) < .13))
    tutto = np.zeros(len(V))
    for n in ("capelli", "ciglia", "ciglia2", "occhi"): tutto[pezzi[n]] = 1
    solo("head", tutto)
    vuota = np.zeros(len(V), bool); vuota[pezzi["pelle"]] = True
    for q, s in (("l", 1), ("r", -1)):
        # Mano: palmo rigido, poi ogni dito per conto suo con le nocche morbide.
        r = V - G[f"hand_{q}"]; verso = coda[f"hand_{q}"] - G[f"hand_{q}"]; verso /= np.linalg.norm(verso)
        dentro = vuota & (V[:, 0] * s > .1) & (V[:, 1] < dati["polso"] + .02) & (V[:, 2] < 1.2)
        solo(f"hand_{q}", gradino(r @ verso, -.015, .015) * dentro)
        dita = [f"{d}_{k}_{q}" for d in ("pollice", "indice", "medio", "anulare", "mignolo") for k in (1, 2, 3)]
        i = np.nonzero(dentro & (r @ verso > .02))[0]
        D = np.stack([distanza(V[i], G[n], coda[n]) for n in dita] + [distanza(V[i], G[f"hand_{q}"], G[n] - verso * .012) for n in dita[::3]], 1)
        w = (D / .008 + .2) ** -6.
        # Solo il dito piu vicino: quelli accanto non si trascinano.
        dito = np.minimum(D[:, :15].reshape(-1, 5, 3).min(2), 9).argmin(1)
        w[:, :15] *= np.repeat(np.arange(5)[None, :] == dito[:, None], 3, axis=1)
        w /= w.sum(1, keepdims=True); W[i] = 0
        for k, n in enumerate(dita): W[i, K[n]] = w[:, k]
        W[i, K[f"hand_{q}"]] = w[:, 15:].sum(1)
        # Occhi rigidi; la palpebra e la pelle attorno all'occhio, dal bordo in su.
        o = pezzi["occhi"][V[pezzi["occhi"], 0] * s > 0]; W[o] = 0; W[o, K[f"occhio_{q}"]] = 1
        e = V - G[f"occhio_{q}"]; lontano = np.linalg.norm(e, axis=1); alza = np.degrees(np.arctan2(e[:, 2], -e[:, 1]))
        orlo = np.zeros(len(V), bool); orlo[pezzi["pelle"]] = orlo[pezzi["ciglia"]] = True
        t = (1 - gradino(alza, 30, 62)) * gradino(alza, -4, 6) * (1 - gradino(lontano, .021, .027)) * (1 - gradino(abs(e[:, 0]), .013, .019)) * orlo * (e[:, 1] < 0)
        solo(f"palpebra_{q}", t)
    # Bocca: sopra e sotto si distinguono camminando sulla pelle. Dal naso si arriva prima al labbro di sopra, dal mento a quello di sotto.
    testa = {i for i in range(len(P)) if vicini[i] and P[i, 2] > occhi[2] - .15 and P[i, 1] < occhi[1] + .13}
    vicino = lambda z: min(testa, key=lambda i: abs(P[i, 0]) * 3 + abs(P[i, 2] - z) - .8 * (occhi[1] - P[i, 1]))
    naso, mento = cammina([vicino(occhi[2] - .045)], vicini, testa), cammina([vicino(occhi[2] - .105)], vicini, testa)
    lontano_ = np.array([(naso.get(k, .3) - mento.get(k, .3)) for k in unico]); r = V - G["mandibola"]
    labbra = gradino(lontano_, -.010, .010)
    giu = np.degrees(np.arctan2(-r[:, 2], -r[:, 1]))                       # sotto la linea tra l'orecchio e la bocca
    guancia = gradino(giu, 14, 34) * (1 - gradino(giu, 74, 100))
    bocca_ = np.linalg.norm((V - occhi - [0, -.012, -.070]) * [.8, .7, 1.], axis=1); q_ = 1 - gradino(bocca_, .020, .040)
    dentro_ = np.zeros(len(V), bool); dentro_[pezzi["pelle"]] = True
    solo("mandibola", (guancia * (1 - q_) + labbra * q_) * dentro_ * (V[:, 2] > occhi[2] - .15) * (V[:, 1] < G["mandibola"][1] + .03) * (abs(V[:, 0]) < .10))
    # Fronte e sopracciglia: si alzano quando qualcosa sorprende.
    ciglio = np.zeros(len(V), bool); ciglio[pezzi["pelle"]] = ciglio[pezzi["ciglia2"]] = True
    alto = V[:, 2] - occhi[2]; palpebre = W[:, K["palpebra_l"]] + W[:, K["palpebra_r"]]
    solo("fronte", gradino(alto, .010, .022) * (1 - gradino(alto, .034, .062)) * (V[:, 1] < occhi[1] + .03) * (1 - gradino(abs(V[:, 0]), .045, .066)) * ciglio * (1 - np.clip(palpebre * 1.5, 0, 1)))
    W /= W.sum(1, keepdims=True)

    # --- scheletro
    arm = bpy.data.armatures.new("ossa"); ossa = bpy.data.objects.new("ossa", arm); scena.collection.objects.link(ossa)
    bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active = ossa; ossa.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for n in nomi:
        b = arm.edit_bones.new(n); b.head = G[n]; b.tail = G[n] + [0, .03, 0]; b.roll = 0
        if PADRE[n]: b.parent = arm.edit_bones[PADRE[n]]
    bpy.ops.object.mode_set(mode='OBJECT')
    corpo.vertex_groups.clear()
    for n in nomi:
        g = corpo.vertex_groups.new(name=n)
        for i in np.nonzero(W[:, K[n]] > .002)[0]: g.add([int(i)], float(W[i, K[n]]), 'REPLACE')
    corpo.parent = ossa; corpo.modifiers.new("ossa", 'ARMATURE').object = ossa
    corpo.name = me.name = f"gigante_{chi}"
    if ARG: fotografa(chi, scena, corpo, ossa, G)

    # --- esportazione in centimetri
    for b in ossa.pose.bones: b.matrix_basis = Matrix.Identity(4)
    me.transform(Matrix.Scale(100, 4)); arm.transform(Matrix.Scale(100, 4)); scena.unit_settings.scale_length = .01
    bpy.ops.object.select_all(action='DESELECT'); corpo.select_set(True); ossa.select_set(True); bpy.context.view_layer.objects.active = ossa
    file = os.path.join(USCITA, f"gigante_{chi}.fbx")
    bpy.ops.export_scene.fbx(filepath=file, use_selection=True, object_types={'ARMATURE', 'MESH'}, axis_forward='Y', axis_up='Z', add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP')
    print("GIGANTE", chi, "vertici", len(V), "ossa", len(nomi), round(os.path.getsize(file) / 1e6, 1), "MB")


def fotografa(chi, scena, corpo, ossa, G):
    tex = os.path.join(MODELLI, "tex")
    for m in corpo.data.materials:
        n = m.name.split(".")[0]; m.use_nodes = True; T = m.node_tree; T.nodes.clear()
        o = T.nodes.new("ShaderNodeOutputMaterial"); b = T.nodes.new("ShaderNodeBsdfPrincipled"); i = T.nodes.new("ShaderNodeTexImage"); i.image = bpy.data.images.load(os.path.join(tex, n + "_colore.png"))
        b.inputs["Roughness"].default_value = .6; T.links.new(i.outputs[0], b.inputs[0]); T.links.new(b.outputs[0], o.inputs[0])
        if "capelli" in n or "ciglia" in n: T.links.new(i.outputs[1], b.inputs["Alpha"])
    scena.render.engine = 'BLENDER_EEVEE_NEXT'; scena.render.resolution_x = scena.render.resolution_y = 520
    scena.world = bpy.data.worlds.new("w"); scena.world.use_nodes = True; scena.world.node_tree.nodes["Background"].inputs[0].default_value = (.45, .45, .5, 1)
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(cam); scena.camera = cam; cam.data.clip_start = .01
    sole = bpy.data.objects.new("s", bpy.data.lights.new("s", 'SUN')); scena.collection.objects.link(sole); sole.data.energy = 2.5
    def gira(n, asse, gradi): ossa.pose.bones[n].rotation_mode = 'QUATERNION'; ossa.pose.bones[n].rotation_quaternion = Quaternion(Vector(asse), math.radians(gradi))
    def scatta(k, da, a, lente):
        a = Vector(a); cam.location = Vector(da); cam.rotation_euler = (a - cam.location).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = lente
        sole.rotation_euler = (Matrix.Rotation(.6, 4, 'Z') @ cam.rotation_euler.to_matrix().to_4x4()).to_euler()
        scena.render.filepath = os.path.join(ARG[0], f"gigante_{chi}_{k}.png"); bpy.ops.render.render(write_still=True)
    viso = (G["occhio_l"] + G["occhio_r"]) / 2; m = (G["medio_1_l"] + G["hand_l"]) / 2
    scatta(0, viso + [0, -.45, 0], viso + [0, 0, -.02], 50)
    if os.environ.get("GIGANTI_BOCCA"):
        for k, (g, f) in enumerate(((5, 1), (11, 3), (17, 5))):
            gira("mandibola", (1, 0, 0), g); gira("fronte", (1, 0, 0), -f)
            scatta(f"bocca{k}", viso + [0, -.36, -.05], viso + [0, 0, -.05], 50); scatta(f"lato{k}", viso + [.30, -.22, -.05], viso + [0, 0, -.05], 50)
        for b in ossa.pose.bones: b.rotation_quaternion = (1, 0, 0, 0)
        return
    for q in "lr": gira(f"palpebra_{q}", (1, 0, 0), 32); gira(f"occhio_{q}", (0, 0, 1), 20)
    scatta(1, viso + [0, -.45, 0], viso + [0, 0, -.02], 50)
    for q in "lr": gira(f"palpebra_{q}", (1, 0, 0), 0)
    for q, s in (("l", 1), ("r", -1)):
        for d in ("indice", "medio", "anulare", "mignolo"):
            for k in (1, 2, 3): gira(f"{d}_{k}_{q}", (0, 0, 1), -s * 42)
    scatta(2, m + [-.35, -.25, .2], m, 50)
    gira("spine_01", (1, 0, 0), 25); gira("spine_02", (1, 0, 0), 25); gira("neck", (1, 0, 0), 15); gira("upperarm_r", (1, 0, 0), -60)
    scatta(3, (1.8, -2.4, 1.6), (0, -.3, 1.15), 45)
    for b in ossa.pose.bones: b.rotation_quaternion = (1, 0, 0, 0)


for nome in CHI: crea(nome)
