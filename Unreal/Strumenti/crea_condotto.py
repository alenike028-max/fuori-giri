"""Modella il condotto di aspirazione: filtro, soffietto di gomma, collettore, ventola, farfalla, fondo e vano motore.

blender -b --factory-startup -P crea_condotto.py -- cartella_uscita [cartella_foto]
Tutto originale, misure in metri viste da Elia. Il condotto corre lungo X; le pareti modellate sono quella di sinistra
(+Y qui, -Y in Unreal): girate di 180 gradi fanno quella di destra. Devono restare d'accordo con AspirazioneGameMode.cpp.
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *  # noqa: E402,F403

META, ALTO, SOTTO, MODULO, SQUARCIO = 4.5, 9.0, -12.0, 3.0, 6.2
random.seed(5)
pezzi = []
def fatto(p): pezzi.append(p.salva())


def tela(p, righe, m, chiusa=False):
    """Superficie da una griglia di punti."""
    bm = bmesh.new(); v = [[bm.verts.new(q) for q in r] for r in righe]
    for a, b in zip(v, v[1:]):
        n = len(a)
        for i in range(n if chiusa else n - 1): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    return bm


def sezione(da, a, r=1.3):
    """Parete e mezzo soffitto con l'angolo tondo: (y, z, verso fuori y, verso fuori z)."""
    f = []
    if da < ALTO - r:
        cima = min(a, ALTO - r); n = max(1, round((cima - da) / 1.5))
        f += [(META, da + (cima - da) * i / n, 1, 0) for i in range(n + 1)]
    if a >= ALTO:
        f += [(META - r + r * math.cos(t), ALTO - r + r * math.sin(t), math.cos(t), math.sin(t)) for t in (math.pi / 2 * i / 8 for i in range(1, 9))]
        f += [((META - r) * (1 - i / 3), ALTO, 0, 1) for i in range(1, 4)]
    return f


def parete(p, da, a, onda, m, passi):
    xs = [MODULO * (i / passi - .5) for i in range(passi + 1)]
    bm = tela(p, [[(x, y + ny * onda(x), z + nz * onda(x)) for y, z, ny, nz in sezione(da, a)] for x in xs], m)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if sum(f.normal.y * f.calc_area() for f in bm.faces) > 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
    p.unisci(bm, m)


def scritta(p, testo, alto, m, dove):
    c = bpy.data.curves.new("t", 'FONT'); c.body, c.size, c.extrude, c.align_x = testo, alto, .02, 'CENTER'
    o = bpy.data.objects.new("t", c); scena.collection.objects.link(o)
    me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); bm = bmesh.new(); bm.from_mesh(me)
    p.unisci(bm, m, dove); bpy.data.objects.remove(o)
# Scritta in piedi sulla parete di sinistra, letta guardando verso +Y.
def sul_muro(x, z, y=META - .02): return T((x, y, z)) @ giro(90, 'X')


# Soffietto di gomma: anelli morbidi, a pezzi perche lungo lo strappo manca la parte bassa.
def soffietto(x): return .42 * (.5 - .5 * math.cos(2 * math.pi * x / .75)) ** .75
for nome, da, a in (("fondo", SOTTO, 0), ("basso", 0, SQUARCIO), ("alto", SQUARCIO, ALTO)):
    p = Pezzo("condotto_gomma_" + nome); parete(p, da, a, soffietto, "gomma", 48); fatto(p)

# Collettore in alluminio fuso: liscio, con la flangia imbullonata e la bava della fusione.
def flangia(x): return -.16 if abs(abs(x) - 1.5) < .2 else 0
p = Pezzo("condotto_fuso"); parete(p, SOTTO, ALTO, lambda x: 0, "alluminio", 3)
for x in (-1.32, 1.32):
    bm = tela(p, [[(x + dx, y - ny * d, z - nz * d) for y, z, ny, nz in sezione(SOTTO, ALTO)] for dx, d in ((-.17, 0), (-.15, .12), (-.11, .16), (.11, .16), (.15, .12), (.17, 0))], "alluminio")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if sum(f.normal.y * f.calc_area() for f in bm.faces) > 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
    p.unisci(bm, "alluminio")
for z in (.9, 2.7, 4.5, 6.3): p.bullone(.1, T((1.32, META - .16, z)) @ giro(90, 'X'), "acciaio")
p.blocco((MODULO, .05, .05), "alluminio", T((0, META, 3.6)), .02); fatto(p)

# Filtro: carta a pieghe con i cordoni di colla, telaio in gomma e coperchio di plastica nervato.
p = Pezzo("condotto_carta"); PIEGA = .5
def zig(x):
    t = abs((x / PIEGA) % 1 - .5) * 2; return 4.32 + 1.15 * (t * t * (3 - 2 * t) * .35 + t * .65)
xs = [MODULO * (i / 72 - .5) for i in range(73)]
bm = tela(p, [[(x, zig(x), z) for z in (SOTTO, -6, 0, 2.25, 4.5, 6.75, ALTO)] for x in xs], "carta")
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
if sum(f.normal.y * f.calc_area() for f in bm.faces) > 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
p.unisci(bm, "carta")
for z in (1.6, 3.9, 6.2):
    bm = tela(p, [[(x, zig(x) - .035 + .04 * math.cos(t), z + .045 * math.sin(t)) for t in (2 * math.pi * k / 6 for k in range(6))] for x in xs], "bianco", True); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "bianco")
p.blocco((MODULO, 1.5, .5), "gomma", T((0, 4.95, 8.8)), .12); p.blocco((MODULO, 1.3, .3), "gomma", T((0, 4.95, .08)), .1); fatto(p)
p = Pezzo("condotto_coperchio"); p.blocco((MODULO, 9.6, .3), "plastica", T((0, 0, 9.15)), .05)
for x in (-.75, .75): p.blocco((.12, 9, .42), "plastica", T((x, 0, 8.85)), .04)
for y in (-3, -1, 1, 3): p.blocco((MODULO, .1, .26), "plastica", T((0, y, 8.92)), .03)
scritta(p, ">PA66-GF30<", .42, "plastica", T((0, 0, 8.99)) @ giro(180, 'X')); fatto(p)

# Pavimenti: lamiera stirata del filtro, passerella sul soffietto, fondo lavorato del collettore. Cinque metri l'uno.
def pavimento(nome, base, sopra):
    p = Pezzo(nome); p.blocco((5, 10, 1.18), base, T((0, 0, -.6)), .03); sopra(p); fatto(p)
def lamiera(p):
    for i in range(20):
        for j in range(18):
            bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=8, v_segments=4, radius=1, matrix=T((-2.375 + .25 * i, -4.25 + .5 * j + .25 * (i % 2), -.012)) @ giro(45 if (i + j) % 2 else -45) @ Matrix.Diagonal((.15, .04, .028, 1)))
            p.unisci(bm, "acciaio")
    for y in (-4.1, 4.1): p.blocco((5, .5, .07), "alluminio", T((0, y, .0)), .02)
def passerella(p):
    for i in range(20):
        p.tornito([(.001, -5), (.075, -5), (.075, 5), (.001, 5)], "gomma", 10, T((-2.375 + .25 * i, 0, -.045)) @ giro(90, 'X'))
    p.blocco((4.96, 3.2, .06), "acciaio", T((0, 0, .0)), .015)
    for x in (-2.2, 0, 2.2):
        for y in (-1.45, 1.45): p.tornito([(0, .05), (.05, .045), (.075, .03), (.08, .0)], "ottone", 16, T((x, y, .0)))
def lavorato(p):
    for y in (-3.4, 3.4): p.blocco((5, .16, .05), "alluminio", T((0, y, .0)), .02)
    for y in (-4.1, 4.1):
        for x in (-1.6, 0, 1.6): p.bullone(.09, T((x, y, -.005)), "acciaio")
pavimento("condotto_pav_filtro", "acciaio", lamiera); pavimento("condotto_pav_gomma", "gomma", passerella); pavimento("condotto_pav_fuso", "alluminio", lavorato)
# Bordo del vuoto: labbro d'ottone consumato e sotto una spalla nervata fino al fondo. Il vuoto sta verso +X.
p = Pezzo("condotto_bordo")
p.blocco((.5, 9.9, .1), "ottone", T((-.23, 0, -.03)), .04); p.blocco((.1, 9.9, .55), "ottone", T((0, 0, -.27)), .04)
for i in range(9): p.bullone(.07, T((.05, -4 + i, -.3)) @ giro(90, 'Y'), "acciaio")
p.blocco((.3, 10, 11.4), "plastica", T((-.2, 0, -6.2)), .03)
for i in range(11): p.blocco((.5, .14, 11), "plastica", T((.02, -4.5 + .9 * i, -6.4)), .04)
fatto(p)

# Fondo della scatola: vasca nervata con lo sporco di anni. Dieci metri, piano a quota zero.
p = Pezzo("condotto_vasca"); p.blocco((10, 10.4, .4), "plastica", T((0, 0, -.2)), .02)
for x in (-3.5, 3.5): p.blocco((.25, 10, .3), "plastica", T((x, 0, .05)), .08)
for y in (-2.6, 2.6): p.blocco((10, .2, .22), "plastica", T((0, y, .03)), .06)
p.tornito([(.55, .02), (.6, .1), (.85, .1), (.95, .0)], "gomma", 32, T((-1.2, .4, 0))); p.tornito([(0, .015), (.56, .015)], "scuro", 32, T((-1.2, .4, 0)))
bm = bmesh.new(); f = [bm.verts.new((1.5 + r * math.cos(t), -.5 + .8 * r * math.sin(t), .03)) for t, r in ((2 * math.pi * i / 48, 1.55 + .35 * math.sin(3 * 2 * math.pi * i / 48) + .15 * math.sin(7 * 2 * math.pi * i / 48)) for i in range(48))]; bm.faces.new(f); p.unisci(bm, "acqua")
for _ in range(90):
    r = random.choice((.04, .06, .09, .16)); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=2, radius=r)
    for v in bm.verts: v.co *= random.uniform(.8, 1.15)
    x, y = random.uniform(-4.8, 4.8), random.gauss(0, 2.2); p.unisci(bm, "pietra", T((x, max(-4.6, min(4.6, y)), r * .55)) @ giro(random.uniform(0, 360)) @ Matrix.Diagonal((1, .8, .65, 1)))
def foglia(p, dove, lunga=3.4):
    """Foglia secca accartocciata, con le nervature."""
    n = 24
    def pt(i, j):
        t, s = i / n, j / 8 - 1; largo = lunga * .28 * math.sin(math.pi * t ** .8) * (1 + .12 * math.sin(t * 40))
        return (lunga * (t - .5), s * largo, .12 + .55 * (abs(s) ** 1.6) * largo / lunga * 2 + .35 * (t - .5) ** 2 + .03 * math.cos(s * 9 + t * 25))
    bm = tela(p, [[pt(i, j) for j in range(17)] for i in range(n + 1)], "foglia"); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); p.unisci(bm, "foglia", dove)
    bm = tela(p, [[(lunga * (i / n - .5) * 1.12, .03 * math.cos(a), .13 + .35 * (i / n - .5) ** 2 + .03 * math.sin(a)) for a in (0, 1.57, 3.14, 4.71)] for i in range(n + 1)], "foglia", True); p.unisci(bm, "foglia", dove)
foglia(p, T((2.2, 2.9, .05)) @ giro(35)); foglia(p, T((-3.4, -2.7, .05)) @ giro(-70), 2.3)
p.bullone(.35, T((-2.6, 2.6, .35)) @ giro(80, 'Y'), "acciaio"); fatto(p)

# Ventola: pale svergolate con il profilo vero, mozzo, telaio tondo e griglia. Gira attorno a X, origine nel mozzo.
p = Pezzo("condotto_pala"); file = []
for i in range(15):
    k = i / 14; r = .8 + 3.35 * k; corda = 1.25 + 1.1 * math.sin(math.pi * (.15 + .6 * k)); g = math.radians(58 - 30 * k); riga = []
    for j in range(24):
        a = 2 * math.pi * j / 24; s = math.cos(a) * .5; sp = .11 * (1 - .5 * k) * math.sin(a) * math.sqrt(max(0, .5 - s)) * 1.5 + .16 * (1 - 4 * s * s) * .5
        u = s * corda + .35 * k * k; riga.append((u * math.cos(g) * -1 + sp * math.sin(g), u * math.sin(g) + sp * math.cos(g), r))
    file.append(riga)
bm = tela(p, file, "plastica", True); bm.faces.new([v for v in bm.verts][-24:]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "nylon"); fatto(p)
p = Pezzo("condotto_mozzo"); ax = giro(90, 'Y')
p.tornito([(0, .75), (.3, .74), (.62, .62), (.9, .35), (1.0, .05), (1.0, -.55), (.92, -.62), (0, -.62)], "nylon", 64, ax)
p.tornito([(0, .8), (.2, .8), (.24, .76), (.24, .7)], "ottone", 32, ax)
for i in range(6): p.bullone(.07, ax @ giro(60 * i) @ T((.55, 0, .64)), "acciaio")
for i in range(7): p.blocco((.5, .5, .5), "nylon", giro(360 * i / 7, 'X') @ T((-.1, 0, .85)), .12)
fatto(p)
p = Pezzo("condotto_telaio"); r = 4.3; bm = bmesh.new(); L = 64
quadro = []
for i in range(L):
    a = 2 * math.pi * i / L; c, s = math.cos(a), math.sin(a); k = 5.0 / max(abs(c), abs(s)); quadro.append((k * c, k * s))
an = [[(x, rr * math.cos(2 * math.pi * i / L), rr * math.sin(2 * math.pi * i / L)) for i in range(L)] for x, rr in ((-1.2, r + .1), (.35, r + .02), (.5, r + .12), (.5, r + .3), (.38, r + .36))] + [[(.3, y, z) for y, z in quadro]]
bm = tela(p, an, "plastica", True); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "plastica")
for y in (-4.1, 4.1):
    for z in (-3.9, 3.9): p.bullone(.14, T((.3, y, z)) @ ax, "acciaio")
for g in (45, 165, 285): p.blocco((.25, .35, 4.4), "plastica", T((-1.05, 0, 0)) @ giro(g, 'X') @ T((0, 0, 2.2)), .08)
p.tornito([(0, .2), (.8, .2), (.95, .05), (.95, -.9), (0, -.9)], "acciaio", 48, T((-1.0, 0, 0)) @ ax); fatto(p)
p = Pezzo("condotto_griglia")
for rr in (.7, 1.3, 1.9, 2.5, 3.1, 3.7, 4.3): p.tornito([(rr - .045, 0), (rr, .045), (rr + .045, 0), (rr, -.045)], "acciaio", 72, ax, True)
for i in range(8): p.tornito([(.05, .7), (.05, 4.4)], "acciaio", 8, T((-.07, 0, 0)) @ giro(45 * i, 'X'))
fatto(p)

# Farfalla: disco d'ottone lavorato, avvitato all'alberino; gira attorno a Z.
p = Pezzo("condotto_farfalla"); L = 4.42
bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1, matrix=Matrix.Diagonal((.26, 2 * L, 2 * L, 1)))
bmesh.ops.bevel(bm, geom=[e for e in bm.edges if abs((e.verts[0].co - e.verts[1].co).x) > .1], offset=1.25, segments=10, affect='EDGES', profile=.5); bmesh.ops.bevel(bm, geom=[e for e in bm.edges if abs((e.verts[0].co - e.verts[1].co).x) < .01 and abs(e.calc_face_angle(0)) > 1], offset=.05, segments=2, affect='EDGES', profile=.5); p.unisci(bm, "ottone")
p.tornito([(.24, -4.5), (.24, 4.5)], "acciaio", 32)
for s in (-1, 1):
    for z in (-2.6, 0, 2.6):
        for y in (-.75, .75): p.bullone(.13, T((s * .13, y, z)) @ giro(90 * s, 'Y'), "acciaio")
        p.blocco((.12, 2.2, .7), "ottone", T((s * .17, 0, z)), .05)
for r0 in (1.1, 2.0, 2.9, 3.8): p.tornito([(r0 - .02, -.137), (r0 + .02, -.137), (r0 + .02, .137), (r0 - .02, .137)], "acciaio", 72, ax, True)
fatto(p)

# Riparo: blocco di silicone blu con la finestrella (posizioni come in AspirazioneGameMode.cpp).
p = Pezzo("condotto_riparo")
for (x0, x1), (z0, z1) in (((-1.7, 1.7), (0, 1.18)), ((-1.7, 1.7), (2.12, 2.6)), ((-1.7, -.75), (1.14, 2.16)), ((.75, 1.7), (1.14, 2.16))): p.blocco((x1 - x0, .75, z1 - z0), "azzurro", T(((x0 + x1) / 2, 0, (z0 + z1) / 2)), .07)
for z in (.25, .5, .75): p.blocco((3.0, .8, .07), "azzurro", T((0, 0, z)), .03)
for x in (-1.5, 1.5):
    for z in (.18, 2.4): p.bullone(.08, T((x, .38, z)) @ giro(-90, 'X'), "acciaio")
bm = bmesh.new()
for a, b in ((-.82, 1.1), (.82, 1.1)): pass
bm.free()
for x in (-.79, .79): p.blocco((.1, .84, 1.1), "acciaio", T((x, 0, 1.65)), .03)
for z in (1.14, 2.16): p.blocco((1.68, .84, .1), "acciaio", T((0, 0, z)), .03)
fatto(p)

# Fascetta stringitubo: nastro forato che risale, cassa della vite. Origine a terra, faccia verso +Y (dentro il condotto).
p = Pezzo("condotto_fascetta"); p.blocco((.40, .050, 2.5), "acciaio", T((0, .010, 1.25)), .006)
for s in (-1, 1): p.tornito([(0, 0), (.030, 0), (.030, 2.5), (0, 2.5)], "acciaio", 20, T((s * .200, .022, 0)))  # bordi arrotolati: non tagliano la gomma
for i in range(14):  # le tacche dove morde la vite: labbro stampato e fondo scuro
    D = T((0, .036, .089 + .1786 * i)) @ giro(11, 'Y'); p.blocco((.285, .012, .082), "acciaio", D, .005); p.blocco((.250, .012, .048), "scuro", D @ T((0, .0025, 0)), .004)
C = T((0, .115, 1.25)); p.blocco((.47, .190, .56), "acciaio", C, .050); p.blocco((.36, .030, .44), "acciaio", C @ T((0, .096, 0)), .014)
for z in (-.24, .24): p.blocco((.50, .150, .035), "acciaio", C @ T((0, -.010, z)), .012)
for x in (-.19, .19):
    for z in (-.18, .18): p.tornito([(0, .022), (.018, .020), (.026, .010), (.028, 0), (0, 0)], "acciaio", 24, C @ T((x, .094, z)) @ giro(-90, 'X'))
V = C @ T((0, .012, .28)); p.tornito([(0, -.62), (.066, -.62), (.066, .03), (.128, .035), (.132, .045), (.132, .062), (.105, .070), (0, .070)], "acciaio", 48, V)
bm = bmesh.new(); bmesh.ops.create_cone(bm, segments=6, cap_ends=True, radius1=.098, radius2=.098, depth=.115, matrix=T((0, 0, .125))); bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.010, segments=3, affect='EDGES', profile=.5); p.unisci(bm, "acciaio", V)
p.blocco((.215, .024, .030), "scuro", V @ T((0, 0, .176)), .003)
for i in range(7): p.tornito([(.064, -.008), (.078, 0), (.064, .008)], "acciaio", 32, V @ T((0, 0, -.60 + i * .024)) @ giro(5, 'X'), True)
for t, z, a in (("INOX", .11, .085), ("40 - 60", .0, .060), ("9 mm", -.10, .060)): scritta(p, t, a, "scuro", C @ T((0, .100, z)) @ giro(180) @ giro(90, 'X'))
fatto(p)

# Orlo dello strappo: gomma lacerata con i fili della tela. Lungo sei metri, orlo a quota zero, punte verso il basso.
p = Pezzo("condotto_orlo"); x = -3.0
while x < 3:
    l = random.uniform(.35, .95); h = random.uniform(.25, 1.0); m = x + l * random.uniform(.3, .7); esce = random.uniform(-.1, .55); s = .09
    bm = bmesh.new(); A = [bm.verts.new(q) for q in ((x, 0, .25), (x + l, 0, .25), (m + .06, esce, -h), (m - .06, esce, -h))]; f = bm.faces.new(A)
    e = bmesh.ops.extrude_face_region(bm, geom=[f]); bmesh.ops.translate(bm, vec=(0, s, 0), verts=[q for q in e["geom"] if isinstance(q, bmesh.types.BMVert)])
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=3, use_grid_fill=True)
    for q in bm.verts:
        if q.co.z < .1: q.co += Vector((random.uniform(-.03, .03), .1 * math.sin(q.co.z * 4), random.uniform(-.03, .03)))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); p.unisci(bm, "gomma")
    for _ in range(3):
        a, c = random.uniform(x, x + l), random.uniform(-.4, .4); lungo = random.uniform(.3, .9)
        bm = tela(p, [[(a + c * t * t + .012 * math.cos(q), .05 + esce * t + .012 * math.sin(q), -.6 * h * t - lungo * t * t) for q in (0, 2.1, 4.2)] for t in (k / 6 for k in range(7))], "tela", True); p.unisci(bm, "tela")
    x += l * .85
fatto(p)

# Valvola di aspirazione in fondo: fungo, stelo e sede. Origine al centro del condotto, si vede da -X.
p = Pezzo("condotto_valvola"); vs = giro(-90, 'Y')
p.tornito([(3.3, -.15), (3.35, .0), (3.2, .12), (2.2, .35), (1.1, .9), (.55, 1.9), (.42, 3.0), (.42, 9)], "acciaio", 96, vs); fatto(p)
# La sede resta ferma mentre il piattello si apre: tra i due c'e la fessura da cui si passa.
p = Pezzo("condotto_sede")
p.tornito([(3.45, -.1), (3.45, .35), (3.75, .5), (4.1, .5), (4.2, .3), (7, .3)], "ottone", 96, vs); fatto(p)

# Vano motore: il mondo dei giganti oltre lo strappo. Sta tra 9 e 45 metri a destra (-Y), pavimento a -30.
p = Pezzo("condotto_vano")
p.blocco((90, 40, 1), "plastica", T((0, -26, -30.5)), .1)
for i in range(9): p.blocco((1.2, 38, .9), "plastica", T((-40 + 10 * i, -26, -29.8)), .3)
p.blocco((56, 14, 34), "ghisa", T((4, -38, -14)), 1.2)                                    # monoblocco
for i in range(12): p.blocco((1.1, 1.6, 26), "ghisa", T((-20 + 4.4 * i, -31, -15)), .4)
p.blocco((58, 15, 3), "alluminio", T((4, -37.6, 4.6)), .5); p.blocco((52, 11, 7), "plastica", T((4, -37, 9.5)), 1.6)
for i in range(11): p.bullone(.9, T((-22 + 5.2 * i, -30.9, 5.0)) @ giro(90, 'X'), "acciaio")
def tubo(punti, r, m, anelli=()):
    c = bpy.data.curves.new("c", 'CURVE'); c.dimensions = '3D'; c.bevel_depth, c.bevel_resolution, c.resolution_u = r, 5, 10; s = c.splines.new('NURBS'); s.points.add(len(punti) - 1); s.use_endpoint_u, s.order_u = True, 4
    for q, b in zip(punti, s.points): b.co = (*q, 1)
    o = bpy.data.objects.new("c", c); scena.collection.objects.link(o); bm = bmesh.new(); bm.from_mesh(o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()); p.unisci(bm, m); bpy.data.objects.remove(o)
tubo([(-44, -20, -18), (-24, -19, -20), (-10, -24, -12), (6, -21, -16), (24, -22, -8), (44, -18, -12)], 2.1, "gomma")
tubo([(-44, -16, -26), (-20, -15, -25), (0, -18, -27), (20, -14, -24), (44, -17, -26)], 1.3, "azzurro")
tubo([(-40, -28, 14), (-22, -24, 11), (-4, -27, 16), (18, -24, 12), (42, -29, 16)], .8, "rosso")
for k in range(5): tubo([(-44, -22 - .9 * k, 4 + .5 * k), (-15, -23 - .8 * k, 1 + .6 * k), (10, -24 - .7 * k, 5 + .3 * k), (44, -21 - .9 * k, 2 + .6 * k)], .33, "scuro" if k % 2 else "rosso")
for i in range(4): tubo([(-14 + 12 * i, -33, 12), (-14 + 12 * i, -27, 14), (-12 + 12 * i, -24, 4), (-15 + 12 * i, -26, -10)], 1.0, "alluminio")
p.blocco((16, 12, 13), "plastica", T((-34, -34, -23)), .8)
for x in (-39, -29): p.tornito([(1.0, 0), (1.0, 2.0), (.8, 2.2), (0, 2.2)], "ghisa", 32, T((x, -34, -16.5)))
fatto(p)

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True; d.show_backface_culling = True
    scena.render.resolution_x, scena.render.resolution_y = 400, 300
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 400
    for k, o in enumerate(pezzi):
        for q in pezzi: q.hide_render = q is not o
        lo, hi = (Vector(f(b[j] for b in o.bound_box) for j in range(3)) for f in (min, max)); m = (lo + hi) / 2; h = (hi - lo).length
        verso = {"condotto_vano": (-.3, 1, .3), "condotto_coperchio": (-.4, -.4, -1), "condotto_pala": (1, -.4, .2), "condotto_mozzo": (1, -.6, .4), "condotto_telaio": (1, -.4, .2), "condotto_griglia": (1, -.4, .2), "condotto_bordo": (1, -.5, .5), "condotto_fascetta": (-.5, 1, .2), "condotto_riparo": (-.5, 1, .3)}.get(o.name, (-.6, -1, .6))
        c.location = m + Vector(verso).normalized() * h * 1.05
        c.rotation_euler = (m - c.location).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"con_{k:02d}.png"); bpy.ops.render.render(write_still=True)
