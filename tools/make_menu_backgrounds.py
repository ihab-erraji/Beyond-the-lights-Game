"""Converts the two menu pictures to the 1280x720 PNGs the game loads.
usage: python3 tools/make_menu_backgrounds.py <settings_picture> <characters_picture>"""
import sys
from PIL import Image
if len(sys.argv) != 3:
    sys.exit(__doc__)
for src, name in ((sys.argv[1], "menu_bg_settings"), (sys.argv[2], "menu_bg_characters")):
    Image.open(src).convert("RGB").resize((1280, 720), Image.LANCZOS).save(f"assets/textures/{name}.png", optimize=True)
