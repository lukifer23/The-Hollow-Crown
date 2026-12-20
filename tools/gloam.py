"""Blackroot. Copper sunset behind a ring of trunks and lanterns."""
from math import cos, exp, hypot, pi, sin
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw

w,h=1024,256
rng=Random(172619)
img=Image.new("RGB",(w,h))
pen=ImageDraw.Draw(img)
fog=(62,121,149)


def color(a,b,t):
    return tuple(round(i+(j-i)*min(1.,max(0.,t))) for i,j in zip(a,b))


# Sky seen between two layers of giants. The ground fog matches the
# scene haze so the panorama has no bottom edge in an upward tilt.
for y in range(h):
    base=color((25,29,76),(149,124,182),y/96)
    base=color(base,(255,185,143),(y-96)/29)
    base=color(base,fog,(y-137)/51)
    pen.line((0,y,w,y),base)

for cx,cy in ((348,111),(790,134)):
    for y in range(20,180):
        for x in range(cx-162,cx+162):
            d=hypot(x-cx,(y-cy)*1.14)
            t=exp(-d/46)*.926 if d>18 else 1
            img.putpixel((x,y),color(img.getpixel((x,y)),(255,238,157),t))
for i in range(281):
    x,y=rng.randrange(w),rng.randrange(4,99)
    pen.point((x,y),rng.choice(("#eed6ed","#b1f9d2","#9ca2ea")))

for layer,(trunk,leaf,base) in enumerate((
        ("#846e9a","#997caa",102),("#4d547d","#5e6894",71),("#253457","#294d69",31))):
    for i in range(41-layer*10):
        x=rng.randrange(w)
        y=rng.randrange(base-28,base+49)
        r=rng.randrange(2+layer,5+layer*2)
        lean=rng.randrange(-23,26)
        for u in (x-w,x,x+w):
            pen.polygon([(u-r,200),(u+lean-r//2,y),(u+lean+r//2,y),(u+r,200)],trunk)
        for s in (-1,1):
            tip=x+lean+s*rng.randrange(12,36)
            top=y+rng.randrange(-6,14)
            size=rng.randrange(8,28)
            for offset in (-w,0,w):
                p=tip+offset
                pen.line([(x+lean+offset,top+28),(p-s*7,top+11),(p,top)],trunk,r//2+1)
                pen.polygon([(p-size,top),(p-4,top-size*.51),(p+size,top-1),
                             (p+size*.264,top+size*.31),(p-9,top+2)],leaf)
                if layer==2:
                    pen.line([(p,top),(p,top+19)],leaf)
                    pen.ellipse([p-1,top+17,p+1,top+21],"#ffd994")
for y in range(60,225):
    for x in range(w):
        ribbon=sin(10*pi*x/w)*7+cos(18*pi*x/w)*4
        t=(y+ribbon-64)/124
        img.putpixel((x,y),color(img.getpixel((x,y)),fog,t**2 if t>0 else 0))

out=Path("build")
out.mkdir(exist_ok=True)
img.save(out/"gloam.png")
(out/"gloam.bin").write_bytes(img.tobytes())
