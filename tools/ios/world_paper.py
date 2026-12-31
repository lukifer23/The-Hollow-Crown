"""A cut-paper atlas in the coordinates of the original world chart.

The land and water stay fixed. Roads, settlements and names belong to
the live renderer so this sheet never discloses an undiscovered stop.
"""
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageChops, ImageDraw, ImageFilter
from block_texture import compress

S = 4
SIZE = (640*S, 300*S)
SEA = "#377c8a"


def at(x, y):
    return round(x*S), round((y-42)*S)


def curve(points, closed=False):
    """Uniform Catmull-Rom with a point every few pixels of the sheet."""
    chain = ([points[-1]] + points + points[:2] if closed
             else [points[0]] + points + [points[-1]])
    out = []
    for a, b, c, d in zip(chain, chain[1:], chain[2:], chain[3:]):
        n = max(4, round(abs(complex(*b)-complex(*c))))
        for i in range(n):
            t = i/n
            out.append(tuple(q+.5*t*(r-p+t*(2*p-5*q+4*r-s+t*(3*(q-r)+s-p)))
                             for p, q, r, s in zip(a, b, c, d)))
    out.append(points[0] if closed else points[-1])
    return out


def sheet():
    rng = Random(1729)
    u = rng.uniform
    image = Image.new("RGB", SIZE, SEA)
    draw = ImageDraw.Draw(image)
    land = Image.new("L", SIZE)
    mask = ImageDraw.Draw(land)

    def line(pts, color, width=.5):
        draw.line([at(*p) for p in pts], fill=color, width=max(1, round(S*width)), joint="curve")

    def poly(pts, color):
        draw.polygon([at(*p) for p in pts], color)

    def oval(x, y, w, h, color):
        draw.ellipse((at(x-w, y-h), at(x+w, y+h)), color)

    def halo(x, y, w, h, color, fade=.25):
        # Pigment spreading through the paper. Limit the blur to a local tile.
        r = min(w, h)*fade*S
        margin = round(3*r)
        box = at(x-w, y-h)
        tile = Image.new("L", (round(2*w*S)+2*margin, round(2*h*S)+2*margin))
        ImageDraw.Draw(tile).ellipse((margin, margin, tile.width-margin, tile.height-margin), 235)
        image.paste(color, (box[0]-margin, box[1]-margin, box[0]-margin+tile.width,
                            box[1]-margin+tile.height), tile.filter(ImageFilter.GaussianBlur(r)))

    def coast(points, color):
        pts = curve(points, True)
        for i, (x, y) in enumerate(pts):
            a = sin(.24*x+.04*y)+.35*sin(.81*x+.91*y)
            b = sin(.3*y-.15*x)+.35*sin(.64*x-.43*y)
            pts[i] = x+a, y+b
        line(pts, "#509b9f", 21)
        line(pts, "#91c9bf", 14)
        line(pts, "#65adae", 13)
        line(pts, "#b7dfcc", 7)
        line(pts, "#fff1be", 4.5)
        poly(pts, color)
        line(pts, "#91634e", .7)
        mask.polygon([at(*p) for p in pts], 255)

    # Swells, glints and two sets of sounding lines.
    halo(504, 92, 96, 70, "#266276", .52)
    halo(553, 268, 94, 54, "#529a9a", .46)
    halo(290, 322, 350, 30, "#236477", .54)
    for y in range(34, 357, 7):
        line([(x, y+3*sin(x/28+y/31)+3*sin(x/51-y/42))
              for x in range(-5, 647, 3)], "#5a9d9e", .27)
    for i in range(1550):
        x, y, w = u(0, 640), u(42, 342), u(1, 9)
        col = rng.choice(("#6aacab", "#b8dbbf", "#7cbdb7", "#387687"))
        line([(x-w, y), (x, y-.3), (x+w*.45, y)], col, u(.25, .55))
        if i%11 == 0:
            line(curve([(x-2, y), (x, y-1), (x+2, y), (x+4, y-1), (x+6, y)]), col, .55)

    coast([(-27, 33), (243, 15), (404, 31), (426, 58), (418, 74), (449, 88),
           (459, 100), (438, 119), (441, 137), (464, 152), (495, 148), (514, 169),
           (503, 184), (542, 194), (554, 219), (529, 237), (543, 247), (515, 258),
           (505, 281), (481, 286), (491, 302), (470, 317), (450, 312), (431, 319),
           (383, 322), (366, 314), (337, 319), (300, 305), (292, 291), (263, 285),
           (245, 302), (201, 324), (172, 317), (154, 326), (134, 322), (121, 335),
           (74, 355), (-20, 370)], "#eac689")
    coast([(522, 89), (546, 67), (546, 51), (568, 42), (614, 58), (633, 88),
           (615, 102), (614, 129), (586, 138), (559, 123), (547, 111), (531, 112)],
          "#ecc48a")
    coast([(564, 216), (595, 204), (611, 214), (602, 227), (583, 238), (565, 231)],
          "#b1b277")
    coat = image.copy()
    for x, y, w, h, color in (
            (238, 95, 212, 79, "#b58775"), (266, 132, 159, 43, "#ce9c75"),
            (85, 107, 60, 101, "#bbd3db"), (27, 164, 42, 179, "#bed4d1"),
            (191, 220, 117, 57, "#afbc75"), (96, 228, 59, 44, "#f5cc67"),
            (174, 250, 43, 62, "#ccce7e"), (283, 216, 49, 71, "#90b381"),
            (412, 220, 113, 48, "#639572"), (378, 201, 60, 33, "#7caf74"),
            (399, 310, 101, 41, "#a9555c"), (374, 301, 63, 30, "#9a5b66"),
            (508, 225, 42, 57, "#b1b77d"), (576, 77, 30, 35, "#c59066")):
        halo(x, y, w, h, color, .30)
    # Terraces and furrows.
    for x, y, w, h, color in ((90, 157, 45, 19, "#d7e4df"), (445, 186, 72, 19, "#aeaf6b"),
                              (186, 206, 72, 23, "#d9cf78"), (88, 246, 60, 35, "#dca145"),
                              (295, 259, 68, 18, "#9bab66"), (167, 271, 60, 29, "#b2bf66")):
        for i in range(6):
            pts = [(x+w*cos(t)*(1-i*.084), y+h*sin(t)*(1-i*.105)+1.2*sin(6*t+.05*x))
                   for t in (k*tau/130 for k in range(131))]
            line(pts, color, .52)
    for i in range(87):
        x, y, w = u(65, 310), u(190, 294), u(4, 14)
        if x > 142 and x < 260 and y < 258 and x < 226:
            continue
        col = rng.choice(("#e9b84d", "#f7db85", "#a3b666", "#cfb863", "#dfca75"))
        pts = [(x, y), (x+w, y-3), (x+w+4, y+3), (x+5, y+6)]
        poly(pts, col)
        line(pts[:2], "#ffe698", .6)
        for j in range(1, 4):
            line([(x+w*j/4, y-3*j/4), (x+w*j/4+5, y+6-3*j/4)], "#ae9045", .35)
    image.paste(coat, mask=ImageChops.invert(land))

    def brook(points, w):
        pts = curve(points)
        line(pts, "#f9db98", w+3)
        line(pts, "#407480", w+1)
        line(pts, "#5bafb3", w)
        line([(x-.25*w, y) for x, y in pts], "#c3e6ce", .75)

    brook([(314, 103), (293, 132), (300, 160), (266, 185), (275, 212),
           (251, 233), (252, 249), (279, 269), (268, 280), (276, 289)], 5.7)
    brook([(110, 141), (155, 172), (142, 188), (177, 212),
           (172, 249), (133, 273), (153, 290)], 3.3)
    brook([(176, 219), (193, 228), (209, 216), (240, 218), (265, 224)], 2.2)
    brook([(447, 171), (419, 191), (435, 223), (474, 214),
           (498, 238), (520, 241), (531, 250)], 3.4)
    lake = curve([(120, 283), (136, 280), (150, 270), (171, 279), (180, 295),
                  (167, 303), (141, 309), (134, 299), (116, 299)], True)
    line(lake, "#f5d893", 4)
    poly(lake, "#4a9ca8")
    line(lake, "#478178", 1.2)
    for i in range(29):
        x, y = u(127, 170), u(283, 299)
        if i%3 == 0:
            oval(x, y, 2.4, 1.2, "#b3ba62")
        else:
            line([(x-2, y), (x+2, y)], "#bde9d4", .6)

    def mountain(x, y, h, cold):
        dark, slope, face = (("#596f8a", "#87a3b6", "#d6e7e1") if cold
                            else ("#744754", "#a56354", "#eba06a"))
        w = h*u(.55, .85)
        oval(x, y-.5, w, w*.18, "#80655d" if not cold else "#92afbe")
        left = [(x-w, y), (x-w*.46, y-h*.5), (x-w*.38, y-h*.53), (x, y-h)]
        right = [(x+w*.31, y-h*.72), (x+w*.5, y-h*.44), (x+w*.6, y-h*.41), (x+w, y)]
        ridge = [(x+w*.08, y-h*.7), (x-w*.16, y-h*.42), (x+w*.1, y-h*.51),
                 (x+w*.05, y+h*.04)]
        poly(left+right, dark)
        poly(left+ridge, face)
        poly([right[0], right[1], right[3], (x+w*.57, y-h*.07)], slope)
        for i in range(3):
            b = x-w*(.25+i*.19)
            line([(x-w*.15, y-h*.57), (b, y-h*.25), (b-w*.2, y)], slope, .7)
            line([(x+w*.14, y-h*.39), (x+w*(.18+i*.22), y)], slope, .45)
        poly([(x-w*.4, y-h*.52), left[-1], right[0], (x+w*.39, y-h*.62),
              (x+w*.17, y-h*.69), (x+w*.08, y-h*.58), (x-w*.08, y-h*.73)],
             "#fff4da" if not cold else "#fffdf0")
        line(left+right, dark, .72)

    for i in range(2):
        x = 65+i*5
        while x < 424:
            h = u(22, 43)
            mountain(x, u(69, 87)+i*34, h, x < 147 or x > 301)
            x += h*u(.47, .78)
    for x, y, h in ((116, 135, 53), (85, 148, 36), (211, 139, 47),
                    (240, 145, 32), (365, 117, 56), (334, 139, 39)):
        mountain(x, y, h, x < 146 or x > 300)

    def pine(x, y, h, tone):
        a, b, c = tone
        oval(x+1, y, .44*h, .12*h, a)
        line([(x, y), (x, y-h*.54)], "#573f3b", .92)
        for i in range(3):
            w, top = h*(.37-.065*i), y-h*(.18+.21*i)
            poly([(x-w, top), (x, top-h*.42), (x+w, top), (x, top+h*.05)], b)
            poly([(x-w, top), (x, top-h*.42), (x-.06*h, top-.04*h)], c)

    groups = [(93, 148, 60, 18, 40, ("#59757d", "#466775", "#e0efe4")),
              (370, 197, 47, 39, 60, ("#45634a", "#284d40", "#80b473")),
              (439, 202, 68, 42, 94, ("#336054", "#1e5250", "#79aa61")),
              (379, 238, 94, 29, 101, ("#38583e", "#275b47", "#81a457")),
              (166, 235, 66, 26, 29, ("#757543", "#32624d", "#92b456")),
              (203, 178, 77, 24, 39, ("#716437", "#385a41", "#90a150")),
              (394, 300, 80, 18, 59, ("#672d49", "#5d2f46", "#b5484b"))]
    trees = []
    for x, y, w, h, n, color in groups:
        for _ in range(n):
            t, r = u(0, tau), rng.random()**.5
            trees.append((x+w*cos(t)*r, y+h*sin(t)*r, u(6, 14), color))
    for tree in sorted(trees, key=lambda t:t[1]):
        pine(*tree)

    # Foothill crags, cloud banks and the marsh reeds.
    for i in range(32):
        x, y = u(295, 485), u(285, 309)
        if x < 319 and y > 298:
            continue
        pts = curve([(x-9, y), (x-6, y-5), (x, y-3), (x+8, y-9)])
        line(pts, "#562740", 1.55)
        line([(x-8, y-4), (x-9, y-9), (x-5, y-4)], "#592842", .82)
        oval(x, y-4, 1.2, 1.35, "#e67952")
    for i in range(3):
        x, y = 575+9*i, 86+8*i
        pts = [(x+cos(t)*25, y+sin(t)*15+sin(t*5)*1.3)
               for t in (j*tau/97 for j in range(98))]
        line(pts, "#ac784f", .58)
        line([(a, b-1) for a, b in pts], "#f4cf81", .6)
    for i in range(23):
        pine(u(551, 607), u(87, 115), u(4, 10), ("#926740", "#8c3c2b", "#df8031"))
    for i in range(15):
        x, y = u(-5, 57), u(45, 343)
        line(curve([(x+30, y-6), (x+1, y-2), (x-7, y+3), (x-1, y+7),
                    (x+16, y+6), (x+22, y+4), (x+20, y+2), (x+16, y+2)]), "#fff4d8", .83)
    for i in range(11):
        x, y = u(-5, 43), u(53, 72)+24*i
        scale = u(.65, 1.32)
        pts = [(x-w*scale, y) for w in (13, -13)]
        for j in range(-3, 4):
            r = (9.5-abs(j)*1.75)*scale
            a = x+4*j*scale
            oval(a, y-r*.66, r, r*.74, "#7f9fab")
            oval(a, y-r*.78, r*.97, r*.76, "#f8eee0")
            oval(a-1, y-r*.95, r*.7, r*.59, "#fff8e6")
        line(pts, "#97aeae", .8)
        line([(x-5*scale, y+1), (x+21*scale, y+1)], "#ffefd7", .7)
    for x, y in ((568, 240), (542, 262), (570, 272), (604, 254), (550, 296), (610, 301)):
        for j in range(4):
            a, b = x+u(-7, 7), y+u(-4, 4)
            oval(a, b, 4, 1.45, "#99af6d")
            for k in range(-1, 2):
                line([(a, b), (a+k*2, b-u(4, 8))], "#3c5541", .82)

    # Sails are ornaments, with no fixed ports or hidden landmarks.
    for x, y, s in ((489, 115, 1.04), (610, 171, .78), (576, 324, .72), (271, 323, .63)):
        line([(x-14*s, y+2*s), (x+13*s, y+2*s)], "#b9e5d4", .8)
        poly([(x-11*s, y-3*s), (x+11*s, y-3*s), (x+6*s, y+2*s), (x-6*s, y+2*s)], "#713f35")
        line([(x, y-24*s), (x, y-3*s)], "#4b3733", 1.22)
        poly([(x-1, y-21*s), (x-10*s, y-6*s), (x-1, y-6*s)], "#fff0c8")
        poly([(x+1, y-19*s), (x+8*s, y-6*s), (x+1, y-6*s)], "#f6b14d")
        poly([(x, y-24*s), (x-8*s, y-22*s), (x, y-20*s)], "#e64c37")

    # Cartographer's rose in the open sea at the foot of the chart.
    x, y = 618, 317
    for r, col in ((17, "#36586a"), (16.3, "#fbd292"), (15.65, "#427884"),
                   (12, "#ffdc98"), (11.6, "#305667")):
        oval(x, y, r, r, col)
    for i in range(24):
        c, s = cos(i*pi/12), sin(i*pi/12)
        line([(x+c*13, y+s*13), (x+c*15, y+s*15)], "#ffdb98", .6)
    for i in range(8):
        c, s = cos(i*pi/4), sin(i*pi/4)
        r = 19 if i%2 == 0 else 10
        for sign in (-1, 1):
            dark = "#bd4933" if i == 6 else "#ab7247"
            poly([(x, y), (x-s*2.8*sign, y+c*2.8*sign), (x+c*r, y+s*r)],
                 "#fff4ce" if sign < 0 else dark)
    oval(x, y, 2.5, 2.5, "#f8db8f")
    oval(x, y, 1.5, 1.5, "#50313a")
    # Low-frequency washes and the tooth of the rag stock.
    for scale, depth in ((28, 24), (8, 15), (1, 18)):
        w, h = SIZE[0]//scale, SIZE[1]//scale
        noise = Image.frombytes("L", (w, h), rng.randbytes(w*h))
        layer = noise.point([round((i-128)*depth/256)+128 for i in range(256)])
        if scale > 1:
            layer = layer.resize(SIZE, Image.Resampling.BICUBIC)
        image = ImageChops.add(image, layer.convert("RGB"), offset=-128)
    return image


if __name__ == "__main__":
    with TemporaryDirectory() as tmp:
        data = b"".join(compress(Path(tmp), sheet(), 0))
    Path(sys.argv[1]).write_bytes(data)
