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


# 7 x 7 cells fit eight expressions per face, twelve vowel shapes
# and a two-pixel gutter on the same 512-pixel sheet as the first six.
def eye(style, mood):
    looking = -1 if mood==5 else 1 if mood==6 else 0
    pleased = mood==7
    if looking or pleased:
        mood=0
    panel = Panel(84, 86)
    paint, oval = panel.paint, panel.round
    rim, iris, sky, eyebrow, arch, lid = STYLES[style]
    # Wrap colour from cheek into the lower eyelid. Stop short of the
    # panel seam and keep the warm wash on dark complexions transparent.
    for i in range(15):
        oval((238, 90, 71, i*3+5), 57, 74, 23-i, 8-.33*i)
    tilt = (0, -6, 8, -4, 0)[mood]
    base = 24 - arch - (3 if pleased else 0)
    thick = (4, 9, 6, 10, 4, 6)[style]
    paint(eyebrow, curve((13, base+tilt),
        ((24,base-5+tilt), (53,base-14-tilt), (70,base+2-tilt)),
        ((50,base-4-tilt), (36,base+thick-2), (16,base+thick+tilt))))
    if style == 3:
        paint("#b18965", curve((14,19+tilt), ((27,15+tilt), (49,9), (62,19-tilt)),
                                ((46,14), (29,19), (17,22+tilt))))
    if style == 1:
        paint(eyebrow, [(11,base+tilt),(51,base-5-tilt),(70,base+3-tilt),
                        (51,base+1-tilt),(19,base+thick+tilt)])
    if mood == 4:
        paint(INK, curve((12,53), ((25,57), (44,61), (69,50)),
                         ((56,62), (32,66), (12,53))))
        paint((112,47,48,88),curve((15,47),((27,39),(51,39),(61,48)),
                                    ((49,40),(26,43),(15,47))))
        return panel.finish()
    # Smooth almond, warm white rim, painted glass iris, a single large glint.
    top = 34-lid + (5 if mood == 2 else 0) + (12 if mood == 3 else 0)
    finish = 66+lid - (6 if pleased else 0)
    inside = 53 + (7 if mood == 2 else -3 if mood == 1 else 0) + (3 if mood == 3 else 0)
    paint((126,47,47,103), curve((12,inside), ((16,top-5), (43,top-11), (65,top+6)),
                            ((43,top-7), (21,top+4), (12,inside))))
    white = curve((12,inside), ((21,top-6), (42,top-7), (62,top+8)),
                  ((61,finish+4), (32,finish+9), (12,inside)))
    if style in (1,3,5):
        white = curve((10, inside), ((19,top+1), (48,top-4), (62,top+4)),
                      ((56, finish+7), (28,finish+3), (10,inside)))
    if style==3:
        white=curve((12, inside), ((21,top), (44,top), (59,top+6)),
                    ((62,finish+1),(27,finish+9),(12,inside)))
    if pleased:
        white=curve((12,inside+1), ((20,top-7), (45,top-8), (62,top+10)),
                    ((61,finish+9), (32,finish-12), (12,inside+1)))
    paint(PEARL, white)
    pupil = Panel(84, 86)
    r = (16.8,15.5,17.5,17,18,16.8)[style]+lid - (1 if mood == 1 else 0)
    x, y = (36,36,38,35,37,34)[style]+looking*7.4, 49 + lid*.42
    # A cool crescent, warm flecks and short radial strokes inside
    # the iris. The pupil is round even on the narrow silver eyes.
    pupil.round(rim, x, y, r, r+4)
    pupil.round(iris, x, y+2, r-2.25, r+.4)
    pupil.round(sky, x+.2, y+7, r-3.5, r-5)
    pupil.round(iris, x+.2, y+3, r-3.7, r-4)
    for a in (-.92,-.56,-.31,.236,.53,.84):
        def fleck(theta, scale):
            return (x+r*scale*sin(theta),y+r*scale*cos(theta)+.97)
        pupil.paint(sky,[fleck(a,.53),fleck(a-.095,.86),fleck(a+.089,.87)])
    pupil.round("#19172d", x, y-3.6, r*.581, r*.799)
    pupil.paint((39, 24, 55, 143), curve((7,29), ((8,57), (51,34), (69,52)),
                                                ((78,15), (53,16), (7,29))))
    pupil.round("#fffbe7", x-6, y-5.6, 4.8, 5)
    pupil.round("#ffffff", x+5.5, y+6, 2.2, 2.4)
    pupil.round("#fff8b6", x-5.2, y+11.1, 1.5, 1.2)
    mask = Panel(84, 86)
    mask.paint("white", white)
    panel.im.paste(pupil.im, mask=Image.composite(pupil.im.getchannel("A"),
                        Image.new("L", pupil.im.size), mask.im.getchannel("A")))
    # The upper lash tapers under the outer corner.
    if style==3:
        paint(INK, curve((12,inside),((16,top-4),(51,top-5),(66,top+4)),
                        ((50,top+2),(23,top+1),(12,inside))))
    elif style in (1,5):
        paint(INK, curve((9,inside+2),((11,top-4), (42,top-7), (65,top+1)),
                         ((62,top+9), (58,finish-3), (53,finish-2)),
                         ((58,finish-9), (57,top+13), (57,top+7)),
                         ((39,top+1), (21,top+2), (9,inside+2))))
    elif style==2:
        paint(INK, curve((11,inside), ((19,top-11), (48,top-11), (63,top+6)),
                         ((66,top+10), (60,finish-5), (55,finish-4)),
                         ((61,top-5), (24,top-6), (11,inside))))
    else:
        paint(INK, curve((11,inside+1), ((16,top-9), (43,top-10), (61,top+4)),
                        ((65,top+6), (69,top+4), (73,top+3)),
                        ((70,top+9), (66,top+12), (62,top+13)),
                        ((57,finish+1), (54,finish-1), (49,finish)),
                        ((56,finish-5), (57,top+14), (57,top+11)),
                        ((44,top), (23,top+1), (11,inside+1))))
        paint(INK, [(58,top+10),(71,top+13),(60,top+17)])
    if pleased:
        paint((125,56,43,125), curve((14,57), ((31,53),(44,49),(61,59)),
                                ((43,52),(32,55),(14,57))))
    if style in (0, 2, 5):
        for x,y,r in ((26,74,1.55), (36,77,1.65), (58,72,1.9), (69,76,1.2)):
            oval((114, 44, 36, 176), x,y,r,r)
    if style == 3:
        for dy in (2,6):
            paint((103, 40, 52, 101), [(61,53+dy),(75,56+dy),(65,56+dy)])
    return panel.finish()


def mouth(form):
    panel = Panel(128, 40)
    paint, oval = panel.paint, panel.round
    oval((132, 53, 43, 33), 64, 30, 11, 2.2)
    oval((225, 98, 69, 85), 64, 22, 14, 5)
    dark = "#562738"
    if form == 0:  # slight smile
        paint(dark, curve((42,14), ((52,22), (70,22), (86,12)),
                          ((76,26), (51,27), (42,14))))
    elif form == 1:  # thoughtful
        paint(dark, curve((47,20), ((56,15), (75,13), (81,21)),
                          ((70,19), (64,20), (47,20))))
    elif form == 2:
        paint(dark, curve((39,10), ((61,17), (72,14), (90,8)),
                         ((82,30), (51,33), (39,10))))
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
    return panel.finish()


def sheet():
    fabric = Image.new("RGBA", PAPER)
    for i in range(6):
        for j in range(8):
            k=i+6*j
            cell=eye(i,j).resize((72,60),Image.Resampling.LANCZOS)
            fabric.paste(cell, (k%7*72,k//7*60))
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
