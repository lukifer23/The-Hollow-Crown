#!/usr/bin/env python3
"""Draw the iOS map from Hearthvale's relief, survey and road network.

The scale is six texels per metre. The three overlapping crops come from
one painting. Four metres of gutter support minification along the seams.
No inscriptions, names or discovery markers enter the static artwork.
"""
from math import sin, cos, tau
from pathlib import Path
from random import Random
import sys
from tempfile import TemporaryDirectory

from block_texture import compress
from PIL import Image, ImageChops, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import bellcut
import lanes
import region

OUT = Path("build")
SCALE = 6
GUTTER = 4
WEST, NORTH = -256, region.CZ + 256
W, H = 768, 1024
PAPER = "#223d47"
TILES = ((0, 0, 512, 512), (128, 512, 256, 512), (512, 192, 256, 256))


def uv(x, z):
    return round((x - WEST) * SCALE), round((NORTH - z) * SCALE)


def model(land):
    # Use exactly the samples and roots of the game's 448 terrain pages.
    height = Image.new("F", (W // 2 + 1, H // 2 + 1))
    trees = []
    for i, j in bellcut.pages():
        values, roots, _ = land.page(i, j)
        origin = i * 32, region.CZ + j * 32
        tile = Image.new("F", (17, 17))
        tile.putdata([v / 256 for v in values])
        height.paste(
            tile.transpose(Image.Transpose.FLIP_TOP_BOTTOM),
            ((origin[0] - WEST) // 2, (NORTH - origin[1] - 32) // 2),
        )
        for n, code in enumerate(roots):
            if code:
                x = origin[0] + (n % 8) * 4 + (code & 31) / 8
                z = origin[1] + (n // 8) * 4 + ((code >> 5) & 31) / 8
                trees.append((x, z, (code >> 14) / 64, (code >> 10) & 15))
    edge = Image.new("F", height.size)
    edge.putdata(
        [bellcut.boundary(x + WEST, NORTH - z) for z in range(0, H + 1, 2) for x in range(0, W + 1, 2)]
    )
    return height, edge, trees


def terrain(field):
    # Align the original sample at each grid vertex rather than shifting
    # relief by half a grid cell. Use a warm tint under the ink.
    base = Image.new("RGB", (W * 2, H * 2), PAPER)
    for name, at in [
        ("fields", (0, 0)),
        ("bellcut", (256, 1024)),
        ("reach", (256, 1536)),
        ("watch", (1024, 384)),
    ]:
        with Image.open(OUT / (name + ".png")) as p:
            base.paste(p.transpose(Image.Transpose.FLIP_TOP_BOTTOM), at)
    base = Image.blend(
        base.filter(ImageFilter.GaussianBlur(2.6)), Image.new("RGB", base.size, "#e8c98f"), 0.24
    )
    height = field.resize(base.size, Image.Resampling.BILINEAR, box=(0.5, 0.5, W / 2 + 0.5, H / 2 + 0.5))
    levels = height.point(lambda v: v * 2.4 + 24).convert("L")
    light = levels.filter(ImageFilter.Kernel((3, 3), (-4, -3, 0, -3, 0, 3, 0, 3, 4), 1, 118))
    # Preserve road contrast on the high slopes by limiting the amount
    # of sunlight added with altitude.
    glow = levels.point(lambda v: round(0.21 * max(0, v - 24)))
    light = ImageChops.add(light, glow, offset=-8).point(lambda v: max(69, min(147, v)))
    base = ImageChops.multiply(base, light.convert("RGB"))
    base = base.point(lambda v: min(255, round(2.22 * v)))
    # Narrow contour hachures above the cultivated fields.
    hachure = levels.point(lambda v: 0 if v < 44 or v % 16 > 1 else 38)
    base.paste("#624432", (0, 0, *base.size), hachure)
    # The Reach's two evaporation pools are cut from the height field.
    pools = (420, 1620, 604, 1870)
    local = levels.crop(pools)
    for limit, tint in ((29, "#e3cc8f"), (27, "#64bcb5"), (24, "#328097"), (20, "#296587")):
        base.paste(tint, pools, local.point(lambda v: 255 if v < limit else 0))
    return base.resize((W * SCALE, H * SCALE), Image.Resampling.BICUBIC)


def roads(ink, doc, survey):
    def line(points, width, fill):
        path = [uv(x, z) for x, z in points]
        pixels = max(1, round(width * SCALE))
        ink.line(path, fill, pixels, joint="curve")
        if pixels > 3:
            radius = (pixels - 1) // 2
            for u, v in (path[0], path[-1]):
                ink.ellipse((u - radius, v - radius, u + radius, v + radius), fill)

    paths = [(width, pts) for _, width, pts in doc["roads"]]
    for radius, *xy in survey["P"]:
        paths.append((radius, list(zip(xy[::2], xy[1::2]))))
    paths.append((1.72, survey["R"]))
    for pts in lanes.paths:
        line(pts, 1.32, "#6d503632")
        line(pts, 0.90, "#f7d799cf")
    for factor, extra, fill in ((2, 0.71, "#563634af"), (2, 0.24, "#be8c5b"), (2, 0, "#f7dba1")):
        for radius, pts in paths:
            line(pts, factor * radius + extra, fill)
    for radius, pts in paths:
        line(pts, 0.29, "#dbad68ac")
    rng = Random(702)
    for x, z in survey["R"]:
        for _ in range(2):
            u, v = uv(x + rng.uniform(-1.5, 1.5), z + rng.uniform(-0.2, 0.2))
            ink.line((u, v, u + 1, v + 1), rng.choice(("#ac794577", "#fff8bea3")))

    river = list(doc["river"])
    river[-1] = (246, 68.8)
    for width, diameter, fill in [
        (10.1, 66.2, "#685945"),
        (9.5, 65.6, "#fae7ac"),
        (8.4, 64, "#51b9b2"),
        (6.8, 61.7, "#30899c"),
        (4, 56, "#2c6d90"),
    ]:
        line(river, width, fill)
        d = diameter / 2
        ink.ellipse((uv(-166 - d, 12 + d / 1.29), uv(-166 + d, 12 - d / 1.29)), fill)
    rng = Random(859)
    for _ in range(680):
        x = rng.uniform(-246, 242)
        z = region.river_z(x, doc["river"]) + rng.uniform(-3.6, 3.6)
        u, v = uv(x, z)
        ink.line((u, v, u + rng.randint(2, 12), v), "#d9fffa7e", 1)
    for _ in range(220):
        x, z = rng.uniform(-194, -138), rng.uniform(-10, 35)
        if (x + 166) ** 2 + ((z - 12) * 1.29) ** 2 < 28**2:
            u, v = uv(x, z)
            ink.line((u, v, u + rng.randint(4, 19), v), "#bceade6a", 1)
    for x in doc["bridges"]:
        z = region.river_z(x, doc["river"])
        u, v = uv(x, z)
        r = round(2.5 * SCALE)
        ink.rectangle((u - r - 2, v - 36, u + r + 2, v + 36), "#503337")
        for y in range(v - 36, v + 36, 6):
            ink.rectangle((u - r, y + 1, u + r, y + 5), rng.choice(["#c9804d", "#e4a663", "#f2be76"]))
        for col in (u - r - 1, u + r - 2):
            ink.line((col, v - 37, col, v + 36), "#ffdfa3", 2)
            for y in (v - 36, v - 13, v + 13, v + 36):
                ink.rectangle((col - 2, y - 2, col + 3, y + 3), "#55302b")
                ink.rectangle((col - 1, y - 1, col + 2, y + 2), "#ffc56e")


def foliage(ink, trees):
    # Ink small versions of the real tree species at their actual roots.
    rng = Random(1447)
    for x, z, scale, kind in sorted(trees, key=lambda tree: -tree[1]):
        u, v = uv(x, z)
        s = max(4, round(scale * 6))
        ink.ellipse((u - s // 2, v - s // 4, u + s + 3, v + s // 2 + 1), "#142b3e64")
        if kind == 4:
            ink.polygon(((u - s, v), (u - 2, v - s), (u + s, v - 3), (u + 3, v + 1)), "#635745")
            ink.line((u - s + 2, v - 1, u - 2, v - s + 2, u + 3, v - 4), "#e0c180", 2)
            continue
        ink.line((u, v, u, v - 2 * s), "#513a2f", 3)
        if kind in (0, 1, 7, 9):
            fill = "#1e5b4c" if kind in (1, 7) else "#325947"
            high = "#a4bab3" if kind == 9 else "#89ae68"
            for k in (0, 1):
                t = v - s // 3 - k * s
                r = s - k
                ink.polygon(((u - r - 1, t), (u, t - 2 * r - 2), (u + r + 1, t)), "#233f36")
                ink.polygon(((u - r + 1, t - 1), (u, t - 2 * r + 1), (u + r - 1, t - 1)), fill)
                ink.polygon(((u - r + 1, t - 1), (u, t - 2 * r + 1), (u - 1, t - 4)), high)
        else:
            shade, lit = {
                2: ("#ae5531", "#f7b657"),
                5: ("#607437", "#ced765"),
                6: ("#827c3e", "#ddd377"),
                8: ("#854543", "#d47b73"),
                12: ("#316c56", "#77baa3"),
            }.get(kind, ("#3e6c46", "#97bc59"))
            v -= s
            r = s * 3 // 4
            for a in (-r // 2, r // 2, 0):
                b = -r if a == 0 else 0
                ink.ellipse((u + a - r, v + b - r, u + a + r, v + b + r), shade, "#2c4434")
                ink.arc((u + a - r + 1, v + b - r + 1, u + a + r - 1, v + b + r - 1), 155, 296, lit, 2)
            if kind in (2, 5, 8):
                ink.point((u + rng.randrange(-r, r), v), "#ffb563")


def buildings(ink, doc, survey):
    def bounds(x, z, w, d):
        return *uv(x - w, z + d), *uv(x + w, z - d)

    def roof(x, z, w, d, blue=False):
        a, b, c, h = bounds(x, z, w, d)
        mid = (b + h) // 2
        sun, tiles = ("#62b9b9", "#26555e") if blue else ("#ec9350", "#963f30")
        ink.rectangle((a + 4, b + 4, c + 6, h + 6), "#28223d69")
        ink.rectangle((a, b, c, h), "#502d2e")
        ink.rectangle((a + 2, b + 2, c - 2, mid), sun)
        ink.rectangle((a + 2, mid, c - 2, h - 2), tiles)
        ink.polygon(((a + 2, b + 2), (a + (h - b) // 4, mid), (a + 2, h - 2)), "#ffc975")
        ink.polygon(((c - 2, b + 2), (c - (h - b) // 4, mid), (c - 2, h - 2)), "#682f2e98")
        ink.line((a + 2, b + 2, c - 2, b + 2), "#f8d285", 2)
        ink.line((a + (h - b) // 4, mid, c - (h - b) // 4, mid), "#ffc374", 2)
        for y in range(mid + 5, h - 3, 5):
            ink.line((a + 4, y, c - 4, y), "#3323335e")
        if c - a > 21:
            ink.rectangle((c - 11, b + 4, c - 6, b + 10), "#573231")
            ink.line((c - 11, b + 4, c - 6, b + 4), "#ffdda1", 2)

    for x, z, w, d, _ in survey["H"]:
        roof(x, z, w, d)
    for x, z, w, d, _, style in doc["salt_houses"]:
        roof(x, z, w, d, style != 2)
    for _, _, kind, x, z, w, d, *_ in doc["places"]:
        if kind in ("court", "loft", "pan"):
            roof(x, z, w, d, True)
    for kind, x, z, w, d, _ in doc["last_watch"]:
        if kind == "wall":
            ink.rectangle(bounds(x, z, w, d), "#978380", "#5a484e", 2)
        elif kind not in ("arch", "sally"):
            roof(x, z, w, d, kind in ("beacon", "turret", "belfry", "hall"))


def paint(land):
    survey = {key: [] for key in "THRPL"}
    for record in (OUT / "survey.txt").read_text().splitlines():
        key, *fields = record.split()
        survey[key].append(tuple(map(float, fields)))
    if not all(survey.values()):
        raise ValueError("Incomplete village survey")

    grid, edge, trees = model(land)
    page = terrain(grid)
    ink = ImageDraw.Draw(page, "RGBA")
    foliage(ink, trees + survey["T"])
    roads(ink, land.doc, survey)
    buildings(ink, land.doc, survey)

    # A single stitched silhouette avoids cuts at the boundary of a sheet.
    coast = edge.resize(page.size, Image.Resampling.BICUBIC, box=(0.5, 0.5, W / 2 + 0.5, H / 2 + 0.5))
    coast = coast.point(lambda v: 128 + 24 * v).convert("L")
    paper = Image.new("RGB", page.size, PAPER)
    for k, fill in ((165, "#172936"), (151, "#ffd986"), (111, "#97613c"), (99, "#fff0ad")):
        paper.paste(fill, (0, 0, *page.size), coast.point(lambda v: 255 if v <= k else 0))
    paper.paste(page, (0, 0), coast.point(lambda v: 255 if v <= 91 else 0))
    return paper


def crops(page):
    for left, top, w, h in TILES:
        # Use the same colors in the padding even outside the world.
        target = Image.new("RGB", ((w + 2 * GUTTER) * SCALE, (h + 2 * GUTTER) * SCALE), PAPER)
        target.paste(page, ((GUTTER - left) * SCALE, (GUTTER - top) * SCALE))
        yield target


def main(output):
    page = paint(region.load())
    with TemporaryDirectory(dir=output.parent) as d:
        temp = Path(d)
        file = temp / "charts.bin"
        with file.open("wb") as stream:
            for i, image in enumerate(crops(page)):
                stream.writelines(compress(temp, image, i))
        file.replace(output)
    print(f"{output}: 3 survey sheets, {SCALE} texels/m, {output.stat().st_size} bytes")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
