"""Generates every sound effect of BELOW THE LIGHT (original, made from maths - no external audio).
Run from the project root:  python tools/make_sounds.py   (needs numpy)
Files: assets/sounds/<event>_<1..3>.wav   - the player picks one of the three in Settings > Sounds."""
import wave
from pathlib import Path
import numpy as np

SR = 44100
OUT = Path(__file__).resolve().parent.parent / "assets" / "sounds"
OUT.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(7)

def T(d): return np.linspace(0, d, int(SR * d), endpoint=False)
def env(n, a=0.005, r=0.1, curve=2.0):
    atk = max(1, int(a * SR)); e = np.ones(n); e[:atk] = np.linspace(0, 1, atk)
    rel = np.linspace(1, 0, n - atk) ** curve; e[atk:] = rel
    return e
def sweep(f0, f1, d, shape=1.0):
    t = T(d); f = f0 + (f1 - f0) * (t / d) ** shape
    return np.sin(2 * np.pi * np.cumsum(f) / SR)
def tone(f, d, partials=((1, 1.0),), curve=3.0, a=0.004):
    t = T(d); y = sum(g * np.sin(2 * np.pi * f * k * t) for k, g in partials)
    return y * env(len(t), a, curve=curve)
def bell(f, d=0.5): return tone(f, d, ((1, 1), (2.76, .4), (5.4, .15)), 4.0)
def noise(d): return rng.uniform(-1, 1, int(SR * d))
def lowpass(x, k):
    c = np.cumsum(np.insert(x, 0, 0)); y = (c[k:] - c[:-k]) / k
    return np.concatenate([y, np.zeros(len(x) - len(y))])
def highpass(x, k): return x - lowpass(x, k)
def mix(*parts, length=None):
    n = length or int(max(int(o * SR) + len(p) for o, p in parts))
    y = np.zeros(n)
    for o, p in parts:
        o = int(o * SR); y[o:o + len(p)] += p[:max(0, n - o)]
    return y
def echo(x, delay=0.11, gain=0.35, times=3):
    y = np.concatenate([x, np.zeros(int(SR * delay * times))])
    for i in range(1, times + 1):
        o = int(SR * delay * i); y[o:o + len(x)] += x * gain ** i
    return y
def save(name, x, peak=0.8):
    x = np.nan_to_num(x); m = np.abs(x).max()
    x = x / m * peak if m > 0 else x
    x[:40] *= np.linspace(0, 1, 40); x[-80:] *= np.linspace(1, 0, 80)
    with wave.open(str(OUT / f"{name}.wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((x * 32767).astype(np.int16).tobytes())

S = {}
# --- menu: moving over an item
S["hover"] = [
    sweep(880, 1040, .07) * env(int(SR * .07), .004, curve=2),
    tone(1320, .14, ((1, 1), (2, .3))) * .8,
    mix((0, lowpass(noise(.03), 3) * env(int(SR * .03), .001, curve=3)), (0, tone(620, .05) * .6)),
]
# --- menu: choosing an item
S["select"] = [
    mix((0, bell(660, .25)), (.08, bell(990, .3))),
    mix((0, bell(523, .3)), (.07, bell(659, .3)), (.14, bell(784, .4))),
    mix((0, sweep(160, 70, .16) * env(int(SR * .16), .002, curve=2)), (.04, bell(1568, .35) * .5)),
]
# --- jump
S["jump"] = [
    sweep(300, 720, .2, .8) * env(int(SR * .2), .01, curve=1.5),
    mix((0, lowpass(highpass(noise(.22), 40), 6) * env(int(SR * .22), .03, curve=1.2) * 1.5), (0, sweep(380, 620, .2) * .35 * env(int(SR * .2), .01))),
    (np.sin(2 * np.pi * np.cumsum(260 + 220 * np.sin(np.pi * T(.24) / .24) + 18 * np.sin(2 * np.pi * 22 * T(.24))) / SR)) * env(int(SR * .24), .005, curve=1.6),
]
# --- landing
S["land"] = [
    mix((0, sweep(130, 55, .14) * env(int(SR * .14), .002, curve=2)), (0, lowpass(noise(.06), 12) * env(int(SR * .06), .001) * .5)),
    mix((0, lowpass(noise(.07), 5) * env(int(SR * .07), .001, curve=3)), (0, tone(300, .05) * .3)),
    lowpass(noise(.16), 20) * env(int(SR * .16), .01, curve=1.8),
]
# --- footstep (plays often, so short and quiet)
S["step"] = [
    lowpass(noise(.06), 9) * env(int(SR * .06), .001, curve=3),
    sweep(520, 300, .07) * env(int(SR * .07), .001, curve=3) * .8,
    lowpass(highpass(noise(.09), 30), 4) * env(int(SR * .09), .01, curve=2) * .9,
]
# --- key
S["key"] = [
    mix((0, bell(1047, .3)), (.06, bell(1319, .3)), (.12, bell(1568, .45))),
    echo(mix((0, tone(2200, .08, ((1, 1), (2.3, .5)))), (.05, tone(2800, .1, ((1, 1), (2.3, .5))))), .07, .45, 3),
    mix((0, sweep(700, 2400, .35, 1.6) * env(int(SR * .35), .02, curve=1.5) * .6), (.2, bell(2093, .4) * .4)),
]
# --- door
S["door"] = [
    mix((0, lowpass(noise(.8), 40) * (.6 + .4 * np.sin(2 * np.pi * 9 * T(.8))) * env(int(SR * .8), .08, curve=1.2)), (.7, sweep(90, 45, .2) * .8 * env(int(SR * .2), .002))),
    mix((0, bell(784, .4)), (.1, bell(1175, .5)), (0, lowpass(noise(.5), 30) * env(int(SR * .5), .05) * .5)),
    tone(196, .7, ((1, 1), (1.5, .5), (2, .3)), 1.5, .15) + sweep(196, 392, .7, 2) * .3 * env(int(SR * .7), .1),
]
# --- death
S["death"] = [
    sweep(520, 70, .6, .7) * env(int(SR * .6), .01, curve=1.3),
    echo(mix((0, bell(1319, .3)), (.03, bell(1760, .3)), (.06, bell(988, .3))) * .8, .09, .5, 3),
    mix((0, tone(392, .3, ((1, 1), (2, .2)), 2)), (.25, tone(294, .55, ((1, 1), (2, .2)), 2))),
]
# --- checkpoint lit
S["checkpoint"] = [
    mix((0, bell(523, .8)), (0, bell(659, .8)), (0, bell(784, .8))),
    mix(*[(i * .08, bell(f, .45)) for i, f in enumerate((523, 659, 784, 1047))]),
    echo(bell(880, .5), .13, .45, 3),
]
# --- stage complete
S["complete"] = [
    mix(*[(i * .13, bell(f, .6)) for i, f in enumerate((523, 659, 784, 1047, 1319))]),
    mix(*[(0, tone(f, 1.2, ((1, 1), (2, .3)), 1.2, .25)) for f in (262, 330, 392, 523)]),
    mix((0, bell(784, .4)), (.15, bell(784, .4)), (.3, bell(784, .4)), (.45, bell(1047, .9)), (.45, bell(1319, .9))),
]

if __name__ == "__main__":
    for name, variants in S.items():
        assert len(variants) == 3
        for i, v in enumerate(variants, 1):
            save(f"{name}_{i}", v.copy())
    print("done:", len(list(OUT.glob("*.wav"))), "sounds")
