"""Story prints and three drawings to find on the road. RGB, native size."""
from math import cos, pi, sin
from pathlib import Path
from random import Random

from PIL import Image, ImageColor, ImageDraw

W, H, S = 168, 192, 3
INK, INDIGO = "#131d34", "#292844"
GILT, MILK, HONEY = "#ffcb63", "#fff3b8", "#d68844"
PINE, SEA, MINT = "#164253", "#238a8a", "#87e7bd"
POP, RUST, WINE = "#fa8152", "#bc443c", "#6d3049"


def polar(x, y, r, a):
    return x + r * cos(a), y + r * sin(a)


def ring(x, y, r, n, a=-pi / 2):
    return [polar(x, y, r, a + 2 * pi * i / n) for i in range(n)]


class Print:
    def __init__(self, seed, top, bottom):
        self.image = Image.new("RGB", (W*S, H*S))
        self.draw = ImageDraw.Draw(self.image)
        self.rng = Random(seed + 1294)
        for y in range(H*S):
            t = min(1, y / (131*S))
            color = tuple(round(a + t * (b-a)) for a, b in
                          zip(ImageColor.getrgb(top), ImageColor.getrgb(bottom)))
            self.draw.line((0, y, W*S, y), color)

    def poly(self, color, *points):
        self.draw.polygon([(round(x*S), round(y*S)) for x, y in points], color)

    def line(self, color, w, *points):
        self.draw.line([(round(x*S), round(y*S)) for x, y in points], color,
                       width=round(w*S), joint="curve")

    def disc(self, x, y, r, color, rim=None, w=1):
        self.draw.ellipse(tuple(round(i*S) for i in (x-r, y-r, x+r, y+r)), color,
                          outline=rim, width=round(w*S))

    def flare(self, x, y, color, r):
        self.poly(color, (x, y-r*1.4), (x+r*.23, y-r*.28), (x+r, y),
                  (x+r*.23, y+r*.28), (x, y+r*1.4), (x-r*.23, y+r*.28),
                  (x-r, y), (x-r*.23, y-r*.28))

    def stars(self):
        for _ in range(48):
            self.disc(self.rng.randint(5, 163), self.rng.randint(3, 85),
                      self.rng.choice([.4, .6, .9]), MILK)

    def halo(self, x, y, r):
        for i in range(48):
            a = i * pi/24
            self.line(GILT, .7 if i % 2 else 1.4, polar(x, y, r+4, a),
                      polar(x, y, r+(11 if i % 2 else 24), a))
        self.disc(x, y, r, GILT, MILK)
        self.disc(x, y, r-4, MILK)

    def ridge(self, y, color, edge):
        x = -40
        while x < W+40:
            h = self.rng.randint(13, 44)
            self.poly(color, (x-46, y+23), (x, y-h), (x+48, y+23))
            self.poly(edge, (x-46, y+23), (x, y-h), (x-7, y-h+16),
                      (x-5, y-h+16), (x-23, y+23))
            x += self.rng.randint(25, 52)
        self.poly(color, (0, y+12), (W, y+12), (W, H), (0, H))

    def fir(self, x, y, h, c):
        self.line(c, h*.055, (x, y), (x, y-h))
        for i in range(3):
            w = h*(.12+i*.03)
            yy = y-h*(1-.21*i)
            self.poly(c, (x, yy), (x+w, yy+h*.43), (x, yy+h*.38),
                      (x-w, yy+h*.43))

    def waves(self, y, c=SEA):
        self.poly(c, (0, y), (W, y), (W, H), (0, H))
        for _ in range(72):
            x = self.rng.randrange(W)
            b = self.rng.uniform(y+1, H)
            self.line(self.rng.choice([MINT, PINE, GILT, PINE]), .8,
                      (x, b), (x+self.rng.randrange(5, 23), b))

    def finish(self):
        # An arched cutout and paired diamonds at the foot of each print.
        for s, r in ((-1, 75), (1, 75)):
            curve = [polar(84, 78, r, -pi/2 + s*i*pi/60) for i in range(31)]
            self.poly(INK, *curve, (84+s*84, 78), (84+s*84, 0), (84, 0))
            self.line(GILT, 1.3, *curve, (84+s*75, 174), (84+s*67, 182), (84, 182))
            x = 84+s*78
            self.line(INK, 10, (x+s*2, 78), (x+s*2, 189))
            self.line(INK, 10, (84, 188), (84+s*84, 188))
            self.flare(84+s*63, 19, GILT, 6)
            self.disc(84+s*73, 9, 1.3, MILK)
            self.poly(GILT, *ring(84+s*56, 182, 3, 4))
        self.poly(GILT, *ring(84, 182, 7, 4))
        self.poly(INK, *ring(84, 182, 4.5, 4))
        self.disc(84, 182, 1.3, MILK)
        out = self.image.resize((W,H), Image.Resampling.LANCZOS)
        pixels = []
        for rgb in (out.get_flattened_data() if hasattr(out, "get_flattened_data")
                    else out.getdata()):
            v = self.rng.randint(-5,5)
            pixels.append(tuple(max(0,min(255,i+v)) for i in rgb))
        out.putdata(pixels)
        return out

def morning(a):
    a.halo(84, 82, 43)
    a.ridge(144, WINE, RUST)
    for x in (12,29,124,145,160):
        y = a.rng.randrange(127, 156)
        a.poly(INDIGO, (x-15, y), (x, y-16), (x+17, y), (x+13, y),
               (x+13, H), (x-13, H), (x-13, y))
        a.line(GILT, 4, (x-4,y+2), (x-4,y+11))
    # Empty bell, seen against the very first sunrise.
    a.line(INK, 5, (84,3), (84,48))
    a.disc(84, 48, 7, None, INK, 4)
    a.poly(INK, (48,109),(48,104),(56,98),(63,69),(70,58),(84,53),
           (98,58),(105,69),(112,98),(120,104),(120,109))
    a.poly(HONEY, (57,101),(64,88),(68,67),(78,58),(74,70),(67,97))
    a.poly(RUST, (93,61),(102,72),(109,99),(101,97))
    a.line(GILT, 2, (49,106),(84,103),(119,106))
    a.line(GILT, 2, (61,88),(73,86),(95,86),(107,88))
    a.line(POP, 1, (62,84),(78,82),(101,83))
    a.flare(84,72,GILT,7)
    for i in range(3):
        y = 116+i*6
        a.line(MILK, 1, (59+i*4,y),(84,y+3),(109-i*4,y))
    for x in (38,45,63,115,144):
        a.fir(x, 179, a.rng.randrange(26,58), INK)
    a.poly(INK, (0,155),(43,164),(92,170),(W,149),(W,H),(0,H))


def tune(a):
    a.stars()
    a.disc(116,47,21,MILK)
    a.disc(108,38,21,INDIGO)
    a.ridge(133, PINE, SEA)
    a.poly(MINT, (25,114),(85,65),(94,84),(102,101),(87,86),(82,93),(76,89))
    a.poly(INDIGO, (19,133),(63,96),(85,65),(76,98),(61,117),(78,108),(123,136))
    a.line(INK,6,(14,37),(29,54),(59,66),(92,70),(136,66),(158,52))
    a.line(HONEY,1,(16,36),(30,53),(60,64),(92,68),(136,64),(158,50))
    for x,y,h in [(41,60,48),(67,67,67),(94,69,45),(121,66,58)]:
        a.disc(x,y+7,4,None,GILT,2)
        a.line(INK,15,(x,y+11),(x,y+h))
        a.line(HONEY,11,(x,y+11),(x,y+h))
        a.line(MILK,3,(x-3,y+11),(x-3,y+h-2))
        a.line(RUST,3,(x+4,y+11),(x+4,y+h-1))
        a.line(PINE,2,(x-6,y+h-8),(x+5,y+h-8))
        a.disc(x,y+h+3,3,MILK)
    for i in range(3):
        a.line(GILT, 1, *((x,144+4*i+sin(x*.061+i*.27)*7) for x in range(W)))
    for x in (20,38,132,150):
        a.fir(x,186,a.rng.randrange(47,78),INK)
    a.flare(72,34,GILT,6)
    a.flare(102,145,MINT,5)


def road(a):
    a.halo(116,74,24)
    a.ridge(114, SEA, "#5abcb1")
    a.waves(130, PINE)
    for x in (14,34,56,73,129,149,155):
        a.fir(x,135,a.rng.randrange(39,79),INDIGO)
    a.poly(WINE, (0,90),(47,85),(88,86),(172,103),(171,117),
           (135,112),(124,115),(109,132),(96,166),(75,162),
           (68,132),(55,110),(42,105),(28,108),(0,136))
    a.line(GILT, 5, (0,89),(47,84),(88,85),(172,102))
    a.line(HONEY, 2, (0,95),(47,90),(88,91),(172,108))
    for x,y in [(55,83),(93,84),(133,92)]:
        a.line(INK,2,(x,y),(x,y-22))
        a.disc(x,y-22,6,HONEY,INDIGO,2)
        a.disc(x,y-22,3,MILK)
    a.poly(INK, (0,148),(40,161),(70,168),(W,161),(W,H),(0,H))
    # A missing name on mile V. Brambles are just reaching its foot.
    a.poly(POP, (21,172),(27,106),(42,98),(56,107),(62,174))
    a.poly(RUST, (42,98),(56,107),(62,174),(52,174),(48,108))
    a.line(GILT, 3, (26,107),(41,99),(54,106))
    a.line(INK, 3, (31,111),(37,124),(44,111))
    for i in range(4):
        a.line(WINE, 2, (30,133+3*i),(46,130+3*i))
    for x in range(12,150,8):
        h = a.rng.randrange(5,26)
        a.line(MINT,1.3,(x,183),(x-3,183-h))
        a.poly(SEA,(x-1,180),(x+6,174-h),(x+5,176))
        if x%3==0:
            a.disc(x-3,183-h,2,GILT)


def wheel(a):
    a.stars()
    a.ridge(88, INDIGO, WINE)
    for x in range(31,147,10):
        a.line(a.rng.choice([PINE,SEA]),9,(x,79),(x,147))
        a.line(MINT,1,(x+1,80),(x+2,128))
    a.waves(138,PINE)
    for i,(x,y) in enumerate(ring(84,88,58,14)):
        a.line(WINE,8,(84,88),(x,y))
        a.line(HONEY,2,(84,87),(x,y-1))
        a.poly(POP,*ring(x,y,9,4,i*pi/7))
    for r,c,w in [(53,INK,13),(55,GILT,2),(50,POP,3),(43,HONEY,1)]:
        a.disc(84,88,r,None,c,w)
    a.disc(84,88,15,INDIGO,GILT,3)
    a.flare(84,88,MILK,8)
    for x in range(22, 155, 11):
        a.disc(x,146,a.rng.uniform(5,9),SEA)
    a.waves(149,PINE)
    # One folded school letter.
    a.poly(MILK,(50,151),(78,151),(89,136),(95,153),(117,148),(99,166),(68,166))
    a.poly(HONEY,(50,151),(86,158),(117,148),(99,166),(68,166))
    a.poly(POP,(86,158),(117,148),(99,166),(68,166))

def school(a):
    a.stars()
    for i in range(16):
        pts = [polar(84,92,60,(k+8*i)*pi/64) for k in range(9)]
        a.poly([INDIGO,PINE,WINE,PINE][i%4],(84,92),*pts)
    for r,c,w in [(63,GILT,2),(58,HONEY,1),(47,INK,2),(45,MINT,1),(40,PINE,4),(36,GILT,1)]:
        a.disc(84,92,r,None,c,w)
    for i,(x,y) in enumerate(ring(84,92,51.5,8,pi/2)):
        a.disc(x,y,8,INK)
        a.disc(x,y,6.5,GILT if i==0 else MINT)
        a.disc(x,y,4.8,WINE if i==0 else PINE)
        a.flare(x,y,MILK,5)
    # Blue glass lark, outspread wings, a white throat.
    a.poly(MINT,(78,90),(66,62),(77,72),(75,62),(90,84),(116,62),
           (109,77),(113,75),(102,88),(107,87),(87,102),(73,110),(55,121),(60,109),(51,110))
    a.poly(MILK,(69,100),(83,95),(98,81),(105,84),(116,86),(105,89),(98,100),(87,104))
    a.poly(SEA,(74,99),(55,80),(57,91),(51,90),(60,100),(46,98),(64,105))
    a.disc(99,86,1.8,INK)
    a.line(GILT,2,(83,108),(69,121))
    a.poly(RUST,(48,121),(72,119),(73,133),(51,136))
    a.line(GILT,1,(48,121),(61,127),(72,119))
    for i in range(10):
        x=17+i*15
        a.line(PINE,2,(x,187),(x,174-i%3*7))
        a.disc(x,170-i%3*7,4,HONEY)
        a.flare(x,168-i%3*7,MILK,5)


def band(a):
    a.stars()
    for r in (31,35,51,60,65):
        a.disc(84,97,r,None,SEA if r%2 else HONEY,1)
    for i,(x,y) in enumerate(ring(84,97,56,24)):
        a.flare(x,y,GILT if i%2 else MINT,2+i%2*2)
    a.disc(84,98,25,INDIGO,GILT,2)
    a.halo(84,97,14)
    a.poly(WINE,(18,85),(55,72),(113,72),(150,85),(119,106),(49,106))
    a.poly(INK,(21,85),(56,76),(112,76),(147,85),(117,99),(51,99))
    a.poly(HONEY,(18,84),(62,94),(108,94),(150,84),(137,128),(110,139),(57,139),(31,128))
    a.poly(RUST,(150,84),(137,128),(110,139),(121,99))
    for x,y,w in [(35,102,7),(56,109,9),(84,111,11),(112,109,9),(133,102,7)]:
        a.poly(GILT,(x-w,y-10),(x,y-29),(x+w,y-10),(x+w,y+9),(x,y+17),(x-w,y+9))
        a.poly(INK,(x-w+2,y-9),(x,y-18),(x+w-2,y-9),(x+w-2,y+7),
               (x,y+13),(x-w+2,y+7))
        a.flare(x,y,HONEY,4)
    a.line(MILK,2,(31,124),(55,134),(113,134),(138,124))
    a.waves(158)
    for x in range(10,160,17):
        a.line(GILT,1,(x,154),(x+7,154))

def rime(a):
    ice, snow, dusk = "#b2ede9", "#fff2cd", "#385072"
    a.stars()
    a.halo(65,82,37)
    a.disc(65,82,33,POP)
    a.ridge(165,dusk,ice)
    for x,y,w in ((25,82,13),(145,53,18),(24,121,21)):
        a.poly(INDIGO,(x-w,y),(x+w,y),(x+10,y+19),(x+5,y+12),(x-4,y+32))
        a.poly(snow,(x-w,y),(x+w,y),(x,y-6))
        a.fir(x-2,y-3,21,INDIGO)
    # The far sail, tail and ventral plates, then near sail.
    a.poly(dusk,(87,86),(76,61),(50,47),(29,55),(46,56),(57,66),
           (62,82),(70,77),(81,95))
    a.poly(PINE,(121,84),(95,94),(83,88),(61,98),(52,114),(40,135),
           (23,133),(40,141),(45,149),(52,133),(63,119),(92,111),(119,95))
    a.poly(snow,(23,133),(46,127),(52,111),(68,98),(87,88),(102,85),
           (125,75),(131,85),(115,94),(94,101),(67,109),(54,121),(44,134))
    a.poly(SEA,(58,103),(56,76),(43,43),(54,35),(87,61),(95,95))
    a.poly(dusk,(57,97),(22,89),(36,79),(29,69),(41,65),(37,54),(53,58),
           (65,80),(88,94))
    a.poly(ice,(37,54),(43,43),(54,35),(87,61),(96,94),(81,71),(52,48))
    a.line(snow,3,(24,87),(53,43),(85,63),(92,93))
    a.line(ice,1.3,(48,50),(60,92))
    a.line(ice,1.3,(50,50),(75,90))
    a.line(dusk, 3.2, (94,79),(92,69),(113,74),(114,70),(129,72),(133,79),(146,81))
    a.poly(snow,(105,85),(92,69),(113,74),(114,70),(129,72),(133,79),
           (146,81),(142,89),(122,93),(110,94))
    a.line(dusk,1.6,(130,87),(143,87))
    a.poly(SEA,(129,78),(121,80),(113,76),(124,83))
    a.disc(125,81,2,INK)
    a.disc(141,83,1,INDIGO)
    a.line(HONEY,3,(117,75),(108,63),(108,54))
    a.line(GILT,2,(111,76),(99,67))
    a.line(POP,3,(77,91),(81,109))
    a.poly(WINE,(67,94),(92,87),(94,103),(69,110))
    a.poly(MILK,(70,95),(90,90),(92,101),(72,106))
    a.line(RUST,1,(70,95),(82,100),(90,90))
    a.line(INK,3,(114,89),(118,99))
    a.disc(119,101,4,GILT)
    for x in (28,56,122,142):
        a.fir(x,191, a.rng.randrange(16,44), INK)


def grove(a):
    a.stars()
    a.disc(87,69,40,SEA)
    a.disc(87,61,37,PINE)
    for x,y in ((0,110),(38,75),(64,33),(108,43),(148,70),(167,93)):
        a.disc(x,y,30,PINE)
        for _ in range(45):
            xx,yy=x+a.rng.randint(-38,38),y+a.rng.randint(-31,12)
            a.poly(a.rng.choice([INK,SEA,PINE]),(xx,yy),(xx+7,yy-6),
                   (xx+8,yy),(xx+3,yy+2))
    a.poly(INK,(65,47),(72,74),(89,83),(108,63),(145,44),(112,78),(102,102),
           (108,125),(153,154),(W,171),(116,151),(129,182),(88,151),
           (42,173),(58,148),(8,176),(16,152),(68,123),(74,96),
           (34,86),(21,60),(44,78),(62,81))
    for x,y in [(36,104),(132,97),(69,118),(110,137)]:
        a.line(INK,12,(x,y+10),(85,y))
        a.poly(WINE,(x-13,y-10),(x+12,y-10),(x+12,y+13),(x-13,y+13))
        a.poly(RUST,(x-17,y-9),(x-6,y-21),(x,y-30),(x+8,y-20),(x+17,y-9))
        a.line(POP,1,(x-17,y-9),(x-4,y-24),(x,y-30))
        a.disc(x,y+1,7,GILT,INDIGO,2)
        a.line(MILK,1,(x-4,y+1),(x+4,y+1))
        a.line(MILK,1,(x,y-3),(x,y+5))
    for i in range(4):
        x = 18+32*i
        a.line(MINT,1.6,(x,184),(x+11,165),(81,152),(85,130))
    a.flare(87, 65, GILT, 15)
    a.flare(87, 65, MILK, 9)
    for i in range(78):
        a.disc(a.rng.randrange(W),a.rng.randrange(22,181),.96,
               a.rng.choice([GILT,MINT,SEA]))


def fox(a):
    a.stars()
    a.halo(81,81,43)
    a.ridge(136,PINE,SEA)
    for x in (12,32,130,147,164):
        a.fir(x,168,a.rng.randrange(60,110),INK)
    # Fox is the emblem on the letter. The child's appearance is unknown.
    a.poly(RUST,(83,161),(38,144),(15,111),(40,118),(58,129),(87,134))
    a.poly(MILK,(15,111),(40,118),(47,124),(37,124),(40,132),(31,131))
    a.poly(POP,(62,158),(56,131),(65,105),(95,105),(108,125),(110,161))
    a.poly(MILK,(65,106),(87,144),(96,127),(96,111))
    a.poly(POP,(53,92),(43,73),(41,48),(70,67),(96,66),(121,46),
           (117,74),(110,88),(123,99),(101,110),(82,120),(63,109),(39,100))
    a.poly(WINE,(53,74),(46,57),(65,71))
    a.poly(WINE,(100,70),(115,55),(110,74))
    a.poly(MILK,(39,100),(55,91),(68,94),(82,110),(97,94),(109,91),
           (123,99),(82,120))
    for x in [65,98]:
        a.line(INK,2.2,(x-6,86),(x,90),(x+5,86))
    a.poly(INK,(76,106),(88,106),(82,113))
    a.line(SEA,4,(63,110),(72,118),(90,120),(100,112))
    a.poly(HONEY,(46,148),(132,122),(142,156),(56,181))
    a.poly(MILK,(46,148),(132,122),(100,151))
    a.disc(96,149,6,RUST)
    a.flare(96,149,GILT,4)
    for i in range(20):
        x,y=a.rng.randrange(16,152),a.rng.randrange(127,193)
        if abs(x-88)>47 or y>172:
            a.line(SEA,1,(x,182),(x+6,y))
            a.disc(x+6,y,3,MINT)


def meal(a):
    # A ladle in silhouette against the first hot bowl of the day.
    a.stars()
    a.halo(87,69,37)
    a.ridge(107,WINE,RUST)
    a.line(INK,4,(0,128),(168,128))
    for x,y in [(17,74),(126,77),(143,92)]:
        a.poly(INK,(x,y),(x+12,y-14),(x+25,y),(x+25,127),(x,127))
        a.line(POP,2,(x-3,y),(x+12,y-16),(x+27,y))
        for k in (5,15):
            a.poly(GILT,(x+k,y+5),(x+k+5,y+5),(x+k+5,y+16),(x+k,y+16))
    a.poly(INK,(0,124),(168,124),(168,192),(0,192))
    for x in (29,80,121):
        a.line(MILK,2,(x,127),(x+3,113),(x-2,104),(x+1,97))
    a.line(INK,12,(93,85),(134,38))
    a.line(HONEY,6,(93,85),(134,38))
    a.disc(134,38,6,GILT,INK,1.7)
    a.disc(134,38,2,WINE)
    a.poly(INK,(47,80),(107,73),(101,89),(89,100),(68,103),(54,96))
    a.line(POP,3,(48,83),(104,76))
    a.line(GILT,1.8,(57,92),(66,98),(78,99))
    a.line(RUST,3,(69,101),(69,135))
    for x in (37,84,131):
        a.poly(SEA,(16+x,135),(x+10,151),(x-10,151),(x-16,135))
        a.line(GILT,3,(14+x,134),(x-14,134))
        a.line(MINT,2,(10+x,155),(x-10,155))
        a.flare(x,142,MILK,4)
    a.line(WINE,4,(12,164),(156,164))
    a.flare(87,47,RUST,8)


def post(a):
    a.stars()
    a.halo(78,55,26)
    a.ridge(108,SEA,MINT)
    a.ridge(141,PINE,SEA)
    for x,y,h in ((14,179,71),(32,180,48),(134,180,66),(154,181,93)):
        a.fir(x,y,h,INK)
    for y in (30,35):
        a.line(INK,2,(-10,y),(72,y+29),(164,y+37))
    a.line(INK,4,(74,60),(78,82))
    a.disc(73,62,6,GILT,INK,2)
    a.poly(INK,(44,82),(113,82),(107,120),(51,120))
    a.poly(RUST,(47,83),(109,83),(106,98),(49,98))
    a.line(HONEY,3,(46,87),(111,87))
    for i in range(3):
        a.flare(64+15*i,107,GILT,4)
    # A private letter, tucked under the planks.
    a.poly(INDIGO,(54,126),(130,113),(135,158),(61,171))
    a.poly(MILK,(52,124),(126,111),(133,156),(59,169))
    a.line(HONEY,2,(53,124),(94,142),(126,112))
    a.line(HONEY,2,(60,169),(87,140))
    a.line(HONEY,2,(103,139),(133,156))
    a.disc(94,141,8,RUST)
    a.flare(94,141,GILT,5)


def tern(a):
    a.stars()
    a.halo(87,66,35)
    a.ridge(115,PINE,SEA)
    a.waves(130)
    for x,y,s in ((30,115,1),(129,145,1.4),(58,162,.74)):
        a.line(INK,5*s,(x,y),(x,y+30*s))
        a.poly(GILT,(x-6*s,y-6*s),(x+6*s,y-6*s),(x+5*s,y+7*s),(x-5*s,y+7*s))
        a.line(INK,2*s,(x-7*s,y+7*s),(x+7*s,y+7*s))
        a.poly(INK,(x,y-17*s),(x+9*s,y-6*s),(x-9*s,y-6*s))
        a.flare(x,y,MILK,7*s)
    # Long scissors in the tail. Two wings tipped with drops of light.
    a.poly(WINE,(77,82),(70,122),(42,139),(54,108),(22,125),(58,89))
    a.poly(RUST,(78,86),(61,54),(25,33),(43,71),(65,93))
    a.poly(HONEY,(57,64),(31,44),(44,70),(71,86))
    a.poly(RUST,(71,74),(107,48),(144,37),(116,66),(137,65),(95,90))
    a.poly(POP,(88,71),(117,50),(138,43),(109,67),(128,66),(91,87))
    a.poly(GILT,(74,74),(119,50),(93,72),(116,72),(83,84))
    a.disc(90,78,17,POP)
    a.poly(POP,(69,72),(104,87),(85,102),(59,95))
    a.poly(MILK,(105,83),(95,99),(73,103),(61,95),(82,92))
    a.poly(WINE,(80,81),(54,65),(18,63),(32,78),(20,83),(48,94),(74,92))
    a.poly(POP,(82,84),(56,68),(25,67),(51,83),(30,83),(57,91),(72,87))
    a.poly(INK,(104,73),(121,84),(104,82))
    a.disc(95,74,5,INK,MILK)
    a.disc(96,73,1.5,MILK)
    a.flare(117,93,GILT,9)
    a.line(GILT,2,(117,104),(117,107))
    a.disc(117,112,2,MILK)


def reed_sleep(a):
    """On the unopened map tube. The sunhart, a honey basket and the hollow reeds."""
    a.stars()
    a.disc(103,47,23,GILT)
    a.disc(96,40,21,INDIGO)
    a.ridge(94,SEA,MINT)
    for x,y,s in [(23,109,48),(143,111,51),(124,103,30)]:
        a.fir(x,y,s,PINE)
    a.waves(109)
    a.poly(PINE,(2,157),(18,123),(94,111),(150,119),(167,170),(167,192),(2,192))
    for x,t,h in [(22,-7,55),(31,8,44),(133,-4,40),(141,11,86),(124,7,61),(27,4,78)]:
        y=142-h
        a.line(MINT,2,(x,148),(x+t,y))
        a.line(HONEY,5,(x+t,y),(x+t,y-12))
        a.disc(x+t,y-12,2.3,GILT)
        a.line(MILK,1,(x+t-1,y),(x+t-1,y-11))
        a.poly(SEA,(x,137),(x+t-5,y+17),(x-5,y+34))
    # Folded near hoof, arched back, basket with two letters.
    a.poly(HONEY,(78,119),(81,94),(94,84),(117,93),(128,112),(141,116),(127,133),(92,136))
    a.poly(MILK,(119,120),(142,112),(138,123),(120,129))
    a.poly(GILT,(37,127),(44,96),(67,87),(106,88),(124,101),(122,130),(112,139),(58,138))
    a.poly(MILK,(41,126),(44,100),(69,88),(97,90),(80,120),(109,128),(83,136),(51,135))
    a.poly(POP,(49,102),(80,91),(83,104),(51,114))
    a.line(HONEY,3,(52,94),(47,85),(52,77),(63,74),(71,79),(74,89))
    a.poly(MILK,(43,85),(61,79),(65,93),(46,96))
    a.poly(RUST,(43,89),(75,83),(72,101),(50,105))
    for y in (90,95):
        a.line(GILT,1.6,(49,y+2),(72,y-2))
    # The head bends across the chest. Three gold tines catch the moon.
    a.poly(MILK,(103,124),(109,92),(87,68),(72,75),(72,96),(82,112),(85,127))
    for x,y,s in ((72,78,-1),(91,79,1)):
        a.line(HONEY,4,(x,y),(x+11*s,61),(x+6*s,50),(x+16*s,38))
        a.line(GILT,2,(x+11*s,61),(x+22*s,54),(x+24*s,44))
        a.line(GILT,2,(x+6*s,50),(x+4*s,34))
        a.flare(x+16*s,38,MILK,3)
        a.poly(MILK,(x,y),(x+21*s,65),(x+16*s,78),(x,85))
        a.poly(POP,(x,y),(x+15*s,71),(x+10*s,78))
    a.poly(MILK,(63,76),(84,68),(99,78),(97,95),(71,116),(56,108))
    a.poly(GILT,(84,68),(99,78),(97,95),(71,116),(83,92))
    a.line(INDIGO,2.3,(69,89),(73,92),(79,91))
    a.poly(INK,(56,104),(67,107),(63,113),(57,110))
    a.line(HONEY,2,(99,135),(116,124),(109,112))
    a.line(GILT,6,(61,131),(41,132),(53,119))
    for i in range(25):
        x,y=a.rng.randint(14,153),a.rng.randint(142,171)
        a.poly(a.rng.choice([MINT,SEA]),(x,y),(x-4,y-a.rng.randint(6,15)),(x-4,y))
        if i%3==0:
            a.flare(x+2,y-3,GILT,3)


def last_ring(a):
    """Eleven cuts in the beech. A twelfth ring of flowers, in blue thread."""
    a.disc(84,64,46,GILT)
    a.ridge(99,PINE,SEA)
    a.poly(SEA,(0,131),(78,100),(151,105),(168,95),(168,192),(0,192))
    for x,y,s in [(19,120,55),(31,108,32),(143,112,47)]:
        a.fir(x,y,s,PINE)
    # Blue thread from the little tower to the tree.
    a.line(INK,5,(32,122),(39,134),(71,136),(101,119))
    a.line(MINT,2,(32,122),(39,134),(71,136),(101,119))
    a.poly(INK,(20,128),(26,103),(40,103),(44,126))
    a.poly(HONEY,(27,122),(30,104),(37,104),(38,119))
    a.poly(POP,(20,105),(32,93),(45,105))
    a.line(GILT,2,(32,97),(32,83),(41,84),(32,88))
    a.disc(32,117,12,None,MINT,1.7)
    for x,y,r in [(53,55,22),(111,44,20),(130,67,19),(72,39,20),(99,37,23),
                  (67,70,23),(91,62,25),(119,68,22),(86,48,22)]:
        a.poly(a.rng.choice((POP,RUST,HONEY)),*ring(x,y,r,9))
        for _ in range(7):
            b=a.rng.random()*2*pi
            u,v=polar(x,y,r*a.rng.random(),b)
            a.poly(a.rng.choice((MILK,GILT)),(u-3,v),(u+4,v-2),(u,v+3))
    a.poly(INDIGO,(55,133),(71,116),(82,77),(57,58),(79,69),(90,34),(97,74),
           (126,54),(102,80),(105,116),(123,136),(94,126),(80,136),(83,125))
    a.poly(WINE,(96,120),(90,85),(102,76),(105,115),(118,131))
    for i in range(11):
        k=2.3+.38*i
        a.line(GILT,1.8,(91-k,75+i*4.5),(91+k,75+i*4.5))
    a.poly(PINE,(43,151),(102,133),(143,146),(164,156),(167,191),(5,191),(6,168))
    loop=[(85+58*cos(j*pi/32),145+19*sin(j*pi/32)) for j in range(65)]
    a.line(MINT,2.6,*loop)
    for j in range(12):
        x,y=85+58*cos(j*pi/6),145+19*sin(j*pi/6)
        for u,v in ring(x,y,3.6,5):
            a.disc(u,v,2.8,MILK if j%2 else POP)
        a.disc(x,y,2.5,HONEY if j%2 else GILT)


def potters_cut(a):
    """The kiln pattern shows where the knees go and which widths to turn."""
    a.stars()
    a.disc(82,85,62,None,SEA,1)
    a.disc(82,85,66,None,SEA,.7)
    # Section through the pot. A pale line ends where the foot stays open.
    a.poly(GILT,(55,60),(38,77),(24,63),(11,63),(34,108),(57,103))
    a.poly(SEA,(58,64),(39,83),(23,66),(17,66),(35,101),(64,96))
    a.disc(129,87,26,None,GILT,9)
    a.disc(129,87,24,None,RUST,4)
    a.poly(GILT,(60,50),(108,50),(127,80),(127,110),(115,121),(115,135),
           (53,135),(53,121),(41,110),(41,80))
    a.poly(RUST,(64,55),(104,55),(121,82),(121,106),(110,119),(110,133),
           (58,133),(58,119),(47,106),(47,82))
    a.poly(INDIGO,(61,133),(61,116),(71,102),(97,102),(107,116),(107,133))
    a.line(MINT,1.8,(53,121),(115,121))
    a.line(MINT,1.8,(43,84),(125,84))
    a.disc(84,34,6,POP,GILT,2)
    a.poly(SEA,(56,48),(70,39),(98,39),(112,48))
    a.line(GILT,3,(56,48),(70,39),(98,39),(112,48),(56,48))
    # Lid, belly and foot, with two, four and three notches.
    for y,n in ((55,2),(89,4),(123,3)):
        a.line(INK,10,(84-5*n,y+4),(84+5*n,y+4))
        for j in range(n):
            x=84+(j-(n-1)/2)*10
            a.line(MILK,3.7,(x-1,y+8),(x+1,y))
    for s in (-1,1):
        for j in range(3):
            a.line(POP,4,(84+s*13,142),(84+s*(22+8*j),142+j*4),(84+s*(20+9*j),161))
        a.line(HONEY,4,(84+s*13,148),(84+s*48,134))
        x=84+s*53
        a.poly(POP,(x-8,124),(x,130),(x+7,122),(x+6,138),(x-4,139))
        a.line(GILT,3,(84+s*10,141),(84+s*15,133))
        a.disc(84+s*15,134,5,MILK)
        a.disc(84+s*15,134,2,INK)
    a.poly(POP,(64,141),(72,137),(95,137),(104,141),(99,152),(84,156),(70,152))
    a.line(WINE,2,(78,145),(84,148),(90,145))


def shell_house(a):
    a.stars()
    a.disc(124, 51, 20, MILK)
    a.disc(114, 47, 17, INDIGO)
    a.waves(112, PINE)
    # The cabin of the wreck and the pottery lamp hanging on the mast.
    a.poly(INK, (114, 100),(134, 103),(153, 88),(147, 108),(132, 117),(105, 117))
    a.line(INK, 3, (127, 113), (119, 46), (136, 56))
    a.line(GILT, 1, (119, 45),(133, 52),(133, 78))
    a.poly(POP,(128,66),(137,66),(140,81),(126,81))
    a.flare(133, 74, MILK, 7)
    for x,y in ((36,46),(33,54),(26,50),(123,134),(137,142)):
        a.disc(x,y,2,None,MINT)
    # A sea-green teapot with gold seams. The new tenant has deemed it sound.
    a.disc(113,100,22,None,GILT,7)
    a.disc(113,100,20,None,SEA,4)
    a.poly(GILT,(49,86),(25,68),(12,68),(25,103),(55,117))
    a.poly(SEA,(46,90),(24,72),(18,72),(28,100),(50,109))
    a.disc(79,101,44,GILT)
    a.disc(79,101,40,SEA)
    a.poly(PINE,(43,91),(55,121),(87,129),(113,122),(83,141),(49,128))
    for j in (0, 9):
        a.line(GILT,1.6,(43,100+j),(60,105+j),(91,105+j),(117,100+j))
    a.line(MILK,3,(51,87),(57,78),(65,76))
    a.poly(INDIGO,(39,59),(79,46),(115,59),(107,68),(51,68))
    a.poly(MINT,(46,58),(79,48),(109,58))
    a.line(GILT,4,(40,61),(113,61))
    a.disc(79,44,6,POP,GILT,2)
    for s in (-1,1):
        for j in range(3):
            x,y = 78+s*(33+12*j),135+j*7
            a.line(INK,7,(78+s*17,148),(x,y),(x+s*7,164))
            a.line(POP,3,(78+s*17,148),(x,y),(x+s*7,164))
        x=78+s*20
        a.line(RUST,7,(x,144),(x+s*9,122))
        a.disc(x+s*9,122,9,GILT)
        a.disc(x+s*9,122,6,INK)
        a.disc(x+s*8-2,119,2.1,MILK)
    a.poly(RUST,(41,146),(65,131),(94,131),(114,143),(97,158),(61,158))
    a.poly(POP,(41,146),(65,131),(94,131),(114,143),(85,150),(62,149))
    a.line(WINE,2,(71,142),(77,145),(85,142))
    a.flare(30,120,MINT,5)


def shepherd(a):
    a.halo(87, 77, 41)
    a.ridge(135, PINE, SEA)
    a.ridge(164, INDIGO, WINE)
    for x,y,h in ((17,160,54),(26,172,43),(144,175,62),(136,161,36)):
        a.fir(x,y,h,INK)
    # Long pennants curl around the kid. A narrow pocket of sky separates
    # the throat from the folded far wing.
    a.poly(WINE,(98,74),(128,41),(153,46),(135,52),(139,70),(115,96))
    a.poly(POP,(100,77),(126,46),(143,46),(128,54),(113,82))
    a.line(INK,12,(89,95),(59,107),(24,101),(29,125),(65,133))
    a.line(RUST,8,(89,94),(59,106),(24,101),(29,125),(63,133))
    a.line(GILT,2,(78,100),(51,109),(25,102),(31,122),(63,133))
    a.poly(GILT,(47,128),(62,128),(75,135),(59,138))
    a.poly(INDIGO,(56,103),(74,75),(100,71),(115,52),(121,67),(136,78),(125,91),
           (111,87),(97,107),(71,113))
    a.poly(POP,(56,102),(77,71),(108,68),(113,61),(119,72),(136,79),(122,86),
           (109,82),(94,96),(74,109))
    a.poly(GILT,(93,80),(104,53),(119,49),(114,66),(97,93))
    a.poly(INK,(75,83),(46,43),(15,36),(28,60),(19,71),(32,76),(30,90),
           (52,83),(72,98),(89,91))
    a.poly(RUST,(83,86),(45,46),(21,40),(36,58),(25,70),(42,69),(35,85),
           (54,79),(71,93))
    a.line(GILT,3,(22,42),(45,46),(82,85))
    for tip in ((26,69),(37,84),(30,56),(58,81)):
        a.line(HONEY,2,(50,53),tip)
    a.poly(GILT,(97,77),(117,63),(131,76),(137,77),(131,83),(117,80))
    a.poly(MILK,(98,94),(116,83),(132,84),(124,89),(113,87))
    a.disc(119,73,3,INK)
    a.disc(119,72,1,MILK)
    # One small ibex on the shelf.
    a.poly(INK,(36,171),(65,155),(104,154),(127,165),(146,183),(28,183))
    for x in (75,80,91,96):
        a.line(MILK,3,(x,144),(x-3,157))
    a.poly(MILK,(71,139),(69,132),(78,136),(92,136),(99,123),(106,129),
           (100,135),(96,147),(74,147))
    a.line(GILT,3,(101,126),(97,117),(87,116),(85,122))
    a.poly(MILK,(96,123),(102,121),(111,128),(102,132))
    a.disc(102,126,1.3,INK)
    a.line(GILT,1,(63,156),(108,156))


def refusal(a):
    # Five reflections, one light. Match the missing piece on the right of
    # the upper-right die in the hall, including its neighboring brass studs.
    for x in (28,52,116,140):
        a.poly(PINE,(x-9,129),(x-9,62),(x,38),(x+9,62),(x+9,129))
        a.poly(MINT,(x-6,126),(x-6,62),(x,46),(x+6,62),(x+6,126))
        a.line(SEA,2,(x,50),(x,121))
    a.disc(84,65,48,INDIGO,GILT,4)
    for i in range(24):
        t=i*pi/12
        a.poly(GILT,polar(84,65,46,t-.068),polar(84,65,54,t),polar(84,65,46,t+.068))
    a.disc(84,65,39,INK,HONEY,2)
    for i,(x,y) in enumerate(ring(84,65,24,5)):
        a.disc(x,y,11,GILT)
        a.disc(x,y,8,MILK)
        if i==1:
            a.disc(x-7,y-2,7,INK)
    a.flare(84,65,GILT,7)
    a.poly(INK,(0,125),(168,125),(168,192),(0,192))
    a.poly(WINE,(69,125),(99,125),(155,183),(12,183))
    for s in (-1,1):
        for i in range(3):
            x,y=84+s*(24+i*14),125+i*13
            a.poly(INDIGO,(x,y),(x+s*23,y),(x+s*26,y-22),(x+s*18,y-17),(x,y-16))
            a.line(HONEY,2,(x,y),(x+s*23,y),(x+s*26,y-22),(x+s*18,y-17),(x,y-16))
            a.line(GILT,1,(x,y),(x,y+11))
        a.line(HONEY,2,(84+s*13,127),(84+s*53,176))
    # Child by the public door raising one hand, reflection between the benches.
    a.disc(82,128,9,GILT)
    a.poly(HONEY,(72,129),(78,117),(88,121),(91,129),(84,133),(75,133))
    a.poly(MILK,(76,135),(89,135),(101,156),(63,156))
    a.line(MILK,5,(88,140),(98,132),(99,117))
    a.disc(99,115,4,MILK)
    for x in (77,86):
        a.line(GILT,4,(x,153),(x,162))
    a.poly(PINE,(76,163),(88,163),(105,182),(52,182))
    a.line(MINT,2,(72,165),(57,179),(40,169))
    a.flare(99,108,MILK,6)


def hanging_sky(a):
    a.stars()
    for side in (-1,1):
        def at(u,v):
            return (84+side*u,v)
        a.line(HONEY, 1.35, at(45,1),at(45,57))
        a.poly(INK,at(76,55),at(39,67),at(0,101),at(51,117),at(76,104))
        for k in range(8):
            a.poly(HONEY if k%2 else GILT, at(14+k*8,81-k*4),at(21+k*8,77-k*4),
                   at(51+k*4,127-k*5),at(41+k*5,110-k*4))
            a.line(MILK,1.2,at(18+k*8,80-k*4),at(49+k*4,121-k*5))
        a.line(WINE,6,at(0,94),at(45,57),at(76,44))
        a.line(GILT,2,at(0,93),at(45,55),at(76,42))
        a.disc(*at(45,56),6,POP,GILT,2)
    a.disc(84,92,47,INDIGO,MILK,2.5)
    for i in range(40):
        t=i*pi/20
        a.line(GILT,1,polar(84,92,45,t),polar(84,92,40 if i%5 else 37,t))
    a.halo(84,92,22)
    for i,(x,y) in enumerate(ring(84,92,43,5)):
        a.disc(x,y,7,SEA,MINT,2)
        a.flare(x,y,MILK,6)
    # A rising ellipse across the sun.
    arc=[(84+61*cos(i*.126)-6*sin(i*.126),92-24*cos(i*.126)-13*sin(i*.126)) for i in range(25,51)]
    a.line(INK,4,*arc)
    a.line(MINT,1.7,*arc)
    for i in range(5):
        a.line(GILT,1,(52-i*7,149+i*6),(116+i*7,149+i*6))
    a.disc(84,148,7,INK)
    a.poly(INK,(78,152),(90,152),(104,178),(64,178))
    a.line(MINT,2,(79,154),(89,154),(99,176),(84,168),(69,176),(79,154))
    a.flare(84,161,GILT,4)


def unopened(a):
    a.stars()
    # In one window, a courier going over the snow on foot. Below it
    # an envelope guarded by a cat with one bright glass eye.
    a.halo(112,59,21)
    a.ridge(90,PINE,SEA)
    a.poly(MILK,(0,69),(59,78),(94,91),(168,72),(168,137),(0,137))
    a.line(SEA,3,(154,91),(98,99),(92,94))
    a.disc(66,66,6,INK)
    a.poly(INK,(61,71),(70,68),(89,80),(62,78))
    a.line(INK,3,(71,72),(74,84),(79,84))
    a.line(INK,3,(66,73),(63,81),(57,78))
    a.line(RUST,3,(71,70),(81,65),(92,66))
    a.line(INK,3,(61,72),(57,74),(56,82))
    a.line(INK,1.7,(56,69),(54,86))
    for i in range(7):
        x=89+i*9
        a.line(WINE,1.2,(x,86+i%2*3),(x+4,86+i%2*3))
    a.poly(WINE,(10,97),(159,97),(164,188),(5,188))
    a.poly(HONEY,(19,103),(149,103),(149,169),(19,169))
    a.poly(MILK,(19,103),(149,103),(84,148))
    for side in (-1,1):
        x=84+side*47
        a.line(INK,6,(x,93),(x,176))
        a.line(GILT,2,(x,93),(x,176))
        a.poly(GILT,(84,131),(84+side*23,114),(84+side*17,144))
        a.line(WINE,2,(84+side*14,149),(84+side*48,168))
    a.disc(84,141,20,GILT,HONEY,2)
    a.disc(92,137,5,SEA)
    a.flare(92,137,MILK,4)
    a.line(WINE,2,(72,138),(76,136),(80,138))
    a.poly(WINE,(80,142),(88,142),(84,146))
    for x in (74,94):
        a.line(WINE,1,(x,145),(x+(x-84)*1.7,141))
        a.line(WINE,1,(x,146),(x+(x-84)*1.6,151))


def noon_cage(a):
    # Vesper's fan around the meridian. Leave the locks out of this print:
    # it also faces the account of her last shift after their release.
    a.stars()
    for r in (63,52,47):
        a.disc(84,85,r,INDIGO,HONEY,1.7)
    for i in range(36):
        th=pi*i/18
        a.line(GILT,1.5,polar(84,85,53,th),polar(84,85,61 if not i%3 else 56,th))
    a.disc(84,85,43,INK)
    for s in (-1,1):
        def wing(x,y):
            return (84+s*x,y)
        for j in range(9):
            u=19+5.59*j
            v=123-j*3.66-j*j*.111
            a.poly(INK,wing(u-11,v-8),wing(u,v-21),wing(u+6,v-12),wing(u+4,v+20))
            a.poly(SEA if j%2 else "#56bfb7",wing(u-9,v-9),wing(u,v-19),wing(u+4,v-9),wing(u+3,v+17))
            a.poly(GILT,wing(u,v+3),wing(u+4,v+4),wing(u+3,v+17))
        a.line(HONEY,7,wing(12,112),wing(38,101),wing(65,73),wing(71,63))
        a.line(MILK,2.5,wing(12,109),wing(38,98),wing(65,70))
        for k in range(4):
            a.poly(MINT,wing(34+k*8,99-k*8),wing(40+k*8,90-k*8),wing(44+k*8,95-k*8))
        a.line(GILT,3,wing(10,122),wing(12,143),wing(9,157),wing(20,161))
        a.line(HONEY,2,wing(9,157),wing(2,161))
    a.line(HONEY,17,(83,110),(68,90),(68,76),(96,60))
    a.line(GILT,11,(83,110),(68,90),(68,76),(96,60))
    for u,v in ((72,91),(74,73)):
        a.line(SEA,6,(u-6,v+4),(u+7,v-4))
    for y in (37,43,50):
        a.poly(POP,(91,57),(69,y),(87,62))
    a.poly(GILT,(73,58),(95,48),(111,55),(94,67),(80,66))
    a.poly(HONEY,(103,53),(141,57),(105,63))
    a.line(INK,1,(105,59),(139,57))
    a.disc(98,56,4,INK,MINT)
    a.disc(99,55,1.8,MILK)
    a.disc(84,118,22,HONEY,GILT,2)
    a.disc(84,118,17,INK,SEA,3)
    a.flare(84,118,GILT,12)
    a.disc(84,118,5,POP,MILK)
    a.line(HONEY,2,(24,163),(144,163))


def small_lamp(a):
    a.stars()
    a.halo(89,76,34)
    a.waves(122)
    for x in (32,139):
        a.line(INK,9,(x,42),(x,154))
        a.line(HONEY,2,(x+2,48),(x+2,152))
        for i in range(3):
            a.line(GILT,2,(x-5,61+i*4),(x+5,61+i*4))
    a.poly(WINE,(10,153),(47,134),(113,129),(158,138),(158,181),(10,181))
    for i in range(3):
        a.line(POP,1.4,(18,160+5*i),(148,141+i*5))
    for s in (-1,1):
        for k in range(3):
            leg=((84+s*(19+k*6),130-6*k),(84+s*(23+10*k),137-7*k),
                 (84+s*(26+10*k),150-6*k),(84+s*(37+10*k),149-6*k))
            a.line(INK,8,*leg)
            a.line(HONEY,4,*leg)
    a.disc(83,107,36,INK,HONEY,3)
    a.disc(83,106,32,SEA)
    a.line(MINT,4,(57,90),(68,81),(92,76),(102,84))
    for s in (-1,1):
        a.line(GILT,4,(84+s*30,120),(84+s*12,75))
        a.line(INK,4,(84+s*13,102),(84+s*25,68),(84+s*33,59))
        a.disc(84+s*33,59,7,GILT,WINE)
        a.disc(84+s*33,59,4,MILK)
    a.disc(84,116,30,PINE,INK,3)
    a.poly(HONEY,(56,117),(65,106),(84,107),(106,104),(112,119),(102,137),(84,144),(66,137))
    for s in (-1,1):
        a.disc(84+s*13,118,10,INK,GILT)
        a.disc(80+s*13,114,4,MILK)
        a.disc(88+s*13,121,1.9,MINT)
    a.line(INK,1.5,(79,133),(84,135),(89,133))
    a.flare(48,98,GILT,4)


def white_tines(a):
    a.stars()
    a.disc(84,72,44,PINE,SEA,2)
    for x in (15,32,53,129,150):
        a.fir(x,136,a.rng.randint(69,114),PINE)
    a.poly(INK,(7,122),(72,114),(160,131),(160,192),(7,192))
    for s in (-1,1):
        def branch(x,y):
            return (84+s*x,y)
        a.line(HONEY,5,branch(9,79),branch(26,68),branch(40,51),branch(39,24))
        a.line(GILT,3,branch(9,79),branch(26,68),branch(40,51),branch(39,24))
        a.line(GILT,3,branch(20,70),branch(16,42),branch(23,24))
        a.line(MILK,2,branch(16,44),branch(11,33))
        a.line(GILT,3,branch(28,65),branch(48,58),branch(58,40))
        a.line(GILT,3,branch(39,45),branch(31,38),branch(31,22))
        for x,y in ((17,54),(36,57),(48,58),(39,24)):
            a.flare(*branch(x,y),MINT,3)
        a.poly(MILK,branch(12,87),branch(32,73),branch(50,73),branch(31,90))
        a.line(POP,2,branch(25,84),branch(42,76))
        a.poly(MINT if s==-1 else MILK,branch(0,98),branch(9,94),branch(21,131),
               branch(32,151),branch(14,145),branch(11,171),branch(0,156))
        a.poly(MILK if s==-1 else "#f2ca83",branch(0,70),branch(18,74),branch(20,92),
               branch(7,116),branch(0,118))
        a.poly(PINE,branch(7,92),branch(17,87),branch(14,94))
        a.disc(*branch(12,91),1.25,GILT)
        for i in range(4):
            x,y=branch(28+9*i,150-5*i)
            a.line(MINT,1,(x,y),(x+s*4,y-16))
            a.disc(x+s*4,y-17,3,SEA,MINT)
    a.poly(INDIGO,(76,110),(92,110),(84,116))
    a.flare(84,81,MILK,4)
    a.line(HONEY,5,(9,156),(41,166),(58,161),(128,163),(162,153))
    a.line(GILT,1.4,(9,155),(41,165),(58,160),(128,162),(162,152))

def pocket_heavens(a):
    a.stars()
    a.disc(84,80,56,INDIGO,GILT,3)
    a.disc(84,80,49,INK,MINT,1)
    a.line(GILT,2,(50,72),(75,51),(94,63),(124,53),(115,73),(104,94),(66,97),(50,72))
    # The flying fish from the cistern. Sail above the back and a fork in the tail.
    a.poly(SEA,(43,86),(63,67),(82,70),(106,85),(123,70),(120,88),(129,102),(104,94),(75,105),(55,100))
    a.poly(MINT,(72,79),(81,52),(98,45),(89,75))
    a.poly(MILK,(57,97),(84,98),(99,90),(91,100),(70,105))
    a.disc(58,83,4,INK,GILT)
    for x,y in ((50,72),(75,51),(94,63),(124,53),(115,73),(104,94),(66,97)):
        a.flare(x,y,MILK,4)
    for s in (-1,1):
        a.line(HONEY,8,(84+s*58,72),(84+s*48,105),(84+s*25,127),(84+s*49,158))
        a.disc(84+s*57,77,8,RUST,GILT,2)
    a.poly(WINE,(22,154),(146,154),(147,172),(21,172))
    a.line(GILT,3,(19,157),(149,157))
    a.poly(PINE,(59,123),(74,115),(116,115),(126,126),(117,134),(69,134))
    a.line(HONEY,4,(57,128),(123,128))
    a.poly(GILT,(67,134),(103,134),(107,152),(136,162),(77,162))
    for i in range(4):
        a.flare(77+i*8,140+i*4,INK,3)
    a.flare(84,27,GILT,6)


def two_receivers(a):
    a.stars()
    for x in (26,44,59,113,134,154):
        a.fir(x,151,a.rng.randint(67,116),PINE)
    # The Common Tree, with warm windows in the dark.
    a.poly(WINE,(53,17),(110,15),(109,69),(126,112),(46,114),(60,72))
    for x in range(56,114,13):
        a.line(RUST,2,(85+(x-84)*.7,24),(x,108))
    for y in (31,64):
        a.line(HONEY,3,(40,y),(68,y+6),(103,y+6),(125,y))
        for x in (57,75,93,111):
            a.poly(MILK,(x-4,y-6),(x,y-12),(x+4,y-6),(x+4,y+2),(x-4,y+2))
            a.line(RUST,1,(x,y-10),(x,y+2))
    a.poly(INK,(69,105),(72,82),(84,75),(96,82),(99,105))
    a.line(GILT,2,(68,101),(72,82),(84,75),(96,82),(100,101))
    a.waves(105)
    for s in (-1,1):
        def at(x,y):
            return (84+s*x,y)
        a.line(WINE,10,at(18,169),at(68,143),at(66,102),at(17,87))
        a.line(HONEY,3,at(18,169),at(68,143),at(66,102),at(17,87))
        a.poly(RUST,at(55,101),at(26,99),at(9,82),at(9,141),at(26,124),at(55,122))
        a.poly(GILT,at(56,101),at(26,99),at(9,82),at(10,103),at(27,108),at(56,106))
        a.poly(INDIGO,at(14,88),at(7,80),at(6,143),at(14,136),at(19,118),at(18,103))
        a.line(MILK,2,at(9,82),at(17,100),at(19,111),at(16,130),at(9,142))
        for x in (27,45,54):
            a.line(HONEY,5,at(x,98),at(x,126))
            a.line(GILT,2,at(x,100),at(x,122))
    for i in range(3):
        a.disc(69+i*15,153,5,MINT if i==1 else GILT,INK)
    a.flare(84,112,MILK,5)

def one_lamp(a):
    a.stars()
    # The fort looks over its shoulder. One eye is open.
    a.poly(INK,(92,26),(107,2),(119,20),(143,20),(155,2),(168,24),(168,120),(92,120))
    a.poly(WINE,(98,32),(109,12),(120,28),(143,28),(153,12),(163,32),(163,118),(98,118))
    for x,lit in ((114,True),(147,False)):
        a.disc(x,50,16,INK)
        a.disc(x,50,13,GILT if lit else INDIGO,HONEY,2)
        if lit:
            a.disc(x,50,9,MILK)
        a.disc(x,51,4,INK)
        a.line(HONEY,3,(x-15,33 if x<130 else 39),(x+15,39 if x<130 else 33))
    a.poly(POP,(126,58),(136,58),(131,71))
    for y in (82,93,104):
        for x in range(108,158,12):
            a.line(HONEY,1.6,(x-5,y),(x,y+5),(x+5,y))
    a.poly(HONEY,(0,192),(52,192),(98,119),(124,119),(96,150),(168,171),(168,192))
    a.poly(PINE,(0,118),(74,116),(42,192),(0,192))
    for x in (7,24,43,60):
        a.fir(x,139+x*.16,a.rng.randint(72,104),SEA if x in (24,60) else PINE)
    # A cart without a name, a driver and seven small heads.
    a.poly(RUST,(45,143),(92,143),(86,160),(50,160))
    a.line(INK,2,(45,143),(92,143))
    for x in (56,82):
        a.disc(x,163,8,INK,GILT,2)
        a.line(GILT,1,(x-6,163),(x+6,163))
        a.line(GILT,1,(x,157),(x,169))
    for i in range(7):
        x,y=51+i*6,140-(i%2)*4
        a.disc(x,y,3.6,(MILK,HONEY,POP)[i%3])
        a.line(INK,1.3,(x-3,y-2),(x,y-4),(x+3,y-2))
    a.poly(INK,(94,143),(98,122),(106,122),(109,143))
    a.disc(102,118,5,HONEY)
    a.line(INK,2.4,(105,129),(121,133))
    # Grooves run away in the other direction.
    for k in (0,9):
        a.line(INK,2.6,(104+k,186),(132+k,176),(168,169+k*.7))
    a.line(GILT,1.2,(103,33),(74,128))
    a.line(GILT,1.2,(103,64),(116,126))
    a.flare(113,50,MILK,7)

def drowned_bell(a):
    a.stars()
    a.disc(134,34,11,MILK)
    a.disc(139,30,10,INDIGO)
    # Rooftops with their feet in the water. One blue window.
    for x,w,y,c in ((14,26,80,WINE),(40,22,70,RUST),(126,24,74,WINE),(152,24,64,RUST)):
        a.poly(INK,(x-w/2-3,y),(x,y-21),(x+w/2+3,y))
        a.poly(c,(x-w/2,y-1),(x,y-17),(x+w/2,y-1))
        a.poly(PINE,(x-w/2,y),(x+w/2,y),(x+w/2,112),(x-w/2,112))
        a.poly(GILT,(x-4,y+7),(x+4,y+7),(x+4,y+18),(x-4,y+18))
    a.line(HONEY,1.2,(27,60),(60,64),(84,56),(112,64))
    for i,c in enumerate((MILK,POP,MINT,MILK,HONEY)):
        x=36+i*15
        a.poly(c,(x,62),(x+9,62),(x+9,73),(x,73))
    a.waves(104,SEA)
    # A small boat with a cup of light at the bow.
    a.poly(INK,(96,98),(142,98),(133,112),(105,112))
    a.poly(RUST,(100,101),(138,101),(131,109),(107,109))
    a.line(INK,2.4,(101,98),(101,80))
    a.poly("#6fc4ff",(95,80),(107,80),(105,90),(97,90))
    a.flare(101,74,"#d9f4ff",9)
    a.poly(INK,(120,98),(122,82),(130,82),(133,98))
    a.disc(126,78,5,HONEY)
    a.poly(GILT,(117,76),(135,76),(131,70),(121,70))
    # Below, the bell. Bigger than the boat, bigger than the houses.
    for x in (58,110):
        a.line(HONEY,2.6,(84,124),(x,104))
    a.poly(INK,(74,122),(94,122),(104,132),(110,154),(120,172),(48,172),(58,154),(64,132))
    a.poly("#3f8f7c",(76,125),(92,125),(100,134),(106,155),(114,168),(54,168),(62,155),(68,134))
    a.poly(MINT,(76,126),(82,126),(76,142),(71,158),(63,167),(56,167),(64,154),(70,135))
    a.line(GILT,2,(61,158),(84,161),(107,158))
    a.line(INK,1.4,(74,144),(94,144))
    a.line(INK,1.4,(73,148),(95,148))
    for r in (46,56,66):
        a.draw.arc(tuple(round(v*S) for v in (84-r,150-r*.5,84+r,150+r*.5)),20,160,ImageColor.getrgb(MINT),round(1.1*S))


def low_lamp(a):
    a.stars()
    a.disc(82,43,12,MILK)
    a.disc(87,39,11,"#48354a")
    for x,h in ((9,88),(27,70),(48,98),(121,96),(146,76),(161,104)):
        a.fir(x,118,h,PINE if x%2 else SEA)
    # A long back asleep across the skyline. The road goes politely round it.
    a.poly(INK,(12,122),(20,101),(35,92),(39,78),(48,90),(70,84),(96,87),(117,98),(131,122))
    a.poly(PINE,(16,122),(24,104),(37,95),(41,85),(49,93),(71,88),(94,91),(113,101),(125,122))
    a.line(GILT,1.4,(28,107),(33,110),(38,107))
    for i in range(6):
        a.line(MINT,1,(57+i*10,95+abs(i-2)),(53+i*10,102+abs(i-2)))
    a.poly(WINE,(0,119),(168,119),(168,192),(0,192))
    a.poly(HONEY,(92,119),(107,119),(126,140),(84,166),(96,192),(22,192),(40,160),(98,138))
    a.poly(SEA,(0,152),(30,157),(18,192),(0,192))
    for y in (163,171,179):
        a.line(MINT,1,(2,y),(17-y%5,y+1))
    # A lamp hung at the height of one small paw.
    a.line(INK,6,(124,192),(124,112),(103,112))
    a.line(HONEY,2.6,(124,192),(124,112),(103,112))
    a.line(GILT,1.4,(103,112),(103,122))
    for r,c in ((25,RUST),(18,HONEY),(12,GILT)):
        a.disc(103,133,r,c)
    a.poly(INK,(94,125),(103,117),(112,125),(110,144),(96,144))
    a.poly(MILK,(97,127),(109,127),(108,141),(98,141))
    a.flare(103,134,GILT,5)
    # The mother and three cubs, sitting up.
    def one(x,y,s,c):
        a.line(INK,8*s,(x-4*s,y-3*s),(x-17*s,y+1*s),(x-25*s,y-4*s))
        a.line(c,5*s,(x-4*s,y-3*s),(x-17*s,y+1*s),(x-25*s,y-4*s))
        a.poly(INK,(x-12*s,y+2*s),(x-9*s,y-24*s),(x-4*s,y-39*s),(x+7*s,y-39*s),(x+11*s,y-20*s),(x+12*s,y+2*s))
        a.poly(c,(x-9*s,y),(x-7*s,y-23*s),(x-3*s,y-36*s),(x+6*s,y-36*s),(x+8*s,y-19*s),(x+9*s,y))
        a.poly(MILK,(x-1*s,y-1*s),(x+1*s,y-25*s),(x+7*s,y-25*s),(x+7*s,y-1*s))
        for e in (-6,5):
            a.disc(x+e*s,y-48*s,3*s,c,INK,1)
        a.disc(x,y-42*s,9*s,INK)
        a.disc(x,y-42*s,7.6*s,c)
        a.disc(x+4*s,y-39*s,4.6*s,MILK)
        a.disc(x+1*s,y-44*s,1.4*s,INK)
        a.disc(x+7*s,y-41*s,1.7*s,INK)
    one(54,172,1.05,RUST)
    one(77,176,.55,HONEY)
    one(30,180,.5,HONEY)
    one(94,177,.55,RUST)
    a.line(INK,2.4,(98,158),(103,148))
    # Webbed prints wander in from the road.
    for x,y in ((118,151),(112,158),(133,166),(128,174),(140,181)):
        for d in (-3,0,3):
            a.line(INK,1.3,(x,y),(x+d,y-4+abs(d)*.4))


def river_keeper(a):
    # Three tall windows, one for each round of the bells.
    for x,h,c in ((35,30,HONEY),(84,16,GILT),(133,30,HONEY)):
        a.poly(INK,(x-15,104),(x-15,h+20),(x-9,h+7),(x,h),(x+9,h+7),(x+15,h+20),(x+15,104))
        a.poly(c,(x-11,104),(x-11,h+21),(x-7,h+11),(x,h+6),(x+7,h+11),(x+11,h+21),(x+11,104))
        a.line(INK,2,(x,h+6),(x,104))
        for y in (h+30,h+48,h+66):
            a.line(INK,2,(x-11,y),(x+11,y))
    # The Warden sits down to meet you, and is still taller than the windows.
    a.poly(INK,(29,158),(34,112),(50,91),(70,84),(98,84),(118,91),(134,112),(139,158))
    a.poly(INDIGO,(33,158),(38,114),(52,95),(70,88),(98,88),(116,95),(130,114),(135,158))
    a.poly(SEA,(61,90),(107,90),(99,112),(84,119),(69,112))
    a.poly(INK,(53,78),(56,52),(68,39),(100,39),(112,52),(115,78),(104,95),(64,95))
    a.poly(SEA,(57,77),(60,54),(70,43),(98,43),(108,54),(111,77),(101,91),(67,91))
    a.poly(MINT,(57,77),(60,54),(70,43),(75,43),(66,56),(63,78),(71,91),(67,91))
    for s in (-1,1):
        a.disc(84+s*15,60,7,GILT,INK,1.4)
        a.disc(84+s*13,61,3,INK)
        a.line(MINT,1.6,(84+s*20,78),(84+s*39,74),(84+s*50,80))
        a.line(INK,1.2,(84+s*22,48),(84+s*10,50))
    a.line(INK,1.6,(70,77),(78,81),(90,81),(98,77))
    for i in range(9):
        a.line(MINT if i%2 else PINE,2.6,(68+i*4,84),(66+i*4.5,107+(i*7)%11))
    # A candle hat, because it is dark down here.
    a.poly(INK,(60,41),(108,41),(99,33),(69,33))
    a.poly(RUST,(66,39),(102,39),(96,35),(72,35))
    a.poly(MILK,(81,34),(87,34),(87,23),(81,23))
    a.flare(84,17,GILT,6)
    # Large careful hands and one very small cup.
    a.line(INK,17,(43,111),(52,134),(76,134))
    a.line(INDIGO,12,(43,111),(52,134),(74,134))
    a.line(INK,17,(125,111),(116,136),(95,134))
    a.line(INDIGO,12,(125,111),(116,136),(97,134))
    a.disc(76,133,8,SEA,INK,1.5)
    a.disc(97,133,8,SEA,INK,1.5)
    a.poly(INK,(79,120),(94,120),(91,134),(82,134))
    a.poly("#6fc4ff",(81,122),(92,122),(90,132),(83,132))
    a.line(MILK,1.2,(84,117),(86,113),(84,109))
    a.line(MILK,1.2,(89,117),(91,113),(89,109))
    a.poly(INK,(0,155),(168,155),(168,192),(0,192))
    a.poly(HONEY,(0,157),(168,157),(168,161),(0,161))
    a.poly(PINE,(0,162),(168,162),(168,192),(0,192))
    for x,y in ((26,167),(74,171),(112,166),(136,174),(44,178)):
        a.line(MINT,1.1,(x-9,y),(x+10,y))
    # The traveler, no taller than a boot.
    a.poly(INK,(31,167),(35,147),(43,147),(49,167))
    a.poly(POP,(34,165),(37,149),(42,149),(46,165))
    a.disc(39,143,5.4,INK)
    a.disc(39,143,4,HONEY)


def deep_sleeper(a):
    # The hall is a small warm room on top. Everything else is the sleeper.
    a.poly(INK,(46,66),(46,34),(58,18),(84,8),(110,18),(122,34),(122,66))
    a.poly(WINE,(50,64),(50,36),(61,22),(84,13),(107,22),(118,36),(118,64))
    for x in (61,107):
        a.poly(HONEY,(x-4,56),(x-4,38),(x,32),(x+4,38),(x+4,56))
    a.line(HONEY,1.6,(84,14),(84,28))
    a.poly(INK,(77,27),(91,27),(96,45),(102,52),(66,52),(72,45))
    a.poly(MINT,(79,30),(89,30),(93,46),(97,50),(71,50),(75,46))
    a.disc(84,53,3,GILT)
    a.poly(GILT,(46,63),(122,63),(122,67),(46,67))
    for r in (16,26,36,46):
        a.draw.arc(tuple(round(v*S) for v in (84-r,67-r*.5,84+r,67+r*.62)),25,155,
                   ImageColor.getrgb(GILT if r<30 else HONEY),round(1.2*S))
    # One long body curled right round on itself, nose on tail.
    a.draw.ellipse(tuple(round(v*S) for v in (6,88,162,198)),INK)
    a.draw.ellipse(tuple(round(v*S) for v in (10,92,158,194)),ImageColor.getrgb(PINE))
    a.draw.ellipse(tuple(round(v*S) for v in (44,121,124,176)),INK)
    a.draw.ellipse(tuple(round(v*S) for v in (48,125,120,172)),ImageColor.getrgb(INDIGO))
    for i in range(19):
        t=pi*(1.04+i*.049)
        x,y=84+73*cos(t),143+50*sin(t)
        u,v=84+58*cos(t),143+38*sin(t)
        a.line(SEA,2.4,(x,y),(u,v))
        a.disc(84+75*cos(t),143+52*sin(t),2.3,MINT)
    # The sleeping face, chin down on its own tail.
    a.poly(INK,(22,146),(31,122),(53,113),(80,121),(95,139),(91,155),(66,165),(36,163))
    a.poly(SEA,(27,146),(35,126),(53,118),(77,125),(90,140),(87,151),(65,160),(38,158))
    a.poly(MINT,(35,126),(53,118),(77,125),(82,131),(55,124),(38,133))
    a.line(INK,2.4,(46,139),(52,143),(60,143),(66,138))
    for x in (49,55,62):
        a.line(INK,1.3,(x,143),(x-1,147))
    a.line(INK,1.6,(87,151),(74,153),(64,151))
    a.disc(82,140,1.6,INK)
    # The sore place, one thin bright splinter. It should look small and mendable.
    a.line(INK,5,(128,101),(119,122))
    a.line(POP,2.6,(128,101),(119,122))
    a.flare(119,123,POP,6)
    # Its breath goes up as bubbles.
    for x,y,r in ((97,127,3),(103,116,2.2),(100,105,3.4),(108,95,2),(105,84,2.6)):
        a.disc(x,y,r,SEA,MINT,.9)


def hold_still(a):
    a.stars()
    # One hand, flat, over a tub of rain.
    for i in range(4):
        a.line(MINT, 1.1, *[(84+(56-i*9)*cos(t*pi/12), 118+(15-i*2.4)*sin(t*pi/12)) for t in range(25)])
    a.poly(INK, (20,116),(148,116),(137,184),(31,184))
    a.poly(HONEY, (24,121),(144,121),(134,180),(34,180))
    for x in (46,65,84,103,122):
        a.line(INK, 1.4, (x,122),(84+(x-84)*.84,180))
    a.line(INK, 6, (25,138),(143,138)); a.line(SEA, 3, (26,138),(142,138))
    a.line(INK, 6, (31,164),(137,164)); a.line(SEA, 3, (32,164),(136,164))
    a.draw.ellipse([v*S for v in (18,103,150,132)], INK)
    a.draw.ellipse([v*S for v in (22,106,146,129)], MILK)
    a.draw.ellipse([v*S for v in (28,108,140,127)], MINT)
    # The water has gone hard, and grown a flower.
    for i in range(6):
        t=i*pi/3+pi/6; x,y=84+44*cos(t),117+8*sin(t)
        a.line(MILK, 1.8, (84,117),(x,y))
        for k in (-1,1):
            a.line(MILK, 1.2, (84+28*cos(t),117+5*sin(t)),(84+36*cos(t+k*.35),117+7*sin(t+k*.35)))
    # A paper boat, stuck fast and rather pleased.
    a.poly(INK, (102,113),(138,113),(130,124),(109,124)); a.poly(MILK, (106,115),(134,115),(128,122),(111,122))
    a.poly(INK, (118,113),(118,92),(133,113)); a.poly(POP, (120,111),(120,98),(129,111))
    # The hand comes down from a yellow sleeve.
    a.poly(INK, (0,24),(40,42),(64,68),(52,89),(24,72),(0,64))
    a.poly(GILT, (0,29),(37,47),(58,69),(50,83),(26,67),(0,58))
    a.poly(INK, (50,70),(64,64),(90,75),(105,86),(103,92),(84,92),(62,90),(50,85))
    a.poly(HONEY, (53,73),(64,69),(87,79),(100,87),(84,88),(63,86),(53,82))
    for x,y in ((74,79),(82,83)):
        a.line(INK, 1.2, (x,y),(x+12,y+5))
    for x,y,r in ((112,40,7),(134,62,5),(96,55,4),(143,28,4),(118,76,3)):
        for i in range(6):
            t=i*pi/3; a.line(MILK, 1.2, (x,y),(x+r*cos(t),y+r*sin(t)))


def cross_hedge(a):
    a.disc(126,38,20,GILT,MILK)
    a.disc(134,33,18,INDIGO)
    for x,h in ((8,120),(30,96),(150,104),(166,130)):
        a.fir(x,150,h,INK)
    # Old Hedge, as big as a barn, with a bird on his head.
    a.poly(INK, *[(84+(55+4*(i%2))*cos(t), 92+(52+4*(i%2))*sin(t)) for i in range(40) for t in [i*2*pi/40]])
    a.poly(PINE, *[(84+(51+4*(i%2))*cos(t), 92+(48+4*(i%2))*sin(t)) for i in range(40) for t in [i*2*pi/40]])
    for i in range(46):
        x=a.rng.uniform(42,126); y=a.rng.uniform(56,134)
        if ((x-84)/46)**2+((y-92)/43)**2<1:
            a.poly(SEA if i%3 else MINT, (x,y-4),(x+4,y),(x,y+5),(x-4,y))
    for i in range(12):
        t=i*2*pi/12+.2
        a.poly(MILK, (84+53*cos(t-.06),92+50*sin(t-.06)),(84+68*cos(t),92+64*sin(t)),(84+53*cos(t+.06),92+50*sin(t+.06)))
    a.poly(HONEY, (66,44),(102,44),(96,53),(72,53)); a.disc(84,36,8,SEA,INK,1.4); a.disc(87,34,1.5,MILK)
    a.poly(GILT, (91,35),(98,37),(91,39))
    for k in (-1,1):
        a.disc(84+k*19,84,8.5,GILT,INK,1.6); a.disc(84+k*18,86,3.2,INK)
        a.line(INK,4.4,(84+k*8,77),(84+k*32,68))
        a.poly(MINT,(84,100),(84+k*20,106),(84+k*31,118),(84+k*15,114))
    # One small lamp post, and somebody small standing by it.
    a.poly(INK,(0,150),(168,146),(168,192),(0,192))
    a.line(GILT,2.6,(0,160),(168,156))
    a.line(INK,3,(34,184),(34,126)); a.line(HONEY,1.4,(34,184),(34,126))
    a.halo(34,124,5)
    a.poly(INK,(52,184),(56,158),(68,158),(74,184)); a.poly(POP,(55,182),(58,161),(66,161),(70,182))
    a.disc(62,152,7.5,INK); a.disc(62,153,5,HONEY); a.poly(WINE,(54,151),(56,143),(68,143),(71,151))
    a.poly(GILT,(118,170),(116,160),(121,165),(125,157),(129,165),(134,160),(132,170))


def one_word(a):
    # A king asleep under his own roses, and one small person who told him.
    for i in range(9):
        x=8+i*19
        a.poly(INK,(x-9,0),(x+9,0),(x+5+4*(i%2),74+8*(i%3)),(x-3,60))
    a.halo(84,64,24)
    a.disc(84,64,25,GILT,MILK,1.2)
    for k in (-1,1):
        for i in range(8):
            t=i*pi/14
            x,y=84+k*56*cos(t),150-104*sin(t)
            a.disc(x,y,13-i*.5,PINE,INK,1.6)
            a.disc(x-3,y-4,5,SEA)
        for i in range(8):
            t=i*pi/14+.08
            x,y=84+k*(56+(6 if i%2 else -5))*cos(t),150-106*sin(t)
            for j in range(5):
                u,v=polar(x,y,3.6,j*2*pi/5); a.disc(u,v,2.8,POP if i%2 else MILK)
            a.disc(x,y,2,GILT)
    # The crown has slipped over one eye.
    a.poly(INK,(56,152),(66,104),(102,104),(112,152)); a.poly(WINE,(59,150),(68,107),(100,107),(109,150))
    a.disc(84,92,16,INK); a.disc(84,92,13.6,HONEY)
    for i in range(5):
        a.poly(MILK,(74+i*5,98),(79+i*5,98),(76.5+i*5+(i-2),116-abs(i-2)*3))
    for k in (-1,1):
        a.line(INK,1.8,(84+k*9,90),(84+k*6,92),(84+k*3,90))
    a.poly(INK,(66,84),(64,64),(74,75),(82,60),(89,74),(101,62),(103,82))
    a.poly(GILT,(68,82),(66.5,69),(75,78),(82,64),(88,77),(99,66),(101,80))
    a.poly(INK,(0,152),(168,150),(168,192),(0,192))
    a.line(GILT,2.6,(0,158),(168,156))
    # Three ends of old cord on the floor
    for x in (16,44,152):
        a.line(RUST,2.4,(x,176),(x+6,170),(x+12,177)); a.disc(x+12,177,2.2,RUST)
    a.poly(INK,(120,180),(124,154),(138,154),(143,180)); a.poly(POP,(123,179),(126,156),(136,156),(140,179))
    a.disc(131,148,8,INK); a.disc(131,149,6,HONEY); a.poly(WINE,(123,148),(123,139),(139,139),(139,148),(131,143))


def boots_on_the_step(a):
    # Every window lit, a pony at the half door, and one pair of boots for each guest.
    a.stars(); a.disc(132,30,13,MILK); a.disc(138,26,12,INDIGO)
    for x,h in ((6,96),(20,74),(158,104),(146,78)):
        a.fir(x,146,h,INK)
    a.poly(INK,(20,150),(20,84),(8,84),(38,42),(130,42),(160,84),(148,84),(148,150))
    a.poly(PINE,(14,82),(41,45),(127,45),(154,82))
    for i in range(5):
        a.line(SEA,1.2,(41-i*5.4,46+i*7.4),(127+i*5.4,46+i*7.4))
    a.poly(HONEY,(24,150),(24,86),(144,86),(144,150))
    for x in (24,53,84,115,144):
        a.line(INK,3,(x,86),(x,150))
    a.line(INK,3,(24,104),(144,104))
    a.poly(INK,(112,44),(112,22),(128,22),(128,44)); a.poly(RUST,(114,43),(114,25),(126,25),(126,43))
    for i in range(4):
        a.disc(122+i*5,17-i*4.4,3.4+i,MILK)
    for x in (31,62,92,122):
        a.poly(INK,(x-2,88),(x+17,88),(x+17,102),(x-2,102)); a.poly(GILT,(x,90),(x+15,90),(x+15,101),(x,101)); a.line(INK,1.2,(x+7.5,90),(x+7.5,101))
    for x in (30,120):
        a.poly(INK,(x-2,110),(x+20,110),(x+20,130),(x-2,130)); a.poly(GILT,(x,112),(x+18,112),(x+18,128),(x,128)); a.line(INK,1.4,(x+9,112),(x+9,128)); a.line(INK,1.4,(x,120),(x+18,120))
        for k in (0,1):
            a.poly(RUST,(x-7+k*28,110),(x-2+k*28,110),(x-2+k*28,130),(x-7+k*28,130))
    a.halo(84,113,7)
    a.poly(INK,(70,151),(70,121),(84,113),(98,121),(98,151)); a.poly(RUST,(73,151),(73,123),(84,117),(95,123),(95,151)); a.disc(91,138,1.8,GILT)
    # The pony won't be left out of it.
    a.poly(INK,(57,151),(55,127),(60,119),(67,120),(70,133),(68,151)); a.poly(POP,(58,150),(57,129),(61,122),(65,123),(67,134),(65,150))
    a.disc(61.5,131,1.4,INK); a.poly(MILK,(58,124),(61,118),(66,121),(63,128)); a.poly(INK,(58,121),(58,114),(62,120)); a.poly(INK,(65,121),(68,115),(68,123))
    a.poly(INK,(0,151),(168,149),(168,192),(0,192)); a.line(GILT,2.6,(0,157),(168,155))
    for i in range(6):
        x=41+i*15; c=(MINT,POP,MILK,SEA,GILT,RUST)[i]
        for k in (0,5.6):
            a.poly(c,(x+k,162),(x+k+4,162),(x+k+4,170),(x+k+7,173),(x+k+7,176),(x+k,176))


def town_that_whispers(a):
    # Round houses, socks on a line, and a lake with nobody home in it.
    a.poly(INK,(0,0),(168,0),(168,54),(148,30),(126,44),(104,22),(82,40),(58,20),(36,42),(16,28),(0,50))
    for x,h in ((22,30),(52,24),(110,26),(146,33)):
        a.line(INK,1.4,(x,0),(x,h)); a.disc(x,h+5,6,INK); a.disc(x,h+5,4.4,GILT)
    for x,y,r,c,d in ((30,112,27,POP,SEA),(138,110,29,WINE,MINT),(84,92,20,SEA,HONEY)):
        a.poly(INK,(x-r,y+16),(x-r*.98,y-4),(x-r*.7,y-r*.8),(x,y-r*1.12),(x+r*.7,y-r*.8),(x+r*.98,y-4),(x+r,y+16))
        a.poly(c,(x-r+3,y+14),(x-r*.98+3,y-3),(x-r*.64,y-r*.7),(x,y-r),(x+r*.64,y-r*.7),(x+r*.98-3,y-3),(x+r-3,y+14))
        for i in range(5):
            u=(i-2)*r*.36; a.line(MILK,1,(x+u*.5,y-r*.88),(x+u,y+12))
        a.line(MILK,1,(x-r+4,y-4),(x+r-4,y-4))
        a.disc(x,y+5,9.4,INK); a.disc(x,y+5,7.4,d); a.disc(x+3.4,y+5,1.2,INK)
    a.line(MILK,1.4,(0,62),(48,69),(84,66),(126,70),(168,60))
    for i in range(8):
        x=8+i*20; y=65+(i%3); c=(POP,MINT,GILT,MILK)[i%4]
        a.poly(c,(x,y),(x+6,y),(x+6,y+10),(x+11,y+13),(x+9,y+16),(x,y+15))
    a.poly(INK,(0,128),(168,124),(168,192),(0,192))
    a.poly(PINE,(18,152),(50,138),(116,136),(152,150),(128,172),(44,174))
    for i in range(9):
        x=38+i*12; y=150+(i*7)%14; a.poly(INDIGO,(x-4,y+6),(x,y-6),(x+4,y+6)); a.line(SEA,1,(x-2,y+4),(x,y-3))
    # Two people on tiptoe, and one finger.
    for x,c,s in ((20,GILT,1),(148,RUST,-1)):
        a.poly(INK,(x-9,186),(x-6,160),(x+6,160),(x+9,186)); a.poly(c,(x-6,184),(x-4,163),(x+4,163),(x+6,184))
        a.disc(x,153,7.6,INK); a.disc(x,154,5.6,HONEY); a.poly(MILK,(x-8,151),(x-4,143),(x+4,143),(x+9,137),(x+8,151))
        a.line(INK,3.4,(x+s*5,168),(x+s*8,158)); a.line(HONEY,1.6,(x+s*6,164),(x+s*7,155))
    a.line(GILT,2,(0,180),(168,180))


def the_low_song(a):
    # One enormous eye, only just open, and somebody very small keeping it company.
    a.poly(INK,(0,0),(168,0),(168,150),(150,128),(18,128),(0,150))
    a.poly(WINE,(0,8),(168,8),(168,140),(148,122),(20,122),(0,140))
    a.poly(RUST,(6,20),(50,12),(118,12),(162,20),(158,62),(128,34),(84,26),(40,34),(10,62))
    for i in range(18):
        x=8+(i*31)%154; y=18+(i*17)%96
        if abs(x-84)>62 or y<34: a.line(GILT,1.6,(x,y),(x+4,y+10))
    a.poly(INK,(12,78),(40,54),(84,45),(128,54),(156,78),(128,97),(84,104),(40,97))
    a.poly(GILT,(21,78),(44,60),(84,52),(124,60),(147,78),(124,91),(84,97),(44,91))
    a.poly(MILK,(40,75),(60,62),(84,58),(84,66),(62,70),(48,80))
    a.poly(INK,(84,52),(95,75),(84,97),(73,75)); a.disc(89,66,3,MILK)
    for i in range(9):
        x=20+i*16; y=96+9*(1-((i-4)/4)**2)
        for j in range(3): a.poly(INK if j%2 else PINE,(x-6+j,y+j*7),(x+6-j,y+j*7),(x,y+12+j*7))
    for i in range(9):
        x=20+i*16; y=60-12*(1-((i-4)/4)**2)
        a.line(INK,2.6,(x,y),(x+(i-4)*1.3,y-12))
    a.poly(INK,(0,140),(168,140),(168,192),(0,192))
    # Two people in a circle of lamplight. Three notes, going up.
    a.disc(84,170,31,INDIGO)
    for x,c,h in ((70,SEA,WINE),(98,POP,MILK)):
        a.poly(INK,(x-13,190),(x-7,168),(x+7,168),(x+13,190)); a.poly(c,(x-10,189),(x-4,171),(x+4,171),(x+10,189))
        a.disc(x,162,7.4,INK); a.disc(x,163,5.4,HONEY); a.poly(h,(x-7,161),(x-5,154),(x+5,154),(x+7,161))
    for i,(x,y) in enumerate(((58,140),(52,126),(60,112))):
        a.disc(x,y,3.4,MINT); a.line(MINT,1.4,(x+3,y),(x+3,y-11)); a.line(MINT,1.6,(x+3,y-11),(x+8,y-8))


def afraid_of_the_dark(a):
    # A very large shadow, and the very small lamp it wanted.
    a.halo(84,150,9)
    a.poly(INK,(0,0),(168,0),(168,192),(126,192),(140,120),(120,66),(84,46),(48,66),(28,120),(42,192),(0,192))
    a.poly(INDIGO,(16,150),(10,96),(26,52),(44,26),(54,40),(84,28),(114,40),(124,26),(142,52),(158,96),(152,150),(134,132),(118,146),(102,130),(84,142),(66,130),(50,146),(34,132))
    for k in (-1,1):
        a.disc(84+k*21,76,11,INK); a.disc(84+k*21,76,9,MILK); a.disc(84+k*18,80,4.6,INK); a.disc(84+k*16.6,78,1.5,MILK)
        a.line(INK,3.6,(84+k*10,57),(84+k*34,63))  # Worried eyebrows
        a.poly(INDIGO,(84+k*68,106),(84+k*58,128),(84+k*28,144),(84+k*22,137),(84+k*46,118))
        for j in range(3): a.line(INK,2,(84+k*(24+j*4),142-j),(84+k*(20+j*4),136-j))
    a.line(INK,3,(76,101),(84,97),(92,101))
    for x,y in ((40,98),(56,116),(112,114),(130,96),(84,120)):
        a.disc(x,y,2.6,POP); a.disc(x,y,1.2,MILK)
    for s in (-1,1):  # It's only this one that is real. The others have no lamps in them.
        x=84+s*66; a.poly(INDIGO,(x-13,44),(x-10,16),(x,8),(x+10,16),(x+13,44)); a.disc(x-4,24,2.4,WINE); a.disc(x+4,24,2.4,WINE)
    a.poly(INK,(74,166),(74,142),(84,134),(94,142),(94,166)); a.poly(GILT,(77,163),(77,144),(91,144),(91,163)); a.poly(MILK,(81,163),(84,147),(87,163))
    a.line(GILT,1.6,(78,136),(84,128),(90,136))
    a.poly(INK,(0,168),(168,166),(168,192),(0,192)); a.line(GILT,2.2,(0,172),(168,170))
    a.poly(INK,(106,190),(109,172),(121,172),(124,190)); a.poly(MINT,(109,189),(111,175),(119,175),(121,189)); a.disc(115,166,6.6,INK); a.disc(114,167,4.8,HONEY); a.poly(POP,(108,165),(110,158),(120,158),(122,165))
    a.line(INK,3.6,(110,176),(97,164)); a.line(MINT,1.8,(110,176),(97,164))


def the_sea_gives_it_back(a):
    # Five bits of a very old window, and somebody with a bucket.
    a.halo(126,44,9); a.disc(126,44,15,INK); a.disc(126,44,12,GILT)
    for k in range(5):
        y=74+k*11; a.poly((SEA,INK,SEA,MINT,SEA)[k],*[(x,y+4*((x//21+k)%2)) for x in range(0,169,21)],(168,y+13),(0,y+13))
    a.line(MILK,1.8,(0,128),(30,122),(62,129),(98,122),(134,129),(168,123))
    a.poly(HONEY,(0,132),(50,126),(112,131),(168,126),(168,192),(0,192)); a.line(INK,2.2,(0,132),(50,126),(112,131),(168,126))
    for x,y,r,c in ((22,150,8,SEA),(48,170,7,MILK),(78,152,9,MINT),(112,174,8,GILT),(142,152,8,POP)):
        a.poly(INK,(x-r-2,y+2),(x-r*.4,y-r-2),(x+r+2,y-r*.3),(x+r*.6,y+r+1)); a.poly(c,(x-r+1,y+1),(x-r*.4+1,y-r+1),(x+r-1,y-r*.3),(x+r*.5,y+r-2)); a.line(MILK,1,(x-r*.4,y-r*.4),(x+r*.4,y-r*.5))
    # A shell as big as the person blowing it.
    a.line(INK,6,(50,132),(50,96)); a.line(RUST,3,(50,132),(50,96))
    for r,c in ((21,INK),(18,HONEY),(13,INK),(11,POP),(6,INK),(4.4,MILK)): a.disc(50+(21-r)*.3,82,r,c)
    a.poly(INK,(28,72),(6,62),(8,96),(30,92)); a.poly(POP,(26,75),(10,67),(12,91),(27,89))
    a.poly(INK,(74,132),(79,104),(95,104),(100,132)); a.poly(PINE,(78,130),(82,107),(92,107),(96,130)); a.disc(86,96,8.6,INK); a.disc(86,97,6.4,HONEY); a.poly(WINE,(77,95),(80,86),(93,86),(96,95))
    a.line(INK,4,(80,112),(70,92)); a.line(PINE,2,(80,112),(70,92))
    for x,y in ((18,30),(46,18),(82,34)): a.line(MILK,2.2,(x-9,y-4),(x-3,y),(x+3,y-5),(x+10,y-1))


def the_small_chair(a):
    # Five neighbors, budged up a bit. The empty one is for whoever is next.
    a.poly(INDIGO,(8,14),(160,14),(160,150),(8,150)); a.halo(84,38,10); a.disc(84,38,13,INK); a.disc(84,38,10.4,GILT)
    for i,c in enumerate((SEA,MILK,MINT,GILT,POP)):
        x=24+i*24
        a.poly(INK,(x-10,132),(x-10,72),(x+10,72),(x+10,132)); a.poly(RUST,(x-8,130),(x-8,75),(x+8,75),(x+8,130))
        a.poly(INK,(x-9,124),(x-6,92),(x+6,92),(x+9,124)); a.poly(c,(x-7,124),(x-4,95),(x+4,95),(x+7,124))
        a.disc(x,85,7,INK); a.disc(x,86,5,HONEY if i%2 else RUST); a.poly((INK,WINE,MILK,INK,WINE)[i],(x-6,84),(x-4,78),(x+4,78),(x+6,84))
    a.poly(INK,(6,120),(136,120),(136,134),(6,134)); a.poly(HONEY,(8,122),(134,122),(134,131),(8,131))
    for x in (16,124): a.line(INK,5,(x,134),(x,168)); a.line(HONEY,2.4,(x,134),(x,167))
    a.poly(INK,(52,121),(56,111),(90,111),(94,121)); a.poly(GILT,(55,119),(59,113),(87,113),(91,119))
    for k in range(3): a.line(MILK,1.4,(64+k*9,108),(67+k*9,103),(63+k*9,98))
    # Small, and scrubbed, and nobody in it.
    a.halo(152,130,7)
    a.poly(INK,(141,164),(141,112),(163,112),(163,164),(158,164),(158,146),(146,146),(146,164)); a.poly(GILT,(144,142),(144,115),(160,115),(160,142)); a.poly(INDIGO,(147,134),(147,119),(157,119),(157,134)); a.line(GILT,2.4,(143.4,143),(143.4,162)); a.line(GILT,2.4,(160.6,143),(160.6,162))
    a.line(GILT,2.2,(0,172),(168,172)); a.poly(INK,(0,174),(168,174),(168,192),(0,192))
    for i in range(9): a.poly((SEA,MILK,MINT,GILT,POP)[i%5],(4+i*19,184),(12+i*19,178),(20+i*19,184),(12+i*19,190))


def nice_to_look_at(a):
    # A very grand mirror, and the first kind word it ever had.
    for x in (10,146):
        a.poly(INK,(x,20),(x+14,14),(x+14,110),(x,116)); a.poly(SEA,(x+3,26),(x+11,22),(x+11,104),(x+3,108)); a.line(MILK,1.2,(x+4,74),(x+10,40))
    for k in (-1,0,1):
        a.poly(INK,(84+k*20-9,34+abs(k)*6),(84+k*28,4+abs(k)*9),(84+k*31+4,8+abs(k)*9),(84+k*20+9,34+abs(k)*6)); a.poly(GILT,(84+k*20-5,32+abs(k)*6),(84+k*28,9+abs(k)*9),(84+k*20+5,32+abs(k)*6))
    pts=[(84+44*__import__('math').sin(i*.3142),88+60*__import__('math').cos(i*.3142)) for i in range(20)]
    for r,c in ((1,INK),(.94,GILT),(.8,INK),(.76,MILK)): a.poly(c,*[(84+(x-84)*r,88+(y-88)*r) for x,y in pts])
    a.poly(SEA,(58,108),(92,46),(104,52),(66,124))
    for k in (-1,1):
        a.line(INK,2.6,(84+k*22,82),(84+k*15,75),(84+k*8,82)); a.disc(84+k*23,95,5,POP)
        a.poly(INK,(84+k*18,142),(84+k*34,166),(84+k*46,166),(84+k*46,158),(84+k*28,140)); a.line(GILT,2.4,(84+k*24,144),(84+k*36,162))
        a.line(INK,7,(84+k*42,92),(84+k*60,112)); a.line(GILT,3.4,(84+k*42,92),(84+k*60,112)); a.disc(84+k*61,113,5,INK); a.disc(84+k*61,113,3.2,GILT)
    a.line(INK,2.8,(72,104),(78,111),(90,111),(96,104))
    a.poly(INK,(0,170),(168,166),(168,192),(0,192)); a.line(GILT,2,(0,173),(168,169))
    a.poly(INK,(22,190),(26,162),(40,162),(44,190)); a.poly(POP,(25,189),(29,165),(37,165),(41,189)); a.disc(33,154,8,INK); a.disc(33,155,6,HONEY); a.poly(WINE,(25,153),(28,144),(39,144),(42,153))
    a.line(INK,4,(39,170),(52,158)); a.line(POP,2,(39,170),(52,158))
    a.disc(58,142,2.6,POP); a.disc(63,142,2.6,POP); a.poly(POP,(55.8,143),(65.2,143),(60.5,149))


def big_copper(a):
    # A pot forty suppers wide. Its lid is a long way from home.
    for i in range(6):
        a.poly(INK,(i*34-12,0),(i*34+20,0),(i*34+16,18+5*(i%2)),(i*34-8,18+5*(i%2)))
    for k in (-1,1):
        for j in range(2):
            x=84+k*70; y=122-j*34
            a.disc(x,y,19,INK); a.disc(x,y,16,HONEY); a.disc(x,y,11.5,INK); a.disc(x,y,9.6,RUST)
    for i in range(4):
        a.disc(60+i*17,40-6*(i%2),8+2*(i%2),MILK);
    a.poly(INK,(36,62),(132,62),(142,94),(130,132),(110,146),(58,146),(38,132),(26,94))
    a.poly(RUST,(40,66),(128,66),(138,94),(126,129),(108,142),(60,142),(42,129),(30,94))
    a.poly(HONEY,(40,66),(76,66),(68,92),(70,128),(80,142),(60,142),(42,129),(30,94))
    a.poly(INK,(32,56),(136,56),(136,70),(32,70)); a.poly(GILT,(35,59),(133,59),(133,67),(35,67))
    for k in (-1,1):
        a.disc(84+k*21,94,13,INK); a.disc(84+k*21,94,10.4,GILT); a.disc(84+k*18,97,4.6,INK)
        a.line(INK,5,(84+k*7,86),(84+k*36,74))
        a.line(INK,8,(84+k*54,90),(84+k*70,108)); a.line(SEA,4,(84+k*54,90),(84+k*70,108))
        a.poly(INK,(84+k*30,142),(84+k*42,140),(84+k*46,156),(84+k*32,156))
    a.line(INK,4,(68,121),(76,117),(84,121),(92,117),(100,121))
    a.poly(INK,(0,154),(168,152),(168,192),(0,192)); a.line(GILT,3,(0,160),(168,158))
    # The lid, on its way out, and someone who knows when to step aside.
    for i in range(3):
        a.line(MINT,1.6,(96-i*9,170+i*2),(118-i*4,163+i*2))
    a.poly(INK,(114,170),(124,154),(146,151),(160,162),(154,172),(130,177)); a.poly(POP,(118,169),(126,157),(145,154),(156,162),(151,169),(130,174)); a.disc(137,152,4.6,INK); a.disc(137,152,3,GILT)
    a.poly(INK,(24,186),(27,163),(40,163),(46,186)); a.poly(SEA,(27,185),(30,166),(38,166),(42,185)); a.disc(34,157,8,INK); a.disc(34,158,5.8,HONEY); a.poly(WINE,(26,157),(27,147),(40,147),(43,156))
    a.line(MILK,2.4,(43,172),(56,163)); a.line(INK,1.2,(42,175),(48,170))


def warm_walls(a):
    # A town inside a mountain. The snow stays outside and the washing gets dry.
    a.poly(INK,(0,0),(168,0),(168,70),(150,40),(120,24),(84,18),(48,24),(18,40),(0,70))
    a.poly(MILK,(0,0),(168,0),(168,30),(130,12),(84,6),(38,12),(0,30))
    for i in range(7): a.disc(12+i*24,9+(i*7)%8,1.7,INDIGO)
    a.poly(INK,(62,150),(62,82),(74,66),(74,34),(94,34),(94,66),(106,82),(106,150))
    a.poly(RUST,(66,146),(66,84),(77,69),(77,38),(91,38),(91,69),(102,84),(102,146))
    a.poly(INK,(70,146),(70,116),(76,104),(92,104),(98,116),(98,146))
    a.flare(84,130,POP,17); a.poly(HONEY,(74,146),(80,118),(86,130),(92,112),(95,146)); a.poly(MILK,(80,146),(85,130),(90,146))
    for k,(x,c) in enumerate(((6,POP),(116,SEA))):
        a.poly(INK,(x,150),(x,98),(x+23,78),(x+46,98),(x+46,150)); a.poly(c,(x+4,97),(x+23,82),(x+42,97)); a.poly(HONEY,(x+4,146),(x+4,101),(x+42,101),(x+42,146))
        a.poly(INK,(x+8,146),(x+8,120),(x+20,120),(x+20,146)); a.poly(MILK,(x+26,112),(x+38,112),(x+38,126),(x+26,126)); a.line(INK,1.6,(x+32,112),(x+32,126))
    a.line(MILK,1.6,(29,72),(84,64),(139,72))
    for i in range(6):
        x=38+i*18; a.poly((POP,MILK,SEA)[i%3],(x,69-(2 if 1<i<4 else 0)),(x+11,69-(2 if 1<i<4 else 0)),(x+10,83),(x+1,83))
    a.poly(INK,(0,150),(168,150),(168,192),(0,192)); a.line(GILT,2,(0,156),(168,156))
    # Somebody at the anvil, and somebody who has come in out of the snow.
    a.poly(INK,(70,168),(98,168),(92,176),(96,186),(72,186),(76,176)); a.poly(MINT,(73,170),(95,170),(90,175),(78,175))
    for x,c,h in ((52,RUST,HONEY),(118,SEA,WINE)):
        a.poly(INK,(x-10,190),(x-7,166),(x+7,166),(x+10,190)); a.poly(c,(x-7,189),(x-4,169),(x+4,169),(x+7,189)); a.disc(x,159,8,INK); a.disc(x,160,5.8,HONEY); a.poly(h if h!=HONEY else INK,(x-8,159),(x-6,150),(x+6,150),(x+8,159))
    a.line(INK,5,(58,172),(74,160)); a.poly(INK,(68,152),(80,158),(77,165),(65,159)); a.flare(84,167,GILT,7)


def what_the_cup_heard(a):
    # A tin cup against something that is not a wall.
    a.poly(INK,(168,0),(168,192),(74,192),(66,160),(74,122),(64,88),(72,48),(60,0))
    a.poly(RUST,(168,0),(168,192),(80,192),(72,160),(80,122),(70,88),(78,48),(66,0))
    a.poly(HONEY,(168,14),(168,176),(110,170),(98,130),(104,92),(96,54),(112,20))
    for i in range(16):
        x=84+(i*29)%76; y=14+(i*43)%164; a.line(GILT,2,(x,y),(x-7,y+9))
    # One shut eye, as long as a boat, with lashes like fir trees.
    a.line(INK,6,(104,84),(122,96),(142,98),(166,88))
    for i in range(6):
        x=108+i*10; y=88+(8 if 1<=i<=4 else 3); a.line(INK,3,(x,y),(x-4+i,y+15))
    # In, and out.
    for i in range(4):
        r=13+i*9; a.line(MINT,2.4,*[(66-r*cos(t/5),104+r*sin(t/5)) for t in range(-4,5)])
    a.poly(INK,(50,92),(72,86),(72,122),(50,116)); a.poly(MILK,(53,95),(69,90),(69,118),(53,113)); a.line(INK,2,(57,95),(57,113))
    # Shale, holding very still.
    a.poly(INK,(4,192),(10,136),(28,124),(46,136),(54,192)); a.poly(SEA,(9,190),(14,139),(28,129),(42,139),(48,190))
    a.disc(32,106,17,INK); a.disc(32,107,14,HONEY); a.poly(MILK,(15,104),(17,90),(32,86),(46,92),(48,100),(32,97))
    a.line(INK,2.4,(34,107),(42,107)); a.line(INK,2,(35,115),(41,114)); a.line(INK,8,(38,138),(56,112)); a.line(SEA,4,(38,138),(56,112))
    a.poly(INK,(4,176),(24,170),(24,192),(4,192)); a.poly(POP,(7,178),(21,174),(21,190),(7,190))


def still_digging(a):
    # Told to dig until word came. Nobody sent any.
    a.flare(84,92,RUST,64)
    a.poly(INK,(0,0),(168,0),(168,46),(140,20),(110,32),(84,18),(54,34),(26,20),(0,46))
    for k in (-1,1):
        a.poly(INK,(84+k*24,136),(84+k*46,136),(84+k*52,172),(84+k*18,172)); a.poly(WINE,(84+k*27,140),(84+k*42,140),(84+k*46,168),(84+k*23,168))
    a.poly(INK,(40,72),(128,72),(138,104),(122,144),(46,144),(30,104)); a.poly(PINE,(44,76),(124,76),(133,104),(118,140),(50,140),(35,104))
    a.poly(INK,(32,96),(136,96),(134,106),(34,106)); a.poly(GILT,(35,98),(133,98),(131,103),(37,103))
    a.disc(84,122,18,INK); a.disc(84,122,14,POP); a.disc(84,122,9,GILT)
    for i in range(3): a.line(INK,3,(76+i*8,106),(76+i*8,138))
    a.poly(INK,(62,74),(64,42),(76,34),(92,34),(104,42),(106,74)); a.poly(HONEY,(66,72),(68,45),(78,38),(90,38),(100,45),(102,72))
    for k in (-1,1): a.disc(84+k*10,56,6,INK); a.disc(84+k*10,56,4,MILK)
    a.line(INK,3,(76,67),(92,67)); a.disc(84,29,5,INK); a.disc(84,29,3.4,GILT)
    # A hammer one side and a drill the other. It was never given hands.
    a.line(INK,13,(36,84),(16,108)); a.line(WINE,7,(36,84),(16,108)); a.poly(INK,(0,104),(32,104),(32,130),(0,130)); a.poly(RUST,(3,107),(29,107),(29,127),(3,127))
    a.line(INK,13,(132,84),(148,104)); a.line(WINE,7,(132,84),(148,104)); a.poly(INK,(134,104),(166,104),(150,152)); a.poly(GILT,(139,107),(161,107),(150,144))
    for i in range(3): a.line(INK,2.4,(140+i*3,114+i*9),(160-i*4,110+i*9))
    a.poly(INK,(0,170),(168,166),(168,192),(0,192)); a.line(GILT,2.6,(0,176),(168,172))
    a.poly(INK,(72,192),(75,176),(89,176),(92,192)); a.poly(SEA,(75,191),(78,178),(86,178),(89,191)); a.disc(82,171,7,INK); a.disc(82,172,5,HONEY); a.poly(WINE,(75,171),(76,163),(88,163),(89,171))


def one_lit_window(a):
    # A whole town with its shutters shut, and one that isn't. Under a lid.
    a.poly(INK,(0,0),(168,0),(168,26),(84,44),(0,26)); a.poly(WINE,(0,0),(168,0),(168,19),(84,36),(0,19)); a.line(GILT,2.4,(0,24),(84,42),(168,24))
    for i in range(7): a.line(HONEY,1,(12+i*24,0),(36+i*16,30+4*(i%2)))
    for x,h,c in ((4,86,SEA),(40,64,PINE),(118,72,SEA)):
        w=46 if x==118 else 34
        a.poly(INK,(x,168),(x,h),(x+w/2,h-26),(x+w,h),(x+w,168)); a.poly(c,(x+3,168),(x+3,h+2),(x+w-3,h+2),(x+w-3,168)); a.poly(RUST,(x+3,h),(x+w/2,h-21),(x+w-3,h))
        for y in (h+14,h+44):
            for k in range(2):
                q=x+8+k*(w-24); a.poly(INK,(q,y),(q+9,y),(q+9,y+17),(q,y+17)); a.line(GILT,1,(q+4.5,y+1),(q+4.5,y+16))
    a.halo(94,82,15)
    a.poly(INK,(72,168),(72,52),(94,26),(118,52),(118,168)); a.poly(WINE,(75,168),(75,54),(115,54),(115,168)); a.poly(RUST,(75,52),(94,31),(114,52))
    a.poly(INK,(80,66),(110,66),(110,100),(80,100)); a.poly(MILK,(83,69),(107,69),(107,97),(83,97)); a.line(INK,2,(95,69),(95,97)); a.line(INK,2,(83,83),(107,83))
    for x in (74,111): a.poly(INK,(x-1,65),(x+7,65),(x+7,101),(x-1,101)); a.poly(HONEY,(x+1,67),(x+5,67),(x+5,99),(x+1,99))
    # Somebody small has just come up from the sea.
    a.poly(GILT,(66,168),(84,104),(106,104),(126,168)); a.poly(INK,(0,168),(168,166),(168,192),(0,192)); a.line(GILT,1.8,(0,170),(168,168))
    a.poly(INK,(82,188),(87,154),(103,154),(108,188)); a.poly(POP,(86,186),(90,157),(100,157),(104,186)); a.disc(95,146,8.6,INK); a.disc(95,147,6.2,HONEY); a.poly(WINE,(86,145),(89,136),(101,136),(104,145))
    a.line(INK,5,(101,160),(114,148)); a.line(POP,2.4,(101,160),(113,149)); a.poly(MILK,(110,140),(123,138),(124,147),(111,149)); a.line(INK,1.2,(110,140),(118,145),(123,138))


def the_same_cough(a):
    # One gold horn, going round and round. Nobody is on the other end of it.
    for x in (0,20,40,128,148): a.poly(INK,(x,0),(x+20,0),(x+17,138),(x+3,138)); a.poly(WINE if x%40 else RUST,(x+3,0),(x+17,0),(x+14,134),(x+6,134))
    for r,c in ((60,INK),(57,HONEY),(47,INK),(44,GILT),(33,INK),(30,HONEY),(20,INK),(17,GILT),(8,INK)): a.disc(84,72,r,c)
    a.poly(INK,(74,122),(94,122),(98,168),(70,168)); a.poly(GILT,(78,124),(90,124),(93,166),(75,166))
    for k in range(3): # The same three words, the same three times
        y=62+k*10; a.line(MILK,2.2,(58+k*3,y),(66,y-3),(74,y),(82,y-3),(90,y),(98,y-3),(108-k*3,y))
    a.poly(INK,(0,166),(168,162),(168,192),(0,192)); a.line(GILT,2,(0,169),(168,165))
    # Two listeners. One has a letter, and one has just put on their glasses.
    for x,c,h in ((30,POP,HONEY),(138,SEA,RUST)):
        a.poly(INK,(x-14,190),(x-9,150),(x+9,150),(x+14,190)); a.poly(c,(x-10,188),(x-6,153),(x+6,153),(x+10,188)); a.disc(x,141,9.4,INK); a.disc(x,142,7,h)
    a.poly(WINE,(20,140),(23,131),(37,131),(40,140)); a.poly(MILK,(129,137),(132,130),(145,130),(147,137))
    for x in (134,142): a.disc(x,143,3.4,INK); a.disc(x,143,2.1,MILK)
    a.poly(INK,(108,160),(128,156),(130,172),(110,176)); a.poly(MILK,(110,162),(126,158.6),(128,170),(112,173.4)); a.line(POP,2,(114,166),(123,164))


def behind_the_curtain(a):
    # All that gold, and then a coat, a cup and somebody's ordinary chair.
    a.poly(GILT,(66,0),(102,0),(140,176),(28,176)); a.poly(MILK,(76,0),(92,0),(116,176),(52,176))
    for i in range(9):
        t=3.1416*i/8; c,s_=__import__('math').cos(t),__import__('math').sin(t)
        a.poly(INK,(84+26*c-5*s_,52-26*s_-5*c),(84+60*c,52-50*s_),(84+26*c+5*s_,52-26*s_+5*c)); a.poly(HONEY,(84+27*c-3*s_,52-27*s_-3*c),(84+54*c,52-45*s_),(84+27*c+3*s_,52-27*s_+3*c))
    a.poly(INK,(40,168),(40,44),(128,44),(128,168)); a.poly(HONEY,(44,166),(44,48),(124,48),(124,166)); a.poly(INK,(54,166),(54,58),(114,58),(114,166)); a.poly(INDIGO,(57,166),(57,61),(111,61),(111,166))
    for x in (34,120): a.poly(INK,(x,118),(x+14,118),(x+14,168),(x,168)); a.poly(GILT,(x+3,121),(x+11,121),(x+11,166),(x+3,166)); a.disc(x+7,115,8.6,INK); a.disc(x+7,115,6,GILT)
    a.halo(84,120,14)
    for x in (67,97): a.poly(INK,(x-1,78),(x+6,78),(x+6,166),(x-1,166)); a.poly(RUST,(x+1,80),(x+4,80),(x+4,164),(x+1,164))
    for y in (86,100): a.poly(INK,(67,y-1),(102,y-1),(102,y+8),(67,y+8)); a.poly(RUST,(69,y+1),(100,y+1),(100,y+6),(69,y+6))
    a.poly(INK,(60,130),(109,130),(112,143),(57,143)); a.poly(RUST,(63,132),(106,132),(108,140),(60,140))
    a.poly(INK,(65,132),(68,116),(101,116),(104,132)); a.poly(SEA,(68,130),(71,119),(98,119),(101,130)); a.line(MILK,1.4,(70,125),(100,125)); a.poly(MILK,(78,112),(92,110),(93,118),(79,120)); a.line(INK,1,(81,114.6),(90,113.4))
    a.poly(INK,(121,99),(133,99),(131,112),(123,112)); a.poly(MILK,(123.4,101),(130.6,101),(129.4,110),(124.6,110))
    for k,x in ((-1,0),(1,168)):
        a.poly(INK,(x,20),(x-k*24,30),(x-k*14,120),(x-k*30,176),(x,176)); a.poly(WINE,(x,24),(x-k*20,33),(x-k*11,120),(x-k*25,174),(x,174)); a.line(POP,1.6,(x-k*10,34),(x-k*5,120),(x-k*12,172))
    a.poly(INK,(0,174),(168,174),(168,192),(0,192)); a.line(GILT,2,(0,176),(168,176))


def five_chairs(a):
    # The table from above. Five marks, five chairs, and one little place left.
    m=__import__('math')
    for r,c in ((78,INK),(75,WINE)): a.disc(84,96,r,c)
    for i in range(6):
        t=3.14159*(i/3+.5); x,y=84+62*m.cos(t),96+62*m.sin(t); small=i==0; r=9 if small else 14
        a.disc(x,y,r+2.6,INK); a.disc(x,y,r,MILK if small else (SEA,MILK,PINE,HONEY,POP)[i-1])
        if not small: a.disc(x,y,r-6,INK); a.disc(x,y,r-8,GILT)
    a.disc(84,96,45,INK); a.disc(84,96,42,RUST); a.disc(84,96,37,INK); a.disc(84,96,35,GILT); a.disc(84,96,16,RUST); a.disc(84,96,13.5,GILT)
    for i in range(6):
        t=3.14159*(i/3+.5); x,y=84+27*m.cos(t),96+27*m.sin(t); a.disc(x,y,5.4 if i else 4,INK); a.disc(x,y,3.6 if i else 2.6,MILK if not i else HONEY)
    a.halo(84,158,11)


def he_got_up(a):
    # Not much left of him but the morning.
    m=__import__('math')
    for i in range(13):
        t=3.14159*i/12; a.poly(HONEY if i%2 else GILT,(84+12*m.cos(t-.06),92-12*m.sin(t-.06)),(84+118*m.cos(t-.08),92-118*m.sin(t-.08)),(84+118*m.cos(t+.08),92-118*m.sin(t+.08)),(84+12*m.cos(t+.06),92-12*m.sin(t+.06)))
    a.poly(INK,(56,166),(64,104),(74,90),(94,90),(104,104),(112,166)); a.poly(HONEY,(60,164),(68,106),(76,94),(92,94),(100,106),(108,164))
    a.disc(84,76,17.5,INK); a.disc(84,76,14.6,MILK); a.poly(MILK,(74,84),(94,84),(84,106)); a.line(INK,1.8,(76,75),(81,76)); a.line(INK,1.8,(87,76),(92,75)); a.line(INK,1.4,(79,83),(84,85),(89,83))
    for x,s in ((62,-1),(106,1)): a.line(INK,8,(x+s*2,112),(x+s*18,92)); a.line(HONEY,4.6,(x+s*2,112),(x+s*17,93))
    a.poly(INK,(0,164),(168,160),(168,192),(0,192)); a.line(GILT,2,(0,167),(168,163))
    # The small chair, and a coat folded over the back.
    for x in (122,146): a.line(INK,6,(x,176),(x,128)); a.line(RUST,3,(x,175),(x,130))
    for y in (134,144): a.line(INK,6,(122,y),(146,y)); a.line(RUST,3,(122,y),(146,y))
    a.poly(INK,(116,156),(152,156),(152,163),(116,163)); a.poly(RUST,(118,157.6),(150,157.6),(150,161),(118,161)); a.poly(INK,(118,126),(150,126),(148,146),(120,146)); a.poly(SEA,(121,129),(147,129),(145,143),(123,143))


def shared_dawn(a):
    # Five roads, one sun, and somebody with a shovel.
    m=__import__('math')
    a.disc(84,64,34,INK); a.disc(84,64,31,HONEY); a.disc(84,64,20,MILK)
    for i in range(5):
        x=16+34*i; a.line(INK,6,(84+(x-84)*.32,90),(x,134)); a.line(GILT,3,(84+(x-84)*.32,90),(x,134))
        c=(SEA,MILK,PINE,HONEY,POP)[i]; a.poly(INK,(x-14,164),(x-14,142),(x,128),(x+14,142),(x+14,164)); a.poly(c,(x-11,162),(x-11,143),(x,132),(x+11,143),(x+11,162)); a.poly(INK,(x-4,162),(x-4,150),(x+4,150),(x+4,162)); a.poly(MILK,(x-2.4,162),(x-2.4,152),(x+2.4,152),(x+2.4,162))
    a.poly(INK,(0,162),(168,162),(168,192),(0,192)); a.poly(MILK,(0,166),(40,170),(90,165),(168,171),(168,177),(0,177))
    a.poly(INK,(92,190),(95,172),(107,172),(110,190)); a.poly(POP,(95,190),(97,175),(105,175),(107,190)); a.disc(101,167,6.4,INK); a.disc(101,167.6,4.4,HONEY); a.line(INK,4,(106,177),(124,186)); a.line(GILT,2,(106,177),(123,185)); a.poly(INK,(120,180),(131,183),(127,191),(117,189))


def returned_hours(a):
    # Every borrowed morning, on its way home.
    m=__import__('math')
    a.poly(INK,(50,168),(56,110),(112,110),(118,168)); a.poly(WINE,(54,168),(60,113),(108,113),(114,168)); a.disc(84,110,27,INK); a.disc(84,110,23,GILT)
    for i,(x,y,r) in enumerate(((84,82,15),(48,66,12),(122,60,12),(24,36,10),(84,34,11),(146,28,10))):
        a.halo(x,y,r*.62); a.disc(x,y,r,INK); a.disc(x,y,r-2.6,HONEY); a.disc(x,y,r-6.6,MILK)
        for k in (-1,1): a.poly(INK,(x+k*r,y-2),(x+k*(r+15),y-13),(x+k*(r+8),y+4)); a.poly(MILK,(x+k*r,y-1),(x+k*(r+11),y-9.6),(x+k*(r+6),y+2))
    a.poly(INK,(0,164),(168,164),(168,192),(0,192)); a.poly(MILK,(0,168),(60,171),(168,167),(168,175),(0,175))
    for x,c in ((26,SEA),(142,POP)): a.poly(INK,(x-9,190),(x-6,160),(x+6,160),(x+9,190)); a.poly(c,(x-6,190),(x-3.6,163),(x+3.6,163),(x+6,190)); a.disc(x,153,7,INK); a.disc(x,153.6,5,HONEY); a.line(INK,4,(x+3,166),(x+(13 if x<84 else -13),150))


def same_road(a):
    # The same small person, going the same way. Eight lights, all different heights.
    m=__import__('math')
    a.disc(84,150,74,INK); a.disc(84,150,71,POP); a.disc(84,150,54,HONEY); a.disc(84,150,36,MILK)
    a.poly(INK,(0,136),(40,124),(84,132),(128,122),(168,134),(168,192),(0,192)); a.poly(PINE,(0,140),(40,128),(84,136),(128,126),(168,138),(168,192),(0,192))
    a.poly(INK,(74,133),(94,133),(124,192),(44,192)); a.poly(GILT,(77,135),(91,135),(117,192),(51,192))
    for i,(x,y) in enumerate(((20,104),(40,70),(26,38),(62,22),(106,24),(140,40),(128,74),(148,106))):
        a.halo(x,y,9); a.poly(INK,(x-6,y+8),(x-8,y-4),(x,y-12),(x+8,y-4),(x+6,y+8)); a.poly(HONEY,(x-3.6,y+5.6),(x-5.2,y-3),(x+5.2,y-3),(x+3.6,y+5.6)); a.disc(x,y+1,2.4,MILK)
    a.poly(INK,(68,176),(75,142),(93,142),(100,176)); a.poly(WINE,(71.6,174),(77.6,145),(90.4,145),(96.4,174)); a.disc(84,134,10,INK); a.disc(84,135,7.4,RUST)
    for i in range(4): a.disc(80+8*(i%2),154+10*(i//2),2,HONEY)
    a.line(INK,5,(76,176),(75,185)); a.line(INK,5,(92,176),(94,184))
    a.poly(INK,(93,150),(108,158),(105,162),(92,156)); a.line(MILK,1.8,(107,158),(112,140))


def untied_rope(a):
    # Dong.
    m=__import__('math')
    for r in (92,76,60): a.disc(84,70,r,INK); a.disc(84,70,r-2,INDIGO if r%8 else WINE)
    a.poly(INK,(38,8),(130,8),(130,18),(38,18)); a.poly(RUST,(41,10),(127,10),(127,16),(41,16))
    a.poly(INK,(72,16),(96,16),(108,44),(118,86),(130,100),(38,100),(50,86),(60,44)); a.poly(HONEY,(75,19),(93,19),(104,45),(114,86),(123,97),(45,97),(54,86),(64,45)); a.poly(MILK,(76,22),(82,22),(70,52),(63,88),(56,92),(68,46)); a.line(RUST,2.6,(50,88),(118,88))
    a.disc(84,104,9,INK); a.disc(84,104,6.4,GILT)
    a.line(INK,6,(84,110),(98,140),(90,164)); a.line(GILT,3,(84,110),(98,140),(90,164))
    a.poly(INK,(0,176),(168,172),(168,192),(0,192)); a.line(GILT,2,(0,179),(168,175))
    a.poly(INK,(62,186),(68,154),(84,154),(88,186)); a.poly(POP,(66,184),(71,157),(81,157),(84,184)); a.disc(76,146,9,INK); a.disc(76,147,6.6,HONEY); a.poly(WINE,(66,145),(69,135),(83,135),(86,144)); a.line(INK,5,(81,160),(92,152)); a.line(POP,2.4,(81,160),(91,153))
    for k,x in ((-1,18),(1,150)): # And the end of somebody's very neat bow
        for j in range(3): a.line(MILK,1.8,(x,58+j*16),(x+k*9,54+j*18))


def gap_in_the_stars(a):
    # A dragon, looking at the one bit of the night with nothing in it.
    a.stars()
    a.disc(96,46,40,INK); a.disc(96,46,37,INDIGO)
    a.poly(INK,(0,150),(38,128),(74,146),(120,122),(168,140),(168,192),(0,192)); a.poly(MILK,(0,155),(38,133),(74,151),(120,127),(168,145),(168,192),(0,192)); a.poly(MINT,(0,176),(60,164),(168,180),(168,192),(0,192))
    a.line(INK,7,(134,172),(134,84)); a.line(RUST,3.6,(134,170),(134,87)); a.line(INK,6,(134,86),(116,82)); a.line(RUST,2.6,(134,86),(117,82))
    a.halo(115,98,22); a.poly(INK,(103,90),(127,90),(123,112),(107,112)); a.poly(HONEY,(106,92),(124,92),(121,109),(109,109)); a.disc(115,101,5,MILK)
    body=[(18,178),(16,152),(30,136),(50,134),(62,122),(60,104),(50,90),(56,76),(72,70),(88,76),(104,80),(107,89),(94,95),(80,97),(79,108),(82,124),(79,146),(70,178)]
    for x,y in ((26,134),(40,130),(54,122),(54,108),(48,94)): a.poly(INK,(x-5,y+7),(x-9,y-8),(x+7,y+3)); a.poly(HONEY,(x-3.4,y+4.6),(x-6.4,y-4.6),(x+3.6,y+2.4)) # All down her back
    for h in ((58,78),(68,72)): a.poly(INK,h,(h[0]-18,h[1]-24),(h[0]+9,h[1]-2)); a.poly(GILT,(h[0]+1,h[1]-3),(h[0]-13,h[1]-19),(h[0]+5,h[1]-4))
    a.poly(INK,*[(48+(x-48)*1.07,128+(y-128)*1.045) for x,y in body]); a.poly(MILK,*body)
    a.poly(MINT,(64,176),(74,146),(77,126),(72,124),(62,140),(54,176)); a.line(INK,1.6,(84,91),(98,90)); a.disc(76,82,4,INK); a.disc(77.2,80.8,1.4,MILK); a.disc(101,82,1.2,INK)
    a.poly(INK,(24,160),(4,112),(32,122),(44,108),(58,150)); a.poly(SEA,(27,156),(10,117),(32,127),(43,114),(54,148)); a.line(INK,1.6,(30,154),(32,127)); a.line(INK,1.6,(40,151),(43,115))


def ready_or_not(a):
    # Three of them, found. One of them, who has only just opened its eyes.
    a.stars()
    def star(x,y,r,c,shut=False,turn=0):
        pts=[polar(x,y,r if k%2==0 else r*.52,-pi/2+turn+k*pi/5) for k in range(10)]; big=[polar(x,y,(r if k%2==0 else r*.52)+3.4,-pi/2+turn+k*pi/5) for k in range(10)]
        a.disc(x,y,r*1.32,GILT); a.disc(x,y,r*1.2,MILK); a.poly(INK,*big); a.poly(c,*pts)
        for e in (-1,1):
            if shut: a.line(INK,1.8,(x+e*r*.26-2.6,y),(x+e*r*.26,y+2),(x+e*r*.26+2.6,y))
            else: a.disc(x+e*r*.24,y-1,r*.1+1,INK)
        a.line(INK,1.8,(x-r*.16,y+r*.22),(x,y+r*.33),(x+r*.16,y+r*.22))
    a.halo(84,108,35); star(40,46,20,HONEY,False,-.2); star(126,38,22,GILT,False,.25); star(136,100,17,POP,True,.1)
    a.poly(INK,(6,150),(84,128),(162,150),(128,176),(84,192),(40,176)); a.poly(PINE,(12,151),(84,132),(156,151),(126,173),(84,188),(42,173)); a.poly(MINT,(12,151),(84,132),(156,151),(84,160))
    a.line(INK,6,(72,146),(70,166)); a.line(INK,6,(96,146),(98,166)); a.poly(INK,(62,138),(106,138),(104,150),(64,150)); a.poly(RUST,(65,140),(103,140),(101,147),(67,147))
    star(84,108,29,MILK)


def not_a_house(a):
    # Up goes the cozy, just like a hat.
    a.stars()
    for x,y,r in ((34,150,26),(134,152,28),(84,166,34)): a.disc(x,y,r,INK); a.disc(x,y,r-3,INDIGO)
    a.poly(INK,(4,170),(84,152),(164,170),(130,190),(38,190)); a.poly(PINE,(12,171),(84,156),(156,171),(126,187),(42,187))
    a.line(INK,13,(42,132),(22,120),(16,98)); a.line(MILK,7,(42,132),(23,119),(17,99))
    for k in range(9): a.line(INK,11,polar(128,128,18,-1.4+k*.32),polar(128,128,18,-1.08+k*.32))
    for k in range(9): a.line(SEA,5.4,polar(128,128,18,-1.4+k*.32),polar(128,128,18,-1.08+k*.32))
    a.disc(84,128,41,INK); a.disc(84,128,37.6,MILK); a.poly(SEA,(46.6,122),(121.4,122),(121.4,137),(46.6,137))
    for i in range(4): a.flare(57+18*i,129.5,GILT,6)
    a.poly(INK,(54,98),(114,98),(106,84),(62,84)); a.poly(SEA,(59,95.6),(109,95.6),(103,87),(65,87)); a.disc(84,81,6,INK); a.disc(84,81,4,GILT)
    a.disc(84,152,10.6,INK); a.disc(84,152,8,PINE); a.disc(87.6,152,1.4,GILT)
    band=((62,HONEY),(52,RUST),(42,MILK),(32,SEA),(22,RUST)); lift=66
    a.poly(INK,(40,lift+3),(128,lift+3),(118,30),(98,10),(70,10),(50,30))
    edge=[(43,64.6),(47,52),(51,40),(58,29),(69,19),(80,12.6)]
    for i in range(5):
        (x0,y0),(x1,y1)=edge[i],edge[i+1]; a.poly((RUST,MILK,SEA,HONEY,RUST)[i],(x0,y0),(168-x0,y0),(168-x1,y1),(x1,y1))
    a.disc(84,10,8.4,INK); a.disc(84,10,6,SEA)
    for x in (56,84,112): a.line(MILK,2,(x-3,80),(x,75),(x-2,71))


def count_the_legs(a):
    # One, two, three, four.
    a.stars(); a.halo(84,96,46)
    a.poly(INK,(0,152),(60,142),(168,152),(168,192),(0,192)); a.poly(PINE,(0,156),(60,146),(168,156),(168,192),(0,192))
    for i,x in enumerate((54,70,86,102,118)):
        a.line(INK,10,(x,118),(x+(2 if i%2 else -2),160)); a.line(GILT if i==2 else INDIGO,5.4,(x,118),(x+(2 if i%2 else -2),157))
    for x,y,r in ((58,104,22),(82,94,26),(108,100,24),(72,116,20),(100,116,20)): a.disc(x,y,r+3,INK)
    for x,y,r in ((58,104,22),(82,94,26),(108,100,24),(72,116,20),(100,116,20)): a.disc(x,y,r,MILK)
    for x,y in ((62,98),(84,88),(106,96),(78,112),(98,114)): a.line(HONEY,1.6,(x-6,y),(x-2,y+4),(x+4,y+3),(x+6,y-2))
    a.disc(136,88,17,INK); a.disc(136,88,14,WINE); a.disc(130,73,11,INK); a.disc(130,73,8.4,MILK)
    a.disc(140,85,3.4,MILK); a.disc(141,85,1.6,INK); a.line(INK,2,(138,94),(143,95),(147,92)); a.disc(146,90,2,POP)
    a.poly(INK,(116,78),(104,70),(121,70)); a.poly(WINE,(116,76),(108,72),(120,72))
    for x in (12,34,142,162): a.line(INK,7,(x,138),(x,172)); a.line(HONEY,3.4,(x,140),(x,170))
    for y in (148,160): a.line(INK,5,(4,y),(42,y)); a.line(HONEY,2.2,(4,y),(42,y)); a.line(INK,5,(134,y),(168,y)); a.line(HONEY,2.2,(134,y),(168,y))


def middle_high_low(a):
    # The sea's along the top. Three barrels underneath, and somebody listening.
    a.poly(INK,(0,0),(168,0),(168,44),(140,54),(112,42),(84,56),(56,42),(28,54),(0,44)); a.poly(SEA,(0,0),(168,0),(168,38),(140,48),(112,36),(84,50),(56,36),(28,48),(0,38))
    for y in (12,24): a.line(MINT,2,(6,y),(34,y+5),(62,y),(90,y+5),(118,y),(146,y+5),(164,y))
    a.poly(INK,(66,46),(102,46),(92,100),(96,152),(72,152),(78,100)); a.poly(SEA,(71,48),(97,48),(87,100),(91,150),(77,150),(83,100))
    for y in (64,82,102,124): a.line(MILK,2.2,(76,y),(84,y+5),(92,y))
    a.poly(INK,(0,160),(60,152),(168,160),(168,192),(0,192)); a.poly(PINE,(0,164),(60,156),(168,164),(168,192),(0,192))
    for x,y,c in ((26,84,GILT),(56,66,POP),(134,98,MINT)):
        a.line(INK,8,(x,44),(x,y)); a.line(RUST,4.4,(x,44),(x,y)); a.poly(INK,(x-5,y+5),(x,y-8),(x+5,y+5)); a.disc(x,y+8,4.4,MILK)
        a.poly(INK,(x-15,132),(x+15,132),(x+12,166),(x-12,166)); a.poly(HONEY,(x-12,135),(x+12,135),(x+9,163),(x-9,163)); a.line(c,3.4,(x-12,146),(x+12,146))
    a.poly(INK,(102,140),(150,140),(126,116)); a.poly(GILT,(107,137),(145,137),(126,120)); a.line(INK,3,(126,138),(126,166))
    a.disc(126,156,8,INK); a.disc(126,156,5.6,MILK)


def in_case_somebody_came(a):
    a.stars(); a.halo(112,56,48)
    a.poly(INK,(94,168),(100,78),(124,78),(130,168)); a.poly(MILK,(99,166),(104,82),(120,82),(125,166))
    for y in (96,122,148): a.poly(POP,(102-(y-82)*.05,y),(122+(y-82)*.05,y),(123+(y-82)*.05,y+12),(101-(y-82)*.05,y+12))
    a.poly(INK,(92,82),(132,82),(132,74),(92,74)); a.poly(HONEY,(95,79),(129,79),(129,77),(95,77))
    a.flare(112,56,GILT,24); a.flare(112,56,MILK,12)
    a.poly(INK,(0,164),(84,158),(168,164),(168,192),(0,192)); a.poly(HONEY,(0,168),(84,162),(168,168),(168,192),(0,192))
    for x,y,c in ((26,140,MINT),(54,118,POP),(30,86,GILT)):
        a.poly(INK,(x-19,y+4),(x-14,y-12),(x,y-18),(x+14,y-12),(x+19,y+4)); a.poly(c,(x-15,y+1),(x-11,y-9),(x,y-14),(x+11,y-9),(x+15,y+1))
        for k in (-10,-3,4,11): a.line(INK,4,(x+k,y+4),(x+k+3,y+14)); a.line(MILK,1.6,(x+k,y+3),(x+k+3,y+13))
    a.disc(62,82,8,INK); a.disc(62,82,5.6,MILK); a.poly(INK,(53,90),(71,90),(68,108),(56,108)); a.poly(WINE,(56,92),(68,92),(66,105),(58,105))
    a.line(INK,6,(68,92),(80,78)); a.line(WINE,3,(68,92),(79,79)); a.line(INK,6,(56,92),(46,80)); a.line(WINE,3,(56,92),(47,81))


def who_stands_behind_whom(a):
    # A chalk line, and six of them on it, nearly standing still.
    a.poly(INK,(0,0),(168,0),(168,70),(0,70)); a.poly(SEA,(0,0),(168,0),(168,66),(0,66))
    a.poly(INK,(0,104),(168,92),(168,192),(0,192)); a.poly(PINE,(0,108),(168,96),(168,192),(0,192))
    a.poly(INK,(108,28),(164,28),(164,100),(108,104)); a.poly(RUST,(112,32),(160,32),(160,96),(112,100))
    a.poly(INK,(102,34),(136,6),(168,30),(168,36)); a.poly(WINE,(109,32),(136,11),(164,31))
    a.poly(INK,(126,60),(146,60),(146,99),(126,101)); a.poly(HONEY,(129,63),(143,63),(143,96),(129,98))
    a.line(MILK,3,(10,176),(134,108))
    for k,(x,y,r) in enumerate(((126,104,8),(106,114,9.5),(86,126,11),(64,139,13),(40,152,14),(16,167,9))):
        a.disc(x,y-r*.5,r*.95+3,INK); a.disc(x-r*.8,y,r*.7+3,INK); a.disc(x+r*.8,y,r*.7+3,INK)
        c=MILK if k!=3 else MINT
        a.disc(x,y-r*.5,r*.95,c); a.disc(x-r*.8,y,r*.7,c); a.disc(x+r*.8,y,r*.7,c)
        for s in (-1,1): a.disc(x+s*r*.32,y-r*.35,max(1.5,r*.14),INK)
    a.poly(INK,(132,136),(162,136),(165,118),(155,126),(147,114),(139,126),(129,118)); a.poly(GILT,(135,133),(159,133),(161,124),(155,130),(147,120),(139,130),(133,124))


def trying_not_to_laugh(a):
    a.stars(); a.halo(84,86,56)
    a.poly(INK,(20,50),(84,6),(148,50),(140,58),(28,58)); a.poly(POP,(29,49),(84,12),(139,49),(136,54),(32,54))
    for x in (32,136): a.line(INK,10,(x,54),(x,170)); a.line(HONEY,5,(x,56),(x,168))
    a.line(INK,8,(84,54),(84,70)); a.line(RUST,4,(84,54),(84,70))
    a.poly(INK,(66,66),(102,66),(114,110),(124,122),(44,122),(54,110)); a.poly(GILT,(69,70),(99,70),(110,111),(117,118),(51,118),(58,111))
    a.line(MILK,3,(72,76),(64,106))
    a.flare(84,134,GILT,22); a.flare(84,134,MILK,13)
    for s in (-1,1):
        a.line(INK,2.4,(84+s*8,131),(84+s*3,133)); a.line(POP,3,(84+s*10,138),(84+s*7,139))
    a.line(INK,2.6,(80,139),(84,141),(88,139))
    a.poly(INK,(0,176),(168,164),(168,192),(0,192)); a.poly(PINE,(0,180),(168,168),(168,192),(0,192))
    for s in (-1,1):
        for y in (100,124,148): a.line(MILK,2.4,(84+s*40,y),(84+s*(46+(y-100)*.05),y-5))


def starting_with_the_washing_up(a):
    # A lady by her knees, a card, and a table that's all the wrong way up.
    a.halo(84,104,52)
    a.poly(INK,(0,0),(168,0),(168,34),(150,44),(118,36),(84,46),(50,36),(18,44),(0,36)); a.poly(PINE,(0,0),(168,0),(168,30),(148,39),(118,32),(84,41),(50,32),(20,39),(0,31))
    for x,s,c in ((22,13,RUST),(146,14,POP)): # Two houses, hanging down
        a.poly(INK,(x-s-3,34),(x+s+3,34),(x+s+3,64),(x-s-3,64)); a.poly(MILK,(x-s,34),(x+s,34),(x+s,61),(x-s,61))
        a.poly(INK,(x-s-8,60),(x+s+8,60),(x,94)); a.poly(c,(x-s-3,63),(x+s+3,63),(x,88)); a.poly(HONEY,(x-5,42),(x+5,42),(x+5,54),(x-5,54))
    a.line(INK,8,(52,58),(116,58)); a.line(HONEY,4,(52,58),(116,58))
    for x in (54,114): a.line(INK,6,(x,40),(x,60))
    a.line(INK,11,(74,52),(74,80)); a.line(INK,11,(94,52),(94,80)); a.line(WINE,6,(74,54),(74,82)); a.line(WINE,6,(94,54),(94,82))
    a.poly(INK,(62,74),(106,74),(100,124),(68,124)); a.poly(WINE,(66,77),(102,77),(96,121),(72,121))
    a.line(INK,10,(70,114),(44,136)); a.line(INK,10,(98,114),(126,132)); a.line(HONEY,5,(70,114),(45,135)); a.line(HONEY,5,(98,114),(125,131))
    a.disc(84,137,18,INK); a.disc(84,137,15,HONEY)
    a.poly(INK,(66,140),(102,140),(106,176),(94,164),(84,180),(74,164),(62,176)); a.poly(RUST,(69,143),(99,143),(102,168),(93,158),(84,173),(75,158),(66,168))
    for s in (-1,1): a.disc(84+s*6,134,2,INK)
    a.line(INK,2.4,(78,126),(84,123),(90,126))
    a.poly(INK,(28,130),(52,126),(56,150),(32,154)); a.poly(MILK,(31,132),(50,129),(53,147),(34,151))
    for k in range(3): a.line(INK,1.6,(35,136+5*k),(49,134+5*k))


def a_very_good_lantern(a):
    # Seven on a street. One of them's trying not to look at you.
    a.stars()
    a.poly(INK,(0,150),(168,138),(168,192),(0,192)); a.poly(PINE,(0,154),(168,142),(168,192),(0,192))
    for x,h,c in ((20,58,RUST),(150,66,WINE)):
        a.poly(INK,(x-20,150),(x-20,150-h),(x+20,150-h),(x+20,150)); a.poly(HONEY,(x-17,150),(x-17,153-h),(x+17,153-h),(x+17,150))
        a.poly(INK,(x-26,153-h),(x,118-h),(x+26,153-h)); a.poly(c,(x-20,150-h),(x,123-h),(x+20,150-h)); a.poly(INK,(x-7,150),(x-7,128),(x+7,128),(x+7,150))
    for x,y,c in ((48,84,RUST),(66,58,POP),(108,54,MINT),(126,86,POP),(44,124,MINT),(130,126,RUST)):
        a.line(INK,1.6,(x,y+9),(x,152)); a.disc(x,y,11,INK); a.disc(x,y,8.5,c); a.line(INK,2.4,(x-5,y-9),(x+5,y-9))
    a.halo(86,104,34); a.line(INK,2.2,(86,122),(86,156))
    a.disc(86,102,22,INK); a.disc(86,102,18.5,GILT); a.line(INK,3.4,(76,82),(96,82)); a.line(INK,3.4,(76,122),(96,122))
    a.flare(86,102,MILK,16)
    a.disc(80,99,2.2,INK); a.line(INK,2.4,(89,99),(96,98)); a.line(INK,2.2,(81,107),(87,110),(92,106))


def kites_boats_trains_and_cake(a):
    # Four quarters of a round island. One of them hasn't come back yet.
    a.halo(84,100,64); a.disc(84,102,62,INK); a.disc(84,102,58,MILK)
    def wedge(p0,p1,c): a.poly(c,*([(84,102)]+[(84+57*cos(p0+(p1-p0)*k/12),102+57*sin(p0+(p1-p0)*k/12)) for k in range(13)]))
    q=pi/2
    wedge(2*q,3*q,MINT); wedge(3*q,4*q,POP); wedge(0,q,HONEY); wedge(q,2*q,MILK)
    a.line(INK,4,(26,102),(142,102)); a.line(INK,4,(84,44),(84,160))
    a.poly(INK,(56,56),(72,74),(56,98),(41,74)); a.poly(RUST,(56,61),(68,74),(56,74)); a.poly(GILT,(56,61),(56,74),(44,74)); a.poly(GILT,(56,74),(68,74),(56,93)); a.poly(RUST,(56,74),(56,93),(44,74)) # A kite
    a.poly(INK,(93,82),(131,82),(123,97),(100,97)); a.poly(WINE,(98,85),(126,85),(121,94),(103,94)); a.line(INK,3,(111,84),(111,56)); a.poly(MILK,(114,58),(114,80),(128,80)); a.poly(SEA,(108,62),(108,80),(97,80)) # A boat
    a.poly(INK,(92,112),(106,112),(106,122),(129,122),(129,140),(92,140)); a.poly(RUST,(95,115),(103,115),(103,137),(95,137)); a.poly(SEA,(106,125),(126,125),(126,137),(106,137)); a.line(INK,6,(121,124),(121,112)) # A train
    for x in (99,111,123): a.disc(x,142,6,INK); a.disc(x,142,3,GILT)
    for y,w in ((140,19),(126,13)): a.poly(INK,(60-w-2,y+3),(60+w+2,y+3),(60+w+2,y-12),(60-w-2,y-12)); a.poly(MILK,(60-w,y),(60+w,y),(60+w,y-9),(60-w,y-9)) # And cake, that hasn't got its color yet
    for x in (53,60,67): a.line(INK,3,(x,114),(x,106)); a.disc(x,103,2.6,INK)


def the_one_who_went_first(a):
    # A box, a lid, and somebody who's been very good at this.
    a.stars(); a.halo(84,86,46)
    a.poly(INK,(0,158),(168,158),(168,192),(0,192)); a.poly(PINE,(0,162),(168,162),(168,192),(0,192))
    a.poly(INK,(40,118),(128,118),(128,170),(40,170)); a.poly(HONEY,(44,122),(124,122),(124,166),(44,166)); a.poly(RUST,(78,122),(90,122),(90,166),(78,166))
    a.poly(INK,(96,122),(146,96),(150,106),(100,130)); a.poly(GILT,(100,122),(144,100),(147,104),(102,126))
    pts=[]
    for k in range(10):
        r=(37,17)[k%2]; t=-pi/2+k*pi/5; pts.append((84+r*cos(t),86+r*sin(t)))
    a.poly(INK,*pts); a.poly(GILT,*[(84+(x-84)*.84,86+(y-86)*.84) for x,y in pts])
    for s in (-1,1): a.disc(84+7*s,82,2.8,INK)
    a.line(INK,2.8,(75,91),(80,96),(88,96),(93,91))
    a.poly(INK,(56,136),(74,136),(74,158),(56,158)); a.poly(MILK,(59,139),(71,139),(71,155),(59,155)); a.line(INK,3,(65,142),(65,152)) # Number one


def ready_or_not(a):
    # A hill, a lot of people on it with their arms up, and everything there is.
    a.stars(); a.halo(84,150,60)
    for k in range(46):
        x=8+(k*61)%153; y=10+(k*k*7+k*23)%118; r=(1.6,2.4,3.4)[k%3]
        a.poly(GILT if k%4 else MILK,(x,y-2.2*r),(x+.6*r,y-.6*r),(x+2.2*r,y),(x+.6*r,y+.6*r),(x,y+2.2*r),(x-.6*r,y+.6*r),(x-2.2*r,y),(x-.6*r,y-.6*r))
    a.poly(INK,(0,170),(40,150),(84,142),(128,150),(168,170),(168,192),(0,192)); a.poly(PINE,(0,175),(42,155),(84,147),(126,155),(168,175),(168,192),(0,192))
    for x,y,h,c in ((38,152,24,SEA),(56,147,28,RUST),(75,144,22,HONEY),(94,144,30,POP),(112,147,24,MINT),(130,152,27,MILK)):
        a.line(INK,6,(x-9,y-h-6),(x,y-h+8),(x+9,y-h-6)); a.line(c,3,(x-9,y-h-6),(x,y-h+8),(x+9,y-h-6))
        a.poly(INK,(x-8,y+2),(x+8,y+2),(x+5,y-h+4),(x-5,y-h+4)); a.poly(c,(x-5.6,y),(x+5.6,y),(x+3.4,y-h+6),(x-3.4,y-h+6))
        a.disc(x,y-h-1,6.4,INK); a.disc(x,y-h-1,4.4,MILK)


def the_ones_that_are_us(a):
    # A house with one window lit, and nine stars that somebody's joined up.
    a.stars()
    pts=((46,72),(46,36),(66,54),(102,54),(122,36),(122,72),(108,104),(60,104),(46,72)) # It might be a cat
    for p,q in zip(pts,pts[1:]): a.line(MILK,2,p,q)
    pts=pts[:8]+((84,86),)
    for k,(x,y) in enumerate(pts):
        r=5.6 if k in (3,0,6) else 4.2
        a.poly(INK,*[(x+(r*(2.2 if j%2==0 else .9)+1.6)*sin(j*pi/4),y-(r*(2.2 if j%2==0 else .9)+1.6)*cos(j*pi/4)) for j in range(8)])
        a.poly(GILT,*[(x+r*(2 if j%2==0 else .75)*sin(j*pi/4),y-r*(2 if j%2==0 else .75)*cos(j*pi/4)) for j in range(8)])
    a.poly(INK,(0,168),(168,160),(168,192),(0,192)); a.poly(PINE,(0,172),(168,164),(168,192),(0,192))
    a.poly(INK,(54,176),(54,142),(84,118),(114,142),(114,176)); a.poly(RUST,(59,172),(59,146),(109,146),(109,172)); a.poly(WINE,(56,143),(84,122),(112,143))
    a.poly(INK,(74,150),(94,150),(94,167),(74,167)); a.poly(GILT,(77,153),(91,153),(91,164),(77,164)); a.line(INK,2,(84,152),(84,165))


def slightly_late(a):
    # A counter, six letters and somebody very fast.
    a.halo(84,78,58)
    a.poly(INK,(0,134),(168,134),(168,192),(0,192)); a.poly(HONEY,(0,139),(168,139),(168,148),(0,148)); a.poly(RUST,(0,152),(168,152),(168,192),(0,192))
    for k in range(6):
        x=14+25*k; a.poly(INK,(x-3,160),(x+21,160),(x+21,178),(x-3,178)); a.poly(MILK,(x,163),(x+18,163),(x+18,175),(x,175)); a.disc(x+9,169,3.2,(WINE,SEA,GILT)[k%3])
    a.poly(INK,(24,136),(30,122),(118,120),(134,84),(150,86),(146,136)); a.poly(MILK,(30,132),(34,126),(122,124),(137,89),(146,90),(141,132))
    for r,c in ((37,INK),(33,RUST),(25,INK),(22,POP),(15,INK),(12,HONEY),(5,INK)): a.disc(76,96,r,c)
    for s in (0,1):
        x=136+12*s; a.line(INK,5,(x,86),(x+3,60)); a.line(MILK,2.4,(x,86),(x+3,62)); a.disc(x+3,56,6,INK); a.disc(x+3,56,4,MILK); a.disc(x+4.4,56,1.9,INK)
    a.poly(INK,(124,84),(127,68),(153,70),(158,86)); a.poly(SEA,(128,81),(130,71),(150,73),(153,83)); a.disc(142,77,2.6,GILT)
    a.line(INK,2,(139,98),(144,101),(149,98))


def somebody_lit_theirs(a):
    # A road with nothing under it, our lamps, and theirs.
    a.stars(); a.halo(84,64,40)
    for k in range(9):
        x=20+16*k; y=66-6*sin(k*pi/8); a.disc(x,y,5.2,INK); a.disc(x,y,3.4,GILT)
    a.poly(INK,(40,192),(74,76),(94,76),(128,192)); a.poly(MILK,(47,192),(77,80),(91,80),(121,192))
    for k in range(6):
        y=92+17*k; w=8+5.4*k; a.line(INK,1.8,(84-w,y),(84+w,y)); a.line(INK,1.4,(84+(4 if k%2 else -5),y),(84+(5 if k%2 else -7),y+16))
    for k,(x,y,h) in enumerate(((36,176,58),(133,176,58),(56,126,36),(113,126,36))):
        a.line(INK,6,(x,y),(x,y-h)); a.line(HONEY,2.4,(x,y),(x,y-h)); r=8-3*(k//2); a.disc(x,y-h,r+2,INK); a.disc(x,y-h,r,GILT)
    a.poly(INK,(62,112),(84,98),(106,112),(98,113),(90,110),(84,124),(78,110),(70,113)); a.poly(SEA,(70,109),(84,101),(98,109),(89,107),(84,118),(79,107))


def warm_as_toast(a):
    # A hot bath, up to the chin, and a very small queue.
    a.halo(84,66,54)
    a.poly(INK,(0,120),(30,84),(62,112),(98,78),(136,110),(168,88),(168,192),(0,192)); a.poly(RUST,(0,128),(30,92),(62,120),(98,86),(136,118),(168,96),(168,192),(0,192))
    a.poly(INK,(22,146),(146,146),(156,178),(12,178)); a.poly(SEA,(27,150),(141,150),(149,174),(19,174))
    a.poly(INK,(62,152),(60,106),(74,84),(98,84),(112,98),(108,152)); a.poly(HONEY,(67,152),(65,108),(76,89),(96,89),(106,100),(103,152))
    a.poly(INK,(74,88),(66,68),(80,82)); a.poly(INK,(96,86),(108,68),(102,90)); a.line(INK,2.6,(74,103),(80,106),(86,103)); a.line(INK,2.6,(92,103),(97,106),(102,102)); a.line(INK,2,(84,117),(92,120),(100,115))
    for k in range(9):
        x=22+15.5*k; a.disc(x,177,9,INK); a.disc(x,176,6.5,MILK if k%2 else GILT)
    for k in range(3):
        x=36+48*k; a.line(MILK,3,(x,74),(x+7,62),(x-3,50),(x+5,38))


def by_the_smile(a):
    # Six backs, three small ones, and nine lamps.
    a.stars(); a.halo(84,52,44)
    for k in range(9):
        x=20+16*k; y=52+5*sin(k*.7); a.disc(x,y,5,INK); a.disc(x,y,3.2,GILT)
    a.poly(INK,(0,146),(84,136),(168,146),(168,192),(0,192)); a.poly(RUST,(0,152),(84,142),(168,152),(168,192),(0,192))
    for k,c in enumerate((HONEY,INK,SEA,RUST,MILK,GILT)):
        x=18+26.4*k; h=5*(k%2); a.poly(INK,(x-13,152),(x-10,118-h),(x-5,98-h),(x+5,98-h),(x+10,118-h),(x+13,152)); a.poly(c,(x-9,150),(x-6,120-h),(x-2,102-h),(x+2,102-h),(x+6,120-h),(x+9,150))
        if c==INK: a.line(HONEY,2,(x,104-h),(x,148))
        a.line(INK,3,(x-4,100-h),(x-8,90-h)); a.line(INK,3,(x+4,100-h),(x+8,90-h))
    for k,c in enumerate((POP,HONEY,WINE)):
        x=58+26*k; a.disc(x,164,10,INK); a.disc(x,164,7.4,c); a.disc(x,152,7.4,INK); a.disc(x,152,5,c)


def more_to_it(a):
    # Six dragon tails go round one very small person with a book.
    a.halo(84,100,66)
    a.poly(INK,(0,150),(168,140),(168,192),(0,192)); a.poly(SEA,(0,156),(168,146),(168,192),(0,192))
    for k,c in enumerate((HONEY,INK,SEA,RUST,MILK,GILT)):
        t=pi*(.02+.192*k); x=84-68*cos(t); y=128-74*sin(t)
        a.disc(x,y,19,INK); a.disc(x,y,15.5,c); d=1 if x<84 else -1
        a.poly(INK,(x+d*8,y+2),(x+d*27,y+7),(x+d*24,y+15),(x+d*6,y+14)); a.poly(c,(x+d*8,y+5),(x+d*23,y+9),(x+d*21,y+12),(x+d*6,y+11))
        a.disc(x+d*6,y-3,4,MILK); a.disc(x+d*7,y-2.5,2.2,INK)
        a.poly(INK,(x-d*6,y-15),(x-d*13,y-30),(x+d*1,y-17))
    a.disc(84,132,11,INK); a.disc(84,132,8,HONEY); a.poly(INK,(68,170),(74,142),(94,142),(100,170)); a.poly(WINE,(73,167),(78,146),(90,146),(95,167))
    a.poly(INK,(66,150),(84,155),(102,150),(102,166),(84,171),(66,166)); a.poly(MILK,(69,154),(83,158),(83,167),(69,163)); a.poly(MILK,(85,158),(99,154),(99,163),(85,167))


def nobody_kept_still(a):
    # An easel, a hat, and an enormous sneeze.
    a.halo(84,72,58)
    a.poly(INK,(0,146),(168,138),(168,192),(0,192)); a.poly(SEA,(0,152),(168,144),(168,192),(0,192))
    a.line(INK,6,(50,66),(30,176)); a.line(INK,6,(108,66),(128,176))
    a.poly(INK,(36,56),(124,56),(124,136),(36,136)); a.poly(MILK,(41,61),(119,61),(119,131),(41,131))
    for k,c in enumerate((HONEY,INK,SEA,RUST,WINE,GILT)):
        x=50+12*k; y=112-5*(k%2); a.poly(c,(x-6,124),(x-4,y-8),(x+4,y-8),(x+6,124)); a.disc(x,y-12,5.4,c)
        a.line(INK,1.6,(x-2,y-16),(x-5,y-23)); a.line(INK,1.6,(x+2,y-16),(x+5,y-23))
    a.poly(INK,(50,54),(118,54),(102,46),(98,26),(70,26),(66,46)); a.poly(HONEY,(58,51),(110,51),(98,46),(94,30),(74,30),(70,46)); a.line(POP,5,(70,45),(98,45))
    for k in range(17):
        t=k*2.399; r=48+30*((k*37)%17)/17; x=84+r*cos(t); y=92+.9*r*sin(t); c=(RUST,HONEY,GILT)[k%3]
        a.poly(INK,(x-9,y),(x,y-7),(x+9,y),(x,y+7)); a.poly(c,(x-5.5,y),(x,y-4),(x+5.5,y),(x,y+4))


def all_the_way(a):
    # Over the top of all the cloud, through a ring of it, with somebody's goose just in front.
    a.halo(84,70,64)
    for x,y,r in ((8,170,34),(46,178,30),(84,170,30),(124,178,34),(164,168,32)):
        a.disc(x,y,r,INK)
    for x,y,r in ((8,172,30),(46,180,27),(84,172,27),(124,180,30),(164,170,28)):
        a.disc(x,y,r,MILK)
    for k in range(14):
        t=2*pi*k/14; a.disc(108+34*cos(t),66+44*sin(t),10.5,INK)
    for k in range(14):
        t=2*pi*k/14; a.disc(108+34*cos(t),66+44*sin(t),7.5,GILT)
    a.poly(INK,(4,112),(30,96),(66,86),(96,90),(118,76),(122,88),(102,106),(66,114),(32,112)); a.poly(SEA,(14,110),(34,100),(66,91),(98,95),(114,84),(115,87),(98,101),(66,109),(34,108))
    a.poly(INK,(52,94),(30,44),(84,64),(88,96)); a.poly(HONEY,(56,90),(40,54),(78,69),(83,91))
    a.disc(118,78,10,INK); a.disc(118,78,7.4,SEA); a.disc(121,76,1.8,MILK)
    a.disc(76,74,8,INK); a.disc(76,74,5.6,HONEY); a.poly(INK,(66,94),(70,80),(82,80),(88,94)); a.poly(WINE,(70,92),(73,83),(80,83),(84,92))
    a.poly(INK,(134,38),(146,30),(162,36),(150,44)); a.poly(MILK,(138,38),(147,33),(156,37),(149,41)); a.poly(INK,(142,34),(136,20),(154,32)); a.poly(MILK,(144,33),(140,25),(151,32))


def storm_with_a_name(a):
    # A storm standing on a mountain, flat across the top, and one dragon going up to meet it.
    a.halo(84,60,58)
    a.poly(INK,(30,190),(66,122),(102,122),(140,190)); a.poly(WINE,(39,190),(70,127),(98,127),(131,190)); a.poly(RUST,(86,127),(98,127),(131,190),(100,190))
    for x,y,r in ((24,34,15),(48,26,19),(84,24,22),(120,26,19),(146,34,15)):
        a.disc(x,y,r+3.4,INK)
    a.poly(INK,(56,38),(112,38),(104,72),(113,100),(98,130),(70,130),(55,100),(64,72))
    for x,y,r in ((70,62,15),(98,62,15),(66,88,17),(102,88,17),(74,112,15),(95,112,15)):
        a.disc(x,y,r+3,INK)
    for x,y,r in ((24,34,15),(48,26,19),(84,24,22),(120,26,19),(146,34,15)):
        a.disc(x,y,r,SEA)
    for x,y,r in ((70,62,15),(98,62,15),(66,88,17),(102,88,17),(74,112,15),(95,112,15)):
        a.disc(x,y,r,SEA)
    a.poly(SEA,(60,34),(108,34),(100,72),(108,98),(94,124),(74,124),(60,98),(68,72))
    a.line(INK,3,(62,56),(74,64),(90,66),(106,60)); a.line(INK,3,(58,82),(68,76),(84,74),(100,78)); a.line(INK,3,(70,106),(84,110),(98,108),(109,100)); a.disc(86,91,9.5,INK); a.disc(86,91,6.6,GILT); a.disc(86,91,3,MILK)
    a.poly(INK,(136,60),(126,92),(136,90),(124,126),(150,82),(139,84),(148,60)); a.poly(GILT,(138,64),(131,87),(141,85),(131,110),(145,86),(134,88),(144,64))
    a.poly(INK,(14,142),(34,130),(44,142),(54,128),(72,136),(56,148),(47,162),(38,150)); a.poly(HONEY,(22,141),(33,135),(43,146),(54,134),(64,137),(54,144),(46,155),(38,146))
    for x,y in ((12,72),(20,98),(8,118),(154,132),(148,158),(26,120)):
        a.line(MILK,2,(x,y),(x+5,y+13))



def a_red_bow(a):
    # The line runs off both sides of the frame. Furl has a paw on each side of the knot.
    a.stars()
    a.halo(104, 55, 42)
    a.disc(104, 55, 27, MILK)
    for x, y, r in ((-6, 114, 31), (20, 128, 20), (174, 92, 30), (149, 102, 16)):
        a.disc(x, y, r, INK)
        a.disc(x, y, r - 4, MINT)
    a.poly(INK, (54, 15), (94, 50), (79, 111), (17, 68))
    a.poly(RUST, (55, 22), (87, 51), (77, 102), (26, 68))
    a.poly(POP, (55, 22), (87, 51), (62, 56))
    a.poly(HONEY, (26, 68), (62, 56), (77, 102))
    a.line(MILK, 2, (55, 22), (77, 102))
    a.line(MILK, 2, (26, 68), (87, 51))
    a.flare(62, 57, GILT, 11)
    a.line(INK, 7, (62, 58), (121, 126), (130, 144), (123, 178), (93, 198))
    a.line(GILT, 3, (62, 58), (121, 126), (130, 144), (123, 178), (93, 198))
    a.line(INK, 5, (97, 141), (77, 165), (51, 172), (39, 163), (43, 150))
    a.line(POP, 2, (97, 141), (77, 165), (51, 172), (39, 163), (43, 150))
    a.disc(100, 139, 17, HONEY, INK, 4)
    for x, y in ((84, 107), (121, 100)):
        a.disc(x, y, 13, RUST, INK, 4)
        a.disc(x, y, 6.5, POP)
    a.poly(INK, (88, 119), (96, 106), (112, 101), (127, 116), (107, 138))
    a.poly(MILK, (93, 119), (100, 110), (111, 106), (121, 116), (107, 132))
    a.disc(108, 130, 4, INK)
    a.disc(101, 117, 2, INK)
    a.disc(114, 115, 2, INK)
    for x, y in ((113, 135), (124, 130)):
        a.disc(x, y, 5, MILK, INK, 2)
    for x, y in ((137, 156), (110, 182)):
        a.poly(INK, (x-17, y-14), (x+14, y), (x+10, y+12), (x-18, y))
        a.poly(POP, (x-14, y-10), (x+11, y+2), (x+9, y+9), (x-15, y-2))
        a.disc(x-3, y-1, 3, GILT)


def the_reeds(a):
    a.stars()
    a.halo(84, 76, 57)
    for r, c in ((66, INK), (62, GILT), (58, PINE), (53, SEA)):
        a.disc(84, 94, r, c)
    for x, top in ((48, 54), (84, 96), (120, 75)):
        a.poly(INK, (x-18, top), (x+18, top), (x+11, 161), (x-11, 161))
        a.poly(HONEY, (x-13, top+4), (x+13, top+4), (x+7, 158), (x-7, 158))
        a.line(MILK, 3, (x-8, top+5), (x-4, 145))
        a.poly(INK, (x-17, top+8), (x+17, top+8), (x+17, top+17), (x-17, top+17))
        a.line(GILT, 4, (x-15, top+12), (x+15, top+12))
        a.disc(x, top+27, 5, INK)
        a.flare(x, top-14, MILK, 10)
    for x, y, r in ((5, 152, 29), (33, 172, 34), (73, 160, 18), (103, 168, 28), (152, 146, 38)):
        a.disc(x, y, r, INK)
        a.disc(x, y, r-4, MILK)
        a.disc(x, y+8, r-6, MINT)
    a.line(INK, 5, (30, 184), (61, 152), (85, 144), (108, 152), (139, 184))
    a.line(RUST, 2, (30, 184), (61, 152), (85, 144), (108, 152), (139, 184))


def blue_slates(a):
    # Look down a very steep roof. The pawprint was made before the kiln.
    a.stars()
    a.halo(43, 57, 50)
    a.disc(43, 57, 24, MILK)
    a.ridge(109, PINE, MINT)
    for x, y in ((30,111), (16,123), (153,94), (139,116)):
        a.fir(x,y,69,INK)
    a.poly(INK, (-8,133), (109,53), (184,125), (172,193), (-8,193))
    for j in range(3,-1,-1):
        for i in range(-1,5):
            x = i*47 - j*9 + 7
            y = 103 - i*16 + j*35
            c = "#337ab2" if (i,j) in ((2,1),(1,2)) else WINE
            edge = MINT if c == SEA else POP
            a.poly(INK, (x,y), (x+55,y-18), (x+45,y+29), (x+33,y+42), (x+7,y+47), (x-8,y+37))
            a.poly(c, (x+3,y+2), (x+50,y-15), (x+42,y+27), (x+31,y+37), (x+8,y+43), (x-4,y+36))
            a.line(edge, 3, (x-1,y+34), (x+9,y+40), (x+31,y+34), (x+39,y+26))
    a.line(INK,14,(-8,113),(154,58))
    a.line(HONEY,6,(-8,111),(154,56))
    for x,y,r in ((111,132,7),(103,122,3),(113,119,3),(123,120,3)):
        a.disc(x,y+2,r,HONEY)
        a.disc(x,y,r,INK)
    a.flare(84, 54, MILK, 11)
    a.flare(72, 30, MILK, 5)


def no_deliveries(a):
    # A very small key beside the sleeping post dragon. A wing is a blanket too.
    a.stars()
    for r, c in ((64, INK), (60, GILT), (57, WINE), (52, INDIGO)):
        a.disc(84,89,r,c)
    a.disc(64,58,17,MILK)
    a.disc(72,52,15,INDIGO)
    for x,y in ((88,48),(103,57),(42,85),(115,73),(81,73)):
        a.flare(x,y,GILT,5)
    a.line(INK,4,(23,89),(148,89))
    a.line(INK,4,(84,29),(84,89))
    a.poly(INK,(0,134),(48,119),(93,108),(170,116),(170,200),(0,200))
    a.poly(PINE,(0,145),(62,128),(168,130),(168,200),(0,200))
    for i in range(3):
        a.line(SEA,4,(16,148+10*i),(44,157+10*i),(92,145+10*i),(163,152+10*i))
    a.disc(110,119,39,RUST,INK,5)
    a.poly(INK,(82,116),(115,75),(153,68),(139,91),(145,123),(114,111),(103,134))
    a.poly(POP,(91,112),(117,80),(145,74),(134,89),(138,114),(113,106),(103,126))
    a.line(WINE,4,(104,126),(118,83),(134,89))
    a.poly(INK,(55,100),(42,71),(79,91),(103,63),(94,112))
    a.poly(GILT,(59,97),(51,82),(71,92),(94,76),(89,104))
    a.disc(70,114,30,POP,INK,5)
    a.disc(46,131,20,HONEY,INK,5)
    a.disc(49,126,15,HONEY)
    a.line(INK,4,(52,109),(60,114),(69,110))
    a.disc(38,127,3,INK)
    a.line(INK,4,(41,142),(57,142),(69,135))
    for c, w in ((INK,11),(GILT,5)):
        a.line(c,w,(99,156),(137,143),(139,152))
        a.line(c,w,(126,147),(129,155))
    a.disc(92,158,13,GILT,INK,3)
    a.disc(92,158,5,INK)
    a.flare(133,140,MILK,7)


def through_the_middle(a):
    # Straight up, through the middle of it, and there's the sky.
    for r,c in ((92,INK),(86,SEA),(74,INK),(69,WINE),(58,INK),(54,SEA),(44,INK),(40,GILT)):
        a.disc(84,74,r,c)
    for k in range(13):
        t=2*pi*k/13; a.disc(84+63*cos(t),74+63*sin(t),12,INK); a.disc(84+63*cos(t),74+63*sin(t),9,SEA)
    for k in range(9):
        t=2*pi*k/9+.3; a.disc(84+45*cos(t),74+45*sin(t),10,INK); a.disc(84+45*cos(t),74+45*sin(t),7.4,MILK)
    a.disc(84,74,27,MILK); a.disc(84,58,5,GILT); a.disc(98,72,2.6,GILT); a.disc(72,76,2.6,GILT)
    a.poly(INK,(84,92),(30,120),(12,162),(46,146),(66,160),(84,134),(102,160),(122,146),(156,162),(138,120))
    a.poly(HONEY,(78,102),(38,124),(24,150),(47,138),(66,150),(79,130)); a.poly(HONEY,(90,102),(130,124),(144,150),(121,138),(102,150),(89,130))
    a.poly(INK,(74,88),(84,70),(94,88),(96,140),(84,184),(72,140)); a.poly(RUST,(78,90),(84,79),(90,90),(91,138),(84,172),(77,138))
    a.disc(84,112,9.5,INK); a.disc(84,112,6.6,POP)


def in_its_place(a):
    # Four drawers, four labels, and one of them open.
    a.halo(84,60,56)
    a.poly(INK,(12,72),(156,72),(156,180),(12,180)); a.poly(HONEY,(17,77),(151,77),(151,175),(17,175))
    for k,(x,y) in enumerate(((22,82),(87,82),(22,130),(87,130))):
        a.poly(INK,(x,y),(x+59,y),(x+59,y+41),(x,y+41)); a.poly(RUST,(x+4,y+4),(x+55,y+4),(x+55,y+37),(x+4,y+37))
        a.poly(INK,(x+15,y+8),(x+44,y+8),(x+44,y+24),(x+15,y+24)); a.poly(MILK,(x+18,y+11),(x+41,y+11),(x+41,y+21),(x+18,y+21))
        a.disc(x+29.5,y+31,4,INK); a.disc(x+29.5,y+31,2.4,GILT)
        c=(GILT,SEA,WINE,INK)[k]; a.disc(x+29.5,y+16,3.4,c)
    for x,y,r in ((52,52,19),(84,40,25),(116,52,19),(84,58,18)):
        a.disc(x,y,r,INK)
    for x,y,r in ((52,52,15),(84,40,21),(116,52,15),(84,58,15)):
        a.disc(x,y,r,MILK)
    a.disc(75,42,3.4,INK); a.disc(93,42,3.4,INK); a.line(INK,2.4,(78,51),(84,54),(90,51)); a.disc(66,50,3.6,POP); a.disc(102,50,3.6,POP)
    a.poly(INK,(66,60),(102,60),(106,76),(62,76)); a.poly(POP,(69,63),(99,63),(102,74),(66,74))


def ferry_glass(a):
    # An iron lamp above the ferry and its reflection at the level of
    # the mooring ring. A little paper ticket pinned under the handle.
    a.stars()
    a.disc(126,37,19,MINT)
    a.disc(135,31,17,PINE)
    a.ridge(94,PINE,SEA)
    a.poly(INDIGO,(0,106),(168,97),(168,192),(0,192))
    for i in range(38):
        y = 108 + i*2
        x = a.rng.randint(0,138)
        a.line(SEA if i%3 else PINE,1.4,(x,y),(x+25,y-1))
        w = a.rng.randint(5,20)*(1-(y-108)*.008)
        a.line(GILT if i%3 else HONEY,1.3,(86-w,y),(89+w,y))
    for x,y in [(19,105),(42,96),(134,102)]:
        a.poly(INK,(x-14,y+4),(x-11,y-15),(x+2,y-28),(x+15,y-14),(x+17,y+4))
        for j in [-1,1]:
            a.line(GILT,3,(x+4*j,y-12),(x+4*j,y-5))
    a.line(INK,8,(16,0),(55,30),(94,30),(94,9))
    a.disc(94,28,7,GILT,INK,3)
    a.line(INK,3,(94,28),(93,46))
    a.poly(HONEY,(66,52),(119,52),(110,104),(75,104))
    a.poly(GILT,(75,58),(111,58),(106,96),(79,96))
    a.flare(93,78,MILK,12)
    a.poly(INK,(58,55),(92,37),(127,55),(125,59),(60,59))
    a.line(HONEY,2,(69,51),(91,41),(103,47))
    for x in [65,119]:
        a.line(INK,3,(x,55),(92+(x-92)*.69,101))
    a.line(POP,3,(70,88),(85,91),(110,87))
    a.line(INK,7,(70,101),(114,101))
    for y in [64,70,76,82]:
        a.line(INK,1.6,(71,y),(75,y))
    a.poly(MILK,(20,124),(64,113),(72,138),(29,151))
    a.line(POP,2,(25,128),(62,119),(67,135),(32,145),(25,128))
    a.disc(57,128,5,RUST)
    a.line(INK,2,(33,132),(47,128))
    a.line(INK,2,(34,137),(43,135))
    a.poly(INK,(0,143),(18,159),(112,160),(168,140),(168,192),(0,192))
    a.disc(127,155,13,INDIGO,GILT,3)
    a.line(MINT,4,(127,156),(146,142),(172,142))


def last_line(a):
    # The lamps have come down to the level of the windows. An old
    # page with six signatures, and a fresh one in a different ink.
    a.stars()
    a.halo(85,55,24)
    a.ridge(96,WINE,RUST)
    a.poly(INDIGO,(0,91),(72,104),(168,88),(168,192),(0,192))
    for i in range(6):
        x = 19 + 26*i
        y = 106 - (i%3)*4
        a.poly(INK,(x-12,y+12),(x-10,y-16),(x+11,y-16),(x+12,y+12))
        a.poly(PINE,(x-14,y-12),(x,y-31),(x+15,y-11))
        a.line(MINT,1.4,(x-14,y-12),(x,y-31),(x+15,y-11))
        a.line(GILT,6,(x,y-7),(x,y+2))
        a.line(INK,1,(x-4,y-4),(x+4,y-4))
        a.flare(x+9,y+9,MILK,3)
    a.poly(INK,(13,133),(79,124),(86,127),(149,122),(159,171),(81,181),(7,173))
    a.poly(HONEY,(17,130),(83,123),(148,121),(153,168),(82,177),(12,170))
    a.poly(MILK,(18,126),(66,121),(84,126),(83,174),(66,168),(15,166))
    a.poly(GILT,(84,126),(108,121),(146,116),(151,164),(101,169),(83,174))
    for i in range(6):
        y = 130+i*6
        a.line(WINE,1.5,(27,y),(39,y-2),(47,y),(56,y-3),(63,y-1),(74,y))
    a.line(SEA,2.4,(93,151),(97,148),(102,154),(111,140),(110,150),(123,144),(129,145))
    a.poly(INK,(117,148),(126,116),(150,94),(157,76),(158,118),(151,130),(134,135))
    a.poly(MINT,(119,144),(129,116),(153,91),(155,111),(143,120),(154,118),(148,127))
    a.line(INDIGO,1.5,(122,141),(149,103))


def only_key(a):
    # Seal unspoiled, wet boot. Draw it as a pair of things found in the
    # same place so the player can still argue for either explanation.
    a.stars()
    a.halo(118,36,20)
    a.ridge(66, PINE, MINT)
    a.poly(SEA,(0,72),(168,63),(168,192),(0,192))
    for x,y in ((22,82),(133,70),(47,97),(96,77),(131,89)):
        a.line(MINT,2,(x-14,y),(x-6,y+1),(x+11,y-2))
    a.poly(INK,(0,66),(37,59),(69,55),(105,56),(168,62),(168,85),(147,85),
           (139,75),(118,70),(89,69),(62,72),(41,81),(34,99),(0,105))
    a.line(GILT,3,(0,66),(36,58),(86,54),(122,55),(168,61))
    for x in range(10,167,21):
        y=55+.0014*(x-82)**2
        a.line(INK,4,(x,y+2),(x-3,y-15))
        a.disc(x-3,y-16,3,GILT)
    a.line(WINE,3,(0,50),(33,46),(83,40),(124,41),(168,46))
    a.poly(INK,(0,91),(168,107),(168,192),(0,192))
    for i in range(6):
        x=-57+44*i
        y=95+(i-1)*4
        a.poly(WINE,(x,y),(x+42,y+4),(x+80,192),(x+30,192))
        a.line(RUST,2,(x+5,y+10),(x+20,y+57),(x+26,y+64))
    # Gilt key, with a loop through the little drawing.
    a.line(INK,15,(37,159),(116,113))
    a.line(GILT,8,(37,156),(116,110))
    a.line(MILK,2,(40,152),(112,110))
    for x,y,z in [(101,119,8),(110,114,5),(117,111,8)]:
        a.line(HONEY,6,(x,y),(x+z,y+z*1.6))
        a.line(GILT,4,(x,y-1),(x+z,y+z*1.6-1))
    a.disc(38,157,23,INK)
    a.disc(37,154,19,HONEY,MILK,2)
    a.disc(37,154,11,INK,GILT,4)
    a.line(MILK,2,(38,153),(50,123),(90,103),(89,78),(64,86),(41,125),(38,153))
    a.poly(INK,(66,77),(87,62),(121,74),(112,110),(74,102))
    a.poly(MILK,(67,74),(87,59),(120,71),(111,107),(75,100))
    a.disc(76,79,2,WINE)
    for t in range(12):
        a.line(WINE,1.8,polar(95,84,10,t*pi/6),polar(95,84,16,t*pi/6))
    a.disc(95,84,7,RUST)
    for x,y in [(140,137),(104,164)]:
        a.disc(x,y,12,INK)
        a.disc(x,y,10,MINT)
        a.disc(x+2,y-5,10,INK)
        a.line(SEA,2,(x-12,y-20),(x-10,y-14),(x+6,y-13),(x+8,y-19))
    a.flare(25,140,MILK,5)


def little_river(a):
    # Two archways, one in a window and one only as tall as a spool.
    a.stars()
    a.halo(86,64,34)
    a.ridge(98,PINE,MINT)
    a.poly(SEA,(0,111),(168,85),(168,192),(0,192))
    for sign in (-1,1):
        at=lambda u,y:(84+sign*u,y)
        a.poly(INK,at(84,0),at(0,0),at(0,11),at(26,18),at(44,31),
               at(59,53),at(62,104),at(65,154),at(84,164))
        a.line(HONEY,3,at(0,12),at(26,19),at(44,32),at(58,53),at(61,112))
        a.poly(WINE,at(83,21),at(54,38),at(57,64),at(68,82),at(54,116),at(84,119))
        a.line(POP,3,at(70,29),at(67,53),at(74,80),at(69,108))
        a.line(GILT,4,at(67,80),at(84,75))
    a.poly(INK,(0,125),(168,119),(168,192),(0,192))
    a.poly(HONEY,(0,128),(168,121),(168,137),(0,144))
    a.poly(INDIGO,(16,126),(123,114),(157,128),(155,161),(53,178),(16,162))
    a.poly(SEA,(16,126),(123,114),(157,128),(53,143))
    for y in [128,132]:
        a.line(MINT,1.5,(51,y+5),(71,y+1),(76,y+2),(103,y-2))
    a.line(GILT,3,(16,126),(53,143),(157,128))
    for x,y,r in ((69,158,12),(93,155,8),(112,152,11),(133,149,6)):
        for t in range(10):
            a.line(HONEY,4,polar(x,y,r-1,t*pi/5),polar(x,y,r+2,t*pi/5))
        a.disc(x,y,r,INK,GILT,3)
        for t in range(6):
            a.line(HONEY,1.4,(x,y),polar(x,y,r-2,t*pi/3))
        a.disc(x,y,2,MILK)
    a.poly(INK,(32,129),(32,113),(61,101),(96,98),(132,106),(132,122),(117,124),
           (109,116),(95,111),(77,112),(60,117),(48,128))
    a.line(GILT,3,(32,113),(61,101),(96,98),(132,106))
    for x,y,c in ((46,107,POP),(82,99,INDIGO),(114,101,PINE)):
        a.line(INK,3,(x-3,y),(x-2,y-9),(x+4,y))
        a.poly(c,(x-7,y-5),(x-4,y-17),(x+3,y-17),(x+7,y-6))
        a.disc(x,y-21,6,MILK,INK,1)
        a.line(c,3,(x-6,y-23),(x-2,y-26),(x+6,y-23))
    a.line(INK,4,(82,86),(91,90),(97,94))
    a.line(GILT,4,(47,159),(21,149))
    for x,y in ((17,149),(22,140)):
        a.disc(x,y,6,INK,GILT,3)


def pierced_star(a):
    # Stop both hands above the rooftops. Pick out the two different
    # lengths even though they point to the same five-minute mark.
    a.stars()
    a.ridge(76, PINE, MINT)
    for i in range(6):
        x = 9 + i * 32
        y = 68 + (i * 17) % 22
        a.poly(WINE,(x-19,137),(x-17,y),(x-3,y-29),(x+15,y),(x+17,137))
        a.line(POP,2,(x-18,y+2),(x-3,y-29),(x+18,y))
        for j in range(2):
            a.line(GILT,4,(x-9+13*j,y+3),(x-9+13*j,y+12))
    a.poly(INK,(19,167),(34,40),(82,5),(136,47),(144,167))
    a.line(GILT,3,(9,152),(26,136),(35,43),(82,5),(136,43),(145,136),(163,152))
    a.disc(84,72,55,WINE,GILT,4)
    a.disc(84,72,48,INDIGO,MILK,2)
    for i in range(12):
        ang=(i-3)*pi/6
        a.line(GILT,3 if i%3 else 5,polar(84,72,37,ang),polar(84,72,44,ang))
    a.line(HONEY,8,(84,72),(71,49))
    a.line(MILK,3,(84,72),(65,38))
    a.disc(84,72,6,RUST,GILT,2)
    for x in [22,146]:
        a.line(INK,7,(x,159),(x,44))
        a.line(POP,2,(x-2,159),(x-2,44))
        a.flare(x,42,GILT,9)
    a.poly(WINE,(0,137),(168,128),(168,192),(0,192))
    a.line(INK,15,(50,145),(138,163))
    a.line(GILT,9,(50,142),(138,160))
    for x,y,h in ((116,156,13),(128,158,7),(138,160,10)):
        a.line(GILT,7,(x,y),(x-2,y+h))
    a.line(MILK,2,(56,140),(136,156))
    a.disc(45,141,29,HONEY,INK,3)
    a.disc(45,141,24,GILT,MILK,2)
    a.poly(INK,*[polar(45,141,10 if i%2 else 21,(i-2.5)*pi/5) for i in range(10)])
    a.flare(74,131,MILK,9)


def five_buttons(a):
    # The moment between a promise and its answer.
    a.stars()
    a.halo(111,33,22)
    a.ridge(81, INDIGO, MINT)
    a.poly(INK,(0,79),(47,61),(56,75),(130,60),(168,75),(168,192),(0,192))
    for i in range(11):
        x=8+i*15
        y=82+(i*19)%18
        a.line(GILT if i%3 else MINT,5,(x,y),(x,y+13))
    # One unfastened coat. A hand out of a sleeve.
    a.poly(PINE,(0,26),(41,40),(54,70),(63,111),(53,180),(0,192))
    a.line(MINT,4,(1,42),(39,51),(52,83),(46,172))
    for i in range(5):
        x,y=33+i*2,72+16*i
        a.line(INK,4,(x-6,y),(x,y+2))
        a.line(MILK,1,(x-5,y-1),(x+3,y-4))
    a.poly(SEA,(36,60),(62,75),(70,103),(86,119),(76,134),(52,123))
    a.line(MINT,3,(49,71),(59,79),(67,105),(82,119))
    a.poly(GILT,(73,127),(86,112),(94,118),(94,132),(83,137))
    # Someone waiting with the string of a red balloon.
    a.line(HONEY,2,(134,64),(126,100),(128,125),(109,152))
    a.disc(134,45,22,POP,INK,3)
    a.poly(RUST,(113,50),(123,56),(135,57),(153,44),(144,66),(134,71))
    a.poly(POP,(134,66),(140,75),(130,75))
    a.line(MILK,3,(120,42),(122,36),(127,33))
    a.disc(110,107,12,INK)
    a.disc(106,110,10,HONEY)
    a.poly(POP,(95,109),(100,98),(111,92),(122,98),(124,108))
    a.line(MILK,3,(96,108),(122,107))
    a.disc(112,93,4,MILK)
    a.poly(RUST,(99,119),(118,119),(137,157),(90,160))
    a.line(POP,10,(110,124),(99,131),(91,127))
    a.disc(92,128,4,GILT)
    a.line(GILT,3,(101,121),(113,125),(128,120))
    a.poly(INDIGO,(0,159),(168,150),(168,192),(0,192))
    for i in range(5):
        x,y=30+27*i,168-3*i+3*(i%3)
        a.disc(x,y,10,WINE,INK,2)
        a.disc(x,y-2,8,HONEY,MILK,2)
        a.line(INK,2,(x-3,y),(x,y-4),(x+3,y))
        a.flare(x+6,y-8,GILT,3)


def velvet_antlers(a):
    a.stars()
    a.halo(84,91,48)
    # The wooden deer mask hangs on a peg. Velvet guards over every tine.
    for side in [-1,1]:
        def r(dx, y):
            return 84+side*dx, y
        a.poly(WINE,r(0,92),r(23,56),r(61,62),r(47,84),r(31,91),r(22,132),r(0,153))
        a.poly(POP,r(26,76),r(39,66),r(55,66),r(39,79))
        for w,c in [(13,INK),(9,HONEY),(4,MILK)]:
            a.line(c,w,r(17,81),r(26,55),r(49,44),r(65,21))
            a.line(c,w,r(29,55),r(30,30),r(17,20))
            a.line(c,w,r(46,44),r(49,16))
        for x,y in [(17,20),(65,21),(49,16)]:
            a.disc(*r(x,y),8,WINE,INK,2)
            a.disc(*r(x+1,y-2),5,POP)
        a.poly(RUST if side<0 else POP,r(0,63),r(31,72),r(37,99),r(22,126),r(13,143),r(0,145))
        a.poly(HONEY,r(2,79),r(29,80),r(33,94),r(20,109),r(11,113))
        a.poly(INK,r(9,98),r(29,89),r(25,105),r(13,103))
        a.disc(*r(19,98),3,MILK)
        a.line(WINE,3,r(9,117),r(11,128),r(6,133))
        a.disc(*r(29,115),3,GILT)
        a.line(INDIGO,5,r(11,138),r(41,153),r(58,182))
        a.poly(SEA,r(0,147),r(24,128),r(36,147),r(68,158),r(84,191),r(0,193))
        a.line(MINT,4,r(7,150),r(26,138),r(34,155),r(62,166))
    a.poly(INDIGO,(70,134),(84,129),(98,134),(93,148),(75,148))
    a.line(MILK,2,(76,136),(86,133))
    a.flare(84,82,MILK,10)
    a.disc(84,163,11,HONEY,INK,2)
    a.disc(84,160,7,GILT)
    a.line(INK,2,(80,159),(88,159))
    a.line(MILK,6,(4,168),(63,185))
    a.line(MILK,6,(164,168),(105,185))


def both_handles(a):
    a.stars()
    a.ridge(122, PINE, SEA)
    a.halo(84,72,29)
    # One rope each. Different lengths for different heights.
    a.line(INK,13,(84,2),(84,89))
    a.disc(84,93,10,POP,INK,3)
    for side in [-1,1]:
        def r(dx,y):
            return 84+side*dx,y
        a.poly(HONEY if side<0 else GILT,r(0,39),r(24,52),r(30,85),r(44,94),r(0,94))
        a.line(INK,3,r(0,39),r(24,52),r(30,85),r(44,94),r(0,94))
        a.line(MILK,3,r(2,83),r(23,83))
        a.line(RUST,3,r(9,69),r(17,60),r(19,71))
        a.flare(*r(42,62),GILT,8)
        hand=123 if side<0 else 138
        a.line(INK,8,r(24,94),r(25,hand-6))
        a.line(GILT,4,r(24,94),r(25,hand-6))
        a.disc(*r(25,hand),11,WINE,INK,2)
        a.line(POP,9,r(23,hand),r(33,hand+1),r(38,hand+9))
        a.line(INK,17,r(38,hand+9),r(59,hand+27))
        a.line(SEA if side<0 else RUST,11,r(38,hand+9),r(59,hand+27))
        a.disc(*r(63,hand+2),14,INK)
        a.disc(*r(62,hand+2),11,HONEY)
        a.poly(INK,r(48,hand+1),r(61,hand+6),r(72,hand+16),r(76,hand),r(62,hand-9))
        a.poly(INDIGO,r(59,hand+11),r(75,hand+13),r(87,192),r(36,192))
        a.line(GILT,3,r(53,hand+23),r(74,hand+18))
        a.poly(SEA if side<0 else POP,r(48,hand+17),r(78,hand+11),r(83,hand+20),r(61,hand+25))
        a.poly(INDIGO if side<0 else WINE,r(44,hand+1),r(53,hand-17),r(69,hand-19),r(79,hand-7),r(79,hand+3))
        a.line(GILT,4,r(46,hand-2),r(76,hand-4))
        a.disc(*r(61,hand-18),4,GILT)
    a.disc(84,73,7,WINE,GILT,2)
    a.poly(INK,(0,184),(66,174),(99,180),(168,182),(168,192),(0,192))
    a.line(GILT,3,(3,184),(66,174),(99,180),(164,182))


def a_loose_end(a):
    # Bobbin's hands at the top of the little frame. The tail is only
    # attached by a single thread. A mitten hangs on to the other end.
    a.stars()
    a.halo(83,86,62)
    for x in (34,134):
        a.line(INK,16,(x,39),(x,166))
        a.line(WINE,8,(x+2,41),(x+2,154))
        a.disc(x,39,9,HONEY,INK,2)
        a.disc(x-2,37,4,MILK)
    a.poly(INK,(27,45),(141,45),(141,62),(27,62))
    a.poly(HONEY,(28,46),(137,47),(137,53),(28,55))
    a.poly(INK,(11,143),(154,143),(169,169),(0,169))
    a.line(WINE,6,(9,150),(154,149))
    a.line(HONEY,2,(8,155),(161,155))
    hues = (POP, MINT, MILK)
    x = [58,84,110]
    for col,h in enumerate(hues):
        a.disc(x[col],50,7,h,INK,2)
    # Crossings follow the five strokes of the wool pattern in play.
    slots = [0,1,2]
    for row,outer in enumerate([0,2,0,0,2]):
        y=55+row*17
        for i in [2-outer,1,outer]:
            j=1 if i==outer else outer if i==1 else i
            a.line(INK,10,(x[i],y),(x[j],y+18))
            a.line(hues[slots[i]],5,(x[i],y-1),(x[j],y+18))
        slots[outer],slots[1]=slots[1],slots[outer]
    for j,i in enumerate(slots):
        a.disc(x[j],142,5,hues[i])
    a.line(POP,3,(84,143),(81,169),(105,176),(124,163))
    a.poly(INK,(8,116),(20,108),(35,113),(42,132),(52,136),(54,147),(38,150),(33,165),(11,161))
    a.poly(SEA,(11,119),(20,113),(33,116),(39,138),(50,139),(48,145),(35,146),(28,160),(15,158))
    a.line(MINT,3,(16,128),(21,135),(25,128),(31,136),(34,130))
    a.poly(MILK,(9,157),(34,158),(31,168),(9,166))
    a.line(MILK,2,(24,164),(51,177),(68,169),(57,140))
    a.poly(INK,(109,161),(142,132),(146,113),(140,99),(159,115),(160,139),(143,162),(117,171))
    a.poly(POP,(113,163),(146,132),(150,119),(155,123),(155,138),(140,160),(118,167))
    a.poly(MILK,(143,106),(157,117),(161,132),(152,126),(145,137),(148,121))
    for i in (60,84,108):
        a.line(INK,7,(i-4,23),(i,51))
        a.disc(i-4,21,6,GILT,INK,2)
        a.disc(i-4,21,2,WINE)


def just_the_one(a):
    a.stars()
    a.halo(84,84,63)
    a.poly(PINE,(0,148),(17,133),(52,139),(108,158),(137,132),(168,138),(168,192),(0,192))
    a.poly(MINT,(0,162),(42,150),(106,161),(155,142),(168,147),(168,192),(0,192))
    a.poly(MILK,(0,168),(51,161),(120,172),(168,151),(168,192),(0,192))
    a.poly(INK,(32,153),(35,113),(64,88),(101,92),(131,153),(114,173),(47,171))
    a.poly(RUST,(39,154),(41,117),(66,94),(98,101),(122,157),(114,168),(52,167))
    a.line(INK,9,(108,123),(137,109))
    a.line(GILT,5,(108,123),(137,109))
    for x,y in ((132,102),(141,113)):
        a.disc(x,y,9,GILT,INK,2)
        a.disc(x,y,3,INDIGO)
    a.poly(INK,(25,95),(41,68),(35,20),(73,50),(100,47),(141,19),(125,73),(140,97),(101,109),(80,121),(58,109))
    a.poly(POP,(41,84),(46,69),(41,31),(72,55),(99,53),(133,29),(119,74),(128,94),(82,115))
    a.poly(HONEY,(60,75),(87,58),(114,74),(86,107))
    for i in (-1,1):
        def f(x,y):
            return 84+i*x,y
        a.poly(WINE,f(29,60),f(43,39),f(32,72))
        a.poly(MILK,f(0,101),f(49,82),f(46,95),f(0,118))
        a.line(INK,3,f(20,67),f(32,64))
        a.disc(*f(22,81),9,INK)
        a.disc(*f(22,81),6,WINE,POP,1)
        a.disc(*f(22,79),3,MILK)
        a.disc(*f(19,84),1,GILT)
        a.poly(INK,f(24,123),f(43,129),f(46,155),f(26,155))
        a.poly(POP,f(29,123),f(38,131),f(42,146),f(32,147))
    a.poly(INK,(72,96),(95,96),(84,106))
    a.line(WINE,2,(76,108),(84,105),(92,108))
    a.poly(INK,(56,129),(110,127),(105,161),(83,166),(61,162))
    a.poly(SEA,(60,133),(106,132),(102,157),(83,162),(64,158))
    a.line(MINT,3,(61,136),(103,135))
    for x in range(68,102,7):
        a.line(MILK,1,(x,154),(x+4,154))
    a.poly(INK,(72,131),(72,109),(86,111),(87,121),(96,123),(97,130))
    a.poly(RUST,(75,128),(75,112),(82,113),(85,124),(93,125),(93,128))
    a.line(GILT,2,(74,115),(84,116))
    a.poly(INK,(39,150),(64,150),(66,174),(37,174))
    a.line(HONEY,4,(39,154),(63,154))
    a.disc(116,161,13,INK)
    a.line(INDIGO,5,(8,182),(42,179),(119,181),(161,176))


def give_me_line(a):
    # A glint of last night's rehearsal in the faceplate.
    a.stars()
    a.halo(45, 57, 68)
    for x in (27, 54, 91, 111):
        a.poly(SEA, (x, 0), (x+8, 0), (x+50, 99))
    a.line(INK, 14, (160, 93), (175, 74), (172, 55), (132, 21), (129, -4))
    a.line(HONEY, 7, (160, 93), (174, 74), (171, 55), (131, 21), (128, -4))
    for x, y, r in ((34, 72, 7), (17, 53, 4), (29, 28, 12), (54, 24, 5), (16, 82, 3)):
        a.disc(x, y, r, PINE, MINT, 2)
        a.disc(x-r//3, y-r//3, max(1, r//4), MILK)
    a.poly(INK, (9, 194), (21, 160), (125, 113), (175, 136), (178, 194))
    a.poly(HONEY, (25, 194), (29, 166), (131, 120), (173, 141), (175, 194))
    a.disc(99, 101, 66, HONEY, INK, 5)
    a.disc(97, 100, 60, GILT, WINE, 2)
    a.disc(94, 103, 55, RUST, INK, 3)
    a.disc(86, 107, 53, PINE, HONEY, 5)
    a.disc(85, 107, 46, INK, MILK, 2)
    a.halo(78, 114, 34)
    for i in range(3):
        x, y = 57+21*i, 102-9*(i==1)
        a.poly(SEA, (x-7, 130), (x-6, y), (x, y-6), (x+6, y), (x+7, 130))
        a.disc(x, y+3, 4, MILK)
        a.line(MINT, 2, (x, y+9), (x, 124))
    for i in range(4):
        a.line(SEA, 2, (57+i*3, 132+i*4), (109-i*5, 131+i*4))
    a.poly(MILK, (46, 102), (50, 88), (63, 75), (80, 69), (61, 86))
    a.disc(140, 104, 16, HONEY, INK, 4)
    a.disc(143, 102, 9, GILT, RUST, 3)
    for x, y in ((39, 170), (69, 178), (103, 175), (138, 157), (153, 142)):
        a.disc(x, y, 5, GILT, WINE, 2)


def one_seat_backwards(a):
    # The fire door is in the top of the print. The only empty chair
    # has its back towards us.
    a.stars()
    a.halo(84, 56, 64)
    a.disc(84, 43, 25, GILT, HONEY, 6)
    a.poly(GILT, (62, 43), (106, 43), (106, 95), (62, 95))
    a.line(HONEY, 5, (65, 25), (65, 90))
    a.line(HONEY, 4, (85, 20), (85, 87))
    a.disc(94, 58, 4, WINE)
    a.poly(HONEY, (61, 83), (106, 83), (158, 181), (28, 181))
    for x in (0, 168):
        s = 1 if not x else -1
        a.poly(WINE, (x, 0), (x+s*67, 0), (x+s*26, 66), (x+s*45, 113), (x, 127))
        for j in range(3):
            a.line(RUST, 6, (x+s*(15+19*j), 0), (x+s*(10+6*j), 61), (x+s*(12+14*j), 109))
        a.line(GILT, 6, (x, 73), (x+s*29, 61))
        for i in range(3):
            y, w = 93+26*i, 24+8*i
            a.poly(INK, (x,y), (x+s*w,y+3), (x+s*(w+12),y+33), (x,y+39))
            a.line(SEA, 5, (x,y+4), (x+s*w,y+8))
    a.poly(INK, (52, 187), (56, 101), (125, 170), (125, 187))
    for x in (57, 105):
        a.line(INK, 10, (x, 180), (x, 108))
        a.line(GILT, 4, (x, 177), (x, 111))
    a.poly(INK, (44, 145), (57, 133), (101, 133), (116, 145), (101, 150), (53, 150))
    a.poly(RUST, (47, 144), (66, 136), (97, 136), (110, 144))
    for x in (68, 81, 94):
        a.line(INK, 6, (x, 109), (x, 145))
    a.line(INK, 14, (51, 116), (79, 107), (111, 114))
    a.line(POP, 6, (51, 114), (79, 105), (111, 112))
    a.disc(80, 105, 8, GILT, INK, 3)


def through_the_floor(a):
    # Looking up the shaft past the break in a chain. The last thing
    # through the speaking pipe was the sound of a kettle being poured.
    a.stars()
    a.halo(88, 62, 55)
    a.disc(88, 62, 37, MINT, SEA, 4)
    for x in (60, 77, 94, 111):
        a.poly(PINE, (x, 17), (x+5, 17), (x+4, 97), (x, 105))
    a.line(INK, 7, (35, 69), (148, 51))
    for x, y, r in ((21, 36, 18), (142, 24, 23)):
        a.disc(x, y, r+5, INK)
        a.disc(x, y, r, PINE, HONEY, 3)
        for t in range(6):
            a.line(HONEY, 3, (x,y), polar(x,y,r,t*pi/3))
        a.disc(x, y, 7, GILT, INK, 2)
        for j in range(12):
            u, v = x+(r+2 if x<80 else 2-r), y+12*j
            a.disc(u, v, 6, INK, GILT if j%2 else HONEY, 2)
            a.line(WINE, 4, (u, v), (u, v+10))
    a.poly(INK, (0,99), (56,113), (168,88), (168,192), (0,192))
    a.poly(WINE, (9,117), (143,92), (141,150), (8,170))
    a.poly(RUST, (18,121), (133,99), (131,105), (18,128))
    # The copper bell of the pipe, with a cold blue lip.
    a.line(HONEY, 30, (55,186), (55,145), (77,129))
    a.line(GILT, 6, (47,182), (48,142), (73,125))
    a.poly(POP, (64,125), (72,137), (111,136), (88,74))
    a.disc(104, 102, 32, HONEY, INK, 3)
    a.disc(106, 101, 26, SEA, MINT, 3)
    a.disc(110, 99, 20, INK, PINE, 3)
    for x, y, l in ((122, 73, 14), (133, 83, 16), (138, 96, 14)):
        a.line(MILK, 4, (x, y), (x+l, y-13+(y-73)*.46))
    a.line(PINE, 12, (8,170), (175,144))
    a.line(GILT, 2, (2,164), (171,139))
    for x in range(12,166,13):
        a.disc(x, 172-x*.15, 2, HONEY)


def the_highest_mark(a):
    # A picture of the notch, rather than the people it belonged to.
    # A runner's pencil, still held at arm's length beside it.
    a.stars()
    a.halo(94,70,67)
    a.poly(INK, (-8, 37), (77, 1), (98, 191), (-17, 196))
    a.poly(RUST, (-8, 46), (71, 10), (89, 192), (2, 192))
    for i in range(4):
        x, y = i*20-6, 50-i*10
        a.line(WINE, 4, (x,y), (x+14,y+81), (x+18,198))
        a.line(HONEY, 3, (x-4,y+14), (x+5,y+83), (x+10,193))
    a.poly(HONEY,(23,66),(89,50),(94,59),(26,75))
    a.line(INK, 4, (24,66), (88,50))
    a.line(MILK, 2, (25,69), (88,53))
    for i, y in enumerate((106,119,131,148,155,167)):
        a.line(INK, 3, (48+i*2,y), (83+i,y-8))
        a.line(GILT, 2, (48+i*2,y+3), (83+i,y-5))
    # Two halves of a bow, one tail moved by a draught.
    a.poly(PINE, (76,57), (89,56), (111,98), (95,92), (91,111))
    a.poly(MINT, (83,57), (92,55), (108,95), (96,89), (93,101))
    a.poly(MILK, (87,53), (127,81), (138,74), (132,88), (141,95), (115,93))
    a.poly(SEA, (91,53), (108,28), (117,35), (110,54))
    a.line(MINT, 3, (89,54), (113,37))
    a.poly(GILT, (87,54), (66,36), (61,52), (77,57))
    a.disc(87,55,8,MILK,INK,2)
    a.flare(91,47,MILK,9)
    a.poly(INK, (99,60), (127,70), (174,137), (172,182), (111,91))
    a.poly(MILK, (101,63), (126,73), (115,86))
    a.poly(INDIGO, (98,60), (110,65), (105,70))
    a.poly(GILT, (115,85), (127,72), (174,137), (170,156))
    a.line(POP, 5, (122,85), (173,151))
    a.poly(PINE, (122,156), (147,113), (178,122), (178,200), (120,200))
    for i in range(3):
        a.line(POP, 14, (140-i*12,116+i*12), (163-i*10,139+i*13))
        a.line(HONEY, 4, (139-i*12,112+i*12), (158-i*10,132+i*13))


def three_hands(a):
    # Paper, the seed on the sail, and Tuck's light caught between.
    a.stars()
    a.halo(92, 72, 56)
    a.disc(92, 72, 40, HONEY, RUST, 4)
    a.disc(92, 72, 34, GILT)
    for y, c in ((114, PINE), (145, SEA), (172, INK)):
        a.poly(c, (0,y+17), (70,y-8), (130,y), (168,y-15), (168,192), (0,192))
        for i in range(4):
            x = 13+i*46
            a.line(MINT, 2, (x,y+12-i*4), (x+14,y+9-i*4))
    a.poly(INK, (15,98), (65,106), (97,52), (109,96), (158,80), (124,140), (51,148))
    a.poly(MILK, (43,128), (96,59), (120,122))
    a.poly(MINT, (96,59), (120,122), (91,127))
    a.poly(POP, (23,104), (100,117), (151,87), (120,135), (54,143))
    a.poly(WINE, (55,137), (149,90), (118,133))
    a.line(PINE, 4, (96,68), (92,39))
    a.poly(MINT, (93,45), (61,41), (53,24), (79,26))
    a.poly(SEA, (93,39), (101,20), (125,17), (119,31))
    a.flare(38,75,MILK,11)
    a.flare(127,62,MILK,7)


def two_thousand(a):
    a.stars()
    a.halo(74, 98, 60)
    a.disc(74, 98, 46, MILK, HONEY, 4)
    a.poly(INK, (0,116), (61,128), (134,111), (168,116), (168,192), (0,192))
    for x,y,s in ((16,122,0.5),(140,119,0.79),(46,129,0.64),(116,128,0.56),(85,131,1.0)):
        a.line(GILT, 3, (x,y-3), (x-4,y+15), (x+7,y+25), (x-5,y+43))
        a.line(RUST, 2, (x-2,y+16), (x-15,y+21), (x-18,y+30))
        a.line(RUST, 2, (x+5,y+26), (x+17,y+32))
        a.line(PINE, 6, (x,y), (x+5,y-27*s), (x-8,y-49*s),(x,y-89*s))
        for sign, i in ((-1,0),(1,1),(-1,2),(1,3)):
            u=x+4-i*2
            v=y-(30+14*i)*s
            def point(dx,dy):
                return (u+sign*dx*s, v+dy*s)
            a.poly(PINE,point(0,0),point(12,-17),point(42,-23),point(30,-4),point(22,2))
            a.poly(MINT,point(1,0),point(12,-14),point(40,-21),point(18,-6))
    a.flare(84,32,GILT,12)


def main():
    pages = [(morning, WINE, POP), (tune, INDIGO, SEA), (road, PINE, MILK),
             (wheel, INK, SEA), (school, INK, PINE), (band, INDIGO, WINE),
             (rime, INDIGO, POP), (grove, INDIGO, SEA), (fox, WINE, HONEY),
             (meal, INDIGO, POP), (post, PINE, SEA), (tern, INDIGO, SEA),
             (shell_house, INDIGO, SEA), (shepherd, WINE, POP), (refusal, INK, SEA),
             (hanging_sky, INDIGO, PINE), (unopened, WINE, POP),
             (noon_cage, INDIGO, RUST), (small_lamp, INK, SEA),
             (white_tines, INDIGO, SEA), (pocket_heavens, WINE, PINE), (two_receivers, INDIGO, POP),
             (one_lamp, INDIGO, SEA), (drowned_bell, INDIGO, POP),
             (low_lamp, INDIGO, POP),
             (river_keeper, INDIGO, SEA), (deep_sleeper, SEA, INK),
             (reed_sleep, INDIGO, SEA), (last_ring, INDIGO, POP), (potters_cut, INK, PINE)]
    pages[27:27] = [(hold_still, INDIGO, SEA), (cross_hedge, INDIGO, WINE), (one_word, INDIGO, WINE)]
    pages[30:30] = [(boots_on_the_step, INDIGO, POP), (big_copper, INK, WINE)]
    pages[32:32] = [(warm_walls, INDIGO, WINE), (what_the_cup_heard, INK, SEA), (still_digging, INK, WINE)]
    pages[35:35] = [(town_that_whispers, INDIGO, PINE), (the_low_song, INK, WINE), (afraid_of_the_dark, INK, WINE)]
    pages[38:38] = [(the_sea_gives_it_back, INDIGO, SEA), (the_small_chair, INK, WINE), (nice_to_look_at, INDIGO, WINE)]
    pages[41:41] = [(one_lit_window, INDIGO, WINE), (the_same_cough, INK, WINE), (behind_the_curtain, INDIGO, WINE)]
    pages[44:44] = [(five_chairs, INDIGO, INK), (he_got_up, WINE, POP), (shared_dawn, INDIGO, SEA), (returned_hours, INDIGO, WINE), (untied_rope, INK, SEA), (same_road, INDIGO, WINE), (gap_in_the_stars, INDIGO, SEA), (ready_or_not, INK, WINE), (not_a_house, INDIGO, WINE), (count_the_legs, INK, SEA), (middle_high_low, INDIGO, SEA), (in_case_somebody_came, INK, SEA), (who_stands_behind_whom, INK, SEA), (trying_not_to_laugh, INDIGO, POP), (starting_with_the_washing_up, SEA, POP), (a_very_good_lantern, INK, INDIGO), (kites_boats_trains_and_cake, POP, SEA), (the_one_who_went_first, INDIGO, WINE), (ready_or_not, INDIGO, PINE), (the_ones_that_are_us, INK, INDIGO)]
    pages[64:64] = [(slightly_late, WINE, POP), (somebody_lit_theirs, INDIGO, WINE)]
    pages[66:66] = [(warm_as_toast, WINE, POP), (by_the_smile, INDIGO, WINE)]
    pages[68:68] = [(more_to_it, WINE, POP), (nobody_kept_still, INDIGO, WINE)]
    pages[70:70] = [(all_the_way, INDIGO, SEA), (in_its_place, WINE, POP)]
    pages[72:72] = [(storm_with_a_name, INDIGO, WINE), (through_the_middle, INDIGO, SEA)]
    pages[74:74] = [(a_red_bow, INDIGO, SEA), (the_reeds, WINE, INDIGO)]
    pages[76:76] = [(blue_slates, INDIGO, SEA), (no_deliveries, INDIGO, WINE)]
    pages[78:78] = [(ferry_glass, INDIGO, PINE), (last_line, WINE, POP)]
    pages[80:80] = [(only_key, INDIGO, PINE), (little_river, WINE, GILT)]
    pages[82:82] = [(pierced_star, INDIGO, WINE), (five_buttons, SEA, WINE)]
    pages[84:84] = [(velvet_antlers, WINE, PINE), (both_handles, INDIGO, SEA)]
    pages[86:86] = [(a_loose_end, PINE, WINE), (just_the_one, INDIGO, PINE)]
    pages[88:88] = [(through_the_floor, PINE, INDIGO), (the_highest_mark, INDIGO, SEA)]
    pages[90:90] = [(give_me_line, PINE, INDIGO), (one_seat_backwards, INDIGO, WINE)]
    pages[92:92] = [(three_hands, INDIGO, SEA), (two_thousand, PINE, WINE)]
    # The next three are the loose clue drawings. Keep their seeds and
    # every old story print unchanged, including the jigsaw subjects.
    from afterword import AFTERWORD, MY_ROAD, thorn_lamp
    pages[94:94] = AFTERWORD
    pages.append((thorn_lamp, INDIGO, SEA))
    assert len(pages) == 139
    pages.extend(MY_ROAD)
    assert len(pages) == 144
    # As many rows as it takes. The game counts the same way.
    art = Image.new("RGB", (W*8, H*((len(pages)+7)//8)), INK)
    for i, (carve, top, bottom) in enumerate(pages):
        page = Print(i if i<12 else i+3 if i<27 else i+15 if i<50 else i-38 if i<52 else i+60 if i<82 else i-68 if i<84 else i+58 if i<86 else i+74 if i<90 else i+86 if i<92 else i+91 if i<94 else i+106 if i<135 else i-119, top, bottom)
        carve(page)
        art.paste(page.finish(), (i%8*W, i//8*H))
    target = Path("build")
    target.mkdir(exist_ok=True)
    art.save(target / "chapters.png")
    (target / "chapters.bin").write_bytes(art.tobytes())


if __name__ == "__main__":
    main()
