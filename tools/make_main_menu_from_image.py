"""Builds the main-menu picture  assets/textures/menu_bg.png  (1280x720)  from  assets/art/main_menu.png  (1344x756).
The four button labels (Play / Characters / Settings / Exit) are erased from the picture, because the game writes them itself
(so they follow the language). The icons, frames and the title "BELOW THE LIGHTS" stay in the picture.
Run from the project root:  python3 tools/make_main_menu_from_image.py   (needs numpy, Pillow)
The four buttons are at these places of the 1280x720 screen (used in src/Game.cpp, MenuButtons):
  Play 512,336  Characters 512,414  Settings 512,492  Exit 512,571   (each 257 x 65)"""
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "art" / "main_menu.png"
OUT = ROOT / "assets" / "textures" / "menu_bg.png"

# label areas inside the four buttons, in picture pixels: (y0, y1, x0, x1)  (the exit icon reaches x = 626, "Characters" ends near x = 762)
LABELS = [(367, 412, 628, 752), (448, 490, 628, 772), (535, 574, 628, 752), (618, 651, 633, 752)]

def fill_between(a, y0, y1, X0, X1, feather=5):
    """Replaces a[y0:y1, X0:X1] with a horizontal blend between the pixels left and right of it (the button is smooth there)."""
    L = a[y0:y1, X0 - 4:X0 - 1].mean(axis=1)
    R = a[y0:y1, X1 + 1:X1 + 4].mean(axis=1)
    t = np.linspace(0, 1, X1 - X0)[None, :, None]
    new = L[:, None, :] * (1 - t) + R[:, None, :] * t
    m = np.ones((y1 - y0, X1 - X0), np.float32)
    ramp = np.linspace(0, 1, feather)
    m[:feather] *= ramp[:, None]; m[-feather:] *= ramp[::-1][:, None]
    m = m[..., None]
    a[y0:y1, X0:X1] = new * m + a[y0:y1, X0:X1] * (1 - m)

def main():
    src = Image.open(SRC).convert("RGB")
    assert src.size == (1344, 756), src.size
    a = np.asarray(src).astype(np.float32)
    for y0, y1, x0, x1 in LABELS:
        fill_between(a, y0, y1, x0, x1)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB").resize((1280, 720), Image.LANCZOS)
    im.save(OUT, optimize=True)
    print("saved", OUT)

if __name__ == "__main__":
    main()
