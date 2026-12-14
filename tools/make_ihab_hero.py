"""Builds Ihab's animation sheet  assets/textures/hero_ihab.png  from the pictures in assets/art/ihab/.
Run from the project root:   python3 tools/make_ihab_hero.py        (needs numpy, scipy, Pillow)

Sheet layout (what Animation.h / Player.cpp expect): 8 columns x 7 rows of 256 px cells
  row 0 idle (8)   row 1 walk (8)   row 2 run (8)   row 3 jump (4)   row 4 fall (4)   row 5 land (4)   row 6 death (8)
Every frame stands on the line y = 213 of its cell (the hero's feet), centred sideways, and the standing figure is 187 px tall.
Source pictures (grids of frames, Ihab looking to the right):
  ihab_idle.png        one big picture of the standing pose
  ihab_walk_right.png  25 frames, one walking loop            ihab_run_right.png  25 frames, ~2.5 running loops
  ihab_jump_land.png   20 frames: stand, crouch, rise (3-9), apex, descend, land (15-18), stand
  ihab_fall.png        20 frames in the air          ihab_death.png  25 frames: stagger, fall, lie down
Which frames go where is the FRAMES table below."""
import math
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as ndi

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "art" / "ihab"
OUT = ROOT / "assets" / "textures" / "hero_ihab.png"
CELL, FEET_Y, STAND_H = 256, 213, 187

# frame numbers (reading order, starting at 0) taken from each picture
FRAMES = dict(
    walk=[8, 9, 10, 11, 12, 13, 15, 16],        # one full walking loop (frames 0-3 and 21-24 of the picture are the stand-still lead-in / lead-out)
    run=[0, 2, 4, 6, 8, 10, 12, 14],            # one full running loop (frame 15 of the picture repeats frame 0)
    jump=[3, 5, 7, 9],                          # rising
    fall=[8, 12, 16, 12],                       # in the air, hair going up; loops
    land=[15, 17, 18, 19],                      # crouch, get up, stand
    death=[2, 5, 7, 8, 9, 11, 13, 15],          # stagger, fall back, lie
)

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
            frames.append(f.crop(f.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox()))
    return frames

def centroid_x(f):
    ys, xs = np.nonzero(np.asarray(f.getchannel("A")) > 40)
    return xs.mean()

def place(frame, k, breathe=1.0):
    w, h = max(1, round(frame.width * k)), max(1, round(frame.height * k * breathe))
    f = frame.resize((w, h), Image.LANCZOS)
    if k > 1.0:                                     # a little sharpening after enlarging
        rgb = f.convert("RGB").filter(ImageFilter.UnsharpMask(radius=1.2, percent=60, threshold=2))
        f = Image.merge("RGBA", (*rgb.split(), f.getchannel("A")))
    x = round(CELL / 2 - centroid_x(f))
    cell = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    cell.alpha_composite(f, (max(0, x), FEET_Y - h))
    assert x >= 0 and x + w <= CELL and h <= FEET_Y, ("frame does not fit in the cell", x, w, h)
    return cell

def main():
    idle = Image.open(SRC / "ihab_idle.png").convert("RGBA")
    idle = idle.crop(idle.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox())
    jump = cut_frames(SRC / "ihab_jump_land.png")
    k = STAND_H / jump[0].height                    # same figure size in every picture (frame 0 of "jump" is the standing pose)
    sheets = {n: cut_frames(SRC / f"ihab_{n}.png") for n in ("walk_right", "run_right", "fall", "death")}
    sheets["jump_land"] = jump

    sheet = Image.new("RGBA", (CELL * 8, CELL * 7), (0, 0, 0, 0))
    def put(row, col, cell): sheet.alpha_composite(cell, (col * CELL, row * CELL))
    for c in range(8):                              # idle: the big standing picture, breathing slowly
        put(0, c, place(idle, STAND_H / idle.height, 1.0 + 0.008 * math.sin(c / 8 * 2 * math.pi - math.pi / 2) + 0.008))
    for c, i in enumerate(FRAMES["walk"]): put(1, c, place(sheets["walk_right"][i], k))
    for c, i in enumerate(FRAMES["run"]): put(2, c, place(sheets["run_right"][i], k))
    for c, i in enumerate(FRAMES["jump"]): put(3, c, place(sheets["jump_land"][i], k))
    for c, i in enumerate(FRAMES["fall"]): put(4, c, place(sheets["fall"][i], k))
    for c, i in enumerate(FRAMES["land"]): put(5, c, place(sheets["jump_land"][i], k))
    for c, i in enumerate(FRAMES["death"]): put(6, c, place(sheets["death"][i], k))
    sheet.save(OUT, optimize=True)
    print("saved", OUT, sheet.size, "scale of the frames:", round(k, 2))

if __name__ == "__main__":
    main()
