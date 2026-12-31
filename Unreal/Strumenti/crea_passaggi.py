"""Il varco tra un luogo e l'altro: un bordo lavorato a cui aggrapparsi e un cunicolo stretto con la luce in fondo.

blender -b --factory-startup -P crea_passaggi.py -- cartella_uscita [cartella_foto]
Origine al centro del bordo in basso, dove si posano le mani; si entra verso +X. Una versione per materiale.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

LARGO, ALTO, RAGGIO = .78, 1.12, .26  # mezza larghezza, altezza, spigoli tondi


def sezione(fuori, passi=9):
    """Il contorno dell'apertura, allargato di quanto si chiede: punti (y, z) in giro."""
    a, h, r = LARGO + fuori, ALTO / 2 + fuori, RAGGIO + max(fuori, -.12); punti = []
    for cy, cz, da in ((a - r, h - r, 0), (-a + r, h - r, 90), (-a + r, -h + r, 180), (a - r, -h + r, 270)):
        for k in range(passi):
            g = math.radians(da + 90 * k / (passi - 1)); punti.append((cy + r * math.cos(g), cz + r * math.sin(g) + ALTO / 2))
    return punti


def scende(x): return -.19 * max(0, x - .95) ** 2

def guaina(p, profilo, m):
    """Una sequenza (x, quanto fuori) fatta scorrere lungo l'apertura, che oltre un metro scende."""
    bm = bmesh.new(); file = [[bm.verts.new((x, y, z + scende(x))) for y, z in sezione(f)] for x, f in profilo]
    for a, b in zip(file, file[1:]):
        for i in range(len(a)):
            j = (i + 1) % len(a); bm.faces.new((a[i], a[j], b[j], b[i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, m)


def varco(nome, bordo, dentro, vite):
    p = Pezzo(nome)
    # Il labbro: tondo dove passano le mani, poi la flangia contro la parete.
    guaina(p, [(.10, .30), (-.03, .30), (-.055, .285), (-.06, .26), (-.06, .085), (-.10, .070), (-.125, .040), (-.125, .012), (-.10, -.008), (-.04, -.012), (.10, -.012)], bordo)
    # Il cunicolo: costole basse, sempre piu strette, e una curva che nasconde la fine.
    profilo = []
    for k in range(14):
        x = .10 + k * .24; s = -.012 - .012 * k
        profilo += [(x, s), (x + .15, s), (x + .17, s - .028), (x + .22, s - .028)]
    guaina(p, profilo, dentro)
    p.blocco((.02, 1.1, .74), "luce", T((3.44, 0, ALTO / 2 + scende(3.44))), .008)
    # Otto viti sulla flangia e due graffi di chi e gia passato: il metallo chiaro lo fa l'usura.
    for y, z in ((-.96, .22), (-.96, .90), (.96, .22), (.96, .90), (-.42, 1.31), (.42, 1.31), (-.42, -.19), (.42, -.19)):
        p.bullone(.042, T((-.06, y, z)) @ giro(-90, 'Y'), vite)
    return p.salva(1.0)


pezzi = [varco("varco_acciaio", "acciaio", "ghisa", "ottone"), varco("varco_alluminio", "alluminio", "alluminio", "acciaio"),
         varco("varco_gomma", "gomma", "gomma", "acciaio"), varco("varco_plastica", "plastica", "nylon", "ottone")]

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True
    scena.render.resolution_x, scena.render.resolution_y = 700, 500
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c
    for q in pezzi[1:]: q.hide_render = True
    m = Vector((0, 0, .5)); c.location = Vector((-2.6, -1.3, 1.3)); c.rotation_euler = (m - c.location).to_track_quat('-Z', 'Y').to_euler()
    scena.render.filepath = os.path.join(ARG[1], "varco.png"); bpy.ops.render.render(write_still=True)
