"""Modella i pezzi del cilindro: tutto originale, misure in metri, bordi arrotondati e forme leggibili.

blender -b --factory-startup -P crea_sala.py -- cartella_uscita [cartella_foto]
Le misure devono restare d'accordo con CilindroGameMode.cpp.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *  # noqa: E402,F403

RAGGIO, TESTATA = 10.0, 11.5
MEZZA = 16.875                                   # mezza apertura delle nicchie, in gradi
APERTURE = [(0, 0), (-90, 0), (-213.75, 4.5)]    # gradi (Unreal specchia la Y, quindi col segno meno), altezza del pavimento
ALTA = 3.5

pezzi = []
# Parete: camicia liscia con le righe lasciate dal pistone, quattro centimetri davanti ai blocchi.
p = Pezzo("sala_parete"); bm = bmesh.new()
righe = [(-2.0, 0)]
tagli = sorted({0.0, 3.5, 4.5, 8.0})
solchi = [1.2, 2.4, 3.85, 6.2, 8.4, 9.6, 10.3]
for z in tagli: righe.append((z, 0))
for z in solchi: righe += [(z - .05, 0), (z - .02, .03), (z + .02, .03), (z + .05, 0)]
righe.append((TESTATA, 0)); righe.sort()
PASSI = 256; R = RAGGIO - .04
v = [[bm.verts.new(((R + d) * math.cos(2 * math.pi * i / PASSI), (R + d) * math.sin(2 * math.pi * i / PASSI), z)) for i in range(PASSI)] for z, d in righe]
for k in range(len(righe) - 1):
    zm = (righe[k][0] + righe[k + 1][0]) / 2
    for i in range(PASSI):
        g = 360 * (i + .5) / PASSI
        if any(abs((g - a + 180) % 360 - 180) < MEZZA and b < zm < b + ALTA for a, b in APERTURE): continue
        bm.faces.new((v[k][(i + 1) % PASSI], v[k][i], v[k + 1][i], v[k + 1][(i + 1) % PASSI]))
bmesh.ops.delete(bm, geom=[x for x in bm.verts if not x.link_faces], context='VERTS')
p.unisci(bm, "metallo"); pezzi.append(p.salva())

# Cornice imbullonata delle nicchie, centrata sull'angolo zero.
p = Pezzo("sala_cornice"); r1, r2, L = RAGGIO - .09, RAGGIO + .25, 1.6
arco(p, r1, r2, ALTA, ALTA + .3, -MEZZA - L, MEZZA + L, "ottone"); arco(p, r1, RAGGIO + .65, -.3, .015, -MEZZA - L, MEZZA + L, "ottone")  # soglia: copre il bordo dritto del pavimento
for s in (-1, 1): arco(p, r1, r2, 0, ALTA, *sorted((s * MEZZA, s * (MEZZA + L))), "ottone", 3)
def verso_centro(g, z): return giro(g) @ T((r1, 0, z)) @ giro(-90, 'Y')
for g in (-15, -7.5, 0, 7.5, 15):
    p.bullone(.085, verso_centro(g, ALTA + .15), "metallo")
for s in (-1, 1):
    for z in (.45, 1.3, 2.2, 3.05): p.bullone(.085, verso_centro(s * (MEZZA + L / 2), z), "metallo")
pezzi.append(p.salva())

# Cielo del pistone: solchi, bordo smussato, impronte delle valvole. La cima e a quota zero.
p = Pezzo("sala_pistone"); prof = [(0, 0)]
for r in (2.3, 6.9, 8.9): prof += [(r - .07, 0), (r - .03, -.05), (r + .03, -.05), (r + .07, 0)]
prof += [(RAGGIO - .22, 0), (RAGGIO - .1, -.03), (RAGGIO - .05, -.1)]
for z in (.45, .9, 1.35): prof += [(RAGGIO - .05, -z), (RAGGIO - .2, -z - .02), (RAGGIO - .2, -z - .16), (RAGGIO - .05, -z - .18)]
prof.append((RAGGIO - .05, -2.2)); p.tornito(prof, "metallo", 128)
for g in (45, 135, 225, 315):
    p.tornito([(1.62, -.01), (1.66, .015), (1.82, .015), (1.86, -.01)], "scuro", 64, giro(g) @ T((4.7, 0, 0)))
pezzi.append(p.salva())

# Valvola vista da sotto: pende appena dal soffitto.
p = Pezzo("sala_valvola")
p.tornito([(0, -.07), (.5, -.07), (.56, -.03), (1.55, -.03), (1.75, -.06), (1.95, -.02), (2.0, .05)], "metallo", 64)
p.tornito([(1.98, .02), (2.02, -.05), (2.22, -.05), (2.28, .02)], "ottone", 64); pezzi.append(p.salva())

# Guarnizione di rame tra canna e testata.
p = Pezzo("sala_guarnizione")
p.tornito([(10.3, 11.12), (9.93, 11.12), (9.89, 11.16), (9.89, 11.44), (9.93, 11.48), (10.3, 11.48)], "rame", 128); pezzi.append(p.salva())

# Bocca filettata della candela: attraversa il soffitto.
p = Pezzo("sala_bocca"); prof = [(2.6, -.08), (2.08, -.08), (2.02, -.02)]
for z in (.05, .15, .25, .35): prof += [(2.0, z), (2.06, z + .05)]
prof += [(2.02, .5), (2.08, .56), (2.6, .56)]; p.tornito(prof, "ottone", 96)
for i in range(12): p.bullone(.09, giro(30 * i) @ T((2.34, 0, -.08)) @ giro(180, 'X'), "metallo")
pezzi.append(p.salva())

# Candela: dado, ceramica a costole, terminale.
p = Pezzo("sala_candela")
p.tornito([(0, 0), (.95, 0), (.95, .1), (.85, .18), (.62, .18)], "ottone", 48)
bm = bmesh.new(); bmesh.ops.create_cone(bm, segments=6, cap_ends=True, radius1=.72, radius2=.72, depth=.62, matrix=T((0, 0, .5)))
bmesh.ops.bevel(bm, geom=bm.edges[:], offset=.06, segments=3, affect='EDGES', profile=.5); p.unisci(bm, "metallo")
prof = [(.58, .8), (.55, .95), (.48, 1.05)]
for i in range(4): prof += [(.40, 1.15 + i * .27), (.46, 1.22 + i * .27), (.46, 1.28 + i * .27), (.40, 1.35 + i * .27)]
prof += [(.36, 2.3), (.30, 2.7), (.22, 2.75)]; p.tornito(prof, "bianco", 48)
p.tornito([(.16, 2.7), (.16, 2.85), (.24, 2.88), (.26, 3.05), (.22, 3.2), (0, 3.24)], "ottone", 32); pezzi.append(p.salva())

# Guasto: tubo con flangia allentata. L'origine e il dado da stringere, la parete sta verso +X.
p = Pezzo("sala_guasto"); asse = T((.42, 0, 0))
p.tornito([(.2, -1.2), (.2, 2.3)], "rame", 32, asse)
for z in (-.13, .02): p.tornito([(.2, z), (.32, z), (.35, z + .03), (.35, z + .08), (.32, z + .11), (.2, z + .11)], "metallo", 40, asse)
for z in (-1.05, 1.55): p.tornito([(.2, z), (.27, z), (.29, z + .03), (.29, z + .17), (.27, z + .2), (.2, z + .2)], "ottone", 32, asse)
for i in range(6): p.bullone(.055, asse @ giro(60 * i + 30) @ T((.27, 0, .13)))
p.tornito([(.0, 0), (.15, 0), (.15, .25), (0, .25)], "scuro", 32, T((.08, 0, 0)) @ giro(90, 'Y'))
p.tornito([(0, 0), (.028, 0), (.028, .15), (0, .16)], "metallo", 16, T((.09, 0, 0)) @ giro(-90, 'Y'))
p.bullone(.04, T((.03, 0, 0)) @ giro(-90, 'Y')); pezzi.append(p.salva())  # dado a misura della bocca della chiave

# Tubo orizzontale con fascette, lungo Y.
p = Pezzo("sala_tubo"); steso = giro(90, 'X')
p.tornito([(.13, -3.2), (.13, 3.2)], "rame", 24, steso)
for y in (-2.2, 0, 2.2): p.tornito([(.13, y - .1), (.17, y - .1), (.19, y - .07), (.19, y + .07), (.17, y + .1), (.13, y + .1)], "metallo", 24, steso)
pezzi.append(p.salva())

# Lampada da officina: attacco in alto, gabbia sotto.
p = Pezzo("sala_lampada")
p.tornito([(0, 0), (.3, 0), (.32, -.04), (.32, -.1), (.26, -.14), (0, -.14)], "metallo", 32)
p.tornito([(.2, -.14), (.22, -.24), (.17, -.36), (.08, -.42), (0, -.43)], "luce", 24)
for i in range(3): p.tornito([(.255, .0), (.27, .012), (.285, 0), (.27, -.012)], "scuro", 24, T((0, 0, -.18 - .08 * i)), chiuso=True)
for i in range(6): p.blocco((.02, .02, .3), "scuro", giro(60 * i) @ T((.27, 0, -.28)), .005)
pezzi.append(p.salva())

# Bullone grande, da spargere.
p = Pezzo("sala_bullone"); p.bullone(.16, Matrix.Identity(4)); pezzi.append(p.salva())

# Chiave a forchetta: impugnatura attorno all'origine, bocca verso +Z, centro del dado a 26.7 cm (LungaChiave in EliaCharacter.cpp).
p = Pezzo("sala_chiave")
def lastra(contorno, spesso, m, smusso, dove=Matrix.Identity(4)):
    """Una sagoma nel piano XZ, spessa lungo Y, con gli spigoli arrotondati."""
    bm = bmesh.new(); f = bm.faces.new([bm.verts.new((x, -spesso / 2, z)) for x, z in contorno])
    e = bmesh.ops.extrude_face_region(bm, geom=[f]); bmesh.ops.translate(bm, vec=(0, spesso, 0), verts=[v for v in e["geom"] if isinstance(v, bmesh.types.BMVert)])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.bevel(bm, geom=[x for x in bm.edges if x.calc_face_angle(0) > .9], offset=smusso, segments=3, affect='EDGES', profile=.5); p.unisci(bm, m, dove)
def curva(cx, cz, r, da, a, n): return [(cx + r * math.cos(math.radians(da + (a - da) * k / n)), cz + r * math.sin(math.radians(da + (a - da) * k / n))) for k in range(n + 1)]
DADO_, MEZZA = .267, .0205  # centro del dado e meta della bocca
testa = curva(0, DADO_ - .012, .047, -58, 42, 14) + curva(.0315, DADO_ + .030, .0085, 0, 180, 6)[:-1] + [(MEZZA, DADO_ + .024), (MEZZA, DADO_ - .012), (MEZZA * .55, DADO_ - .0225), (-MEZZA * .55, DADO_ - .0225), (-MEZZA, DADO_ - .012), (-MEZZA, DADO_ + .024)]
testa += curva(-.0315, DADO_ + .030, .0085, 0, 180, 6)[1:] + curva(0, DADO_ - .012, .047, 138, 238, 14)
lastra(testa, .017, "metallo", .0022)
# Il manico: due cordoni tondi e in mezzo la gola ribassata, con il nome della misura in rilievo.
lastra([(-.0125, -.050), (.0125, -.050), (.0105, .085), (.0160, .214), (-.0160, .214), (-.0105, .085)], .0085, "scuro", .001)
for s_ in (-1, 1):
    for a_, b_, xa, xb in ((-.050, .085, .0115, .0095), (.085, .216, .0095, .0165)):
        v0, v1 = Vector((s_ * xa, 0, a_)), Vector((s_ * xb, 0, b_)); d_ = v1 - v0
        p.tornito([(0, 0), (.0042, 0), (.0042, d_.length), (0, d_.length)], "metallo", 14, T(v0) @ d_.to_track_quat('Z', 'Y').to_matrix().to_4x4() @ Matrix.Diagonal((1, 1.35, 1, 1)))
# L'altra estremita: occhio chiuso, dove si appende.
prof = [(.0095, -.0070), (.0155, -.0070), (.0175, -.0045), (.0175, .0045), (.0155, .0070), (.0095, .0070), (.0082, .0050), (.0082, -.0050)]
p.tornito(prof, "metallo", 32, T((0, 0, -.063)) @ giro(90, 'X'), chiuso=True)
for z_ in (.02, .045, .07): p.blocco((.010, .0098, .004), "metallo", T((0, 0, z_)), .0012)
pezzi.append(p.salva())

if len(ARG) > 1:
    scena.render.engine = 'BLENDER_WORKBENCH'; d = scena.display.shading; d.light = 'STUDIO'; d.color_type = 'MATERIAL'; d.show_cavity = True
    scena.render.resolution_x = scena.render.resolution_y = 420
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); scena.collection.objects.link(c); scena.camera = c; c.data.clip_end = 200
    for k, o in enumerate(pezzi):
        for q in pezzi: q.hide_render = q is not o
        lo, hi = (Vector(f(b[j] for b in o.bound_box) for j in range(3)) for f in (min, max)); m = (lo + hi) / 2; h = (hi - lo).length
        sotto = o.name in ("sala_valvola", "sala_bocca", "sala_lampada")
        c.location = m + Vector((-1, -.7, -.7 if sotto else .6)).normalized() * h * 1.25
        c.rotation_euler = (m - c.location).to_track_quat('-Z', 'Y').to_euler(); scena.render.filepath = os.path.join(ARG[1], f"pezzo_{k:02d}.png"); bpy.ops.render.render(write_still=True)
