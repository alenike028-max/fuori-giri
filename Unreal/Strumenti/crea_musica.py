"""La musica della radio: tre brani di Kevin MacLeod (CC BY 4.0) tagliati sul colpo, che si ripetono senza giuntura.

D:/AQuarterTurn_voci/amb/Scripts/python.exe crea_musica.py originali cartella_uscita nome_uscita
Ogni file comincia esattamente su una battuta. Il primo e anche la canzone di Vera, intera e in stereo.
"""
import json, os, sys, numpy as np, librosa, soundfile as sf
#           brano              colpo (s) primo colpo  colpi del giro
BRANI = {"stazione_0": ("In Your Arms", 60 / 98.025, .411, 96), "stazione_1": ("Backbay Lounge", .5, .026, 128), "stazione_2": ("Cool Vibes", 60 / 83.004, .715, 80)}
da, a, quale = sys.argv[1:]
if quale == "canzone_vera":
    x, f = sf.read(f"{da}/In Your Arms.mp3"); n = int((.411 + 128 * 60 / 98.025) * f); x = x[:n]; k = 4 * f; x[-k:] *= np.cos(np.linspace(0, np.pi / 2, k))[:, None] ** 2
    x = x / np.max(np.abs(x)) * .85; sf.write(f"{a}/canzone_vera.wav", x, f, subtype="PCM_16"); print("canzone_vera", round(len(x) / f, 1), "s stereo"); sys.exit()
nome, p, primo, N = BRANI[quale]; x, f = sf.read(f"{da}/{nome}.mp3"); m = x.mean(1); sr = 11025; y = librosa.resample(m, orig_sr=f, target_sr=sr); h = 256
imp = np.vstack([librosa.util.normalize(librosa.feature.chroma_stft(y=y, sr=sr, hop_length=h), axis=0), librosa.util.normalize(librosa.feature.mfcc(y=y, sr=sr, hop_length=h, n_mfcc=13)[1:], axis=0)])
def pezzo(b, q=8): i = int((primo + b * p) * sr / h); return imp[:, i:i + int(q * p * sr / h)]
def simile(A, B): n = min(A.shape[1], B.shape[1]); return float((A[:, :n] * B[:, :n]).sum() / np.sqrt((A[:, :n] ** 2).sum() * (B[:, :n] ** 2).sum()))
fine = int((len(y) / sr - primo) / p) - 24; prove = [(simile(pezzo(b), pezzo(b + N)), b) for b in range(8, fine - N, 4)]; voto, b = max(prove)
i, n, k = round((primo + b * p) * f), round(N * p * f), int(.045 * f); g = m[i:i + n].copy(); r = np.linspace(0, np.pi / 2, k)
g[-k:] = g[-k:] * np.cos(r) + m[i - k:i] * np.sin(r)                      # la coda diventa quello che precede l'inizio: ripartendo non si sente
X = np.fft.rfft(g); q = np.maximum(np.fft.rfftfreq(n, 1 / f), 1); g = np.fft.irfft(X / np.sqrt(1 + (95 / q) ** 4) / np.sqrt(1 + (q / 7800) ** 4), n)   # l'altoparlante di un'auto, ma buono; circolare, quindi niente giuntura
g = np.tanh(1.5 * g / np.max(np.abs(g))); g *= .105 / np.sqrt(np.mean(g ** 2)); g = g if np.max(np.abs(g)) < .95 else g / np.max(np.abs(g)) * .95
sf.write(f"{a}/{quale}.wav", g, f, subtype="PCM_16"); salto = abs(g[0] - g[-1]) / np.std(np.diff(g))
print(json.dumps(dict(file=quale, brano=nome, colpo=round(p, 5), colpi=N, durata=round(n / f, 4), parte_dal_colpo=b, somiglianza=round(voto, 3), media_altri=round(float(np.mean([v for v, _ in prove])), 3), salto_giuntura=round(float(salto), 2), picco=round(float(np.max(np.abs(g))), 2))))
