# Per ogni umore tiene la prova che somiglia di piu alla voce del personaggio, purche sia viva.
import os, json, glob, numpy as np, soundfile as sf
from umori import UMORI
from vita_f import vita
def scegli(m, PROV):
    gia = json.load(open(PROV + "/scelti.json")) if os.path.exists(PROV + "/scelti.json") else {}
    if all(f"{c}_{u}" in gia for c in UMORI for u in UMORI[c]): return gia
    def chi(p): e = m.create_voice_clone_prompt(ref_audio=p, x_vector_only_mode=True)[0].ref_spk_embedding.float().flatten().cpu().numpy(); return e / np.linalg.norm(e)
    out = dict(gia)
    for c in UMORI:
        base = f"D:/AQuarterTurn_voci/battute/provini/{c}.wav"; b = chi(base); hz0 = vita(base)[0]
        for u in UMORI[c]:
            if f"{c}_{u}" in gia: continue
            righe = []
            for p in sorted(glob.glob(f"{PROV}/{c}_{u}_[0-9].wav")):
                hz, semit, vol, _, dur = vita(p); attesa = .5 + len(UMORI[c][u][1]) * .075; uguale = float(chi(p) @ b); lungo = abs(np.log(dur / attesa))
                righe.append((3 * uguale + .012 * min(semit, 14) - .10 * max(0, lungo - .35) - .10 * max(0, np.log2(hz / hz0) - .3), os.path.basename(p), round(uguale, 3), hz, semit, vol, dur))
            righe.sort(reverse=True); out[f"{c}_{u}"] = righe[0][1]; print("SCELTA", *[f"{r[1]} ug {r[2]} {r[3]}Hz st {r[4]} {r[6]}s" for r in righe], sep=" | ", flush=True)
    json.dump(out, open(PROV + "/scelti.json", "w"), indent=0); return out
