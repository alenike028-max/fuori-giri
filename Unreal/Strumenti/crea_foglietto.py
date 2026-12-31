"""Il foglietto dei ricordi: carta piegata in due, in piedi come una tenda, con le righe scritte a mano.

blender -b --factory-startup -P crea_foglietto.py -- cartella_uscita
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pezzi import *

caso = random.Random(1924); p = Pezzo("sala_foglietto"); L, A = .66, .46; X, Y = giro(90, 'Y'), giro(90, 'X')
def foglio(dove, verso):
    """Mezzo foglio, appena ondulato, con due spessori: si vede da tutte e due le parti."""
    bm = bmesh.new(); n, m = 14, 8
    def z(i, j): return .012 * math.sin(5 * i / n + 2 * j / m) + .010 * math.sin(9 * j / m + i) + (.05 * max(0, i / n - .8) * max(0, .3 - j / m) * 20 if verso > 0 else 0)
    for q in (.0, .006):
        V = [[bm.verts.new((L * (i / n - .5), z(i, j) + q, A * j / m)) for j in range(m + 1)] for i in range(n + 1)]
        for i in range(n):
            for j in range(m): f = (V[i][j], V[i + 1][j], V[i + 1][j + 1], V[i][j + 1]); bm.faces.new(f if q == 0 else f[::-1])
    for f in bm.faces: f.smooth = True
    p.unisci(bm, "foglio", dove)
P1, P2 = T((0, .19, 0)) @ giro(24, 'X'), T((0, -.19, 0)) @ giro(-24, 'X')  # le due meta si toccano in alto
foglio(P1, 1); foglio(P2, -1)
for k in range(6):  # la scrittura: tratti corti, mai diritti del tutto; davanti e +X nel gioco, qui il lato -Y
    x = -.25
    while x < .24:
        l = caso.uniform(.025, .09); p.blocco((min(l, .25 - x), .004, .008), "nylon", P2 @ T((x + l / 2, -.012, .10 + .055 * k + caso.uniform(-.004, .004))) @ giro(caso.uniform(-4, 4), 'Y'), .001); x += l + caso.uniform(.015, .03)
p.bm.transform(giro(90)); p.salva(1)
