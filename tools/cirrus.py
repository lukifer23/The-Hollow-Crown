"""A ring of peaks above the White Spine. No external source images."""
from math import sin,cos,tau,hypot,exp
from random import Random
from pathlib import Path
from PIL import Image,ImageDraw

w,h=1024,256
rng=Random(815)
img=Image.new("RGB",(w,h))
ink=ImageDraw.Draw(img)

def mix(a,b,u):
    return tuple(round(v+(t-v)*max(0,min(1,u))) for v,t in zip(a,b))

def gradient(n,scale):
    for (a,p),(b,q) in zip(scale,scale[1:]):
        if n<=b:
            return mix(p,q,(n-a)/(b-a))
    return scale[-1][1]

mist=(190,220,240)
sky=[(0,(47,48,109)),(66,(62,132,193)),(101,(122,200,211)),
     (129,(254,222,174)),(152,(251,186,172)),(184,mist)]
sun=(462,112)
for y in range(h):
    light=gradient(y,sky)
    for x in range(w):
        a=hypot(x-sun[0],(y-sun[1])*.683)
        c=mix(light,(255,217,151),.74*exp(-a/34))
        c=mix(c,(255,254,211),1 if a<11 else .34*exp(-(a-11)/9))
        img.putpixel((x,y),c)

# Thin bands of the aurora and the wake of the first rising sun.
for x in range(w):
    t=x*tau/w
    for i in range(2):
        y=round(62+12*i+10*sin(t*4)+13*cos(t*2+i))
        for j in range(25):
            col=img.getpixel((x,y-j))
            hue=(84,253,221) if not i else (205,193,253)
            img.putpixel((x,y-j),mix(col,hue,(1-j/25)**2*(.16+.13*sin(13*t+i))))
for i in range(183):
    x,y=rng.randrange(w),rng.randrange(7,90)
    img.putpixel((x,y),mix(img.getpixel((x,y)),(255,252,221),rng.uniform(.31,.82)))
for xx,yy in [(sun[0],sun[1]),(179,98),(809,89)]:
    for r in ([17,26] if xx==sun[0] else [3]):
        ink.arc((xx-r,yy-r*1.46,xx+r,yy+r*1.46),56,278,(255,239,195))
for i in range(28):
    x,y=rng.randrange(w),rng.randrange(74,137)
    color=mix((255,247,219),(126,207,222),(126-y)/59)
    for j in range(6):
        dx=rng.randrange(-23,24)
        wide=rng.randrange(5,28)
        v=rng.randrange(-3,4)
        for a in (x-w,x,x+w):
            ink.ellipse((a+dx-wide,y+v-1,a+dx+wide,y+v+1),color)

for layer in range(3):
    tones=[(171,166,201),(119,137,183),(85,114,161)]
    for i in range(34):
        x=rng.randrange(w)
        top=rng.randint(124,153)+layer*8
        if i%6==0:
            top-=18
        r=rng.randint(26,66)
        y=192
        for a in (x-w,x,x+w):
            tone=tones[layer]
            ink.polygon([(a-r,y),(a,top),(a+r,y)],tone)
            ink.polygon([(a,top),(a+r,y),(a+.1*r,y),(a-r*.07,top+(y-top)*.47)],
                        mix(tone,(68,61,127),.33))
            snow=mix((255,219,183),mist,.24*layer)
            ink.polygon([(a,top),(a+r*.35,top+.35*(y-top)),(a+3,top+7),
                         (a+4,top+13),(a-4,top+9),(a-r*.27,top+.27*(y-top))],snow)

# Warm lit scallops, cooler bottoms. Match the colour at the far depth plane.
for layer in range(3):
    for i in range(145):
        x=rng.randrange(w)
        y=166+layer*11+rng.randint(-9,10)
        r=rng.randrange(11,27)
        for a in (x-w,x,x+w):
            ink.ellipse((a-r,y-r*.54,a+r,y+r*.4),mix((255,233,221),mist,layer*.31))
            ink.ellipse((a-r*1.12,y-r*.29,a+r,y+r*.62),mix((174,192,227),mist,layer*.31))
for y in range(165,h):
    for x in range(w):
        img.putpixel((x,y),mix(img.getpixel((x,y)),mist,(y-165)/27))
out=Path("build")
out.mkdir(exist_ok=True)
(out/"cirrus.bin").write_bytes(img.tobytes())
img.save(out/"cirrus.png")
