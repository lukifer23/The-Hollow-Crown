"""Tileable wool, leather, combed fibers and scales in four linear channels."""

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
    # The fibers follow a slow warp around the tail and forehead. This
    # noise repeats over the full tile, including the offset of each row.
    comb = noise_field(rng, 6)
    strands = [rng.uniform(-40, 40) for _ in range(SIDE)]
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
            flow = x + 6*comb(x, y) + 1.5*sin(4*pi*y/SIDE) + tint*2
            u = floor(flow)
            fiber = strands[u % SIDE] + (flow-u)*(strands[(u+1) % SIDE]-strands[u % SIDE])
            bundle = cos(pi*flow/8)
            lock = 128 + fiber*1.7 + 23*bundle + 24*cos(pi*flow/32) + 16*fleck
            # Each row of plated scales overlaps half the previous one.
            axis = y + 2*thread
            row = floor(axis/16)
            dx = (x + 16*(row & 1)) % 32 / 16 - 1
            dy = axis/16-row
            lip = dy - .86 + .42*dx*dx
            if lip>0:
                dx += 1 if dx<0 else -1
                dy -= 1
                lip = dy - .86 + .42*dx*dx
            shell = 119 + 40*(dy+.5*dx) + 13*tint + 10*fleck
            shell += 48*max(0, 1-abs(lip+.16)*7) - 80*max(0, 1-abs(lip)*8)
            tile.extend((sample(wool), sample(hide), sample(lock), sample(shell)))
    return tile


if __name__ == "__main__":
    target = Path(sys.argv[1])
    temp = target.with_suffix(".tmp")
    temp.write_bytes(weave())
    temp.replace(target)
