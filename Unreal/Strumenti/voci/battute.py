# Unisce le battute del codice alla regia. Avvisa se ne manca una.
import re, glob, os
sys_dir = os.path.dirname(os.path.abspath(__file__)); N = dict(E="ELIA", B="BRUNO", S="SARA", V="VERA", R="RADIO")
def leggi(codice="D:/Giochi/fuori-giri/Unreal/Source/FuoriGiri"):
    reg = [r.rstrip("\n").split("|") for r in open(sys_dir + "/regia.txt", encoding="utf-8") if r.strip() and r[0] != "#"]; out, usate = {}, set()
    pagine = [re.findall(r'TEXT\("(ELIA|BRUNO|SARA|VERA|UOMO|RADIO)(?: \(davanti\))?: ([^"]+)"\)', open(f, encoding="utf-8").read()) for f in sorted(glob.glob(codice + "/*GameMode.cpp"))]
    if os.path.exists(sys_dir + "/aggiunte.txt"): pagine.append([r.strip().split(": ", 1) for r in open(sys_dir + "/aggiunte.txt", encoding="utf-8") if ": " in r])  # scritte ma non ancora nel codice
    for pagina in pagine:
        for c, t in pagina:
            n = "voce_" + re.sub("[^a-z]", "", (c + t).lower())[:40]
            if n in out: continue
            k = max((r for r in reg if N[r[0]] == c and t.replace("…", "...").replace("È", "È").startswith(r[1].replace("…", "..."))), key=lambda r: len(r[1]), default=None)
            if k: usate.add(tuple(k))
            out[n] = dict(chi=c, testo=t, umore=k[2] if k else None, detta=(k[3] or t) if k else t)
    return out, [r for r in reg if tuple(r) not in usate]
if __name__ == "__main__":
    b, avanzate = leggi(); print(len(b), "battute; senza regia:", [(v["chi"], v["testo"]) for v in b.values() if not v["umore"]]); print("righe non usate:", avanzate); import collections; print(collections.Counter(v["chi"] + "_" + v["umore"] for v in b.values() if v["umore"]))
