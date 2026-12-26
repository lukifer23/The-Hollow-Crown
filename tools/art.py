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
# The postcard on the far side of the valley. Keep the sun in the same
# place and the mountain foot at the colour of the valley mist. Work in
# three times the final resolution for sloping edges at low lens angles.
width, height, sample = 1024, 256, 3

def mix(a, b, k):
    return tuple(round(u + (v - u) * max(0, min(k, 1))) for u, v in zip(a, b))

def across(pen, points, colour):
    """The two end columns of the panorama are neighbours."""
    left, right = min(x for x, y in points), max(x for x, y in points)
    for offset in (-width, 0, width):
        if right + offset < 0 or left + offset > width:
            continue
        pen.polygon([(round((x + offset) * sample), round(y * sample)) for x, y in points], colour)

# Keep cloud silhouettes separate from the mountains. Each bank has a
# thin windward trail and a rising, scalloped end. Paint only the alpha
# channel so the same wisp can be lit at noon, dusk and midnight.
banks = Image.new("L", (width * sample, 128 * sample))
pen = ImageDraw.Draw(banks)
for j in range(34):
    x = rng.randrange(width)
    base = rng.randrange(29, 112)
    w = rng.randrange(19, 57)
    h = rng.randrange(4, 13) * (.68 if j % 3 else 1.44)
    tone = min(221, 96 + base)
    across(pen, [(x-w*1.32,base+1), (x,base-.282*h), (x+w*.97,base),
                 (x,base+.177*h)], tone // 2)
    for i, scale in enumerate((.2, .43, .71, 1, .56, .25)):
        cx = x + (i-2.5) * w * .311
        r = w * rng.uniform(.22, .39)
        y = base - h * scale
        # Partly flat tops pick up the shapes of the near cliffs.
        across(pen, [(cx-r, base), (cx-.72*r, y+.37*h*scale),
                     (cx-.27*r, y), (cx+.29*r, y+.06*h*scale),
                     (cx+.71*r, y+.29*h*scale), (cx+r, base)],
               round(tone*(.66+scale*.34)))
    for k in range(2):
        u = x + rng.uniform(-w, .6*w)
        y = base + 2.4 + 2*k
        across(pen, [(u-.37*w,y), (u,y-.91), (u+.43*w,y)], tone//2)
cloud = banks.resize((512,64), Image.Resampling.LANCZOS)
(out / "cloud.bin").write_bytes(cloud.tobytes())

sky = Image.new("RGB", (width,height))
for y in range(height):
    c = (mix((35,59,116), (88,172,205), y/90) if y<90 else
         mix((88,172,205), (157,209,210), (y-90)/36) if y<126 else
         mix((157,209,210), (255,201,158), (y-126)/44))
    for x in range(width):
        d = math.hypot(x-568,y-128)
        halo = math.exp(-d/46)
        sky.putpixel((x,y), mix(mix(c,(255,210,151),halo),
                                 (255,253,216),max(min(1,13-d),1.1*math.exp(-d/25))))
sky = sky.resize((width*sample,height*sample),Image.Resampling.BICUBIC)
pen = ImageDraw.Draw(sky)

# A broken snow ridge, a line of foothills and the dark lip of a
# spruce forest. Draw the sides of each ridge as separate folds.
for layer, (count, colour, base) in enumerate(((17,(145,155,187),121),
                                               (22,(98,135,166),146),
                                               (27,(58,105,133),167))):
    step = width/count
    for i in range(count):
        x = step*(i+rng.uniform(.05,.93))
        gap = max(0,1-abs(x-568)/68)
        y = base + rng.randint(-13,20) + gap*(26-9*layer)
        w = step*rng.uniform(1.26,2.15)
        top = (x,y)
        foot = 208
        k = (foot-y)
        left = (x-.42*w,y+.424*k)
        right = (x+.53*w,y+.57*k)
        shoulder = (x-.277*w,y+.416*k)
        fold = (x+.19*w,y+.382*k)
        snow = not layer and y<136
        lit = mix(colour,(253,207,178),rng.uniform(.038,.15)+.17*gap)
        dark = mix(colour,(32,68,117),rng.uniform(.13,.37))
        across(pen, [(x-w,foot), left, shoulder,top, right, (x+w,foot)],lit)
        across(pen, [top, right, (x+w,foot), (x+.46*w,foot),fold],dark)
        across(pen, [left, (x-.57*w,foot), (x-w,foot)],colour)
        across(pen, [top, (x-.093*w,y+.31*k), (x-.04*w,y+.27*k),
                     (x-.22*w,y+.65*k), (x-.041*w,y+.476*k), (x+.083*w,y+.55*k)],colour)
        if snow:
            across(pen, [top, (x+.207*w,y+.224*k), (x+.089*w,y+.166*k),
                         (x+.101*w,y+.31*k), (x,y+.176*k),
                         (x-.157*w,y+.266*k)], (245,218,201))
            across(pen, [top, (x+.092*w,y+.176*k), (x+.207*w,y+.224*k)], (211,199,209))
        elif layer==2:
            for j in range(20):
                u = x + w*(j-9.5)/20
                v = y + abs(x-u)*k/w + rng.uniform(2,7)
                b = rng.uniform(1.5,3.7)
                across(pen, [(u-b*.48,v+4), (u,v-b), (u+b*.59,v+4)], dark)
sky = sky.resize((width,height),Image.Resampling.LANCZOS)
for y in range(179, height):
    for x in range(width):
        sky.putpixel((x,y),mix(sky.getpixel((x,y)),(185,210,209),(y-179)/28))
(out / "sky.bin").write_bytes(sky.tobytes())
