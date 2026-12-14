"""Builds the game's character sheets  hero_ihab.png / hero_achraf.png / hero_aymen.png
from the two hand-made sprite sheets of every character.

  python make_hero_sheets.py <Character_Sprite_Sheets folder> <output textures folder> [EDSR_x2.pb]

Output sheet: 8 columns x 7 rows of 256 px cells (what Animation.h expects)
  row 0 idle (8)  1 walk (8)  2 run (8)  3 jump (4)  4 fall (4)  5 land (4)  6 death (8)
The feet of every frame stand on the line y = 213 inside the cell, the body on the cell's middle line (x = 128).
Frames are enlarged so that the standing figure is 187 px tall (as before), with the EDSR network when the model file
is given (needs opencv-contrib-python-headless 4.x), otherwise with Lanczos.
"""
import sys, os
import numpy as np, cv2
from PIL import Image

src, out = sys.argv[1:3]
model = sys.argv[3] if len(sys.argv) > 3 else None
sr = None
if model:
    sr = cv2.dnn_superres.DnnSuperResImpl_create(); sr.readModel(model); sr.setModel('edsr', 2)

CELL, FEET_Y, STAND_H = 256, 213, 187
CHARS = {'Character_1_Ihab': 'hero_ihab', 'Character_2_Achraf': 'hero_achraf', 'Character_3_Ayman': 'hero_aymen'}

def find_frames(path):
    im = np.array(Image.open(path).convert('RGBA'))
    a = im[..., 3]
    m = cv2.dilate((a > 30).astype(np.uint8), np.ones((9, 9), np.uint8))
    n, lab, st, _ = cv2.connectedComponentsWithStats(m, connectivity=8)
    boxes = [tuple(int(v) for v in st[i][:4]) for i in range(1, n) if st[i][4] >= 1500]
    boxes.sort(key=lambda b: b[1] + b[3] / 2)
    rows = []
    for b in boxes:
        cy = b[1] + b[3] / 2
        if rows and abs(cy - np.mean([r[1] + r[3] / 2 for r in rows[-1]])) < 90: rows[-1].append(b)
        else: rows.append([b])
    pitch = im.shape[1] / 8.0                      # the artist used 8 columns
    result = []
    for r in rows:
        r.sort()
        result.append([(im, b, (b[0] + b[2] / 2)) for b in r])
    return im, result, pitch

def cut(im, box, factor):
    x, y, w, h = box
    pad = 6
    x0, y0 = max(0, x - pad), max(0, y - pad)
    x1, y1 = min(im.shape[1], x + w + pad), min(im.shape[0], y + h + pad)
    rgba = im[y0:y1, x0:x1].copy()
    rgb = rgba[..., :3][..., ::-1].copy()      # BGR
    a = rgba[..., 3]
    a = np.where(a < 40, 0, a).astype(np.uint8)          # remove the faint grey fringe
    nh, nw = int(round(rgb.shape[0] * factor)), int(round(rgb.shape[1] * factor))
    if sr is not None:
        big = sr.upsample(rgb)
        rgb2 = cv2.resize(big, (nw, nh), interpolation=cv2.INTER_AREA if factor < 2 else cv2.INTER_CUBIC)
    else:
        rgb2 = cv2.resize(rgb, (nw, nh), interpolation=cv2.INTER_LANCZOS4)
    a2 = cv2.resize(a, (nw, nh), interpolation=cv2.INTER_CUBIC)
    # real bounding box of the visible figure, inside the padded crop
    ys, xs = np.where(a2 > 40)
    return rgb2, a2, (xs.min(), ys.min(), xs.max(), ys.max())

def place(sheet, col, row, rgb, a, bb, cx):
    # cx = horizontal anchor of the figure in the cut (bbox centre); feet = lowest visible pixel
    x_anchor = cx
    h, w = a.shape
    ox = int(round(CELL / 2 - x_anchor))
    oy = int(round(FEET_Y - bb[3]))
    X, Y = col * CELL + ox, row * CELL + oy
    for yy in range(h):
        ty = Y + yy
        if ty < row * CELL or ty >= (row + 1) * CELL: continue
        x0, x1 = max(0, -ox), min(w, CELL - ox)
        if x1 <= x0: continue
        sheet[ty, X + x0:X + x1, :3] = rgb[yy, x0:x1][:, ::-1]
        sheet[ty, X + x0:X + x1, 3] = a[yy, x0:x1]

os.makedirs(out, exist_ok=True)
for folder, name in CHARS.items():
    s1 = find_frames(os.path.join(src, folder, 'Idle_Walk_Run_JumpInPlace.png'))
    s2 = find_frames(os.path.join(src, folder, 'JumpForward_Falling_Landing_Death.png'))
    idle = s1[1][0]
    stand_h = np.mean([b[1][3] for b in idle])
    factor = STAND_H / stand_h
    picks = [  # (row of the output, frames: list of (sheet, row, index))
        (0, [(s1, 0, i) for i in (0, 1, 2, 3, 4, 5, 4, 3)]),
        (1, [(s1, 1, i) for i in range(8)]),
        (2, [(s1, 2, i) for i in range(8)]),
        (3, [(s2, 0, i) for i in (0, 1, 2, 3)]),
        (4, [(s2, 1, i) for i in range(4)]),
        (5, [(s2, 2, i) for i in range(4)]),
        (6, [(s2, 3, i) for i in range(8)]),
    ]
    sheet = np.zeros((7 * CELL, 8 * CELL, 4), np.uint8)
    cache = {}
    for orow, frames in picks:
        # one horizontal anchor per row: the median bbox centre, so legs swinging do not make the body jump
        for col, (sh, r, i) in enumerate(frames):
            im, rows, pitch = sh
            _, box, cx = rows[r][i]
            key = (id(im), r, i)
            if key not in cache: cache[key] = cut(im, box, factor)
            rgb, a, bb = cache[key]
            if orow == 6:                                  # lying on the ground: the middle of the body
                anchor = (bb[0] + bb[2]) / 2.0
            else:                                          # standing / moving: the head and shoulders stay still,
                top = a[bb[1]:bb[1] + max(8, int((bb[3] - bb[1]) * 0.4))]   # only the legs and arms swing
                xs = np.where(top > 40)[1]
                anchor = float(xs.mean())
            place(sheet, col, orow, rgb, a, bb, anchor)
    Image.fromarray(sheet, 'RGBA').save(os.path.join(out, name + '.png'))
    print(name, 'factor %.3f' % factor, flush=True)
