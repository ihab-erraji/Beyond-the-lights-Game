"""Builds the in-game art (Mode A and Mode B) from assets/art/source.png.
The picture has two halves: blue cave (top) and purple cave (bottom).
Run from the project root:  python tools/make_art_from_image.py   (needs numpy + Pillow)
Writes assets/textures/art_*.png : backgrounds, ceiling foregrounds, platforms (stone / wood), doors.
The main menu keeps the old procedural background on purpose."""
import random
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageEnhance

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "art" / "source.png"
OUT = ROOT / "assets" / "textures"
OUT.mkdir(parents=True, exist_ok=True)
src = Image.open(SRC).convert("RGB")
W, H = src.size

# --- find the divider line between the two halves (the brightest row near the middle)
rows = np.asarray(src).astype(np.float32).mean(axis=(1, 2))
mid = int(np.argmax(rows[H // 2 - 40:H // 2 + 40])) + H // 2 - 40
HALF = {"blue": src.crop((0, 0, W, mid - 2)), "purple": src.crop((0, mid + 3, W, H))}
GAME_H = 720

def lum(a): return a[..., 0] * .3 + a[..., 1] * .59 + a[..., 2] * .11

# ---------------------------------------------------------------- backgrounds + ceiling foreground
def backgrounds():
    for theme, half in HALF.items():
        k = GAME_H / half.height
        big = half.resize((round(half.width * k), GAME_H), Image.LANCZOS)
        # slightly calmer than the raw picture so platforms and the hero stay readable
        bg = big.filter(ImageFilter.GaussianBlur(1.1))
        bg = ImageEnhance.Brightness(bg).enhance(.8)
        bg.save(OUT / f"art_{theme}_bg.png", optimize=True)
        # ceiling: dark rock at the top of the picture becomes a see-through silhouette drawn in front of the hero
        top = np.asarray(big.crop((0, 0, big.width, 200))).astype(np.float32)
        a = np.clip((75 - lum(top)) / 45, 0, 1)
        fade = np.clip((190 - np.arange(200)) / 70, 0, 1)[:, None]
        a = a * fade * .92
        rgb = np.clip(top * .35, 0, 255)
        out = np.dstack([rgb, a * 255]).astype(np.uint8)
        Image.fromarray(out, "RGBA").save(OUT / f"art_{theme}_fg.png", optimize=True)

# ---------------------------------------------------------------- textures taken from the picture
def mirror4(im):
    w, h = im.size
    out = Image.new("RGB", (w * 2, h * 2))
    out.paste(im, (0, 0)); out.paste(im.transpose(Image.FLIP_LEFT_RIGHT), (w, 0))
    out.paste(im.transpose(Image.FLIP_TOP_BOTTOM), (0, h)); out.paste(im.transpose(Image.ROTATE_180), (w, h))
    return out

def scaled(im, k): return im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)

STONE = {"blue": mirror4(scaled(src.crop((678, 304, 746, 400)), 1.4)),
         "purple": mirror4(scaled(src.crop((690, 715, 775, 805)), 1.3))}
WOOD = src.crop((1425, 208, 1600, 246))

def mean_color(box, test):
    a = np.asarray(src.crop(box)).astype(np.float32)
    m = test(a)
    return tuple(int(v) for v in a[m].mean(axis=0)) if m.any() else (80, 170, 120)

MOSS = {"blue": mean_color((30, 296, 300, 330), lambda a: (a[..., 1] > 110) & (a[..., 1] > a[..., 2] * .8)),
        "purple": mean_color((1380, 690, 1660, 715), lambda a: (a[..., 0] > 90) & (a[..., 2] > 110))}

def tiled(tile, w, h, ox, oy):
    tw, th = tile.size
    out = Image.new("RGB", (w, h))
    for y in range(-(oy % th), h, th):
        for x in range(-(ox % tw), w, tw):
            out.paste(tile, (x, y))
    return out

def blend(im, color, t):
    return Image.blend(im, Image.new("RGB", im.size, color), t)

def glow_dot(im, x, y, r, color, strength=1.0):
    s = r * 2
    yy, xx = np.mgrid[0:s, 0:s]
    d = np.clip(1 - np.sqrt((xx - r) ** 2 + (yy - r) ** 2) / r, 0, 1) ** 2 * strength
    layer = Image.new("RGBA", (s, s), color + (0,))
    layer.putalpha(Image.fromarray((d * 255).astype(np.uint8), "L"))
    im.alpha_composite(layer, (int(x - r), int(y - r)))

def rim(im, color, dy=5, amount=.8, blur=2):
    a = im.getchannel("A")
    edge = ImageChops.subtract(a, ImageChops.offset(a, 0, dy)).filter(ImageFilter.GaussianBlur(blur))
    edge = ImageChops.multiply(edge, a).point(lambda v: int(v * amount))
    layer = Image.new("RGBA", im.size, color + (0,))
    layer.putalpha(edge)
    return Image.alpha_composite(im, layer)

def vine(d, x, y, length, color, rng, width=2):
    pts = [(x, y)]
    for i in range(int(length // 4)):
        x += rng.uniform(-2.5, 2.5); y += 4; pts.append((x, y))
    d.line(pts, fill=color, width=width)
    for px, py in pts[2::3]:
        d.ellipse([px - 2, py - 1, px + 3, py + 2], fill=color)

# kind -> (texture, tint colour, tint strength, brightness, top light colour)
STYLES = {
    "solid": ("stone_blue", (60, 120, 130), .10, 1.05, None),
    "blue": ("stone_blue", (60, 150, 220), .32, 1.35, (130, 235, 255)),
    "purple": ("stone_purple", (150, 80, 210), .22, 1.45, (235, 160, 255)),
    "crumble": ("stone_blue", (125, 100, 85), .55, 1.15, (190, 165, 130)),
    "move": ("wood", (0, 0, 0), 0, 1.15, (240, 205, 130)),
    "move_blue": ("wood", (60, 130, 210), .30, 1.2, (240, 215, 150)),
    "move_purple": ("wood", (140, 70, 200), .30, 1.2, (240, 215, 150)),
}

def platforms():
    wanted = set()
    for level in (ROOT / "assets" / "levels").glob("*.txt"):
        for line in level.read_text().splitlines():
            p = line.split()
            if p and p[0] in ("solid", "blue", "purple", "crumble", "move"):
                kind = p[0]
                if kind == "move":
                    kind = f"move_{p[8]}" if len(p) > 8 else "move"
                wanted.add((kind, int(p[3]), int(p[4])))
    pad = 24
    for kind, w, h in sorted(wanted):
        tex, tint, strength, bright, top = STYLES[kind]
        rng = random.Random(f"art{kind}{w}x{h}")
        cw, ch = w + pad * 2, h + pad * 2
        mask = Image.new("L", (cw, ch), 0)
        poly = []
        for x in range(0, w + 1, 12): poly.append((pad + x, pad + rng.uniform(-3, 2)))
        for y in range(10, h, 16): poly.append((pad + w + rng.uniform(-3, 5), pad + y))
        for x in range(w, -1, -16): poly.append((pad + x, pad + h + rng.uniform(-3, 10 if h < 60 else 4)))
        for y in range(h - 6, 0, -16): poly.append((pad + rng.uniform(-5, 3), pad + y))
        ImageDraw.Draw(mask).polygon(poly, fill=255)
        mask = mask.filter(ImageFilter.GaussianBlur(.8))

        if tex == "wood":      # planks: stretch the strip to the platform height, repeat sideways (mirrored = seamless)
            strip = WOOD.resize((WOOD.width, h + 6), Image.LANCZOS)
            tile = Image.new("RGB", (strip.width * 2, strip.height))
            tile.paste(strip, (0, 0)); tile.paste(strip.transpose(Image.FLIP_LEFT_RIGHT), (strip.width, 0))
            fill = tiled(tile, cw, ch, rng.randrange(400), -pad + 3)
        else:
            fill = tiled(STONE["blue" if tex == "stone_blue" else "purple"], cw, ch, rng.randrange(400), rng.randrange(400))
        if strength: fill = blend(fill, tint, strength)
        fill = ImageEnhance.Brightness(fill).enhance(bright)
        if kind == "crumble": fill = ImageEnhance.Color(fill).enhance(.55)
        # light falls from above: top lighter, bottom darker
        a = np.asarray(fill).astype(np.float32)
        grad = np.linspace(1.12, .72, ch)[:, None, None]
        im = Image.fromarray(np.clip(a * grad, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
        # dark inner edge so every platform has a clear outline against the picture behind it
        edge = ImageChops.subtract(mask, mask.filter(ImageFilter.MinFilter(5))).filter(ImageFilter.GaussianBlur(1.2))
        dark = Image.new("RGBA", im.size, (4, 8, 16, 0)); dark.putalpha(edge.point(lambda v: int(v * .9)))
        im = Image.alpha_composite(im, dark)
        im.putalpha(mask)
        d = ImageDraw.Draw(im)
        if kind == "crumble":
            for _ in range(max(1, w // 28)):
                x, y = rng.uniform(pad + 6, pad + w - 6), pad + 4
                pts = [(x, y)]
                while y < pad + h - 4:
                    x += rng.uniform(-8, 8); y += rng.uniform(4, 9); pts.append((x, y))
                d.line(pts, fill=(20, 12, 12, 255), width=2)
        if top:
            im = rim(im, top, 12, .9, 2)
        d = ImageDraw.Draw(im)
        world = "purple" if kind in ("purple", "move_purple") else "blue"
        if kind in ("solid", "crumble"):        # moss cap taken from the picture's own colours
            mc = MOSS[world] if kind == "solid" else (120, 125, 85)
            for x in range(pad, pad + w, 3):
                hgt = rng.uniform(2, 7)
                d.line([(x, pad + 4), (x + rng.uniform(-3, 3), pad + 1 - hgt)], fill=mc + (240,), width=2)
            for x in range(pad, pad + w, 14):
                d.ellipse([x - 5, pad - 2, x + 9, pad + 8], fill=tuple(int(c * .8) for c in mc) + (220,))
        elif top:
            for x in range(pad, pad + w, 5):
                d.line([(x, pad + 3), (x + rng.uniform(-3, 3), pad - rng.uniform(1, 6))], fill=top + (200,), width=2)
        for _ in range(max(1, w // 70)):
            vine(d, rng.uniform(pad + 8, pad + w - 8), pad + h - 4, rng.uniform(8, pad - 2), MOSS[world] + (170,), rng, 2)
        if kind in ("blue", "purple") or kind.startswith("move_"):
            for x in range(pad + 18, pad + w - 10, 36):
                glow_dot(im, x, pad + h / 2, 11, top, .85)
        im.save(OUT / f"art_platform_{kind}_{w}x{h}.png", optimize=True)

# ---------------------------------------------------------------- doors: carved stone with the glowing spiral rune of the picture
def doors():
    rune = src.crop((775, 308, 835, 368))
    ra = np.asarray(rune).astype(np.float32)
    glow = np.clip((ra[..., 2] - 150) / 90, 0, 1) * np.clip((lum(ra) - 70) / 60, 0, 1)   # only the bright blue line
    for name, world in (("art_door", "blue"), ("art_door_purple", "purple")):
        w, h = 40, 200
        rng = random.Random(name)
        fill = tiled(STONE[world], w, h, rng.randrange(300), rng.randrange(300))
        fill = ImageEnhance.Brightness(fill).enhance(1.6)
        a = np.asarray(fill).astype(np.float32) * np.linspace(1.1, .75, h)[:, None, None]
        im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
        d = ImageDraw.Draw(im)
        d.rectangle([0, 0, w - 1, h - 1], outline=(6, 10, 20, 255), width=3)
        for y in (50, 100, 150): d.line([(3, y), (w - 4, y)], fill=(6, 10, 20, 200), width=2)
        col = (110, 215, 255) if world == "blue" else (235, 140, 255)
        rg = np.zeros((60, 60, 4), np.float32)
        rg[..., :3] = np.array(col, np.float32)
        rg[..., 3] = glow * 255
        rl = Image.fromarray(rg.astype(np.uint8), "RGBA").resize((36, 36), Image.LANCZOS)
        glow_dot(im, w / 2, 100, 30, col, .9)
        im.alpha_composite(rl, (w // 2 - 18, 82))
        im.save(OUT / f"{name}.png", optimize=True)

if __name__ == "__main__":
    backgrounds(); platforms(); doors()
    print("done:", len(list(OUT.glob("art_*.png"))), "art textures")
