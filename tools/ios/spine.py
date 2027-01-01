"""The White Spine from the air and the cloud sea below the mail route."""
import math
from pathlib import Path
import random
import sys
from PIL import Image, ImageDraw


WIDTH, HEIGHT, EDGE = 8192, 192, 512


def summits():
    # Keep the authored locations from tools/cirrus.py. The stars and
    # streamers that preceded the mountains are now drawn in Metal.
    stream = random.Random(815)
    for _ in range(183):
        stream.randrange(1024)
        stream.randrange(7, 90)
        stream.random()
    for _ in range(28):
        stream.randrange(1024)
        stream.randrange(74, 137)
        for _ in range(6):
            stream.randrange(-23, 24)
            stream.randrange(5, 28)
            stream.randrange(-3, 4)
    for layer in range(3):
        for i in range(34):
            x = stream.randrange(1024)
            y = stream.randint(124, 153) + layer*8 - (18 if i%6 == 0 else 0)
            yield layer, x, y, stream.randint(26, 66)


def peaks():
    # A premultiplied relief field. Use the old 1024-unit azimuth
    # and just the 96-unit band of sky that holds the mountains.
    rng = random.Random(1823)
    ss = 2
    image = Image.new("LA", (WIDTH*ss, HEIGHT*ss), (0, 0))
    pen = ImageDraw.Draw(image)

    def edge(poly, tone):
        for offset in (0, -1024, 1024):
            if 0 <= x + offset + w and x + offset - w <= 1024:
                points = [(round((u+offset)*8*ss), round((v-94)*2*ss)) for u, v in poly]
                pen.polygon(points, (tone, 255))

    for layer, x, top, w in summits():
        h = 192-top
        base = (137, 106, 75)[layer]+rng.randrange(-10, 10)
        light = 1 if x < 462 or x > 974 else -1
        # Shape the main arêtes first. A fold and its two neighbours
        # share vertices even where the ridge doubles back on itself.
        rows = (0, .047, .116, .19, .253, .33, .416, .49, .61, .77, 1)
        ridge = [x+light*w*u for u in (0, -.012, -.008, -.046, -.035,
                 -.094, .032, .05, -.042, -.127, .123)]
        spread = rng.uniform(.86, 1.15)
        snowline = rng.uniform(.19, .39)
        for side in (-1, 1):
            lit = side == light
            value = base + (11 if lit else -24)
            face = []
            for t in rows:
                rough = math.sin(math.pi*t)*rng.uniform(-.091, .10)
                face.append(x+side*w*min(1, t*spread+rough))

            def at(t, u):
                k = next(i for i in range(1, len(rows)) if rows[i] >= t)
                f = (t-rows[k-1])/(rows[k]-rows[k-1])
                a = ridge[k-1]*(1-f)+ridge[k]*f
                b = face[k-1]*(1-f)+face[k]*f
                return a+(b-a)*u, top+t*h

            def facets(points, tone):
                edge([at(t, u) for t, u in points], tone)

            facets([(t, 1) for t in rows]+[(t, 0) for t in rows[:0:-1]], value)
            for k in (2, 3, 5, 7):
                t, foot = rows[k], rows[k+3]
                rib = rng.uniform(.23, .57)
                facets([(t, .021), (rows[k+1], rib), (foot, .36),
                        (rows[k+2], .062)], value-16)
                facets([(rows[k+1], rib), (rows[k+2], .74), (foot, .36)], value+11)
                facets([(t, 1), (rows[k+1], 1), (foot, .64),
                        (rows[k+1], .71)], value+rng.randrange(-21, 4))
            # The sun catches the windblown cornice. Put snow in the
            # hollows and leave the sharp ribs of bare slate visible.
            snow = (248 if lit else 201) - layer*4
            line = snowline*rng.uniform(.78, 1.08)
            drift = [(line*rng.uniform(.73, 1.16), j*.1) for j in range(11)]
            drift[2] = (line*1.46, .19)
            drift[7] = (line*1.21, .68)
            cap = [(t, 0) for t in rows if t < drift[0][0]] + drift
            cap += [(t, 1) for t in reversed(rows) if t < drift[-1][0]]
            facets(cap, snow)
            facets([(0, 0), (.11, .62), drift[1], drift[0], (.116, 0), (.047, 0)],
                   224 if lit else 184)
            for k in (3, 7):
                t, u = drift[k]
                facets([(.047, .81), (t*.57, u+.145), (t, u),
                        (t*.8, u-.048)], snow-13)
                facets([(t+.037, u), (t+.119, u-.072), (t+.083, u-.102)], snow-18)
            if h > 40 and lit:
                facets([(.364, .36), (.426, .61), (.536, .59), (.457, .529)], 210)
    return Image.merge("LA", [p.resize((WIDTH, HEIGHT), Image.Resampling.BOX) for p in image.split()])


def overhead():
    # A seamless relief atlas for the cloud sea. Each windrow has
    # a high sunlit head, two or three smaller curls and a broad lee.
    rng = random.Random(3400)
    n = EDGE
    field = [0.]*(n*n)
    for _ in range(162):
        x, z = rng.uniform(0, n), rng.uniform(0, n)
        size = rng.uniform(11, 31)
        high = rng.uniform(.43, .96)
        for k in range(rng.randint(4, 7)):
            a = 2.4*k + x
            r = 0 if k == 0 else rng.uniform(.63, 1.11)
            u, v = x+size*r*math.cos(a), z+.73*size*r*math.sin(a)
            w = size if not k else size*rng.uniform(.32, .69)
            h = high if not k else high*rng.uniform(.46, .92)
            for j in range(math.floor(v-w), math.ceil(v+w)+1):
                row = (j%n)*n
                dz = (j-v)/(w*.87)
                for i in range(math.floor(u-w), math.ceil(u+w)+1):
                    d = 1-dz*dz-((i-u)/w)**2
                    if d <= 0:
                        continue
                    at = row+i%n
                    old, new = field[at], h*math.sqrt(d)
                    # Round the join without flattening the outer rim.
                    field[at] = max(old, new) + max(0., .098-abs(old-new))**2/.392
    raw = bytearray(n*n*4)
    for z in range(n):
        for x in range(n):
            k = z*n+x
            dx = (field[z*n+(x-1)%n]-field[z*n+(x+1)%n])*11
            dz = (field[k-n]-field[(k+n)%(n*n)])*11
            scale = 126/math.sqrt(1+dx*dx+dz*dz)
            raw[4*k] = min(255, round(255*field[k]))
            raw[4*k+1] = round(128+dx*scale)
            raw[4*k+2] = round(128+dz*scale)
            raw[4*k+3] = min(255, round(161*math.sqrt(field[k])+scale*.74))
    return Image.frombytes("RGBA", (n, n), bytes(raw))


def write(filename, tile):
    # The channels are independent, including the fourth one. Box
    # filter each on its own for the small, thermally capped version.
    half = (tile.width//2, tile.height//2)
    low = Image.merge(tile.mode, [p.resize(half, Image.Resampling.BOX) for p in tile.split()])
    Path(filename).write_bytes(tile.tobytes()+low.tobytes())


if __name__ == "__main__":
    write(sys.argv[1], peaks())
    write(sys.argv[2], overhead())
