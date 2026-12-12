"""Generates every texture of BELOW THE LIGHT from code (original art, no external assets).
Run from the project root:  python tools/make_assets.py   (needs numpy + Pillow)"""
import math, random
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "textures"
OUT.mkdir(parents=True, exist_ok=True)

THEMES = {
    "blue":   dict(top=(8,18,38), mid=(38,82,122), bot=(8,20,34), far=(30,66,100), midc=(18,42,68),
                   near=(9,22,38), glow=(110,225,235), rock=(30,48,66), moss=(70,170,150), light=(190,235,255)),
    "purple": dict(top=(20,8,40), mid=(86,52,132), bot=(24,10,42), far=(68,42,108), midc=(42,24,74),
                   near=(22,11,40), glow=(220,140,255), rock=(52,34,72), moss=(170,100,210), light=(225,190,255)),
}

def noise(w, h, scale, seed, tile_x=False):
    r = np.random.default_rng(seed)
    gw, gh = max(2, w // scale), max(2, h // scale)
    g = r.random((gh, gw)).astype(np.float32)
    if tile_x:
        g = np.concatenate([g, g, g], axis=1)
        im = Image.fromarray(g, "F").resize((w * 3, h), Image.BICUBIC)
        return np.asarray(im)[:, w:w * 2]
    return np.asarray(Image.fromarray(g, "F").resize((w, h), Image.BICUBIC))

def fbm(w, h, seed, base=128, tile_x=False):
    out, amp, total = 0, 1.0, 0
    for i in range(5):
        out = out + noise(w, h, max(2, base >> i), seed + i, tile_x) * amp
        total += amp
        amp *= 0.55
    return np.clip(out / total, 0, 1)

def painted(mask, color, seed, strength=0.55, base=96, tile_x=False):
    """Fill a mask with a colour that has brush-like variation and a soft top light."""
    w, h = mask.size
    n = fbm(w, h, seed, base, tile_x)
    n2 = fbm(w, h, seed + 50, 28, tile_x)
    shade = 1.0 + (n - 0.5) * strength * 2 + (n2 - 0.5) * strength
    rgb = np.clip(np.array(color, np.float32)[None, None, :] * shade[..., None], 0, 255)
    im = Image.fromarray(rgb.astype(np.uint8), "RGB").convert("RGBA")
    im.putalpha(mask)
    return im

def rim(im, color, dy=5, amount=0.8, blur=2):
    """Light the upper edges of a shape (as if lit from the cave opening)."""
    a = im.getchannel("A")
    edge = ImageChops.subtract(a, ImageChops.offset(a, 0, dy)).filter(ImageFilter.GaussianBlur(blur))
    edge = ImageChops.multiply(edge, a).point(lambda v: int(v * amount))
    layer = Image.new("RGBA", im.size, color + (0,))
    layer.putalpha(edge)
    return Image.alpha_composite(im, layer)

def glow_dot(canvas, x, y, radius, color, strength=1.0):
    s = radius * 2
    yy, xx = np.mgrid[0:s, 0:s]
    d = np.sqrt((xx - radius) ** 2 + (yy - radius) ** 2) / radius
    a = (np.clip(1 - d, 0, 1) ** 2 * 255 * strength).astype(np.uint8)
    g = Image.new("RGBA", (s, s), color + (0,))
    g.putalpha(Image.fromarray(a, "L"))
    canvas.alpha_composite(g, (max(0, int(x - radius)), max(0, int(y - radius))),
                           (max(0, int(radius - x)), max(0, int(radius - y))))

def mushroom(im, x, y, s, th, rng):
    glow_dot(im, x, y - s, int(s * 2.4), th["glow"], 0.45)
    d = ImageDraw.Draw(im)
    d.line([(x, y), (x + rng.uniform(-3, 3), y - s)], fill=(190, 210, 225, 220), width=max(2, int(s / 7)))
    d.pieslice([x - s * .65, y - s * 1.4, x + s * .65, y - s * .55], 180, 360, fill=th["glow"] + (235,))
    d.ellipse([x - s * .3, y - s * 1.28, x - s * .08, y - s * 1.12], fill=(255, 255, 255, 220))

def crystal(im, x, y, s, th, rng, up=True):
    sign = -1 if up else 1
    glow_dot(im, x, y + sign * s * .5, int(s * 1.5), th["glow"], 0.4)
    d = ImageDraw.Draw(im)
    for _ in range(4):
        bx, h, w, lean = x + rng.uniform(-s * .3, s * .3), s * rng.uniform(.5, 1.2), s * rng.uniform(.1, .18), rng.uniform(-s * .3, s * .3)
        tip = (bx + lean, y + sign * h)
        mid = (bx + lean * .7, y + sign * h * .75)
        d.polygon([(bx - w, y), (mid[0] - w, mid[1]), tip, (mid[0], mid[1])], fill=th["glow"] + (210,))
        d.polygon([(bx + w, y), (mid[0] + w, mid[1]), tip, (mid[0], mid[1]), (bx, y)], fill=th["moss"] + (220,))
        d.line([(bx, y), mid, tip], fill=(240, 250, 255, 200), width=1)

def vine(d, x, y, length, color, rng, width=3):
    pts, ph = [], rng.uniform(0, 6)
    for i in range(0, int(length), 6):
        pts.append((x + math.sin(i * .035 + ph) * 8, y + i))
    if len(pts) > 1:
        d.line(pts, fill=color, width=width, joint="curve")
        for p in pts[3::4]:
            d.ellipse([p[0] - 4, p[1] - 2, p[0] + 2, p[1] + 3], fill=color)

W, H = 1600, 720

def cave_edge(seed, base, amp, spikes, ceiling):
    """Polygon for a ceiling or floor silhouette that repeats horizontally."""
    rng = random.Random(seed)
    n = fbm(W, 8, seed, 160, tile_x=True)[0]
    ys = base + (n - .5) * amp * 2
    for _ in range(spikes):
        cx, wd, ln = rng.randrange(W), rng.randint(14, 55), rng.uniform(30, 170)
        for dx in range(-wd, wd + 1):
            ys[(cx + dx) % W] += (1 if ceiling else -1) * ln * (1 - abs(dx) / wd) ** 1.7
    edge = -10 if ceiling else H + 10
    return [(0, edge)] + [(x, float(ys[x])) for x in range(W)] + [(W - 1, edge)], ys

def background(name, th):
    # 1) sky: soft gradient with a bright heart
    t = np.linspace(0, 1, H)[:, None]
    top, mid, bot = (np.array(th[k], np.float32) for k in ("top", "mid", "bot"))
    col = np.where(t < .5, top + (mid - top) * (t * 2), mid + (bot - mid) * ((t - .5) * 2))
    arr = np.repeat(col[:, None, :], W, axis=1)
    arr *= (1 + (fbm(W, H, 3, 220, True) - .5) * .7)[..., None]
    sky = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8)).convert("RGBA")
    for gx, gy, r in ((380, 270, 330), (1150, 330, 260)):
        glow_dot(sky, gx, gy, r, th["light"], .22)
    sky.save(OUT / f"{name}_sky.png")

    # 2..4) rock layers, farthest first
    layers = [("far", th["far"], 90, 640, 1.8, 11), ("mid", th["midc"], 60, 670, .5, 23), ("near", th["near"], 20, 705, 0, 37)]
    for lname, color, cbase, fbase, blur, seed in layers:
        rng = random.Random(seed + len(name))
        mask = Image.new("L", (W, H), 0)
        d = ImageDraw.Draw(mask)
        cpoly, cy = cave_edge(seed, cbase, 55, 22 if lname != "near" else 12, True)
        fpoly, fy = cave_edge(seed + 1, fbase, 45, 12 if lname != "near" else 6, False)
        d.polygon(cpoly, fill=255)
        d.polygon(fpoly, fill=255)
        if lname != "near":          # twisted rock pillars
            for cx in ((260, 900, 1390) if lname == "far" else (620, 1500)):
                left, right = [], []
                for y in range(0, H + 40, 40):
                    wd = 26 + 70 * abs(y / H - .5) ** 1.5 * 2 + rng.uniform(-10, 10)
                    x = cx + math.sin(y * .011 + cx) * 30
                    left.append((x - wd, y)); right.append((x + wd, y))
                d.polygon(left + right[::-1], fill=255)
        im = painted(mask, color, seed, .5, 90, True)
        im = rim(im, th["glow"], 7, {"far": .25, "mid": .3, "near": .18}[lname], 3)
        d = ImageDraw.Draw(im)
        for _ in range(34):          # hanging roots
            x = rng.randrange(20, W - 20)
            vine(d, x, cy[x] - 12, rng.uniform(30, 150), color + (255,), rng, rng.randint(2, 4))
        if lname != "far":
            for _ in range(26 if lname == "mid" else 16):
                x = rng.randrange(60, W - 60)
                if rng.random() < .55:
                    mushroom(im, x, fy[x] + 6, rng.uniform(12, 30), th, rng)
                else:
                    crystal(im, x, fy[x] + 8, rng.uniform(22, 55), th, rng)
        if blur:
            im = im.filter(ImageFilter.GaussianBlur(blur))
        im.save(OUT / f"{name}_{lname}.png")

def platforms():
    """Bake one irregular, painted rock image for every platform size used by the levels."""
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
    styles = {
        "solid": ((34, 52, 70), (80, 185, 160)), "blue": ((38, 100, 150), (130, 235, 255)),
        "purple": ((104, 56, 148), (235, 160, 255)), "crumble": ((98, 80, 74), (190, 165, 130)),
        "move": ((66, 76, 94), (240, 205, 130)), "move_blue": ((38, 100, 150), (240, 215, 150)),
        "move_purple": ((104, 56, 148), (240, 215, 150)),
    }
    for kind, w, h in sorted(wanted):
        rock, top = styles[kind]
        rng = random.Random(f"{kind}{w}x{h}")
        cw, ch = w + pad * 2, h + pad * 2
        mask = Image.new("L", (cw, ch), 0)
        poly = []
        for x in range(0, w + 1, 12):
            poly.append((pad + x, pad + rng.uniform(-3, 2)))
        for y in range(10, h, 16):
            poly.append((pad + w + rng.uniform(-3, 5), pad + y))
        for x in range(w, -1, -16):
            poly.append((pad + x, pad + h + rng.uniform(-3, 10 if h < 60 else 4)))
        for y in range(h - 6, 0, -16):
            poly.append((pad + rng.uniform(-5, 3), pad + y))
        ImageDraw.Draw(mask).polygon(poly, fill=255)
        mask = mask.filter(ImageFilter.GaussianBlur(.8))
        im = painted(mask, rock, rng.randrange(9999), .7, 64)
        d = ImageDraw.Draw(im)
        for _ in range(w * h // 1800):   # stones
            x, y = rng.uniform(pad + 8, pad + w - 8), rng.uniform(pad + 14, pad + h - 6)
            rx, ry = rng.uniform(7, 18), rng.uniform(5, 11)
            d.arc([x - rx, y - ry, x + rx, y + ry], 20, 170, fill=tuple(int(c * .45) for c in rock) + (255,), width=2)
            d.arc([x - rx, y - ry, x + rx, y + ry], 200, 330, fill=tuple(min(255, int(c * 1.5)) for c in rock) + (200,), width=1)
        im.putalpha(mask)
        im = rim(im, top, 12, .95, 2)
        d = ImageDraw.Draw(im)
        for x in range(pad, pad + w, 4):  # moss / grass blades
            d.line([(x, pad + 3), (x + rng.uniform(-4, 4), pad - rng.uniform(1, 8))], fill=top + (230,), width=2)
        for _ in range(max(1, w // 60)):
            vine(d, rng.uniform(pad + 8, pad + w - 8), pad + h - 4, rng.uniform(8, pad - 2), top + (150,), rng, 2)
        if kind == "crumble":
            for _ in range(w // 28):
                x, y = rng.uniform(pad + 6, pad + w - 6), pad + 4
                pts = [(x, y)]
                while y < pad + h - 4:
                    x += rng.uniform(-8, 8); y += rng.uniform(4, 9); pts.append((x, y))
                d.line(pts, fill=(25, 15, 15, 255), width=2)
        if kind.startswith("move"):
            for x in range(pad + 18, pad + w - 10, 36):
                glow_dot(im, x, pad + h / 2, 11, top, .9)
        im.save(OUT / f"platform_{kind}_{w}x{h}.png")

CELL = 96

def spirit(pose, i, n):
    """One animation frame of the light spirit (original character: a lantern-drop with leaf antennae)."""
    S = 4
    im = Image.new("RGBA", (CELL * S, CELL * S), (0, 0, 0, 0))
    ph = i / n * math.tau
    sx = sy = 1.0; bob = lean = 0.0; leg = (0, 0); lift = (0, 0); tail = math.sin(ph) * 3; blink = False; fade = 1.0
    if pose == "idle":
        bob = math.sin(ph) * 2; sy = 1 + math.sin(ph) * .025; blink = i == n - 2
    elif pose == "walk":
        leg = (math.sin(ph) * 8, -math.sin(ph) * 8); lift = (max(0, math.cos(ph)) * 4, max(0, -math.cos(ph)) * 4)
        bob = -abs(math.sin(ph)) * 2; lean = 3
    elif pose == "run":
        leg = (math.sin(ph) * 14, -math.sin(ph) * 14); lift = (max(0, math.cos(ph)) * 9, max(0, -math.cos(ph)) * 9)
        bob = -abs(math.sin(ph)) * 5; lean = 10; tail = -6 + math.sin(ph * 2) * 4
    elif pose == "jump":
        sy = 1.12 - i * .02; sx = .9; lean = 3; leg = (-5, 3); lift = (10, 5); tail = 12
    elif pose == "fall":
        sy = 1.06; sx = .95; leg = (5, -5); lift = (3, 6); tail = -16 + math.sin(ph) * 4
    elif pose == "land":
        k = [1.0, .75, .4, .12][i]; sy = 1 - .32 * k; sx = 1 + .28 * k; leg = (6 * k, -6 * k)
    elif pose == "death":
        t = i / (n - 1); fade = max(0, 1 - t * 1.15); sx = 1 + t * .5; sy = 1 - t * .35; blink = i > 1

    def P(x, y): return (x * S, y * S)
    def E(d, cx, cy, rx, ry, c): d.ellipse([P(cx - rx, cy - ry), P(cx + rx, cy + ry)], fill=c)
    ground = 80
    cx = 48
    body_h = 24 * sy
    by = ground - 8 - body_h * .65 + bob
    hx, hy = cx + lean, by - 24 * sy

    halo = Image.new("RGBA", im.size, (0, 0, 0, 0))
    glow_dot(halo, cx * S, (by - 10) * S, 42 * S, (120, 220, 255), .55 * (fade if pose == "death" else 1))
    d = ImageDraw.Draw(im)
    if fade > 0:
        # flowing wisp tail
        d.polygon([P(cx - 6, by - 2), P(cx - 22, by + 2 - tail * .4), P(cx - 34, by - tail), P(cx - 20, by + 10 - tail * .3), P(cx - 5, by + 9)], fill=(120, 205, 240, 200))
        for k in (0, 1):  # legs
            fx = cx + (-6 if k == 0 else 6) + leg[k]
            fy = ground - lift[k]
            d.line([P(cx + (-5 if k == 0 else 5), by + body_h * .4), P(fx, fy - 2)], fill=(150, 190, 235, 255) if k == 0 else (200, 230, 255, 255), width=6 * S)
            E(d, fx + 2, fy - 2, 5, 3, (205, 235, 255, 255))
        E(d, cx + lean * .4, by, 12 * sx, body_h * .62, (178, 214, 245, 255))
        E(d, cx + lean * .4 + 2, by + 2, 8 * sx, body_h * .45, (232, 247, 255, 255))
        sway = math.sin(ph + 1) * 2 - lean * .7
        for ex, ey in ((-13, -24), (7, -28)):  # two leaf antennae
            tip = (hx + ex * 1.35 + sway, hy + ey + tail * .25)
            d.polygon([P(hx + ex * .25 - 5, hy - 12), P((hx + ex * .25 + tip[0]) / 2 - 7, (hy - 12 + tip[1]) / 2), P(*tip),
                       P((hx + ex * .25 + tip[0]) / 2 + 3, (hy - 12 + tip[1]) / 2 + 2), P(hx + ex * .25 + 5, hy - 11)], fill=(150, 225, 245, 255))
            E(d, tip[0], tip[1], 2.6, 2.6, (245, 255, 255, 255))
        E(d, hx, hy, 18 * sx, 16 * sy, (196, 226, 250, 255))
        E(d, hx + 2, hy + 1, 15 * sx, 13 * sy, (240, 250, 255, 255))
        for ex in (1, 12):
            if blink:
                d.line([P(hx + ex - 3, hy + 1), P(hx + ex + 3, hy + 1)], fill=(40, 90, 140, 255), width=2 * S)
            else:
                E(d, hx + ex, hy + 1, 4, 6, (20, 70, 130, 255))
                E(d, hx + ex, hy + 2, 3, 4.6, (60, 205, 255, 255))
                E(d, hx + ex + 1, hy - 1, 1.3, 1.8, (255, 255, 255, 255))
    if fade < 1:
        im.putalpha(im.getchannel("A").point(lambda v: int(v * fade)))
    out = Image.alpha_composite(halo, im)
    if pose == "death":  # sparks bursting outwards
        t = i / (n - 1); rng = random.Random(5)
        for _ in range(26):
            a, r = rng.uniform(0, math.tau), rng.uniform(10, 42) * t
            glow_dot(out, (cx + math.cos(a) * r) * S, (by - 10 + math.sin(a) * r) * S, int(5 * S), (170, 240, 255), max(0, 1 - t * .8))
    return out.resize((CELL, CELL), Image.LANCZOS)

ANIMS = [("idle", 8), ("walk", 8), ("run", 8), ("jump", 4), ("fall", 4), ("land", 4), ("death", 8)]

def player_sheet():
    sheet = Image.new("RGBA", (CELL * 8, CELL * len(ANIMS)), (0, 0, 0, 0))
    for row, (pose, n) in enumerate(ANIMS):
        for i in range(n):
            sheet.alpha_composite(spirit(pose, i, n), (i * CELL, row * CELL))
    sheet.save(OUT / "player.png")

def props():
    g = Image.new("RGBA", (128, 128), (0, 0, 0, 0)); glow_dot(g, 64, 64, 64, (255, 255, 255), 1); g.save(OUT / "glow.png")
    # light shaft
    w, h = 300, 720
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    half = 35 + yy / h * 100
    a = np.clip(1 - np.abs(xx - w / 2) / half, 0, 1) ** 1.2 * (1 - yy / h) ** .6
    a *= .65 + .7 * noise(w, 4, 18, 7)[0][None, :]
    ray = Image.new("RGBA", (w, h), (255, 255, 255, 0))
    ray.putalpha(Image.fromarray((np.clip(a, 0, 1) * 150).astype(np.uint8), "L")); ray.save(OUT / "ray.png")
    # waterfall (repeats vertically)
    n = np.asarray(Image.fromarray(np.random.default_rng(9).random((8, 48)).astype(np.float32), "F").resize((96, 256), Image.BICUBIC))
    yy, xx = np.mgrid[0:256, 0:96]
    a = np.clip(n * (.8 + .2 * np.sin(yy / 256 * math.tau * 3 + xx * .4)), 0, 1) * np.clip(1 - np.abs(xx - 48) / 48, 0, 1) ** .5
    wf = Image.new("RGBA", (96, 256), (175, 230, 255, 0)); wf.putalpha(Image.fromarray((a * 170).astype(np.uint8), "L")); wf.save(OUT / "waterfall.png")
    # key
    k = Image.new("RGBA", (64, 64), (0, 0, 0, 0)); glow_dot(k, 32, 32, 32, (255, 210, 110), .8); d = ImageDraw.Draw(k)
    d.ellipse([22, 9, 42, 29], outline=(255, 228, 140, 255), width=5)
    d.line([(32, 28), (32, 54)], fill=(255, 228, 140, 255), width=5)
    for y in (43, 51): d.line([(32, y), (42, y)], fill=(255, 228, 140, 255), width=4)
    k.save(OUT / "key.png")
    # ancient doors (neutral and purple-only)
    for name, rune in (("door", (255, 205, 110)), ("door_purple", (225, 145, 255))):
        m = Image.new("L", (40, 200), 0); ImageDraw.Draw(m).rounded_rectangle([1, 0, 38, 199], 12, fill=255)
        door = rim(painted(m, (66, 56, 64), 77, .6, 40), (170, 150, 140), 8, .7)
        d = ImageDraw.Draw(door)
        for y in (35, 100, 165):
            glow_dot(door, 20, y, 19, rune, .75)
            d.polygon([(20, y - 13), (29, y), (20, y + 13), (11, y)], outline=rune + (255,), width=2)
            d.ellipse([18, y - 2, 22, y + 2], fill=(255, 255, 240, 255))
        door.save(OUT / f"{name}.png")
    # crystal spikes (tile horizontally)
    sp = Image.new("RGBA", (80, 48), (0, 0, 0, 0)); d = ImageDraw.Draw(sp)
    for x, top in ((10, 16), (27, 4), (45, 20), (64, 9)):
        glow_dot(sp, x, top + 8, 12, (255, 90, 150), .7)
        d.polygon([(x - 9, 48), (x, top), (x, 48)], fill=(255, 130, 180, 255))
        d.polygon([(x, top), (x + 9, 48), (x, 48)], fill=(150, 45, 110, 255))
    sp.save(OUT / "spikes.png")
    # checkpoint flower: frame 0 closed, frame 1 lit
    cp = Image.new("RGBA", (160, 96), (0, 0, 0, 0))
    for f in (0, 1):
        im = Image.new("RGBA", (80, 96), (0, 0, 0, 0))
        col = (130, 245, 220) if f else (80, 110, 130)
        if f: glow_dot(im, 40, 34, 38, col, .8)
        d = ImageDraw.Draw(im)
        d.line([(40, 95), (36, 66), (40, 42)], fill=(60, 120, 110, 255), width=4)
        for dx in (-17, 17, 0):
            spread = dx * (1 if f else .35)
            d.polygon([(40, 48), (40 + spread - 8, 32), (40 + spread, 14 if dx == 0 else 21), (40 + spread + 8, 32)], fill=col + (240,))
        d.ellipse([35, 34, 45, 46], fill=(255, 255, 230, 255) if f else (120, 140, 150, 255))
        cp.alpha_composite(im, (80 * f, 0))
    cp.save(OUT / "checkpoint.png")
    # exit portal
    po = Image.new("RGBA", (160, 200), (0, 0, 0, 0))
    glow_dot(po, 80, 105, 80, (255, 235, 180), .9)
    d = ImageDraw.Draw(po); rng = random.Random(4)
    d.ellipse([48, 48, 112, 168], fill=(255, 245, 210, 235))
    for r in range(5):
        d.arc([40 - r * 3, 38 - r * 4, 120 + r * 3, 180 + r * 3], rng.randint(0, 200), rng.randint(230, 360), fill=(255, 214, 140, 230), width=3)
    for _ in range(16):
        a = rng.uniform(0, math.tau); x, y = 80 + math.cos(a) * 42, 108 + math.sin(a) * 72
        d.line([(x, y), (x + math.cos(a + .8) * 20, y + math.sin(a + .8) * 20)], fill=(75, 55, 60, 255), width=5)
    po.save(OUT / "portal.png")

if __name__ == "__main__":
    for name, th in THEMES.items():
        background(name, th)
    platforms(); props()   # the playable characters are drawn by tools/make_characters_from_sheets.py
    print("done:", len(list(OUT.glob('*.png'))), "textures")
