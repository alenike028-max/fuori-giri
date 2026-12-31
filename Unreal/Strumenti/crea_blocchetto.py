"""I pezzi del blocchetto dell'accensione: la canna d'ottone, il fianco della chiave, i perni con le molle, i dischi con la porta, i contatti.

blender -b --factory-startup -P crea_blocchetto.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il corridoio corre lungo X, quadrato, sei metri per sei, con l'asse a quota zero: cosi gira su se stesso.
In Unreal la Y si ribalta: qui la chiave sta a +Y (sinistra nel gioco), la parete che diventa pavimento a -Y (destra).
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(909); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X'); H = 3.0
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def molla(p, r, filo, z0, z1, spire, m, dove=Matrix.Identity(4), lati=10):
    bm = bmesh.new(); n = int(spire * 26); f = []
    for i in range(n + 1):
        a = 2 * math.pi * spire * i / n; c = Vector((r * math.cos(a), r * math.sin(a), z0 + (z1 - z0) * i / n)); u, w = Vector((math.cos(a), math.sin(a), 0)), Vector((0, 0, 1))
        f.append([bm.verts.new(c + (u * math.cos(2 * math.pi * k / lati) + w * math.sin(2 * math.pi * k / lati)) * filo) for k in range(lati)])
    for a, b in zip(f, f[1:]):
        for k in range(lati): bm.faces.new((a[k], a[(k + 1) % lati], b[(k + 1) % lati], b[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m, dove)
def segni(p, m, dove, lx, ly, quanti):  # i graffi lasciati dalla chiave in anni di giri, tutti nella stessa direzione
    for k in range(quanti): l = caso.uniform(.3, 2.2); p.blocco((l, caso.uniform(.008, .03), .012), m, dove @ T((caso.uniform(-lx / 2 + l / 2, lx / 2 - l / 2), caso.uniform(-ly / 2, ly / 2), .002)) @ giro(caso.uniform(-2.5, 2.5)), .003)
# Quattro metri di corridoio. Sotto e sopra ottone con le guide fresate; a sinistra il fianco d'acciaio della chiave; a destra l'ottone liscio.
for v in (0, 1):
    p = Pezzo(f"bloc_tratto_{v}")
    p.blocco((4.02, 6.9, .5), "ottone", T((0, 0, -H - .25)), .04); [p.blocco((4.02, .34, .10), "ottone", T((0, y, -H + .02)), .04) for y in (-2.3, -.9, .9, 2.3)]; segni(p, "acciaio", T((0, 0, -H)), 3.8, 5.6, 26)
    p.blocco((4.02, 6.9, .5), "ottone", T((0, 0, H + .25)), .04); [p.blocco((4.02, .5, .16), "ottone", T((0, s * 1.9, H - .04)), .06) for s in (-1, 1)]
    p.blocco((4.02, .5, 6.1), "ottone", T((0, -H - .25, 0)), .04); [p.blocco((4.02, .10, .34), "ottone", T((0, -H + .02, z)), .04) for z in (-2.0, 0, 2.0)]; segni(p, "acciaio", T((0, -H, 0)) @ giro(-90, 'X'), 3.8, 5.6, 20)
    # la chiave: lama con il canale fresato al centro e gli spigoli consumati, lucidi
    p.blocco((4.02, .5, 2.1), "acciaio", T((0, H + .25, -2.0)), .10); p.blocco((4.02, .5, 2.1), "acciaio", T((0, H + .25, 2.0)), .10); p.blocco((4.02, .3, 2.4), "metallo", T((0, H + .62, 0)), .04); segni(p, "metallo", T((0, H, -2.0)) @ giro(90, 'X'), 3.8, 1.7, 14); segni(p, "metallo", T((0, H, 2.0)) @ giro(90, 'X'), 3.8, 1.7, 14)
    if v: [p.blocco((.10, .06, 1.2), "scuro", T((x, H + .01, 2.0)) @ giro(28, 'Y'), .02) for x in (-1.2, -.8, -.4)]
    fatto(p)
# Il perno: sede tonda nel soffitto, molla d'acciaio, cilindro d'ottone con la punta consumata. La punta e a quota zero, sale di sei metri.
p = Pezzo("bloc_perno"); p.tornito([(0, 0), (.16, .02), (.55, .55), (.98, 1.15), (1.02, 1.3), (1.02, 3.6), (.96, 3.7), (.55, 3.72), (.55, 4.1), (0, 4.1)], "ottone", 56); [p.tornito([(1.02, z), (1.045, z + .03), (1.02, z + .06)], "acciaio", 56) for z in (1.7, 2.4, 3.1)]
molla(p, .78, .10, 3.75, 7.6, 7, "acciaio"); fatto(p, 1)
p = Pezzo("bloc_sede"); p.tornito([(1.12, -.18), (1.12, 3.8), (1.5, 3.8), (1.5, .04), (1.62, -.02), (1.62, -.18), (1.5, -.24), (1.2, -.24)], "acciaio", 64, chiuso=True); fatto(p, 1)
# I guasti: il perno di blocco nella sua sede, da spingere giu; uguale per tutti, girato dove serve. Esce verso +Z.
p = Pezzo("bloc_fermo"); p.tornito([(0, .0), (.95, .0), (.95, .10), (.80, .18), (.50, .18), (.50, .06), (0, .06)], "acciaio", 56); p.tornito([(0, .06), (.40, .06), (.42, .12), (.42, .62), (.36, .70), (0, .70)], "rame", 48); molla(p, .46, .035, .16, .55, 3, "acciaio"); [p.bullone(.10, giro(90 * k + 45) @ T((.70, 0, .16)), "ottone") for k in range(4)]; fatto(p, 1)
# I due dischi. In Unreal la porta del primo sta in alto a destra, quella del secondo in basso a sinistra.
def disco(nome, porta):
    p = Pezzo(nome); x0, x1, z0, z1 = porta
    for a, b, c, d in ((-3.2, 3.2, -3.2, z0), (-3.2, 3.2, z1, 3.2), (-3.2, x0, z0, z1), (x1, 3.2, z0, z1)):
        if b - a > .25 and d - c > .25: p.blocco((.5, b - a, d - c), "ghisa", T((0, (a + b) / 2, (c + d) / 2)), .05)
    for y, z, sy, sz in (((x0 + x1) / 2, z0, x1 - x0 + .5, .22), ((x0 + x1) / 2, z1, x1 - x0 + .5, .22), (x0, (z0 + z1) / 2, .22, z1 - z0 + .5), (x1, (z0 + z1) / 2, .22, z1 - z0 + .5)): p.blocco((.74, sy, sz), "rosso", T((0, y, z)), .06)
    for k in range(10):
        a = 2 * math.pi * k / 10 + .3; y, z = 2.35 * math.cos(a), 2.35 * math.sin(a)
        if not (x0 - .4 < y < x1 + .4 and z0 - .4 < z < z1 + .4): [p.bullone(.15, T((s * .25, y, z)) @ (X if s > 0 else giro(-90, 'Y')), "ottone") for s in (-1, 1)]
    fatto(p, 1)
disco("bloc_disco_0", (-3.0, -.6, .6, 3.0)); disco("bloc_disco_1", (.6, 3.0, -3.0, -.6))
# In fondo: l'anello dei contatti, rame lucido e plastica, con i cavi che partono.
p = Pezzo("bloc_contatti"); p.blocco((.6, 7.4, 7.4), "plastica", T((.3, 0, 0)), .10)
for k in range(3): a = math.radians(120 * k + 90); p.blocco((.34, 1.5, 1.0), "rame", T((-.10, 2.1 * math.cos(a), 2.1 * math.sin(a))) @ giro(120 * k, 'X'), .10); [p.bullone(.12, T((-.28, 2.1 * math.cos(a) + d, 2.1 * math.sin(a))) @ giro(-90, 'Y'), "ottone") for d in (-.5, .5)]
p.tornito([(2.75, 0), (3.0, .05), (3.0, .22), (2.75, .27)], "rame", 72, giro(-90, 'Y'), chiuso=True); fatto(p)
# All'ingresso: la bocca della serratura, vista da dentro. Oltre c'e chi tiene la chiave.
p = Pezzo("bloc_bocca"); p.tornito([(3.1, -.3), (9.4, -.3), (9.4, .3), (3.3, .3), (3.1, .16)], "metallo", 96, X, chiuso=True)
for s in (-1, 1): p.blocco((.6, 2.05, 6.6), "metallo", T((0, s * 2.12, 0)), .14)
[p.tornito([(3.5 + .55 * k, .30), (3.56 + .55 * k, .34), (3.62 + .55 * k, .30)], "metallo", 96, X) for k in range(9)]; fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    for k in range(13): metti(f"bloc_tratto_{k % 2}", 2 + 4 * k)
    metti("bloc_disco_0", 17); metti("bloc_disco_1", 34); metti("bloc_contatti", 52); metti("bloc_bocca", 0)
    for x in (9, 24, 40): metti("bloc_perno", x, 0, 1.2); metti("bloc_sede", x, 0, 3)
    metti("bloc_fermo", 12, 2.0, -3)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((2.2, 1.0, -1.3), (17, -1, .3), 18), ((13, .4, -1.3), (0, 0, 0), 18), ((19, -1, -1.3), (34, 1, -1.4), 18))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"bloc_{k}.png"); bpy.ops.render.render(write_still=True)
