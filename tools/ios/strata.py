#!/usr/bin/env python3
"""Tileable cleft stone, mineral veins and two signed relief channels."""
from math import cos, pi, sin
from pathlib import Path
from tempfile import TemporaryDirectory
import sys

from PIL import Image, ImageChops, ImageDraw

from block_texture import compress
from surface import SIZE, edge_filter, rng, stroke, wash


def add(one, two):
    return ImageChops.add(one, two, offset=-128)


def gradient(sheet, dx, dy):
    left = ImageChops.offset(sheet, dx, dy)
    right = ImageChops.offset(sheet, -dx, -dy)
    return ImageChops.subtract(left, right, scale=.31, offset=128)


def stone():
    # Parallel chips break off at the cleft. A raised edge opposite the
    # hollow catches a light from the side. Wrap both through the seam.
    base = add(wash(12, 26), add(wash(41, 19), wash(122, 8)))
    facets = ImageDraw.Draw(base)
    for _ in range(9700):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        size = rng.uniform(3, 24)
        rise = size*rng.uniform(-.38, .07)
        width = size*rng.uniform(.095, .38)
        points = [(x,y),(x+.69*size,y+rise*.6-width*.31),
                  (x+size,y+rise),(x+size*.39,y+rise*.73+width)]
        stroke(facets, [(x,y+1) for x,y in points], rng.randint(139,179))
        stroke(facets, points, rng.randint(76,144))
    # A few deeper, branching fissures. The finite paths also wrap.
    for _ in range(33):
        x, y = rng.uniform(0,SIZE), rng.uniform(0,SIZE)
        dx, dy = rng.uniform(-1,1), rng.uniform(-.45,.7)
        for i in range(rng.randrange(7,23)):
            nx = x+dx*12+rng.uniform(-5,5)
            ny = y+dy*12+rng.uniform(-4,4)
            stroke(facets, [(x,y),(nx,ny),(nx+1,ny+1),(x+1,y+1)], rng.randint(64,121))
            x, y = nx % SIZE, ny % SIZE
    smooth = edge_filter(base)
    stone = add(Image.blend(base,smooth,.43),wash(374,8))
    return stone, gradient(smooth,2,0), gradient(smooth,0,2)


def veins():
    # Continuous warped bands recur after an integer number of turns.
    warp = add(wash(8,54),add(wash(24,22),wash(118,9))).tobytes()
    matrix = add(wash(13,22),wash(87,12)).tobytes()
    out = bytearray(SIZE*SIZE)
    unit = 2*pi/SIZE
    for y in range(SIZE):
        for x in range(SIZE):
            k = y*SIZE+x
            fold = (warp[k]-128)*.0113
            u = unit*(x+2*y)+fold+.38*cos(unit*(3*x-4*y))
            v = unit*(3*x-y)-fold*.72
            a = 1.-abs(sin(u))
            b = 1.-abs(cos(2*v+fold))
            ore = 62*a**13 - 34*a**1.8 + 36*b**29 + 6*cos(u*13)
            out[k] = max(1,min(254,round(matrix[k]+ore+5)))
    return Image.frombytes("L",(SIZE,SIZE),bytes(out))


def pack():
    rng.seed(5573001)
    slate, x, y = stone()
    sheet = Image.merge("RGBA",(slate,veins(),x,y))
    with TemporaryDirectory() as folder:
        return b"".join(compress(Path(folder),sheet,0,block=4))


if __name__ == "__main__":
    Path(sys.argv[1]).write_bytes(pack())
