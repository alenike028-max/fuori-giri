"""L'icona di A Quarter Turn, disegnata da zero: un quarto di giro di tacche, dal nero al rosso, attorno a un bullone.

python crea_icona.py cartella_uscita [anteprima.png]     (serve Pillow)
"""
import math, os, sys
from PIL import Image, ImageDraw

L = 2048                       # si disegna grande e si rimpicciolisce
CARTA, NERO, ROSSO = (245, 243, 239, 255), (20, 18, 17, 255), (226, 24, 18, 255)
CX, CY = 545, 1530             # il bullone, in basso a sinistra: il giro sta tutto nel riquadro
FUORI = 1235

def punto(r, gradi): a = math.radians(gradi); return CX + r * math.cos(a), CY - r * math.sin(a)
def spicchio(d, da, a, dentro_da, dentro_a, colore):
    """Una tacca: il bordo esterno e sul cerchio, quello interno scende man mano che si va verso il rosso."""
    n = 24; g = [da + (a - da) * k / n for k in range(n + 1)]
    d.polygon([punto(FUORI, x) for x in g] + [punto(dentro_da + (dentro_a - dentro_da) * (1 - k / n), g[n - k]) for k in range(n + 1)], fill=colore)
def disegna(tacche):
    i = Image.new("RGBA", (L, L), (0, 0, 0, 0)); d = ImageDraw.Draw(i)
    d.rounded_rectangle((16, 16, L - 17, L - 17), 380, fill=CARTA)
    spazio = 3.2 if tacche > 5 else 5.0; largo = (90 - spazio * (tacche - 1)) / tacche
    spesso = lambda t: FUORI - (120 + 390 * t ** 1.2)
    for k in range(tacche):      # da ore dodici a ore tre
        da = 90 - k * (largo + spazio); t0, t1 = k / tacche, (k + 1) / tacche
        spicchio(d, da, da - largo, spesso(t0), spesso(t1), ROSSO if k >= tacche * .5 else NERO)
    # La lancetta: nasce dal bullone e punta dentro il rosso.
    g = 21; ux, uy = math.cos(math.radians(g)), -math.sin(math.radians(g)); nx, ny = -uy, ux
    p = lambda r, s: (CX + ux * r + nx * s, CY + uy * r + ny * s)
    d.polygon([p(0, -120), p(800, -20), p(800, 20), p(0, 120)], fill=NERO)
    # Il bullone, con il segno di riferimento che si fa quando e stretto.
    esagono = lambda r: [(CX + r * math.cos(math.radians(g + 60 * k)), CY - r * math.sin(math.radians(g + 60 * k))) for k in range(6)]
    d.polygon(esagono(372), fill=CARTA); d.polygon(esagono(326), fill=NERO); d.ellipse((CX - 188, CY - 188, CX + 188, CY + 188), fill=CARTA); d.ellipse((CX - 146, CY - 146, CX + 146, CY + 146), fill=NERO)
    d.line([p(0, 0), p(276, 0)], fill=ROSSO, width=70)
    return i
grande, piccola = disegna(8), disegna(4)   # sotto i 40 punti: meno tacche, piu leggibili
misure = [16, 20, 24, 32, 40, 48, 64, 128, 256]; immagini = [(piccola if m < 40 else grande).resize((m, m), Image.LANCZOS) for m in misure]
u = sys.argv[1]; immagini[-1].save(os.path.join(u, "Application.ico"), sizes=[(m, m) for m in misure], append_images=immagini[:-1]); grande.resize((512, 512), Image.LANCZOS).save(os.path.join(u, "Application.png"))
if len(sys.argv) > 2:
    v = Image.new("RGB", (900, 300), (34, 34, 38)); x = 12
    for m in (256, 128, 64, 48, 32, 24, 16): r = immagini[misure.index(m)]; v.paste(r, (x, 20), r); x += m + 14
    r = immagini[-1]; v.paste((225, 228, 232), (640, 0, 900, 300)); v.paste(r, (642, 20), r); v.save(sys.argv[2])
