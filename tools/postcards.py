"""Two little pen-and-ink replies to Fox on a single native-size sheet."""
from math import sin, pi, cos
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw

def blend(a,b,t):
    return tuple(round(s+(v-s)*min(1,max(0,t))) for s,v in zip(a,b))

def sky(green):
    # Sketch on a doubled canvas. Keep the grain down to one dry-brush
    # stroke in each row of the finished card.
    rng=Random(730+green)
    paper=Image.new("RGB",(512,368))
    ink=ImageDraw.Draw(paper)
    slope=(22,49,67) if green else (73,40,79)
    distant=(59,143,137) if green else (179,81,113)
    dusk=(10,69,95) if green else (100,57,122)
    dawn=(134,225,165) if green else (252,130,146)
    for y in range(368):
        hue=blend(dusk,dawn,y/129)
        hue=blend(hue,(255,220,121),(y-120)/118)
        ink.line((0,y,512,y),blend(hue,(238,187,143),rng.uniform(0,.084)))
    cx,cy=(266,153) if green else (334,168)
    rim=(255,233,156)
    for a in range(13):
        b=a*pi*2/13
        d=106+9*sin(b*5)
        ink.polygon([(cx+cos(b-.108)*65,cy+sin(b-.108)*65),
                     (cx+cos(b)*d,cy+sin(b)*d),
                     (cx+cos(b+.108)*65,cy+sin(b+.108)*65)],rim)
    for d in (89,76,70):
        ink.ellipse((cx-d,cy-d,cx+d,cy+d),None,rim,width=2)
    ink.ellipse((cx-62,cy-62,cx+62,cy+62),"#fff5bc")
    for i in range(33):
        x=rng.randrange(0,512)
        y=rng.randrange(18,119)
        if (x-cx)**2+(y-cy)**2<124**2:continue
        r=rng.randrange(1,5)
        ink.polygon([(x-r,y),(x,y-r*2),(x+r,y),(x,y+r*2)],rim)

    if green:
        def parasol(x,y,base,color):
            ink.polygon([(x-14,base),(x-6,y),(x+6,y),(x+17,base)],color)
            for s in (-1,1):
                for j in range(3):
                    dy=j*28
                    span=s*rng.randint(40,103)
                    ink.line([(x,y+53+dy),(x+span//2,y+35+dy),(x+span,y+dy)],color,8)
                    ink.polygon([(x+span-59,y+dy),(x+span,y+dy-37),
                                 (x+span+59,y+dy),(x+span,y+dy+19)],color)
                    if j==2:
                        ink.line((x+span,y+dy,x+span,y+dy+62),color,2)
                        ink.ellipse((x+span-4,y+dy+54,x+span+4,y+dy+63),rim)
        for x in range(-60,573,49):
            parasol(x,rng.randrange(188,262),369,distant)
        for x,y in ((9,51),(498,25),(76,102),(391,177)):
            parasol(x,y,369,slope)
    else:
        for _ in range(17):
            x,y=rng.randrange(512),rng.randrange(88,204)
            d=rng.randrange(12,73)
            ink.polygon([(x-d,y+6),(x,y-4),(x+d,y+1),(x-7,y+5)],"#ffe8b3")
        for j in range(2):
            for x in range(4,621,64):
                top=rng.randrange(137+j*58,257) if x<232 else rng.randrange(209,279)
                col=blend(distant,slope,.63*j)
                ink.polygon([(x-124,337),(x,top),(x+114,337)],col)
                ink.polygon([(x,top),(x+20,top+32),(x,top+21),(x-16,top+30)],"#ffd5bd")
        for j in range(7):
            x,y=rng.randrange(38,150),rng.randrange(42,111)
            ink.line([(x-12,y-5),(x,y),(x+10,y-7)],slope,3)
        for x in (341,381,436):
            y=rng.randrange(246,297)
            ink.rectangle((x-21,y,x+21,343),slope)
            ink.polygon([(x-30,y+9),(x+4,y-26),(x+31,y+3)],slope)
            ink.rectangle((x-8,y+14,x-1,y+24),rim)
    ink.polygon([(0,294),(122,275),(265,303),(419,294),(512,309),(512,368),(0,368)],slope)

    # Two forward-pointing ears and a curling white-tipped tail, shown
    # to the recipient in the very same place in both answers.
    ink.polygon([(105,339),(56,338),(14,297),(64,303),(88,304),(117,289)],"#dc602f")
    ink.polygon([(14,297),(53,302),(46,309),(65,319),(35,319)],"#fff5c5")
    ink.ellipse((87,246,148,338),"#ec6625")
    ink.polygon([(87,276),(62,244),(68,198),(97,223),(139,219),
                 (165,189),(171,237),(161,249),(189,250),(146,277)],"#f6742e")
    ink.polygon([(182,250),(146,276),(118,274),(134,255)],"#fff0b8")
    ink.polygon([(124,287),(147,285),(145,331),(107,331)],"#ffcc74")
    for x,y in ((174,248),(154,234)):
        ink.ellipse((x-4,y-4,x+6,y+5),slope)
    ink.line([(83,276),(128,281),(154,274)],"#36cfc1",10)
    for i in range(79):
        x=rng.randrange(512)
        y=rng.randrange(320,369)
        ink.line((x,y,x+4,y-12),blend(slope,dawn,.7),2)
        if i%3==0:
            ink.ellipse((x+2,y-14,x+8,y-8),rim)
    for k in range(3):
        r=3+6*k
        ink.rectangle((r,r,511-r,367-r),outline=rim,width=3 if k==0 else 1)
    return paper.resize((256,184),Image.Resampling.LANCZOS)

out=Path("build")
out.mkdir(exist_ok=True)
art=Image.new("RGB",(512,184),"#372242")
for i in range(2):art.paste(sky(i),(i*256,0))
art.save(out/"letters.png")
(out/"postcards.bin").write_bytes(art.tobytes())
