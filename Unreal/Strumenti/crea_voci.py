"""Le voci: battute prese dal codice, recitate con gli strumenti della cartella voci e poi trattate secondo chi parla e da dove.

1) blender -b --factory-startup -P crea_voci.py -- elenco elenco.json
2) la recitazione: vedi voci/LEGGIMI.md
3) blender -b --factory-startup -P crea_voci.py -- filtra cartella modelli/suoni
Il nome del file e il testo ridotto a sole lettere, come in USuoni::Parla.
Quattro modi: Elia si sente da dentro, vicino e caldo; chi e fuori arriva attraverso il metallo, ovattato;
chi ha il viso a un passo, segnato "BRUNO (davanti):" nel codice, e pieno, chiaro e molto piu grande di Elia;
all'alba, quando Elia e di nuovo grande, chi gli parla ha una voce normale.
"""
import glob, json, os, re, sys, wave
import numpy as np

QUI = os.path.dirname(os.path.abspath(__file__)); CODICE = os.environ.get("VOCI_CODICE") or os.path.join(QUI, "..", "Source", "FuoriGiri")
fase, a, *b = sys.argv[sys.argv.index("--") + 1:]
battute = {}
for file in sorted(glob.glob(os.path.join(CODICE, "*GameMode.cpp"))):
    luogo = os.path.basename(file)[:-len("GameMode.cpp")]
    # Tutte, anche quelle in un elenco o passate ad altre funzioni: basta che inizino con il nome di chi parla.
    for chi, dove, testo in re.findall(r'TEXT\("(ELIA|BRUNO|SARA|VERA|UOMO|RADIO)( \(davanti\))?: ([^"]+)"\)', open(file, encoding="utf-8").read()):
        battute.setdefault("voce_" + re.sub("[^a-z]", "", (chi + testo).lower())[:40], (chi, testo, luogo, "davanti" if dove else "dentro" if chi == "ELIA" else "ricordo" if chi in ("VERA", "UOMO") else "radio" if chi == "RADIO" else "fuori"))
if fase == "elenco":
    json.dump([dict(nome=n, chi=c, testo=t) for n, (c, t, *_) in battute.items()], open(a, "w", encoding="utf-8"), ensure_ascii=False); print("VOCI", len(battute)); sys.exit()

F = 48000; caso = np.random.default_rng(3)
def spettro(x, forma): n = len(x); return np.fft.irfft(np.fft.rfft(x) * forma(np.maximum(np.fft.rfftfreq(n, 1 / F), 1)), n)
def passa(basso, alto, p=2): return lambda f: 1 / np.sqrt(1 + (basso / f) ** (2 * p)) / np.sqrt(1 + (f / alto) ** (2 * p))
def gobba(centro, largo, q): return lambda f: 1 + q * np.exp(-(np.log2(f / centro) / largo) ** 2)
def stanza(x, durata, quanto, scuro, primi):
    """Coda morbida piu qualche rimbalzo vicino: dice quanto e grande il posto."""
    n = int(durata * F); t = np.arange(n) / F; coda = spettro(caso.standard_normal(n), passa(140, scuro)) * np.exp(-t * 6.9 / durata) * np.minimum(1, t / .012); coda /= np.sqrt(np.sum(coda ** 2)); coda *= quanto
    for r, g in primi: coda[int(r * F)] += g
    m = 1 << int(np.ceil(np.log2(len(x) + n))); y = np.fft.irfft(np.fft.rfft(x, m) * np.fft.rfft(coda, m), m)[:len(x) + n]; y[:len(x)] += x; return y
# Quanto e grande il posto in cui Elia si trova: (durata, quanta coda, quanto scura, primi rimbalzi).
POSTI = {"Officina": (.5, .05, 4200, ((.013, .05), (.027, .03))), "Aspirazione": (1.2, .10, 3000, ((.007, .10), (.015, .07))), "Cilindro": (1.7, .13, 2700, ((.009, .10), (.019, .07), (.034, .05)))}
POSTI["Blocchetto"] = (.9, .11, 4000, ((.005, .12), (.011, .08), (.019, .05)))  # una galleria di ottone: stretta, liscia, squillante
POSTI["Finale"] = (.35, .02, 5200, ((.012, .03),))  # all'aperto non rimbalza niente
COMUNE = (1.3, .10, 2800, ((.010, .08), (.022, .06)))
def pari(x):
    """Avvicina appena il piano al forte: il sussurro si sente, ma resta un sussurro. Di piu, e la voce diventa piatta."""
    n = 9600; liv = np.sqrt(np.convolve(x * x, np.hanning(n) / np.sum(np.hanning(n)), "same")) + 1e-4; return x * (np.max(liv) / np.maximum(liv, .08 * np.max(liv))) ** .16
def tratta(x, luogo, modo):
    # Mai rallentare la voce per farla sembrare grande: diventa un disco. La grandezza la danno il petto e la stanza.
    posto = POSTI.get(luogo, COMUNE)
    if modo == "dentro":   # un palmo dal microfono: corpo, aria e respiri, quasi niente stanza
        x = spettro(spettro(x, passa(65, 14500)), gobba(170, .8, .22)); return stanza(x, posto[0], posto[1] * .7, *posto[2:]), .125
    if modo == "davanti":  # il viso riempie la vista: petto, respiro e la voce che riempie tutto attorno
        x = spettro(spettro(spettro(x, passa(42, 12500)), gobba(105, .8, .75)), gobba(2900, .8, .15)); return stanza(x, 1.1, .16, 2600, ((.011, .13), (.026, .10), (.047, .06))), .17
    if modo == "fuori":    # oltre la lamiera: le parole si capiscono, gli acuti no, e il metallo ronza un poco
        y = spettro(spettro(x, passa(65, 1150, 1.6)), gobba(210, .6, .8)); return stanza(y, 1.4, .26, 900, ((.021, .15), (.038, .10))), .13
    if modo == "aperto":   # una persona a due passi, all'aria: naturale, senza petto e senza stanza
        x = spettro(x, passa(80, 13000)); return stanza(x, *POSTI["Finale"]), .12
    if modo == "radio":    # un altoparlante piccolo e una stazione lontana
        x = spettro(x, passa(380, 3600, 3)); x = np.tanh(1.8 * x / np.max(np.abs(x))); fruscio = spettro(caso.standard_normal(len(x)), passa(700, 3000)); return x + .035 * fruscio * np.max(np.abs(x)) / np.std(fruscio) * .3, .11
    x = spettro(x, passa(85, 9500)); return stanza(x, 2.3, .24, 3600, ((.045, .07),)), .115  # ricordo: vicina, ma in una stanza che non c'e piu
# All'alba Elia e di nuovo grande: chi gli parla e una persona, non un gigante.
ALBA = ("Buongiorno. Fa ancora", "L'ha detto adesso", "Elia! Dov'eri", "Elia?")
for n, (chi, testo, luogo, modo) in battute.items():
    if luogo == "Finale" and testo.startswith(ALBA): modo = "aperto"
    sorgente = os.path.join(a, n + ".wav")
    if not os.path.exists(sorgente): print("MANCA", n); continue
    with wave.open(sorgente) as w: x = np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(float) / 32768; f = w.getframerate()
    if f != F: m = len(x); X = np.fft.rfft(x); k = int(m * F / f); x = np.fft.irfft(X, k) * k / m  # senza perdere gli acuti
    x = spettro(x, passa(50, 20000)); x = pari(x / np.max(np.abs(x))); x = np.concatenate([np.zeros(400), x, np.zeros(1200)])
    x, livello = tratta(x, luogo, modo)
    x = x / np.sqrt(np.mean(x[np.abs(x) > .05 * np.max(np.abs(x))] ** 2)) * livello; x = np.tanh(x * 1.1) / 1.1; k = min(6000, len(x) // 4); x[-k:] *= np.linspace(1, 0, k)
    with wave.open(os.path.join(b[0], n + ".wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(F); w.writeframes((x * 32767).astype("<i2").tobytes())
    print(f"VOCE {modo:8s}{len(x) / F:5.1f} s  {chi}: {testo}")
