"""Paint Hearthvale at eight texels per metre using the simulation's survey."""
from array import array
import math
from pathlib import Path
from random import Random
import sys
from PIL import Image, ImageDraw, ImageFilter

rng=Random(412407)
rand=rng.uniform
pick=rng.choice
out=Path('build')
size=1024
scale=size/128
im=Image.new("RGB",(size,size),"#89ae53")
draw=ImageDraw.Draw(im)
trees=[]
houses=[]
road=[]
trails=[]
for line in (out/"survey.txt").read_text().splitlines():
    what,*fields=line.split()
    {"T":trees,"H":houses,"R":road,"P":trails}[what].append(tuple(map(float,fields)))


def xy(x,z):
    return (round((x+64)*scale),round((z+40)*scale))


def shape(x,z,w,h,n=9,rough=.2):
    v=[]
    for j in range(n):
        t=math.tau*j/n
        r=rand(1-rough,1+rough)
        v.append(xy(x+math.sin(t)*w*r,z+math.cos(t)*h*r))
    return v


def swatch(x,z,rx,rz,c,n=9):
    draw.polygon(shape(x,z,rx,rz,n),c)


def strip(points,radius,c,roughness=.12):
    points=list(points)
    left,right=[],[]
    for i,(x,z) in enumerate(points):
        a=points[max(0,i-1)]
        b=points[min(len(points)-1,i+1)]
        dx,dz=b[0]-a[0],b[1]-a[1]
        q=(radius+rand(-roughness,roughness))/max(.01,math.hypot(dx,dz))
        left.append(xy(x+dz*q,z-dx*q))
        right.append(xy(x-dz*q,z+dx*q))
    draw.polygon(left+right[::-1],c)


for i in range(1450):
    x,z=rand(-64,64),rand(-40,88)
    forest=abs(x)>18 or z>35
    color=pick(("#598d49","#7ba653","#6b9748","#418267","#769e49")) if forest else pick(
        ("#82ac50","#9dbd56","#8fb85c","#9ab150","#7a9f47"))
    swatch(x,z,rand(1,5),rand(1,3),color)
im=im.filter(ImageFilter.GaussianBlur(8))
draw=ImageDraw.Draw(im,"RGBA")
# Broken brush marks in the sward and the occasional patch of clover.
for i in range(38500):
    x,z=rand(-64,64),rand(-40,88)
    r=rand(.05,.52)
    shade=pick(((62,109,71,43),(162,207,64,56),(229,216,101,40),(71,132,72,63)))
    swatch(x,z,r,r*.58,shade,5)
for i in range(15000):
    x,z=rand(-64,64),rand(-40,88)
    c=pick(((255,248,132,64),(67,112,50,75),(207,255,115,71)))
    draw.line([xy(x,z),xy(x+.16,z+.13)],fill=c,width=1)

# A sand bar, dark wet edge and mixed gravel on both banks.
bank=[(x,28) for x in range(-64,65)]
strip(bank,4.45,"#91a955",.38)
strip(bank,4.0,"#baaa70",.32)
strip(bank,3.4,"#c8b583",.16)
strip(bank,2.9,"#887965",.13)
for i in range(1420):
    x,z=rand(-64,64),28+pick((-1,1))*rand(2.7,4.1)
    r=rand(.03,.19)
    swatch(x,z,r,r*.7,pick(("#aca679","#e0c799","#a89a71")),5)

# Local paths into the forge, cottage, inn and farmyard; long meadow walks
# follow the lamp and the ruined tower. The broad road follows the C curve.
paths=[
    [(-1,-15.7),(2,-15.9),(5,-16.9),(8,-16.9),(10,-15)],
    [(-1.1,-12),(-4,-12.5),(-6,-13.9),(-9,-13.1)],
    [(-1.4,-8),(2,-8.6),(5,-8.25),(8,-7.8)],
    [(1,1),(4,1),(6,.4),(9,.3),(12,3)],
    [(0,-2),(-4,-1.5),(-7,-.7),(-10,.46),(-12,2)],
    [(0,7),(-4,8.6),(-7,10.5),(-7,13.5)],
    [(0,12),(3.6,13.5),(8.4,12.9),(12,12.6),(17,14.1)],
    [(0,19),(-4,20),(-5.4,22),(-6,24.6)],
    [(-4,20),(-7,20),(-10,21),(-14,18),(-17,17),(-20.8,18.9)],
    [(2.5,40),(-2,40.5),(-6,41.6),(-9,42)]
]
for path in paths:
    strip(path,.96,(177,166,86,160))
    strip(path,.66,(205,170,113,220))
    strip(path,.42,(230,190,131,180))
for radius,*points in trails:
    path=list(zip(points[::2],points[1::2]))
    strip(path,radius,(177,151,92,160))
    strip(path,radius*.77,(219,178,118,210))
    for i in range(1150):
        x=rand(-51,51)
        r=rand(.05,.26)
        swatch(x,12+rand(-1.54,1.54),r,r*.63,pick(((146,114,74,92),(255,206,147,121))),5)
swatch(-.45,0,4.5,5.2,"#c4a570",20)
for w,c in [(2.1,(197,177,87,100)),(1.88,"#b79860"),(1.73,"#d8aa68"),(1.48,"#e5bb7a")]:
    strip(road,w,c)
for s in (-1,1):
    for j in range(0,len(road)-7,7):
        if rng.random()<.84:
            strip([(x+s*.78,z) for x,z in road[j:j+8]],.148,(156,87,56,38),.066)
for k in range(2750):
    x,z=pick(road)
    dx=rand(-2.1,2.1)
    r=rand(.075,.23)
    c=pick(((254,219,145,122),(209,139,77,130),(166,111,65,80),(241,197,130,175)))
    swatch(x+dx,z+rand(-.27,.27),r*1.3,r*.66,c,5)
# Pairs of sunken stones at irregular intervals.
for i in range(560):
    x,z=pick(road)
    x+=pick((-1,1))*rand(1.2,2.04)
    r=rand(.049,.15)
    swatch(x,z+.085,r*1.3,r,(124,76,48,118),5)
    swatch(x,z,r*1.2,r*.85,(252,215,154,176),6)

# Baked contact darkening and directional canopy shapes. Keep these quiet
# enough that a creature moving under a tree still reads clearly.
occlusion=Image.new("L",im.size)
shadow=ImageDraw.Draw(occlusion)
for x,z,r,k in trees:
    if k==4:
        shadow.polygon(shape(x+.32*r,z-.29*r,1.41*r,1.18*r),116)
        continue
    shadow.polygon(shape(x+.66*r,z-.28*r,1.56*r,1.75*r),74)
    shadow.polygon(shape(x+1.42*r,z-1.96*r,1.77*r,1.52*r,13,.29),90)
    shadow.polygon(shape(x,z,.86*r,.79*r),133)
for x,z,w,d,h in [*houses,(-3,1,1.26,1.67,6),(8,69,4,4,15)]:
    w+=.31; d+=.32
    shadow.polygon([xy(x-w,z+d),xy(x+w,z+d),xy(x+w+h*.48,z+d-h*.65),
                    xy(x+w+h*.48,z-d-h*.65),xy(x-w+h*.38,z-d-h*.65),
                    xy(x-w,z-d)],109)
    shadow.rectangle((xy(x-w,z-d),xy(x+w,z+d)),163)
occlusion=occlusion.filter(ImageFilter.GaussianBlur(2.65))
im=Image.composite(Image.new("RGB",im.size,"#193a50"),im,occlusion)
im.save(out/"valley.png",compress_level=2)
# RGB565 stores twice as many texels per byte as RGBA8 on the target.
raw=iter(im.tobytes())
packed=array("H",((r>>3)<<11|(g>>2)<<5|(b>>3) for r,g,b in zip(raw,raw,raw)))
if sys.byteorder!="little":
    packed.byteswap()
assert len(packed)==size*size and packed.itemsize==2
(out/"valley.bin").write_bytes(packed.tobytes())
