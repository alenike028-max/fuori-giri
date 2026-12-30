"""Superfici da motore, originali e senza giunte: rilievo e maschere a 2048 punti, calcolati da rumore filtrato.

blender -b --factory-startup -P crea_superfici.py -- cartella_uscita
Per ogni superficie: _rilievo (normale, verde verso il basso come vuole Unreal) e _maschere (R cavita, G ruvidita, B tono).
"""
import os, sys
import bpy, numpy as np

USCITA = os.path.abspath(sys.argv[sys.argv.index("--") + 1]); os.makedirs(USCITA, exist_ok=True)
N = 2048
caso = np.random.default_rng(12)
fy, fx = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N, indexing="ij")
F = np.hypot(fx, fy) + 1e-6


def norma(a, taglio=.5):
    lo, hi = np.percentile(a, (taglio, 100 - taglio)); return np.clip((a - lo) / (hi - lo), 0, 1)


def rumore(filtro): return norma(np.fft.ifft2(np.fft.fft2(caso.standard_normal((N, N))) * filtro).real)
def nuvole(scala, pendenza=1.6): return rumore(np.where(F < scala, 0, F ** -pendenza))
def grana(da, a): return rumore(np.exp(-(np.log(F / np.sqrt(da * a)) / np.log(a / da) * 2) ** 2))


def righe(gradi, stretta=.012, fini=500):
    """Graffi quasi dritti in una direzione: lunghi lungo di essa, sottili di traverso."""
    g = np.radians(gradi); lungo, traverso = fx * np.cos(g) + fy * np.sin(g), -fx * np.sin(g) + fy * np.cos(g)
    return rumore(np.exp(-(lungo / (stretta * fini)) ** 2) * np.exp(-(np.abs(traverso) / fini) ** 2) * (np.abs(traverso) > 12))


def dilata(a, r):
    for _ in range(r): a = np.maximum.reduce([a, np.roll(a, 1, 0), np.roll(a, -1, 0), np.roll(a, 1, 1), np.roll(a, -1, 1)])
    return a


def salva(nome, rgb):
    im = bpy.data.images.new(nome, N, N, alpha=False); im.colorspace_settings.name = "Non-Color"
    q = np.ones((N, N, 4), np.float32); q[..., :3] = rgb; im.pixels.foreach_set(q[::-1].ravel())
    im.file_format = "JPEG"; im.filepath_raw = os.path.join(USCITA, nome + ".jpg"); im.save(quality=93)


def superficie(nome, altezza, forza, ruvido, tono, cavita=None):
    dx = (np.roll(altezza, -1, 1) - np.roll(altezza, 1, 1)) * forza; dy = (np.roll(altezza, -1, 0) - np.roll(altezza, 1, 0)) * forza
    n = np.dstack((-dx, -dy, np.ones_like(dx))); n /= np.linalg.norm(n, axis=2, keepdims=True)
    salva(nome + "_rilievo", n * .5 + .5)
    salva(nome + "_maschere", np.dstack((np.ones_like(altezza) if cavita is None else cavita, ruvido, tono)))
    print("SUPERFICIE", nome)


macchie = nuvole(2); fini = grana(120, 500)
# Canna levigata: il disegno incrociato lasciato dalle pietre.
croce = np.maximum(righe(28, .01, 420), righe(-28, .01, 420))
superficie("levigata", croce, 2.2, norma(.6 * croce + .4 * macchie), norma(.35 * croce + .65 * macchie))
# Metallo spazzolato, con qualche graffio profondo.
s = righe(0, .006, 700); g = np.clip((np.maximum(righe(17, .004, 90), righe(71, .004, 90)) - .8) * 5, 0, 1)
superficie("spazzolata", s - .8 * g, 1.6, norma(.5 * s + .5 * macchie), np.clip(norma(.4 * s + .6 * macchie) + .3 * g, 0, 1))
# Fusione: pelle a buccia, piccoli crateri.
b = grana(45, 160); cr = dilata((caso.random((N, N)) > .99985).astype(float), 3); buchi = norma(np.fft.ifft2(np.fft.fft2(cr) * np.exp(-(F / 260) ** 2)).real, 0)
superficie("fusa", b + .35 * fini - 1.1 * buchi, 3.6, norma(b * .5 + macchie), norma(macchie + .4 * b - .8 * buchi), 1 - .7 * buchi)
# Gomma: opaca, grana fitta, segni di sfregamento.
sf = np.clip((righe(9, .02, 60) - .72) * 3, 0, 1)
superficie("gommosa", fini + .5 * b, 2.4, np.clip(.75 + .25 * macchie - .35 * sf, 0, 1), np.clip(.3 + .4 * macchie + .3 * sf, 0, 1))
# Carta del filtro: fibre in tutte le direzioni e pori.
fibre = np.maximum.reduce([righe(a, .03, 260) for a in (4, 38, 73, 112, 151)])
superficie("fibrosa", fibre + .3 * fini, 3.2, np.clip(.8 + .2 * fibre, 0, 1), norma(.5 * fibre + .5 * macchie), norma(fibre) * .4 + .6)
# Plastica stampata: puntinatura fine.
superficie("stampata", grana(200, 420), 2.0, np.clip(.45 + .4 * macchie, 0, 1), norma(macchie))
# Pelle vista da vicino: pori e solchi incrociati.
pori = grana(90, 220); solchi = np.maximum(righe(35, .05, 200), righe(-40, .05, 200))
superficie("pelle", pori - .5 * solchi, 2.6, norma(.6 * pori + .4 * macchie), norma(macchie), np.clip(.55 + .6 * pori, 0, 1))
# Sporco: R nuvole larghe, G colature, B polvere fine.
col = rumore(np.exp(-(fy / 5) ** 2) * np.exp(-(np.abs(fx) / 60) ** 2))
salva("sporco", np.dstack((nuvole(3, 1.9), norma(col * .7 + .5 * macchie), norma(fini * .5 + macchie)))); print("SUPERFICIE sporco")
