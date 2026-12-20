"""Regional pigment map, baked shade and a tile of brush strokes for close views."""
from pathlib import Path
from random import Random
from math import hypot

from PIL import Image, ImageDraw, ImageFilter

from region import SIZE, CZ, district, load
from mipmaps import bake

out = Path("build")
world = load()
r = Random(world.doc["seed"])
scale = 2
width = 1024
radius = world.radius + 4
assert radius * 2 * scale == width
colors = ("#7da456","#c0a94c","#417858","#6f994a","#749554","#83994c","#548b71","#286667")
accents = ("#b4cc60","#ffcb5b","#548b49","#81b061","#81915c","#b08749","#63a76a","#32837a")


def uv(x,z):
    return round((x+radius)*scale),round((z-CZ+radius)*scale)


def oval(x,z,w,h):
    return uv(x-w,z-h),uv(x+w,z+h)


def line(points,radius,color):
    pts = [uv(x,z) for x,z in points]
    pen.line(pts,color,round(2*radius*scale),joint="curve")
    for x,z in points:
        pen.ellipse(oval(x,z,radius,radius),color)


im=Image.new("RGB",(width,width))
pen=ImageDraw.Draw(im)
for v in range(-radius+CZ,radius+CZ,4):
    for u in range(-radius,radius,4):
        k=district(u,v)
        pen.rectangle((uv(u,v),uv(u+4,v+4)),colors[k])
pen=ImageDraw.Draw(im,"RGBA")
for i in range(7300):
    x,z=r.uniform(-radius,radius),r.uniform(-radius+CZ,radius+CZ)
    k=district(x,z)
    pen.ellipse(oval(x,z,r.uniform(2,11),r.uniform(2,12)),
                r.choice((accents[k]+"74","#25555533","#f9c57826")))
im=im.filter(ImageFilter.GaussianBlur(8.5))
pen=ImageDraw.Draw(im,"RGBA")
# Fields are strips, with a strip of fallow ground between plantings.
for j,(x,z,c) in enumerate(((52,-76,"#bd8635"),(75,-94,"#d3a635"),(102,-64,"#be9347"),
                             (58,-54,"#69a04b"),(91,-42,"#8eaa45"),(119,-80,"#c1943c"))):
    for k in range(17):
        pen.line([uv(x+k,z),uv(x+k+2,z+15)],c+"8c",2)
        pen.line([uv(x+k,z),uv(x+k+1,z+13)],r.choice(("#693d3647","#ffde7738")))
# The old cut and the living river.
line([(128,-72),(128,28)],5.5,"#a68f49bd")
river=world.doc["river"]
for w,c in [(8.5,"#49987878"),(6,"#c8b467ae"),(4.1,"#53877adc"),(3,"#477f86")]:
    line(river,w,c)
    pen.ellipse(oval(-166,12,28+w,(28+w)/1.29),c)
for key,w,points in world.doc["roads"]:
    for m,c in ((1.51,"#7866364b"),(1.16,"#aa874fff"),(.82,"#d9aa6fff"),(.50,"#e7bf87bd")):
        line(points,w*m,c)
    for (x,z),(a,b) in zip(points,points[1:]):
        for k in range(round(hypot(a-x,b-z)*1.35)):
            u=r.random()
            q=x+(a-x)*u+r.uniform(-w,w)
            t=z+(b-z)*u+r.uniform(-w,w)
            pen.ellipse(oval(q,t,r.uniform(.1,.48),r.uniform(.12,.4)),r.choice(("#ffdf8e61","#8155325f")))
for i in range(50000):
    x,z=r.uniform(-radius,radius),r.uniform(-radius+CZ,radius+CZ)
    pen.ellipse(oval(x,z,r.uniform(.16,.8),r.uniform(.1,.45)),r.choice(("#fff38a27","#2d603422","#30354a15")))
shadow=Image.new("L",im.size)
d=ImageDraw.Draw(shadow)
for j in range(-world.side,world.side):
    for i in range(-world.side,world.side):
        for v in range(8):
            for u in range(8):
                x,z=SIZE*i+4*u,CZ+SIZE*j+4*v
                n=world.plant(x,z)
                if not n:
                    continue
                x+=(n&31)/8
                z+=(n>>5&31)/8
                h=(n>>14)/64
                if n>>10&15 == 4:
                    h*=.53
                d.ellipse(oval(x+.76*h,z-.65*h,1.98*h,2.15*h),106)
                d.ellipse(oval(x,z,.88*h,.83*h),181)
for _,name,kind,x,z,w,h,*_ in world.places:
    if w:
        d.ellipse(oval(x+.54*w,z-.5*w,w*1.6,(h or w)*1.61),137)
im=Image.composite(Image.new("RGB",im.size,"#182945"),im,shadow.filter(ImageFilter.GaussianBlur(2.06)))
# Blend both bakes against the same road and grass colours over the final
# 10 metres. Edge texels of the detailed 128 m center sample the outer atlas.
core=Image.open(out/"village.png").convert("RGB")
mask=Image.new("L",core.size)
ImageDraw.Draw(mask).rounded_rectangle((46,46,977,977),radius=188,fill=255)
edge=im.crop((384,384,640,640)).resize((1024,1024),Image.Resampling.BILINEAR)
core=Image.composite(core,edge,mask.filter(ImageFilter.GaussianBlur(17)))
core.save(out/"valley.png")
bake(out/"valley.bin",core)
im.paste(core.resize((256,256),Image.Resampling.BOX),(384,384))
im.save(out/"fields.png")
bake(out/"fields.bin",im)
# One repeating eight-metre square in texture unit 1. Mean ~188.
grain=Image.new("RGB",(128,128),"#bfbfbf")
pen=ImageDraw.Draw(grain)
for i in range(4400):
    x,z=r.randrange(128),r.randrange(128)
    k=r.randint(140,228)
    pen.line((x,z,x+r.randint(0,3),z+r.randint(0,1)),(k,k,k))
bake(out/"grain.bin",grain)
