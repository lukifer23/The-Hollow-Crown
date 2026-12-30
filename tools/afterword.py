"""Homeward pages of the traveler's book. Drawn at the same scale as chapters."""
from math import cos, pi, sin

from chapters import (GILT, H, HONEY, INDIGO, INK, MILK, MINT, PINE, POP, RUST,
                      SEA, W, WINE, polar, ring)


def box(a, x, y, w, h, c):
    a.poly(c, (x, y), (x+w, y), (x+w, y+h), (x, y+h))


def arc(a, x, y, r, start, end, width, c, flat=1):
    points = []
    for i in range(33):
        theta = (start + (end-start)*i/32)*pi/180
        points.append((x+r*cos(theta), y+r*sin(theta)*flat))
    a.line(c, width, *points)


def hill(a, y, c, edge):
    pts = [(x, y+8*sin(x/39)) for x in range(0, W+10, 7)]
    a.poly(c, *pts, (W, H), (0, H))
    a.line(edge, 1, *pts)


def daisies(a, x, y, s, c=MILK):
    for angle in range(5):
        a.disc(*polar(x, y, s, angle*2*pi/5), .72*s, c)
    a.disc(x, y, s*.68, HONEY)


def flame(a, x, y, s):
    for color, r in ((POP, 1.3), (GILT, 1), (MILK, .58)):
        w = r*s
        a.poly(color, (x, y), (x-w, y-w), (x-.7*w, y-2.1*w),
               (x-.3*w, y-1.45*w), (x+.5*w, y-3.3*w), (x+w, y-w))
        a.disc(x, y-w, w*.9, color)


def kettle(a, x, y, s):
    arc(a, x, y-8*s, 14*s, 178, 360, 3*s, INK)
    a.disc(x, y, 17*s, INK)
    a.poly(INK, (x+9*s, y+9*s), (x+29*s, y-14*s),
           (x+18*s, y-12*s), (x+9*s, y-7*s))
    a.line(GILT, 1.8*s, (x-12*s, y-11*s), (x+12*s, y-11*s))
    a.line(POP, 2*s, (x-12*s, y-5*s), (x-12*s, y+4*s), (x-6*s, y+10*s))


def lamp(a, x, y, s):
    a.disc(x, y-32*s, 6*s, None, GILT, 2*s)
    a.poly(INK, (x-19*s, y-18*s), (x, y-32*s), (x+19*s, y-18*s),
           (x+15*s, y-17*s), (x+11*s, y+20*s), (x-11*s, y+20*s), (x-15*s, y-17*s))
    a.poly(HONEY, (x-11*s, y-16*s), (x+11*s, y-16*s),
           (x+7*s, y+13*s), (x-7*s, y+13*s))
    a.line(GILT, 2*s, (x-18*s, y-19*s), (x+18*s, y-19*s))
    flame(a, x, y+10*s, s*6)
    box(a, x-14*s, y+17*s, 28*s, 2*s, GILT)


def wick(a):
    a.stars()
    a.halo(84, 77, 34)
    a.ridge(133, PINE, SEA)
    for x in (10, 28, 136, 160):
        a.fir(x, 168, a.rng.randint(70, 103), INK)
    hill(a, 146, INK, MINT)
    box(a, 80, 92, 8, 65, INK)
    lamp(a, 84, 81, 1.58)
    for x, y in ((24, 153), (43, 166), (68, 155), (124, 148), (149, 162)):
        a.line(SEA, 2, (x-4, y+13), (x, y))
        a.flare(x, y, MILK, 5)
        a.disc(x, y, 1.4, MINT)


def duty(a):
    a.stars()
    a.halo(113, 60, 23)
    a.ridge(119, WINE, POP)
    hill(a, 136, PINE, HONEY)
    a.poly(INK, (2, 168), (52, 128), (74, 121), (168, 140), (168, H), (2, H))
    # The knots on Fen's thread and a long journey winding home behind it.
    a.line(GILT, 3, (152, 112), (98, 109), (77, 114), (105, 117), (103, 123), (42, 153))
    box(a, 20, 42, 12, 132, INK)
    a.line(HONEY, 2, (31, 58), (32, 144))
    box(a, 21, 55, 7, 10, POP)
    a.line(INK, 9, (4, 71), (65, 107), (104, 123), (173, 126))
    a.line(POP, 5, (4, 71), (65, 107), (104, 123), (173, 126))
    for x, y in ((46, 96), (72, 110), (100, 121), (131, 124)):
        a.disc(x, y, 7, WINE, GILT, 2)
        a.line(MILK, 2, (x-5, y+2), (x+4, y-5))
        a.line(POP, 3, (x+3, y+5), (x+8, y+20), (x+4, y+28))


def hart(a):
    a.halo(82, 69, 42)
    a.ridge(139, PINE, SEA)
    hill(a, 161, INK, MINT)
    for d in (-1, 1):
        def point(x, y):
            return 84+d*x, y
        for w, col in ((8, WINE), (5, GILT)):
            a.line(col, w, point(7, 92), point(26, 73), point(40, 61), point(44, 30))
            a.line(col, w*.75, point(33, 67), point(28, 52), point(26, 30))
            a.line(col, w*.6, point(42, 58), point(54, 48), point(57, 39))
            a.line(col, w*.55, point(20, 79), point(13, 56), point(16, 44))
        a.poly(INK, point(0, 86), point(21, 83), point(48, 73), point(38, 89),
               point(21, 96), point(9, 122), point(11, 142), point(35, 191), point(0, H))
        a.poly(HONEY, point(0, 93), point(19, 92), point(13, 109), point(6, 128), point(0, 130))
        a.poly(WINE, point(16, 96), point(14, 112), point(5, 116))
        a.disc(*point(12, 103), 2.5, INK)
        a.disc(*point(12, 102), 1.3, MILK)
    a.disc(84, 126, 7, INK)
    a.flare(84, 93, MILK, 5)
    for x, y, c in ((52, 156, POP), (84, 162, GILT), (117, 152, MINT)):
        a.disc(x, y, 10, c, INK, 2)
        a.line(PINE, 3, (x, y-7), (x+2, y-16))
        a.poly(SEA, (x, y-12), (x-13, y-16), (x-8, y-10))


def quiet(a):
    a.stars()
    a.disc(95, 52, 31, MILK)
    a.ridge(113, PINE, SEA)
    for x in (17, 33, 58, 137, 155):
        a.fir(x, 149, a.rng.randint(60, 103), INK)
    hill(a, 113, PINE, MINT)
    a.poly(HONEY, (42, 109), (53, 95), (90, 94), (105, 84), (101, 64), (123, 71),
           (138, 85), (123, 89), (112, 85), (104, 116), (67, 122), (53, 118), (36, 100))
    a.poly(HONEY, (107, 75), (89, 54), (102, 59), (109, 68), (121, 51), (118, 72))
    a.disc(118, 76, 2, INK)
    a.disc(136, 84, 3, INK)
    for x, y in ((62, 101), (75, 104), (86, 100), (70, 112)):
        a.disc(x, y, 2, MILK)
    for pts in (((54, 115), (50, 131), (60, 152)), ((62, 117), (70, 134), (73, 149)),
                ((88, 114), (92, 151)), ((98, 110), (112, 131), (104, 142))):
        a.line(HONEY, 4, *pts)
        a.line(INK, 5, pts[-1], (pts[-1][0]+5, pts[-1][1]+1))
    hill(a, 161, INK, SEA)
    for i in range(6):
        a.line(SEA, 1, (25+i*22, 165), (28+i*22, 151+i%3*6))


def feather(a):
    a.stars()
    for r, c in ((61, HONEY), (57, INK), (45, MINT)):
        a.disc(84, 96, r, None, c, 1.3)
    for i in range(16):
        a.flare(*polar(84, 96, 54, pi*i/8), MILK, 3 if i%4 else 5)
    a.poly(GILT, (54, 123), (51, 96), (64, 70), (98, 42), (128, 33),
           (123, 70), (99, 109), (80, 126), (71, 122))
    a.poly(HONEY, (54, 123), (128, 33), (123, 70), (99, 109), (80, 126))
    for i in range(6):
        x, y = 53+10*i, 128-13*i
        a.line(WINE, 1.8, (x, y), (x+24, y-2-i))
        a.line(WINE, 1.5, (x-2, y-3), (x-4, y-23))
    a.line(MILK, 3, (35, 155), (128, 33))


def bird(a, x, y, c):
    a.disc(x, y, 10, c)
    a.disc(x+7, y-7, 8, c)
    a.poly(c, (x, y+6), (x-22, y+17), (x-9, y-2))
    a.poly(INK, (x+3, y-2), (x-14, y+6), (x-5, y+6))
    a.poly(GILT, (x+14, y-10), (x+24, y-8), (x+13, y-5))
    a.disc(x+8, y-10, 1.6, INK)


def voices(a):
    a.stars()
    a.halo(110, 58, 23)
    a.ridge(129, WINE, RUST)
    box(a, 33, 17, 6, 171, INK)
    for i, (x, y) in enumerate(((63, 59), (97, 98), (125, 134))):
        a.line(INK, 6, (26, y+12), (x+22, y+10))
        bird(a, x, y, MINT)
        for j in range(2):
            a.flare(x+21+6*j, y-19-j*6, INK if i == 0 else MILK, 3.3)
    hill(a, 159, INK, GILT)


def patch(a):
    a.stars()
    for i in range(4):
        for j in range(4):
            x, y = 22+31*i, 38+31*j
            c = (WINE, SEA, PINE, RUST)[(j+i*3)%4]
            box(a, x, y, 31, 31, c)
            a.poly(INK, *ring(x+15, y+15, 14, 4))
            a.flare(x+15, y+15, MINT if j%2 else GILT, 7)
            for k in range(4):
                a.line(MILK, .8, (x+2+k*7, y+1), (x+6+k*7, y+1))
                a.line(GILT, .8, (x+1, y+2+k*7), (x+1, y+6+k*7))
    a.poly(INK, (51, 94), (117, 94), (114, 126), (84, 141), (54, 126))
    a.line(GILT, 2, (51, 94), (54, 126), (84, 141), (114, 126), (117, 94))
    for y, x in ((67, 75), (76, 89), (53, 90)):
        a.flare(x, y, MILK, 5)
    a.poly(POP, (69, 109), (78, 105), (84, 111), (90, 105), (99, 109), (84, 126))


def wedding(a):
    a.stars()
    a.halo(84, 77, 33)
    hill(a, 142, PINE, MINT)
    a.poly(INK, (41, 172), (75, 140), (74, 120), (39, 97), (33, 76),
           (59, 96), (84, 103), (117, 75), (112, 96), (94, 119),
           (97, 142), (129, 160), (91, 153), (81, 172), (74, 154))
    for i in range(18):
        x, y = polar(84, 79, 48, i*pi/9)
        a.disc(x, y, 10, PINE, INK)
        daisies(a, x, y, 5, MILK if i%2 else POP)
    for x in (75, 93):
        a.disc(x, 75, 14, None, HONEY, 4)
        a.disc(x, 75, 14, None, WINE, 1.2)


def wool(a):
    a.stars()
    a.halo(89, 57, 31)
    a.ridge(122, PINE, SEA)
    hill(a, 133, PINE, MINT)
    for x, y in ((43, 128), (57, 123), (96, 121), (107, 127)):
        a.line(INK, 7, (x, y-19), (x, y+16))
    for x, y in ((48, 103), (47, 90), (63, 83), (79, 88), (95, 88), (103, 101),
                 (89, 111), (67, 109)):
        a.disc(x, y, 18, "#f3a29d")
    a.disc(114, 91, 16, INK)
    a.disc(123, 104, 11, INK)
    a.poly(INK, (105, 89), (86, 77), (112, 76), (143, 70), (121, 93))
    a.disc(117, 89, 3, MILK)
    a.disc(118, 90, 1.5, INK)
    a.disc(110, 117, 7, GILT, RUST, 2)
    for x in (31, 57, 81, 115, 141):
        daisies(a, x, 164-9*cos(x), 3)


def window(a):
    a.stars()
    a.disc(84, 95, 61, GILT, INK, 6)
    box(a, 23, 90, 122, 62, GILT)
    box(a, 29, 119, 110, 34, HONEY)
    for x in (21, 147):
        box(a, x-5, 51, 10, 109, INK)
    box(a, 17, 151, 134, 10, INK)
    box(a, 17, 151, 134, 2, POP)
    for x, y in ((46, 65), (87, 49), (123, 85), (59, 119)):
        a.flare(x, y, MILK, 5)
    # Its bearer can be any of Tor's cutouts.
    lamp(a, 82, 114, 1.9)
    for i in range(3):
        a.line(PINE, 3, (17+i*4, 180), (34+i*7, 136+i*9), (53+i*7, 129+i*9))
        a.disc(50+i*7, 145+i*9, 7, MINT, PINE, 1.2)


def barley(a):
    a.stars()
    a.halo(114, 60, 22)
    a.ridge(122, WINE, RUST)
    a.poly(INK, (39, 142), (56, 62), (80, 62), (98, 142))
    a.poly(INK, (39, 75), (67, 50), (94, 75))
    for i in range(4):
        def tip(u, v):
            c, s = cos(.61+i*pi/2), sin(.61+i*pi/2)
            return 67+u*c-v*s, 78+u*s+v*c
        a.poly(MILK, tip(18, 2), tip(52, 2), tip(46, 14), tip(16, 9))
        a.line(HONEY, 2, tip(0, 0), tip(54, 0))
    a.disc(67, 78, 5, GILT, WINE, 2)
    box(a, 64, 116, 9, 14, GILT)
    hill(a, 143, HONEY, GILT)
    for i in range(13):
        x, y = 14+12*i, a.rng.randint(124, 156)
        a.line(INK, 1.3, (x-4, H), (x, y))
        for j in range(4):
            a.line(WINE, 3, (x+(4 if j%2 else -4), y+5*j-4), (x, y+5*j+3))


def penny(a):
    a.stars()
    a.halo(83, 85, 47)
    a.ridge(142, PINE, SEA)
    for s in (-1, 1):
        for i in range(3):
            a.line(INK, 4, (84+20*s, 80+16*i), (84+37*s, 75+19*i),
                   (84+47*s, 68+25*i))
        a.line(INK, 2, (84, 64), (84+15*s, 46), (84+21*s, 46))
        a.disc(84+21*s, 46, 3, WINE)
    a.disc(84, 69, 17, INK)
    a.disc(84, 101, 31, SEA, INK, 4)
    a.line(INK, 4, (84, 70), (84, 134))
    for x, y in ((71, 89), (97, 89), (68, 106), (100, 106)):
        a.disc(x, y, 4.5, MINT)
    for i in range(4):
        a.line(HONEY if i%2 else INK, 7, (21, 120+i*9), (84, 136+i*10), (147, 120+i*9))
    for x in range(24, 148, 12):
        a.line(GILT, 2, (x, 121+.27*(62-abs(x-84))), (x, 153+.3*(62-abs(x-84))))


def river(a):
    a.stars()
    a.ridge(106, PINE, SEA)
    a.halo(84, 65, 27)
    a.poly(INK, (23, 158), (53, 89), (83, 69), (115, 90), (144, 158))
    for side in (-1, 1):
        for i in range(9):
            x = 84+side*(27+i*3)
            a.line([MINT, PINE, SEA, MILK][i%4], 3,
                   (x+side*11, 157), (x, 128), (x+side*3, 85-i*3),
                   (x+side*12, 64-i*4), (x+side*11, 38-i))
        for y in range(5):
            a.flare(84+side*(34+y*7), 31+y*16, MILK, 3)
    a.waves(150, PINE)
    for i in range(8):
        w = 7+i*4
        box(a, 84-w, 96+i*10, 2*w, 11, INK)
        box(a, 84-w, 96+i*10, 2*w, 2, GILT if i < 5 else HONEY)


def suns(a):
    a.stars()
    a.ridge(111, PINE, MINT)
    for x in (15, 33, 138, 158):
        a.fir(x, 133, 27+x%13, INK)
    box(a, 0, 125, W, 67, SEA)
    for i, (x, y) in enumerate(((48, 65), (84, 35), (120, 65))):
        a.halo(x, y, 11)
        a.disc(x, 162-16*(i%2), 6, MILK, GILT, 2)
    arc(a, 82, 146, 66, -41, 191, 1.6, MINT, .36)
    arc(a, 79, 134, 37, -12, 208, 1.2, MILK, .42)
    a.line(INK, 3, (30, 194), (53, 173), (94, 161), (128, 138))
    a.line(MINT, 1, (36, 194), (58, 174), (95, 163), (130, 140))


def paper_boat(a, x, y, c):
    a.poly(INK, (x-19, y-8), (x-10, y+4), (x+10, y+4), (x+19, y-8))
    a.poly(c, (x-16, y-6), (x+16, y-6), (x+9, y+2), (x-9, y+2))
    a.poly(MILK, (x-11, y-4), (x, y-17), (x+11, y-4))
    a.poly(HONEY, (x, y-4), (x, y-17), (x+11, y-4))


def seven(a):
    a.stars()
    for i in range(3):
        y = 32 + i*45
        arc(a, 84, y-27, 76, 8, 172, 1.8, GILT, .82)
        xs = (41, 84, 127) if i == 1 else (63, 105)
        for j, x in enumerate(xs):
            a.line(MILK, 1.3, (x, y+13), (x, y+36))
            paper_boat(a, x, y+44, (MINT, POP, GILT)[(i+j)%3])
            a.disc(x, y+14, 3, MILK, WINE)


def boot(a, x, y, s):
    # Toe to the right. The two little nails are a farrier's signature.
    def cut(c, *points):
        a.poly(c, *((x+u*s, y+v*s) for u, v in points))
    cut(INK, (-22, -42), (7, -42), (4, -23), (16, -16), (32, -14),
        (38, -8), (36, -1), (12, 0), (-3, -4), (-6, 1), (-23, 1))
    cut(WINE, (-19, -35), (2, -35), (0, -20), (13, -14), (1, -10), (-17, -15))
    cut(POP, (-20, -39), (7, -39), (7, -35), (-20, -35))
    cut(HONEY, (-21, -5), (-4, -5), (-7, -1), (-21, -1))
    for u in (-18, -10):
        a.disc(x+u*s, y-3*s, s, MILK)
    for i in range(3):
        a.line(GILT, 1.5*s, (x-5*s, y+(-30+i*5)*s), (x+3*s, y+(-28+i*5)*s))
    a.line(GILT, s, (x+6*s, y-5*s), (x+33*s, y-5*s))


def heel(a):
    a.stars()
    a.halo(58, 75, 31)
    for x in (113, 140):
        box(a, x, 28, 8, 120, WINE)
        box(a, x, 28, 2, 120, GILT)
    a.line(INK, 10, (77, 42), (126, 121))
    a.line(POP, 2, (82, 44), (126, 115))
    a.poly(INK, (39, 53), (102, 22), (111, 42), (55, 70), (37, 67))
    a.line(GILT, 2, (41, 52), (101, 23))
    a.line(HONEY, 2, (98, 27), (104, 42))
    box(a, 0, 137, W, 58, INK)
    box(a, 0, 135, W, 3, GILT)
    boot(a, 69, 135, 1.34)
    for i in range(7):
        arc(a, 38+i*9, 157, 7, -100, 248, 2.8, HONEY, 1.36)
    a.line(GILT, 3, (96, 150), (118, 150), (121, 157), (137, 157))
    a.flare(126, 69, MILK, 7)


def fair(a):
    a.stars()
    a.halo(83, 69, 32)
    a.waves(118)
    a.line(INK, 3, (1, 26), (79, 63), (166, 35))
    for i, c in enumerate((MILK, SEA, RUST, HONEY, RUST, SEA, MILK)):
        x = 20+i*19
        y = 62-abs(83-x)*.39
        a.poly(c, (x, y), (x+15, y), (x+8, y+17))
    # Little claw, big seat.
    box(a, 22, 137, 125, 29, INK)
    box(a, 18, 135, 132, 5, GILT)
    for side in (-1, 1):
        for i in range(3):
            x = 84+side*(25+i*7)
            a.line(INK, 6, (84+side*19, 115), (x, 110+3*i), (x+side*7, 133))
            a.line(POP, 3, (84+side*19, 115), (x, 110+3*i), (x+side*7, 133))
        x = 84+side*47
        a.line(RUST, 6, (84+side*18, 111), (x, 96))
        a.disc(x, 93, 14, RUST, INK, 2)
        a.poly(INDIGO, (x-7, 76), (x, 95), (x+7, 76))
        a.line(INK, 6, (84+side*11, 101), (84+side*14, 88))
        a.disc(84+side*14, 88, 7, MILK, INK, 1.8)
        a.disc(87+side*14, 88, 3, INK)
    a.poly(INK, (54, 104), (71, 95), (97, 95), (114, 105), (107, 122),
           (90, 130), (71, 128), (60, 120))
    a.poly(POP, (57, 105), (71, 97), (97, 97), (111, 105), (104, 120),
           (88, 127), (72, 125), (62, 119))
    arc(a, 84, 109, 9, 18, 162, 2, INK, .62)
    a.flare(72, 107, MILK, 3)
    for x in range(32, 143, 18):
        a.poly(POP, *ring(x, 152, 5, 4))


def bow(a):
    a.stars()
    a.halo(107, 80, 26)
    a.waves(113, PINE)
    a.line(INK, 4, (73, 125), (73, 30))
    a.poly(RUST, (74, 30), (101, 35), (82, 42), (74, 41))
    a.poly(MILK, (67, 44), (29, 110), (67, 101))
    a.poly(HONEY, (67, 44), (57, 93), (29, 110))
    a.poly(GILT, (78, 47), (112, 98), (78, 104))
    a.line(INK, 2, (73, 32), (137, 109))
    a.poly(INK, (16, 111), (91, 117), (151, 98), (123, 135), (41, 135))
    a.line(GILT, 3, (16, 111), (91, 117), (151, 98))
    for x in range(50, 132, 15):
        a.disc(x, 126-(x-50)*.06, 2.3, POP)
    a.disc(105, 144, 31, INDIGO, GILT, 3)
    a.disc(105, 144, 25, None, SEA)
    for angle in range(12):
        t = angle*pi/6
        a.line(MINT, 1, polar(105, 144, 21, t), polar(105, 144, 25, t))
    a.poly(POP, (117, 120), (107, 151), (97, 144))
    a.poly(MILK, (93, 168), (107, 151), (97, 144))
    a.disc(105, 144, 3, GILT)


def chime(a, x, y, s, c):
    a.disc(x, y-25*s, 5*s, None, GILT, 2*s)
    a.disc(x, y+7*s, 6*s, c, INK, 1.5*s)
    a.poly(INK, (x-20*s, y+6*s), (x-14*s, y-2*s), (x-11*s, y-18*s),
           (x, y-25*s), (x+11*s, y-18*s), (x+14*s, y-2*s), (x+20*s, y+6*s))
    a.poly(c, (x-16*s, y+3*s), (x-11*s, y-2*s), (x-9*s, y-17*s),
           (x-2*s, y-21*s), (x-3*s, y-4*s), (x+11*s, y+3*s))
    a.line(MILK, s, (x-9*s, y-6*s), (x-7*s, y-16*s))
    a.line(GILT, 2*s, (x-18*s, y+4*s), (x+18*s, y+4*s))


def last_ferry(a):
    a.stars()
    a.ridge(130, PINE, SEA)
    a.waves(131)
    for x, y, s in ((34, 88, .79), (84, 69, 1.05), (134, 88, .79)):
        a.line(GILT, 1.5, (x, 5), (x, y-30*s))
        chime(a, x, y, s, HONEY)
        for dx in (-1, 1):
            a.line(MINT, 1.4, (x+dx*23*s, y+3), (x+dx*30*s, y-2))
    a.poly(INK, (20, 135), (148, 135), (128, 149), (40, 149))
    a.line(GILT, 2, (20, 135), (148, 135))
    box(a, 59, 113, 46, 22, INK)
    box(a, 51, 111, 64, 4, GILT)
    for x in range(63, 103, 10):
        box(a, x, 118, 5, 8, MILK)
    a.halo(83, 96, 7)
    a.disc(83, 96, 6, POP)
    for i in range(3):
        a.line(GILT, 2, (50+9*i, 154+7*i), (115-9*i, 154+7*i))


def minute(a):
    a.stars()
    a.disc(83, 76, 51, INDIGO, GILT, 3)
    a.disc(83, 76, 45, PINE, MINT)
    for i in range(60):
        t = i*pi/30
        key = i % 5 == 0
        a.line(GILT if key else MINT, 2.8 if key else .8,
               polar(83, 76, 35 if key else 41, t), polar(83, 76, 44, t))
    a.line(MILK, 3, (83, 38), (83, 76), (106, 64))
    a.disc(83, 76, 5, POP, MILK)
    hill(a, 138, INK, GILT)
    for x, y in ((28, 123), (48, 141), (79, 119), (109, 128), (134, 112)):
        a.line(MINT, 2, (x, y), (x+7, 168))
        a.poly(SEA, (x+4, y+26), (x-13, y+12), (x, y+15))
        a.poly(MINT, (x+4, y+29), (x+17, y+17), (x+9, y+17))
        daisies(a, x, y, 7, GILT if x == 79 else POP if x == 28 else MILK)


def oars(a):
    a.stars()
    a.halo(86, 72, 24)
    a.ridge(115, WINE, RUST)
    a.waves(116, PINE)
    a.poly(INK, (0, 77), (165, 98), (165, 135), (32, 122))
    a.line(GILT, 4, (0, 77), (165, 98))
    a.line(POP, 2, (0, 89), (167, 110))
    for x in range(54, 165, 32):
        y = 77+x*.13
        a.disc(x, y, 6, WINE, GILT, 1.7)
        a.line(INK, 9, (x+16, y-23), (x-34, y+51))
        a.line(HONEY, 5, (x+16, y-23), (x-34, y+51))
        a.poly(GILT, (x-17, y+30), (x-23, y+28), (x-48, y+62), (x-36, y+68),
               (x-15, y+33))
        a.line(RUST, 2, (x-24, y+38), (x-36, y+56))
        arc(a, x-42, y+66, 13, -60, 231, 2, MINT, .26)


def feet(a):
    a.stars()
    a.halo(111, 82, 34)
    hill(a, 117, PINE, MINT)
    hill(a, 137, INK, GILT)
    for x, y, h in ((43, 125, 70), (90, 114, 93), (127, 109, 59)):
        a.fir(x, y, h, INK)
        for side in (-1, 1):
            a.line(INK, 5, (x, y-15), (x+side*5, y-4),
                   (x+side*11, y-4-(side == -1)*7), (x+side*15, y-4-(side == -1)*7))
    for x, y, r in ((39, 170, 14), (67, 149, 11), (93, 142, 9), (103, 127, 5), (125, 121, 4)):
        a.disc(x-2, y, r*.58, HONEY)
        a.poly(GILT, (x-r/2, y-r/5), (x, y-r*1.25), (x+r, y-r), (x+r/2, y))
        a.poly(MINT, (x, y-r/3), (x-1, y-r), (x+r/2, y-r*1.35), (x+r/3, y-r*.7))
        a.line(PINE, 1, (x, y-r/3), (x+r/2, y-r*1.35))


def cuff(a):
    a.stars()
    a.halo(120, 68, 17)
    a.ridge(122, PINE, SEA)
    a.waves(125)
    a.line(INK, 10, (0, 42), (168, 80))
    a.line(GILT, 6, (0, 42), (168, 80))
    for x in range(12, 162, 9):
        y = 42+x*.225
        a.line(HONEY, 2.2, (x-3, y+3), (x+3, y-3))
    a.poly(INK, (44, 53), (49, 44), (62, 44), (101, 56), (107, 87),
           (97, 151), (47, 145), (52, 98))
    a.poly(RUST, (46, 54), (51, 46), (64, 47), (90, 54), (98, 78),
           (94, 147), (50, 143), (57, 83))
    a.line(POP, 4, (61, 48), (69, 71), (62, 105))
    a.line(HONEY, 3, (85, 60), (82, 99))
    a.poly(WINE, (53, 100), (98, 106), (94, 147), (50, 143))
    for i in (0, 28):
        a.line(GILT, 2, (54, 106+i), (96, 111+i))
    a.disc(78, 123, 14, PINE, GILT, 2)
    a.disc(78, 123, 10, SEA, MINT)
    for x in (75, 81):
        a.disc(x, 123, 2, INK)
    a.flare(83, 116, MILK, 5)
    paper_boat(a, 129, 145, MILK)


def pears(a):
    a.stars()
    a.halo(79, 95, 25)
    a.ridge(132, WINE, POP)
    a.line(INK, 12, (9, 87), (38, 49), (74, 47), (116, 36), (163, 52))
    for x, y, c in ((38, 76, HONEY), (70, 71, GILT), (106, 64, HONEY), (132, 77, GILT)):
        a.line(INK, 2, (x, y-9), (x+5, y-36))
        a.poly(MINT, (x, y-14), (x+8, y-24), (x+17, y-20), (x+10, y-14))
        a.poly(c, (x-4, y-13), (x+4, y-13), (x+11, y), (x-11, y))
        a.disc(x, y, 11, c)
        a.disc(x-5, y-3, 2, MILK)
    arc(a, 129, 119, 17, 180, 360, 6, INK)
    for x in (112, 122, 136, 146):
        box(a, x, 118, 4, 51, INK)
    box(a, 104, 146, 58, 5, INK)
    box(a, 0, 138, 108, 56, INK)
    box(a, 0, 136, 110, 3, GILT)
    kettle(a, 43, 120, .95)
    a.poly(MILK, (69, 125), (102, 125), (92, 136), (78, 136))
    for x in (80, 89):
        a.line(MILK, 1.5, (x, 120), (x-4, 115), (x+1, 110))


def masonry(a, y, c, edge):
    box(a, 0, y, W, H-y, c)
    for k in range(5):
        v = y+12*k
        a.line(edge, .8, (0, v), (W, v))
        for x in range((k % 2)*17, W, 34):
            a.line(edge, .8, (x, v), (x, v+12))


def loaf(a):
    a.stars()
    # The pipe that used to warm the snow leads behind the baker's oven.
    a.line(INK, 19, (35, 150), (35, 59), (107, 59), (107, 82))
    a.line(HONEY, 11, (35, 150), (35, 59), (107, 59), (107, 82))
    a.line(MILK, 2, (31, 107), (31, 55), (97, 55))
    for x in (54, 90):
        box(a, x, 49, 6, 20, INK)
    bird(a, 78, 37, MILK)
    a.disc(97, 121, 49, WINE, HONEY, 2)
    a.disc(97, 121, 39, INK, POP, 2)
    for i in range(9):
        t = i*pi/8
        a.line(INK, 1, polar(97, 121, 39, -t), polar(97, 121, 48, -t))
    for x in (80, 97, 114):
        flame(a, x, 132, 11 if x == 97 else 8)
    masonry(a, 135, INK, WINE)
    a.line(GILT, 4, (13, 149), (133, 149))
    arc(a, 66, 143, 33, 180, 360, 10, HONEY, .54)
    a.poly(HONEY, (33, 145), (40, 133), (68, 125), (94, 132), (100, 146))
    for x in (55, 68, 81):
        a.line(MILK, 3, (x-6, 126), (x+1, 136))
    for x, y in ((22, 113), (37, 95), (141, 85), (124, 48)):
        a.flare(x, y, MINT, 4)


def houses(a, x, y, w, c):
    box(a, x-w, y-w*1.7, w*2, w*1.7, c)
    box(a, x+w*.35, y-w*2.55, .38*w, w*1.35, c)
    a.poly(c, (x-w*1.3, y-w*1.6), (x, y-w*2.7), (x+w*1.3, y-w*1.6))
    a.line(MINT, 2, (x-w*1.3, y-w*1.6), (x, y-w*2.7), (x+w*1.3, y-w*1.6))
    box(a, x-w*.37, y-w*1.35, w*.74, w*.75, HONEY)
    box(a, x-w*.29, y-w*1.27, w*.58, w*.59, MILK)
    a.line(c, 1.4, (x, y-w*1.32), (x, y-.58*w))


def round_strip(a):
    a.stars()
    a.halo(103, 49, 20)
    a.ridge(113, PINE, MINT)
    hill(a, 121, INK, MINT)
    for x, y in ((34, 118), (120, 105), (138, 117)):
        houses(a, x, y, 14, INK)
    a.poly(GILT, (66, 41), (77, 54), (70, 103), (85, 120), (148, 128),
           (145, 166), (93, 157), (49, 131), (39, 100), (44, 55))
    a.disc(60, 55, 17, HONEY, GILT, 2)
    a.disc(60, 55, 10, WINE, MILK)
    for k in range(3):
        x = 49-k*2
        y = 80+k*13
        for j in range(4):
            a.line(INK, 1.6, (x+5*j, y), (x+5*j-2, y+8))
        a.line(RUST, 2, (x-4, y+6), (x+18, y+1))
    for k in range(9):
        x = 78+k*6
        y = 128+k*1.5
        a.line(WINE, 2, (x, y), (x-4, y+13))
    a.disc(138, 148, 17, RUST, GILT, 2)
    a.disc(138, 148, 10, WINE, HONEY)


def ledger(a):
    a.stars()
    a.halo(84, 65, 29)
    a.line(INK, 5, (84, 42), (84, 136))
    a.disc(84, 47, 6, POP, INK, 2)
    a.line(INK, 5, (23, 62), (84, 56), (145, 62))
    for x in (38, 130):
        a.line(GILT, 2, (x-24, 104), (x, 60), (x+24, 104))
        a.poly(INK, (x-24, 104), (x+24, 104), (x+12, 119), (x-12, 119))
        a.line(HONEY, 2, (x-24, 104), (x+24, 104))
    a.poly(INK, (18, 129), (84, 137), (149, 129), (149, 168), (84, 177), (18, 168))
    for side in (-1, 1):
        x = 84+side*58
        a.poly(MILK, (84+side*2, 135), (x, 123), (x, 160), (84+side*2, 171))
        for j in range(4):
            y = 141+j*7
            a.line(PINE, 1.5, (84+side*8, y), (x-side*8, y-9))
        a.line(RUST, 2.5, (84+side*7, 151), (x-side*9, 141))


def gear(a, x, y, r):
    a.disc(x, y, r, None, INK, r*.2)
    for j in range(16):
        t = j*pi/8
        a.line(INK, .25*r, polar(x, y, r, t), polar(x, y, r*1.17, t))
        if j % 2 == 0:
            a.line(INK, r*.15, (x, y), polar(x, y, r, t))
            a.line(HONEY, 1, (x, y), polar(x, y, r, t))
    a.disc(x, y, r*.92, None, GILT, 1.8)
    a.disc(x, y, r*.29, INK, HONEY, 2)
    a.poly(POP, *ring(x, y, r*.16, 6))


def drying(a):
    a.stars()
    a.halo(53, 91, 28)
    gear(a, 58, 114, 39)
    gear(a, 132, 138, 29)
    masonry(a, 163, INK, WINE)
    a.line(INK, 3, (2, 58), (78, 61), (167, 41))
    a.poly(MINT, (28, 60), (50, 61), (43, 91), (25, 85))
    a.poly(MILK, (84, 60), (98, 57), (104, 62), (112, 54), (125, 51),
           (143, 68), (134, 76), (124, 69), (131, 101), (93, 109),
           (88, 77), (84, 92), (72, 86))
    for x in (39, 88, 121):
        box(a, x, 65-x*.16-6, 4, 11, RUST)
    a.line(HONEY, 2, (95, 103), (128, 96))


def keys(a):
    a.stars()
    a.halo(84, 70, 37)
    a.poly(MILK, (27, 43), (131, 47), (138, 112), (35, 109))
    a.line(HONEY, 2, (27, 43), (84, 81), (131, 47))
    a.line(GILT, 2, (35, 109), (73, 76))
    a.line(GILT, 2, (94, 78), (138, 112))
    a.disc(84, 81, 15, RUST, WINE, 2)
    a.poly(GILT, *ring(84, 81, 8, 6))
    a.poly(WINE, *ring(84, 81, 5, 6))
    for y, side, c in ((128, 1, GILT), (157, -1, MINT)):
        x = 84-side*42
        a.line(INK, 9, (x, y), (x+side*89, y))
        a.line(c, 5, (x, y), (x+side*88, y))
        a.disc(x, y, 15, INK, c, 3)
        a.disc(x, y, 8, None, c, 2)
        for dx in (71, 83):
            a.line(c, 5, (x+side*dx, y), (x+side*dx, y+side*(11 if dx == 83 else 7)))


def morning_shift(a):
    a.stars()
    a.halo(84, 76, 33)
    a.ridge(111, WINE, POP)
    for i, x in enumerate(range(12, 161, 23)):
        houses(a, x, 112+(i % 2)*6, 12, INDIGO)
    hill(a, 113, PINE, MINT)
    for x in (32, 134):
        houses(a, x, 147, 25, INK)
        box(a, x-5, 128, 10, 18, RUST)
    a.poly(GILT, (80, 112), (93, 112), (88, 124), (107, 135), (69, 149), (119, H),
           (44, H), (52, 141), (91, 134), (76, 125))
    box(a, 0, 158, W, 34, INK)
    box(a, 0, 157, W, 2, HONEY)
    for x in (63, 104):
        a.poly(MILK, (x-17, 145), (x+17, 145), (x+9, 157), (x-9, 157))
        for dx in (-4, 5):
            a.line(MILK, 1.5, (x+dx, 141), (x+dx-3, 135), (x+dx, 129))


def relief(a):
    a.stars()
    a.disc(79, 78, 45, WINE, POP, 2)
    a.disc(79, 78, 38, INK, RUST, 3)
    for i in range(9):
        t = i*pi/8
        a.line(HONEY, 1, polar(79, 78, 42, -t), polar(79, 78, 52, -t))
    for x in (61, 95, 78):
        flame(a, x, 104, 16 if x == 78 else 11)
    masonry(a, 111, WINE, INK)
    boot(a, 94, 146, 1.1)
    boot(a, 57, 163, 1.28)
    a.line(GILT, 2, (27, 107), (145, 107))


def spoke(a, x, y, r):
    for i in range(8):
        a.line(INK, r*.12, (x, y), polar(x, y, r, i*pi/4))
        a.line(HONEY, r*.057, (x, y), polar(x, y, r, i*pi/4))
    a.disc(x, y, r, None, INK, r*.27)
    a.disc(x, y, r, None, GILT, r*.1)
    a.disc(x, y, r*.24, INK, POP, r*.09)
    a.disc(x, y, r*.09, GILT)


def runaway(a):
    a.stars()
    a.halo(56, 71, 22)
    a.ridge(139, PINE, MINT)
    a.poly(INK, (0, 156), (W, 115), (W, H), (0, H))
    a.line(GILT, 2, (0, 156), (W, 115))
    for x in (74, 102, 130):
        y = 42-(x-74)*.2
        arc(a, x, y, 8, 180, 360, 1.5, INK)
        a.poly(HONEY, (x-10, y), (x+10, y), (x+6, y+17), (x-6, y+17))
        a.line(INK, 2, (x-10, y), (x+10, y))
        a.line(GILT, 1.5, (x-7, y+3), (x-4, y+14))
        for j in range(2):
            a.line(MINT, 1.3, (x-4, y+20+j*6), (x-5, y+24+j*6))
    spoke(a, 89, 96, 35)
    for x, y, w in ((13, 120, 34), (30, 101, 12), (20, 110, 25), (21, 133, 20)):
        a.line(MILK, 1.8, (x, y), (x+w, y-8))
    for x in range(48, 150, 22):
        daisies(a, x, 168-(x-48)*.21, 3, POP if x % 3 else GILT)


def dish(a, x, y, s):
    a.poly(INK, (x-57*s, y), (x+57*s, y), (x+35*s, y+34*s), (x-35*s, y+34*s))
    a.line(GILT, 3*s, (x-56*s, y), (x+56*s, y))
    a.line(HONEY, 2*s, (x-37*s, y+32*s), (x+37*s, y+32*s))
    for i in range(7):
        u = x+(i-3)*12*s
        a.poly(MINT if i % 2 else SEA, *ring(u, y+14*s, 6*s, 4))
    box(a, x-26*s, y+34*s, 52*s, 5*s, INK)


def duck_lid(a):
    a.stars()
    a.halo(84, 70, 32)
    for x, dx in ((34, 6), (132, -8)):
        for j in range(2):
            y = 91-j*21
            a.line(MILK, 1.6, (x, y), (x+dx, y-9), (x, y-20))
    box(a, 0, 145, W, 53, WINE)
    box(a, 0, 157, W, 4, HONEY)
    dish(a, 84, 112, 1)
    a.poly(INK, (21, 108), (45, 91), (72, 83), (94, 83), (117, 91), (147, 108))
    a.line(POP, 2, (33, 103), (54, 93), (72, 89))
    a.disc(97, 59, 12, INK)
    a.poly(INK, (103, 59), (107, 77), (99, 87), (73, 88), (57, 76),
           (54, 64), (61, 67), (68, 63), (93, 66))
    a.disc(101, 56, 2, MILK)
    a.poly(POP, (108, 58), (120, 62), (108, 64))
    arc(a, 79, 68, 12, 15, 160, 2, GILT, .87)


def grazer(a, x, y, s):
    for dx in (-13, 13):
        a.line(INK, 4*s, (x+dx*s, y), (x+dx*s, y+21*s))
    for j in range(6):
        u, v = polar(x, y, s*10, j*pi/3)
        a.disc(u+(u-x)*.6, v, s*11, MILK)
    a.disc(x, y, 13*s, MILK)
    a.disc(x+22*s, y, s*10, INK)
    a.line(INK, 5*s, (x+9*s, y-10*s), (x+33*s, y-8*s))
    a.disc(x+25*s, y-s, 1.8*s, MILK)


def flock(a):
    a.stars()
    a.halo(97, 59, 24)
    a.ridge(120, SEA, MINT)
    hill(a, 126, PINE, MINT)
    for x, y, s in ((41, 100, .63), (91, 107, .83), (132, 115, .66)):
        grazer(a, x, y, s)
    a.poly(PINE, (0, 120), (41, 107), (86, 120), (130, 121), (W, 113), (W, H), (0, H))
    grazer(a, 62, 147, 1.1)
    for x in range(14, 154, 9):
        y = 179-24*sin((x-78)/49)**2
        a.line(MINT, 1, (x, y), (x+4, y-11))
        a.line(GILT, 1, (x, y), (x-3, y-5))


def supper_flag(a):
    a.stars()
    a.halo(112, 73, 21)
    hill(a, 127, PINE, HONEY)
    for x in (21, 39, 138, 151):
        a.fir(x, 129, 40+x % 29, INK)
    a.line(INK, 5, (63, 34), (76, 136))
    a.poly(RUST, (63, 36), (129, 48), (99, 58), (114, 76), (67, 68))
    a.line(GILT, 2, (63, 36), (129, 48), (99, 58), (114, 76), (67, 68))
    a.flare(84, 54, MILK, 10)
    a.disc(63, 34, 4, GILT)
    for x in (59, 96, 108):
        a.line(MILK, 2, (x, 108), (x-4, 101), (x+1, 94), (x-3, 88))
    box(a, 0, 145, W, H-145, WINE)
    box(a, 0, 144, W, 2, GILT)
    dish(a, 84, 117, 1.06)


def shutters(a):
    a.stars()
    a.halo(81, 78, 40)
    a.ridge(151, SEA, MINT)
    hill(a, 155, INK, MINT)
    for x in (50, 114):
        box(a, x, 127, 8, 42, INK)
    box(a, 36, 79, 96, 62, INDIGO)
    for y in (84, 104, 124):
        box(a, 39, y, 90, 16, HONEY)
        box(a, 46, y+3, 76, 9, GILT)
    a.poly(INK, (23, 82), (84, 41), (145, 82))
    a.line(MILK, 2.2, (23, 82), (84, 41), (145, 82))
    chime(a, 84, 71, .54, GILT)
    for side in (-1, 1):
        x = 84+side*43
        a.poly(RUST, (x, 88), (x+side*21, 82), (x+side*21, 134), (x, 129))
        for y in (94, 122):
            a.line(WINE, 3, (x, y), (x+side*17, y))
    box(a, 67, 126, 34, 6, INK)
    for x, y in ((30, 70), (130, 58), (111, 150)):
        for dx in (-3, 3):
            a.disc(x+dx, y-4, 4, MILK, INK)
        a.disc(x, y, 5, GILT, INK)
        a.line(INK, 2, (x, y-5), (x, y+5))
    for x in (28, 72, 94, 137):
        daisies(a, x, 164, 4, POP)


def button_sea(a):
    a.stars()
    a.halo(99, 67, 25)
    a.waves(114)
    a.disc(59, 88, 25, MILK)
    a.poly(MILK, (43, 98), (53, 61), (58, 36), (73, 39), (69, 65),
           (91, 98), (76, 112), (44, 113), (21, 87))
    a.disc(68, 41, 14, MILK)
    a.poly(POP, (78, 40), (101, 50), (78, 49))
    a.disc(73, 39, 2.6, INK)
    arc(a, 47, 80, 17, 30, 150, 2, HONEY)
    # Two at a time. A cord through the fore and aft holes.
    for x, band in ((80, POP), (116, MINT)):
        a.line(WINE, 2, (x, 133), (x-20, 139), (x-29, 131))
        a.disc(x, 126, 12, INK)
        a.disc(x+1, 111, 11, INK)
        a.disc(x-5, 102, 7, INK, GILT)
        a.disc(x-5, 102, 4, RUST)
        a.poly(INK, (x+8, 108), (x+18, 116), (x+5, 120))
        a.disc(x+6, 111, 1.5, MILK)
        a.line(band, 3, (x-7, 120), (x+9, 120))
    a.poly(INK, (47, 144), (60, 133), (130, 133), (145, 144), (145, 151),
           (131, 159), (56, 159), (46, 151))
    a.poly(GILT, (48, 143), (60, 134), (130, 134), (143, 143), (129, 151), (58, 151))
    for x in (65, 85, 105, 125):
        a.disc(x, 142, 4, WINE)
    a.line(MILK, 2, (3, 130), (65, 142))
    a.line(MILK, 2, (125, 142), (176, 126))


def cart(a, x, y, s, c):
    a.poly(INK, (x-27*s, y-37*s), (x+20*s, y-37*s),
           (x+15*s, y-13*s), (x-22*s, y-13*s))
    for i in range(3):
        a.line(c, 4*s, (x-(25-i*2)*s, y-(33-i*8)*s), (x+(18-i*2)*s, y-(33-i*8)*s))
    a.line(INK, 3*s, (x, y-14*s), (x+47*s, y-28*s))
    spoke(a, x, y-12*s, 12*s)


def three(a):
    a.stars()
    a.halo(60, 50, 18)
    a.ridge(100, PINE, MINT)
    hill(a, 96, INK, HONEY)
    a.poly(HONEY, (90, 95), (141, 99), (53, 133), (165, 155), (146, 181),
           (38, 147), (26, 121), (131, 98))
    cart(a, 113, 99, .57, GILT)
    cart(a, 56, 126, .82, POP)
    cart(a, 98, 163, 1.24, GILT)


def reins(a):
    a.stars()
    a.halo(56, 62, 21)
    a.ridge(146, PINE, SEA)
    for x in range(7, W, 16):
        a.fir(x, 141, 35+x % 33, INK)
    a.poly(WINE, (0, 156), (66, 135), (100, 135), (W, 151), (W, H), (0, H))
    box(a, 120, 42, 9, 138, INK)
    box(a, 91, 40, 48, 6, INK)
    lamp(a, 102, 86, 1.14)
    for i in (0, 22):
        a.line(GILT, 3, (8, 121-i), (61, 149-i*.5), (104, 147-i*.4), (172, 118-i))
    for y in (152, 168):
        box(a, 0, y, W, 15, INK)
        box(a, 0, y, W, 2, HONEY)
        for x in (32, 135):
            a.disc(x, y+6, 2, POP)


def gates(a):
    a.stars()
    a.halo(84, 79, 26)
    a.ridge(122, PINE, MINT)
    hill(a, 118, INK, MINT)
    a.poly(HONEY, (78, 112), (89, 112), (100, 125), (123, 137), (58, 163),
           (96, H), (21, H), (32, 154), (99, 136))
    for side in (-1, 1):
        x = 84+side*48
        box(a, x-7, 79, 14, 87, WINE)
        a.line(GILT, 2, (x, 80), (x, 163))
        a.disc(x, 78, 8, GILT, INK, 3)
        for j in range(3):
            a.line(HONEY, 4, (x, 100+j*24), (x+side*37, 78+j*27))
        a.line(INK, 5, (x+side*19, 81), (x+side*19, 148))
    a.line(INK, 6, (83, 137), (83, 23))
    a.poly(INK, (50, 32), (98, 32), (98, 48), (50, 48), (40, 40))
    a.poly(INK, (73, 51), (117, 51), (127, 59), (117, 67), (73, 67))
    a.line(MILK, 2, (50, 40), (88, 40))
    a.line(GILT, 2, (80, 59), (115, 59))


def cups(a):
    a.stars()
    a.halo(84, 71, 30)
    a.ridge(131, WINE, RUST)
    houses(a, 35, 120, 16, PINE)
    houses(a, 134, 120, 16, PINE)
    box(a, 0, 121, W, 74, INK)
    box(a, 0, 120, W, 2, GILT)
    for x, side, c in ((58, -1, MINT), (111, 1, HONEY)):
        arc(a, x+side*18, 135, 10, 0, 360, 4, c)
        a.poly(c, (x-20, 118), (x+20, 118), (x+14, 148), (x-14, 148))
        arc(a, x, 119, 19, 0, 360, 3, c, .2)
        a.line(MILK, 2, (x-23, 152), (x+23, 152))
        a.line(MILK, 2, (x-11, 125), (x-8, 142))
        a.line(HONEY, 2, (x, 108), (x+5*side, 97), (x, 83), (x-6*side, 80),
               (84, 92))
    a.poly(POP, (84, 92), (72, 80), (73, 74), (78, 72), (84, 78),
           (90, 72), (95, 74), (96, 80))


def thorn_lamp(a):
    # Out of the wood the light at the camp is still visible. An unread
    # order, three tally marks and a kettle, with no promise of what lies past.
    a.halo(84, 50, 27)
    a.disc(84, 50, 21, HONEY)
    a.disc(84, 50, 18, MILK)
    for x in (17, 35, 52, 118, 133, 152):
        tall = (x*11) % 20
        a.poly(PINE, (x-8, 129), (x, 55-tall), (x+12, 127))
        a.line(INDIGO, 2, (x-1, 127), (x, 68-tall))
    a.poly(SEA, (0, 105), (73, 92), (107, 89), (168, 98), (168, 192), (0, 192))
    a.poly(GILT, (86, 94), (78, 113), (103, 134), (32, 187),
           (0, 187), (85, 132), (71, 114))
    for d in (-1, 1):
        x = 84+d*64
        a.poly(INK, (x-12, 143), (x-8, 36), (x-20, -1),
               (x+21, -1), (x+12, 48), (x+9, 130))
        a.line(INK, 6, (x, 85), (84+d*41, 45), (84+d*29, 43), (84+d*10, 4))
        a.line(INK, 4, (84+d*49, 60), (84+d*31, 60), (84+d*13, 83))
        for i in range(3):
            a.poly(INK, (84+d*(31-5*i), 60+6*i), (84+d*(24-5*i), 54+7*i),
                   (84+d*(27-5*i), 66+6*i))
        a.line(GILT, 1.4, (x, 100), (x-d*4, 80), (x-d*3, 61))
        a.flare(x-d*27, 22, MILK, 4)
    a.line(INK, 7, (39, 90), (42, 164))
    a.line(INK, 5, (30, 97), (79, 96), (75, 102))
    for y in (113, 119, 125):
        a.line(HONEY, 2, (37, y), (45, y-4))
    a.halo(75, 138, 29)
    lamp(a, 75, 139, 1.09)
    a.poly(INK, (0, 154), (58, 165), (133, 145), (168, 137), (168, 192), (0, 192))
    a.line(GILT, 2, (0, 157), (58, 168), (133, 148), (168, 140))
    kettle(a, 123, 137, .92)
    a.line(MILK, 1.6, (115, 118), (123, 110), (117, 104), (121, 98))
    for x, y in ((62, 80), (89, 86), (106, 78), (98, 105)):
        a.flare(x, y, GILT, 3)


def doorstep(a):
    """Orrin's key, with the blue roof behind it."""
    a.stars()
    a.halo(98, 54, 25)
    a.ridge(96, SEA, MINT)
    for x, h in ((13, 64), (27, 44), (133, 53), (155, 81)):
        a.fir(x, 117, h, PINE)
    box(a, 104, 44, 16, 38, RUST)
    box(a, 101, 43, 22, 6, INK)
    for x, y, r in ((109, 36, 3), (106, 28, 5), (113, 20, 4)):
        a.disc(x, y, r, MINT)
    a.poly(INK, (29, 117), (29, 81), (75, 46), (130, 85), (130, 117))
    a.poly(WINE, (82, 116), (82, 67), (127, 91), (127, 116))
    a.poly(SEA, (15, 88), (69, 42), (88, 44), (145, 92), (125, 92), (70, 56), (35, 89))
    for x, y in ((75, 47), (80, 52), (86, 57), (92, 62)):
        a.line(PINE, 1, (x, y), (x+10, y))
    a.line(MINT, 2, (19, 86), (69, 42), (88, 44), (142, 90))
    a.line(GILT, 2, (30, 88), (70, 54), (126, 92))
    a.disc(70, 92, 12, GILT, HONEY, 2)
    box(a, 58, 92, 24, 27, HONEY)
    box(a, 60, 92, 20, 24, GILT)
    a.line(MILK, 3, (62, 93), (62, 116), (80, 116))
    a.disc(76, 103, 2, INK)
    for x in (42, 102):
        box(a, x, 96, 12, 13, GILT)
        a.line(INK, 2, (x+6, 96), (x+6, 109))
        a.line(INK, 2, (x, 102), (x+12, 102))
    a.poly(PINE, (0, 109), (62, 116), (81, 116), (168, 104), (168, 192), (0, 192))
    a.poly(HONEY, (62, 116), (81, 116), (139, 170), (23, 166))
    a.poly(INK, (0, 113), (84, 149), (168, 121), (168, 192), (0, 192))
    # The bow of the key is a window onto the path.
    a.line(INK, 15, (63, 152), (137, 137))
    a.line(GILT, 9, (63, 152), (137, 137))
    a.line(MILK, 2, (64, 149), (136, 134))
    for x, y, h in ((112, 142, 11), (122, 140, 7), (131, 138, 14)):
        a.line(HONEY, 6, (x, y), (x+3, y+h))
    for r, w, c in ((19, 12, INK), (19, 7, GILT), (21, 2, MILK)):
        arc(a, 44, 155, r, 0, 360, w, c)
    a.flare(117, 136, MILK, 7)


def listening(a):
    """A bell so still that a starbloom brushes the clapper."""
    a.halo(92, 84, 51)
    a.ridge(126, SEA, MINT)
    a.waves(130, PINE)
    # Both ears tilt toward a sound beyond the right edge of the frame.
    a.poly(INK, (60, 89), (35, 48), (37, 29), (53, 36), (74, 74))
    a.poly(HONEY, (61, 81), (39, 47), (40, 35), (50, 40), (71, 76))
    a.poly(INK, (65, 80), (64, 48), (79, 18), (89, 10), (94, 30), (82, 76))
    a.poly(GILT, (68, 75), (68, 48), (80, 22), (87, 17), (90, 29), (79, 80))
    a.poly(POP, (72, 69), (74, 45), (86, 23), (84, 43))
    a.poly(INK, (30, 171), (40, 122), (60, 101), (96, 110), (116, 161), (92, 178))
    a.poly(HONEY, (36, 169), (46, 123), (63, 107), (91, 111), (99, 161))
    a.poly(MILK, (73, 121), (98, 115), (112, 159), (92, 171))
    a.poly(INK, (50, 95), (58, 71), (82, 61), (105, 73), (116, 87),
           (129, 96), (119, 109), (96, 119), (67, 115))
    a.poly(GILT, (54, 94), (62, 74), (82, 65), (103, 76), (117, 94), (75, 112))
    a.poly(MILK, (74, 109), (110, 91), (122, 97), (114, 106), (96, 115))
    a.disc(97, 85, 6.5, INK)
    a.disc(99, 83, 2.3, MILK)
    a.disc(122, 97, 3, WINE)
    for y in (94, 101, 109):
        a.line(INK, 1, (110, 100), (143, y))
    a.line(RUST, 7, (54, 109), (76, 119), (98, 122))
    a.line(INK, 3, (93, 122), (96, 134))
    a.disc(96, 135, 10, GILT, INK, 2)
    a.line(INK, 2, (89, 137), (103, 137))
    a.disc(96, 139, 2, INK)
    a.poly(PINE, (0, 145), (53, 162), (117, 147), (163, 153), (168, 192), (0, 192))
    for x, y in ((27, 132), (44, 156), (115, 145), (141, 122), (138, 164)):
        a.line(MINT, 2, (x-5, 188), (x, y))
        for u, v in ring(x, y, 6, 5):
            a.disc(u, v, 4.8, SEA, MINT)
        a.disc(x, y, 2.9, MILK)


def on_duty(a):
    """Sasha at a gap in the rails. A second pair of footprints goes the other way."""
    a.halo(82, 67, 37)
    for x in range(5, 170, 14):
        a.fir(x, 112, 42 + 19*sin(.1*x), SEA)
    box(a, 0, 104, W, 88, MINT)
    # A russet collar, two thumbprints and the dark mask.
    a.poly(INK, (35, 134), (45, 91), (61, 62), (104, 60), (124, 92), (135, 136))
    a.poly(HONEY, (38, 131), (52, 91), (108, 86), (129, 130))
    a.poly(MILK, (48, 88), (65, 113), (74, 109), (89, 134), (108, 98), (106, 77))
    a.line(RUST, 10, (50, 91), (80, 106), (117, 88))
    a.disc(81, 110, 7, GILT, WINE, 2)
    a.poly(INK, (37, 68), (48, 42), (84, 31), (116, 44), (130, 73),
           (115, 89), (86, 103), (58, 96))
    a.poly(HONEY, (44, 63), (55, 42), (84, 35), (120, 53), (115, 80),
           (98, 91), (67, 92), (51, 80))
    a.poly(MILK, (76, 37), (84, 39), (89, 37), (86, 52), (95, 70), (85, 83), (72, 70), (81, 55))
    for s in (-1, 1):
        x = 83 + s*19
        a.poly(INK, (83+28*s, 41), (83+46*s, 47), (83+57*s, 78), (83+43*s, 94), (83+30*s, 73))
        a.line(WINE, 4, (83+40*s, 54), (83+51*s, 77), (83+44*s, 84))
        a.disc(x, 65, 13, WINE)
        a.disc(x, 65, 7, INK)
        a.disc(x-2, 63, 2, MILK)
        a.line(MILK, 4, (x-s*6, 53), (x, 50), (x+4*s, 52))
        a.disc(83+s*10, 81, 14, INK)
    a.disc(83, 94, 9, POP, INK, 2)
    a.line(RUST, 1, (83, 94), (83, 98))
    a.poly(WINE, (66, 80), (78, 68), (90, 68), (101, 80), (96, 87), (84, 91), (71, 87))
    a.poly(INK, (72, 74), (83, 71), (94, 74), (84, 84))
    a.line(MILK, 1.5, (78, 74), (83, 73), (87, 74))
    box(a, 0, 118, W, 17, INK)
    box(a, 0, 120, W, 5, RUST)
    for x in (22, 146):
        a.poly(INK, (x-8, 150), (x-9, 89), (x, 75), (x+9, 89), (x+8, 150))
        a.line(HONEY, 3, (x-6, 142), (x-7, 92), (x, 81))
        a.disc(x+2, 122, 2, GILT)
    for x in (50, 113):
        a.disc(x, 122, 12, GILT, INK, 2)
        for i in (-6, 0, 6):
            a.disc(x+i, 128, 4, MILK)
    a.poly(PINE, (0, 158), (168, 135), (168, H), (0, H))
    for i in range(4):
        x, y = 33 + 29*i, 167 - i*4 + (i%2)*4
        a.disc(x, y, 4, GILT)
        for u in (-1, 0, 1):
            a.disc(x+6-2*abs(u), y+u*5, 1.8, GILT)
        a.line(MINT, 4, (x+10, y+7), (x+15, y+7))
        a.disc(x+20, y+7, 1.5, MINT)


def after_dark(a):
    """A wagon wheel lit from underneath, and a lamp beetle on the axle."""
    a.stars()
    a.ridge(88, PINE, SEA)
    a.halo(87, 105, 41)
    # The spokes and iron rim pass behind Penny.
    for x, y in ring(84, 91, 66, 12):
        a.line(INK, 8, (84, 91), (x, y))
        a.line(RUST, 4, (84, 91), (x, y))
    for r, w, c in ((63, 15, INK), (63, 9, POP), (66, 1.5, GILT), (61, 2, RUST)):
        arc(a, 84, 91, r, 0, 360, w, c)
    for x, y in ring(84, 91, 63, 12):
        a.disc(x, y, 2, INK)
    a.disc(84, 91, 17, HONEY, INK, 4)
    a.disc(84, 91, 8, GILT, INK, 2)
    a.poly(INK, (0, 128), (76, 149), (168, 130), (W, H), (0, H))
    for s in (-1, 1):
        for i in range(3):
            x, y = 82 + s*17, 111 + i*12
            a.line(INK, 5, (x, y), (x+s*12, y-5), (x+s*23, y+i*5))
            a.line(MINT, 1.5, (x, y), (x+s*12, y-5), (x+s*23, y+i*5))
        a.line(MINT, 2, (82, 105), (82+s*11, 86), (82+s*26, 82))
        a.disc(82+s*26, 82, 3.5, MILK)
    a.disc(82, 103, 14, INK)
    a.disc(82, 129, 24, SEA, INK, 4)
    a.line(INK, 3, (82, 107), (82, 149))
    for x in (73, 91):
        a.disc(x, 118, 3, MINT)
        a.disc(x, 132, 4, MINT)
    for x, y, w in ((83, 153, 17), (82, 160, 33), (72, 166, 14), (94, 171, 8)):
        a.line(GILT, 2, (x-w, y), (x+w, y))
    for side in (-1, 1):
        a.flare(82+side*30, 123, MILK, 4)


def folded_river(a):
    """A river runs out of an open exercise book."""
    a.stars()
    a.halo(78, 56, 23)
    a.ridge(91, SEA, MINT)
    for s in (-1, 1):
        for i in range(3):
            a.fir(84+s*(51+12*i), 112, 42+i*16, PINE)
    a.waves(102, PINE)
    for s in (-1, 1):
        a.poly(INK, (84, 111), (84+s*65, 98), (84+s*76, 161), (84, 175))
        a.poly(POP, (84, 112), (84+s*62, 102), (84+s*72, 158), (84, 171))
        a.poly(GILT, (84, 112), (84+s*55, 97), (84+s*68, 150), (84, 165))
        a.poly(MILK, (84, 111), (84+s*17, 98), (84+s*51, 93),
               (84+s*62, 146), (84+s*23, 151), (84, 161))
        for i in range(6):
            x, y = 84+s*(46+i*1.5), 104+i*7
            a.line(HONEY, 1.5, (x, y), (x-s*(22 if i != 3 else 11), y+4))
    a.poly(SEA, (79, 81), (91, 81), (105, 91), (77, 105), (99, 112),
           (116, 129), (91, 145), (145, 183), (71, 185), (53, 149), (77, 126),
           (63, 112), (60, 104), (89, 91))
    a.line(MINT, 2, (81, 83), (89, 91), (62, 105), (78, 127), (55, 150), (68, 173))
    for x, y, w in ((86, 100, 11), (94, 118, 7), (87, 142, 22), (77, 150, 12), (93, 162, 9), (102, 167, 16)):
        a.line(GILT, 1.5, (x-w, y), (x+w, y))
    paper_boat(a, 86, 91, POP)
    a.poly(INK, (43, 122), (80, 93), (112, 120))
    a.poly(GILT, (51, 119), (79, 99), (104, 119))
    a.poly(HONEY, (79, 99), (78, 119), (104, 119))
    a.poly(INK, (36, 109), (84, 120), (124, 108), (102, 139), (54, 139))
    a.poly(POP, (44, 115), (82, 124), (116, 114), (100, 136), (58, 136))
    a.poly(RUST, (83, 124), (116, 114), (100, 136), (73, 136))
    a.flare(72, 146, MILK, 5)


MY_ROAD = [
    (doorstep, INDIGO, POP), (listening, PINE, MINT), (on_duty, SEA, GILT),
    (after_dark, INK, PINE), (folded_river, INDIGO, RUST),
]


AFTERWORD = [
    (wick, INDIGO, SEA), (duty, WINE, HONEY), (hart, WINE, POP),
    (quiet, INDIGO, SEA), (feather, SEA, PINE), (voices, WINE, GILT),
    (patch, INDIGO, PINE), (wedding, INDIGO, RUST), (wool, INDIGO, SEA),
    (river, INDIGO, SEA), (suns, INDIGO, PINE), (seven, WINE, INDIGO),
    (window, WINE, PINE), (barley, WINE, GILT), (penny, PINE, SEA),
    (heel, WINE, POP), (fair, SEA, MILK), (bow, INDIGO, POP),
    (last_ferry, INDIGO, SEA), (minute, WINE, SEA), (oars, WINE, GILT),
    (feet, WINE, GILT), (cuff, INDIGO, SEA), (pears, PINE, POP),
    (loaf, INDIGO, SEA), (round_strip, INDIGO, PINE), (ledger, INDIGO, RUST),
    (drying, WINE, POP), (keys, INDIGO, WINE), (morning_shift, INDIGO, POP),
    (relief, INDIGO, RUST),
    (runaway, INDIGO, SEA), (duck_lid, WINE, RUST),
    (flock, INDIGO, MINT), (supper_flag, WINE, POP), (shutters, PINE, SEA),
    (button_sea, INDIGO, SEA), (three, WINE, HONEY), (reins, INDIGO, PINE),
    (gates, WINE, POP), (cups, INDIGO, HONEY),
]
