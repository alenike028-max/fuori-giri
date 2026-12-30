"""Fa recitare le battute a Qwen3-TTS (Apache 2.0), sul PC. Un personaggio, una voce sempre uguale.

Si lancia con il Python della cartella delle voci, non con quello di Blender:
  D:/AQuarterTurn_voci/amb/Scripts/python.exe genera_voci.py elenco.json cartella [nome ...]
Prima inventa la voce di ogni personaggio (una volta sola: resta in cartella/provini), poi le fa dire le battute.
Senza nomi rifa solo i file che mancano. Il trattamento, vicino o ovattato, lo da crea_voci.py.
"""
import gc, json, os, sys
import numpy as np, soundfile as sf, torch
from qwen_tts import Qwen3TTSModel

MODELLI = os.environ.get("VOCI_MODELLI", "D:/AQuarterTurn_voci/modelli")
# Il provino ha gia il tono del gioco: chi viene imitato presta anche il modo di parlare.
VOCI = {
    "ELIA": ("Italian man, about 40, native Italian speaker, warm baritone with a slightly hoarse, tired edge. A night-shift mechanic talking quietly to himself, close to the microphone, natural and understated film acting, small breaths, never an announcer.",
             "Va bene, vediamo. È tardi, e questa macchina non mi convince. C'è qualcosa che non torna, lo sento."),
    "BRUNO": ("Italian man, about 60, native Italian speaker, very deep, rough and gravelly bass voice, heavy smoker, impatient garage owner. Speaks loudly and bluntly with a big chest resonance, gruff, natural, film acting.",
              "Allora, si muove questa macchina o no? Dai, fammi vedere. Sono trent'anni che faccio questo lavoro, io."),
    "SARA": ("Italian woman, about 25, native Italian speaker, clear and lively mezzo voice, curious and a little worried apprentice, natural spontaneous delivery, film acting.",
             "Aspetta un attimo. Secondo me c'è qualcosa che non va, qui. L'hai sentito anche tu, vero?"),
    "VERA": ("Italian woman, about 45, native Italian speaker, low, soft and velvety voice, calm and melancholic, almost whispering, slow, intimate, as if remembering, film acting.",
             "Quella sera pioveva. Mi ricordo la radio, e la strada che non finiva mai. Dovevo solo tornare a casa."),
    "UOMO": ("Italian man, about 45, native Italian speaker, light tenor voice, annoyed husband driving a car, natural.",
             "L'hanno appena sistemata, ti ho detto. Smettila di preoccuparti, che siamo in ritardo."),
    "RADIO": ("Italian male radio newsreader, about 50, native Italian speaker, neutral, precise, measured late night news bulletin.",
              "Buonasera, queste le notizie della notte. Piove su tutta la regione, traffico rallentato sulla statale."),
}

elenco, uscita, *solo = sys.argv[1:]
battute = json.load(open(elenco, encoding="utf-8"))
provini = os.path.join(uscita, "provini"); os.makedirs(provini, exist_ok=True)
servono = sorted({b["chi"] for b in battute})
opzioni = dict(device_map="cuda:0", dtype=torch.bfloat16, attn_implementation="sdpa")


def silenzio(x, f):
    """Toglie il vuoto prima e dopo, lasciando il respiro."""
    vivo = np.nonzero(np.abs(x) > .012 * np.max(np.abs(x)))[0]
    return x[max(0, vivo[0] - f // 25):vivo[-1] + f // 6]


mancano = [c for c in servono if not os.path.exists(os.path.join(provini, c + ".wav"))]
if mancano:
    m = Qwen3TTSModel.from_pretrained(os.path.join(MODELLI, "VoiceDesign"), **opzioni)
    for c in mancano:
        torch.manual_seed(7)
        onde, f = m.generate_voice_design(text=VOCI[c][1], language="Italian", instruct=VOCI[c][0])
        sf.write(os.path.join(provini, c + ".wav"), silenzio(np.asarray(onde[0]), f), f); print("PROVINO", c, round(len(onde[0]) / f, 1), "s", flush=True)
    del m; gc.collect(); torch.cuda.empty_cache()

m = Qwen3TTSModel.from_pretrained(os.path.join(MODELLI, "Base"), **opzioni)
for c in servono:
    fare = [b for b in battute if b["chi"] == c and (b["nome"] in solo if solo else not os.path.exists(os.path.join(uscita, b["nome"] + ".wav")))]
    if not fare: continue
    imita = m.create_voice_clone_prompt(ref_audio=os.path.join(provini, c + ".wav"), ref_text=VOCI[c][1])
    for b in fare:
        # Tre letture, si tiene quella di durata piu normale: le parole saltate accorciano, le ripetizioni allungano.
        attesa = .35 + len(b["testo"]) * .068 + .35 * b["testo"].count("...") + .35 * b["testo"].count("…")
        prove = []
        for k in range(3):
            torch.manual_seed(100 * k + 11)
            onde, f = m.generate_voice_clone(text=b["testo"], language="Italian", voice_clone_prompt=imita, max_new_tokens=600)
            x = silenzio(np.asarray(onde[0], dtype=np.float64), f); prove.append((abs(np.log(len(x) / f / attesa)), k, x))
        scarto, k, x = min(prove, key=lambda p: p[:2])
        sf.write(os.path.join(uscita, b["nome"] + ".wav"), x, f, subtype="PCM_16")
        print(f"LETTA {c:6s}{len(x) / f:5.1f} s (attesi {attesa:4.1f}) {'?' if scarto > .5 else ' '} {b['testo']}", flush=True)
