#!/usr/bin/env python3
"""Bake the folded mountain panorama and two seamless cloud fields for Metal."""
from pathlib import Path
import math
import random
import sys
from PIL import Image, ImageDraw, ImageChops

WIDTH, HEIGHT, SAMPLE = 4096, 512, 2
rng = random.Random(924557)
# Luminance and premultiplied coverage let the Metal sky choose the
# palette at the current hour. The panorama wraps at due south.
plate = Image.new("LA", (WIDTH*SAMPLE,HEIGHT*SAMPLE), (0,0))
pen = ImageDraw.Draw(plate)


def paint(points, light):
    edges = [x for x,_ in points]
    for offset in ((0, WIDTH) if min(edges)<0 else (0, -WIDTH) if max(edges)>=WIDTH else (0,)):
        poly = [(round((x+offset)*SAMPLE), round(y*SAMPLE)) for x,y in points]
        pen.polygon(poly, (int(light),255))


def peak(x, y, width, light, snow):
    left, right = width*rng.uniform(.61,.97), width*rng.uniform(.73,1.16)
    # Follow a broken line to the shoulder, then give each face a return
    # slope and each snow field an irregular tongue on the shaded side.
    rise = min(HEIGHT-y, (left+right)*.4)
    top = (x,y)
    elbow = (x+.155*right, y+.19*rise)
    toe = (x-.06*left, y+.54*rise)
    start = (x-.31*left,y+.38*rise)
    shelf = (x+.57*right,y+.51*rise)
    base = (x+.4*right,y+rise)
    dark = light*rng.uniform(.62,.81)
    paint([(x-left,HEIGHT),(x-left,y+rise),(x-.52*left,y+.47*rise),start,
           top,shelf,(x+right,y+rise),(x+right,HEIGHT)], light)
    paint([top,shelf,(x+right,y+rise),base,toe,elbow],dark)
    paint([top,start,(x-.46*left,y+.82*rise),toe],light*1.09)
    paint([shelf,(x+right,y+rise),(x+.54*right,y+.69*rise)],light*.92)
    paint([start,(x-.57*left,y+.74*rise),(x-.12*left,y+.49*rise)],light*.9)
    for _ in range(3):
        d=rng.uniform(.44,.64)
        paint([(x+d*right,y+.97*d*rise),(x+(d+.17)*right,y+(d+.34)*rise),
               (x+(d+.13)*right,y+(d+.17)*rise)],dark*1.13)
    if snow:
        k = rng.uniform(.77,1.23)
        paint([top,(x-.305*left*k,y+.37*rise*k),(x-.147*left*k,y+.256*rise*k),
               (x-.173*left*k,y+.411*rise*k),(x-.018*left*k,y+.245*rise*k),
               (x+.033*right,y+.287*rise*k),elbow],246)
        paint([top,elbow,(x+.085*right,y+.362*rise*k),(x+.228*right,y+.249*rise),
               (x+.327*right*k,y+.292*rise*k)],199)


for layer,(n,mid,lum) in enumerate(((28,192,162),(38,233,112),(54,275,71))):
    step = WIDTH/n
    for i in range(n):
        x = step*(i+rng.uniform(.14,.86))
        a = x*2*math.pi/WIDTH
        y = mid + 16*math.sin(4*a) + 13*math.cos(11*a) + rng.uniform(-26,22)
        w = step*rng.uniform(1.16,1.81)
        peak(x,y,w,lum+rng.uniform(-7,7),layer==0 and y<213)
        if layer==2:
            for j in range(50):
                u=x+(j-25)*w/33
                base = y+abs(x-u)*.91+21+rng.uniform(0,8)
                h=rng.uniform(5,19)
                paint([(u-3,base),(u,base-h),(u+3,base)],rng.randint(33,59))

# Resize the luminance and coverage separately to preserve premultiplication.
plane = Image.merge("LA", [ch.resize((WIDTH,HEIGHT), Image.Resampling.LANCZOS)
                           for ch in plate.split()])
Path(sys.argv[1]).write_bytes(plane.tobytes())


def cloud():
    field = Image.new("L",(512,512),128)
    # Each octave samples a periodic lattice. Centre the bicubic taps
    # over the padded tile so the drift can pass the seam in either axis.
    for n, gain in ((6,.41),(12,.26),(24,.16),(48,.09),(96,.055),(192,.025)):
        values = [rng.random()*246 for _ in range(n*n)]
        pad = Image.new("L",(n+4,n+4))
        pad.putdata([int(values[((j-2)%n)*n+(i-2)%n])
                     for j in range(n+4) for i in range(n+4)])
        wave = pad.resize((512,512),Image.Resampling.BICUBIC,box=(2,2,n+2,n+2))
        field = ImageChops.add(field, wave.point(lambda v: 128+gain*(v-123)),offset=-128)
    return field


Path(sys.argv[2]).write_bytes(Image.merge("LA",(cloud(),cloud())).tobytes())
