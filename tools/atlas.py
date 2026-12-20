"""An illustrated field chart. Sample the compiled relief, hide unvisited sites."""
from math import hypot
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw, ImageFilter

from region import CZ, load
from lanes import paths
from bellcut import boundary

region = load()
rng = Random(123)
size = 704
paper = Image.new("RGB", (size*3//2, size*2), "#223d47")
out = Path("build")
base = Image.new("RGB",(1536,2048))
for name,corner in (("fields",(0,0)), ("bellcut",(256,1024)), ("reach",(256,1536)), ("watch",(1024,384))):
    base.paste(Image.open(out / (name+".png")).transpose(Image.Transpose.FLIP_TOP_BOTTOM),corner)
base = base.filter(ImageFilter.GaussianBlur(3.1)).resize(paper.size)
grid = range(-256, 513, 2)
heights = Image.new("F", (385, 513))
heights.putdata([region.level(x, CZ-z) / 256 if (z<=256 and x<=256) or abs(x)<=128 or -64<=z<=192 else 0
                 for z in range(-256,769,2) for x in grid])
heights = heights.resize(paper.size, Image.Resampling.BILINEAR)
image = paper.load()
paint = base.load()
height = heights.load()
for v in range(1, paper.height-1):
    for u in range(1, paper.width-1 if 263<=v<=613 else size-1):
        r = boundary((u-352)/1.375, CZ-(v-352)/1.375)
        if r > 1.3:
            continue
        if r > -1.5:
            image[u,v] = (244,212,136) if r > -.1 else (211,170,103)
            continue
        a = height[u, v]
        slope = max(-.34, min(.32, (height[u+1, v+1]-height[u-1, v-1])*.22))
        edge = -.124 if a > 9 and int(a/7) != int(height[u+1, v+1]/7) else 0
        k = .92 + slope + edge + rng.uniform(-.064,.064)
        red, green, blue = paint[u,v]
        if 535 < (v-352)/1.375-CZ < 652 and abs(u-352)<55 and a<1.25:
            image[u,v] = (79,190,188) if a>0 else (53,121,156)
            continue
        image[u,v] = tuple(round(q*k) for q in
                           ((red*.64+29+a*.76),(green*.68+28+a*.41),(blue*.64+28+a*.89)))

ink = ImageDraw.Draw(paper, "RGBA")
def uv(x,z):
    return round(352+x*1.375), round(352-(z-CZ)*1.375)

def stroke(points, tones):
    for w,c in tones:
        ink.line([uv(x,z) for x,z in points],c,w,joint="curve")

for name,w,pts in region.doc["roads"]:
    stroke(pts, [(round(3*w)+2,"#44394791"),(round(3*w),"#f2cc86cc")])
# The village footprint moves with the real houses, paths, central curve
# and east/west trail. No stand-in symbols at approximate addresses.
houses,road=[],[]
for record in (out/"survey.txt").read_text().splitlines():
    kind,*fields=record.split()
    if kind=="H":
        houses.append(tuple(map(float,fields)))
    if kind=="R":
        road.append(tuple(map(float,fields)))
    if kind=="P":
        radius,*points=map(float,fields)
        stroke(list(zip(points[::2],points[1::2])),[(round(2.75*radius),"#e7bd84c2")])
assert houses and len(road)>1
for path in paths:
    stroke(path, [(2,"#f2cc86bd")])
stroke(road,[(5,"#ffcd89")])
river = list(region.doc["river"])
# End the source inside the valley wall.
river[-1]=(246,68.8)
stroke(river,[(15,"#efe3a0cb"),(11,"#4dadc1"),(6,"#326c93")])
for d,col in [(33,"#efe6bd"),(31,"#4bb3bb"),(27,"#357399")]:
    ink.ellipse((uv(-166-d,12+d/1.29),uv(-166+d,12-d/1.29)),col)
for x in region.doc["bridges"]:
    z=next(za+(zb-za)*(x-a)/(b-a) for (a,za),(b,zb) in
           zip(region.doc["river"],region.doc["river"][1:]) if a<=x<=b)
    stroke([(x,z-6.5),(x,z+6.5)],[(11,"#49314d"),(6,"#ffc669")])
for j in range(500):
    x, z = rng.uniform(-247,247),rng.uniform(-220,269)
    if hypot(x,z-CZ)>241 or x>-67 or z<57 or region.verge(x,z)<3:
        continue
    u,v=uv(x,z)
    ink.polygon([(u,v-9),(u-5,v+5),(u+5,v+5)],"#12374599")
    ink.polygon([(u,v-9),(u-4,v+3),(u,v+2)],"#8bb980a4")
def roof(x,z,w,d,c):
    a,b=uv(x-w,z+d)
    u,v=uv(x+w,z-d)
    ink.rectangle((a,b,u,v),"#422c3b")
    ink.rectangle((a+1,b+1,u-1,v-1),c)
    ink.line((a+1,b+1,u-1,b+1),"#ffd482",1)

for x,z,w,d,h in houses:
    roof(x,z,w,d,"#d46745")
for i in range(330):
    x,z=rng.uniform(32,108),rng.uniform(-418,-255)
    if boundary(x,z)>-7 or region.verge(x,z)<4:
        continue
    u,v=uv(x,z)
    ink.polygon([(u,v-10),(u-5,v+5),(u+5,v+5)],"#053d52b8")
    ink.polygon([(u,v-10),(u-4,v+3),(u,v+2)],"#88b997cb")
for x,z,w,d,h,k in region.doc["salt_houses"] + [
        p[3:7]+[0,0] for p in region.doc["places"] if p[2] in ("court","loft","pan")]:
    roof(x,z,w,d,"#6cd0c4" if k!=2 else "#da6d4e")
for kind,x,z,w,d,h in region.doc["last_watch"]:
    if kind=="wall":
        ink.rectangle((uv(x-w,z+d),uv(x+w,z-d)), "#86758e")
    elif kind not in ("arch","sally"):
        roof(x,z,w,d,"#237882" if kind in ("beacon","turret","belfry","hall") else "#c67857")
# Keep the native chart bake for the detailed 256 m window. One image
# feeds the valley sheets, overview and zoomed-in collection of flags.
paper.save(out/"chart.png")
# The east chart takes 352 square texels. Avoid storing the empty
# rectangle beside the two southern sheets on a 512 MiB handheld.
east=paper.crop((size,264,1056,616))
(out/"chart.bin").write_bytes(paper.crop((0,0,size,2*size)).tobytes() + east.tobytes())
