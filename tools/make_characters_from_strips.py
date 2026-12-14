"""Builds the three playable characters from the artist's strips in assets/art/characters/ (aymen.png, ihab.png, achraf.png).
Each strip = 8 poses on a transparent background, left to right:
  0 stand   1 walk A   2 walk B   3 run   4 jump (rising)   5 fall (in the air)   6 land (crouch)   7 death (falling back)
They are cut out by columns and arranged into the game's animation sheet (8 columns x 7 rows of 256x256 cells):
  row 0 idle (8)  row 1 walk (8)  row 2 run (8)  row 3 jump (4)  row 4 fall (4)  row 5 land (4)  row 6 death (8)
Run from the project root:  python3 tools/make_characters_from_strips.py   (needs numpy, Pillow)
Writes assets/textures/hero_aymen.png, hero_ihab.png, hero_achraf.png."""
import math
from pathlib import Path
import numpy as np
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "art" / "characters"
OUT = ROOT / "assets" / "textures"
CELL = 256          # must match Animation::Cell
FEET_Y = 213        # feet line inside a cell (Player origin)
STAND_H = 187       # standing height in the cell
CHARACTERS = ["aymen", "ihab", "achraf"]   # strip file -> hero_<name>.png

def cut_poses(path):
    for gap_limit in (12, 8, 5, 3, 2):               # the poses are separated by empty columns; narrow gaps need a smaller limit
        poses = cut_with_gap(path, gap_limit)
        if len(poses) == 8: return poses
    raise AssertionError((path.name, len(poses)))

def cut_with_gap(path, gap_limit):
    im = Image.open(path).convert("RGBA")
    a = np.asarray(im)[..., 3] > 40
    cols = a.any(axis=0)
    poses, x, w = [], 0, a.shape[1]
    while x < w:
        if cols[x]:
            x0 = x
            gap = 0
            while x < w and gap < gap_limit:          # a pose ends after gap_limit empty columns
                gap = 0 if cols[x] else gap + 1
                x += 1
            x1 = x - gap
            part = im.crop((x0, 0, x1, im.height))
            poses.append(part.crop(part.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox()))
        else:
            x += 1
    return poses

def place(frame, k, breathe=1.0, angle=0.0):
    """Scales a pose by k and puts it in a cell: feet on FEET_Y, centred sideways."""
    w, h = round(frame.width * k), round(frame.height * k * breathe)
    f = frame.resize((max(1, w), max(1, h)), Image.LANCZOS)
    if angle:
        f = f.rotate(angle, resample=Image.BICUBIC, expand=True)
    cell = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    bb = f.getbbox()
    if bb:
        f = f.crop(bb)
    cell.alpha_composite(f, (max(0, (CELL - f.width) // 2), max(0, FEET_Y - f.height)))
    return cell

def build(name):
    p = cut_poses(SRC / f"{name}.png")
    p[2] = ImageOps.mirror(p[2])                      # the second walk pose is drawn facing LEFT in the strips: flip it so every pose faces right
    k = STAND_H / p[0].height
    sheet = Image.new("RGBA", (CELL * 8, CELL * 7), (0, 0, 0, 0))
    def put(row, col, cell): sheet.alpha_composite(cell, (col * CELL, row * CELL))
    for c in range(8):                                    # idle: slow breathing on the standing pose
        put(0, c, place(p[0], k, 1.0 + 0.016 * math.sin(c / 8 * 2 * math.pi - math.pi / 2) / 2 + 0.008))
    for c, i in enumerate([1, 1, 2, 2, 1, 1, 2, 2]):                               # walk: the two strides, all facing right (no front-facing pose in between)
        put(1, c, place(p[i], k, 1.0 if c % 2 == 0 else 0.985))
    for c in range(8):                                    # run: the run pose with a little bounce
        put(2, c, place(p[3], k, 1.0 if c % 2 == 0 else 0.965, 0 if c % 2 == 0 else -2))
    for c, i in enumerate([3, 4, 4, 4]): put(3, c, place(p[i], k))                 # jump
    for c, i in enumerate([4, 5, 5, 5]): put(4, c, place(p[i], k))                 # fall
    for c, i in enumerate([6, 6, 6, 0]): put(5, c, place(p[i], k))                 # land
    for c, ang in enumerate([0, 4, 9, 15, 20, 25, 28, 30]):                        # death: falls back and stays down
        put(6, c, place(p[7], k, angle=ang))
    sheet.save(OUT / f"hero_{name}.png", optimize=True)

if __name__ == "__main__":
    for name in CHARACTERS:
        build(name)
        print(name, "->", f"hero_{name}.png")
