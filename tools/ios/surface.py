#!/usr/bin/env python3
"""Bake a repeating six-metre terrain swatch into one RGBA8 texture.

Stone value, meadow value and two slope components share a mip chain.
All strokes are placed in a torus, including the height used at each edge.
"""
import math
from pathlib import Path
import random
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

SIZE = 1024
rng = random.Random(172944)
pi = math.pi


def wash(count, spread):
    # Sample from the central copy so the bicubic taps cross a tile boundary.
    paper = Image.new("L", (count, count))
    paper.putdata([rng.randint(128-spread, 128+spread) for _ in range(count*count)])
    padded = Image.new("L", (count+4, count+4))
    for y in range(-2, count+2):
        for x in range(-2, count+2):
            padded.putpixel((x+2, y+2), paper.getpixel((x % count, y % count)))
    return padded.resize((SIZE, SIZE), Image.Resampling.BICUBIC, (2, 2, count+2, count+2))


def stroke(pen, points, ink):
    x, y = zip(*points)
    dx = (0, SIZE) if min(x) < 0 else (0, -SIZE) if max(x) >= SIZE else (0,)
    dy = (0, SIZE) if min(y) < 0 else (0, -SIZE) if max(y) >= SIZE else (0,)
    for u in dx:
        for v in dy:
            pen.polygon([(a+u, b+v) for a, b in points], fill=ink)


def edge_filter(height):
    # Use wrapped margins while smoothing the shoulders of the stones.
    border = 8
    rim = Image.new("L", (SIZE+2*border, SIZE+2*border))
    for x in (-SIZE, 0, SIZE):
        for y in (-SIZE, 0, SIZE):
            rim.paste(height, (x+border, y+border))
    return rim.filter(ImageFilter.GaussianBlur(1.3)).crop((border, border, SIZE+border, SIZE+border))


def gravel():
    ground = ImageChops.add(wash(20, 19), wash(81, 13), offset=-128)
    relief = wash(83, 14)
    surface = ImageDraw.Draw(ground)
    height = ImageDraw.Draw(relief)
    # Shards occur in drifts. The field between drifts is beaten earth.
    for i in range(1190):
        cx = rng.randrange(SIZE)
        cy = rng.randrange(SIZE)
        size = 12 if i < 84 else 5 if i < 400 else 2.5
        for _ in range(rng.randrange(3, 11)):
            x = rng.gauss(cx, 20) % SIZE
            y = rng.gauss(cy, 17) % SIZE
            r = rng.uniform(.35, 1.32) * size
            count = rng.randrange(4, 8)
            angle = rng.random() * pi
            corners = []
            for j in range(count):
                a = angle+2*pi*(j+rng.uniform(-.17, .17))/count
                q = r*rng.uniform(.74, 1.19)
                corners.append((round(x+math.cos(a)*q), round(y+.78*math.sin(a)*q)))
            tone = rng.choice((91, 107, 136, 151, 163, 180))
            if r >= 3:
                stroke(surface, [(a, b+2) for a, b in corners], 82)
            stroke(surface, corners, tone)
            stroke(height, corners, int(153+min(83, r*9)))
            if r >= 5:
                # Two painted faces, with the sun adding the moving highlight.
                stroke(surface, corners[:3], min(224, tone+28))
                stroke(height, corners[:3], 169)
    return ground, edge_filter(relief)


def meadow():
    turf = ImageChops.add(wash(13, 18), wash(50, 11), offset=-128)
    pen = ImageDraw.Draw(turf)
    for i in range(3150):
        x = rng.randrange(SIZE)
        y = rng.randrange(SIZE)
        turn = .55 + .36*math.sin(6*pi*x/SIZE) + .42*math.cos(4*pi*y/SIZE)
        for _ in range(rng.randrange(2, 7)):
            a = rng.gauss(turn, .52)
            d = rng.uniform(4, 21) if i < 1550 else rng.uniform(2, 9)
            start = ((x+rng.randrange(-9, 10)) % SIZE, (y+rng.randrange(-8, 9)) % SIZE)
            vx, vy = d*math.sin(a), -d*math.cos(a)
            tip = (round(start[0]+vx), round(start[1]+vy))
            middle = (round(start[0]+.53*vx-.18*vy), round(start[1]+.53*vy+.18*vx))
            tone = rng.choice((65, 83, 109, 143, 161, 178, 201))
            stroke(pen, [start, middle, tip], tone)
    return turf


def pack():
    stone, elevation = gravel()
    grass = meadow()

    def slope(dx, dy):
        lo = ImageChops.offset(elevation, dx, dy)
        hi = ImageChops.offset(elevation, -dx, -dy)
        return ImageChops.subtract(lo, hi, scale=.59, offset=128)

    out = Image.merge("RGBA", (stone, grass, slope(1, 0), slope(0, 1)))
    return out.tobytes()


if __name__ == "__main__":
    payload = pack()
    assert len(payload) == 4*SIZE*SIZE
    Path(sys.argv[1]).write_bytes(payload)
