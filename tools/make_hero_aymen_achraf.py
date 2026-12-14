"""Builds the animation sheets of Aymen and Achraf:  assets/textures/hero_aymen.png  and  hero_achraf.png
from the pictures in assets/art/aymen/ and assets/art/achraf/.
Run from the project root:   python3 tools/make_hero_aymen_achraf.py        (needs numpy, scipy, Pillow)

Sheet layout (what Animation.h / Player.cpp expect): 8 columns x 7 rows of 256 px cells
  row 0 idle (8)   row 1 walk (8)   row 2 run (8)   row 3 jump (4)   row 4 fall (4)   row 5 land (4)   row 6 death (8)
Every frame stands on the line y = 213 of its cell (the hero's feet), centred sideways; the standing figure is 187 px tall.
Each picture is a grid of frames (the character looks to the right); the frames are cut out automatically.
The FRAMES table says which frame numbers (reading order, starting at 0) go into each animation."""
import math
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as ndi

ROOT = Path(__file__).resolve().parent.parent
CELL, FEET_Y, STAND_H = 256, 213, 187

FRAMES = {
    "aymen": dict(
        walk=[0, 1, 2, 4, 5, 6, 8, 9],            # one walking loop (frame 10 of the picture repeats frame 0)
        run=[1, 2, 3, 4, 5, 7, 8, 9],             # one running loop
        jump=[6, 8, 10, 12],                       # rising
        fall=[1, 6, 11, 16],                       # in the air, loops
        land=[5, 8, 11, 14],                       # crouch, get up
        death=[1, 3, 5, 6, 7, 9, 13, 19]),         # stagger, fall back, lie
    "achraf": dict(
        walk=[0, 3, 6, 8, 10, 13, 16, 18],         # one walking loop (frame 19 repeats frame 0)
        run=[0, 2, 4, 6, 8, 10, 12, 14],           # one running loop
        jump=[6, 8, 10, 13],
        fall=[1, 6, 11, 16],
        land=[5, 8, 11, 14],
        death=[1, 3, 5, 6, 7, 9, 14, 20]),
}

def cut_frames(path):
    a = np.asarray(Image.open(path).convert("RGBA"))
    lab, _ = ndi.label(ndi.binary_dilation(a[..., 3] > 40, iterations=5))
    items = [(sl, i + 1) for i, sl in enumerate(ndi.find_objects(lab)) if (lab[sl] == i + 1).sum() > 1500]
    items.sort(key=lambda t: (t[0][0].start + t[0][0].stop) / 2)
    rows = []
    for it in items:                               # group into rows by height
        cy = (it[0][0].start + it[0][0].stop) / 2
        if rows and abs(cy - np.mean([(r[0][0].start + r[0][0].stop) / 2 for r in rows[-1]])) < 110: rows[-1].append(it)
        else: rows.append([it])
    frames = []
    for r in rows:
        for sl, idx in sorted(r, key=lambda t: t[0][1].start):
            reg = a[sl].copy()
            reg[..., 3] = np.where(lab[sl] == idx, reg[..., 3], 0)
            f = Image.fromarray(reg, "RGBA")
            f = f.crop(f.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox())
            if f.width * f.height > 4000:          # ignore stray specks
                frames.append(f)
    return frames

def centroid_x(f):
    ys, xs = np.nonzero(np.asarray(f.getchannel("A")) > 40)
    return xs.mean()

def place(frame, k, breathe=1.0):
    w, h = max(1, round(frame.width * k)), max(1, round(frame.height * k * breathe))
    f = frame.resize((w, h), Image.LANCZOS)
    if k > 1.0:
        rgb = f.convert("RGB").filter(ImageFilter.UnsharpMask(radius=1.2, percent=60, threshold=2))
        f = Image.merge("RGBA", (*rgb.split(), f.getchannel("A")))
    x = round(CELL / 2 - centroid_x(f))
    cell = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    cell.alpha_composite(f, (max(0, x), FEET_Y - h))
    assert x >= 0 and x + w <= CELL and h <= FEET_Y, ("frame does not fit in the cell", x, w, h)
    return cell

def build(name):
    src = ROOT / "assets" / "art" / name
    fr = {s: cut_frames(src / f"{name}_{s}.png") for s in ("walk", "run", "jump", "fall", "land", "death")}
    idle = Image.open(src / f"{name}_idle.png").convert("RGBA")
    idle = idle.crop(idle.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox())
    # every picture was drawn at its own scale, so each one is sized by its own standing pose:
    # walk / run by the tallest walking frame, jump / fall / death by their first frame, land by its last frame
    ref = {"walk": max(f.height for f in fr["walk"]), "jump": fr["jump"][0].height, "fall": fr["fall"][0].height,
           "land": fr["land"][-1].height, "death": fr["death"][0].height}
    ref["run"] = ref["walk"]
    k = {state: STAND_H / ref[state] for state in ref}
    pick = FRAMES[name]
    sheet = Image.new("RGBA", (CELL * 8, CELL * 7), (0, 0, 0, 0))
    def put(row, col, cell): sheet.alpha_composite(cell, (col * CELL, row * CELL))
    for c in range(8):                              # idle: the big standing picture, breathing slowly
        put(0, c, place(idle, STAND_H / idle.height, 1.0 + 0.008 * math.sin(c / 8 * 2 * math.pi - math.pi / 2) + 0.008))
    for row, state in ((1, "walk"), (2, "run"), (3, "jump"), (4, "fall"), (5, "land"), (6, "death")):
        for c, i in enumerate(pick[state]):
            put(row, c, place(fr[state][i], k[state]))
    out = ROOT / "assets" / "textures" / f"hero_{name}.png"
    sheet.save(out, optimize=True)
    print("saved", out, {state: round(v, 2) for state, v in k.items()})

if __name__ == "__main__":
    for n in FRAMES: build(n)
