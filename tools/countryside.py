"""Paint the west and east roads. One little-endian RGB565 tile per landscape."""
from array import array
import math
from pathlib import Path
from random import Random
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFilter

name = sys.argv[1]
farm = name == 'windmere'
data = subprocess.check_output(['build/survey',name],text=True)
trees, trails = [], []
for line in data.splitlines():
    key,*values=line.split()
    {'T':trees,'P':trails}[key].append(tuple(map(float,values)))
rng=Random(362100 + farm)
rand=rng.uniform
px=4
size=128*px
def uv(x,z):
    return round((x+64)*px),round((z+40)*px)

def leaf(x,z,w,h):
    ring=[]
    for j in range(8):
        a=j*math.pi/4
        r=rand(.73,1.26)
        ring.append(uv(x+w*math.cos(a)*r,z+h*math.sin(a)*r))
    return ring

palette=('#a3b653','#98bb61','#b3be5c','#66a555','#d9b661','#99b24c') if farm else (
    '#398279','#51965c','#37876b','#648575','#6f9c61','#6aab82')
im=Image.new('RGB',(size,size),palette[1])
pen=ImageDraw.Draw(im)
for i in range(2270):
    x,z=rand(-64,64),rand(-40,88)
    pen.polygon(leaf(x,z,rand(2,7),rand(2,5)),rng.choice(palette))
if farm:
    for j in range(4):
        x=15+5*j
        pen.rectangle([uv(x-1.64,17),uv(x+1.64,50)],'#90783b')
else:
    for i in range(1500):
        x=rand(-64,64)
        z=rand(59,85)
        pen.polygon(leaf(x,z,rand(.9,4.5),rand(1,2)),rng.choice(('#457496','#65909e','#739989')))
im=im.filter(ImageFilter.GaussianBlur(3))
pen=ImageDraw.Draw(im,'RGBA')
for i in range(21600):
    x,z=rand(-64,64),rand(-40,88)
    pen.polygon(leaf(x,z,rand(.15,.86),rand(.085,.49)),
                rng.choice(((221,216,114,70),(31,95,70,52),(178,204,109,56))))
if farm:
    for w,c in [(13,'#beae64'),(12.3,'#e5c981'),(11.5,'#bc955e'),(10.7,'#5d8d73')]:
        pen.ellipse([uv(-10-w,-10-w/1.55),uv(-10+w,-10+w/1.55)],c)
    for i in range(860):
        x,z=rand(-26,-4),rand(-23,8)
        if math.hypot(x+10,(z+10)*1.55)>14:
            pen.polygon(leaf(x,z,.29,.16),rng.choice(('#b2a973','#9fb16e','#887798')))
else:
    for w,c in [(6.3,'#7a9e77'),(5.25,'#abb990'),(4.82,'#d2c49f'),(4.1,'#699e8e')]:
        pen.rectangle([uv(-w,-40),uv(w,62)],c)
    for i in range(1410):
        x,z=rng.choice((-1,1))*rand(3.76,6.22),rand(-40,62)
        pen.polygon(leaf(x,z,rand(.12,.51),.19),rng.choice(('#acb7a1','#d2d4af','#779681')))
# Footpaths follow exactly the same authored lines as the clearance mask.
for radius,*points in trails:
    path=list(zip(points[::2],points[1::2]))
    colors=('#bf984f','#daa65c','#efc077') if farm else ('#90866e','#aba183','#d6c195')
    for t,c in zip((1,.81,.64),colors):
        pen.line([uv(*v) for v in path],c,width=round(radius*px*2*t),joint='curve')
    for (a,b),(c,d) in zip(path,path[1:]):
        length=math.hypot(c-a,d-b)
        for i in range(int(length*19)):
            f,t=rand(0,1),rand(-radius,radius)/length
            x,z=a+(c-a)*f+(d-b)*t,b+(d-b)*f-(c-a)*t
            col=rng.choice(((69,53,46,53),(250,225,148,118),(122,103,80,67)))
            pen.polygon(leaf(x,z,rand(.05,.36),rand(.05,.27)),col)
sun=Image.new('L',im.size)
pen=ImageDraw.Draw(sun)
for x,z,r,k in trees:
    pen.polygon(leaf(x+.18*r,z-.18*r,r,r),117)
    if k!=4:
        pen.polygon(leaf(x+1.3*r,z-1.58*r,r*1.94,r*1.68),91)
if farm:
    pen.polygon([uv(-20,21),uv(-20,18),uv(-12,10),uv(-6,13),uv(-15,25)],90)
else:
    pen.rectangle([uv(5,23),uv(15,32)],124)
    pen.rectangle([uv(-5,10),uv(6,14)],103)
im=Image.composite(Image.new('RGB',im.size,'#1e3950'),im,sun.filter(ImageFilter.GaussianBlur(1.6)))
path=Path('build')/name
im.save(path.with_suffix('.png'))
rgb=iter(im.tobytes())
raw=array('H', ((r>>3)<<11 | (g>>2)<<5 | (b>>3) for r,g,b in zip(rgb,rgb,rgb)))
if sys.byteorder!='little':
    raw.byteswap()
assert len(raw)*raw.itemsize==size*size*2
path.with_suffix('.bin').write_bytes(raw.tobytes())
