"""Builds the main-menu pictures from assets/art/main_menu.png (1672x941).
  menu_bg.png       the picture with the four button labels erased (the game writes them itself, so they can be translated)
  menu_bg_mode.png  the same four buttons with icons and labels erased (Play > CONTINUE / MODE A / MODE B / BACK)
Run from the project root:  python3 tools/make_main_menu_from_image.py   (needs numpy, scipy, Pillow)"""
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "art" / "main_menu.png"
OUT = ROOT / "assets" / "textures"

# label areas inside the four buttons, in picture pixels (y0, y1); the icon sits left of x = 772
LABELS = [(322, 402), (442, 498), (550, 610), (657, 712)]
LABEL_X = (772, 996)
# icon + label areas (a little taller, so no trace of the icons stays)
ICONS_AND_LABELS = [(316, 408), (436, 504), (544, 614), (650, 718)]
ICON_X = 690

def fill_between(a, x0, x1, y0, y1, left, right, feather=0):
    """Replaces a[y0:y1, x0:x1] by a horizontal blend between the pixel column `left` and the pixel column `right`."""
    L = a[y0:y1, left - 2:left + 1].mean(axis=1)
    R = a[y0:y1, right:right + 3].mean(axis=1)
    t = np.linspace(0, 1, x1 - x0)[None, :, None]
    new = L[:, None, :] * (1 - t) + R[:, None, :] * t
    if feather:
        m = np.ones((y1 - y0, x1 - x0), np.float32)
        ramp = np.linspace(0, 1, feather)
        m[:feather] *= ramp[:, None]; m[-feather:] *= ramp[::-1][:, None]
        m = m[..., None]
        new = new * m + a[y0:y1, x0:x1] * (1 - m)
    a[y0:y1, x0:x1] = new

def main():
    src = Image.open(SRC).convert("RGB")
    assert src.size == (1672, 941), src.size
    a = np.asarray(src).astype(np.float32)

    full = a.copy()
    for y0, y1 in LABELS:
        fill_between(full, LABEL_X[0], LABEL_X[1], y0, y1, LABEL_X[0] - 6, LABEL_X[1] + 2, feather=6)

    mode = a.copy()
    for y0, y1 in ICONS_AND_LABELS:
        fill_between(mode, ICON_X, LABEL_X[1], y0, y1, ICON_X - 6, LABEL_X[1] + 2, feather=8)

    for name, arr in (("menu_bg", full), ("menu_bg_mode", mode)):
        im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB").resize((1280, 720), Image.LANCZOS)
        im.save(OUT / f"{name}.png", optimize=True)
    print("done")

if __name__ == "__main__":
    main()
