# Fa molte prove per ogni umore, poi tiene quella che somiglia di piu alla voce del personaggio.
import sys, os, gc, time, json; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, soundfile as sf, torch
from qwen_tts import Qwen3TTSModel
from umori import *
OUT, quante, *solo = sys.argv[1:]; quante = int(quante); os.makedirs(OUT, exist_ok=True); torch.cuda.set_per_process_memory_fraction(.55); op = dict(device_map="cuda:0", dtype=torch.bfloat16, attn_implementation="sdpa"); t0 = time.time()
fare = [(c, u) for c in UMORI for u in UMORI[c] if not solo or f"{c}_{u}" in solo]
m = Qwen3TTSModel.from_pretrained("D:/AQuarterTurn_voci/modelli/VoiceDesign", **op); print("caricato", round(time.time() - t0), "s", flush=True)
for c, u in fare:
    if os.path.exists(f"{OUT}/{c}_{u}_{quante-1}.wav"): continue
    r, f_ = UMORI[c][u]; torch.manual_seed(7); t = time.time(); o, f = m.generate_voice_design(text=[f_] * quante, language=["Italian"] * quante, instruct=[CHI[c] + " " + r + FINE] * quante, max_new_tokens=400)
    for k, x in enumerate(o): sf.write(f"{OUT}/{c}_{u}_{k}.wav", np.asarray(x), f)
    print("PROVE", c, u, [round(len(x) / f, 1) for x in o], round(time.time() - t), "s", flush=True)
del m; gc.collect(); torch.cuda.empty_cache()
