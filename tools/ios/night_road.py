"""The wardens' midnight paper. All puzzle paths and lamps are drawn live."""

import math
from pathlib import Path
import random
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageChops, ImageDraw

from block_texture import compress


SIZE = W, H = 2048, 960


def river(y):
    return 840 + 230 * math.sin(y / 209 + 1.3) + 56 * math.cos(y / 65) + y * .45


def sheet():
    rng = random.Random(378228)
    im = Image.new("RGB", SIZE, "#204349")
    p = ImageDraw.Draw(im)
    # Contours run down the valley into the edge of the sheet.
    for sign in (1, -1):
        for k in range(11):
            edge = []
            for y in range(-8, H+10, 5):
                bank = 130+84*k+34*math.sin(k+y/120)+13*math.cos(k+y/47)
                edge.append((round(river(y)+sign*bank), y))
            fill = ("#1b3c43", "#204549", "#193b42", "#20474b")[k % 4]
            p.polygon(edge+[(W if sign>0 else 0, H+10), (W if sign>0 else 0, -8)], fill=fill)
            p.line(edge, fill="#305357", width=2)
    for y in range(H):
        cx = river(y)
        half = 59 + 13*math.sin(y/79) - 8*math.cos(y/58)
        for offset, tone in [(15, "#234449"), (9, "#507476"), (5, "#152f40"), (0, "#124158"), (-15, "#194a5e")]:
            p.line((cx-half-offset, y, cx+half+offset, y), tone)
    for _ in range(225):
        y = rng.randrange(H)
        x = round(river(y))+rng.randint(-45, 45)
        p.line((x-7, y, x+rng.randrange(3, 24), y), rng.choice(("#376475", "#356172", "#275364")), 2)
    # Small triangular spruces are grouped along ridges, with one
    # lit slope per crown and a trunk breaking the shadow on the path.
    for x0, y0 in [(100, 224), (215, 330), (436, 700), (621, 781), (771, 60),
                   (1260, 467), (1447, 444), (1570, 852), (1803, 189), (2010, 670),
                   (1720, 90), (58, 820), (482, 150), (980, 721), (1917, 924)]:
        grove = [(rng.randrange(x0-163, x0+161), rng.randrange(y0-122, y0+122))
                 for _ in range(36)]
        for x,y in sorted(grove, key=lambda pair: pair[1]):
            if abs(x-river(y))<110:
                continue
            r = rng.randint(13, 29)
            p.ellipse((x-r,y-9,x+r,y+5), fill="#19313a")
            p.rectangle((x-2,y-20,x+3,y+2), fill="#776146")
            cool = rng.choice(("#317068", "#3f7163", "#346560", "#497564"))
            for i in range(3):
                h, a = y-8-i*r*.82, r-i*r*.18
                p.polygon(((x-a,h), (x,h-r*1.85), (x+a,h)), fill="#153541")
                p.polygon(((x-a,h), (x,h-r*1.85), (x-1,h-4)), fill=cool)
                p.line((x-a,h,x,h-r*1.85), "#568475", width=2)
    for _ in range(400):
        x,y = rng.randrange(W),rng.randrange(H)
        if abs(x-river(y))<120:
            continue
        n = rng.randrange(3,10)
        p.line((x-n,y+2,x,y-3,x+n,y+1), "#41605b", width=2)
    for _ in range(90):
        x,y = rng.randrange(W),rng.randrange(H)
        r=rng.randint(1,4)
        p.polygon(((x-r,y),(x-1,y-1),(x,y-2*r),(x+1,y-1),
                   (x+r,y),(x+1,y+1),(x,y+2*r),(x-1,y+1)),fill="#a78e59")
    for step, strength in ((45,16),(9,9),(1,12)):
        w,h=W//step,H//step
        field=Image.frombytes("L",(w,h),rng.randbytes(w*h))
        field=field.point([128+round((v-128)*strength/256) for v in range(256)])
        im=ImageChops.add(im,field.resize(SIZE,Image.Resampling.BICUBIC).convert("RGB"),offset=-128)
    return im


if __name__=="__main__":
    with TemporaryDirectory() as work:
        Path(sys.argv[1]).write_bytes(b"".join(compress(Path(work),sheet(),0)))
