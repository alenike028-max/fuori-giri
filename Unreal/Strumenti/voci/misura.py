# Somiglianza con il provino del personaggio e quanto si muove la voce (semitoni e volume).
import sys, os, glob, json, numpy as np, soundfile as sf, librosa, torch
from qwen_tts import Qwen3TTSModel
torch.cuda.set_per_process_memory_fraction(.55); m = Qwen3TTSModel.from_pretrained("D:/AQuarterTurn_voci/modelli/Base", device_map="cuda:0", dtype=torch.bfloat16, attn_implementation="sdpa")
def chi(p): return m.create_voice_clone_prompt(ref_audio=p, x_vector_only_mode=True)[0].ref_spk_embedding.float().flatten().cpu().numpy()
def vita(p):
    y, sr = librosa.load(p, sr=16000); y = np.concatenate([y, np.zeros(1600)]); f0 = librosa.yin(y, fmin=55, fmax=500, sr=sr, frame_length=1024, hop_length=160); r = librosa.feature.rms(y=y, frame_length=1024, hop_length=160)[0]; n = min(len(f0), len(r)); f0, r = f0[:n], r[:n]; v = r > .12 * r.max()
    s = 12 * np.log2(f0[v] / np.median(f0[v])); s = s[np.abs(s) < 11]; return dict(hz=round(float(np.median(f0[v]))), semitoni=round(float(np.percentile(s, 90) - np.percentile(s, 10)), 1), volume=round(float(np.std(20 * np.log10(r[v]))), 1), pause=round(float(1 - v.mean()), 2), s=round(len(y) / sr, 1))
out = {}
for c in ("ELIA", "BRUNO", "SARA", "VERA"):
    b = chi(f"D:/AQuarterTurn_voci/battute/provini/{c}.wav")
    for p in [f"D:/AQuarterTurn_voci/battute/provini/{c}.wav"] + sorted(q for a in sys.argv[1:] for q in glob.glob(f"{a}/{c}_*.wav")):
        e = chi(p); d = dict(uguale=round(float(e @ b / np.linalg.norm(e) / np.linalg.norm(b)), 3), **vita(p)); out[p] = d; print("MISURA", os.path.basename(p), d, flush=True)
json.dump(out, open(sys.argv[1] + "/misure.json", "w"))
