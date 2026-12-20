#!/usr/bin/env python3
"""Genere les deux sons du projet (assets/sons/*.wav, mono 16 bits, 44,1 kHz).
- rue.wav : ambiance de rue entendue depuis le balcon (bruit grave filtre + oiseaux), boucle de 8 s ;
- toc.wav : petit bruit de meuble pose (impact grave court).
Ces sons sont SYNTHETISES par script (voir CREDITS.md) ; le vrai son de la piece est une extension (S6)."""
import math, os, struct, wave, random
random.seed(21)
OUT = os.path.join(os.path.dirname(__file__), "..", "assets", "sons")
os.makedirs(OUT, exist_ok=True)
SR = 44100

def ecrire(nom, echantillons):
    with wave.open(os.path.join(OUT, nom), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(x * 32767)))) for x in echantillons))

# --- rue : bruit brun (integre) filtre + modulation lente + quelques "piou" d'oiseaux ---
n = SR * 8
brun, y = [], 0.0
for i in range(n):
    y = 0.995 * y + 0.06 * (random.random() * 2 - 1)
    brun.append(y)
m = max(abs(v) for v in brun)
rue = []
for i in range(n):
    t = i / SR
    v = brun[i] / m * 0.45 * (0.75 + 0.25 * math.sin(2 * math.pi * 0.25 * t))
    rue.append(v)
for debut, f0 in ((1.2, 3200), (2.9, 2800), (5.4, 3500), (6.8, 3000)):
    for k in range(int(0.12 * SR)):
        t = k / SR
        env = math.sin(math.pi * t / 0.12) ** 2
        f = f0 + 900 * t / 0.12
        i = int(debut * SR) + k
        rue[i] += 0.10 * env * math.sin(2 * math.pi * f * t)
# raccord de boucle : fondu aux extremites
for i in range(2000):
    g = i / 2000
    rue[i] *= g; rue[n - 1 - i] *= g
pic = max(abs(v) for v in rue)
ecrire("rue.wav", [v / pic * 0.8 for v in rue])

# --- toc : impact grave amorti ---
dur = int(0.35 * SR)
toc = []
for k in range(dur):
    t = k / SR
    toc.append(0.9 * math.exp(-t * 22) * math.sin(2 * math.pi * (110 - 40 * t) * t) + 0.2 * math.exp(-t * 60) * (random.random() * 2 - 1))
ecrire("toc.wav", toc)
