"""L'interno dell'auto visto da fuori, attraverso il parabrezza: plancia, volante, sedili, tetto, montanti, portiere, divano dietro.

blender -b --factory-startup -P crea_interno.py -- cartella_uscita
Le misure sono scritte come nel gioco, in centimetri e con gli assi di Unreal: ogni pezzo va messo nell'origine del capitolo, senza girarlo.
Un centimetro vero dell'auto ne vale quarantacinque, come i giganti.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

def Q(x, y, z): return Vector((x / 100, -y / 100, z / 100))          # da Unreal a Blender: il lato si ribalta
def D(x, y, z, *g): return T(Q(x, y, z)) @ (g[0] if g else Matrix.Identity(4))
def B(dx, dy, dz): return (dx / 100, dy / 100, dz / 100)
def beccheggio(g): return giro(-g, 'Y')                              # alza il davanti (+X) di g gradi
def imbottito(p, misure, m, dove, n=4.5, tagli=14, conca=0.):
    """Un cuscino: spigoli tondi, facce appena gonfie. conca: quanto si incava la faccia davanti (-X)."""
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=2); bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=tagli, use_grid_fill=True); h = [q / 200 for q in misure]
    for v in bm.verts:
        c = v.co.copy(); s = sum(abs(q) ** n for q in c) ** (-1 / n); f = c * s
        if conca and f.x < 0: f.x += conca * (1 - min(1, f.y * f.y)) * (1 - min(1, f.z * f.z))
        v.co = Vector((f.x * h[0], f.y * h[1], f.z * h[2]))
    for f in bm.faces: f.smooth = True
    p.unisci(bm, m, dove)
def estruso(p, profilo, m, mezzo, cala=0., passi=36, da=None):
    """Un profilo chiuso (x, z) tirato lungo Y. cala: quanto si abbassa verso i lati, come un tetto."""
    bm = bmesh.new(); a = -mezzo if da is None else da; file = []
    for j in range(passi + 1):
        y = a + (mezzo - a) * j / passi; giu = cala * abs(y / mezzo) ** 4; file.append([bm.verts.new(Q(x, y, z - giu)) for x, z in profilo])
    for u, v in zip(file, file[1:]):
        for k in range(len(profilo)): bm.faces.new((u[k], u[(k + 1) % len(profilo)], v[(k + 1) % len(profilo)], v[k]))
    bm.faces.new(file[0]); bm.faces.new(file[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)
def morbida(punti, passi=6):
    """Passa per i punti con una curva: niente pieghe a spigolo."""
    out = []
    for i in range(len(punti) - 1):
        a, b, c, d = (Vector(punti[max(0, min(len(punti) - 1, i + k))]) for k in (-1, 0, 1, 2))
        for k in range(passi): t = k / passi; out.append(tuple(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return out + [tuple(punti[-1])]
def spessa(linea, s): return linea + [(x, z + s) for x, z in reversed(linea)]

# La plancia: morbida, con la cucitura, le feritoie dello sbrinatore e la palpebra sopra gli strumenti.
p = Pezzo("vetro_interno_plancia"); sopra = morbida([(620, -28), (1100, -36), (1520, -58), (1880, -110), (2060, -210), (2120, -380), (2085, -700), (1930, -1250), (1900, -1900)])
estruso(p, sopra + [(640, -1900)], "pelle_grande", 2920, 40)
for k in range(64): p.blocco(B(46, 14, 12), "tela", D(1938, -2820 + 89 * k, -128, beccheggio(-22)), .03)
p.blocco(B(190, 5000, 16), "nylon", D(800, 0, -26), .03)
for k in range(62): p.blocco(B(150, 22, 26), "plastica", D(800, -2440 + 80 * k, -18), .04)
imbottito(p, (820, 1560, 380), "pelle_grande", D(1750, 1350, -120, beccheggio(-7)), 5)
p.blocco(B(60, 1300, 300), "plastica", D(2115, 1350, -230, beccheggio(-16)), .2)
for s in (-1, 1): p.blocco(B(90, 620, 250), "plastica", D(2110, s * 2450, -470), .3); [p.blocco(B(70, 560, 16), "alluminio", D(2152, s * 2450, -560 + 45 * k), .04) for k in range(5)]
p.blocco(B(80, 900, 520), "plastica", D(2125, 0, -520), .3)
p.blocco(B(620, 440, 3), "foglio", D(1400, -1500, -40, giro(14) @ beccheggio(-2)), .01)  # un biglietto dimenticato, che si specchia nel vetro
p.salva(3)

# Il volante sta sotto il petto di chi guida: la mano impugna la corona di lato (i punti sono nel LEGGIMI della consegna).
p = Pezzo("vetro_interno_volante"); C = Q(2640, 1350, -860); n = Vector((.908, 0, .419)); su = Vector((-.419, 0, .908)); W = Matrix((Vector((0, 1, 0)), su, Vector((0, 1, 0)).cross(su))).transposed().to_4x4(); W.translation = C
if (W.to_3x3() @ Vector((0, 0, 1))).dot(n) < 0: W = W @ giro(180, 'Y')
p.tornito([(7.9 + .72 * math.cos(2 * math.pi * i / 20), .72 * math.sin(2 * math.pi * i / 20)) for i in range(20)], "pelle", 96, W, chiuso=True)
for k in range(90): p.blocco((.4, .07, .05), "tela", W @ giro(4 * k) @ T((7.3, 0, .38)) @ giro(16), .015)
for g in (0, 180, 270): p.blocco((5.4, 1.5, .35), "alluminio" if g == 270 else "plastica", W @ giro(g) @ T((4.9, 0, -.2)), .12)
p.tornito([(0, .9), (1.6, .8), (2.4, .35), (2.6, -.5), (0, -.5)], "pelle", 64, W); p.tornito([(1.5, -.4), (1.7, -9.5), (0, -9.5)], "plastica", 32, W); p.salva(2)

# Un sedile davanti, attorno a chi sta seduto a Y = 0: canne imbottite, fianchi alti, poggiatesta su due aste.
p = Pezzo("vetro_interno_sedile"); S = D(4960, 0, -1500, beccheggio(0) @ giro(14, 'Y'))
for k in range(8): imbottito(p, (420, 1420, 330), "pelle_grande", S @ T((0, 0, (-1150 + 312 * k) / 100)), 3.2, 12)
for s in (-1, 1):
    imbottito(p, (900, 520, 2350), "pelle_grande", S @ T((-.9, s * 9.2, -.3)), 3.6, 14); imbottito(p, (640, 420, 700), "pelle_grande", S @ T((.2, s * 8.0, 11.6)) @ giro(s * -24, 'X'), 3.2, 10)
    for k in range(34): p.blocco((.05, .10, .34), "tela", S @ T((-4.55, s * 7.6, -11 + .64 * k)), .02)
p.blocco(B(300, 2300, 2700), "plastica", S @ T((3.2, 0, -.2)), 1.2); imbottito(p, (520, 1300, 520), "pelle_grande", S @ T((.5, 0, 13.2)), 3.5, 12)
for s in (-1, 1): p.tornito([(.24, 0), (.24, 4.5)], "acciaio", 20, S @ T((1.2, s * 2.6, 14.5)))
imbottito(p, (430, 1240, 860), "pelle_grande", S @ T((.6, 0, 20.6)) @ giro(-8, 'Y'), 4.2, 16, .25); imbottito(p, (260, 860, 520), "tela", S @ T((-.75, 0, 20.6)) @ giro(-8, 'Y'), 4, 12)
imbottito(p, (2500, 2300, 620), "pelle_grande", D(3700, 0, -2600, beccheggio(8)), 4)
for s in (-1, 1): imbottito(p, (2100, 640, 600), "nylon", D(3420, s * 390, -2060, beccheggio(9)), 2.6, 14)  # le gambe: il gigante e in piedi, e le sue finiscono sotto il pavimento
p.salva(3)

# Il tetto: cielo chiaro dentro, lamiera fuori; alette, luce di cortesia, maniglie.
p = Pezzo("vetro_interno_tetto"); cielo = morbida([(3070, 1080), (3400, 1180), (3900, 1290), (4800, 1360), (6200, 1340), (7300, 1230), (8050, 1075)])
estruso(p, spessa(cielo, 22), "tela", 2960, 230); estruso(p, spessa([(x, z + 60) for x, z in cielo], 26), "verniciato", 3080, 250)
for s in (-1, 1):
    imbottito(p, (560, 1880, 74), "tela", D(3480, s * 1500, 1130, beccheggio(15)), 8, 10); p.blocco(B(40, 130, 60), "plastica", D(3270, s * 640, 1110), .1)
    p.blocco(B(30, 520, 10), "foglio", D(3560, s * 1500, 1106, beccheggio(15)), .02)
    for x0 in (4300, 6300): p.blocco(B(620, 60, 70), "plastica", D(x0, s * 2740, 1090), .25); [p.blocco(B(70, 90, 170), "plastica", D(x0 + k * 290, s * 2750, 1140), .2) for k in (-1, 1)]
    p.blocco(B(5100, 190, 230), "tela", D(5600, s * 2985, 1085), .8)
imbottito(p, (460, 760, 120), "plastica", D(3420, 0, 1128, beccheggio(15)), 6, 10); [p.blocco(B(150, 230, 18), "foglio", D(3420, s * 190, 1066, beccheggio(15)), .06) for s in (-1, 1)]
p.salva(3)

# I fianchi: montanti, portiere, cinture; il fondo scuro chiude tutto.
p = Pezzo("vetro_interno_fianchi")
for s in (-1, 1):
    p.blocco(B(2560, 130, 120), "tela", D(1800, s * 2990, 462, beccheggio(24)), .4)
    p.blocco(B(430, 170, 2700), "tela", D(4930, s * 3000, -200, giro(6, 'Y')), .5); p.blocco(B(900, 190, 1700), "tela", D(8080, s * 2960, 480, giro(-34, 'Y')), .6)
    for x0, l in ((3250, 3300), (6500, 2900)):
        p.blocco(B(l, 200, 2600), "pelle_grande", D(x0, s * 3080, -1480), .6); p.blocco(B(l - 60, 60, 36), "alluminio", D(x0, s * 2985, -170), .1); imbottito(p, (l * .55, 380, 240), "pelle_grande", D(x0, s * 2860, -900), 4, 10)
        imbottito(p, (l * .8, 60, 520), "tela", D(x0, s * 2972, -560), 6, 10)
    cin = [Q(4760, s * 2880, 560), Q(4800, s * 2560, -420), Q(4700, s * 2480, -2300)]
    for a, b in zip(cin, cin[1:]): v = b - a; p.blocco((v.length + .05, 2.1, .06), "nylon", T((a + b) / 2) @ v.to_track_quat('X', 'Y').to_matrix().to_4x4(), .02)
    p.blocco(B(90, 130, 260), "plastica", D(4760, s * 2900, 600), .2)
p.blocco(B(8800, 6300, 60), "nylon", D(4950, 0, -2820), .1); p.blocco(B(60, 6200, 2800), "nylon", D(640, 0, -1440), .1); p.salva(3)

# Dietro: divano, poggiatesta, cappelliera e la cornice del lunotto. Il vetro dietro e un buco: ci passa la nebbia della strada.
p = Pezzo("vetro_interno_dietro")
for s in (-1, 1):
    for k in range(5): imbottito(p, (460, 560, 1900), "pelle_grande", D(7480, s * (270 + 500 * k), -1050, giro(14, 'Y')), 5, 10)
    imbottito(p, (360, 1120, 620), "pelle_grande", D(7820, s * 1400, 110, giro(10, 'Y')), 4, 12); [p.tornito([(.22, 0), (.22, 4)], "acciaio", 16, D(7830, s * 1400 + k * 260, -420)) for k in (-1, 1)]
    p.blocco(B(1700, 700, 90), "tela", D(8620, s * 2680, 420, beccheggio(-47)), .4)
p.blocco(B(1500, 5600, 70), "tela", D(8500, 0, -260), .3); p.blocco(B(120, 6000, 2700), "plastica", D(8000, 0, -1620), .3); p.blocco(B(160, 5600, 130), "gomma", D(9180, 0, -190), .3)
for k in range(9): p.blocco(B(1650, 9, 9), "ottone", D(8620, -2000 + 500 * k, 430, beccheggio(-47)), .02)  # le righe del lunotto termico
p.salva(3)
