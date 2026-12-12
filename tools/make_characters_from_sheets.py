"""Builds the three playable characters (Aymen, Ihab, Achraf) from the artist's sheets in assets/art/characters/.
Each sheet = one big portrait + a set of pose frames. The frames are cut out automatically and arranged into the
game's animation sheet (8 columns x 7 rows of 256x256 cells):
  row 0 idle (8)   row 1 walk (8)   row 2 run (8)   row 3 jump (4)   row 4 fall (4)   row 5 land (4)   row 6 death (8)
Run from the project root:  python3 tools/make_characters_from_sheets.py   (needs numpy, scipy, Pillow)
Writes assets/textures/player_1.png (Aymen), player_2.png (Ihab), player_3.png (Achraf)."""
import math
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "art" / "characters"
OUT = ROOT / "assets" / "textures"
CELL = 256          # must match Animation::Cell
FEET_Y = 213        # feet line inside a cell (Player origin)
STAND_H = 187       # standing height in the cell (= about 70 game pixels at the in-game scale of 0.375)

# which source frame (flat index in reading order, portrait excluded) plays in each state
# Aymen / Achraf: 0-4 first row, 5-9 second row, 10-15 third row;  Ihab: 0-5, 6-11, 12-17 (index 9 = seen from behind, unused)
CHARACTERS = {
    "aymen":  dict(file="aymen.png",  index=1, idle=0, walk=[2, 7, 9, 7, 2, 7, 9, 7], run=[3, 8, 3, 8, 3, 8, 3, 8],
                   jump=[13, 15, 15, 15], fall=[15, 15, 13, 13], land=[14, 10, 12, 1], dead=15),
    "ihab":   dict(file="ihab.png",   index=2, idle=5, walk=[0, 5, 0, 4, 0, 5, 0, 4], run=[1, 2, 3, 4, 1, 2, 3, 4],
                   jump=[6, 8, 8, 8], fall=[8, 8, 6, 6], land=[12, 13, 14, 5], dead=8),
    "achraf": dict(file="achraf.png", index=3, idle=0, walk=[2, 7, 9, 7, 2, 7, 9, 7], run=[3, 8, 3, 8, 3, 8, 3, 8],
                   jump=[13, 15, 15, 15], fall=[15, 15, 13, 13], land=[14, 10, 12, 1], dead=15),
}

def cut_frames(path):
    im = Image.open(path).convert("RGBA")
    a = np.asarray(im)
    solid = a[..., 3] > 40
    lab, n = ndi.label(ndi.binary_dilation(solid, iterations=6))
    items = []
    for i, sl in enumerate(ndi.find_objects(lab)):
        mask = lab[sl] == i + 1
        if mask.sum() < 800: continue
        items.append((sl, i + 1, mask.sum()))
    items.sort(key=lambda t: -t[2])
    items = items[1:]                                  # the biggest one is the portrait
    items.sort(key=lambda t: (t[0][0].start // 250, t[0][1].start))    # rows, then left to right
    frames = []
    for sl, idx, _ in items:
        region = a[sl].copy()
        keep = (lab[sl] == idx)
        region[..., 3] = np.where(keep, region[..., 3], 0)
        frame = Image.fromarray(region, "RGBA")
        frames.append(frame.crop(frame.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox()))
    return frames

def place(frame, k, breathe=1.0, angle=0.0):
    """Scales a frame by k and puts it in a cell: feet on FEET_Y, centred sideways."""
    w, h = round(frame.width * k), round(frame.height * k * breathe)
    f = frame.resize((max(1, w), max(1, h)), Image.LANCZOS)
    if angle:
        f = f.rotate(angle, resample=Image.BICUBIC, expand=True)
    cell = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    x = (CELL - f.width) // 2
    y = FEET_Y - f.height
    cell.alpha_composite(f, (max(0, x), max(0, y)))
    return cell

def build(name, spec):
    frames = cut_frames(SRC / spec["file"])
    expected = 18 if name == "ihab" else 15 + 1
    assert len(frames) in (expected, 16, 18), (name, len(frames))
    k = STAND_H / frames[spec["idle"]].height
    sheet = Image.new("RGBA", (CELL * 8, CELL * 7), (0, 0, 0, 0))
    def put(row, col, cell): sheet.alpha_composite(cell, (col * CELL, row * CELL))
    idle = frames[spec["idle"]]
    for c in range(8):                                # idle: a slow breathing motion on the standing pose
        put(0, c, place(idle, k, 1.0 + 0.016 * math.sin(c / 8 * 2 * math.pi - math.pi / 2) / 2 + 0.008))
    for c, i in enumerate(spec["walk"]): put(1, c, place(frames[i], k))
    for c, i in enumerate(spec["run"]): put(2, c, place(frames[i], k))
    for c, i in enumerate(spec["jump"]): put(3, c, place(frames[i], k))
    for c, i in enumerate(spec["fall"]): put(4, c, place(frames[i], k))
    for c, i in enumerate(spec["land"]): put(5, c, place(frames[i], k))
    dead = frames[spec["dead"]]
    for c, ang in enumerate([0, 10, 25, 42, 58, 72, 84, 90]):      # tips over backwards, then stays down
        f = place(dead, k, angle=ang)
        if ang:                                       # keep the body on the ground line
            bb = f.getbbox()
            if bb:
                body = f.crop(bb)
                f = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
                f.alpha_composite(body, ((CELL - body.width) // 2, FEET_Y - body.height))
        put(6, c, f)
    sheet.save(OUT / f"player_{spec['index']}.png", optimize=True)
    return frames

if __name__ == "__main__":
    for name, spec in CHARACTERS.items():
        fr = build(name, spec)
        print(name, len(fr), "frames ->", f"player_{spec['index']}.png")
