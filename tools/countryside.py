"""Paint regional roads, snow and vegetation. One little-endian RGB565 tile per landscape."""
from mipmaps import bake
import math
from pathlib import Path
from random import Random
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFilter

name = sys.argv[1]
farm = name == 'windmere'
winter = name == 'winter'
river = name == 'falls'
bough = name == 'bellbough'
forest = name == 'blackroot' or bough
march = name == 'march'
data = (Path(sys.argv[2]).read_text() if len(sys.argv) > 2 else
        subprocess.check_output(['build/survey', name], text=True))
trees, trails, elders = [], [], []
for line in data.splitlines():
    key,*values=line.split()
    {'T':trees,'P':trails,'E':elders}[key].append(tuple(map(float,values)))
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
if winter:
    palette=('#e9f4ff','#c0dff4','#cee0fa','#dbeff4','#b9d2ee','#e1edfe')
if forest:
    palette=('#264660','#1f3850','#295666','#3e506a','#28635c','#195555')
if bough:
    palette=('#263b52','#293555','#26555b','#405267','#263d4e','#28716c')
if march:
    palette=('#b9a88f','#a89a8b','#c4b094','#9c948d','#b3a089','#ab9f94')
im=Image.new('RGB',(size,size),palette[1])
pen=ImageDraw.Draw(im)
for i in range(2270):
    x,z=rand(-64,64),rand(-40,88)
    pen.polygon(leaf(x,z,rand(2,7),rand(2,5)),rng.choice(palette))
if farm:
    for j in range(4):
        x=15+5*j
        pen.rectangle([uv(x-1.64,17),uv(x+1.64,50)],'#90783b')
elif river:
    for i in range(1500):
        x=rand(-64,64)
        z=rand(59,85)
        pen.polygon(leaf(x,z,rand(.9,4.5),rand(1,2)),rng.choice(('#457496','#65909e','#739989')))
im=im.filter(ImageFilter.GaussianBlur(3))
pen=ImageDraw.Draw(im,'RGBA')
flakes=((248,245,255,129),(61,130,166,32),(133,181,217,76)) if winter else (
    (221,216,114,70),(31,95,70,52),(178,204,109,56))
if forest:
    flakes=((55,178,146,41),(101,220,196,36),(132,89,191,55),(22,23,51,36))
if march:
    flakes=((92,122,104,40),(228,208,170,46),(108,98,112,38))
for i in range(21600):
    x,z=rand(-64,64),rand(-40,88)
    pen.polygon(leaf(x,z,rand(.15,.86),rand(.085,.49)),
                rng.choice(flakes))
if farm:
    for w,c in [(13,'#beae64'),(12.3,'#e5c981'),(11.5,'#bc955e'),(10.7,'#5d8d73')]:
        pen.ellipse([uv(-10-w,-10-w/1.55),uv(-10+w,-10+w/1.55)],c)
    for i in range(860):
        x,z=rand(-26,-4),rand(-23,8)
        if math.hypot(x+10,(z+10)*1.55)>14:
            pen.polygon(leaf(x,z,.29,.16),rng.choice(('#b2a973','#9fb16e','#887798')))
elif river:
    for w,c in [(6.3,'#7a9e77'),(5.25,'#abb990'),(4.82,'#d2c49f'),(4.1,'#699e8e')]:
        pen.rectangle([uv(-w,-40),uv(w,62)],c)
    for i in range(1410):
        x,z=rng.choice((-1,1))*rand(3.76,6.22),rand(-40,62)
        pen.polygon(leaf(x,z,rand(.12,.51),.19),rng.choice(('#acb7a1','#d2d4af','#779681')))
elif winter:
    for i in range(462):
        x,z=rand(-58,58),rand(-33,82)
        pen.polygon([uv(x,z),uv(x+rand(.88,4.58),z+rand(-.6,.6)),uv(x+.43,z+.13)],
                    (248,253,253,177))
    for w,c in [(14.8,'#b7d8f2'),(14.4,'#8abbde'),(13.8,'#608fc0'),(13.57,'#5a9fc3')]:
        pen.rounded_rectangle([uv(-w,26-w),uv(w,26+w)],3,c)
    # Two short rails of a sledge run lead away from the door.
    for i in (-1,1):
        pen.line([uv(-8+i*.4,-4),uv(-6+i*.4,-10),uv(-4+i*.4,-11),uv(0,-13)],'#82a4c4',1)
if forest:
    # Silvery secondary veins and carpets of purple wood sorrel.
    for i in range(182):
        x,z=rand(-60,60),rand(-34,77)
        for j in range(13):
            u,v=rand(-1,1),rand(-.73,.73)
            pen.polygon(leaf(x+u,z+v,.211,.205),rng.choice(((213,98,211,179),(79,213,176,203))))
    for x,z,r in elders:
        for j in range(12):
            a=j*math.pi/6.+.42
            pts=[uv(x,z)]
            for n in range(1,6):
                a+=rand(-.31,.31)
                u=x+math.cos(a)*r*.48*n
                v=z+math.sin(a)*r*.48*n
                pts.append(uv(u,v))
            for n,tone in enumerate(('#1c2438','#664064','#457472')):
                pen.line(pts,tone,width=6-n*2,joint='curve')
# Footpaths follow exactly the same authored lines as the clearance mask.
for radius,*points in trails:
    path=list(zip(points[::2],points[1::2]))
    colors=('#bf984f','#daa65c','#efc077') if farm else ('#90866e','#aba183','#d6c195')
    if winter:
        colors=('#98b7cf','#b99586','#e6c7a3')
    if forest:
        colors=('#1d3542','#a0656c','#885862')
    for t,c in zip((1,.81,.64),colors):
        pen.line([uv(*v) for v in path],c,width=round(radius*px*2*t),joint='curve')
    for (a,b),(c,d) in zip(path,path[1:]):
        length=math.hypot(c-a,d-b)
        for i in range(int(length*(6 if forest else 19))):
            f,t=rand(0,1),rand(-radius,radius)/length
            x,z=a+(c-a)*f+(d-b)*t,b+(d-b)*f-(c-a)*t
            col=rng.choice(((69,53,46,53),(250,225,148,118),(122,103,80,67)))
            if forest:
                col=rng.choice(((29,47,50,71),(247,168,85,38),(83,60,81,102)))
            pen.polygon(leaf(x,z,rand(.05,.36),rand(.05,.27)),col)
        if forest:
            # Inlaid, rounded root steps with soft edges and a line
            # of lighter wood between the feet of the walker.
            dx,dz=(c-a)/length,(d-b)/length
            for j in range(round(length)):
                x,z=a+dx*(j+.55),b+dz*(j+.55)
                edge=radius*rand(.56,.677)
                def stone(t,u):
                    return uv(x+t*dx+u*dz,z+t*dz-u*dx)
                points=[stone(-.451,-edge*.77),stone(-.26,-edge),stone(.223,-edge),
                        stone(.381,-edge*.563),stone(.41,edge*.67),
                        stone(.23,edge),stone(-.276,edge),stone(-.356,edge*.677)]
                pen.polygon(points,rng.choice(('#bf8169','#e09d6e','#c38970','#cf8968')))
                pen.line([stone(-.39,-edge*.34),stone(-.39,edge*.64)],'#ecaf7c')
                for sign in (-1,1):
                    if not j%3:
                        pen.point(stone(0,sign*radius*.892),'#e3ab66')
if march:
    # Worn flagstones in offset courses, bright at the crown of each street,
    # with damp green joints. The quays cut this picture to shape.
    for j in range(int(128/1.1)):
        z=-40+1.1*j
        x=-64+(j%2)*.8
        while x<64:
            w=rand(1.1,2.1)
            tone=rng.choice(('#cdb995','#bfae93','#d6c19b','#b5a694','#c8ad86'))
            pen.polygon([uv(x+.09,z+.1),uv(x+w-.12,z+.08),uv(x+w-.08,z+1),uv(x+.11,z+1.02)],tone)
            pen.line([uv(x+.12,z+1.0),uv(x+w-.12,z+1.0)],'#d9c5a0',1)
            if rand(0,1)<.17:
                pen.polygon(leaf(x+w*.5,z+.5,rand(.1,.34),rand(.08,.2)),'#7f9a80')
            x+=w
    for x,z,r,c in ((-6,17.5,2.6,'#4e8f98'),(25,20,2.2,'#4e8f98'),(-16,52,1.7,'#b8614c'),(-8,-17,1.7,'#b8614c')):
        # A compass of coloured stone in each square.
        for i in range(8):
            a=i*math.pi/4
            q=r*(1.15 if i%2==0 else .72)
            pen.polygon([uv(x,z),uv(x+math.cos(a-.24)*q*.45,z+math.sin(a-.24)*q*.45),
                         uv(x+math.cos(a)*q,z+math.sin(a)*q),
                         uv(x+math.cos(a+.24)*q*.45,z+math.sin(a+.24)*q*.45)],c if i%2==0 else '#e7cf94')
sun=Image.new('L',im.size)
pen=ImageDraw.Draw(sun)
for x,z,r,k in trees:
    pen.polygon(leaf(x+.18*r,z-.18*r,r,r),117)
    if k!=4:
        pen.polygon(leaf(x+1.3*r,z-1.58*r,r*1.94,r*1.68),91)
if farm:
    pen.polygon([uv(-20,21),uv(-20,18),uv(-12,10),uv(-6,13),uv(-15,25)],90)
elif winter:
    for x,z in [(-8,-4),(25,6)]:
        pen.rounded_rectangle([uv(x-4,z-5),uv(x+6,z+4)],8,99)
    for i in (-1,1):
        pen.polygon([uv(i*4.8-1,58),uv(i*4.8+1,58),uv(i*4.8+4.8,53)],100)
    pen.ellipse([uv(-5.83,60),uv(9,70)],110)
elif river:
    pen.rectangle([uv(5,23),uv(15,32)],124)
    pen.rectangle([uv(-5,10),uv(6,14)],103)
if forest:
    for x,z,r in elders:
        pen.ellipse([uv(x-r*1.28,z-r*1.28),uv(x+r*1.28,z+r*1.28)],125)
im=Image.composite(Image.new('RGB',im.size,'#1e3950'),im,sun.filter(ImageFilter.GaussianBlur(1.6)))
path=Path('build')/name
im.save(path.with_suffix('.png'))
bake(path.with_suffix('.bin'), im)
