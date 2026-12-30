"""Superfici fotografate (ambientcg.com, licenza CC0) nel formato dei nostri materiali.

blender -b --factory-startup -P prepara_superfici.py -- cartella_scaricata cartella_uscita
Per ogni superficie: _rilievo (normale), _maschere (R cavita, G ruvidita, B tono o vernice saltata) e _colore,
diviso per la sua media: la tinta la decide il materiale, la fotografia porta venature, graffi e macchie vere.
"""
import os, sys
import bpy, numpy as np

DA, A = (os.path.abspath(p) for p in sys.argv[sys.argv.index("--") + 1:][:2])
QUALI = {"foto_legno": "Wood049", "foto_spazzolato": "Metal009", "foto_graffiato": "Metal038", "foto_acciaio": "Metal050C", "foto_ghisa": "Metal052C", "foto_ottone": "Metal008",
         "foto_vernice": "PaintedMetal004", "foto_polvere": "Metal027", "foto_plastica": "Plastic018B", "foto_gomma": "Rubber004", "foto_pelle": "Leather026", "foto_stoffa": "Fabric081A", "foto_foglio": "Paper001"}

def leggi(sigla, tipo):
    p = os.path.join(DA, sigla, "f", f"{sigla}_2K-JPG_{tipo}.jpg")
    if not os.path.exists(p): return None
    im = bpy.data.images.load(p); im.colorspace_settings.name = "Non-Color"
    if im.size[1] != im.size[0]: im.scale(2048, 1024)  # il foglio e largo: a Unreal servono potenze di due
    w, h = im.size
    q = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(q); bpy.data.images.remove(im); return q.reshape(h, w, 4)[..., :3]

def salva(nome, rgb):
    h, w = rgb.shape[:2]; im = bpy.data.images.new(nome, w, h, alpha=False); im.colorspace_settings.name = "Non-Color"
    q = np.ones((h, w, 4), np.float32); q[..., :3] = np.clip(rgb, 0, 1); im.pixels.foreach_set(q.ravel()); im.file_format = "JPEG"; im.filepath_raw = os.path.join(A, nome + ".jpg"); im.save(quality=91); bpy.data.images.remove(im)

def norma(a): lo, hi = np.percentile(a, (1, 99)); return np.clip((a - lo) / max(hi - lo, 1e-4), 0, 1)

for nome, sigla in QUALI.items():
    c, n, r, d, m = (leggi(sigla, t) for t in ("Color", "NormalDX", "Roughness", "Displacement", "Metalness"))
    lin = np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    saltata = 1 - m[..., 0] if nome == "foto_vernice" and m is not None and m.mean() > .5 else m[..., 0] if nome == "foto_vernice" else None
    media = lin.reshape(-1, 3).mean(0) if saltata is None else np.median(lin.reshape(-1, 3), 0)
    k = np.clip(lin / np.maximum(media, .003) * .4, 0, 1)
    if saltata is not None: k = np.where(saltata[..., None] > .4, .4 * lin / lin[saltata > .4].mean(), np.clip(lin[..., :1] / media[0] * .4, 0, 1))
    salva(nome + "_colore", np.where(k <= .0031308, k * 12.92, 1.055 * k ** (1 / 2.4) - .055)); salva(nome + "_rilievo", n)
    salva(nome + "_maschere", np.dstack((.55 + .45 * norma(d[..., 0]), norma(r[..., 0]), saltata if saltata is not None else norma(lin.mean(2)))))
    print("FOTO", nome, sigla, c.shape, "ruvido", [round(float(x), 2) for x in np.percentile(r[..., 0], (1, 50, 99))], "saltata", None if saltata is None else round(float(saltata.mean()), 3))
