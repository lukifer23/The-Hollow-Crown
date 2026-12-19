"""The fitting room above the pass. Paint a single low-cost window view at build time."""
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw

S = 3
rand = random.Random(8741)
size = (S*640, S*480)
stage = Image.new("RGB", size)
d = ImageDraw.Draw(stage)


def points(verts):
    return [tuple(round(v*S) for v in p) for p in verts]


def poly(fill, *verts):
    d.polygon(points(verts), fill)


def line(fill, w, *verts):
    d.line(points(verts), fill, round(w*S), joint="curve")


def disc(fill, x, y, rx, ry):
    d.ellipse(points([(x-rx,y-ry), (x+rx,y+ry)]), fill)


def linear(y0, y1, a, b):
    for y in range(y0,y1):
        v = (y-y0)/(y1-y0)
        col = tuple(int(c*(1-v)+e*v) for c,e in zip(a,b))
        d.rectangle(points([(0,y),(640,y+1)]), col)


def star(x,y,r,fill):
    pts=[]
    for i in range(8):
        t = math.pi*i/4
        k = r if i%2==0 else r*.27
        pts.append((x+k*math.cos(t),y+k*math.sin(t)*1.31))
    poly(fill,*pts)


def fir(x,y,h,col):
    for i in range(4):
        w=h*(.27-i*.041)
        a=y-i*h*.19
        poly(col,(x-w,a),(x,a-.43*h),(x+w,a),(x,a-.023*h))


def wall():
    linear(0,480,(27,42,67),(12,21,39))
    # A small brocade running behind the console menus.
    for y in range(-8,490,32):
        for x in range(0,686,48):
            u = x+24*((y//32)%2)
            line("#334258",.92,(u-24,y),(u,y-32),(u+24,y))
            star(u,y,3,"#5a5555")
    for x in (5,632):
        line("#bf8f56",1.4,(x,9),(x,470))
    for y in (8,471):
        line("#997347",1,(6,y),(632,y))


def vault(x, y, r, end):
    return [(x-r,end)]+[(x-r*math.cos(i*math.pi/64),y-r*math.sin(i*math.pi/64))
                       for i in range(65)]+[(x+r,end)]


def landscape():
    linear(0,157,(71,121,162),(248,204,156))
    linear(157,242,(248,204,156),(255,231,161))
    linear(242,350,(253,207,135),(128,166,156))
    for i in range(60):
        x,y=rand.randrange(284),rand.randrange(39,223)
        if x>190 or x<68 or y<76:
            star(x,y,rand.uniform(.4,1.9),"#fff7de")
    for x,y,w in [(6,112,57),(252,86,47),(214,171,74),(29,154,32),(205,194,94)]:
        for k in range(8):
            base=y+rand.randrange(-4,4)
            dx=x+rand.uniform(-w,w)
            disc("#f1d3b9",dx,base,w*.523,rand.uniform(2,7))
            disc("#ffe2b5",dx,base+3,w*.579,rand.uniform(1,4))
    for i in range(23):
        disc((255,224+i,159+i*3),129,198,92-i*3,92-i*3)
    for y,col,lit in [(229,"#ad92a4","#e7bbc0"),(246,"#7c8096","#c0a9ad"),
                      (269,"#526f84","#7b96a1")]:
        for i in range(-2,9):
            x=i*38+rand.uniform(0,31)
            h=rand.uniform(29,96)*(.67 if abs(x-132)<45 else 1)
            w=rand.uniform(33,94)
            poly(col,(x-w,y+20),(x-w*.48,y-h*.46),(x,y-h),(x+w,y+23))
            poly(lit,(x,y-h),(x+w*.33,y-h*.58),(x+w*.65,y-9),
                 (x+w*.21,y-h*.49),(x+w*.16,y-h*.47))
            if y<243:
                poly("#fce0be",(x-w*.23,y-h*.71),(x,y-h),(x+w*.29,y-h*.65),
                     (x+w*.08,y-h*.79),(x-.071*w,y-h*.731),(x-.04*w,y-h*.815))
    for i in range(9):
        x,y = 176+i*8, 97+math.sin(i*.72)*7-2*i
        if i in (1,5,7):
            continue
        line("#705977",1,(x-3,y-1.5),(x,y),(x+3,y-2.3))
    linear(263,362,(237,182,143),(99,158,170))
    for k in range(117):
        x,y=rand.randrange(288),rand.randrange(263,358)
        line("#fce1aa" if k%3==0 else "#e4b999",.74,(x,y),(x+rand.uniform(4,21),y))
    for s,x in ((1,3),(-1,267)):
        poly("#34546b",(x-20*s,201),(x+96*s,271),(x+6*s,291))
        for i in range(33):
            t=rand.uniform(0,79)
            fir(x+s*t,222+t*.637,rand.uniform(14,38),"#34546b")
    for x,y,r in [(214,243,7),(231,239,8),(246,251,6),(201,251,5)]:
        h=rand.randrange(31,74)
        y-=h
        poly("#46557a",(x-r,y),(x+r,y),(x+r,y+h),(x-r,y+h))
        poly("#77587e",(x-r,y),(x-2,y),(x-2,y+h),(x-r,y+h))
        poly("#41405e",(x-1.54*r,y),(x,y-3.12*r),(x+1.54*r,y))
        line("#ffd29f",1.3,(x,y-3.62*r),(x-1.51*r,y))
        poly("#b45551",(x,y-3.65*r),(x-12,y-4*r),(x,y-3.2*r))
        for dy in range(6,h-5,10):
            line("#ffc971",2,(x-2,y+dy),(x-2,y+dy+4))
    for s,x in ((1,0),(-1,262)):
        poly("#21394e",(x-10*s,246),(x+135*s,352),(x+135*s,380),(x-10*s,380))
        for i in range(28):
            t=rand.uniform(0,100)
            fir(x+s*t,260+t*.821,rand.uniform(23,54),"#21394e")
    for i in range(97):
        x,y=rand.choice([rand.randrange(0,60),rand.randrange(194,269)]),rand.randrange(268,357)
        if i%5==0:
            star(x,y,rand.uniform(1,3),"#ffdda1")
        else:
            disc("#d48041",x,y,1.4,1.3)


def mount():
    global d
    d=ImageDraw.Draw(stage)
    for r, color in [(135,"#091a30"),(132,"#d79d58"),(130,"#403c4f"),(124,"#1b293e"),
                     (121,"#f2c16f"),(119,"#843f35")]:
        poly(color,*vault(132,143,r,357))
    mask=Image.new("L",size)
    ImageDraw.Draw(mask).polygon(points(vault(132,143,117,351)),255)
    stage.paste(vista,mask=mask)
    for i in range(13):
        a=math.pi*i/12
        x,y=132+127*math.cos(a),143-127*math.sin(a)
        star(x,y,7 if i==6 else 3,"#ffe28d" if not i%2 else "#a97450")
    for x in (6,258):
        for y in [139,147,312,318]:
            line("#f9bb5d",3,(x-13,y),(x+12,y))
        for i in range(4):
            y=166+39*i
            line("#bf8357",1,(x,y-12),(x-4,y),(x,y+12),(x+4,y),(x,y-12))
    for i in range(6):
        line(("#251e37","#7e6251","#423443")[i%3],3,(0,347+i*4),(264,347+i*4))
    poly("#142038",(0,369),(265,369),(283,441),(0,441))
    for i,(y,w,h,col) in enumerate([(406,139,29,"#101a2a"),(401,136,28,"#9c6239"),
            (399,136,28,"#35294a"),(391,136,28,"#e9a359"),(390,132,27,"#524059"),
            (390,117,24,"#aa765b"),(390,114,23,"#b99578"),(389,103,21,"#69586c")]):
        disc(col,132,y,w,h)
    for i in range(16):
        a=i*math.pi/8
        star(132+122*math.sin(a),390+25*math.cos(a),3,"#ffe1ad")
    disc("#493a54",134,392,71,13)
    disc("#322839",134,392,49,11)


if __name__=="__main__":
    out=Path("build")
    out.mkdir(exist_ok=True)
    wall()
    vista=Image.new("RGB",size)
    d=ImageDraw.Draw(vista)
    landscape()
    mount()
    painted=stage.resize((640,480), Image.Resampling.LANCZOS)
    painted.save(out/"atelier.png")
    (out/"atelier.bin").write_bytes(painted.tobytes())
