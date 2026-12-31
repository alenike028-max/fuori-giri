"""Crea da zero i suoni del cilindro: nessuna registrazione, nessuna licenza di terzi.

blender -b --factory-startup -P crea_suoni.py -- cartella_uscita
Serve solo numpy, gia incluso in Blender. I nomi che iniziano con ciclo_ si ripetono senza stacchi.
"""
import os, sys, wave
import numpy as np

USCITA = os.path.abspath(sys.argv[sys.argv.index("--") + 1]); os.makedirs(USCITA, exist_ok=True)
F = 48000
caso = np.random.default_rng(7)

def tempo(s): return np.arange(int(s * F)) / F
def rumore(s, forma):
    """Rumore con lo spettro voluto; nasce gia periodico, quindi il ciclo non ha stacchi."""
    n = int(s * F); f = np.fft.rfftfreq(n, 1 / F)
    x = np.fft.irfft(forma(np.maximum(f, 1)) * np.exp(2j * np.pi * caso.random(len(f))), n)
    return x / np.sqrt(np.mean(x ** 2))
def banda(centro, largo):
    """Campana attorno a una frequenza, larghezza in ottave."""
    return lambda f: np.exp(-(np.log2(f / centro) / largo) ** 2)
def modi(s, voci):
    """Risonanze del metallo: (frequenza, durata, forza)."""
    t = tempo(s); x = np.zeros(len(t))
    for f, d, a in voci: x += a * np.sin(2 * np.pi * f * t + caso.random() * .6) * np.exp(-t / d)
    return x
def urto(s, attacco, coda): t = tempo(s); return np.minimum(t / attacco, 1) * np.exp(-t / coda)
def allunga(x, s): return np.pad(x, (0, max(0, int(s * F) - len(x))))[:int(s * F)]
def stanza(x, durata, quanto, scuro=2500):
    """Riverbero di una camera di metallo."""
    t = tempo(durata * 2); coda = rumore(durata * 2, lambda f: 1 / (1 + (f / scuro) ** 2) * (f > 80)) * np.exp(-t / (durata / 3)); coda /= np.sqrt(np.sum(coda ** 2))
    n = len(x) + len(coda); m = 1 << int(np.ceil(np.log2(n)))
    y = np.fft.irfft(np.fft.rfft(x, m) * np.fft.rfft(coda, m), m)[:n]
    return np.pad(x, (0, len(coda))) + quanto * y
def salva(nome, x, picco):
    x = x - np.mean(x)
    if not nome.startswith("ciclo_"):
        fine = np.nonzero(np.abs(x) > np.max(np.abs(x)) * .002)[0][-1] + 1; x = x[:fine].copy()
        k = min(len(x), int(.03 * F)); x[-k:] *= np.linspace(1, 0, k); k = 48; x[:k] *= np.linspace(0, 1, k)
    x = np.tanh(x / np.max(np.abs(x)) * 1.2); x = x / np.max(np.abs(x)) * picco
    with wave.open(os.path.join(USCITA, nome + ".wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(F); w.writeframes((x * 32767).astype("<i2").tobytes())
    salto = abs(x[0] - x[-1]) if nome.startswith("ciclo_") else 0
    print(f"SUONO {nome:20s} {len(x) / F:5.2f} s  picco {np.max(np.abs(x)):.2f}  medio {np.sqrt(np.mean(x ** 2)):.3f}  giunta {salto:.3f}")

# Cicli -----------------------------------------------------------------
S = 6; t = tempo(S); giro = lambda hz: 2 * np.pi * round(hz * S) / S * t   # numero intero di giri: nessuno stacco
# Fondo: il motore spento che respira.
x = 1.0 * rumore(S, banda(70, .7)) + .25 * rumore(S, banda(420, .5)) * (1 + .5 * np.sin(giro(1 / 3)))
for f, a in ((97, .5), (146.5, .3), (233, .12)): x += a * np.sin(giro(f)) * (1 + .6 * np.sin(giro(1 / 6 * (1 + int(f) % 3))))
salva("ciclo_fondo", x, .5)
# Motore: scoppi lontani, sentiti da dentro il metallo.
scoppi = np.zeros(len(t)); passo = 14
for i in range(S * passo):
    k = int(i * F / passo + caso.integers(-90, 90)) % len(t); e = modi(.16, ((52, .05, 1), (88, .035, .7), (173, .02, .35))) * (1 + .25 * caso.standard_normal())
    if i % 4 == 0: e *= 1.35
    scoppi[(k + np.arange(len(e))) % len(t)] += e
x = scoppi + .10 * rumore(S, banda(160, .8)) + .05 * rumore(S, banda(900, .7)) * (1 + .7 * np.sin(giro(7)))
salva("ciclo_motore", x, .8)
# Aria spinta dal pistone: il volume lo comanda la sua velocita.
x = rumore(S, lambda f: banda(260, .9)(f) + .35 * banda(1100, .8)(f)) * (1 + .15 * np.sin(giro(2))) + .22 * np.sin(giro(118)) * (1 + .4 * np.sin(giro(5)))
salva("ciclo_aria", x, .7)
# Vapore che fischia dalla perdita.
S = 4; t = tempo(S)
x = rumore(S, lambda f: banda(5200, .8)(f) + .4 * banda(2300, .35)(f)) * (1 + .22 * rumore(S, lambda f: (f < 9) * 1.0))
salva("ciclo_vapore", x, .5)

# Motore ----------------------------------------------------------------
s = 1.9; t = tempo(s); hz = 95 + 45 * np.minimum(t / .5, 1) + 6 * np.sin(2 * np.pi * 6.5 * t); fase = 2 * np.pi * np.cumsum(hz) / F
x = sum(np.sin(k * fase) / k for k in range(1, 9)) * (.65 + .35 * np.abs(np.sin(np.pi * 6.5 * t)))
x = x * np.minimum(t / .04, 1) * np.clip((s - t) / .35, 0, 1) + .5 * allunga(modi(.4, ((190, .05, 1), (610, .03, .7), (1430, .015, .5))), s)
salva("avviamento", stanza(x, .9, .5, 1500), .75)
x = modi(1.6, ((41, .45, 1.2), (63, .3, .8), (127, .16, .5), (311, .10, .25), (742, .06, .12))) + .5 * rumore(1.6, banda(130, .9)) * urto(1.6, .004, .10)
salva("colpo_pistone", stanza(x, 1.8, .6, 900), .9)
x = modi(1, ((55, .25, 1), (92, .12, .8))) + .8 * rumore(1, banda(500, 1.2)) * urto(1, .002, .06) + .4 * modi(1, ((417, .2, .5), (993, .12, .4), (1712, .07, .3)))
salva("schiacciato", stanza(x, 1.2, .5, 1500), .9)

# Elia ------------------------------------------------------------------
for i in range(1, 5):
    a = 1 + .06 * caso.standard_normal()
    x = modi(.35, ((118 * a, .03, .9), (342 * a, .035, .35), (871 * a, .03, .16), (1630 * a, .02, .08))) + .35 * rumore(.35, banda(1500, 1)) * urto(.35, .002, .018)
    salva(f"passo_{i}", stanza(x, .5, .25, 2500), .55)
s = .32; t = tempo(s); salva("salto", rumore(s, banda(750, .8)) * np.sin(np.pi * t / s) ** 2 * (1 - .4 * t / s), .35)
x = modi(.5, ((74, .07, 1), (131, .05, .7), (402, .05, .25), (960, .03, .1))) + .4 * rumore(.5, banda(900, 1)) * urto(.5, .002, .035); salva("atterra", stanza(x, .7, .3, 2000), .7)
s = .42; t = tempo(s); w = np.clip(t / s, 0, 1); x = (rumore(s, banda(600, .7)) * (1 - w) + rumore(s, banda(1900, .7)) * w) * np.sin(np.pi * w ** .6) ** 2; salva("scatto", x, .5)

# Riparazione -----------------------------------------------------------
for i in range(1, 4):
    a = 1 + .05 * caso.standard_normal(); x = np.zeros(int(.75 * F))
    # Due tocchi di metallo e lo sforzo del dado che gira.
    for q, forza in ((0, 1), (.46, .6)):
        e = modi(.28, ((1240 * a, .05, .6), (2310 * a, .035, .5), (3875 * a, .02, .3), (560 * a, .03, .5))) * forza; k = int(q * F); x[k:k + len(e)] += e[:len(x) - k]
    t = tempo(.75); stride = np.zeros(len(t))
    for k in np.arange(.06, .44, .034): j = int(k * F); e = modi(.03, ((830 * a, .006, 1), (1910 * a, .004, .6))); stride[j:j + len(e)] += e * (.5 + caso.random())
    salva(f"chiave_{i}", stanza(x + .35 * stride, .6, .3, 4000), .6)
s = .7; x = np.zeros(int(s * F))
for k in caso.random(38) ** 1.6 * (s - .02): j = int(k * F); n = int(.004 * F); x[j:j + n] += caso.standard_normal(n) * np.exp(-np.arange(n) / 45) * caso.random()
salva("scintille", x + .03 * rumore(s, banda(6500, .6)) * urto(s, .005, .2), .4)
# Fatto: due rintocchi caldi, una quinta.
x = np.zeros(int(1.8 * F))
for q, f0 in ((0, 392.0), (.13, 587.3)):
    e = modi(1.5, ((f0, .5, 1), (f0 * 2.0, .3, .35), (f0 * 2.76, .16, .2), (f0 * 5.4, .06, .08))); k = int(q * F); x[k:k + len(e)] += e
salva("riparato", stanza(x, 1.2, .3, 3500), .6)

# Il Battito: un colpo asciutto sul metallo, con dentro qualcosa di grave.
x = modi(1.4, ((87, .22, 1), (174, .16, .55), (331, .2, .45), (787, .14, .28), (1263, .09, .16), (2090, .05, .1))) + .25 * rumore(1.4, banda(700, .8)) * urto(1.4, .001, .012)
salva("toc", stanza(x, 2.4, .7, 1400), .9)

# Officina: cartoncino, gancio del cofano, molle a gas, pulsante. --------
caso = np.random.default_rng(21)
t = tempo(.75); x = np.zeros(len(t))
for i in range(60):  # tanti piccoli schiocchi della carta che si flette
    k = int(caso.beta(1.6, 2.4) * .6 * F); e = caso.standard_normal(int(.012 * F)) * urto(.012, .0004, caso.uniform(.0012, .004))[:int(.012 * F)] * caso.uniform(.15, 1) ** 2; x[k:k + len(e)] += e[:len(x) - k]
salva("carta", stanza(x + .16 * rumore(.75, banda(4200, .9)) * np.sin(np.pi * np.minimum(1, t / .62)) ** 2, .25, .12), .5)
# La penna dello schizzo: tratti brevi e veloci sulla carta, poi uno lungo, poi un cerchio.
t = tempo(2.6); x = np.zeros(len(t)); tratti = [(.05 + .085 * k + caso.uniform(0, .03), caso.uniform(.05, .11)) for k in range(16)] + [(1.5, .55), (2.12, .3)]
for da, s in tratti:
    n = int(s * F); g = np.linspace(0, 1, n); e = rumore(s, banda(caso.uniform(2600, 5200), .7))[:n] * np.sin(np.pi * g) ** .6 * (.6 + .4 * np.sin(2 * np.pi * caso.uniform(28, 60) * g * s)); k = int(da * F); x[k:k + n] += caso.uniform(.5, 1) * e[:len(x) - k]
salva("penna", stanza(x, .2, .08), .4)
x = allunga(modi(.5, ((310, .05, 1), (742, .035, .8), (1630, .02, .5), (2900, .012, .4))), .9); k = int(.055 * F); y = modi(.6, ((118, .09, 1.2), (205, .07, .8), (486, .05, .4))); x[k:k + len(y)] += y; x[:2400] += .5 * rumore(.05, banda(3000, 1)) * urto(.05, .0004, .006)
salva("gancio", stanza(x, .7, .22), .85)
t = tempo(2.6); fiato = np.clip((t - .72) / .15, 0, 1) * np.clip((2.5 - t) / .9, 0, 1); x = .5 * rumore(2.6, banda(1500, .8)) * fiato * .35 + .3 * rumore(2.6, banda(260, .5)) * fiato * .4
for k, a in ((.8, .5), (1.3, .2), (2.42, .8)): e = modi(.4, ((92, .08, 1), (173, .06, .6), (640, .02, .25))) * a; i = int(k * F); x[i:i + len(e)] += e[:len(x) - i]
salva("molle", stanza(x, .6, .18), .6)
x = allunga(modi(.12, ((1250, .008, 1), (2600, .005, .7), (420, .02, .6))), .3); k = int(.07 * F); y = .5 * modi(.1, ((980, .008, 1), (2100, .005, .6))); x[k:k + len(y)] += y
salva("pulsante", stanza(x, .3, .15), .6)

# Testata: punterie, molle, olio. ---------------------------------------
caso = np.random.default_rng(33)
x = modi(.35, ((1480, .012, .8), (2350, .008, .6), (3900, .005, .4), (620, .03, .7), (190, .05, .9))) + .3 * rumore(.35, banda(3200, .8)) * urto(.35, .0005, .003)
salva("punteria", stanza(x, .9, .22, 3200), .55)
# La molla che si distende: un suono che sale, con le spire che risuonano.
s = 1.3; t = tempo(s); f = 70 + 150 * np.minimum(1, t / .18) + 14 * np.sin(2 * np.pi * 9 * t) * np.exp(-t / .5); fase = 2 * np.pi * np.cumsum(f) / F
x = (np.sin(fase) + .5 * np.sin(2.02 * fase + .4) + .28 * np.sin(3.97 * fase)) * urto(s, .006, .32) + .5 * modi(s, ((412, .3, .5), (677, .22, .4), (1130, .14, .3))) + .5 * rumore(s, banda(900, 1.2)) * urto(s, .002, .05)
salva("molla", stanza(x, 1.2, .3, 2200), .85)
# Un tuffo nell'olio: denso, niente schizzi acuti.
s = 1.6; t = tempo(s); x = 1.3 * np.sin(2 * np.pi * np.cumsum(58 + 60 * np.exp(-t / .07)) / F) * urto(s, .004, .16) + .8 * rumore(s, banda(420, .9)) * urto(s, .01, .22)
for k in range(9):
    da = .22 + .11 * k + caso.uniform(0, .05); n = int(.12 * F); u = tempo(.12)[:n]; b0 = caso.uniform(130, 330); e = np.sin(2 * np.pi * (b0 * u + b0 * 3 * u ** 2)) * np.sin(np.pi * u / .12) ** 2; i = int(da * F); x[i:i + n] += .5 * caso.uniform(.3, 1) * e[:max(0, len(x) - i)]
salva("tuffo", stanza(x, 1.1, .25, 1400), .8)
# Il tappo di plastica che gira sul filetto, enorme.
s = 1.1; t = tempo(s); g = np.sin(np.pi * np.clip(t / .8, 0, 1)); x = rumore(s, banda(520, .7)) * g ** 2 * (.55 + .45 * np.sign(np.sin(2 * np.pi * (24 * t + 6 * t ** 2)))) * .5 + rumore(s, banda(130, .5)) * g * .6
e = modi(.4, ((96, .1, 1), (210, .06, .6), (900, .015, .3))); i = int(.76 * F); x[i:i + len(e)] += e[:len(x) - i]
salva("svita", stanza(x, 1.3, .35, 1800), .8)
# L'olio che cade: un fruscio grave e continuo, con le bolle.
S = 6; t = tempo(S); giro = lambda hz: 2 * np.pi * round(hz * S) / S * t
x = rumore(S, banda(310, 1.0)) * (1 + .25 * np.sin(giro(1.17)) + .15 * np.sin(giro(3.3))) + .5 * rumore(S, banda(95, .6)) + .16 * rumore(S, banda(1500, .8)) * (1 + .4 * np.sin(giro(2.2)))
for k in range(70):
    b0, n = caso.uniform(110, 360), int(caso.uniform(.05, .13) * F); u = np.arange(n) / F; e = np.sin(2 * np.pi * (b0 * u + b0 * 2.4 * u ** 2)) * np.sin(np.pi * np.arange(n) / n) ** 2 * caso.uniform(.3, 1.1); i = caso.integers(0, len(x)); idx = (i + np.arange(n)) % len(x); x[idx] += e
salva("ciclo_olio", x, .7)

# Turbina: il ghiacciolo che scricchiola e quello che va in pezzi. --------
caso = np.random.default_rng(41); s = 1.0; x = np.zeros(int(s * F))
for k in range(26):
    da = .9 * caso.random() ** .6; e = modi(.08, ((caso.uniform(1800, 5200), .006, 1), (caso.uniform(700, 1500), .010, .6))) * caso.uniform(.15, .9); i = int(da * F); x[i:i + len(e)] += e[:len(x) - i]
salva("ghiaccio", stanza(x, 1.0, .3, 5000), .7)
s = 1.4; x = .9 * rumore(s, banda(2600, .9)) * urto(s, .001, .05) + .7 * modi(s, ((130, .06, 1),))
for k in range(60):
    da = .02 + .9 * caso.random() ** 2.2; e = modi(.22, ((caso.uniform(2200, 7500), .03, 1), (caso.uniform(3500, 9000), .02, .5))) * caso.uniform(.05, .4); i = int(da * F); n = min(len(e), len(x) - i); x[i:i + n] += e[:n]
salva("vetro", stanza(x, 1.1, .28, 6000), .8)

# Raffreddamento: l'acqua attorno alla testa e il fiato ripreso. ----------
caso = np.random.default_rng(57); S = 8; t = tempo(S); giro = lambda hz: 2 * np.pi * round(hz * S) / S * t
x = rumore(S, banda(170, 1.1)) * (1 + .3 * np.sin(giro(.37)) + .2 * np.sin(giro(.9))) + .35 * rumore(S, banda(60, .6)) + .10 * rumore(S, banda(700, .8)) * (1 + .5 * np.sin(giro(.62)))
for k in range(110):
    b0, n = caso.uniform(220, 900), int(caso.uniform(.02, .08) * F); u = np.arange(n) / F; e = np.sin(2 * np.pi * (b0 * u + b0 * 4 * u ** 2)) * np.sin(np.pi * np.arange(n) / n) ** 2 * caso.uniform(.05, .45); i = caso.integers(0, len(x)); idx = (i + np.arange(n)) % len(x); x[idx] += e
salva("ciclo_acqua", x, .6)
s = 1.5; t = tempo(s); g = np.clip(t / .5, 0, 1) ** 1.5 * np.clip((1.15 - t) / .35, 0, 1); x = rumore(s, banda(1500, 1.0)) * g + .5 * rumore(s, banda(480, .8)) * g
salva("respiro", stanza(x, .5, .12, 3500), .6)

# Ventola: la corrente che ti prende sotto e ti alza. ----------
s = 1.3; t = tempo(s); g = np.clip(t / .18, 0, 1) ** 2 * np.exp(-np.clip(t - .2, 0, None) * 3.2)
x = rumore(s, banda(340, .9)) * g + .55 * rumore(s, banda(1100, .7)) * g ** 2 + .5 * np.sin(2 * np.pi * (60 * t + 34 * t ** 2)) * g
salva("soffio", stanza(x, .6, .16, 3000), .7)

# La notte: pioggia sull'asfalto, il telefono che squilla, il clacson, le gomme che stridono. ----------
s = 6.0; n = int(s * F); x = .7 * rumore(s, banda(3800, 1.3)) + .5 * rumore(s, banda(900, .9))
for k in range(420): i = np.random.randint(0, n - 900); l = np.random.randint(200, 800); f = np.random.uniform(1400, 5200); u = np.arange(l) / F; x[i:i + l] += np.random.uniform(.2, .9) * np.sin(2 * np.pi * f * u) * np.exp(-u * 190)
g = int(.5 * F); w = np.linspace(0, 1, g); y = x[:-g].copy(); y[:g] = y[:g] * w + x[-g:] * (1 - w); salva("ciclo_pioggia", y, .5)
s = 1.1; t = tempo(s); x = (np.sin(2 * np.pi * 1180 * t) + .7 * np.sin(2 * np.pi * 1490 * t) + .3 * np.sin(2 * np.pi * 2960 * t)) * (.55 + .45 * np.sign(np.sin(2 * np.pi * 21 * t))) * np.minimum(1, t / .01) * np.minimum(1, np.maximum(0, (.95 - t) / .12)); salva("squillo", stanza(x, .7, .2, 3500), .5)
s = 1.0; t = tempo(s); x = sum(np.sign(np.sin(2 * np.pi * f * t)) * .4 + np.sin(2 * np.pi * f * t) for f in (392, 494)) * np.minimum(1, t / .03) * np.minimum(1, np.maximum(0, (.85 - t) / .2)); salva("clacson", stanza(x, .9, .35, 1800), .55)
s = 1.8; t = tempo(s); f = 820 - 170 * t + 24 * np.sin(2 * np.pi * 13 * t); p_ = 2 * np.pi * np.cumsum(f) / F; x = (np.sin(p_) + .5 * np.sin(2.02 * p_) + .5 * rumore(s, banda(1500, .6))) * np.minimum(1, t / .08) * np.maximum(0, 1 - t / 1.75) ** .7; salva("stridio", stanza(x, .9, .3, 2600), .55)
# Radio: il basso che spinge il cono, il tic del tempo, cinque note di un piano elettrico, la manopola che cerca. ----------
s = .9; t = tempo(s); x = np.sin(2 * np.pi * (44 * t + 2.6 * (1 - np.exp(-t * 26)))) * np.exp(-t * 6.5) + .25 * rumore(s, banda(1800, .8)) * urto(s, .001, .010)
salva("basso", stanza(x, .4, .10, 900), .9)
x = rumore(.12, banda(7600, .5)) * urto(.12, .001, .018); salva("tic", stanza(x, .2, .10, 6000), .35)
for i, f in enumerate((220.0, 261.63, 329.63, 392.0, 440.0), 1):
    s = 1.6; t = tempo(s); x = sum(a * np.sin(2 * np.pi * f * k * t + 1.4 * np.exp(-t * 5) * np.sin(2 * np.pi * f * k * t)) * np.exp(-t * c) for k, a, c in ((1, 1, 2.2), (2, .28, 3.4), (4, .10, 7.0)))
    salva(f"nota_{i}", stanza(x * np.minimum(1, t / .004) * (1 + .10 * np.sin(2 * np.pi * 4.6 * t)), .9, .30, 2600), .5)
s = 2.6; t = tempo(s); f = 900 + 700 * np.sin(2 * np.pi * .55 * t) + 500 * np.sin(2 * np.pi * 1.7 * t); g = np.sin(np.pi * t / s) ** .6
salva("sintonia", (.55 * rumore(s, banda(2300, 1.0)) * (.6 + .4 * np.sin(2 * np.pi * 7 * t)) + .30 * np.sin(2 * np.pi * np.cumsum(f) / F) * (np.sin(2 * np.pi * .9 * t) > -.2)) * g, .6)

# Menu ------------------------------------------------------------------
# Il motore sale di giri e ricade: quattro cilindri, due scoppi a giro.
s = 1.95; t = tempo(s); rpm = 900 + 5900 * np.clip(t / 1.2, 0, 1) ** 1.6; rpm = np.where(t > 1.28, 900 + (rpm - 900) * np.exp(-(t - 1.28) / .42), rpm)
fase = 2 * np.pi * np.cumsum(rpm / 60 * 2) / F; sale = (rpm - 900) / 5900
x = sum(np.sin(k * fase + .7 * k) * (1 / k ** .85) * (.35 + .65 * sale ** (.15 * k)) for k in range(1, 15)) + .55 * np.sin(.5 * fase) + .3 * np.sin(1.5 * fase)
x = np.tanh(1.5 * x * (1 + .3 * np.sin(.5 * fase))) + .22 * rumore(s, banda(1900, 1.2)) * sale ** 1.5 * (.6 + .4 * np.sin(fase))
salva("giri", stanza(x * np.minimum(1, t / .05) * np.clip((s - t) / .35, 0, 1), .9, .22, 1700), .8)
# Un quarto di giro: quattro denti del cricco, poi la chiave che si ferma.
s = .60; x = np.zeros(int(s * F))
for quando, forza in ((0, .45), (.055, .55), (.108, .68), (.158, .8)):
    e = forza * (modi(.06, ((2300, .012, 1), (3700, .009, .6), (5200, .006, .4))) + .5 * rumore(.06, banda(5200, .7)) * urto(.06, .0004, .004)); k = int(quando * F); x[k:k + len(e)] += e
e = modi(.34, ((118, .05, 1), (210, .045, .7), (620, .06, .35), (1480, .05, .22))); k = int(.225 * F); x[k:k + len(e)] += e
salva("quarto", stanza(x, .6, .2, 3000), .7)
# Un tuono lontano: lo schianto, poi il brontolio che rotola.
s = 5.2; t = tempo(s); onda = sum(a * np.exp(-((t - q) / l) ** 2) for q, l, a in ((.25, .16, 1), (.7, .3, .8), (1.35, .45, .7), (2.2, .6, .45), (3.2, .8, .25)))
x = rumore(s, lambda f: (f > 22) / (1 + (f / 95) ** 2)) * onda + .35 * rumore(s, banda(700, 1.3)) * urto(s, .03, .16) + .12 * rumore(s, banda(330, 1)) * onda
salva("tuono", stanza(x, 2.4, .5, 700), .85)
