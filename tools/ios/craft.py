#!/usr/bin/env python3
"""Pack repeatable surface drawings for the village and foliage.

One RGBA8 texel stores wood grain, lime plaster, coursed stone and leaves.
The maps share a sampler, but each material has its own scale in metres.
"""
from math import cos, pi, sin, sqrt
from pathlib import Path
import sys

from PIL import Image, ImageChops, ImageDraw
from surface import SIZE, rng, stroke, wash


def layer(a, b):
    return ImageChops.add(a, b, offset=-128)


def timber():
    # Grain bends around a knot. At both ends of each course the
    # displacement vanishes and the lines meet the adjacent course.
    warp = wash(11, 8).tobytes()
    knots = [(rng.randrange(49, 80), rng.randrange(88, 168), rng.uniform(.6, 1.2))
             for _ in range(32)]
    out = bytearray(SIZE * SIZE)
    for y in range(SIZE):
        phase = y * 2*pi/SIZE
        wy = sin(3*phase)*1.9 + sin(7*phase)*.59
        for x in range(SIZE):
            k = y*SIZE+x
            a,b,scale = knots[x//128 + (y//256)*8]
            dx = (x%128-a)*scale
            dy = (y%256-b)*.46*scale
            d = dx*dx+dy*dy
            knot = max(0.,1.-d/1024.)
            q = x + wy + (warp[k]-128)*.81 + dx*knot*knot*.86
            z = q*2*pi/SIZE
            bands = sin(93*z+sin(19*z)*1.8) + .71*sin(51*z-sin(8*z))
            grain = 12*bands + 7*sin(13*z) + 4*sin(331*z)
            if d < 1024:
                r = sqrt(d)
                grain += knot*knot*(30*cos(.96*r) - max(0,74-r*9))
            out[k] = max(0, min(255, round(128+grain)))
    return layer(Image.frombytes("L",(SIZE,SIZE),bytes(out)),wash(371,7))


def plaster():
    clay = layer(layer(wash(9,13),wash(39,9)),wash(342,9))
    pen = ImageDraw.Draw(clay)
    for _ in range(7500):
        x,y = rng.randrange(SIZE),rng.randrange(SIZE)
        length = rng.randint(3,17)
        rise = rng.randint(-5,4)
        color = rng.choice((91,101,114,139,147,156))
        stroke(pen,[(x,y),(x+length//2,y+rise//2-1),(x+length,y+rise),
                    (x+length//2,y+rise//2+1)],color)
    return clay


def masonry():
    # Uneven bevels, chipped edges and a running bond. The stone faces
    # share the same mortar. Offsetting alternate rows breaks vertical seams.
    out = Image.new("L",(SIZE,SIZE),74)
    pen = ImageDraw.Draw(out)
    for j in range(16):
        base = j*64
        end = (j%2)*64-28
        for i in range(8):
            x = end
            end = (i+1)*128 + (j%2)*64 - 28 + (rng.randint(-24,21) if i<7 else 0)
            block = [(x+1,base+6),(x+rng.randint(5,11),base+1),(end-9,base+1),
                     (end-2,base+5),(end-1,base+54),(end-8,base+62),
                     (x+7,base+62),(x+1,base+56)]
            value = rng.randint(111,157)
            stroke(pen,block,value-27)
            stroke(pen,[(a,b-3 if b-base>35 else b) for a,b in block],value+24)
            stroke(pen,[(a+2 if a-x<20 else a-1,b+2 if b-base<35 else b-5)
                        for a,b in block],value)
    return layer(out,layer(wash(108,9),wash(453,9)))


def leaves():
    out = layer(wash(10,24),wash(49,15))
    pen = ImageDraw.Draw(out)
    for _ in range(1280):
        x,y = rng.randrange(SIZE),rng.randrange(SIZE)
        a = rng.uniform(-pi,pi)
        value = rng.randint(96,175)
        for i in range(6):
            size = rng.uniform(11,36)
            tilt = a + .18*i + (.75 if i%2 else -.75)
            dx,dy = size*cos(tilt),size*sin(tilt)
            def point(u,v):
                return round(x+u*dx+v*dy),round(y+u*dy-v*dx)
            p,q = point(0,0),point(1,0)
            stroke(pen,[p,point(.45,.32),q],value+12)
            stroke(pen,[p,point(.53,-.28),q],value-11)
            x,y = x+7*cos(a),y+7*sin(a)
    return out


def pack():
    rng.seed(7331653)
    return Image.merge("RGBA",(timber(),plaster(),masonry(),leaves())).tobytes()


if __name__ == "__main__":
    payload = pack()
    assert len(payload) == 4*SIZE*SIZE
    Path(sys.argv[1]).write_bytes(payload)
