"""Render a wraparound dawn, skyline and type sheet into GPU-ready bytes."""
import math, random, os
from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
rng=random.Random(32)
fonts=Path(os.getenv('FONT_DIR','/usr/share/fonts/liberation'))
out=Path('build')
im=Image.new('L',(512,512))
draw=ImageDraw.Draw(im)
widths=[]
for size,cell,n,y,font in [(19,24,21,0,'Sans'),(27,32,16,120,'Serif')]:
    f=ImageFont.truetype(str(fonts/f'Liberation{font}-Bold.ttf'),size)
    for i in range(96):
        ch=chr(i+32)
        draw.text((i%n*cell+1,y+i//n*cell),ch,font=f,fill=255)
        widths.append(round(f.getlength(ch)))
for txt,y,size,spacing in [('T H E',312,21,3),('HOLLOW CROWN',336,52,1)]:
    f=ImageFont.truetype(str(fonts/'LiberationSerif-Bold.ttf'),size)
    x=(512-sum(f.getlength(c)+spacing for c in txt))/2
    for c in txt:
        draw.text((x,y),c,font=f,fill=255)
        x+=f.getlength(c)+spacing
from icons import draw_icons
draw_icons(im)
draw.rectangle((0,508,3,511),fill=255)
(out/'type.bin').write_bytes(im.tobytes())
(out/'width.h').write_text('static const unsigned char widths[]={'+','.join(map(str,widths))+'};\n')
sky=Image.new('RGB',(1024,256))
def mix(a,b,k):
    return tuple(round(u+(v-u)*max(0,min(k,1))) for u,v in zip(a,b))
for y in range(256):
    c=mix((34,66,129),(104,189,209),y/105) if y<105 else mix((104,189,209),(255,218,163),(y-105)/66)
    for x in range(1024):
        d=math.hypot(x-568,y-128)
        sky.putpixel((x,y),mix(c,(255,255,201),max(math.exp(-d/32)*1.2,1 if d<12 else 0)))
d=ImageDraw.Draw(sky)
# Keep cloud silhouettes separate from the mountain profiles so the
# wind can carry them across the sky without moving the ridgeline.
cloud=Image.new('L',(512,64))
mass=ImageDraw.Draw(cloud)
for i in range(62):
    x=rng.randrange(1024);y=rng.randrange(60,150)
    for j in range(6):
        w=rng.randrange(8,36);h=rng.randrange(1,6)
        a=x+rng.randrange(-30,30)
        for u in (a-1024, a, a+1024):
            mass.ellipse(((u-w)/2, (y-h-32)/2, (u+w)/2, (y+h-32)/2),
                         fill=round(151+88*(y-60)/90))
(out/'cloud.bin').write_bytes(cloud.tobytes())
for i in range(3):
    for x in range(-65,1070,27):
        y=rng.randrange(106+i*23,163+i*17)
        w=rng.randrange(32,91)
        for u in [x%1024,x%1024-1024,x%1024+1024]:
            a=[(137,149,180),(99,128,164),(69,109,140)][i]
            d.polygon([(u-w,211),(u,y),(u+w,211)],a)
            d.polygon([(u,y),(u+w,211),(u+w*.17,211),(u+w*.22,y+(211-y)*.45)],mix(a,(57,78,126),.34))
            if y<143:
                d.polygon([(u,y),(u+w*.29,y+(211-y)*.29),(u+5,y+14),(u+1,y+24),(u-6,y+12),(u-w*.37,y+(211-y)*.37)],(250,225,206))
for y in range(180,256):
    for x in range(1024):
        sky.putpixel((x,y),mix(sky.getpixel((x,y)),(185,210,209),(y-180)/30))
(out/'sky.bin').write_bytes(sky.tobytes())
