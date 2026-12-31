"""Tileable herringbone wool and saddle leather, two linear channels."""

from math import cos, floor, pi, sin
from pathlib import Path
from random import Random
import sys

SIDE = 512


def noise_field(rng, n):
    values = [rng.uniform(-1, 1) for _ in range(n * n)]
    def pick(x, y):
        x, y = x * n / SIDE, y * n / SIDE
        i, j = floor(x), floor(y)
        u, v = x - i, y - j
        u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
        a, b, c, d = i % n, (i + 1) % n, j % n * n, (j + 1) % n * n
        return ((1 - u) * values[c + a] + u * values[c + b]) * (1 - v) + \
               ((1 - u) * values[d + a] + u * values[d + b]) * v
    return pick


def sample(value):
    return min(255, max(0, round(value)))


def weave():
    rng = Random(0x4C4F4F4D)
    dye = noise_field(rng, 8)
    grain = noise_field(rng, 36)
    nap = noise_field(rng, 128)
    warp = [rng.uniform(-12, 12) for _ in range(64)]
    weft = [rng.uniform(-12, 12) for _ in range(64)]
    tile = bytearray()
    for y in range(SIDE):
        for x in range(SIDE):
            tint = dye(x, y)
            fleck = nap(x, y)
            thread = grain(x, y)
            # An eight-pixel thread, two up and two down. Every fourth
            # stitch reverses the diagonal. The pattern closes at the edges.
            i, j = x // 8, y // 8
            over = ((i if i % 8 < 4 else 7 - i) + j) % 4 < 2
            vertical = -cos(pi * (x + .5) / 4)
            horizontal = -cos(pi * (y + .5) / 4)
            yarn = vertical + .23 * horizontal if over else horizontal + .23 * vertical
            tone = warp[i] + 14 if over else weft[j] - 14
            wool = 128 + 50 * yarn + tone + 14 * tint + 12 * thread + 14 * fleck
            hide = 135 + 20 * tint + 22 * thread + 33 * fleck - 48 * abs(thread) ** 7
            hide -= 45 * max(0, 1 - abs(thread) * 7)
            tile.extend((sample(wool), sample(hide)))
    return tile


if __name__ == "__main__":
    target = Path(sys.argv[1])
    temp = target.with_suffix(".tmp")
    temp.write_bytes(weave())
    temp.replace(target)
