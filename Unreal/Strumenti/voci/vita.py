import sys, os, glob, numpy as np, librosa
def vita(p):
    y, sr = librosa.load(p, sr=16000); f0 = librosa.yin(y, fmin=55, fmax=500, sr=sr, frame_length=1024, hop_length=160); r = librosa.feature.rms(y=y, frame_length=1024, hop_length=160)[0]; n = min(len(f0), len(r)); f0, r = f0[:n], r[:n]; v = r > .12 * r.max()
    s = 12 * np.log2(f0[v] / np.median(f0[v])); s = s[np.abs(s) < 11]; return round(float(np.median(f0[v]))), round(float(np.percentile(s, 90) - np.percentile(s, 10)), 1), round(float(np.std(20 * np.log10(r[v]))), 1), round(float(1 - v.mean()), 2), round(len(y) / sr, 1)
