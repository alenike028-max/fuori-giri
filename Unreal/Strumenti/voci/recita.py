# Fa dire ogni battuta con lo stato d'animo giusto: piu letture insieme, poi la piu viva tra quelle giuste.
# recita.py provini uscita [quante] [nome|chi_umore ...]
import sys, os, json, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, soundfile as sf, librosa, torch
from qwen_tts import Qwen3TTSModel
from umori import UMORI
from battute import leggi
PROV, USC, quante, *solo = sys.argv[1:]; quante = int(quante); os.makedirs(USC, exist_ok=True); torch.cuda.set_per_process_memory_fraction(.6)
VECCHIE = "D:/AQuarterTurn_voci/battute"; t0 = time.time()
from scegli import scegli
m = Qwen3TTSModel.from_pretrained("D:/AQuarterTurn_voci/modelli/Base", device_map="cuda:0", dtype=torch.bfloat16, attn_implementation="sdpa"); print("caricato", round(time.time() - t0), "s", flush=True)
scelti = scegli(m, PROV)                                              # {"ELIA_tra_se": "file.wav"}
if solo == ["scegli"]: sys.exit()
def silenzio(x, f):
    vivo = np.nonzero(np.abs(x) > .012 * np.max(np.abs(x)))[0]; return x[max(0, vivo[0] - f // 25):vivo[-1] + f // 5]
def suono(x, f):
    y = librosa.resample(x, orig_sr=f, target_sr=16000); M = librosa.feature.mfcc(y=y, sr=16000, n_mfcc=20, n_fft=512, hop_length=320)[1:14]; return (M - M.mean(1, keepdims=True)) / (M.std(1, keepdims=True) + 1e-6)
def diverso(A, B):
    D, w = librosa.sequence.dtw(A, B, metric="cosine"); return float(D[-1, -1] / len(w))
def vita(x, f):
    y = librosa.resample(x, orig_sr=f, target_sr=16000); f0 = librosa.yin(y, fmin=55, fmax=500, sr=16000, frame_length=1024, hop_length=160); r = librosa.feature.rms(y=y, frame_length=1024, hop_length=160)[0]; n = min(len(f0), len(r)); f0, r = f0[:n], r[:n]; v = r > .12 * r.max()
    s = 12 * np.log2(f0[v] / np.median(f0[v])); s = s[np.abs(s) < 11]; return float(np.percentile(s, 90) - np.percentile(s, 10)) if len(s) > 8 else 0., float(np.std(20 * np.log10(r[v])))
B, _ = leggi(); gruppi = {}
for n, b in B.items():
    k = b["chi"] + "_" + str(b["umore"])
    if k not in scelti or (solo and n not in solo and k not in solo): continue
    if not solo and os.path.exists(f"{USC}/{n}.wav"): continue
    gruppi.setdefault(k, []).append((n, b))
nota = f"{USC}/scelte.json"; scelte = json.load(open(nota, encoding="utf-8")) if os.path.exists(nota) else {}
tot = sum(map(len, gruppi.values())); fatte = 0
for k, lista in gruppi.items():
    c, u = k.split("_", 1); imita = m.create_voice_clone_prompt(ref_audio=f"{PROV}/{scelti[k]}", ref_text=UMORI[c][u][1])
    lista.sort(key=lambda q: len(q[1]["detta"]))                        # lunghezze simili insieme: niente tempo perso
    for n, b in lista:
        torch.manual_seed(len(b["detta"]) * 7 + 5); t = time.time()
        o = []; pari = 2                                                 # poche alla volta: la scheda video la usa anche Unreal
        while len(o) < quante:
            ora = min(pari, quante - len(o))
            try: y, f = m.generate_voice_clone(text=[b["detta"]] * ora, language=["Italian"] * ora, voice_clone_prompt=imita * ora, max_new_tokens=int(70 + len(b["detta"]) * 2.4)); o += list(y)
            except torch.OutOfMemoryError:
                torch.cuda.empty_cache()
                if pari == 1: raise
                pari = 1
        torch.cuda.empty_cache()
        X = [silenzio(np.asarray(x, dtype=np.float64), f) for x in o]; S = [suono(x, f) for x in X]
        # Le parole giuste sono quelle su cui le letture vanno d'accordo; anche la vecchia registrazione fa da testimone.
        testi = list(S); v = f"{VECCHIE}/{n}.wav"
        if os.path.exists(v): y, g = sf.read(v); testi.append(suono(y, g))
        D = np.array([[0 if i == j else diverso(S[i], T) for j, T in enumerate(testi)] for i in range(quante)]); acc = np.array([np.median(np.delete(D[i], i)) for i in range(quante)])
        dur = np.array([len(x) / f for x in X]); med = np.median(dur); viv = np.array([vita(x, f) for x in X])
        buone = (acc <= np.median(acc) + .035) & (np.abs(np.log(dur / med)) < .30); buone = buone if buone.any() else acc == acc.min()
        voto = viv[:, 0] / 4 + viv[:, 1] / 9 - 9 * (acc - acc.min()); voto[~buone] = -99; i = int(voto.argmax())
        sf.write(f"{USC}/{n}.wav", X[i] / max(1, np.max(np.abs(X[i])) / .97), f, subtype="PCM_16"); fatte += 1
        scelte[n] = dict(chi=c, umore=u, detta=b["detta"], durata=round(dur[i], 2), semitoni=round(viv[i, 0], 1), volume=round(viv[i, 1], 1), accordo=round(float(acc[i]), 3), tutte=[round(float(a), 3) for a in acc]); json.dump(scelte, open(nota, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
        print(f"{fatte}/{tot} {k:16s}{dur[i]:5.1f}s dur{[round(d, 1) for d in dur]} semit {viv[i, 0]:.1f} acc {acc[i]:.3f}/{np.median(acc):.3f} {time.time() - t:.0f}s {b['detta']}", flush=True)
