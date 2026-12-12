#!/usr/bin/env python3
"""Builds the longer / harder stages (explore2..5) from hand-tuned "segments".
Every segment is a small obstacle course whose numbers (gap widths, platform sizes, timers) depend on a difficulty
value d = 1..5, and stays inside what the physics allow (run jump ~ 230 px, jump height ~ 130 px).
Afterwards, run the solver on every stage:   see tests/solve.cpp  and  tools/check_levels.sh
Usage:  python3 tools/make_levels.py
"""
import random
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "assets" / "levels"


class Builder:
    def __init__(self, name, switching, theme, seed, count, d0, d1, keys):
        self.name, self.sw, self.theme = name, switching, theme
        self.rng = random.Random(seed)
        self.count, self.d0, self.d1, self.keys_wanted = count, d0, d1, keys
        self.lines, self.x, self.gy = [], 0, 600
        self.keys = self.doors = 0
        self.last = ""

    # ---------- helpers
    def emit(self, *a):
        self.lines.append(" ".join(str(int(v)) if isinstance(v, float) and v == int(v) else str(v) for v in a))

    def ground(self, w, cp=True):
        w = int(round(w / 100.0)) * 100
        self.emit("solid", self.x, self.gy, w, 720 - self.gy)
        if cp:
            self.emit("checkpoint", self.x + 60, self.gy)
        self.x += w

    def spikes(self, x, w):
        self.emit("spikes", x, 690, w, 30)

    def r(self, a, b):
        return self.rng.randint(a, b)

    def lerp(self, d, lo, hi):          # d = 1..5  ->  lo..hi
        return int(lo + (hi - lo) * (d - 1) / 4.0)

    # ---------- segments shared by both modes
    def pit(self, d):
        g = self.r(self.lerp(d, 120, 205), self.lerp(d, 150, 222))
        self.spikes(self.x, g)
        self.x += g
        self.ground(300 + 100 * (d // 3))

    def stones(self, d):
        n = 3 + d // 2
        gap_lo, gap_hi = self.lerp(d, 100, 160), self.lerp(d, 130, 195)
        w = self.rng.choice([130, 100] if d > 2 else [130])
        start = self.x
        y, x = self.gy - 10, self.x
        for i in range(n):
            gap = self.r(gap_lo, gap_hi)
            x += gap
            y = max(self.gy - 110, min(self.gy, y + self.r(-70, 60)))
            dim = "solid"
            if self.sw:
                dim = "blue" if i % 2 == 0 else "purple"
            self.emit(dim, x, y, w, 30)
            x += w
        gap = self.r(gap_lo, gap_hi)
        self.spikes(start, x + gap - start)
        self.x = x + gap
        self.ground(300)

    def crumble(self, d):
        n = 3 + d // 2
        w = [110, 100, 100, 90, 90][d - 1]
        start = self.x
        x = self.x + self.r(self.lerp(d, 60, 85), self.lerp(d, 80, 100))
        y = self.gy - 15
        for i in range(n):
            y = max(self.gy - 90, min(self.gy - 10, y + self.r(-35, 35)))
            self.emit("crumble", x, y, w, 30)
            x += w + self.r(self.lerp(d, 50, 90), self.lerp(d, 70, 115))
        self.spikes(start, x - start)
        self.x = x
        self.ground(300)

    def moving(self, d):
        pit = self.lerp(d, 300, 420)
        period = [4.4, 4.0, 3.6, 3.2, 2.9][d - 1]
        dim = ""
        if self.sw:
            dim = " blue" if self.rng.random() < 0.5 else " purple"
        self.emit("move", self.x + 40, self.gy - 10, 130, 30, pit - 130 - 80, 0, str(period) + dim)
        self.spikes(self.x, pit)
        self.x += pit
        self.ground(300)

    def lift(self, d):
        if self.gy <= 360:
            return self.pit(d)
        drop = 160
        self.emit("move", self.x + 40, self.gy - 10, 130, 30, 0, -(drop - 2), [4.6, 4.2, 4.0, 3.6, 3.4][d - 1])
        self.spikes(self.x, 200)
        self.x += 200
        self.gy -= drop
        self.ground(400)

    def spike_hops(self, d):
        n = 2 + d // 2
        sw_ = self.lerp(d, 70, 120)
        pos = self.x + self.r(120, 160)
        total = 0
        spots = []
        for i in range(n):
            spots.append(pos)
            pos += sw_ + self.r(self.lerp(d, 190, 150), self.lerp(d, 220, 175))
        width = pos - self.x + 80
        self.ground(width, cp=False)
        for sx in spots:
            self.emit("spikes", sx, self.gy - 30, sw_, 30)
        self.emit("checkpoint", self.x - 100, self.gy)

    def climb(self, d):
        if self.gy <= 440:
            return self.drop()
        D = 160 if d >= 3 and self.rng.random() < 0.6 and self.gy >= 600 else 80
        if D == 160:
            self.emit("solid", self.x + 60, self.gy - 85, 130, 30)
            self.x += 60 + 130 + 70
            self.spikes(self.x - 200, 200) if False else None
        self.gy -= D
        self.ground(400)

    def drop(self, d=1):
        self.gy = 600
        self.ground(400)

    def tower(self, d):
        """Pit with a staircase of platforms; the last one holds a key. Mandatory, so doors can rely on it."""
        rise = 95
        n = min(2 + (d + 1) // 2, int((self.gy - 170) // rise))
        n = max(2, n)
        w = [130, 130, 120, 110, 100][d - 1]
        start = self.x
        x, y = self.x, self.gy
        for i in range(n):
            x += self.r(self.lerp(d, 45, 85), self.lerp(d, 75, 105))
            y -= rise - self.r(0, 8)
            self.emit("solid" if not self.sw else ("blue" if i % 2 == 0 else "purple"), x, y, w, 30)
            x += w
        self.emit("key", x - w / 2, y - 38)
        self.keys += 1
        x += self.r(70, 130)
        self.spikes(start, x - start)
        self.x = x
        self.ground(400)

    def door(self, d):
        self.ground(200, cp=False)
        gx = self.x - 100
        self.doors += 1
        self.emit("solid", gx - 20, 0, 80, self.gy - 200)
        dim = ""
        if self.sw and self.rng.random() < 0.6:
            dim = " purple"
        self.emit("door", gx, self.gy - 200, 40, 200, self.doors, *( [dim.strip()] if dim else [] ))
        self.emit("checkpoint", self.x - 160, self.gy)
        self.ground(300, cp=False)

    # ---------- Mode B only
    def phase_wall(self, d):
        n = 1 + d // 3
        self.ground(300, cp=False)
        for i in range(n):
            dim = "blue" if i % 2 == 0 else "purple"
            self.emit(dim, self.x + 40, self.gy - 300, 50, 300)
            self.x += 90
            self.ground(300, cp=(i == n - 1))
        # after an odd number of walls we are in the purple world, the next obstacle is built to cope

    def alt_stairs(self, d):
        n = 3 + d // 2
        w = 130 if d < 4 else 100
        start = self.x
        x = self.x
        y = self.gy - 10
        for i in range(n):
            x += self.r(self.lerp(d, 105, 140), self.lerp(d, 125, 175))
            y = max(self.gy - 120, min(self.gy, y + self.r(-60, 60)))
            self.emit("purple" if i % 2 == 0 else "blue", x, y, w, 30)
            x += w
        x += self.r(self.lerp(d, 105, 140), self.lerp(d, 125, 175))
        self.spikes(start, x - start)
        self.x = x
        self.ground(300)

    # ---------- the whole stage
    def build(self):
        self.emit("# generated by tools/make_levels.py")
        self.ground(700, cp=False)
        pool = ["pit", "stones", "crumble", "moving", "lift", "spike_hops", "climb"]
        if self.sw:
            pool += ["phase_wall", "alt_stairs", "alt_stairs", "phase_wall"]
        towers = sorted({max(1, int(self.count * (k + 0.6) / (self.keys_wanted + 0.8))) for k in range(self.keys_wanted)})
        pending = []
        for i in range(self.count):
            d = max(1, min(5, round(self.d0 + (self.d1 - self.d0) * i / max(1, self.count - 1))))
            if i in towers:
                kind = "tower"
                pending.append(i + 2)
            elif i in pending and self.doors < self.keys:
                kind = "door"
            else:
                choices = [p for p in pool if p != self.last and not (p == "lift" and self.gy <= 360)]
                kind = self.rng.choice(choices)
            self.last = kind
            getattr(self, kind)(d)
            self.lines.append("# " + kind + " d=%d" % d)
        while self.doors < self.keys:                      # safety: every key opens a door before the end
            self.door(5)
        self.ground(500, cp=True)
        ex = self.x - 250
        self.emit("exit", ex, self.gy)
        width = self.x + 40
        header = ["# type x y w h [extra]", "world %d 720" % width, "theme %s" % self.theme, "spawn 120 560"]
        (OUT / (self.name + ".txt")).write_text("\n".join(header + self.lines) + "\n")
        print("%-10s width %5d  keys %d" % (self.name, width, self.keys))


STAGES = [
    # name, switching, theme, seed, segments, d start, d end, keys
    ("explore2", False, "blue", 21, 12, 1, 3, 1),
    ("explore3", False, "purple", 31, 16, 2, 4, 2),
    ("explore4", False, "blue", 41, 20, 3, 5, 3),
    ("explore5", False, "purple", 51, 26, 4, 5, 3),
]

if __name__ == "__main__":
    import sys
    only = sys.argv[1:]
    for s in STAGES:
        if not only or s[0] in only:
            Builder(*s).build()
