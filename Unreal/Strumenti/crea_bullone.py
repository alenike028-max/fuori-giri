"""I pezzi dell'ultimo luogo: la testa del bullone, la chiave da spingere, la riga gialla spezzata, la camera e il tubo di scarico.

blender -b --factory-startup -P crea_bullone.py -- cartella_uscita [cartella_foto]
Un'unita e un metro nel gioco. Il pavimento sta a quota zero, il bullone nel centro; la riga di vernice parte dal centro verso +X.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(1603); pezzi = []; X, Y = giro(90, 'Y'), giro(90, 'X')
def fatto(p, cubo=2.0): pezzi.append(p.salva(cubo))
def riga(p, da, a, largo, z, dove=Matrix.Identity(4)):
    """Una pennellata: strisce affiancate che cominciano e finiscono dove capita, piu spesse in mezzo."""
    n = 34; q = [caso.uniform(0, 6.28) for _ in range(6)]; l = a - da
    for k in range(n):  # setole vicine finiscono vicine: il bordo e frastagliato, non a gradini
        u = (k + .5) / n; y = largo * (u - .5); b = abs(2 * u - 1) ** 3
        s = da + l * (.025 + .03 * math.sin(7 * u + q[0]) + .02 * math.sin(19 * u + q[1]) + .10 * b) + caso.uniform(0, .02) * l
        f = a - l * (.05 + .05 * math.sin(6 * u + q[2]) + .035 * math.sin(17 * u + q[3]) + .16 * b) - caso.uniform(0, .05) * l * (caso.random() < .4)
        p.blocco((f - s, largo / n * 1.12, .010 + .012 * (1 - b) * (.7 + .3 * math.sin(23 * u + q[4]))), "giallo", dove @ T(((s + f) / 2, y, z)), .003)
# Il pavimento: fusione lavorata attorno al bullone, nervature a raggiera, viti piu piccole che tengono il coperchio.
p = Pezzo("bull_piano"); p.tornito([(2.05, -.6), (2.05, -.02), (2.12, .05), (4.6, .05), (4.72, -.02), (4.9, -.10), (10.9, -.10), (10.9, -.6)], "alluminio", 120)
p.tornito([(3.2, .05), (3.2, .062), (4.4, .062), (4.4, .05)], "acciaio", 120)
for k in range(4): r = 3.3 + .28 * k; p.tornito([(r, .06), (r + .02, .068), (r + .04, .06)], "acciaio", 120)
for k in range(18):
    g = giro(20 * k + 10); p.blocco((5.2, .34, .26), "alluminio", g @ T((7.7, 0, -.06)), .08)
    p.blocco((.5, .5, .34), "alluminio", g @ T((5.0, 0, -.04)), .12)
for k in range(12): p.bullone(.20, giro(30 * k + 15) @ T((4.15, 0, .06)), "acciaio" if k % 3 else "ottone")
for k in range(70): a, r = caso.uniform(0, 360), caso.uniform(4.9, 9.6); s = caso.uniform(.03, .11); p.blocco((s * 2.2, s, s * .5), caso.choice(("metallo", "ottone", "scuro")), giro(a) @ T((r, 0, -.08)) @ giro(caso.uniform(0, 360)), s * .2)
fatto(p)
# La testa: rosetta zigrinata, sei facce consumate dalla chiave, la conca in cima. La vernice va dal centro allo spigolo e cola.
p = Pezzo("bull_testa"); p.tornito([(0, -.9), (1.05, -.9), (1.05, .06), (3.10, .06), (3.18, .11), (3.18, .17), (3.06, .22), (2.6, .235), (1.6, .30), (0, .30)], "acciaio", 96)
for k in range(90): p.blocco((.10, .06, .09), "acciaio", giro(4 * k) @ T((3.17, 0, .14)), .02)
p.tornito([(1.62, .28), (1.74, .36), (1.74, 1.18), (1.56, 1.32), (1.18, 1.34), (1.06, 1.27), (0, 1.25)], "acciaio", 6, giro(30))
for k in range(6): p.blocco((.05, .30, .7), "metallo", giro(60 * k) @ T((1.51, caso.uniform(-.3, .3), .78)) @ giro(caso.uniform(-14, 14), 'X'), .02)
riga(p, .12, 1.12, .42, 1.262); riga(p, 1.10, 1.50, .42, 1.335); p.blocco((.03, .40, .86), "giallo", T((1.515, 0, .88)), .012); riga(p, 2.60, 3.12, .46, .238)
for y, l in ((-.12, .34), (.05, .52), (.15, .22)): p.blocco((.035, .05, l), "giallo", T((1.525, y, .46 - l / 2 + .12)), .014)
fatto(p, 1)
# La stessa riga, sul blocco: era diritta, adesso e un quarto di giro piu in la.
p = Pezzo("bull_riga"); riga(p, 3.24, 4.75, .46, .072)
for k in range(7): r = caso.uniform(.02, .07); p.tornito([(0, .010), (r * .8, .009), (r, 0)], "giallo", 14, T((caso.uniform(3.4, 4.5), caso.uniform(-.8, .8), .064)))
fatto(p, 1)
# La chiave ad anello, lunga quasi otto metri: anello a dodici punte, stelo a doppia T, impugnatura consumata.
p = Pezzo("bull_chiave"); p.tornito([(1.80, -.27), (2.42, -.27), (2.56, -.16), (2.56, .16), (2.42, .27), (1.80, .27)], "acciaio", 72, T((0, 0, .74)), chiuso=True)
for k in range(12): p.blocco((.16, .30, .52), "metallo", giro(30 * k + 15) @ T((1.83, 0, .74)), .04)
g = T((2.3, 0, .74)) @ giro(-2.0, 'Y'); p.blocco((5.7, .74, .24), "acciaio", g @ T((2.75, 0, 0)), .10); [p.blocco((5.2, .13, .40), "acciaio", g @ T((2.75, s * .33, 0)), .05) for s in (-1, 1)]
p.blocco((1.0, 1.2, .46), "acciaio", g @ T((.1, 0, 0)), .20); [p.blocco((.6, .05, .012), "metallo", g @ T((1.6 + .5 * k, 0, .125)) @ giro(28), .004) for k in range(4)]
p.tornito([(.28, 0), (.33, .08), (.33, 1.86), (.28, 1.94)], "gomma", 28, g @ T((3.75, 0, 0)) @ X, chiuso=False); [p.tornito([(.33, 0), (.356, .03), (.356, .09), (.33, .12)], "gomma", 28, g @ T((3.95 + .2 * k, 0, 0)) @ X) for k in range(8)]
p.tornito([(.0, .20), (.26, .18), (.32, .08), (.32, 0), (0, 0)], "acciaio", 28, g @ T((5.68, 0, 0)) @ X); fatto(p, 1)
# Dodici pareti attorno: fusione con nervature, un condotto dell'olio, le viti.
for n in (0, 1):
    p = Pezzo(f"bull_parete_{n}"); p.blocco((5.7, .5, 13), "alluminio", T((0, .25, 5.9)), .05); [p.blocco((.36, .46, 12.6), "alluminio", T((x, -.05, 5.9)), .12) for x in (-2.2, 2.2)]; [p.blocco((5.4, .34, .30), "alluminio", T((0, -.02, z)), .10) for z in (.4, 4.6, 8.8)]
    for x in (-1.6, 1.6): [p.bullone(.13, T((x, -.02, z)) @ Y, "acciaio") for z in (4.05, 8.25)]
    if n: p.tornito([(.62, 0), (.62, 12.4), (.50, 12.4), (.50, 0)], "ghisa", 32, T((0, -.10, 0)), chiuso=True); [p.tornito([(.62, 0), (.78, .04), (.78, .30), (.62, .34)], "ghisa", 32, T((0, -.10, z))) for z in (1.6, 5.4, 9.4)]
    else: p.tornito([(1.15, 0), (1.15, .18), (.92, .22), (.92, .02)], "alluminio", 48, T((0, .0, 6.7)) @ Y); p.tornito([(0, .05), (.92, .05)], "ghisa", 48, T((0, .0, 6.7)) @ Y); [p.bullone(.10, T((0, -.12, 6.7)) @ giro(60 * k, 'Y') @ T((0, 0, 1.03)) @ Y, "ottone") for k in range(6)]
    fatto(p)
# Il cielo della camera: chiuso da una parte, aperto dall'altra, da dove guardano.
p = Pezzo("bull_volta"); p.blocco((11.5, 23, .5), "ghisa", T((-5.6, 0, .25)), .1); [p.blocco((11.5, .4, .7), "ghisa", T((-5.6, y, -.2)), .12) for y in range(-10, 11, 4)]; p.blocco((.7, 23, .9), "alluminio", T((.1, 0, -.1)), .16); [p.bullone(.16, T((.1, y, -.56)) @ giro(180, 'X'), "acciaio") for y in range(-10, 11, 2)]; fatto(p)
# Lo scarico: tubo d'acciaio con le onde del calore, la saldatura e la fuliggine sul fondo, lungo +Y otto metri.
p = Pezzo("bull_tubo"); prof = [(2.75 + (.07 if i % 4 in (1, 2) else 0), .5 * i) for i in range(17)]; p.tornito(prof + [(3.0, 8.0), (3.0, 0)], "acciaio", 72, T((0, 0, 1.9)) @ giro(-90, 'X'), chiuso=True)
p.blocco((4.1, 8.0, .3), "scuro", T((0, 4, -.13)), .06); [p.blocco((.10, .16, .05), "metallo", T((2.62, .1 + .16 * k, 2.72)) @ giro(caso.uniform(-12, 12), 'Y'), .02) for k in range(49)]
for k in range(46): s = caso.uniform(.05, .22); p.blocco((s * 1.6, s, s * .5), "scuro", T((caso.uniform(-1.8, 1.8), caso.uniform(.2, 7.8), .02)) @ giro(caso.uniform(0, 180)), s * .2)
fatto(p)
p = Pezzo("bull_flangia"); p.tornito([(2.78, 0), (2.78, .34), (3.0, .42), (3.55, .42), (3.62, .34), (3.62, 0)], "ghisa", 72, T((0, 0, 1.9)) @ Y, chiuso=True); p.tornito([(2.76, .42), (2.86, .50), (2.98, .42)], "rame", 72, T((0, 0, 1.9)) @ Y); [p.bullone(.20, T((0, -.42, 1.9)) @ giro(45 * k + 22.5, 'Y') @ T((0, 0, 3.28)) @ Y, "rame") for k in range(8)]; fatto(p)
# Il setto del silenziatore: due lamiere forate ai lati, dietro cui passa l'ondata.
p = Pezzo("bull_setto")
for s in (-1, 1):
    p.blocco((1.5, .22, 5.0), "acciaio", T((s * 2.05, 0, 1.9)), .06); p.blocco((.16, .42, 5.0), "acciaio", T((s * 1.30, 0, 1.9)), .06)
    for i in range(3): [p.tornito([(.10, 0), (.16, .02), (.16, .05), (.10, .05)], "scuro", 16, T((s * (1.62 + .36 * i), -.11, .5 + .42 * k)) @ Y) for k in range(8)]
fatto(p)
p = Pezzo("bull_bocca"); p.tornito([(2.75, 0), (2.75, 1.1), (2.86, 1.28), (3.06, 1.30), (3.16, 1.16), (3.12, 0)], "metallo", 96, T((0, 0, 1.9)) @ giro(-90, 'X'), chiuso=True); fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True; d.show_shadows = True
    scena.render.resolution_x, scena.render.resolution_y = 1280, 720; per = {o.name: o for o in pezzi}
    def metti(n, x=0, y=0, z=0, m=Matrix.Identity(4)): o = per[n].copy(); scena.collection.objects.link(o); o.matrix_world = T((x, y, z)) @ m; o.hide_render = False
    for o in pezzi: o.hide_render = True; o.location.z = -900
    metti("bull_piano"); metti("bull_testa", m=giro(-90)); metti("bull_riga", m=giro(180)); metti("bull_chiave", m=giro(-160)); metti("bull_flangia", 0, -9.7, 0, giro(180)); metti("bull_volta", z=12)
    for k in range(12):
        if k != 9: metti(f"bull_parete_{k % 2}", m=giro(30 * k) @ T((10, 0, 0)) @ giro(-90))
    for k in range(5): metti("bull_tubo", 0, -10 - 8 * k, 0, giro(180))
    metti("bull_setto", 0, -26); metti("bull_setto", 0, -42)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, (da, a, mm) in enumerate((((-8.6, .4, 1.8), (0, 0, .9), 20), ((-3.6, 4.6, 5.2), (0, 0, .6), 22), ((.2, -4.5, 1.8), (0, -30, 1.7), 20), ((-5.4, -5.2, 1.8), (-3, -1, .9), 24))):
        c.data.lens = mm; c.location = da; c.rotation_euler = (Vector(a) - Vector(da)).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"bull_{k}.png"); bpy.ops.render.render(write_still=True)
