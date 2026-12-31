"""Paint small animated face panels in bind space, supersampled offline.
Each panel replaces a curved patch of skin. Alpha is pigment coverage.
Left and right eyes share linen. X grows outwards from the nose.
"""
from pathlib import Path
from math import sin, cos

from PIL import Image, ImageDraw

S = 4
PAPER = (512, 512)
INK = "#291c32"
PEARL = "#fff7df"

# Dark rim, main iris, reflected sky, eyebrow, arch, eye height.
STYLES = [
    ("#173440", "#168183", "#82ede0", "#543039", 0, 0),
    ("#372034", "#b76623", "#ffcd52", "#462235", -2, -1),
    ("#222444", "#495baf", "#a9f2ff", "#352038", 1, 2),
    ("#262536", "#71899b", "#d5f8eb", "#614038", -4, -4),
    ("#272239", "#875076", "#ff9c9f", "#462538", 4, 0),
    ("#302835", "#578356", "#d7e486", "#552833", 1, -2),
    ("#252c47", "#498a9c", "#c0fff5", "#b0a491", -1, -4),
    ("#361d32", "#855840", "#ffd984", "#78667b", 2, -3),
]


def curve(start, *segments):
    path = [start]
    for a, b, c in segments:
        p = path[-1]
        for i in range(1, 19):
            t = i / 18
            u = 1 - t
            path.append(tuple(u**3 * p[k] + 3*t*u*u * a[k] + 3*t*t*u * b[k] + t**3 * c[k]
                              for k in range(2)))
    return path


class Panel:
    def __init__(self, w, h):
        self.im = Image.new("RGBA", (w*S, h*S))
        self.draw = ImageDraw.Draw(self.im)

    def paint(self, fill, pts):
        self.draw.polygon([(round(x*S), round(y*S)) for x, y in pts], fill)

    def round(self, fill, x, y, rx, ry):
        self.draw.ellipse(tuple(round(t*S) for t in (x-rx, y-ry, x+rx, y+ry)), fill)

    def finish(self):
        return self.im.resize((self.im.width//S, self.im.height//S), Image.Resampling.LANCZOS)


# Eight looks by eight expressions. Reserve the bottom 96 rows for mouths.
# A skin wash, the eye itself and the lash are separate layers. Blending a
# shadow into the iris before flattening keeps the iris opaque on every skin.
def eye(style, mood, *, supersampled=False, closure=None):
    if closure is not None and (not supersampled or not 0 <= closure <= 1):
        raise ValueError("Lid positions use the supersampled portrait path")
    gaze = -1 if mood == 5 else 1 if mood == 6 else 0
    smile, blink, firm, sad = mood == 7, mood == 4, mood == 2, mood == 1
    rim, iris, sky, brow, arch, lid = STYLES[style]
    ink = Panel(84, 86)
    paint, oval = ink.paint, ink.round
    for i in range(18):
        oval((212, 67, 57, i*3+6), 53, 71, 23-i, 10-.34*i)
    # Fine upper folds. Older faces have a deeper socket and branch lines
    # at the temple. The rounds, narrow hoods and long tips are independent.
    inner = 53 + (5 if firm else -4 if sad else 0)
    tip = (48, 45, 49, 48, 46, 47, 52, 49)[style]
    height = (25, 22, 28, 18, 24, 22, 18, 18)[style]
    if mood == 3:
        height *= .46
    top = 51 - height*.48 + (5 if firm else -2 if sad else 0)
    bottom = 49 + height*.54 - (4 if smile else 0)
    tilt = 7 if firm else -6 if sad else -1 if smile else 0
    base = 27 - arch + tilt - (5 if smile else 0)
    peak = (15, 18, 13, 21, 12, 17, 14, 15)[style] - tilt
    thick = (5, 9, 5, 9, 5, 7, 10, 7)[style]
    if style >= 6:
        paint((92, 32, 44, 79), curve((10, 45), ((17, 22), (43, 18), (67, 47)),
                    ((42, 32), (21, 36), (10, 52))))
        for d in range(3):
            paint((104, 44, 50, 141-d*20),
                  [(60, 53+d*4), (77-d, 48+d*8), (65, 55+d*4)])
        paint((85, 36, 46, 112), curve((16,59), ((28,73), (52,71), (61,61)),
                                          ((48,75), (27,76), (16,59))))
        paint((255, 192, 134, 101), curve((19,64), ((31,72), (47,72), (53,67)),
                                           ((46,76), (33,77), (19,64))))
    tail = (25, 24, 22, 25, 25, 23, 30, 24)[style] - tilt
    paint((82,26,40,61),curve((11, base+thick-2), ((29,peak), (54,peak), (70,tail+3)),
                                      ((49,peak+thick+6),(34,peak+thick+4),(14,base+thick+3))))
    paint(brow,curve((12, base),((32,peak-1), (48,peak-2), (70,tail)),
                            ((44,peak+thick-1), (37,peak+thick), (15,base+thick))))
    if thick > 5:
        paint(brow, [(12,base),(40,peak+1),(51,peak+3),(38,peak+thick),(17,base+thick)])
        paint((250,196,145,94), curve((20,base+1), ((33,peak),(46,peak),(56,peak+4)),
                                               ((41,peak+2),(34,peak+3),(20,base+1))))
    def marks():
        if style in (0, 2, 5):
            for x,y,rad in ((28,73,1.6), (37,77,1.5), (52,70,1.8), (66,73,1.35), (60,77,1)):
                oval((122, 47, 32, 168), x,y,rad,rad)
        if style==4:
            oval((78,27,39,180),57,70,2,1.9)
    if blink:
        paint((98, 29, 42, 86),curve((14,47), ((31,37),(54,44),(63,51)),
                                        ((50,45),(31,42),(14,47))))
        paint(INK,curve((12,52),((28,59),(51,59),(70,48)),((56,63),(28,66),(12,52))))
        return ink.im if supersampled else ink.finish()

    # Both curves meet at the tear duct. The upper lid covers part of the
    # glint at a blink. The lower lid rises into a smile from the outside.
    arch_x = (27, 32, 24, 31, 21, 29, 33, 27)[style]
    upper = curve((12,inner), ((arch_x-6,top), (48,top-6), (63,tip)))
    outer = 57 if style in (0,2,4,5) else 54
    lower = curve((63,tip), ((outer,bottom+4), (32,bottom+7), (12,inner)))
    if smile:
        lower = curve((63,tip),((55,bottom+3),(29,bottom-7),(12,inner)))
    if closure:
        top += (51 - top) * closure
    paint((118,46,48,107),curve((12,inner-3),((arch_x-10,top-8),(41,top-14),(62,tip-5)),
                                             ((43,top-8),(22,top-5),(12,inner-3))))
    if closure:
        # Only move the two lid curves. The iris and glints stay put
        # underneath the mask as the upper lid descends to the lash.
        shut = curve((12,52),((28,59),(51,59),(67,48)))
        def approach_lash(points, target):
            return [(x + closure*(u-x), y + closure*(v-y))
                    for (x,y),(u,v) in zip(points,target)]
        upper = approach_lash(upper,shut)
        lower = approach_lash(lower,reversed(shut))
        tip = upper[-1][1]
    sclera = upper+lower
    if closure != 1:
        paint("#efd6bb", sclera)
    # Clip the paint to the eyelid first. This also keeps large pupils
    # from painting outside the eye on a sideways glance.
    mask=Panel(84,86)
    mask.paint("white",sclera)
    jewel=Panel(84,86)
    jewel.paint(PEARL, sclera)
    x = (35,35,37,35,36,35,36,35)[style] + gaze*7.1
    y = 49 + lid*.33 - (2.1 if sad else 0)
    r = (16.4,15.5,17.6,14.1,16.3,15.1,14.3,14.4)[style]
    jewel.round(rim,x,y,r,r+2)
    jewel.round(iris,x,y+1,r-2.1,r-.9)
    jewel.round(sky,x,y+6,r-3,r-6)
    jewel.round(iris,x,y+2,r-3.1,r-4.4)
    for a in (-.92, -.61, -.27, .28, .57, .88):
        def fleck(angle, t):
            return x+r*t*sin(angle),y+r*t*cos(angle)+.7
        jewel.paint(sky,[fleck(a,.46),fleck(a-.074,.83),fleck(a+.074,.82)])
    jewel.round("#21172e",x,y-2.2,r*.596,r*.63)
    shadow=Panel(84,86)
    shadow.paint((55,31,73,75), curve((6,51),((20,42),(45,41),(67,50)),
                                          ((67,11),(20,11),(6,51))))
    jewel.im.alpha_composite(shadow.im)
    jewel.round("#fffeef", x-5.8,y-4.7,4.45,4.2)
    jewel.round("#ffffda", x+6,y+6,1.9,2)
    if closure != 1:
        ink.im.paste(jewel.im,mask=mask.im.getchannel("A"))
    paint((93,33,39,140),lower+[(x,y+1.8*sin(i*.1745)) for i,(x,y) in enumerate(reversed(lower))])
    paint(INK,upper+[(68,tip-5),(60,tip-5)]+[(x,y-2-3.3*sin(i*.1745)) for i,(x,y) in enumerate(reversed(upper))])
    paint(INK,[(61,tip-4),(70,tip-5),(61,tip+4),(57,tip+7)])
    if style in (0,2,4):
        paint(INK,[(56,tip-6),(67,tip-11),(61,tip-2),(58,tip+2)])
        paint(INK,[(60,tip),(68,tip+1),(59,tip+5)])
    marks()
    return ink.im if supersampled else ink.finish()


def mouth(form, *, supersampled=False):
    panel = Panel(128, 40)
    paint, oval = panel.paint, panel.round
    oval((132, 53, 43, 33), 64, 30, 11, 2.2)
    oval((225, 98, 69, 85), 64, 22, 14, 5)
    dark = "#4b2134"
    if form in (0, 2, 7, 11):
        oval((124, 33, 36, 127), 84, 13 if form != 2 else 10, 2.7, 2)
        paint((246,164,113,122),curve((56,24), ((60,26),(67,26),(70,23)),
                                        ((67,28),(60,28),(56,24))))
    if form == 0:  # slight smile
        paint(dark, curve((42,14), ((56,20), (72,20), (86,12)),
                          ((73,26), (52,25), (42,14))))
    elif form == 1:  # thoughtful
        paint(dark, curve((47,20), ((56,15), (75,13), (81,21)),
                          ((70,19), (64,20), (47,20))))
    elif form == 2:
        paint(dark, curve((39,10), ((54,15), (72,13), (88,8)),
                         ((82,29), (50,32), (39,10))))
        paint(PEARL, curve((44,13), ((54,16), (75,16), (86,11)),
                          ((77,23), (53,23), (44,13))))
    elif form == 3:
        oval(dark,64,18,9,8)
        oval("#ee786d",64,22,5,2)
    elif form == 4:
        paint(dark, curve((43,15), ((55,11), (70,13), (86,14)),
                         ((73,29), (56,29), (43,15))))
        paint("#de6a64", curve((53,22), ((60,18), (67,17), (76,21)),
                               ((68,24), (63,25), (53,22))))
    elif form == 5:
        paint(dark, curve((44,11), ((54,14), (72,14), (84,11)),
                         ((75,32), (53,32), (44,11))))
        paint(PEARL, [(50,14), (78,14), (75,17), (52,17)])
        oval("#f38773",64,23,9,3.5)
    elif form == 6:
        paint(dark, curve((49,20), ((55,12), (70,12), (79,18)),
                          ((68,17), (61,16), (49,20))))
    elif form == 7:
        paint(dark, curve((41,18), ((54,14), (73,17), (87,11)),
                          ((83,20), (54,21), (41,18))))
    elif form == 8: # tight-lipped
        paint(dark, curve((47,18), ((57,17),(72,17),(81,18)),
                          ((75,22),(54,21),(47,18))))
    elif form == 9: # small rounded vowel
        oval(dark, 64,18,6.8,5.4)
        oval("#df756e",64,21,3,1.2)
    elif form == 10: # teeth behind the lip
        paint(dark,curve((46,14),((55,11),(76,11),(83,17)),
                          ((77,23),(51,24),(46,14))))
        paint(PEARL,curve((50,15),((59,14),(74,14),(78,16)),
                           ((69,19),(54,19),(50,15))))
    elif form == 11: # an uneven little smile
        paint(dark,curve((43,16),((54,21),(72,21),(84,9)),
                          ((80,22),(53,27),(43,16))))
        paint((130,52,46,124),[(83,8),(86,15),(80,10)])
    return panel.im if supersampled else panel.finish()


def sheet():
    fabric = Image.new("RGBA", PAPER)
    for i in range(len(STYLES)):
        for j in range(8):
            k=i+8*j
            cell=eye(i,j).resize((64,52),Image.Resampling.LANCZOS)
            fabric.paste(cell, (k%8*64,k//8*52))
    for i in range(12):
        cell=mouth(i).resize((128,30),Image.Resampling.LANCZOS)
        fabric.paste(cell, (128*(i%4),420+30*(i//4)))
    return fabric


if __name__ == "__main__":
    build = Path("build")
    build.mkdir(exist_ok=True)
    im = sheet()
    im.save(build/"portraits.png")
    (build/"portraits.bin").write_bytes(im.tobytes())
