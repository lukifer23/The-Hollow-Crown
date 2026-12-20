"""Regional pigment map, baked shade and a tile of brush strokes for close views."""
from pathlib import Path
from random import Random
from math import hypot, sin
import bellcut

from PIL import Image, ImageDraw, ImageFilter

from region import SIZE, CZ, district, load
from mipmaps import bake

out = Path("build")
world = load()
r = Random(world.doc["seed"])
south = Random(world.doc["seed"] ^ 0xb311)
watch = Random(world.doc['seed'] ^ 0xc17a)
coast = Random(world.doc["seed"] ^ 0x5a17)
scale = 2
width = 1024
radius = world.radius + 4
assert radius * 2 * scale == width
colors = ("#7da456","#c0a94c","#417858","#6f994a","#749554","#83994c","#548b71","#286667",
          "#ac6551","#c39472","#407a74","#786278","#a9c393","#b88673", "#768275", "#a98947", "#706882")
accents = ("#b4cc60","#ffcb5b","#548b49","#81b061","#81915c","#b08749","#63a76a","#32837a",
           "#dd8e4c","#efc786","#307263","#ce8167","#f1ebc6","#efbc83", "#bbcd8c", "#f6b446", "#ab9fb0")


def uv(x,z):
    return round((x+radius)*scale),width+round((z-CZ+radius)*scale)


def oval(x,z,w,h):
    return uv(x-w,z-h),uv(x+w,z+h)


def line(points,radius,color):
    pts = [uv(x,z) for x,z in points]
    pen.line(pts,color,round(2*radius*scale),joint="curve")
    for x,z in points:
        pen.ellipse(oval(x,z,radius,radius),color)


# One continuous painting through the cut, then separate power-of-two crops.
# Keep random brush strokes in their own stream per survey.
im=Image.new("RGB",(width*3//2,width*2))
pen=ImageDraw.Draw(im)
for v in range(-3*radius+CZ,radius+CZ,4):
    for u in range(-radius,2*radius if -172<=v<=92 else radius,4):
        k=district(u,v)
        pen.rectangle((uv(u,v),uv(u+4,v+4)),colors[k])
pen=ImageDraw.Draw(im,"RGBA")
for i in range(7300):
    x,z=r.uniform(-radius,radius),r.uniform(-radius+CZ,radius+CZ)
    k=district(x,z)
    pen.ellipse(oval(x,z,r.uniform(2,11),r.uniform(2,12)),
                r.choice((accents[k]+"74","#25555533","#f9c57826")))
for i in range(2030):
    x,z=south.uniform(-138,138),south.uniform(-488,-229)
    k=district(x,z)
    pen.ellipse(oval(x,z,south.uniform(2,9),south.uniform(1,10)),
                south.choice((accents[k]+"74","#6b374843","#f3d76b30")))
for i in range(2450):
    x,z=coast.uniform(-138,138),coast.uniform(-744,-481)
    k=district(x,z)
    pen.ellipse(oval(x,z,coast.uniform(2,6),coast.uniform(1,11)),
                coast.choice((accents[k]+"9a","#50616b43","#f3d76b30")))
for i in range(2330):
    x,z=watch.uniform(247,520),watch.uniform(-172,91)
    k=district(x,z)
    pen.ellipse(oval(x,z,watch.uniform(2,15),watch.uniform(1,5)),
                watch.choice((accents[k]+"81","#debb7343","#30404249")))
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
# Ribbons of salt, exposed rock strata and drifts of sand beneath the
# old runners. Long broken lines follow changes in elevation.
for d in (-1,1):
    for strand in range(14):
        offset = 13+south.random()*39
        points = [(bellcut.bend(z)+d*(offset+3*sin(z*.124+strand*.33)),z)
                  for z in range(-448,-236,3)]
        line(points,south.uniform(.38,1.4),south.choice(("#f0966032","#6e434933","#ffdf8e22")))
cut=[(bellcut.bend(z),z) for z in range(-452,-235,2)]
for w,c in ((10.7,"#79545561"),(8.7,"#fde3a731"),(7.4,"#eed4ac80"),(4.9,"#fad8b242")):
    line(cut,w,c)
for k in range(1770):
    z=south.uniform(-452,-244)
    x=bellcut.bend(z)+south.uniform(-10,10)
    line([(x,z),(x+.56,z+south.uniform(.2,2.17))],.28,
         south.choice(("#fff9e5ba","#a5868159","#dea15f5f")))
# Tide lines. Paint from the relief sampled by the game. The white
# band follows the water even where the causeway cuts through the bay.
for z in range(-668,-519):
    for x in range(-51,52):
        y=world.level(x,z)/256 + coast.uniform(-.17,.17)
        if y<3.3:
            c=("#438b9f" if y<.54 else "#69c6c7" if y<1.2 else
               "#fffae2" if y<2 else "#e8d8b8" if y<2.57 else "#f5de9b64")
            pen.rectangle((uv(x-.5,z-.5),uv(x+.5,z+.5)),c)
# Pale beds of exposed stone break through turf on the cut faces.
for z in range(-168,89,2):
    for x in range(242,513,2):
        h=world.level(x,z)/256
        rise=hypot(h-world.level(x+2,z)/256,h-world.level(x,z+2)/256)
        if rise<1.73:
            continue
        c=("#79697c" if int(h/6)%2 else "#544e66") if rise>3 else "#bfb194"
        pen.rectangle((uv(x-1,z-1),uv(x+1,z+1)),c+"dc")
        if int(h)%6 in (0,1):
            pen.line((uv(x-1,z),uv(x+1,z)),"#ffdd9e90",1)
for key,w,points in world.doc["roads"]:
    random = watch if key in bellcut.WATCH_GRADES else coast if key in bellcut.SALT_GRADES else south if key in bellcut.LEVELS else r
    for m,c in ((1.51,"#7866364b"),(1.16,"#aa874fff"),(.82,"#d9aa6fff"),(.50,"#e7bf87bd")):
        line(points,w*m,c)
    for (x,z),(a,b) in zip(points,points[1:]):
        for k in range(round(hypot(a-x,b-z)*1.35)):
            u=random.random()
            q=x+(a-x)*u+random.uniform(-w,w)
            t=z+(b-z)*u+random.uniform(-w,w)
            pen.ellipse(oval(q,t,random.uniform(.1,.48),random.uniform(.12,.4)),random.choice(("#ffdf8e61","#8155325f")))
    if key == "salt_run":
        for d in (-1,1):
            chain=[(x+d*.96,z) for x,z in points[2:]]
            line(chain,.29,"#84514a9b")
            line([(x+.5,z) for x,z in chain],.27,"#fff4cca7")
# The court paving joins the roads, east to the hall and south to the cart gate.
for x in range(410,471,2):
    for z in range(-62,-5,2):
        tint = watch.choice(("#9a838b", "#b49d95", "#a99998", "#a297a4"))
        pen.rectangle((uv(x-.82,z-.8),uv(x+.86,z+.78)), tint+"ee")
for path,w in (([(402,-34),(454,-34)],3), ([(448,-65),(448,-34)],1.83),
               ([(421,-47),(421,-18)],1.65), ([(442,-34),(442,-18)],1.56)):
    for m,c in ((1.1,"#686074"),(.96,"#d9bb87"),(.82,"#cd9564")):
        line(path,w*m,c)
for i in range(13850):
    x,z=watch.uniform(249,513),watch.uniform(-171,89)
    pen.ellipse(oval(x,z,watch.uniform(.16,1.12),watch.uniform(.1,.36)),
                watch.choice(("#fff4df61","#60283743","#2456422b")))
for i in range(12900):
    x,z=south.uniform(-136,136),south.uniform(-488,-232)
    pen.ellipse(oval(x,z,south.uniform(.16,.8),south.uniform(.1,.45)),
                south.choice(("#fff7bc31","#71352327","#1b40532b")))
for i in range(11700):
    x,z=coast.uniform(-136,136),coast.uniform(-744,-488)
    pen.ellipse(oval(x,z,coast.uniform(.22,1),coast.uniform(.1,.31)),
                coast.choice(("#fffeda61","#50243822","#2840532b")))
for i in range(50000):
    x,z=r.uniform(-radius,radius),r.uniform(-radius+CZ,radius+CZ)
    pen.ellipse(oval(x,z,r.uniform(.16,.8),r.uniform(.1,.45)),r.choice(("#fff38a27","#2d603422","#30354a15")))
shadow=Image.new("L",im.size)
d=ImageDraw.Draw(shadow)
for i,j in bellcut.pages():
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
for _,name,kind,x,z,w,h,*_ in world.foundations:
    if w:
        d.ellipse(oval(x+.54*w,z-.5*w,w*1.6,(h or w)*1.61),137)
for kind,x,z,w,h,y in world.doc["last_watch"]:
    if kind not in ("arch","sally"):
        d.rectangle((uv(x-w-1,z-h-y*.18),uv(x+w+y*.18,z+h+.6)),133)
im=Image.composite(Image.new("RGB",im.size,"#182945"),im,shadow.filter(ImageFilter.GaussianBlur(2.06)))
highland=im.crop((*uv(256,-168),*uv(512,88)))
assert highland.size==(512,512)
highland.save(out/"watch.png")
bake(out/"watch.bin",highland)
reach=im.crop((width//4,0,3*width//4,width//2))
reach.save(out/"reach.png")
bake(out/"reach.bin",reach)
cut=im.crop((width//4,width//2,3*width//4,width))
cut.save(out/"bellcut.png")
bake(out/"bellcut.bin",cut)
im=im.crop((0,width,width,2*width))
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
# This layer is exactly grey. GLES2 LUMINANCE preserves all 128 samples
# along an edge and leaves room for both distant terrain mip chains.
with (out/"grain.bin").open("wb") as outgrain:
    while True:
        outgrain.write(grain.getchannel("R").tobytes())
        if grain.width==1:
            break
        grain=grain.resize((grain.width//2,grain.height//2),Image.Resampling.BOX)
