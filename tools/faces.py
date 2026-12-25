#!/usr/bin/env python3
"""Ink everybody's portrait for the Book of Everybody.

build/sitting photographs each of them on green (see tests/sitting.c). This
draws a page from each photograph: somewhere for them to stand, an ink outline,
and hatching where the light doesn't reach. The finished pages live in content/faces, so
nobody needs to sit again unless they've changed their hat.

    python3 tools/faces.py PHOTOS [KEY ...]
"""

import math
import random
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from folio import everybody

W, H, SCENE = 248, 216, 40
PAPER, INK = np.array((246, 228, 189), float), np.array((66, 45, 62), float)


def photographs():
    """Which photograph is whose. Most of them are numbered by whoever has news."""
    named = re.findall(r"^ +\{(\w+), \"", Path("src/game/news.c").read_text(), re.M)
    return {site: f"{i:02d}" for i, site in enumerate(named)}


def blur(a, r):
    return np.asarray(Image.fromarray(np.clip(a * 255, 0, 255).astype("uint8")).filter(ImageFilter.GaussianBlur(r)), float) / 255


def scene(seed, group):
    """The round window behind them, which says whereabouts they live."""
    rng = random.Random(seed)
    im = Image.new("RGB", (W * 4, H * 4), "#f6e4bd")
    d = ImageDraw.Draw(im)
    cx, cy, r = W * 2, H * 2, 96 * 4
    sky, sun, far, near = {
        "BELL_FOLK": ("#f4d69c", "#fff3cf", "#c9cf8e", "#9fb872"),
        "SHOP_FOLK": ("#f3c9b4", None, "#e3ab94", "#c98a76"),
        "VALLEY_FOLK": ("#cfe3d2", "#fff3cf", "#9cc4ae", "#7fae80"),
        "NIGHT_FOLK": ("#40537c", "#f7dd8c", "#34486c", "#2b3c5c"),
        "DEEP_FOLK": ("#6a5c8e", None, "#57497a", "#483c68"),
        "SHORE_FOLK": ("#bfe4e0", "#ffd98a", "#6fb9ba", "#4b9ea6"),
        "FRIENDS_BOOK": ("#f7d489", None, "#eebb6a", "#e2a656"),
    }[group]
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=sky)
    if sun:
        x, y, q = cx + rng.choice((-1, 1)) * 232, cy - 190, 58
        d.ellipse((x - q, y - q, x + q, y + q), fill=sun)
        if group == "NIGHT_FOLK":  # A bite out of it, for a moon
            d.ellipse((x - q + 34, y - q - 16, x + q + 34, y + q - 16), fill=sky)
    if group in ("NIGHT_FOLK", "DEEP_FOLK"):
        for _ in range(34):  # Stars, or whatever it is that glows down there
            a, b, q = rng.uniform(0, 6.28), r * rng.uniform(0.2, 0.93), rng.choice((3, 4, 7))
            x, y = cx + b * math.cos(a), cy - abs(b * math.sin(a)) * 0.95 + 60
            d.ellipse((x - q, y - q, x + q, y + q), fill="#f8edc8" if group == "NIGHT_FOLK" else "#a9e4d4")
    elif group == "SHOP_FOLK":  # Bunting
        for k in range(9):
            x = cx - 384 + 96 * k
            y = cy - 262 + 0.00065 * (x + 48 - cx) ** 2 * -1 + 60
            d.polygon([(x + 6, y), (x + 90, y), (x + 48, y + 74)], fill=("#d8604c", "#f0b84e", "#5a9c98")[k % 3])
    elif group == "FRIENDS_BOOK":  # Paw prints, going somewhere
        for k in range(5):
            x, y = cx - 300 + 150 * k, cy - 150 + 70 * (k % 2)
            d.ellipse((x - 20, y - 14, x + 20, y + 20), fill=far)
            for t in (-1, 0, 1):
                d.ellipse((x + 19 * t - 8, y - 35 + 7 * abs(t), x + 19 * t + 8, y - 17 + 7 * abs(t)), fill=far)
    for hill, (color, base, tall) in enumerate(((far, 100, 46), (near, 196, 30))):
        bend = [rng.uniform(0, 6.28) for _ in range(2)]
        line = []
        for x in range(cx - r, cx + r + 1, 4):
            y = cy + base - tall * math.sin(x / 150 + bend[0]) * (group != "SHORE_FOLK") - 8 * math.sin(x / (24 if group == "SHORE_FOLK" else 61) + bend[1])
            line.append((x, min(y, cy + math.sqrt(max(0, r * r - (x - cx) ** 2)))))
        under = [(x, cy + math.sqrt(max(0, r * r - (x - cx) ** 2))) for x, _ in reversed(line)]
        d.polygon(line + under, fill=color)
    mask = Image.new("L", im.size, 0)
    ImageDraw.Draw(mask).ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    out = Image.new("RGB", im.size, "#f6e4bd")
    d = ImageDraw.Draw(out)
    q = r + 18
    d.ellipse((cx - q, cy - q, cx + q, cy + q), outline="#cbb27c", width=4)
    out.paste(im, (0, 0), mask)
    return np.asarray(out.resize((W * 2, H * 2), Image.Resampling.LANCZOS), float)


def whole(mask):
    """Only them, and nothing that happened to be floating nearby."""
    small = Image.fromarray((mask * 255).astype("uint8")).resize((160, 120), Image.Resampling.BOX).point(lambda v: 255 if v > 24 else 0)
    found, tag = [], 1
    while True:
        a = np.asarray(small)
        ys, xs = np.where(a == 255)
        if not len(ys):
            break
        ImageDraw.floodfill(small, (int(xs[0]), int(ys[0])), tag)
        found.append((int((np.asarray(small) == tag).sum()), tag))
        tag += 1
        if tag == 254:
            break
    keep = [t for n, t in found if n >= max(found)[0] * 0.06]
    near = np.isin(np.asarray(small), keep)
    return mask & (np.asarray(Image.fromarray((near * 255).astype("uint8")).resize((640, 480), Image.Resampling.NEAREST)) > 0)


def ink(photo, seed, group):
    src = np.asarray(Image.open(photo).convert("RGB"), float)
    mask = ~((src[..., 1] > 240) & (src[..., 0] < 16) & (src[..., 2] < 16))
    mask = whole(mask)
    ys, xs = np.where(mask)
    if len(ys) < 900:
        raise ValueError(f"nobody in {photo}")
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    standing = y1 >= 479  # Cut off at the waist, so sit them on the bottom of the page
    room = (W - 36, H - 12 if standing else H - 34)
    scale = min(room[0] / (x1 - x0), room[1] / (y1 - y0))
    w, h = max(1, round((x1 - x0) * scale * 2)), max(1, round((y1 - y0) * scale * 2))
    # Fill the green with the nearest color first, or it gets into the edges
    rgb = src.copy()
    rgb[~mask] = 0
    m = Image.fromarray((mask * 255).astype("uint8")).crop((x0, y0, x1, y1)).resize((w, h), Image.Resampling.LANCZOS)
    layers = [np.asarray(Image.fromarray(rgb[..., k].astype("uint8")).crop((x0, y0, x1, y1)).resize((w, h), Image.Resampling.BOX), float) for k in range(3)]
    cover = np.asarray(Image.fromarray((mask * 255).astype("uint8")).crop((x0, y0, x1, y1)).resize((w, h), Image.Resampling.BOX), float) / 255
    art = np.stack(layers, -1) / np.maximum(cover, 0.02)[..., None]
    left, top = W - w // 2, H * 2 - h if standing else H - h // 2
    page, shape = scene(seed, group), np.zeros((H * 2, W * 2))
    body = page.copy()
    body[top : top + h, left : left + w] = np.clip(art, 0, 255)
    shape[top : top + h, left : left + w] = np.asarray(m, float) / 255
    solid = (shape > 0.5).astype(float)
    # Lighter and warmer than life, with a little paper showing through
    light = body.mean(-1) / 255
    lit = 255 * (body / 255) ** 0.78
    lit = lit * 0.95 + PAPER * 0.05
    inside = blur(solid, 3) > 0.93
    smooth = np.stack([blur(lit[..., k] / 255, 1.1) for k in range(3)], -1) * 255
    gx = np.abs(np.roll(smooth, -1, 1) - np.roll(smooth, 1, 1)).max(-1)
    gy = np.abs(np.roll(smooth, -1, 0) - np.roll(smooth, 1, 0)).max(-1)
    lines = np.clip((np.maximum(gx, gy) - 26) / 60, 0, 1) * inside
    y, x = np.mgrid[0 : H * 2, 0 : W * 2]
    shade = np.clip((0.3 - blur(light, 5)) * 5, 0, 1) * inside
    hatch = np.clip(1.25 - np.abs((x + y) % 9 - 4.5), 0, 1) * shade
    lit += (INK - lit) * (np.maximum(lines * 0.75, hatch * 0.28))[..., None]
    page += (lit - page) * solid[..., None]
    outline = np.clip(blur(solid, 1.7) * 7, 0, 1) * (1 - solid)
    outline = np.maximum(outline, np.clip((1 - blur(solid, 1.2)) * 3.2, 0, 1) * solid * 0.8)
    if standing:  # The bottom of the page isn't the edge of anybody
        outline[-3:] = 0
    page += (INK - page) * outline[..., None]
    out = np.asarray(Image.fromarray(np.clip(page, 0, 255).astype("uint8")).resize((W, H), Image.Resampling.LANCZOS))
    # The first SCENE colors are the scene and the rest are them, so the book
    # can draw somebody you haven't met as a plain shadow with nothing on it.
    them = np.asarray(Image.fromarray((np.maximum(solid, outline > 0.3) * 255).astype("uint8")).resize((W, H), Image.Resampling.BOX)) > 127
    index, colors = np.zeros((H, W), "uint8"), []
    for part, start, most in ((~them, 0, SCENE), (them, SCENE, 128 - SCENE)):
        strip = Image.fromarray(out[part][None]).quantize(colors=most, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        index[part] = np.asarray(strip)[0] + start
        colors += (strip.getpalette() + [0] * 3 * most)[: 3 * most]
    picture = Image.fromarray(index, "P")
    picture.putpalette(colors)
    return picture


def main():
    folder, only = Path(sys.argv[1]), sys.argv[2:]
    unknown = set(only) - {p["key"] for p in everybody()}
    if unknown:
        sys.exit(f"Nobody in the book is called {', '.join(sorted(unknown))}")
    numbers = photographs()
    Path("content/faces").mkdir(exist_ok=True)
    total = 0
    for seed, p in enumerate(everybody()):
        if only and p["key"] not in only:
            continue
        own = folder / f"{p['key'].lower()}.bmp"
        photo = folder / f"judge{p['site']}.bmp" if p["site"].isdigit() else own if own.exists() else folder / f"{numbers[p['site']]}.bmp"
        to = Path(f"content/faces/{p['key'].lower()}.png")
        ink(photo, seed, p["group"]).save(to, optimize=True)
        total += to.stat().st_size
    print(f"PASS inked {len(only) or len(everybody())} portraits, {total // 1024} KiB")


if __name__ == "__main__":
    main()
