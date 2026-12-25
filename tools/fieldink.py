"""Original field-guide plates. Work in pen paths on 248 by 216 paper.
A plate is its own small palette and a run stream. The game tints this
same print for an early sighting and decodes just one leaf at a time.
"""

from math import cos, sin, pi, hypot
from pathlib import Path
from struct import pack
from random import Random
import re
import sys
from PIL import Image, ImageDraw

from folio import everybody, load

W, H, S = 248, 216, 4
PAPER, WHITE, BUTTER, INK = "#f6e4bd", "#fff9e0", "#ffe49b", "#402f39"
RED, CLAY, BRICK, WALNUT, ROSE = "#d85837", "#b9673e", "#943d30", "#6d3931", "#f69d77"
DARK, SLATE, IRON, LILAC = "#20293b", "#39455c", "#68728a", "#9984a5"
BLUE, TEAL, ICE, LAGOON = "#285785", "#207675", "#83d7ce", "#318da2"
SUN, GOLD, BRASS, TAN = "#ffd15c", "#eda03b", "#99552e", "#d79960"
REED, SAGE, STEM, WASH = "#476446", "#849358", "#867246", "#e8cd98"
subjects = {}


def artist(*keys):
    def add(f):
        for key in keys:
            if key in subjects:
                raise ValueError(key)
            subjects[key] = f
        return f

    return add


def xy(x, y):
    return round(x * S), round(y * S)


def line(color, w, *pts):
    pen.line([xy(x, y) for x, y in pts], color, width=max(1, round(S * w)), joint="curve")


def fill(color, pts, edge=INK, w=1.85):
    if color:
        pen.polygon([xy(x, y) for x, y in pts], color)
    if edge:
        line(edge, w, *pts, pts[0])


def points(s):
    if not isinstance(s, str):
        return s
    args = iter(re.findall(r"[CQ]|-?[\d.]+", s))
    out = []
    for token in args:
        if token not in ("C", "Q"):
            out.append((float(token), float(next(args))))
            continue
        n = 2 if token == "Q" else 3
        knots = [out[-1]] + [(float(next(args)), float(next(args))) for _ in range(n)]
        for j in range(1, 19):
            t = j / 18
            seq = knots
            while len(seq) > 1:
                seq = [
                    (x * (1 - t) + u * t, y * (1 - t) + v * t)
                    for (x, y), (u, v) in zip(seq, seq[1:])
                ]
            out.append(seq[0])
    return out


def coat(c, s, edge=INK, w=1.85):
    fill(c, points(s), edge, w)


def wash(c, s):
    coat(c, s, None)


def trace(c, w, s):
    line(c, w, *points(s))


def dot(x, y, r, color, rim=None, w=1.4, h=None):
    h = r if h is None else h
    pen.ellipse((*xy(x - r, y - h), *xy(x + r, y + h)), color, outline=rim, width=round(S * w))


def ray(x, y, r, angle):
    return x + r * cos(angle), y + r * sin(angle)


def eye(x, y, r=5, iris=GOLD, facing=1):
    dot(x, y, r * 1.25, INK)
    dot(x, y, r, iris)
    dot(x + facing * r * 0.12, y, r * 0.78, DARK)
    dot(x + facing * r * 0.34, y - r * 0.39, r * 0.32, WHITE)
    if r > 6:
        dot(x - facing * r * 0.46, y + r * 0.28, r * 0.14, WHITE)


def flower(x, y, r, c):
    for i in range(5):
        u, v = ray(x, y, r * 0.6, i * pi * 0.4)
        dot(u, v, r * 0.44, c, WALNUT, 0.61)
    dot(x, y, r * 0.37, SUN)


def plume(a, b, width, c, edge=INK, inner=None):
    x, y = a
    u, v = b
    d = hypot(u - x, v - y)
    s, t = (y - v) * width / d, (u - x) * width / d
    h, k = 0.48 * x + 0.52 * u, 0.48 * y + 0.52 * v
    coat(c, f"{x} {y} Q{h + s} {k + t} {u} {v} Q{h - s} {k - t} {x} {y}", edge, 1.2)
    if inner:
        line(inner, 0.76, (x, y), (x * 0.31 + u * 0.69, y * 0.31 + v * 0.69))


def foot(x, y, c, kind):
    if kind == "step":
        for i in (-1, 1):
            plume((x + i * 1.3, y), (x + i * 4, y - 9), 5.6, c, None)
        return
    if kind == "bird":
        for i in (-1, 0, 1):
            line(c, 1.7, (x, y), (x + i * 6, y - (6 if i else 10)))
        line(c, 1.5, (x, y), (x - 1.8, y + 3))
        return
    dot(x, y, 3.5, c, h=2.9)
    for i in (-1, 0, 1):
        dot(x + i * 3.9, y - (4.2 if i else 6.5), 1.63, c, h=2.1)


def setting(k, kind):
    # Different washes identify sky, water, forest, night and workshop.
    global pen
    img = Image.new("RGB", (W * S, H * S), PAPER)
    pen = ImageDraw.Draw(img)
    rng = Random(k * 119 + 28)
    tone, far, mid = {
        "water": ("#c9d8ba", "#a7c0a6", "#8ba98e"),
        "stone": ("#dfc49b", "#ca9f77", "#b38d65"),
        "ice": ("#cedfc9", "#9ebfb5", "#809f9c"),
        "night": ("#405271", "#364764", "#2c3e51"),
        "hill": ("#eec18b", "#dca370", "#b07e61"),
        "grass": ("#f3d599", "#cdbe7e", "#a7a460"),
    }[kind]
    dot(121, 107, 88, tone)
    for i in (88, 92):
        dot(121, 107, i, None, STEM, 0.6)
    if kind == "stone":
        for i in range(36):
            a = i * pi / 18
            line(
                STEM,
                1.6 if i % 3 == 0 else 0.73,
                ray(121, 107, 78 if i % 3 == 0 else 83, a),
                ray(121, 107, 90, a),
            )
        for r in (23, 35, 60, 65):
            dot(121, 107, r, None, mid, 1.4)
        for i in range(6):
            a = pi * i / 3
            line(far, 2, ray(121, 107, 10, a), ray(121, 107, 78, a))
    elif kind == "night":
        dot(174, 68, 17, BUTTER)
        dot(180, 60, 16, tone)
        for i in range(48):
            x, y = ray(121, 107, rng.uniform(30, 84), rng.random() * pi * 2)
            dot(x, y, rng.choice((0.7, 1, 1.6)), PAPER)
    else:
        dot(86, 62, 22, WHITE)
        for dy in (0, 9, 18):
            x = rng.randrange(47, 135)
            line(PAPER, 2, (x, 55 + dy), (x + rng.randrange(19, 70), 55 + dy))
    if kind in ("hill", "ice", "grass", "night"):
        for n in range(7):
            x = rng.randrange(60, 190)
            y = rng.randrange(53, 111) + (40 if kind in ("night", "grass") else 0)
            wash(far, [(x - 30, 140), (x, y), (x + 37, 140)])
            wash(mid, [(x, y), (x + 12, 140), (x + 37, 140)])
            if kind == "ice":
                wash(WHITE, [(x, y), (x - 7, y + (140 - y) / 4), (x + 1, y + 8), (x + 8, y + 17)])
    if kind == "water":
        for y in range(98, 189, 8):
            w = (88**2 - (107 - y) ** 2) ** 0.5
            line(far, 2, (121 - w, y), (121 + w, y))
    if kind == "grass":
        for x in (34, 48, 188, 206, 213):
            y = rng.randrange(102, 148)
            trace(STEM, 1.5, f"{x} 180 Q{x + 4} 150 {x - 6} {y}")
            for i in range(4):
                dx = -1 if i % 2 else 1
                plume((x - 2, y + i * 7 + 21), (x - 4 + dx * 14, y + i * 7 + 4), 7, SAGE, REED)
            flower(x - 6, y, 4, WHITE if k % 2 else ROSE)
    for i in range(15):
        x = rng.randint(20, 202)
        y = rng.randint(178, 194)
        line(mid if i % 2 else STEM, 0.8, (x, y), (x + rng.randint(4, 27), y - 1))
    return img


def finish(img, track=None):
    if track:
        for n in range(3):
            foot(12 + (n % 2) * 11 + n * 3, 130 - n * 17, WALNUT, track)
    return img.resize((W, H), Image.Resampling.LANCZOS)


@artist("MEADOW_HARE", "LEAF_REED")
def hare(n, key):
    tame = key == "LEAF_REED"
    p = setting(n, "grass")
    fur = "#da8e52" if tame else "#bd8156"
    back = BRICK if tame else "#85513e"
    dot(60, 163, 16, WHITE, INK)
    coat(back, "132 142 Q142 172 155 175 Q167 174 170 183 L120 184")
    coat(
        fur,
        "63 169 C44 137 72 100 113 101 Q138 98 142 80 L174 102 Q174 126 151 152 L153 174 Q172 175 163 185 L132 186 L120 176 C106 189 74 189 63 169",
    )
    wash(
        WHITE,
        "144 109 Q166 109 169 95 Q174 125 151 151 L153 175 Q166 175 165 183 L133 185 Q134 165 116 158 Q140 154 144 109",
    )
    coat(fur, "137 88 Q93 35 111 17 C128 2 150 53 151 82")
    wash(ROSE, "141 79 Q108 36 117 23 Q131 28 141 79")
    coat(fur, "148 82 C148 35 176 7 184 19 C194 43 169 70 165 83")
    wash(ROSE, "154 78 C162 38 180 19 178 31 Q172 65 154 78")
    for x in (111, 174):
        trace(WALNUT, 1.4, f"{x - 2} 33 l{x + 7} 28")
    coat(
        fur,
        "127 96 C125 67 159 60 175 77 Q182 83 184 92 L195 102 Q195 120 169 121 Q137 128 127 107",
    )
    wash(BUTTER, "142 104 Q169 110 181 92 L194 103 Q192 122 164 120 Q145 118 142 104")
    coat(WALNUT, "187 99 Q202 97 194 107 Q191 107 187 99")
    trace(INK, 1.1, "191 106 Q186 113 180 109")
    trace(WHITE, 2.1, "153 86 Q157 79 167 81")
    eye(163, 91, 7)
    for j in range(3):
        line(WALNUT, 0.85, (179, 103 + j * 3), (209 - j * 3, 98 + j * 9))
    trace(
        INK, 2, "81 166 C64 126 114 109 124 141 Q127 156 110 169 L134 172 Q144 183 135 185 L99 185"
    )
    wash(back, "74 165 Q73 140 85 135 Q79 162 110 168 Q104 175 82 173")
    for x in range(82, 118, 9):
        trace(BUTTER, 1.6, f"{x} 122 l{x + 4} 116")
    if tame:
        coat(TEAL, "129 104 Q144 123 169 123 L166 135 Q132 133 124 114")
        dot(155, 135, 6, SUN, WALNUT)
        dot(156, 133, 2, WHITE)
        for j in range(3):
            flower(37 + j * 17, 184 - j % 2 * 10, 8, LAGOON)
    return finish(p, "paw")


def antler(x, y, side, rack):
    s = side
    for color, size in ((INK, 7), (GOLD, 4)):
        trace(
            color, size, [(x, y), (x + 9 * s, y - 16), (x + 21 * s, y - 20), (x + 26 * s, y - 33)]
        )
        if rack:
            trace(
                color, size - 1, [(x + 10 * s, y - 16), (x + 10 * s, y - 31), (x + 17 * s, y - 40)]
            )
            trace(
                color, size - 2, [(x + 20 * s, y - 20), (x + 32 * s, y - 19), (x + 42 * s, y - 26)]
            )
        else:
            trace(color, size - 1, [(x + 8 * s, y - 14), (x + 5 * s, y - 24)])
    dot(x + 26 * s, y - 33, 3, BUTTER, INK, 1)
    dot(x + 26 * s, y - 33, 1, WALNUT)


@artist("WIND_FAWN", "FLINT_IBEX", "LEAF_ROWAN", "LEAF_MALLOW")
def hart(n, key):
    goat, young = key == "FLINT_IBEX", key == "WIND_FAWN"
    mail, bride = key == "LEAF_ROWAN", key == "LEAF_MALLOW"
    p = setting(n, "hill" if goat or mail else "grass")
    hide = WHITE if bride else "#9c5534" if mail else CLAY if young else "#ad7054"
    shade = "#c69c75" if bride else WALNUT
    coat(shade, "76 124 L86 153 L76 177 L82 184 L67 184 L73 152 L59 130")
    coat(shade, "127 119 L145 146 L167 168 L162 181 L155 173 L146 161 L132 154 L116 124")
    coat(hide, "72 109 Q46 104 42 82 Q66 85 74 105")
    coat(
        hide,
        "59 125 C46 89 89 93 112 97 Q145 103 151 72 L157 59 L183 66 C170 104 180 132 143 140 Q124 142 90 135 L70 147",
    )
    wash(BUTTER, "159 83 Q177 105 138 123 Q118 134 94 126 L79 114 L87 131 Q164 161 169 108 L174 85")
    coat(
        hide,
        "94 123 Q95 140 66 149 L58 177 L63 184 L47 184 L54 162 L55 144 L61 132 Q52 122 60 111",
        INK,
        1.7,
    )
    wash(shade, "60 119 Q68 132 80 129 Q76 141 59 146")
    coat(hide, "151 120 L143 150 L141 180 Q154 186 150 188 L132 188 L132 155 L120 124")
    for x, y in ((49, 185), (132, 188), (68, 184)):
        coat(DARK, f"{x} {y - 8} L{x + 7} {y - 8} L{x + 14} {y} L{x - 2} {y}")
    if goat:
        for x, v in ((172, 75), (157, 49)):
            coat(DARK, f"{x} 64 Q{x - 4} 15 {v} 28 Q{x - 3} 3 {x + 12} 61")
            for i in range(4):
                line(TAN, 1.45, (x - 2 - i * 6, 53 - i * 7), (x + 7 - i * 5, 50 - i * 7))
        coat(WHITE, "155 85 L180 81 L166 103 L163 95 L154 108 L155 90")
    else:
        antler(161, 61, -1, not young)
        if young:
            coat(GOLD, "174 62 L180 42 L186 44 L183 64")
            dot(183, 43, 4, BUTTER, INK, 1)
            dot(183, 43, 2, DARK)
        else:
            antler(174, 64, 1, True)
    coat(hide, "163 65 Q143 42 119 52 Q130 75 159 73")
    wash(ROSE, "151 66 Q143 57 126 55 Q139 66 151 66")
    coat(hide, "172 62 Q183 46 209 48 Q196 66 181 72")
    coat(hide, "150 75 Q148 54 168 55 Q184 56 188 74 L202 84 Q205 97 190 98 Q166 98 150 78")
    wash(WHITE, "158 78 Q175 89 198 83 Q199 101 174 92")
    trace(INK, 1.3, "198 91 Q191 94 187 91")
    trace(shade, 2.5, "161 67 Q166 63 174 66")
    eye(169, 74, 6)
    dot(199, 85, 5, DARK, h=4)
    if young:
        for j in range(8):
            dot(67 + j * 6, 106 + 6 * (j % 2), 2.5, WHITE)
    if mail:
        coat(TEAL, "78 96 L122 96 L115 132 L78 126")
        coat(BRICK, "71 99 L117 98 L113 108 L73 107")
        coat(BRASS, "80 107 L109 107 L111 128 L80 125")
        trace(BUTTER, 2, "81 109 L96 117 L109 109")
        dot(96, 117, 2, SUN)
    if bride or mail:
        trace(INK, 8, "144 88 Q153 99 171 104")
        trace(RED, 5, "144 88 Q153 99 171 104")
        dot(166, 108, 5, GOLD, INK)
        if bride:
            for i in range(10):
                flower(65 + i * 10, 101 + sin(i) * 6, 6, (RED, WHITE, GOLD)[i % 3])
            for j in range(4):
                flower(151 + 9 * j, 59 + (j % 2) * 4, 5, RED)
    return finish(p, "step")


@artist("FOLD_LAMB")
def lamb(n, key):
    p = setting(n, "grass")
    for x in (60, 81, 132, 155):
        coat(BRASS if x % 3 else WALNUT, f"{x} 121 L{x + 13} 121 L{x + 8} 183 L{x - 3} 182")
        wash(DARK, f"{x - 3} 177 L{x + 8} 176 L{x + 14} 184 L{x - 5} 185")
    for c, dy in ((WALNUT, 0), (WHITE, -3)):
        for x, y, r in (
            (48, 97, 23),
            (73, 82, 26),
            (113, 79, 31),
            (138, 90, 29),
            (146, 122, 32),
            (107, 130, 30),
            (78, 125, 30),
            (57, 122, 27),
            (99, 103, 50),
        ):
            dot(x, y + dy, r, c)
    for j in range(4):
        for i in range(3):
            x, y = 51 + j * 23 + 4 * (i % 2), 84 + i * 22 + 4 * sin(i + j)
            trace(TAN, 1.3, f"{x} {y} C{x - 5} {y - 16} {x + 21} {y - 10} {x + 13} {y - 1}")
    coat(CLAY, "148 81 Q126 53 106 84 Q125 92 148 90")
    coat(CLAY, "182 83 Q198 56 221 76 Q216 92 186 90")
    coat(TEAL, "124 109 Q156 140 179 110 L177 129 Q152 149 126 121")
    dot(151, 141, 9, SUN, INK)
    dot(151, 144, 3, WALNUT)
    coat(WALNUT, "132 76 Q163 44 188 72 Q197 88 179 114 Q161 135 147 113 Q131 102 132 76")
    dot(163, 109, 16, TAN, h=11)
    wash(DARK, "156 105 L170 105 L163 112")
    for x in (148, 179):
        eye(x, 92, 5)
    for x, y, r in ((137, 67, 15), (149, 56, 14), (169, 58, 17), (185, 69, 12), (161, 71, 13)):
        dot(x, y, r, WHITE, BRASS, 1.1)
    return finish(p, "step")


@artist("LOCKET_OWL", "LEAF_CLACK")
def owl(n, key):
    clock = key == "LEAF_CLACK"
    p = setting(n, "stone" if clock else "night")
    hood = BRASS if clock else BLUE
    plume((123, 122), (126, 201), 46, hood)
    coat(WALNUT, "22 160 Q99 170 185 166 L224 157 L224 171 Q173 191 33 172")
    if not clock:
        coat(TEAL, "42 161 L53 162 L57 174 L44 173")
    dot(124, 119, 49, hood, INK, 2, 60)
    dot(124, 131, 35, BUTTER, INK, 1.4, 43)
    if clock:
        for r, c in [(28, GOLD), (24, DARK), (18, RED), (12, WHITE), (8, RED)]:
            dot(124, 134, r, c, INK)
        for x, h, s in ((66, 125, 1), (185, 104, -1)):
            coat(GOLD, f"{x - 14} {h + 3} L{x + 14} {h + 3} L{x + 16} {h + 25} L{x - 16} {h + 25}")
            dot(x, h, 21, BRICK, INK, 2)
            dot(x + 3, h - 5, 15, RED)
            dot(x + 12 * s, h + 5, 10, RED, INK)
            trace(ROSE, 2, f"{x - 8} {h - 9} Q{x - 1} {h - 17} {x + 6} {h - 11}")
    else:
        for y in (117, 136, 154):
            for x in (106, 125, 144):
                wash(CLAY, [(x - 6, y), (x, y + 3), (x + 6, y), (x, y + 10)])
        for d in (-1, 1):
            u = 124 + d * 42
            for i in range(4):
                plume((u, 95), (u + d * (17 - i * 6), 158 + i * 3), 20, hood, DARK, ICE)
    for x in (99, 143):
        for i in (-1, 0, 1):
            trace(INK, 6, f"{x + 6 * i} 176 Q{x + 6 * i - 2} 162 {x + 6 * i + 2} 163")
            trace(GOLD, 3.6, f"{x + 6 * i} 175 Q{x + 6 * i - 2} 162 {x + 6 * i + 2} 163")
    coat(hood, "62 65 Q71 23 122 24 Q178 23 186 68 Q189 109 124 118 Q60 108 62 65")
    if clock:
        coat(GOLD, "57 51 L82 32 L111 34 L124 10 L137 35 L161 32 L189 51 L128 76")
        for x in (112, 126, 140):
            dot(x, 40, 3, WHITE)
    else:
        for x in range(90, 163, 13):
            plume((x, 39), (x + 1, 49 + 4 * cos(x)), 5, ICE, None)
    coat(WHITE, "124 61 C82 16 36 95 124 115 C210 95 167 16 124 61", BRASS, 2)
    for i in (-1, 1):
        x = 124 + i * 28
        dot(x, 76, 20, hood, INK)
        eye(x, 76, 13, SUN, -i)
        trace(DARK, 2.4, [(x + i * 20, 56), (x, 51), (x - i * 17, 63)])
    coat(GOLD, "114 84 L124 76 L134 84 L124 101")
    if clock:
        coat(TEAL, "56 25 L190 25 L207 35 L118 44 L41 37")
        trace(GOLD, 3, "53 34 L188 32")
        dot(122, 33, 7, SUN, TEAL)
    return finish(p, "bird")


@artist("BARLEY_GOOSE")
def goose(n, key):
    p = setting(n, "grass")
    for x in (100, 125):
        coat(
            RED,
            f"{x} 131 L{x + 11} 134 L{x + 6} 168 L{x + 24} 177 L{x + 19} 178 L{x + 22} 182 L{x - 3} 180",
        )
    coat(
        WHITE,
        "147 67 C122 99 147 93 98 87 Q62 88 30 72 L43 92 L33 90 Q75 154 128 148 C199 142 151 83 192 62 Q190 32 147 67",
    )
    wash(TAN, "45 100 Q79 144 143 123 Q163 117 165 96 Q170 137 135 144 Q88 154 45 100")
    for i in range(5):
        plume(
            (137 - i * 3, 111 + i * 2),
            (29 + i * 6, 71 + i * 11),
            24,
            BRASS if i == 0 else CLAY,
            INK,
            BUTTER,
        )
    coat(GOLD, "79 99 Q130 78 140 114 Q114 109 99 116 L107 108 L83 110 L91 104")
    for x in (116, 128):
        dot(x, 100 + (x - 114) * 0.5, 2, BUTTER)
    coat(CLAY, "145 74 C146 27 181 16 198 44 Q203 83 174 91 Q153 86 145 74")
    wash(WHITE, "149 65 Q154 48 174 56 L195 54 Q198 67 175 76 Q157 74 149 65")
    coat(GOLD, "191 47 Q198 55 222 55 Q235 64 194 70 L185 65")
    trace(INK, 1.45, "190 60 Q214 66 224 58")
    eye(174, 48, 6.3)
    trace(BUTTER, 2.3, "164 39 Q176 30 184 39")
    trace(TEAL, 6, "145 79 Q154 92 174 95")
    for i in range(4):
        x = 176 + i * 9
        trace(STEM, 1.7, [(x, 187), (x - 10, 117), (x - 13, 111)])
        for j in range(6):
            y = 145 - j * 5 + sin(i) * 6
            plume((x - 5, y), (x + 7 - 23 * (j % 2), y - 11), 6.5, GOLD, BRASS)
    return finish(p, "bird")


def feathers(a, b, x, y, span, c, edge):
    for i in range(8):
        dest = (x + span * i / 7, y + 4 * i + sin(i * 0.45) * 9)
        plume((a + span * i * 0.025, b + i * 2), dest, 18, c if i % 3 else edge, INK, BUTTER)


@artist("SKIMMER")
def kite(n, key):
    p = setting(n, "water")
    back, front, tip = BLUE, LAGOON, TEAL
    feathers(133, 99, 222, 15, -41, front, back)
    coat(front, "123 86 Q151 25 206 41 Q181 57 160 101")
    trace(BUTTER, 2, "144 74 Q168 47 196 45")
    plume((93, 113), (20, 120), 15, back)
    plume((103, 117), (26, 153), 21, tip)
    coat(
        front,
        "62 114 Q87 109 106 96 C130 82 153 66 183 100 L187 118 Q158 126 148 135 Q124 145 98 125 L64 124",
    )
    wash(WHITE, "87 120 Q153 134 164 101 L183 115 Q139 147 117 132")
    coat(back, "146 103 Q155 74 184 90 L191 100 Q167 98 155 115")
    coat(GOLD, "183 100 L225 132 L183 114")
    trace(INK, 1.1, "184 108 L213 125")
    eye(175, 99, 5.3)
    for x in (105, 116):
        trace(WALNUT, 2, f"{x} 131 L{x - 9} 141 L{x - 20} 141 L{x - 21} 144")
    feathers(120, 99, 12, 12, 50, front, back)
    coat(back, "122 109 Q125 54 90 44 L65 40 L43 36 Q60 94 123 112")
    for i in range(5):
        plume((121, 101), (57 + i * 11, 45 + sin(i) * 4), 12, front, tip, WHITE)
    for x, y, r in ((168, 162, 43), (123, 183, 36)):
        dot(x, y, r, None, TEAL, 1.6, h=6)
        dot(x, y, r - 14, None, WHITE, 1.5, h=2)
    return finish(p, "bird")


@artist("KETTLE_CRAB")
def kettle(n, key):
    p = setting(n, "water")
    for d in (-1, 1):
        for j in range(3):
            x = 125 + d * (52 - j * 12)
            coat(
                RED,
                [
                    (125 + d * 19, 142),
                    (x + d * 24, 123 + j * 15),
                    (x + d * 39, 170 + j * 11),
                    (x + d * 24, 157 + j * 14),
                    (x + d * 20, 141 + j * 13),
                    (125 + d * 20, 162),
                ],
            )
    trace(DARK, 16, "86 68 C24 16 27 118 76 109")
    trace(GOLD, 11, "86 68 C24 16 27 118 76 109")
    coat(BLUE, "166 86 C213 105 188 37 229 54 L223 66 Q220 128 166 121")
    coat(GOLD, "205 48 L233 51 L229 63 L205 60")
    coat(LAGOON, "69 56 L180 56 C188 75 215 110 162 142 L84 142 Q33 116 69 56")
    wash(BLUE, "54 95 C66 120 163 144 193 85 Q199 119 160 140 L87 140 Q53 127 54 95")
    coat(BUTTER, "60 75 Q124 90 188 73 L192 90 Q117 112 57 92")
    for i in range(7):
        x = 70 + i * 18
        y = 86 + 5 * sin(i * pi / 6)
        wash(CLAY, [(x - 6, y), (x, y - 6), (x + 6, y), (x, y + 6)])
    coat(GOLD, "55 56 Q123 9 193 56 Q129 76 55 56")
    dot(124, 35, 12, BRASS, INK)
    dot(123, 33, 6, SUN)
    trace(BRICK, 2.6, "66 51 Q123 67 183 52")
    coat(BRASS, "73 130 L170 130 L179 143 L167 145 L138 139 L111 144 L74 144")
    dot(125, 154, 36, CLAY, INK, 1.8, 23)
    for x in (107, 143):
        trace(DARK, 8, f"{x} 154 L{x} 135")
        eye(x, 132, 9, SUN)
    trace(DARK, 1.7, "116 156 Q125 162 134 156")
    coat(RED, "97 166 C74 120 46 160 65 182 L72 160 L80 181 L93 173")
    coat(RED, "150 164 Q192 133 185 179 L172 168 L177 187 Q148 186 150 164")
    return finish(p)


@artist("LEAF_BRASS")
def brass(n, key):
    p = setting(n, "water")
    coat(TEAL, "91 201 L96 154 L156 154 L160 201")
    coat(BUTTER, "104 199 L107 153 L146 153 L148 199")
    coat(GOLD, "79 148 L175 148 L178 164 L76 164")
    for x in (108, 136):
        trace(INK, 9, [(x, 129), (x, 147), (x + 9, 147)])
        trace(RED, 5, [(x, 127), (x, 148), (x + 9, 148)])
    for dy in (0, 16):
        plume((89, 100), (21, 67 + dy), 17, BRICK)
    coat(RED, "63 80 Q97 55 157 72 Q189 86 154 126 Q110 157 74 113")
    wash(WHITE, "101 124 Q158 130 151 74 L167 80 Q182 132 124 135")
    dot(154, 66, 42, RED, INK, 2, 39)
    plume((152, 45), (95, 17), 15, RED)
    plume((140, 52), (92, 36), 16, GOLD)
    wash(GOLD, "111 63 Q144 49 190 65 L189 82 Q152 91 111 63")
    wash(WHITE, "124 84 Q145 91 184 79 Q176 117 135 108")
    coat(GOLD, "180 59 L222 75 L178 81")
    trace(INK, 1.5, "181 72 L214 75")
    eye(158, 63, 11, BUTTER)
    trace(BUTTER, 2.8, "145 46 Q162 34 172 48")
    for j in range(4):
        plume((115, 101), (34 + 6 * j, 69 + 13 * j), 26, BRICK if j % 2 else RED, INK, GOLD)
    coat(RED, "60 88 Q96 59 119 102 Q93 96 87 103 L94 95")
    dot(223, 74, 6, SUN, BRICK)
    for i in range(5):
        line(BRASS, 1.5, ray(223, 74, 9, i - 2), ray(223, 74, 15, i - 2))
    return finish(p, "bird")


@artist("LEAF_PENNY")
def penny(n, key):
    p = setting(n, "night")
    for i in range(3):
        x = 91 + 35 * i
        coat(BRASS, f"{x} 129 L{x + 17} 125 L{x + 16} 166 L{x + 33} 168 L{x + 33} 175 L{x + 9} 176")
    dot(59, 99, 32, SUN, INK)
    dot(50, 92, 19, WHITE)
    coat(TEAL, "34 133 C36 53 112 27 157 92 L153 142 Q91 175 34 133")
    coat(LAGOON, "40 118 Q86 86 149 97 L149 124 Q84 115 40 135")
    trace(SUN, 6, "69 67 Q57 91 62 118")
    trace(SUN, 6, "101 57 Q93 77 96 119")
    for x in (76, 110):
        dot(x, 98, 5, SUN)
        dot(x + 2, 97, 2, WHITE)
    for i in range(3):
        x = 45 + 34 * i
        coat(
            CLAY,
            [
                (x, 148),
                (x + 19, 131),
                (x + 25, 140),
                (x + 10, 153),
                (x + 13, 176),
                (x + 25, 178),
                (x + 25, 185),
                (x + 2, 185),
            ],
        )
        dot(x + 5, 154, 6, GOLD, INK)
    coat(TEAL, "114 123 Q104 75 162 66 Q220 62 223 110 L209 145 L160 155 Q124 148 114 123")
    coat(GOLD, "126 114 C138 88 166 95 180 104 Q208 78 221 113 Q217 158 173 154 Q134 146 126 114")
    for x, y in ((154, 84), (201, 80)):
        s = 1 if x > 180 else -1
        trace(INK, 5, [(x, y), (x + 14 * s, y - 28), (x + 23 * s, y - 42)])
        dot(x + 23 * s, y - 42, 8, SUN, INK)
        dot(x + 23 * s, y - 44, 4, WHITE)
        eye(x + 4, y + 31, 14, BRASS)
    trace(INK, 2.5, "171 136 Q184 145 193 135")
    dot(137, 129, 5, ROSE, h=2.9)
    dot(213, 126, 4, ROSE, h=2.8)
    for j in range(2):
        for i in range(3):
            dot(14 + 10 * i + 4 * j, 84 + j * 11, 2.6, BRASS)
    return finish(p)


def fan(wrist, ends, light, dark, vein):
    for i, (u, v) in enumerate(zip(ends, ends[1:])):
        mid = ((u[0] + v[0] + wrist[0] * 0.4) / 2.4, (u[1] + v[1] + wrist[1] * 0.4) / 2.4)
        fill(light if i % 2 else dark, [wrist, u, mid, v], vein, 1.3)
        x, y = wrist
        line(
            BUTTER,
            1.1,
            (x * 0.75 + u[0] * 0.25, y * 0.75 + u[1] * 0.25),
            (x * 0.26 + mid[0] * 0.74, y * 0.26 + mid[1] * 0.74),
        )


@artist("LEAF_CINDER")
def bellwing(n, key):
    p = setting(n, "night")
    for s in (-1, 1):
        wrist = (124 + s * 61, 85)
        fan(
            wrist,
            [
                (124 + s * x, y)
                for x, y in [(32, 94), (23, 129), (57, 141), (96, 134), (115, 94), (87, 61)]
            ],
            GOLD,
            RED,
            BRICK,
        )
        trace(DARK, 7, [(124 + s * 29, 118), wrist, (124 + s * 87, 61), (124 + s * 115, 94)])
        trace(TEAL, 4, [(124 + s * 29, 118), wrist, (124 + s * 87, 61), (124 + s * 115, 94)])
        plume(wrist, (124 + s * 54, 62), 8, BUTTER)
    trace(DARK, 13, "103 154 C20 201 69 122 34 148")
    trace(TEAL, 9, "103 154 C20 201 69 122 34 148")
    plume((37, 149), (17, 165), 16, SUN)
    dot(124, 134, 38, TEAL, INK, 2, 47)
    dot(124, 146, 24, BUTTER, BRASS, 1.4, 34)
    for y in range(133, 174, 11):
        trace(BRASS, 1.4, f"104 {y} Q125 {y + 8} 145 {y}")
    for s in (-1, 1):
        x = 124 + s * 24
        dot(x, 173, 15, LAGOON, INK, 2, 13)
        for i in (-1, 0, 1):
            plume((x + 7 * i, 174), (x + 8 * i, 189), 6, BUTTER)
        plume((x + 7 * s, 117), (x - 11 * s, 143), 18, LAGOON)
        u = 124 + 21 * s
        coat(
            GOLD, [(u, 70), (u + 21 * s, 31), (u + 18 * s, 55), (u + 38 * s, 43), (u + 22 * s, 80)]
        )
        plume((u, 54), (u + 13 * s, 12), 10, ICE)
    dot(124, 80, 48, LAGOON, INK, 2, 38)
    coat(TEAL, "80 62 Q111 26 147 45 L141 51 L174 54 L152 64 Q135 58 124 72")
    for x in (96, 152):
        eye(x, 78, 12, SUN)
        dot(x, 95, 5, ROSE, h=2)
    dot(124, 99, 27, BUTTER, INK, 1.6, h=15)
    for x in (114, 134):
        dot(x, 95, 2.5, WALNUT)
    trace(INK, 2, "111 105 Q125 114 137 104")
    for x in (18, 221):
        trace(SUN, 2, f"{x} 54 L{x} 31 L{x + 10} 28")
        dot(x - 4, 53, 5, GOLD, h=4)
    return finish(p)


@artist("LEAF_RIME")
def rime(n, key):
    p = setting(n, "ice")
    # Threading the first bank, with the folded post pennant visible.
    fan(
        (167, 55),
        [(135, 90), (110, 57), (102, 15), (158, 37), (209, 38), (233, 56), (201, 61), (174, 88)],
        ICE,
        LAGOON,
        BLUE,
    )
    trace(DARK, 13, "90 107 C27 144 61 188 106 184 C169 180 161 133 199 152")
    trace(LAGOON, 10, "90 107 C27 144 61 188 106 184 C169 180 161 133 199 152")
    for x, y in ((90, 109), (72, 121), (60, 132), (54, 150), (59, 166)):
        plume((x, y), (x - 27, y - 8), 11, BLUE)
    plume((191, 148), (225, 171), 22, BLUE, DARK, WHITE)
    coat(ICE, "58 148 Q58 104 86 87 C107 71 148 94 170 72 L184 73 C165 124 90 104 66 154")
    wash(WHITE, "68 133 Q113 93 142 99 Q168 82 176 82 Q174 104 140 106 Q92 112 68 140")
    for i in range(5):
        plume((118 + i * 9, 88), (109 + i * 9, 68), 10, BLUE)
    coat(BRICK, "99 84 Q123 83 129 103 L116 116 Q105 97 87 91")
    trace(GOLD, 2, "95 89 Q116 96 121 110")
    dot(111, 94, 6, SUN, BRASS)
    fan(
        (73, 62),
        [(114, 89), (65, 103), (15, 81), (17, 62), (37, 38), (90, 13), (91, 35), (115, 74)],
        ICE,
        WHITE,
        BLUE,
    )
    trace(TEAL, 6, "32 43 L90 13 L88 33 L115 88")
    plume((92, 96), (25, 106), 11, BLUE)
    for x in (81, 102):
        trace(INK, 7, f"{x} 108 L{x + 4} 125 L{x - 14} 134")
        trace(LAGOON, 4, f"{x} 108 L{x + 4} 125 L{x - 14} 134")
    for x, y in ((155, 69), (170, 61), (181, 77)):
        plume((x + 13, y + 6), (x - 24, y - 34), 13, BLUE, TEAL, WHITE)
    coat(ICE, "156 87 L150 64 Q183 47 194 62 L225 68 L232 74 L222 88 L190 90 L167 101")
    wash(WHITE, "164 97 L191 84 L222 85 L218 88 L190 90")
    trace(INK, 1.5, "185 80 Q204 87 226 78")
    eye(185, 69, 5, BLUE)
    dot(220, 72, 2, INK)
    plume((167, 65), (131, 54), 12, WHITE)
    return finish(p)


@artist("LEAF_SAILBACK")
def sail(n, key):
    p = setting(n, "hill")
    fan(
        (138, 94),
        [
            (125, 110),
            (130, 55),
            (168, 28),
            (205, 14),
            (227, 17),
            (209, 47),
            (222, 80),
            (207, 107),
            (169, 118),
        ],
        GOLD,
        RED,
        BRICK,
    )
    trace(INK, 5, "131 111 Q119 43 226 14")
    trace(CLAY, 2, "131 111 Q119 43 226 14")
    trace(INK, 14, "154 110 Q193 115 209 151 Q228 182 235 143")
    trace(BRICK, 10, "154 110 Q193 115 209 151 Q228 182 235 143")
    plume((231, 156), (238, 115), 22, GOLD)
    coat(BRICK, "54 121 Q76 106 91 94 Q132 77 165 96 L193 131 Q162 116 143 130 Q118 137 86 125")
    wash(GOLD, "61 119 Q99 112 140 122 L172 116 Q147 138 95 126")
    fan(
        (95, 67),
        [
            (105, 100),
            (73, 86),
            (29, 84),
            (10, 57),
            (22, 29),
            (38, 20),
            (75, 26),
            (105, 26),
            (116, 91),
        ],
        GOLD,
        SUN,
        BRICK,
    )
    trace(WALNUT, 6, "114 94 Q110 22 38 20")
    for x, y in ((125, 121), (151, 114)):
        trace(INK, 10, [(x, y), (x + 11, y + 16), (x - 3, y + 29)])
        trace(RED, 6, [(x, y), (x + 11, y + 16), (x - 3, y + 29)])
        for u in (-1, 0, 1):
            plume((x - 2 + 5 * u, y + 27), (x - 7 + 3 * u, y + 35), 3, BUTTER)
    coat(CLAY, "36 101 Q62 79 89 111 L77 134 L31 141 L16 135 L16 121 L30 118")
    coat(GOLD, "23 131 L62 121 L84 114 L71 133 L28 141 L18 136")
    trace(WALNUT, 1.7, "19 128 Q44 132 61 123")
    eye(47, 111, 6, BUTTER, -1)
    dot(24, 123, 2, DARK)
    for i in range(3):
        plume((57 + i * 8, 105 + i * 7), (100 + i * 4, 76 + i * 9), 12, RED)
    # A kid waiting on the edge. A held hoof is a better sign than teeth.
    wash(WALNUT, "13 199 L23 184 L72 179 L99 203")
    dot(58, 165, 17, TAN, INK, h=10)
    dot(72, 153, 9, BUTTER, INK)
    for i in (0, 1):
        trace(DARK, 2, [(69 + i * 6, 150), (66 + i * 6, 144), (62 + i * 5, 143)])
    eye(75, 151, 2)
    for x in (44, 51, 63, 69):
        line(WALNUT, 3, (x, 170), (x - 2, 181))
    return finish(p)


@artist("LEAF_HOUND")
def hound(n, key):
    p = setting(n, "hill")
    coat(SLATE, "93 88 L52 79 L13 57 L18 82 L36 98 L68 102")
    coat(DARK, "86 122 L99 167 L80 180 L61 180 L71 131")
    coat(DARK, "115 111 L148 159 L194 160 L199 176 L139 173 L102 143")
    coat(SLATE, "50 111 L64 75 L112 72 L159 54 L191 86 L179 127 L155 152 L121 139 L79 133")
    for i in range(4):
        x = 69 + i * 19
        y = 84 - i * i * 2
        coat(IRON, [(x, y + 15), (x - 18, y - 25), (x + 6, y - 12), (x + 15, y + 12)])
        wash(GOLD, [(x - 15, y - 21), (x, y - 13), (x, y - 7)])
    wash(DARK, "63 110 L97 115 L141 111 L123 130 L154 151 L116 139 L80 130")
    coat(SLATE, "80 93 L100 131 L60 152 L41 176 L56 183 L15 184 L35 149 L62 127 L55 122")
    wash(IRON, "77 97 L80 132 L43 155 L64 130 L61 117")
    coat(SLATE, "128 114 L121 146 L152 184 L210 184 L203 169 L164 165 L155 123")
    wash(IRON, "132 130 L137 145 L158 177 L200 173 L166 167 L156 153")
    for x in (184, 194):
        line(DARK, 2, (x, 175), (x + 4, 183))
    coat(RED, "138 64 L151 52 L189 105 L179 124")
    trace(SUN, 4, "145 58 L183 115")
    coat(SLATE, "147 85 L136 39 L170 64 L193 40 L191 68 L204 79 L211 99 L231 106 L223 129 L180 119")
    wash(IRON, "145 52 L171 79 L188 57 L187 73 L209 103 L177 86")
    coat(DARK, "174 83 L194 88 L199 103 L170 91")
    wash(SUN, "179 87 L193 90 L194 98 L182 94")
    coat(DARK, "214 101 L233 103 L226 116 L215 111")
    trace(GOLD, 1.65, "184 110 L219 121")
    return finish(p, "paw")


@artist("LEAF_COBBLE")
def cobble(n, key):
    p = setting(n, "grass")
    for d in (-1, 1):
        x = 125 + d * 33
        coat(
            SLATE,
            [
                (x - 8, 146),
                (x + 9, 146),
                (x + 7, 171),
                (x + d * 25, 177),
                (x + d * 22, 187),
                (x - 8 * d, 187),
            ],
        )
        x = 124 + d * 54
        coat(SLATE, [(x, 70), (x + d * 32, 94), (x + d * 34, 140), (x, 116)])
        dot(x + d * 28, 140, 22, IRON, INK, 1.9)
        for i in range(3):
            dot(x + d * 28 + 10 * (i - 1), 149 + (i % 2) * 3, 6, SLATE, INK)
    coat(IRON, "53 98 L73 56 L140 49 L188 73 L195 121 L174 153 L125 166 L77 148")
    dot(137, 108, 56, SLATE, INK)
    for i in range(9):
        a = i * 2 * pi / 9
        fill(
            IRON,
            [
                ray(137, 108, 37, a),
                ray(137, 108, 56, a),
                ray(137, 108, 56, a + 0.65),
                ray(137, 108, 36, a + 0.65),
            ],
            INK,
            1.25,
        )
    dot(137, 108, 36, DARK, INK)
    for x in (124, 149):
        dot(x, 109, 6, GOLD, h=11)
        dot(x + 1, 106, 3, BUTTER)
    for i in range(5):
        x = 78 + 11 * i
        dot(x, 57 - i % 2 * 9, 10, SAGE, REED)
    for dx in (-25, 20):
        plume((102, 54), (107 + dx, 17), 16, REED, INK, SAGE)
    flower(86, 43, 7, WHITE)
    return finish(p)


@artist("LEAF_GLASSWING")
def moth(n, key):
    p = setting(n, "night")
    for s in (-1, 1):

        def pair(pts):
            return [(124 + s * x, y) for x, y in pts]

        coat(LILAC, pair([(0, 116), (57, 99), (99, 174), (49, 158)]))
        coat(ICE, pair([(18, 118), (53, 109), (91, 164)]))
        coat("#924c87", pair([(0, 93), (29, 59), (105, 36), (96, 94), (68, 123), (4, 116)]))
        coat("#f18fb0", pair([(16, 90), (31, 62), (101, 42), (51, 91)]))
        coat(ICE, pair([(51, 91), (101, 42), (93, 95), (73, 113)]))
        coat(ROSE, pair([(16, 90), (51, 91), (89, 97), (37, 110)]))
        line(WHITE, 2, *pair([(25, 82), (43, 63), (78, 55)]))
        plume(*pair([(6, 83), (29, 28)]), 6, GOLD)
        dot(124 + s * 29, 28, 3, SUN)
    dot(124, 118, 15, "#70446f", INK, 2, 38)
    for i in range(3):
        trace(
            ROSE, 2, [(111 + i * 2, 117 + i * 11), (124, 122 + i * 11), (137 - i * 2, 117 + i * 11)]
        )
    dot(124, 89, 21, "#714375", DARK)
    for x in (112, 136):
        eye(x, 91, 7, ICE)
    dot(124, 172, 11, ICE, LAGOON)
    dot(124, 172, 6, WHITE)
    return finish(p)


@artist("LEAF_TROUT")
def trout(n, key):
    p = setting(n, "water")
    coat(TEAL, "87 85 Q92 52 139 50 L147 98")
    coat(CLAY, "90 116 L118 161 L151 122")
    for i in range(5):
        line(BUTTER, 1.1, (93 + i * 7, 87), (111 + i * 7, 59))
    coat(TEAL, "67 100 Q47 70 13 56 Q39 107 14 149 Q37 142 68 115")
    for j in range(5):
        line(LAGOON, 1.5, (53, 105), (28, 75 + 14 * j))
    coat(ICE, "42 107 Q99 62 161 78 Q199 80 233 110 L212 115 L227 118 Q179 161 100 132")
    wash(WHITE, "91 121 Q163 134 214 120 Q166 159 91 121")
    wash(TEAL, "64 99 Q143 53 210 98 Q170 82 64 99")
    trace(RED, 4.3, "53 105 Q111 98 165 109")
    for i in range(7):
        for j in range(3):
            x = 84 + i * 12 + 3 * (j % 2)
            y = 90 + 8 * j + sin(i) * 3
            dot(x, y, 2.35, DARK if j == 0 else BRICK, WHITE, 0.6)
    trace(TEAL, 2.2, "175 94 Q160 118 182 132")
    plume((164, 114), (125, 142), 18, RED, BRICK, BUTTER)
    eye(199, 102, 6.5)
    for x, y, r in ((60, 59, 7), (76, 48, 4), (68, 36, 2), (181, 64, 6), (189, 53, 3)):
        dot(x, y, r, None, TEAL, 1.2)
        dot(x - 1, y - 2, 1.3, WHITE)
    line(WALNUT, 2, (23, 181), (221, 181))
    for j in range(23):
        line(WALNUT, 1.6, (23 + j * 9, 181), (23 + j * 9, 170 if j % 5 == 0 else 175))
    return finish(p)


def cog(x, y, r, c, teeth=12):
    outline = []
    for i in range(teeth):
        for j in range(4):
            outline.append(ray(x, y, r if 0 < j < 3 else r * 0.87, (i + j / 4) * 2 * pi / teeth))
    fill(c, outline, INK, 1.4)
    dot(x, y, r * 0.68, BRASS, INK)
    dot(x, y, r * 0.49, DARK, GOLD)


@artist("LEAF_KEEPER")
def keeper(n, key):
    p = setting(n, "stone")
    for s in (-1, 1):
        x = 124 + s * 23
        dot(x, 138, 15, WALNUT, INK)
        coat(CLAY, f"{x - 15} 141 L{x + 14} 141 L{x + 21} 184 L{x - 21} 184")
        trace(GOLD, 4, [(x - 18, 169), (x + 18, 169)])
        x = 124 + s * 60
        cog(x, 83, 22, GOLD, 8)
        line(DARK, 18, (x, 90), (x + 24 * s, 126))
        coat(CLAY, [(x + 9 * s, 110), (x + 38 * s, 93), (x + 56 * s, 132), (x + 16 * s, 147)])
        line(SUN, 4, (x + 14 * s, 138), (x + 51 * s, 125))
        for j in range(4):
            dot(x + s * (20 + j * 9), 149 - j * 3, 7, BRICK, INK)
    coat(GOLD, "67 68 L180 68 L153 141 L95 141")
    coat(CLAY, "54 59 L195 59 L181 86 L68 86")
    wash(BUTTER, "62 62 L188 62 L168 67 L82 67")
    dot(124, 62, 26, DARK, INK, h=19)
    coat(GOLD, "96 52 L116 29 L124 14 L132 29 L154 52")
    wash(CLAY, "130 27 L153 51 L104 51 L133 44")
    dot(124, 61, 17, BRICK, RED, h=5)
    dot(124, 60, 9, BUTTER, h=4)
    cog(124, 111, 32, GOLD)
    dot(124, 111, 10, ICE, TEAL)
    dot(121, 107, 4, WHITE)
    return finish(p)


@artist("LEAF_ROOK")
def rook(n, key):
    p = setting(n, "stone")
    for s in (-1, 1):
        for i in range(4):
            x = 124 + s * (41 + i * 19)
            y = 17 + i * 28
            coat(GOLD, [(124, 146), (x - 21 * s, y + 49), (x, y), (x + 19 * s, y + 40)])
            coat(TEAL, [(124, 146), (x - 13 * s, y + 42), (x, y + 9), (x + 14 * s, y + 40)])
            dot(x, y + 33, 8, BLUE, INK)
            dot(x, y + 33, 4, BUTTER)
        x = 124 + s * 23
        trace(BRASS, 9, f"{x} 133 L{x} 180")
        dot(x, 151, 11, BLUE, INK)
        for j in range(3):
            line(BRASS, 6, (x, 179), (x + (j - 1) * 13, 190))
        for i in range(3):
            plume(
                (124 + s * 24, 89),
                (124 + s * (74 - i * 12), 135 + i * 11),
                25,
                RED if i % 2 else BLUE,
            )
    dot(124, 109, 47, BLUE, DARK)
    coat(BLUE, "97 81 L98 47 L123 32 L149 49 L154 88")
    coat(RED, "100 43 L96 23 L115 31 L124 11 L134 31 L150 23 L147 44")
    dot(124, 32, 6, SUN)
    for x in (109, 139):
        eye(x, 55, 7, ICE)
    coat(GOLD, "112 65 L124 51 L136 65 L124 76")
    cog(124, 115, 41, GOLD, 16)
    dot(124, 115, 28, ICE, DARK)
    for i in range(12):
        line(TEAL, 2.1, ray(124, 115, 26, i * pi / 6), ray(124, 115, 20, i * pi / 6))
    trace(DARK, 3.3, "124 96 L124 115 L136 121")
    dot(124, 115, 4, BRASS, WHITE)
    return finish(p, "bird")


@artist("LEAF_VESPER")
def vesper(n, key):
    p = setting(n, "night")
    for r, w in ((79, 0.7), (69, 1.1)):
        dot(124, 103, r, None, GOLD, w)
    for i in range(24):
        a = i * pi / 12
        line(BUTTER, 1.2, ray(124, 103, 69, a), ray(124, 103, 78 if i % 3 == 0 else 73, a))
    # An escapement hangs between the long legs.
    for x in (106, 141):
        trace(INK, 8, [(x, 119), (x - 3, 152), (x + 2, 188)])
        trace(GOLD, 4, [(x, 119), (x - 3, 152), (x + 2, 188)])
        dot(x - 3, 152, 6, TEAL, GOLD)
        for j in range(3):
            line(BRASS, 2, (x + 2, 188), (x + 14 - j * 13, 198))
    line(GOLD, 2, (124, 115), (124, 166))
    dot(124, 166, 11, GOLD, INK)
    dot(124, 166, 6, RED, BRASS)
    for s in (-1, 1):
        for j in range(10):
            x = 124 + s * (99 - j * 8)
            y = 53 + j * 5
            q = 124 + s * (116 - j * 11)
            r = y + 42 + 20 * sin(j * 0.38)
            coat(
                TEAL if j % 2 else BLUE,
                [(x, y), (q, r), (q - 8 * s, r - 8), (x - 13 * s, y + 7)],
                INK,
                1.25,
            )
            line(GOLD, 2.5, (x, y + 6), (q, r - 2))
            dot(q, r, 2.1, BUTTER, BRASS, 0.5)
        coat(
            ICE,
            [
                (124 + s * 15, 119),
                (124 + s * 49, 97),
                (124 + s * 108, 42),
                (124 + s * 102, 66),
                (124 + s * 94, 76),
                (124 + s * 77, 84),
                (124 + s * 51, 110),
                (124 + s * 37, 111),
                (124 + s * 21, 128),
            ],
        )
        trace(BRASS, 7, [(124 + s * 19, 116), (124 + s * 54, 91), (124 + s * 104, 50)])
        trace(SUN, 3, [(124 + s * 19, 116), (124 + s * 54, 91), (124 + s * 104, 50)])
        for i in range(3):
            plume((124 + s * 86, 64 + i * 4), (124 + s * 116, 21 + i * 11), 9, GOLD, BRASS, WHITE)
        dot(124 + s * 52, 93, 7, GOLD, WALNUT)
        dot(124 + s * 52, 93, 3, WHITE)
    trace(INK, 19, "124 103 C84 75 144 75 111 44")
    trace(GOLD, 15, "124 103 C84 75 144 75 111 44")
    trace(WHITE, 6, "120 105 C84 75 144 75 111 44")
    for i in range(4):
        plume((115, 46), (157 + i * 6, 26 + i * 9), 7, RED, WALNUT)
    dot(107, 45, 16, TEAL, INK)
    coat(GOLD, "99 43 L43 53 L103 50")
    eye(105, 41, 6, SUN, -1)
    plume((105, 29), (117, 7), 7, GOLD)
    cog(124, 116, 32, GOLD)
    dot(124, 116, 22, TEAL, DARK)
    for i in range(8):
        line(GOLD, 1.8, (124, 116), ray(124, 116, 21, i * pi * 0.25))
    dot(124, 116, 11, RED, BRASS)
    dot(124, 116, 6, SUN)
    return finish(p)


# These studies use the same proportions and markings as the live insects.
# Each half is inked from the thorax out to the wing edge.
def halves(origin, angle):
    ca, sa = cos(angle), sin(angle)
    for sign in (-1, 1):

        def mirrored(path, side=sign):
            return [
                (origin[0] + side * x * ca - y * sa, origin[1] + side * x * sa + y * ca)
                for x, y in points(path)
            ]

        yield mirrored


@artist("LEAF_FAN")
def fanwing(n, key):
    p = setting(n, "grass")
    for x, y, s in ((46, 162, 9), (206, 115, 7), (173, 179, 11), (31, 186, 5)):
        trace(REED, 2.4, [(x + 7, min(y + 33, 207)), (x, y)])
        flower(x, y, s, ROSE)
    for m in halves((121, 106), 0.195):
        # A golden train with two false eyes and red-capped tails.
        coat(BRICK, m("2 1 48 -10 Q 92 29 59 54  56 51 56 66 Q 51 78 46 65 47 54 Q 22 71 11 38 "))
        coat(GOLD, m("4 3 48 -7 Q 82 32 54 48 Q 48 45 44 42 Q 24 55 14 34 "))
        for x, y in ((19, 15), (33, 37), (54, 23), (60, 35)):
            line(BRASS, 1.45, *m([(5, 8), (x, y)]))
        for x, y, r, c in (
            (41, 25, 18, BRICK),
            (41, 25, 16, BUTTER),
            (41, 25, 13, DARK),
            (40, 24, 8, TEAL),
            (42, 26, 5, DARK),
            (36, 20, 3.5, WHITE),
        ):
            dot(*m([(x, y)])[0], r, c)
        coat(DARK, m("2 3 Q 9 -46 71 -70 C 109 -83 100 -31 80 -4 Q 60 20 2 7"))
        coat(RED, m("7 2 Q 26 -42 73 -60 Q 83 -26 68 -4 Q 41 11 7 5"))
        wash(SUN, m("9 1 Q 22 -26 64 -46 37 -14 60 -16 34 1"))
        for end in ((24, -29), (58, -40), (71, -19), (69, -5), (46, 5)):
            line(INK, 1.35, *m([(5, 3), end]))
        for x, y, r in (
            (84, -55, 5),
            (87, -40, 4),
            (82, -26, 3.5),
            (76, -16, 3),
            (69, -9, 2),
            (68, -51, 2),
            (58, -38, 3),
        ):
            dot(*m([(x, y)])[0], r, BUTTER)
        trace(INK, 1.7, m("1 -8 Q 6 -30 20 -51"))
        dot(*m([(20, -51)])[0], 2.7, INK)
    plume((120, 110), (114, 145), 5, DARK)
    dot(121, 104, 7.4, BRICK, DARK, 2.4, 15)
    dot(123, 92, 7, DARK)
    dot(120, 89, 2.5, WHITE)
    trace(BUTTER, 1.7, "122 97 120 111")
    return finish(p)


@artist("LEAF_DARNER")
def darner(n, key):
    p = setting(n, "water")
    for x, y in ((39, 138), (195, 159), (128, 171)):
        dot(x, y, 27, None, WHITE, 0.9, 4)
        dot(x, y, 18, None, LAGOON, 1.1, 2.7)
    # River needles perch upright, with two slender wing pairs and a long
    # jointed body like a turquoise brooch.
    trace(REED, 3.1, "20 201 Q69 150 131 98")
    plume((56, 166), (36, 108), 8, SAGE, REED)
    for x in (109, 121, 129):
        trace(INK, 2, [(127, 100), (x - 18, 105), (x - 6, 121)])
    for m in halves((128, 94), -0.41):
        for tilt in (0, 1):

            def w(x, y):
                return m([(x, y + tilt * (14 + x * 0.425))])[0]

            coat(
                "#acede3",
                [
                    w(x, y)
                    for x, y in points("0 1 C 38 -25 82 -34 98 -29 Q 110 -18 79 -10 Q 35 1 0 1")
                ],
                DARK,
                1.85,
            )
            line(TEAL, 1.15, w(6, 0), w(61, -16), w(98, -25))
            line(WHITE, 1.6, w(21, -7), w(42, -15), w(73, -22))
            for x in range(22, 85, 8):
                y = -x * 0.265
                line(LAGOON, 0.95, w(x - 4, y - 4), w(x + 2, y), w(x, y + 4))
            line(RED, 4, w(81, -29), w(91, -29))
    trace(DARK, 10, "126 100 Q 146 139 181 178")
    trace(TEAL, 6, "126 100 Q 146 139 181 178")
    for i in range(8):
        u = (i + 1) * 0.11
        x = 126 + 40 * u + 15 * u * u
        line(ICE, 2.8, (x - 3, 102 + 78 * u), (x + 3, 98 + 78 * u))
    dot(180, 178, 6, RED, INK)
    coat(LAGOON, "117 68 132 76 Q 145 93 132 108 121 104 Q 101 94 117 68", DARK, 3)
    trace(ICE, 4, "118 79 121 92 129 101")
    for x, y in ((104, 74), (122, 65)):
        dot(x, y, 13, DARK)
        dot(x, y, 10, TEAL)
        dot(x + 1, y + 2, 7.5, BLUE)
        dot(x - 3, y - 3, 5, ICE)
        dot(x - 5, y - 5, 2, WHITE)
    return finish(p)


@artist("LEAF_ECHO")
def hushmoth(n, key):
    p = setting(n, "night")
    for m in halves((121, 107), -0.112):
        coat(
            TEAL, m("2 3 Q 57 -21 70 23 Q 74 51 42 47 C 28 49 56 99 26 90 Q 34 72 18 53 Q 0 34 2 3")
        )
        coat(ICE, m("4 3 Q 56 -13 64 24 Q 63 45 36 39 Q 27 45 32 58 Q 8 37 4 3"), DARK, 1)
        for u, v in ((60, 34), (50, 40), (38, 39), (26, 45)):
            line(TEAL, 1.3, *m([(5, 10), (u, v)]))
        dot(*m([(42, 24)])[0], 12, TEAL)
        dot(*m([(42, 24)])[0], 8, BUTTER)
        dot(*m([(46, 22)])[0], 6, BLUE)
        coat(BLUE, m("1 -3 C 16 -47 42 -70 105 -58 Q 78 -28 89 -9  73 12 Q 25 13 1 2"))
        coat(ICE, m("4 -3 Q 25 -64 94 -55 Q 70 -31 81 -11 68 5 Q 33 14 4 3"))
        wash(WHITE, m("14 -8 Q 35 -53 86 -52 Q 47 -42 34 -17  24 -7"))
        trace(TEAL, 2.2, m("20 1 54 -14 72 -35 66 -13 49 6"))
        for j in range(3):
            dot(*m([(48 + j * 10, -3 - j * 4)])[0], 2.8, BUTTER, DARK, 1.3)
        # A branching mark like the white track under these trees.
        trace(DARK, 3, m("14 0 38 -19 58 -40"))
        trace(DARK, 2, m("30 -28 31 -13 45 -12"))
        trace(BUTTER, 2, m("15 -2 33 -17 55 -39"))
        trace(WHITE, 1.75, m("2 -6 Q 15 -41 37 -45"))
        for j in range(7):
            x, y = 6 + j * 3.9, -18 - j * 3.8
            line(BUTTER, 1.5, *m([(x, y), (x - 1, y - 10 + j * 0.5)]))
    dot(121, 117, 6, GOLD, DARK, 2, 24)
    dot(121, 103, 11, BUTTER, INK, 2, 15)
    for x in (115, 129):
        dot(x, 92, 6, DARK)
        dot(x, 91, 3, SUN)
    trace(WHITE, 2, "120 94 122 113")
    return finish(p)


def encode(pic):
    # Each unflagged byte names a pigment. A flagged byte repeats the
    # following pigment 1..128 times. This includes the bare paper.
    if pic.mode != "P":
        pic = pic.quantize(colors=128, dither=Image.Dither.NONE)
    src = pic.tobytes()
    out = bytearray(pic.getpalette()[:384])
    out.extend(bytes(384 - len(out)))
    start = 0
    while start < len(src):
        end = start + 1
        stop = min(start + 128, len(src))
        while end < stop and src[end] == src[start]:
            end += 1
        if end - start >= 3:
            out += bytes([127 + end - start, src[start]])
        else:
            out += src[start:end]
        start = end
    return out


@artist("LEAF_LISTENER")
def listener(n, key):
    p = setting(n, "night")
    # A frontispiece. The moon and the branching tines cradle the two ears.
    dot(124, 83, 50, BUTTER, BRASS, 1.1)
    dot(124, 83, 44, SUN, WHITE, 0.85)
    for s in (-1, 1):

        def r(u, v):
            return 124 + s * u, v

        for col, width in ((INK, 10), (BRASS, 7), (GOLD, 5), (BUTTER, 1.7)):
            line(col, width, r(15, 103), r(25, 76), r(52, 64), r(64, 42), r(62, 28))
            line(col, 0.79 * width, r(28, 76), r(26, 46), r(37, 26), r(47, 23))
            line(col, 0.79 * width, r(51, 64), r(79, 59), r(92, 45))
            line(col, 0.67 * width, r(26, 56), r(13, 45), r(15, 30))
            line(col, 0.64 * width, r(28, 70), r(41, 51), r(41, 40))
            line(col, 0.62 * width, r(73, 61), r(74, 48))
        for u, v in ((66, 31), (43, 28), (87, 53), (54, 63)):
            plume(r(u, v), r(u + 13, v - 14), 10, TEAL, INK, ICE)
            plume(r(u, v), r(u + 16, v - 3), 8, SAGE, INK, BUTTER)
        for j in range(3):
            x, y = r(68 + j * 2, 63 + j * 7)
            dot(x, y, 2.3, GOLD, BRASS, 0.8)
        # A tapering ruff and a fan of loose winter hair.
        fill(
            WHITE,
            [
                r(0, 113),
                r(29, 109),
                r(49, 136),
                r(35, 132),
                r(49, 159),
                r(31, 152),
                r(42, 178),
                r(22, 167),
                r(25, 192),
                r(11, 181),
                r(0, 205),
            ],
        )
        for u, v in ((14, 171), (23, 158), (32, 143)):
            plume(r(u - 9, v - 17), r(u + 2, v + 6), 9, "#aed0be", None)
        fill(WHITE, [r(19, 101), r(40, 87), r(76, 83), r(60, 104), r(42, 111), r(23, 109)])
        fill(WALNUT, [r(28, 103), r(45, 94), r(64, 89), r(45, 104)], None)
        line(ROSE, 3, r(37, 102), r(55, 94))
    coat(
        "#d6e9de",
        "124 84 Q154 85 155 107 153 120 138 138 136 151 124 160 112 151 110 138 95 120 93 107 Q94 85 124 84",
    )
    wash(WHITE, "124 81 141 89 133 119 137 146 122 156 111 145 115 119 107 91")
    for s in (-1, 1):

        def r(u, v):
            return 124 + s * u, v

        fill(TEAL, [r(10, 104), r(23, 100), r(35, 116), r(13, 131), r(15, 119)], None)
        line(INK, 2.6, r(15, 111), r(27, 108), r(32, 104))
        eye(*r(21, 112), 5.8, GOLD, -s)
        line(BUTTER, 1.9, r(17, 99), r(24, 98))
        for u, v in ((13, 122), (16, 126), (23, 121)):
            dot(*r(u, v), 1.4, WHITE)
    coat(GOLD, "124 87 131 96 124 108 117 96")
    dot(124, 96, 3.5, TEAL)
    dot(124, 144, 10, DARK, INK, h=6.2)
    dot(120, 142, 2, WHITE)
    trace(INK, 1.5, "118 152 Q 124 156 130 152")
    for u, v in ((38, 133), (206, 151), (124, 21)):
        for s in (-1, 1):
            plume((u, v), (u + 13 * s, v - 9), 10, BUTTER, INK, GOLD)
            plume((u, v), (u + 8 * s, v + 9), 9, ICE, INK, TEAL)
        dot(u, v, 2.5, WHITE, INK)
    return finish(p, "step")


@artist("LEAF_DUMPLING")
def dumpling(n, key):
    p = setting(n, "night")
    dot(176, 65, 19, "#405271")
    # A very large mother curled round four pups. Everybody's tail is tucked in.
    wash(DARK, "28 172 Q 60 190 124 190 Q 194 190 218 170 Q 178 158 124 160 Q 62 158 28 172")
    coat(SLATE, "44 128 C 40 84 84 58 128 62 C 176 58 214 92 212 136 Q 212 170 176 178 L 92 180 Q 46 172 44 128")
    for i in range(7):
        x, y = 74 + i * 19, 74 - abs(i - 3) * -3 - (6 if 1 < i < 5 else 0)
        plume((x + 6, y + 17), (x - 6, y - 7), 10, IRON, INK, LILAC)
    for i in range(9):
        x, y = 66 + i * 16, 100 + (i % 3) * 9
        line(IRON, 1.8, (x, y), (x - 6, y + 9), (x - 4, y + 15))
    # The tail comes round the front as a wall. One bandage, neatly tied.
    coat(DARK, "206 118 C 226 142 218 180 176 188 Q 128 198 96 184 Q 134 186 164 172 Q 190 160 188 132")
    coat(BUTTER, "164 171 L 179 164 L 187 180 L 172 189", INK, 1.4)
    line(BRASS, 1.2, (168, 169), (176, 187))
    plume((181, 166), (190, 154), 6, WHITE)
    plume((181, 166), (196, 163), 6, WHITE)
    # Her head rests on her paws.
    coat(SLATE, "40 128 L 34 96 L 56 109 Q 70 104 84 109 L 104 94 L 102 130 Q 104 150 86 158 Q 70 168 54 158 Q 38 148 40 128")
    wash(ROSE, "40 104 L 53 113 L 45 122")
    wash(ROSE, "98 103 L 88 113 L 96 121")
    wash(IRON, "52 122 Q 70 112 90 122 Q 92 144 82 152 Q 70 160 58 152 Q 48 142 52 122")
    wash(BUTTER, "60 140 Q 70 134 81 140 Q 81 152 70 156 Q 60 152 60 140")
    trace(DARK, 2.4, "50 131 Q 56 137 62 131")
    eye(84, 130, 4.4, SUN, -1)
    dot(70, 141, 5, DARK, h=3.6)
    trace(DARK, 1.5, "70 145 70 149 Q 64 153 61 149")
    trace(DARK, 1.5, "70 149 Q 76 153 79 149")
    # Four pups. Kevin is awake.
    for i, (x, y, c) in enumerate(((104, 158, IRON), (124, 152, TAN), (145, 154, LILAC), (126, 172, WASH))):
        coat(c, f"{x-12} {y+6} C {x-13} {y-8} {x-5} {y-9} {x} {y-9} Q {x+13} {y-9} {x+13} {y+5} Q {x+6} {y+13} {x-6} {y+12} {x-12} {y+6}", INK, 1.5)
        for s in (-1, 1):
            fill(c, [(x + s * 10, y - 1), (x + s * 9, y - 13), (x + s * 2, y - 8)], INK, 1.3)
            if i == 3:
                dot(x + s * 5, y, 3, SUN, INK, 1)
                dot(x + s * 5, y, 1.3, DARK)
            else:
                trace(INK, 1.3, f"{x+s*5-3} {y} Q {x+s*5} {y+3} {x+s*5+3} {y}")
        dot(x, y + 5, 2, DARK, h=1.5)
    for i, (x, y) in enumerate(((104, 53), (112, 44), (122, 37))):
        r = 5 + i * 2
        line(PAPER, 1.7, (x - r / 2, y - r / 2), (x + r / 2, y - r / 2), (x - r / 2, y + r / 2), (x + r / 2, y + r / 2))
    return finish(p, "paw")


@artist("LEAF_TOAST")
def toastmoth(n, key):
    p = setting(n, "night")
    dot(176, 65, 19, "#405271")
    # A road lamp warms the paper. The moth has turned round to do the other side.
    for r, c in ((66, "#5b6070"), (50, "#8a7a68"), (34, "#c79d5e")):
        dot(172, 118, r, c)
    line(INK, 9, (172, 150), (172, 200))
    line(WALNUT, 5.5, (172, 150), (172, 200))
    coat(BRASS, "150 150 L 194 150 L 188 158 L 156 158")
    coat(BUTTER, "154 150 L 150 104 L 194 104 L 190 150")
    for c, r in ((GOLD, 13), (SUN, 9), (WHITE, 4.6)):
        plume((172, 146), (172, 146 - r * 2.7), r * 1.3, c, None)
    line(INK, 1.8, (164, 105), (162, 149))
    line(INK, 1.8, (180, 105), (182, 149))
    coat(BRICK, "144 105 L 172 84 L 200 105")
    dot(172, 82, 5, BRASS, INK, 1.7)
    for m in halves((94, 104), 0.26):
        coat(BRASS, m("2 6 C 24 6 57 22 53 46 Q 49 64 34 58 Q 24 56 20 64 Q 8 52 2 22"))
        coat(BUTTER, m("4 10 C 24 11 47 25 44 42 Q 40 54 31 49 Q 22 47 18 53 Q 9 42 4 22"), None)
        coat(BRASS, m("2 2 C 14 -40 46 -62 78 -56 Q 86 -40 74 -20 Q 62 6 40 10 Q 18 12 2 8"))
        coat(BUTTER, m("5 1 C 18 -32 46 -50 70 -47 Q 75 -36 65 -19 Q 55 -1 37 3 Q 18 6 5 4"), None)
        wash(WHITE, m("12 -5 C 24 -28 44 -40 60 -39 Q 58 -22 46 -11 Q 30 -2 12 -5"))
        for u, v in ((26, -10), (38, -20), (50, -29), (22, 24), (32, 36)):
            dot(*m([(u, v)])[0], 2.6, GOLD)
            dot(*m([(u + 3, v + 4)])[0], 1.2, BRASS)
        for end in ((69, -46), (66, -22), (42, 2)):
            line(TAN, 1.2, *m([(6, 2), end]))
        trace(BRASS, 1.5, m("3 -14 Q 9 -34 23 -39"))
        for j in range(5):
            u, v = 7 + j * 3.2, -23 - j * 3.2
            line(TAN, 1.2, *m([(u, v), (u + 1, v - 7)]))
    dot(92, 112, 7, TAN, INK, 1.8, 21)
    for y in (108, 116, 124):
        line(BRASS, 1.7, (87, y), (97, y))
    dot(96, 91, 8, WHITE, INK, 1.8)
    for x in (92, 101):
        dot(x, 89, 2.4, DARK)
        dot(x - 0.6, 88.3, 0.9, WHITE)
    return finish(p)


@artist("LEAF_LANTERN")
def lanternowl(n, key):
    p = setting(n, "stone")
    # The shelf above the warden's stove. One of these two is stone.
    coat(BRASS, "26 160 L 218 160 L 212 174 L 32 174")
    wash(CLAY, "36 174 L 208 174 L 204 194 L 40 194")
    for x in (72, 116, 160):
        line(BRICK, 1.5, (x, 175), (x, 193))
    line(GOLD, 1.5, (30, 163), (214, 163))
    # The large one. Straight lines, chisel marks and no opinion.
    coat(IRON, "54 160 L 50 108 L 45 78 L 60 88 L 86 88 L 101 78 L 96 108 L 93 160")
    wash("#8993a6", "56 157 L 53 109 L 50 88 L 62 95 L 72 95 L 66 157")
    for x in (62, 84):
        dot(x, 105, 11, SLATE, INK, 1.6)
        dot(x, 105, 6, "#8993a6")
    fill(SLATE, [(73, 108), (79, 116), (73, 123), (67, 116)])
    for y in (130, 139, 148):
        for x in (60, 70, 80):
            line(SLATE, 1.5, (x, y), (x + 4, y + 5), (x + 8, y))
    line(DARK, 1.4, (88, 91), (84, 97), (90, 100), (87, 112))
    # The small one, being extremely stone.
    for r, c in ((49, "#ead0a2"), (42, "#f0dcae")):
        dot(152, 116, r, c)
    coat(TAN, "126 158 C 114 128 122 92 128 74 L 141 86 Q 152 82 163 86 L 177 73 C 183 94 190 129 178 158 Q 152 169 126 158")
    coat(BUTTER, "135 154 C 130 130 138 118 152 118 C 166 118 174 131 169 154 Q 152 162 135 154", BRASS, 1.2)
    for y in (128, 137, 146):
        for x in (142, 152, 162):
            trace(GOLD, 1.9, f"{x-4} {y} Q {x} {y+5} {x+4} {y}")
    plume((130, 100), (122, 153), 15, BRASS, INK, GOLD)
    plume((174, 100), (183, 153), 15, BRASS, INK, GOLD)
    for s in (-1, 1):
        x = 152 + s * 12
        dot(x, 101, 13.5, WHITE, BRASS, 1.6)
        for i in range(9):
            a = i * 2 * pi / 9
            line(GOLD, 1.1, ray(x, 101, 9.4, a), ray(x, 101, 12.2, a))
    # One wide eye. One caught halfway through a blink.
    eye(140, 101, 6.8, SUN, 1)
    dot(164, 101, 8.3, TAN, INK, 1.4)
    trace(INK, 2.2, "157 102 Q 164 108 171 102")
    fill(GOLD, [(152, 105), (157, 111), (152, 119), (147, 111)], INK, 1.4)
    for x in (144, 160):
        for d in (-4, 0, 4):
            line(GOLD, 2.8, (x, 156), (x + d, 163))
    # A feather duster, just leaving.
    line(INK, 5, (232, 58), (206, 84))
    line(CLAY, 3, (232, 58), (206, 84))
    for a, b in (((207, 83), (188, 86)), ((207, 83), (192, 97)), ((207, 83), (203, 103))):
        plume(a, b, 9, ROSE, INK, WHITE)
    return finish(p, "bird")


@artist("LEAF_OTTER")
def otter(n, key):
    p = setting(n, "water")
    # Stone stairs going up out of the water, and a family halfway.
    for i in range(4):
        x, y = 112 + i * 26, 172 - i * 21
        wash("#b7a17d", [(x, y), (212, y), (212, y + 21), (x, y + 21)])
        line(WHITE, 2, (x, y), (212, y))
        line(STEM, 1.3, (x, y), (x, y + 21))
    trace(LAGOON, 2, "36 178 Q 62 171 92 178 Q 116 184 132 177")
    trace(WHITE, 1.6, "42 185 Q 72 178 104 186")
    # The mother climbs, with a rudder of a tail behind.
    coat(WALNUT, "88 146 C 60 158 44 172 30 190 Q 57 186 74 176 Q 92 168 104 160")
    coat(WALNUT, "82 150 C 88 118 118 104 144 96 Q 158 80 176 84 L 184 112 Q 176 130 158 138 Q 138 160 106 166 Q 86 166 82 150")
    wash(BRASS, "98 144 C 108 122 134 112 154 104 Q 148 120 134 130 Q 116 144 98 144")
    wash(WASH, "154 118 Q 168 112 180 112 Q 172 130 156 136 Q 138 152 120 158 Q 140 140 154 118")
    for a, b in (((112, 158), (118, 174)), ((158, 132), (166, 151))):
        line(INK, 11, a, b)
        line(WALNUT, 7.5, a, b)
        for d in (-6, 0, 6):
            line(INK, 3.4, b, (b[0] + 6 + abs(d) * -0.3, b[1] + d * 0.5 + 2))
    coat(WALNUT, "162 90 C 160 66 178 56 194 58 Q 214 58 218 74 Q 222 90 206 98 Q 184 108 162 90")
    wash(BRASS, "170 76 Q 180 62 196 64 Q 206 66 208 72 Q 190 70 170 76")
    coat(WASH, "192 82 Q 206 74 219 80 Q 224 90 212 96 Q 198 98 192 82", INK, 1.2)
    dot(173, 68, 5, WALNUT, INK, 1.5)
    dot(173, 68, 2.2, ROSE)
    eye(196, 74, 4, BRASS, 1)
    dot(217, 80, 4, DARK, h=3)
    for y in (88, 92):
        line(WHITE, 0.9, (207, y - 2), (229, y + (y - 90) * 1.5))
    trace(INK, 1.3, "206 92 Q 212 94 217 88")
    # Two cubs in the water and one with a small lamp.
    for x, y, f in ((66, 158, 1), (45, 146, 1)):
        dot(x, y, 11, CLAY, INK, 1.7, 9)
        dot(x + 5, y + 3, 6, WASH, h=4)
        dot(x - 8, y - 7, 3, CLAY, INK, 1.2)
        dot(x + 2, y - 2, 1.9, DARK)
        dot(x + 10, y + 1, 1.9, DARK)
        trace(WHITE, 2, f"{x-16} {y+9} Q {x} {y+3} {x+17} {y+9}")
    dot(140, 178, 11, CLAY, INK, 1.7, 13)
    dot(142, 162, 10, CLAY, INK, 1.7, 9)
    dot(134, 155, 3, CLAY, INK, 1.2)
    dot(147, 165, 5, WASH, h=3.6)
    dot(145, 160, 1.9, DARK)
    dot(151, 163, 1.8, DARK)
    dot(163, 177, 17, "#f0dcae")
    line(INK, 2, (150, 174), (162, 166))
    fill(SUN, [(157, 170), (170, 170), (168, 185), (159, 185)], INK, 1.7)
    line(BRASS, 3, (156, 169), (171, 169))
    line(BRASS, 3, (157, 186), (170, 186))
    dot(163.5, 178, 3.2, WHITE)
    return finish(p, "paw")


@artist("LEAF_CURTSEY")
def curtsey(n, key):
    p = setting(n, "water")
    coat("#b7a17d", "124 178 L 222 172 L 222 194 L 122 196")
    for x in (146, 171, 197):
        line(STEM, 1.3, (x, 177), (x + 2, 194))
    line(WHITE, 2, (125, 179), (221, 173))
    for r in (13, 22, 31):
        dot(84, 184, r, None, WHITE, 1.1, r * 0.2)
    # One leg is straight, the other bends backward, and down it goes.
    for pts in (((112, 128), (98, 150), (86, 183)), ((124, 130), (147, 146), (134, 178))):
        line(INK, 5.4, *pts)
        line(ROSE, 3, *pts)
        x, y = pts[-1]
        for d in (-9, 0, 9):
            line(INK, 3, (x, y), (x + d - 4, y + 3 + abs(d) * -0.1))
        dot(*pts[1], 3.2, RED, INK, 1)
    # Grey tail coat with two long points and a clean waistcoat.
    coat(SLATE, "132 92 C 164 78 192 90 221 116 Q 196 112 183 116 Q 196 128 206 146 Q 174 136 152 134 Q 122 136 108 122")
    coat(IRON, "98 116 C 98 86 124 76 148 86 Q 170 96 178 116 Q 158 136 128 138 Q 104 136 98 116")
    coat(WHITE, "96 112 Q 98 92 110 86 Q 116 104 128 118 Q 138 130 146 135 Q 116 143 102 129 Q 95 122 96 112", INK, 1.3)
    for a, b in (((132, 94), (178, 112)), ((132, 102), (171, 122)), ((131, 109), (160, 130))):
        plume(a, b, 10, SLATE, INK, LILAC)
    for x, y in ((106, 112), (111, 121), (118, 129)):
        dot(x, y, 1.6, GOLD, BRASS, 0.7)
    # A long neck bows politely.
    trace(INK, 14, "108 100 Q 94 74 74 78 Q 62 82 60 96")
    trace(WHITE, 10.5, "108 100 Q 94 74 74 78 Q 62 82 60 96")
    trace(IRON, 4, "110 92 Q 95 70 75 73")
    coat(WHITE, "51 95 Q 54 83 66 86 Q 76 92 72 104 Q 64 113 54 107 Q 49 102 51 95", INK, 1.6)
    coat(SLATE, "57 88 Q 69 83 74 96 L 90 92 Q 82 101 72 101 Q 64 97 57 88", INK, 1.2)
    eye(61, 99, 3.2, SUN, -1)
    line(INK, 4.5, (57, 107), (42, 146))
    line(GOLD, 2.3, (56, 108), (42, 145))
    # It has already felt the bell.
    for x, r in ((178, 8), (178, 14)):
        trace(LAGOON, 1.8, [ray(x, 188, r, pi + i * pi / 9) for i in range(10)])
    return finish(p, "bird")


@artist("LEAF_HUSHFIN")
def hushfin(n, key):
    p = setting(n, "water")
    dot(121, 107, 86, LAGOON)
    dot(121, 107, 71, "#2b7a94")
    dot(115, 121, 52, BLUE)
    for x, y, r in ((78, 47, 19), (150, 38, 25), (184, 72, 13)):
        dot(x, y, r, None, ICE, 1.2, r * 0.22)
    # A rope from one of the boats, and the rim of something very large below.
    trace(INK, 4, "188 32 Q 178 88 190 168")
    trace(TAN, 2, "188 32 Q 178 88 190 168")
    coat(TEAL, "62 188 C 74 160 160 158 180 187 Q 124 203 62 188", DARK, 2)
    trace(ICE, 2, "74 183 C 92 168 144 167 166 181")
    # A school shaped like one enormous fish. Every one looks the same way.
    school = []
    for i in range(9):
        x = 48 + i * 15.5
        tall = (0, 1, 2, 3, 3, 2, 1, 1, 2)[8 - i]
        for j in range(-tall, tall + 1):
            school.append((x + (j % 2) * 5, 104 + j * 13.2 - (i - 4) * 0.8))
    for k, (x, y) in enumerate(school):
        if (x - 121) ** 2 + (y - 107) ** 2 > 79**2:
            continue
        big = 1.0
        c = ("#9fb2bf", "#b9c8cd", "#8da0b3")[k % 3]
        fill(c, [(x + 6 * big, y), (x + 13, y - 5), (x + 11, y), (x + 13, y + 5)], DARK, 1)
        dot(x, y, 8.4, c, DARK, 1.1, 4.4)
        line(WHITE, 1.5, (x - 4, y - 2), (x + 4, y - 2.5))
        dot(x - 4.6, y - 0.6, 1.6, WHITE)
        dot(x - 4.9, y - 0.6, 0.9, DARK)
    # One close up, eyes politely shut.
    wash("#e8cd98", "150 172 Q 196 160 238 174 L 238 208 L 146 208")
    trace(BRASS, 1.2, "150 172 Q 196 160 238 174")
    coat("#b9c8cd", "158 190 Q 178 170 208 184 L 226 174 L 221 190 L 228 204 L 208 196 Q 178 208 158 190")
    wash(WHITE, "166 187 Q 182 176 204 186 Q 184 184 166 187")
    coat("#8da0b3", "182 180 Q 190 168 202 172 L 198 182", INK, 1.2)
    plume((184, 192), (199, 200), 8, "#8da0b3")
    trace(INK, 1.8, "166 189 Q 170 193 174 189")
    trace(INK, 1.2, "160 192 Q 164 194 166 196")
    return finish(p)


@artist("LEAF_SNAIL")
def wicksnail(n, key):
    p = setting(n, "night")
    # A column with a line of light all the way up the middle of it.
    coat("#8d8a92", "74 20 L 170 20 L 176 198 L 68 198")
    wash("#a7a2a6", "82 20 L 108 20 L 106 198 L 76 198")
    wash(IRON, "150 20 L 170 20 L 176 198 L 158 198")
    for y in (62, 170):
        line(SLATE, 1.6, (72, y), (173, y))
    for w, c in ((13, "#c79d5e"), (8, GOLD), (3.6, WHITE)):
        trace(c, w, "116 198 Q 106 176 118 160 Q 126 148 122 138")
    for r, c in ((62, "#b19a7c"), (51, "#d3b57e"), (41, "#ecd294")):
        dot(121, 106, r, c)
    # Foot first, then the lantern it was born with.
    coat(TAN, "96 148 Q 88 120 100 92 Q 106 66 124 54 Q 144 52 146 70 Q 142 92 140 112 Q 142 138 128 152 Q 110 160 96 148")
    wash(WASH, "104 142 Q 98 118 108 94 Q 114 70 128 60 Q 136 60 134 72 Q 126 92 122 112 Q 122 134 116 146")
    for a, b in (((128, 58), (114, 32)), ((139, 60), (150, 34))):
        line(INK, 6, a, b)
        line(TAN, 3.4, a, b)
        dot(*b, 6, WHITE, INK, 1.6)
        dot(b[0] + 1, b[1] - 1, 3.2, DARK)
    trace(INK, 1.6, "126 74 Q 132 80 139 75")
    dot(120, 114, 35, BRASS, INK, 2)
    dot(120, 114, 30, SUN, BRICK, 1.2)
    dot(120, 114, 23, BUTTER)
    dot(120, 114, 14, WHITE)
    spiral = [ray(120, 114, 30 - i * 0.44, i * 0.27) for i in range(62)]
    line(BRASS, 3, *spiral)
    for i in range(8):
        a = i * pi / 4
        line(GOLD, 1.9, ray(120, 114, 40, a), ray(120, 114, 47 + (i % 2) * 5, a))
    # Two friends much further up, no bigger than stars.
    for x, y in ((48, 62), (202, 92)):
        for r, c in ((8, "#8a7a68"), (4.8, GOLD), (2.2, WHITE)):
            dot(x, y, r, c)
    return finish(p)


@artist("LEAF_PANEFISH")
def panefish(n, key):
    p = setting(n, "water")
    dot(121, 107, 86, TEAL)
    dot(121, 107, 72, "#2b8a86")
    # The window it left, with one gap.
    coat("#b3a596", "150 26 L 150 62 L 194 80 L 194 48 Q 178 22 150 26", INK, 1.5)
    for q, c in (((154, 31, 168, 47), "#83b9d0"), ((172, 36, 187, 54), ROSE), ((154, 50, 168, 63), DARK), ((172, 57, 187, 71), LILAC)):
        x, y, u, v = q
        fill(c, [(x, y), (u, y + 3), (u, v + 3), (x, v)], INK, 1.3)
    for x, y, u in ((38, 60, 90), (52, 172, 118), (142, 180, 192)):
        line(ICE, 1.6, (x, y), (u, y))
    def pane(x, y, k, colors, turn=0):
        m = lambda u, v: (x + k * (u * cos(turn) - v * sin(turn)), y + k * (u * sin(turn) + v * cos(turn)))
        nose, top, back, low, mid = m(-62, 4), m(-6, -42), m(46, 0), m(-6, 42), m(-8, 0)
        fill(colors[4], [back, m(80, -30), m(70, 0), m(80, 30)], DARK, 2.8 * k)
        line(DARK, 2 * k, back, m(70, 0))
        for c, pts in zip(colors, ((nose, top, mid), (top, back, mid), (nose, mid, low), (mid, back, low))):
            fill(c, pts, DARK, 2.8 * k)
        line(WHITE, 2 * k, m(-44, -7), m(-13, -31))
        line(WHITE, 1.4 * k, m(3, -26), m(26, -8))
        dot(*m(-34, -4), 6.4 * k, WHITE, DARK, 1.5 * k)
        dot(*m(-35, -4), 3.2 * k, DARK)
        line(DARK, 1.8 * k, m(-54, 9), m(-44, 12))
    pane(170, 160, 0.42, (LILAC, SUN, ICE, ROSE, LILAC), -0.24)
    pane(60, 158, 0.34, (SUN, ROSE, SAGE, ICE, SUN), 0.2)
    pane(116, 106, 1.0, (ICE, SUN, ROSE, "#a9c98a", LILAC), 0.06)
    for x, y, r in ((44, 90, 4), (38, 77, 2.8), (46, 68, 1.9)):
        dot(x, y, r, None, WHITE, 1.2)
    return finish(p)


@artist("LEAF_WARDEN")
def riverwarden(n, key):
    p = setting(n, "stone")
    # Shoulders that fill the page. The page had to be turned to fit them.
    coat("#3b5a78", "28 196 Q 30 146 66 128 L 176 128 Q 212 146 214 196")
    wash("#4d7187", "40 190 Q 44 152 72 136 L 92 136 Q 62 162 62 194")
    for i, x in enumerate((48, 70, 172, 194)):
        for y in (160, 178):
            coat("#5f8a80" if (i + y) % 4 else SLATE, f"{x-10} {y-6} Q {x} {y-10} {x+10} {y-6} Q {x+8} {y+9} {x} {y+12} Q {x-8} {y+9} {x-10} {y-6}", INK, 1)
    coat("#6f9285", "68 92 C 62 58 88 40 121 40 C 154 40 180 58 174 92 C 172 122 146 134 121 134 C 96 134 70 122 68 92")
    wash("#a9bfa2", "76 96 Q 82 72 106 66 Q 88 88 92 118 Q 78 110 76 96")
    # Whiskers like a catfish, and reeds for a beard.
    for s in (-1, 1):
        trace(INK, 5.4, f"{121+s*38} 100 Q {121+s*66} 92 {121+s*82} 112")
        trace("#a9bfa2", 3, f"{121+s*38} 100 Q {121+s*66} 92 {121+s*82} 112")
    for i in range(11):
        x = 84 + i * 7.4
        y = 170 + (i * 7) % 13 - abs(i - 5) * 3
        plume((x, 108), (x + (i - 5) * 0.7, y), 11, SAGE if i % 2 else REED, INK, WASH)
    coat("#6f9285", "84 104 Q 121 122 158 104 Q 152 116 121 118 Q 90 116 84 104", INK, 1.3)
    trace(INK, 2.1, "98 101 Q 121 113 144 101")
    for s in (-1, 1):
        eye(121 + s * 25, 80, 10, SUN, s * -0.4)
        plume((121 + s * 12, 62), (121 + s * 42, 63), 10, REED, INK, SAGE)
    for x in (115, 127):
        dot(x, 92, 1.8, INK)
    # The smallest hat in the building.
    coat(GOLD, "98 40 Q 121 32 146 40 Q 121 48 98 40")
    coat(SUN, "108 38 L 111 18 Q 121 13 132 18 L 135 38 Q 121 43 108 38")
    line(RED, 4, (110, 33), (134, 33))
    # Finger and thumb round a very small cup.
    coat("#6f9285", "158 196 Q 158 166 176 158 Q 190 152 192 162 Q 190 170 180 174 Q 194 176 190 186 Q 186 196 180 200")
    coat("#6fc4ff", "188 148 L 208 148 L 205 164 L 191 164")
    line(WHITE, 1.6, (191, 151), (193, 161))
    trace(INK, 1.7, "207 152 Q 215 153 206 160")
    for x in (194, 201):
        trace(PAPER, 2, f"{x} 144 Q {x+4} 138 {x} 133 Q {x-4} 128 {x} 122")
    return finish(p)


@artist("LEAF_SENTINEL")
def sentinel(n, key):
    p = setting(n, "stone")
    # Kelp cloak first, so the shield can stand in front of everything.
    for i in range(6):
        plume((92 + i * 11, 74), (80 + i * 15, 176 + (i * 13) % 17), 13, REED if i % 2 else SAGE, INK, STEM)
    coat("#47606a", "96 116 L 150 116 L 146 160 L 150 194 L 130 194 L 124 160 L 118 194 L 98 194 L 102 160")
    coat("#5d7d88", "88 78 Q 123 60 158 78 L 152 122 Q 123 134 94 122")
    wash("#83a4ab", "96 82 Q 108 74 116 74 L 112 122 L 100 118")
    coat("#5d7d88", "101 66 C 99 34 111 22 123 22 C 136 22 147 34 145 66 Q 123 78 101 66")
    coat(DARK, "107 47 L 139 47 L 137 59 L 109 59", INK, 1.2)
    for s in (-1, 1):
        dot(123 + s * 8, 53, 3.6, "#76f0c8")
        dot(123 + s * 8, 53, 1.4, WHITE)
    for x, y, r in ((151, 84, 5), (158, 92, 4), (148, 95, 3.4)):
        dot(x, y, r, PAPER)
        dot(x, y, r * 0.4, IRON)
    # Sword, held quite politely.
    coat("#c3d0d2", "184 168 L 178 58 Q 184 42 190 58 L 194 168")
    line(BRASS, 6, (174, 168), (204, 166))
    line(WALNUT, 7, (189, 168), (190, 190))
    coat("#47606a", "154 88 Q 184 108 196 168 Q 188 180 178 172 Q 168 128 146 112")
    # A church door makes a very good shield.
    coat(WALNUT, "44 194 L 44 104 Q 48 72 76 58 Q 104 72 108 104 L 108 194")
    wash("#8a5140", "50 190 L 50 106 Q 54 84 68 72 L 66 190")
    for y in (104, 142, 178):
        line("#4f8f86", 7, (44, y), (108, y))
        for x in (52, 76, 100):
            dot(x, y, 2.4, SUN)
    line(INK, 1.4, (76, 60), (76, 194))
    return finish(p)


@artist("LEAF_WISP")
def wisp(n, key):
    p = setting(n, "night")
    trace("#8fe8ff", 2.4, "30 160 Q 62 190 82 150 Q 96 118 70 104 Q 46 96 52 72")
    trace(WHITE, 1, "30 160 Q 62 190 82 150 Q 96 118 70 104 Q 46 96 52 72")
    # The cage is bent. The flame has opinions.
    coat("#4f8fd0", "126 158 C 86 142 90 104 108 90 Q 112 104 120 98 C 118 68 128 48 148 34 Q 144 62 158 80 C 178 104 170 146 126 158")
    coat("#8fe8ff", "128 152 C 102 140 104 116 116 104 Q 122 114 128 106 Q 128 84 142 66 Q 142 88 152 98 C 162 118 156 142 128 152", "#4f8fd0", 1.2)
    coat(WHITE, "130 146 C 116 138 118 124 126 116 Q 132 122 136 110 C 148 122 146 140 130 146", None)
    for x in (118, 140):
        dot(x, 128, 3, DARK)
    trace(DARK, 1.8, "122 138 Q 130 132 138 139")
    for a, b in (((84, 160), (96, 62)), ((176, 160), (170, 62)), ((130, 168), (138, 50))):
        line(BRASS, 4.4, a, b)
        line(GOLD, 1.6, a, b)
    coat(BRASS, "78 158 L 182 158 Q 176 180 130 182 Q 84 180 78 158")
    coat(GOLD, "88 64 Q 132 26 178 62 Q 134 76 88 64")
    line(BRASS, 4, (134, 40), (136, 22))
    for x, y in ((200, 92), (212, 128), (62, 40), (196, 44)):
        coat("#8fe8ff", f"{x} {y-7} L {x+4} {y} L {x} {y+7} L {x-4} {y}", None)
    return finish(p)


@artist("LEAF_UNDERTOW")
def undertow(n, key):
    p = setting(n, "stone")
    for i in range(7):
        plume((82 + i * 13, 90), (60 + i * 20, 188 + (i * 11) % 13), 16, REED if i % 2 else SAGE, INK, STEM)
    coat("#415a75", "76 98 Q 122 70 168 98 L 164 196 L 80 196")
    wash("#5f8fc4", "84 104 Q 100 92 110 92 L 106 190 L 88 190")
    line(GOLD, 6, (78, 150), (166, 150))
    line(GOLD, 3, (122, 92), (122, 196))
    # A crest of coral, like a very stern crown.
    for x, y in ((90, 34), (106, 18), (123, 10), (140, 18), (156, 34)):
        plume((123, 52), (x, y), 9, CLAY, INK, ROSE)
    coat("#415a75", "94 90 C 88 52 104 38 123 38 C 142 38 158 52 152 90 Q 123 104 94 90")
    coat(DARK, "101 64 L 145 64 L 142 80 L 104 80", INK, 1.2)
    for s in (-1, 1):
        dot(123 + s * 11, 72, 4.6, "#8fe8ff")
        dot(123 + s * 11, 72, 1.8, WHITE)
    # An anchor on the end of a pole.
    line(WALNUT, 7, (202, 200), (202, 60))
    coat("#c3cbd6", "198 74 L 198 34 L 206 34 L 206 74")
    trace(INK, 11, "176 56 Q 180 80 202 80 Q 224 80 228 56")
    trace("#c3cbd6", 7, "176 56 Q 180 80 202 80 Q 224 80 228 56")
    coat("#415a75", "160 104 Q 192 112 208 134 Q 204 148 192 146 Q 172 136 152 134")
    # And a bell full of light, in case anyone is late.
    coat("#415a75", "86 104 Q 54 112 44 132 Q 48 144 60 142 Q 76 134 92 134")
    coat("#6fae9c", "36 178 Q 40 144 50 138 Q 62 138 66 146 Q 74 160 76 178")
    coat("#8fe8ff", "44 178 L 68 178 Q 64 196 56 198 Q 48 196 44 178", "#4f8fd0", 1.2)
    dot(56, 185, 3, WHITE)
    return finish(p)


@artist("LEAF_HEDGEBACK")
def hedgeback(n, key):
    p = setting(n, "grass")
    for x in (78, 104, 146, 170):
        line(WALNUT, 8, (x, 150), (x - 3, 186))
        line(WALNUT, 3, (x - 3, 186), (x - 12, 188))
    # Clipped into a neat barrel, once.
    coat("#34604a", "62 128 C 54 82 92 60 132 62 C 180 62 204 92 200 126 C 198 158 160 168 126 166 C 92 166 68 158 62 128")
    for i in range(11):
        x, y = ray(134, 116, 58 + (i % 3) * 5, -pi * (0.04 + i * 0.088))
        plume((134 + (x - 134) * 0.72, 116 + (y - 116) * 0.72), (x, y), 14, "#5a8a4e" if i % 2 else "#467652", INK)
    wash("#5a8a4e", "92 84 Q 120 70 150 74 L 142 92 Q 116 90 98 100")
    # All the thorns go in front.
    for i in range(8):
        x, y = ray(66, 126, 34, pi * (0.62 + i * 0.107))
        coat(BUTTER, f"{70} {120 + i * 3 - 10} L {x} {y} L {72} {126 + i * 3 - 10}", INK, 1.2)
    for s, (x, y) in enumerate(((78, 106), (98, 104))):
        dot(x, y, 5.6, SUN)
        dot(x - 1, y, 2.2, DARK)
    line(DARK, 4, (68, 94), (84, 102))
    line(DARK, 4, (108, 92), (92, 100))
    trace(DARK, 2.2, "78 128 Q 90 120 104 128")
    # The back of it is only leaves, and one flower.
    trace(SAGE, 4, "200 118 Q 216 108 214 94")
    for i in range(5):
        x, y = ray(214, 90, 7, i * 2 * pi / 5)
        dot(x, y, 5, ROSE, INK, 0.8)
    dot(214, 90, 3.4, SUN)
    return finish(p)


@artist("LEAF_GLOAMCAP")
def gloamcap(n, key):
    p = setting(n, "night")
    # Where it was a moment ago.
    trace(LILAC, 2, "42 180 Q 58 170 74 180")
    trace(LILAC, 2, "48 186 Q 58 180 68 186")
    coat(BUTTER, "106 178 Q 114 146 110 124 L 148 124 Q 146 148 154 178 Q 130 188 106 178")
    wash(PAPER, "112 176 Q 120 146 116 126 L 126 126 Q 128 152 124 178")
    coat("#cbb6e4", "72 122 Q 130 146 188 122 Q 176 108 130 106 Q 84 108 72 122")
    coat("#7a5aa8", "64 122 C 58 78 96 38 132 38 C 170 38 202 80 196 122 Q 130 104 64 122")
    wash("#9a7cc8", "80 106 C 80 74 104 50 126 48 C 104 64 96 84 98 104")
    for x, y, r in ((92, 88, 7), (122, 62, 8), (150, 88, 9), (176, 98, 6), (164, 62, 5), (116, 96, 5)):
        dot(x, y, r, "#e8d4ff", INK, 1)
    for x in (120, 142):
        dot(x, 144, 3.6, DARK)
    line(DARK, 3, (112, 134), (124, 139))
    line(DARK, 3, (150, 134), (138, 139))
    trace(DARK, 2.2, "122 160 Q 131 153 140 160")
    for x, y, r in ((52, 96, 4), (38, 116, 3), (214, 92, 4), (208, 146, 5), (54, 142, 5), (222, 120, 3)):
        dot(x, y, r, LILAC, PAPER, 0.8)
    return finish(p)


@artist("LEAF_STRAW")
def straw_warden(n, key):
    p = setting(n, "grass")
    # Two friends on the way round the back.
    for x, y in ((52, 128), (202, 124)):
        coat("#7f9488", f"{x-13} {y+44} L {x-9} {y} L {x+9} {y} L {x+13} {y+44}", INK, 1.2)
        dot(x, y - 9, 9, TAN, INK, 1.2)
        coat(BRICK, f"{x-17} {y-14} L {x+17} {y-14} L {x+7} {y-20} L {x+3} {y-34} L {x-7} {y-20}", INK, 1.2)
    for x in (112, 138):
        line(WALNUT, 6, (x, 164), (x, 196))
        for d in (-7, 0, 7):
            line(GOLD, 2, (x, 186), (x + d, 200))
    for i in range(9):
        line(GOLD, 3, (100 + i * 6, 160), (92 + i * 8, 178))
    coat("#3f6b62", "96 166 L 104 98 Q 125 88 146 98 L 154 166 Q 125 174 96 166")
    wash("#5b8a7e", "102 160 L 108 102 L 118 97 L 114 164")
    line(SUN, 5, (99, 136), (151, 136))
    coat("#3f6b62", "106 100 Q 80 104 64 98 L 62 108 Q 84 120 106 116")
    for d in (-6, 0, 6):
        line(GOLD, 3, (64, 103), (50, 103 + d))
    coat("#3f6b62", "144 100 Q 168 96 180 82 L 188 92 Q 172 112 146 116")
    line(BRASS, 5, (190, 150), (184, 30))
    line(IRON, 5, (166, 34), (202, 28))
    for i in range(5):
        x = 167 + i * 8.5
        line(IRON, 3, (x, 34 - i), (x - 1, 18 - i))
    # A flour sack, with a smile somebody took trouble over.
    coat("#e6cfa0", "102 92 C 92 62 106 48 125 48 C 144 48 158 62 148 92 Q 125 104 102 92")
    # Two buttons that don't match.
    for x, r, ink in ((114, 5.4, RED), (137, 6.2, BLUE)):
        dot(x, 71, r, ink, INK, 1.2)
        for d in (-1.6, 1.6):
            dot(x + d, 71, 0.8, PAPER)
    trace(DARK, 2, "110 84 Q 125 96 141 84")
    for x in (103, 147):
        dot(x, 82, 4, PINK if "PINK" in globals() else ROSE)
    coat(WALNUT, "82 54 Q 125 38 168 54 Q 125 66 82 54")
    coat(WALNUT, "102 50 Q 104 20 132 14 Q 146 22 148 50 Q 125 56 102 50")
    trace(RED, 6, "103 46 Q 125 54 147 46")
    return finish(p)


@artist("LEAF_OLD_HEDGE")
def old_hedge(n, key):
    p = setting(n, "stone")
    for x, d in ((78, -14), (100, -6), (146, 6), (168, 14)):
        coat(WALNUT, f"{x-8} 164 L {x+8} 164 L {x+d+5} 198 L {x+d-7} 198", INK, 1.2)
    for s in (-1, 1):
        coat(WALNUT, f"{123+s*62} 96 Q {123+s*96} 104 {123+s*98} 150 L {123+s*84} 152 Q {123+s*82} 118 {123+s*58} 116")
        for d in (-9, 0, 9):
            line(WALNUT, 4, (123 + s * 91, 150), (123 + s * 91 + d, 168))
    # As big as a barn.
    coat("#24443a", "56 168 C 40 112 66 46 123 40 C 180 46 206 112 190 168 Q 123 184 56 168")
    coat("#34604a", "66 158 C 54 108 76 56 123 50 C 170 56 192 108 180 158 Q 123 172 66 158", None)
    for i in range(16):
        x, y = ray(123, 116, 66 + (i % 3) * 4, -pi * (-0.08 + i * 0.077))
        plume((123 + (x - 123) * 0.78, 116 + (y - 116) * 0.78), (x, y), 13, "#5a8a4e" if i % 2 else "#467652", INK)
    for x, y, u, v in ((66, 92, 48, 80), (182, 90, 200, 78), (74, 132, 54, 134), (174, 134, 196, 138)):
        coat(BUTTER, f"{x} {y-4} L {u} {v} L {x} {y+4}", INK, 1)
    # A nest, and in it a bird who has seen it all before.
    coat(BRASS, "98 40 Q 123 56 148 40 Q 144 28 123 28 Q 102 28 98 40")
    coat(BLUE, "112 32 Q 112 14 125 14 Q 138 16 136 32")
    dot(121, 21, 1.8, WHITE)
    coat(SUN, "112 21 L 103 24 L 113 26", INK, 1)
    for s in (-1, 1):
        dot(123 + s * 21, 92, 9, SUN, INK)
        dot(123 + s * 20, 93, 3.6, DARK)
        line("#1f2f2a", 7, (123 + s * 7, 82), (123 + s * 38, 74))
        for i in range(3):
            plume((123, 110), (123 + s * (24 + i * 9), 122 + i * 6), 7, "#a9c08a", INK)
    # The one odd thorn.
    coat(SUN, "150 146 L 148 130 L 154 138 L 158 127 L 162 138 L 168 130 L 166 146", INK, 1.3)
    return finish(p)


@artist("LEAF_RATTLEBRIAR")
def rattlebriar(n, key):
    p = setting(n, "stone")
    for i in range(3):  # One, two, three
        trace(TAN, 2, f"{30+i*4} {182-i*7} Q {60+i*4} {174-i*7} {84+i*4} {182-i*7}")
    coat("#7a4f3a", "58 122 C 52 74 90 48 132 48 C 180 48 208 82 204 124 C 200 164 164 178 128 176 C 90 174 62 160 58 122")
    for i in range(15):
        a = i * 2 * pi / 15
        x, y = ray(131, 113, 66 + (i % 3) * 5, a)
        plume((131 + (x - 131) * 0.72, 113 + (y - 113) * 0.72), (x, y), 13, "#b5773f" if i % 2 else "#99603a", INK)
    for a in (-2.6, -2.1, -1.65, -1.2, -0.75, -0.3):  # Half a kitchen
        u, v = ray(131, 113, 58, a)
        x, y = ray(131, 113, 86, a)
        line(IRON, 3, (u, v), (x, y))
        dot(x, y, 6.5, WHITE, INK, 1.2)
        dot(x - 1, y - 1, 3, "#c9d3d9")
    for i in range(7):
        x, y = ray(76, 122, 38, pi * (0.62 + i * 0.12))
        coat(BUTTER, f"80 {112+i*3} L {x} {y} L 82 {118+i*3}", INK, 1.2)
    for x in (88, 110):
        dot(x, 104, 6, SUN, INK)
        dot(x - 1, 104, 2.4, DARK)
    line(DARK, 4, (78, 92), (95, 99))
    line(DARK, 4, (120, 91), (103, 98))
    trace(DARK, 2.2, "90 126 Q 101 119 112 126")
    return finish(p)


@artist("LEAF_LAMPWICK")
def lampwick(n, key):
    p = setting(n, "night")
    for r in (92, 108):
        trace(BUTTER, 1.8, f"{128-r} 178 Q 128 {178-r*0.2} {128+r} 178")
    coat(SUN, "102 180 Q 112 142 108 116 L 150 116 Q 148 142 158 180 Q 130 192 102 180")
    wash(BUTTER, "114 176 Q 122 146 118 124 L 140 124 Q 138 146 146 176 Q 130 182 114 176")
    line(IRON, 2, (118, 172), (121, 128))
    line(IRON, 2, (142, 172), (139, 128))
    coat("#ffd98a", "66 118 Q 130 142 194 118 Q 178 104 130 102 Q 82 104 66 118")
    coat("#356e8c", "56 118 C 50 72 92 30 132 30 C 174 30 210 74 204 118 Q 130 98 56 118")
    wash("#5790ac", "74 102 C 74 70 102 44 126 42 C 102 60 94 80 96 96")
    for x, y, r in ((88, 84, 8), (122, 56, 9), (156, 84, 10), (184, 98, 6), (168, 56, 5)):
        dot(x, y, r, "#cfe8ff", INK, 1)
    line(IRON, 5, (132, 32), (134, 16))
    coat(IRON, "122 16 L 146 16 L 140 8 L 128 8", INK, 1.2)
    for x in (120, 142):
        dot(x, 140, 4, DARK)
    line(DARK, 2.4, (112, 129), (124, 127))
    line(DARK, 2.4, (150, 129), (138, 127))
    dot(131, 156, 5.5, DARK)  # Hic
    for x, y, r in ((40, 96, 4), (32, 122, 3), (222, 90, 4), (218, 140, 5)):
        dot(x, y, r, SUN, PAPER, 0.8)
    return finish(p)


@artist("LEAF_LONG_TOM")
def long_tom(n, key):
    p = setting(n, "grass")
    for s in (-1, 1):
        line(BRASS, 5, (123 + s * 9, 112), (123 + s * 20, 200))
        line(WALNUT, 5, (123 + s * 4, 142), (123 + s * 22, 142))
    coat("#7c3f57", "102 132 L 107 82 Q 123 74 139 82 L 144 132 Q 123 140 102 132")
    line(SUN, 4, (104, 112), (142, 112))
    for i in range(7):
        line(GOLD, 2.6, (106 + i * 6, 130), (102 + i * 7, 146))
    # One arm holds a nest, very carefully. The other has the rake.
    coat("#7c3f57", "108 86 Q 86 92 70 84 L 68 93 Q 86 104 108 98")
    coat(WALNUT, "48 82 Q 62 98 76 82 Q 74 90 62 92 Q 50 90 48 82")
    for x in (56, 62, 68):
        dot(x, 80, 4, "#bfe2ea", INK, 0.9)
    coat("#7c3f57", "138 86 Q 160 82 172 66 L 180 74 Q 164 98 139 98")
    line(BRASS, 4, (186, 130), (178, 22))
    line(IRON, 4, (162, 26), (196, 20))
    for i in range(5):
        line(IRON, 2.6, (163 + i * 8, 26 - i * 1.2), (162 + i * 8, 12 - i))
    coat("#e6cfa0", "104 78 C 96 54 108 44 123 44 C 140 44 150 54 142 78 Q 123 88 104 78")
    for x, r, ink in ((115, 4.6, BLUE), (131, 5.2, RED)):
        dot(x, 62, r, ink, INK, 1.1)
    dot(123, 73, 3.2, DARK)  # Whistling
    for x, y in ((92, 60), (84, 48)):
        dot(x, y, 2.4, DARK)
        line(DARK, 1.6, (x + 2, y), (x + 3, y - 10))
    coat("#2d2836", "92 47 Q 123 36 154 47 Q 123 56 92 47")
    coat("#2d2836", "105 45 L 102 10 Q 123 4 144 10 L 141 45 Q 123 50 105 45")
    trace(RED, 5, "105 40 Q 123 46 141 40")
    return finish(p)


@artist("LEAF_BRIAR_KING")
def briar_king(n, key):
    p = setting(n, "stone")
    for x, y in ((20, 88), (228, 88), (24, 172)):  # Three cords
        trace(RED, 3.6, f"{x} {y} Q {(x+123)/2} {(y+132)/2+14} 123 134")
        trace(SUN, 1.2, f"{x} {y} Q {(x+123)/2} {(y+132)/2+14} 123 134")
    coat("#7c4a78", "92 100 Q 66 146 62 186 L 82 176 L 92 190 L 108 172 L 140 174 L 156 190 L 166 176 L 186 186 Q 180 146 154 100 Z")
    wash("#9a6496", "88 112 Q 74 146 70 178 L 80 170 Q 84 140 98 114 Z")
    for a, b, c in ((62, 204, "#5d4348"), (184, 204, "#5d4348"), (84, 208, "#80604f"), (162, 208, "#80604f"), (118, 210, "#a98a68")):
        coat(c, f"{116} 172 Q {(a+123)/2} 184 {a} {b} Q {(a+123)/2+6} 196 136 180 Z", INK, 1.3)
    coat("#ffc45a", "114 104 L 134 104 L 136 176 L 112 176 Z", INK, 1)  # Whatever keeps him going
    coat("#5d4348", "96 100 C 90 128 142 140 142 180 L 124 182 C 122 152 80 134 84 104 Z")
    coat("#80604f", "150 100 C 156 128 108 142 104 180 L 122 182 C 126 152 166 134 164 104 Z")
    coat("#a98a68", "112 98 C 104 118 130 128 130 146 L 116 146 C 114 132 92 118 100 98 Z")
    for y in (118, 134, 150):  # One ring for each
        trace(RED, 4.4, f"92 {y} Q 123 {y+13} 156 {y-1}")
        trace(SUN, 1.5, f"92 {y} Q 123 {y+13} 156 {y-1}")
    for k in (-1, 1):
        coat("#80604f", f"{123+k*28} 96 Q {123+k*62} 104 {123+k*54} 146 L {123+k*43} 144 Q {123+k*46} 116 {123+k*24} 112 Z")
        coat("#6f9c58", f"{123+k*20} 98 Q {123+k*36} 84 {123+k*52} 104 Q {123+k*36} 102 {123+k*20} 98")
        for d in (-7, 0, 7):
            line("#e6d3a8", 3, (123 + k * 48, 144), (123 + k * 46 + d, 158))
    coat("#a98a68", "100 82 C 94 54 106 42 123 42 C 140 42 152 54 146 82 Q 138 100 123 102 Q 108 100 100 82")
    wash("#c4a67f", "106 76 C 102 58 112 49 123 48 C 112 56 110 66 112 82 Z")
    for i in range(7):  # A beard of roots
        x = 108 + i * 5
        trace("#f4ead0", 3, f"{x} 90 Q {x+(i-3)} 106 {x+(i-3)*2} {126-abs(i-3)*6}")
    for k in (-1, 1):
        dot(123 + k * 11, 68, 7, "#2c1d2a", INK, 1)
        coat(SUN, f"{123+k*11-5} 70 Q {123+k*11} 76 {123+k*11+5} 70 Z", INK, 0.7)  # Nearly asleep
        # An eyebrow that grew into an antler
        trace("#5d4348", 6, f"{123+k*3} 56 Q {123+k*16} 62 {123+k*27} 52 Q {123+k*44} 42 {123+k*46} 20")
        trace("#5d4348", 4, f"{123+k*42} 38 Q {123+k*54} 34 {123+k*62} 36")
        for x, y in ((46, 20), (62, 36)):
            flower(123 + k * x, y, 5, ROSE)
    coat("#80604f", "119 72 L 127 72 L 130 84 L 116 84", INK, 1)
    trace(DARK, 2, "116 92 Q 123 89 130 92")
    coat(SUN, "99 48 L 88 16 L 105 33 L 111 6 L 122 31 L 131 12 L 138 34 L 156 20 L 148 50 Q 123 40 99 48")
    trace("#d99a3c", 3, "100 46 Q 123 38 147 48")
    return finish(p)


@artist("LEAF_POTLING")
def potling(n, key):
    p = setting(n, "stone")
    for i in range(3):  # Hop, hop, bonk
        trace(TAN, 2, f"{34+i*18} 178 Q {42+i*18} {152-i*4} {50+i*18} 178")
    trace(IRON, 5, "88 92 Q 130 34 172 92")
    coat("#4b4f63", "80 96 Q 72 164 104 178 L 156 178 Q 188 164 180 96 Q 130 108 80 96")
    wash("#6d7389", "90 104 Q 86 150 108 170 L 118 170 Q 100 146 102 106")
    coat("#5b6076", "74 92 Q 130 78 186 92 Q 188 102 130 106 Q 72 102 74 92")
    for x in (102, 156):
        line(IRON, 7, (x, 176), (x - 4, 194))
    for x in (114, 146):
        dot(x, 130, 8, SUN, INK)
        dot(x + 1, 131, 3.2, DARK)
    line(DARK, 4, (103, 117), (122, 124))
    line(DARK, 4, (157, 117), (138, 124))
    trace(DARK, 3, "118 155 Q 130 147 142 155")
    return finish(p)


@artist("LEAF_SKILLET")
def skillet(n, key):
    p = setting(n, "stone")
    trace(TAN, 2.4, "46 150 Q 40 70 118 40")
    line(WALNUT, 11, (166, 150), (204, 196))
    line(BRASS, 4, (196, 187), (204, 196))
    coat("#3f4356", "60 104 C 58 62 92 38 126 40 C 166 42 190 74 184 114 C 178 154 146 172 114 168 C 80 164 62 138 60 104")
    coat("#5d647b", "74 104 C 74 72 98 54 126 55 C 156 56 174 80 170 110 C 165 140 142 156 116 153 C 90 150 75 130 74 104")
    wash("#7c849c", "84 98 C 88 74 106 64 124 64 C 104 72 94 86 92 108")
    coat(WHITE, "104 130 Q 98 116 112 112 Q 122 104 134 112 Q 150 112 146 126 Q 140 142 120 138 Q 108 142 104 130")
    dot(124, 124, 8, SUN, INK, 1)  # Somebody's breakfast
    for x in (104, 142):
        dot(x, 90, 7, SUN, INK)
        dot(x + 1, 91, 3, DARK)
    line(DARK, 4, (94, 78), (112, 84))
    line(DARK, 4, (152, 78), (134, 84))
    return finish(p)


@artist("LEAF_COPPER")
def big_copper(n, key):
    p = setting(n, "stone")
    for x in (92, 128, 164):  # Steam
        trace(PAPER, 5, f"{x} 60 Q {x-14} 44 {x} 32 Q {x+12} 20 {x} 8")
    trace(TAN, 2.4, "170 62 Q 214 40 232 84")
    trace(TAN, 2.4, "232 104 Q 218 128 190 112")
    coat("#b96a3c", "48 84 C 34 150 66 192 124 192 C 184 192 216 150 202 84 Q 124 104 48 84")
    wash("#dc9360", "60 96 C 52 144 72 176 98 184 L 112 184 C 82 164 78 128 80 100")
    coat("#d58550", "42 78 Q 124 56 208 78 Q 210 92 124 96 Q 40 92 42 78")
    coat("#7a3f2b", "56 80 Q 124 66 194 80 Q 180 88 124 89 Q 68 88 56 80", INK, 1)
    for s in (-1, 1):
        trace(BRASS, 7, f"{125+s*80} 106 Q {125+s*104} 112 {125+s*84} 134")
    for x in (98, 150):
        dot(x, 122, 10, SUN, INK)
        dot(x + 1, 123, 4, DARK)
    line(DARK, 5, (84, 105), (108, 112))
    line(DARK, 5, (164, 105), (140, 112))
    trace(DARK, 4, "102 154 Q 124 142 146 154")
    coat("#d58550", "204 86 Q 226 72 246 90 Q 228 102 204 86")  # Off goes the lid
    dot(226, 76, 5, BRASS, INK, 1)
    return finish(p)


@artist("LEAF_DIMLING")
def dimling(n, key):
    p = setting(n, "night")
    for i in range(3):  # Hop, hop, and then gone
        trace(BUTTER, 1.6, f"{26+i*22} 178 Q {37+i*22} {150-i*4} {48+i*22} 178")
    coat("#332a5c", "92 176 Q 78 120 108 92 L 100 62 L 124 82 Q 146 74 166 84 L 190 60 L 186 96 Q 212 128 196 176 Q 184 164 172 178 Q 158 164 144 178 Q 130 164 118 178 Q 106 164 92 176 Z")
    wash("#6b58a8", "108 104 Q 118 88 142 88 Q 118 108 116 148 Q 102 130 108 104")
    for x in (128, 164):
        dot(x, 122, 11, PAPER, INK)
        dot(x - 3, 124, 5, DARK)
        dot(x - 4, 122, 1.6, PAPER)
    trace(PAPER, 2.4, "140 146 Q 146 142 152 146")
    dot(48, 58, 8, SUN, INK)  # The edge of somebody's light
    for i in range(8):
        a = i * pi / 4
        line(SUN, 1.8, ray(48, 58, 13, a), ray(48, 58, 21, a))
    return finish(p)


@artist("LEAF_SNUFFER")
def snuffer(n, key):
    p = setting(n, "night")
    line(BRASS, 8, (134, 128), (128, 188))
    for i in range(3):
        dot(132 - i, 146 + i * 14, 7, BRASS, INK, 1)
    coat("#4b4d66", "112 184 L 144 184 L 150 194 L 106 194 Z")
    coat("#8a8fa6", "88 130 L 128 40 Q 136 32 146 40 L 184 130 Q 136 146 88 130 Z")
    wash("#c2c6d6", "100 124 L 130 50 L 138 48 L 118 130 Z")
    dot(137, 32, 8, BRASS, INK)
    for x in (122, 152):
        dot(x, 100, 8, BUTTER, INK)
        dot(x - 2, 101, 3.4, DARK)
    line(INK, 3, (112, 86), (128, 90))
    line(INK, 3, (162, 86), (146, 90))
    # One candle, just gone out, and it looks very pleased.
    coat(PAPER, "40 192 L 40 140 L 58 140 L 58 192 Z")
    line(INK, 2.4, (49, 140), (50, 130))
    trace("#c2c6d6", 3, "50 126 Q 38 114 50 104 Q 62 94 50 82 Q 42 74 50 64")
    for i in range(3):
        trace(PAPER, 2, f"{84-i*3} {112+i*9} Q {74-i*2} {114+i*9} {66} {118+i*8}")
    return finish(p)


@artist("LEAF_BIG_DIM")
def the_big_dim(n, key):
    p = setting(n, "night")
    for x, s in ((46, .5), (204, .5)):  # The two that are only pretending
        coat("#2b2748", f"{x-26} 120 Q {x-24} 62 {x} 58 Q {x+24} 62 {x+26} 120 Z", None)
        for k in (-1, 1):
            dot(x + 8 * k, 84, 3.4, "#6f7aa8")
    coat("#3a2f66", "58 184 Q 40 110 78 72 L 70 34 L 100 58 Q 122 50 146 58 L 176 34 L 168 72 Q 206 110 188 184 Q 172 168 158 186 Q 142 168 124 186 Q 106 168 90 186 Q 74 168 58 184 Z")
    wash("#6b58a8", "78 84 Q 96 62 124 62 Q 88 84 82 142 Q 64 116 78 84")
    for x in (104, 144):
        dot(x, 94, 13, PAPER, INK)
        dot(x + (2 if x < 124 else -2), 99, 6, DARK)
    line(INK, 3.4, (90, 80), (112, 73))
    line(INK, 3.4, (158, 80), (136, 73))
    trace(PAPER, 2.6, "114 124 Q 124 116 134 124")
    for x, y in ((80, 128), (98, 148), (150, 146), (168, 126), (124, 156)):
        dot(x, y, 5, SUN, INK, 1)
        dot(x, y, 2, PAPER)
    # A cushion, for size. It is this big now.
    coat("#6b58a8", "196 194 Q 192 176 210 174 Q 228 176 224 194 Z")
    line(DARK, 1.8, (202, 184), (208, 185))
    line(DARK, 1.8, (213, 185), (219, 184))
    return finish(p)


@artist("LEAF_NEWT")
def lamp_newt(n, key):
    p = setting(n, "water")
    for i in range(5):  # The lake, with everybody in
        x, y = 44 + i * 40, 178 - (i % 2) * 8
        coat("#7ad3dc", f"{x-9} {y+14} L {x-6} {y-8} L {x} {y-20} L {x+7} {y-6} L {x+9} {y+14} Z", INK, 1.2)
        line(PAPER, 2, (x - 2, y - 8), (x - 3, y + 8))
    dot(56, 62, 24, "#ffe9a0")
    coat("#e8906a", "56 66 Q 78 84 96 100 Q 132 78 168 92 Q 192 82 206 96 Q 212 112 192 118 Q 176 124 162 116 Q 126 136 96 122 Q 70 104 52 74 Z")
    wash("#f6bd92", "98 112 Q 128 124 162 110 Q 176 118 192 112 Q 170 122 160 114 Q 126 132 98 112")
    for x, y, d in ((116, 122, 1), (150, 122, 1), (120, 92, -1), (156, 88, -1)):
        line("#c86f4e", 6, (x, y), (x - 8, y + 18 * d))
        for k in (-1, 0, 1):
            line("#c86f4e", 2.6, (x - 8, y + 18 * d), (x - 8 + 5 * k, y + 25 * d))
    dot(196, 98, 5, DARK, INK)
    dot(195, 96, 1.7, PAPER)
    trace(INK, 1.8, "196 110 Q 202 111 206 106")
    for i in range(5):
        dot(110 + i * 14, 104 - (i % 2) * 5, 3, SUN)
    dot(54, 66, 9, SUN, INK)  # On
    dot(52, 63, 3, PAPER)
    for i in range(8):
        a = i * pi / 4
        line(SUN, 2, ray(54, 66, 14, a), ray(54, 66, 21, a))
    return finish(p)


@artist("LEAF_BOTTLER")
def bottler(n, key):
    p = setting(n, "stone")
    coat("#7fcfa0", "54 92 Q 48 70 72 70 L 150 70 Q 172 76 182 94 L 204 96 L 204 122 L 182 124 Q 172 142 150 148 L 72 148 Q 48 148 54 126 Z")
    wash("#c4f0d4", "66 80 L 148 80 Q 160 84 166 92 L 70 92 Z")
    coat(PAPER, "84 98 L 132 98 L 132 126 L 84 126 Z", INK, 1.4)
    for i in range(3):
        line("#8a8a86", 1.6, (90, 105 + i * 7), (124 - i * 8, 105 + i * 7))
    coat("#f0805a", "198 92 Q 222 88 226 108 Q 224 126 200 126 Z")
    for y, d in ((86, -1), (132, 1)):  # Claws up. How did that look?
        line("#f0805a", 6, (212, 108 + d * 14), (222, y))
        coat("#f0805a", f"{216} {y} Q {214} {y+d*20} {228} {y+d*22} L {224} {y+d*10} L {234} {y+d*16} Q {238} {y+d*2} {226} {y} Z")
    for y in (98, 114):
        line("#f0805a", 3, (222, y), (232, y - 3))
        dot(234, y - 3, 4, DARK, PAPER, 1)
    for x in (70, 104, 138, 170):
        line("#d9604a", 4, (x, 148), (x - 8, 172))
        line("#d9604a", 3, (x - 8, 172), (x - 2, 184))
    for i in range(4):  # Clink
        line(SUN, 2, ray(48, 60, 10, i * pi / 3 + 2.6), ray(48, 60, 20, i * pi / 3 + 2.6))
    return finish(p)


@artist("LEAF_GLIMMER")
def glimmer(n, key):
    p = setting(n, "night")
    coat(BRASS, "36 44 Q 36 26 58 26 L 88 26 Q 110 26 110 44 L 110 188 L 36 188 Z")
    coat("#6f9fb8", "46 48 Q 46 36 60 36 L 86 36 Q 100 36 100 48 L 100 180 L 46 180 Z")
    wash("#a8d8e8", "52 140 L 94 60 L 94 82 L 52 162 Z")
    # Nobody in it. That's because somebody is out.
    coat("#cfeef8", "152 86 L 182 86 L 178 136 L 160 136 Z", "#6fb0cc", 2)
    dot(167, 68, 13, "#cfeef8", "#6fb0cc")
    coat("#eefbff", "154 62 Q 158 46 176 50 Q 186 54 180 64 Q 168 56 154 62 Z", "#6fb0cc", 1.4)
    for x in (162, 171):
        dot(x, 70, 2.4, "#2f4f78")
    line("#cfeef8", 6, (164, 136), (156, 184))
    line("#cfeef8", 6, (174, 136), (186, 182))
    line("#cfeef8", 5, (154, 90), (136, 116))
    line("#cfeef8", 5, (180, 90), (200, 74))
    line(PAPER, 3.4, (200, 74), (214, 36))  # Whatever you were holding
    for x, y in ((140, 50), (206, 112), (130, 160), (212, 168)):
        for a in range(4):
            line(PAPER, 1.6, (x, y), ray(x, y, 9, a * pi / 2))
    return finish(p)


@artist("LEAF_LOOKING")
def tall_mirror(n, key):
    p = setting(n, "night")
    for x, d in ((74, -1), (170, 1)):
        coat(BRASS, f"{x} 164 Q {x+d*4} 184 {x+d*22} 184 L {x+d*22} 194 L {x-d*4} 194 Z")
        line(BRASS, 8, (122 + d * 50, 110), (122 + d * 74, 126 + d * 8))
        dot(122 + d * 76, 128 + d * 8, 9, BRASS, INK)
    for k in (-1, 0, 1):
        coat(SUN, f"{122+k*24-9} {38+abs(k)*6} Q {122+k*30} {10+abs(k)*8} {122+k*36+4} {16+abs(k)*8} Q {122+k*30+4} {26+abs(k)*6} {122+k*24+9} {38+abs(k)*6} Z")
    coat(BRASS, "122 28 Q 180 30 180 102 Q 180 174 122 176 Q 64 174 64 102 Q 64 30 122 28 Z")
    coat("#b8e4f0", "122 42 Q 168 44 168 102 Q 168 160 122 162 Q 76 160 76 102 Q 76 44 122 42 Z")
    wash("#eefbff", "88 122 L 132 50 L 150 58 L 96 144 Z")
    for x in (102, 142):  # Eyes shut, extremely pleased
        trace("#2f4f78", 3, f"{x-10} 94 Q {x} 82 {x+10} 94")
        dot(x + (-8 if x < 122 else 8), 110, 7, "#ffb8c0")
    trace("#2f4f78", 3, "106 124 Q 122 140 138 124")
    coat("#a86a8a", "26 194 L 28 160 L 44 160 L 46 194 Z")  # And somebody being nice about it
    dot(36, 150, 10, "#e8b48a", INK)
    coat("#5a3a30", "26 148 Q 28 134 44 138 Q 48 144 45 150 Q 36 142 26 148 Z", None)
    line("#a86a8a", 5, (44, 168), (56, 156))
    return finish(p)


@artist("LEAF_GULL")
def beach_gull(n, key):
    p = setting(n, "water")
    coat("#e6d3a4", "0 176 Q 60 150 124 156 Q 190 150 242 172 L 242 220 L 0 220 Z", None)
    coat("#a98d74", "72 160 Q 122 184 176 160 L 168 178 Q 122 196 80 178 Z")
    for i in range(7):
        line("#6f5a55", 2, (78 + i * 14, 166 + (i % 2) * 4), (96 + i * 13, 176 - (i % 3) * 4))
    coat(PAPER, "66 134 Q 84 108 124 112 Q 148 110 152 78 Q 154 54 174 54 Q 194 56 192 78 Q 190 100 184 120 Q 178 160 126 164 Q 92 164 66 134 Z")
    coat("#aab6c6", "60 130 Q 96 116 140 128 Q 128 150 98 152 Q 78 150 60 130 Z")
    line(DARK, 4, (60, 130), (80, 140))
    coat("#ffb43a", "190 70 L 214 78 L 190 84 Z")
    dot(178, 70, 4, DARK)
    line(INK, 2.4, (170, 61), (186, 65))  # She's seen people like you before
    coat("#f4fbff", "150 176 L 162 166 L 172 174 L 164 186 Z", INK, 1.6)
    line(SUN, 2, (176, 162), (182, 156))
    line(SUN, 2, (180, 172), (188, 172))
    for i in range(3):
        trace(PAPER, 2, f"{22+i*18} {54+i*12} Q {29+i*18} {46+i*12} {34+i*18} {54+i*12} Q {39+i*18} {46+i*12} {46+i*18} {54+i*12}")
    return finish(p)


@artist("LEAF_CLINKER")
def clinker(n, key):
    p = setting(n, "stone")
    for i in range(4):  # Round and round, and then bonk
        trace(TAN, 2.2, f"{22+i*20} 176 Q {32+i*20} {158-i*5} {42+i*20} 176")
    coat("#5b4650", "96 116 L 118 78 L 156 70 L 190 92 L 200 130 L 184 168 L 146 182 L 110 164 Z")
    coat("#7a5c62", "118 78 L 156 70 L 162 104 L 130 110 Z", INK, 1.2)
    coat("#6a5058", "190 92 L 200 130 L 170 134 L 162 104 Z", INK, 1.2)
    for a, b in (((130, 110), (112, 160)), ((130, 110), (162, 104)), ((162, 104), (170, 134)), ((170, 134), (148, 180)), ((130, 110), (150, 142)), ((150, 142), (170, 134))):
        line("#ff8a3c", 5, a, b)
        line(SUN, 1.8, a, b)
    for x in (134, 164):
        dot(x, 124, 8, SUN, INK)
        dot(x + 1, 125, 3.2, DARK)
    trace(DARK, 3, "138 150 Q 150 144 162 150")
    for i in range(3):
        trace(PAPER, 3, f"{122+i*26} 62 Q {116+i*26} 50 {124+i*26} 40 Q {130+i*26} 30 {122+i*26} 22")
    return finish(p)


@artist("LEAF_HUFFER")
def huffer(n, key):
    p = setting(n, "stone")
    for i in range(4):  # All of it at once
        trace(TAN, 2.6, f"60 {112+i*13} Q 38 {106+i*14} 12 {108+i*16}")
    for x in (118, 146, 176, 198):
        line(BRASS, 9, (x, 158), (x - 4, 190))
        line(INK, 1.4, (x - 11, 191), (x + 5, 191))
    coat("#7a4d38", "98 150 L 212 150 L 208 166 L 102 166 Z")
    for i in range(4):
        y = 148 - i * 19
        coat("#a8543c" if i % 2 else "#c26a4a", f"104 {y} Q 92 {y-10} 106 {y-19} L 204 {y-19} Q 218 {y-10} 206 {y} Z")
    coat("#7a4d38", "100 76 L 210 76 L 206 62 L 104 62 Z")
    line(WALNUT, 7, (116, 62), (98, 34))
    line(WALNUT, 7, (194, 62), (212, 34))
    coat(BRASS, "104 132 L 66 118 L 66 138 L 104 152 Z")
    dot(66, 128, 7, DARK, INK)
    for x in (126, 154):
        dot(x, 98, 10, SUN, INK)
        dot(x - 2, 99, 4, DARK)
    return finish(p)


@artist("LEAF_COLOSSUS")
def ashen_colossus(n, key):
    p = setting(n, "stone")
    for s in (-1, 1):
        coat("#4d4252", f"{122+s*22} 152 L {122+s*50} 152 L {122+s*54} 196 L {122+s*18} 196 Z")
    coat("#6c6070", "62 92 Q 122 70 182 92 Q 200 132 170 164 L 74 164 Q 44 132 62 92")
    wash("#8d8194", "72 98 Q 62 132 88 158 L 100 158 Q 82 128 90 96")
    coat(BRASS, "54 116 L 190 116 L 190 126 L 54 126 Z", INK, 1.2)
    dot(122, 140, 21, DARK, INK, 1.4)
    dot(122, 140, 15, "#ff8a3c", INK, 1)
    for x in (113, 122, 131):
        line(DARK, 3, (x, 124), (x, 156))
    coat("#c98f3f", "96 78 L 100 44 Q 122 32 144 44 L 148 78 Q 122 88 96 78")
    for x in (111, 133):
        dot(x, 60, 7, SUN, INK)
        dot(x, 61, 2.8, DARK)
    line(DARK, 2.4, (112, 74), (132, 74))
    dot(122, 30, 5, SUN, INK, 1)
    line("#4d4252", 14, (62, 104), (36, 132))
    coat(BRASS, "14 128 L 54 128 L 54 156 L 14 156 Z")
    line("#4d4252", 14, (182, 104), (204, 126))
    coat("#d9a03f", "186 124 L 226 124 L 206 190 Z")
    for i in range(3):
        line(INK, 2, (192 + i * 4, 136 + i * 14), (220 - i * 5, 132 + i * 14))
    return finish(p)


@artist("LEAF_TINGUARD")
def tin_guard(n, key):
    p = setting(n, "stone")
    for x in (104, 138):
        line("#62708c", 12, (x, 150), (x, 182))
        coat("#a9b6c8", f"{x-10} 180 Q {x-8} 172 {x+4} 172 L {x+18} 184 L {x+18} 190 L {x-10} 190 Z")
    coat("#a9b6c8", "82 92 Q 122 82 160 92 L 154 154 Q 122 162 88 154 Z")
    wash("#e4eef6", "90 96 Q 100 92 108 91 L 106 154 L 94 152 Z")
    coat("#c4574a", "86 122 Q 122 130 157 122 L 156 132 Q 122 140 87 132 Z", INK, 1.2)
    coat("#8a97b0", "96 46 L 146 46 L 152 88 L 90 88 Z")  # A bucket, worn proudly
    line(INK, 5, (100, 66), (142, 66))
    for x in (111, 131):
        dot(x, 66, 3, "#bfeaff")
    trace("#d9705a", 7, "121 44 Q 124 26 146 28")
    line("#62708c", 9, (156, 100), (184, 84))
    line(BRASS, 5, (184, 100), (190, 44))
    coat("#e4eef6", "190 46 Q 176 40 180 22 Q 190 8 202 22 Q 206 40 190 46 Z")  # Quite a large spoon
    dot(70, 122, 35, "#e4eef6", INK)
    dot(70, 122, 27, "#c4d0de", "#8a97b0")
    wash("#f8fcff", "52 112 Q 60 98 74 98 L 58 128 Z")
    for i in range(4):  # Dong
        line(SUN, 2.4, ray(30, 88, 8, i * pi / 3 + 2.8), ray(30, 88, 19, i * pi / 3 + 2.8))
    return finish(p)


@artist("LEAF_MOTHLIGHT")
def mothlight(n, key):
    p = setting(n, "night")
    for r, c in ((66, "#3f3f63"), (50, "#5a5270"), (36, "#8a7470")):
        dot(122, 150, r, c)
    for d in (-1, 1):
        coat("#b08aa0", f"{122+d*8} 86 Q {122+d*48} 24 {122+d*98} 42 Q {122+d*104} 84 {122+d*60} 104 Q {122+d*28} 108 {122+d*8} 98 Z")
        coat("#f2c0a0", f"{122+d*8} 98 Q {122+d*52} 106 {122+d*66} 132 Q {122+d*48} 154 {122+d*22} 136 Z")
        dot(122 + d * 66, 66, 12, "#f6e0c0", INK, 1.4)
        dot(122 + d * 66, 66, 5, "#7a5a84")
        trace("#e8d8c0", 4, f"{122+d*6} 64 Q {122+d*16} 38 {122+d*34} 30")
        for i in range(4):
            line("#e8d8c0", 1.6, (122 + d * (14 + i * 5), 46 - i * 4), (122 + d * (10 + i * 6), 36 - i * 4))
    coat("#e8d8c0", "108 74 Q 122 60 136 74 Q 142 100 134 122 L 110 122 Q 102 100 108 74 Z")
    for y in (92, 104, 116):
        trace("#b89a84", 2, f"108 {y} Q 122 {y+7} 136 {y}")
    for x in (115, 129):
        dot(x, 78, 4.6, DARK, PAPER, 1)
    coat(SUN, "106 122 Q 122 118 138 122 Q 146 150 122 166 Q 98 150 106 122 Z")  # Its own lamp
    coat(PAPER, "115 130 Q 122 126 129 130 Q 132 146 122 154 Q 112 146 115 130 Z", None)
    for i in range(9):
        line(SUN, 2, ray(122, 146, 34, i * pi / 8), ray(122, 146, 44, i * pi / 8))
    return finish(p)


@artist("LEAF_EMPTY")
def empty_armor(n, key):
    p = setting(n, "stone")
    coat("#b98452", "58 168 L 84 168 L 80 196 L 62 196 Z")  # One bucket each
    coat("#8a97b0", "116 154 L 166 154 L 160 196 L 122 196 Z")
    for d in (-1, 1):
        x = 141 + d * 20
        line("#5a6488", 15, (x, 144), (x + d * 8, 164))
        line("#b8c2d8", 14, (x + d * 8, 164), (x + d * 9, 190))
        dot(x + d * 8, 164, 8, BRASS, INK, 1.4)
    coat("#b8c2d8", "106 86 Q 141 72 176 86 L 166 150 Q 141 158 116 150 Z")
    wash("#e8eef8", "112 90 Q 122 84 128 84 L 128 150 L 120 148 Z")
    dot(141, 112, 13, BRASS, INK, 1.6)
    dot(141, 112, 6, DARK)
    coat("#b8c2d8", "120 38 Q 141 26 162 38 L 164 74 Q 141 84 118 74 Z")
    coat(DARK, "124 52 L 158 52 L 158 60 L 124 60 Z", None)  # Nobody at all
    for i in range(5):
        x = 121 + i * 10
        coat(SUN, f"{x-5} 36 L {x} 16 L {x+5} 36 Z", INK, 1.4)
    for d in (-1, 1):
        dot(141 + d * 38, 90, 13, "#8a97b0", INK, 1.8)
        line("#5a6488", 11, (141 + d * 40, 98), (141 + d * 42, 124))
        line("#b8c2d8", 10, (141 + d * 42, 124), (141 + d * 26, 146))
    # Somebody small, doing exactly the same thing.
    line(SAGE, 8, (66, 150), (56, 176))
    line(SAGE, 8, (76, 150), (86, 176))
    coat("#c4574a", "58 118 Q 71 110 84 118 L 86 154 L 56 154 Z")
    dot(71, 102, 13, "#e8b890", INK)
    coat("#7a4638", "57 100 Q 56 84 72 84 Q 88 86 85 100 Q 72 92 57 100 Z", INK, 1.2)
    for x in (67, 76):
        dot(x, 104, 1.8, DARK)
    return finish(p)


@artist("LEAF_QUAYCAT")
def quay_cat(n, key):
    p = setting(n, "water")
    coat("#6f7394", "0 138 L 242 130 L 242 220 L 0 220 Z", None)
    for x in range(-10, 240, 46):
        line("#565a7c", 2, (x, 138 - x * .03), (x + 24, 208))
    coat(BRASS, "0 156 L 242 148 L 242 172 L 0 180 Z")
    for x in (30, 118, 206):
        coat(SUN, f"{x} {153-x*.034} L {x+10} {153-x*.034} L {x+10} {181-x*.034} L {x} {181-x*.034} Z", INK, 1.2)
    trace("#8d90a6", 13, "190 146 Q 228 150 222 118 Q 218 106 208 110")
    coat("#8d90a6", "62 142 Q 60 98 112 92 Q 178 86 198 128 Q 204 150 186 154 L 78 158 Q 64 156 62 142 Z")
    wash("#aeb1c4", "92 104 Q 130 92 168 104 Q 130 104 92 118 Z")
    for i in range(4):
        trace("#6f7390", 3, f"{118+i*18} {94-i*1} Q {114+i*18} 108 {122+i*18} 118")
    dot(70, 112, 28, "#8d90a6", INK)
    for x, d in ((52, -1), (86, 1)):
        coat("#8d90a6", f"{x-10} 94 L {x+d*4} 68 L {x+10} 90 Z")
        wash("#e8a8b0", f"{x-4} 90 L {x+d*3} 76 L {x+5} 89 Z")
    trace(INK, 2.6, "52 110 Q 58 116 64 110")  # One eye. That will do.
    dot(82, 109, 5.4, "#f2d06a", INK, 1.4)
    line(INK, 2.4, (82, 105), (82, 113))
    coat("#d8d8e4", "56 122 Q 70 114 84 122 Q 80 136 70 134 Q 60 136 56 122 Z", None)
    coat("#e08a94", "66 119 L 74 119 L 70 124 Z", None)
    for d in (-1, 1):
        for y in (122, 128):
            line(PAPER, 1.2, (70 + d * 12, y), (70 + d * 36, y - 3 + (y - 122)))
    coat("#d8d8e4", "78 146 Q 96 142 108 150 Q 104 160 80 159 Z", INK, 1.4)
    return finish(p)


@artist("LEAF_SNOWLING")
def snowling(n, key):
    p = setting(n, "water")
    coat("#eef6fc", "0 176 Q 70 156 128 170 Q 190 182 242 166 L 242 220 L 0 220 Z", None)
    for x, y in ((28, 40), (58, 78), (208, 52), (190, 96), (34, 118), (216, 130)):
        dot(x, y, 4, "#f8fcff")
    for d in (-1, 1):
        line("#7a5a48", 5, (122 + d * 40, 136), (122 + d * 74, 100))
        line("#7a5a48", 3, (122 + d * 64, 111), (122 + d * 80, 114))
    dot(122, 154, 44, "#dce9f6", INK)
    wash("#f8fcff", "88 138 Q 98 116 122 114 Q 102 132 96 162 Z")
    dot(122, 90, 32, "#eef6fc", INK)
    coat("#c4574a", "90 110 Q 122 128 154 110 L 158 124 Q 122 142 88 124 Z")
    coat("#c4574a", "142 122 L 160 120 L 166 156 L 150 158 Z", INK, 1.4)
    for x in (111, 133):
        dot(x, 84, 4, DARK)
    coat("#ff9a4a", "120 92 L 121 101 L 92 99 Z", INK, 1.4)
    trace(INK, 2, "112 108 Q 122 113 132 107")
    dot(122, 40, 17, "#f8fcff", INK)
    for d in (-1, 1):
        trace("#8fb4d8", 2, f"{122+d*24} 34 Q {122+d*30} 40 {122+d*24} 48")
    return finish(p)


@artist("LEAF_FLURRY")
def flurry(n, key):
    p = setting(n, "night")
    for i, (y, w) in enumerate(((178, 18), (156, 32), (130, 48), (102, 62), (72, 74))):
        coat(("#8fc4ec", "#dff2ff")[i % 2], f"{122-w} {y} Q 122 {y+24} {122+w} {y} Q {122+w+6} {y-18} {122+w-8} {y-20} Q 122 {y+2} {122-w+8} {y-20} Q {122-w-6} {y-18} {122-w} {y} Z", INK, 1.6)
    for x in (106, 138):
        dot(x, 90, 7, PAPER, INK, 1.4)
        dot(x, 91, 3.4, "#2f4a7a")
    line(INK, 3, (97, 76), (112, 81))
    line(INK, 3, (147, 76), (132, 81))
    for i in range(11):
        x, y = ray(122, 112, 84 + 10 * (i % 2), i * pi / 5.5)
        for k in range(3):
            line("#eef6fc", 1.8, ray(x, y, 6, k * pi / 3), ray(x, y, -6, k * pi / 3))
    return finish(p)


@artist("LEAF_WINTER")
def bad_winter(n, key):
    p = setting(n, "stone")
    coat("#eef6fc", "0 186 Q 80 170 242 184 L 242 220 L 0 220 Z", None)
    for d in (-1, 1):
        coat("#c4d8ee", f"{122+d*40} 92 Q {122+d*98} 92 {122+d*92} 146 Q {122+d*84} 168 {122+d*62} 160 Q {122+d*64} 124 {122+d*40} 124 Z")
        for i in range(3):
            coat("#8fc4ec", f"{122+d*(66+i*9)} 158 L {122+d*(72+i*9)} 158 L {122+d*(70+i*9)} {182-i*4} Z", INK, 1.2)
    coat("#dce9f6", "58 190 Q 50 92 122 84 Q 194 92 186 190 Q 122 204 58 190 Z")
    wash("#f8fcff", "74 176 Q 72 112 112 100 Q 92 136 94 184 Z")
    dot(122, 80, 36, "#eef6fc", INK)
    for i in range(5):
        x = 122 + (i - 2) * 14
        coat("#8fc4ec", f"{x-7} 50 L {x} {22 - (10 if i == 2 else 0) + abs(i-2)*4} L {x+7} 50 Z", INK, 1.4)
    for x in (108, 136):
        dot(x, 76, 5, "#4f8fd8", INK, 1.2)
    coat("#c4d8ee", "106 92 Q 122 84 138 92 Q 136 106 122 106 Q 108 106 106 92 Z", INK, 1.4)
    trace(INK, 2, "114 98 Q 122 94 130 98")  # It's cross because it's cold
    coat("#3b3a4c", "196 150 L 226 150 L 224 198 L 198 198 Z")  # One stove, just lit
    coat("#ffa040", "204 166 L 218 166 L 218 184 L 204 184 Z", INK, 1.2)
    for i in range(5):
        line(SUN, 2.2, ray(211, 146, 8, pi + i * pi / 4), ray(211, 146, 17, pi + i * pi / 4))
    return finish(p)


@artist("LEAF_SWIFT")
def palace_swift(n, key):
    p = setting(n, "water")
    dot(190, 52, 24, SUN)
    dot(190, 52, 16, PAPER)
    for x, h in ((0, 60), (34, 86), (72, 52), (170, 70), (206, 94)):
        coat("#6a5a82", f"{x} 220 L {x} {220-h} L {x+17} {200-h} L {x+34} {220-h} L {x+34} 220 Z")
        coat("#ffe9a8", f"{x+12} {232-h} L {x+22} {232-h} L {x+22} {248-h} L {x+12} {248-h} Z", INK, 1.2)
    coat("#3a3450", "118 92 Q 60 58 16 84 Q 66 82 104 116 Z")
    coat("#3a3450", "126 92 Q 150 34 212 22 Q 172 56 144 112 Z")
    coat("#3a3450", "146 78 Q 162 84 152 100 L 112 138 L 86 158 L 98 134 L 76 142 L 102 112 Q 124 84 146 78 Z")
    wash("#5a5474", "140 84 Q 150 88 142 98 L 116 122 Q 120 100 140 84 Z")
    coat("#e8dcc8", "148 90 Q 158 88 154 98 L 144 104 Z", INK, 1.2)
    dot(146, 85, 3.2, PAPER, INK, 1)
    coat(BRASS, "157 82 L 168 80 L 158 88 Z", INK, 1.2)
    for x, y, r in ((46, 38, 9), (80, 26, 7), (30, 122, 7)):
        trace("#3a3450", 3, f"{x-r*2} {y-r*.4} Q {x-r*.6} {y-r} {x} {y+r*.4} Q {x+r*.6} {y-r} {x+r*2} {y-r*.4}")
    return finish(p)


@artist("LEAF_MOUNTAIN")
def the_sleeper(n, key):
    p = setting(n, "stone")
    # Only an eyelid. The rest would not fit in the book.
    coat("#d98f7a", "4 60 Q 60 18 128 22 Q 200 26 240 70 L 240 200 L 4 200 Z")
    wash("#efb28f", "18 74 Q 80 34 150 42 Q 110 62 96 106 Q 52 92 18 74")
    trace(INK, 6, "34 118 Q 116 172 212 112")
    for i in range(8):  # Eyelashes like fir trees
        x = 50 + i * 21
        y = 129 + 18 * (1 - ((i - 3.5) / 3.5) ** 2)
        for j in range(3):
            w = 9 - j * 2.4
            coat(SAGE if j % 2 else REED, f"{x-w} {y+10+j*10} L {x+w} {y+10+j*10} L {x} {y+26+j*10} Z", INK, 1)
    for i in range(12):
        x, y = 24 + (i * 37) % 196, 52 + (i * 23) % 50
        trace(GOLD, 2, f"{x} {y} Q {x+5} {y+4} {x+4} {y+12}")
    dot(206, 172, 6, SUN, INK, 1)  # Somebody with a lamp, for size
    line(DARK, 5, (198, 176), (198, 196))
    dot(198, 170, 4.4, BUTTER, INK, 1)
    return finish(p)


@artist("LEAF_BADGER")
def broom_badger(n, key):
    p = setting(n, "night")
    coat("#56713f", "14 190 Q 40 92 118 84 Q 206 90 232 190 Z")
    dot(150, 144, 33, "#7b4a35", INK)
    dot(150, 144, 27, "#c4553c", INK, 1.3)
    for x in (138, 150, 162):
        line("#8f3a2c", 1.4, (x, 120), (x, 168))
    dot(168, 146, 3.4, SUN, INK, 1)
    coat("#8d6a4b", "110 182 L 226 178 L 230 194 L 106 196 Z")
    coat("#7c8291", "52 188 Q 42 132 74 116 Q 106 116 110 152 Q 112 182 98 190 Z")
    coat(WHITE, "66 186 Q 62 148 80 136 Q 98 146 94 186 Z", INK, 1.2)
    for a, b in (((100, 146), (90, 158)),):
        line(INK, 10, a, b)
        line("#5f6472", 6.6, a, b)
    dot(56, 82, 8, "#5f6472", INK)
    dot(100, 82, 8, "#5f6472", INK)
    coat(WHITE, "52 94 Q 54 74 78 72 Q 102 74 104 94 Q 100 112 88 122 Q 78 128 68 122 Q 56 112 52 94")
    coat(DARK, "60 82 Q 66 76 72 78 L 74 118 Q 64 112 60 98 Z", None)
    coat(DARK, "96 82 Q 90 76 84 78 L 82 118 Q 92 112 96 98 Z", None)
    dot(67, 95, 3, WHITE)
    dot(89, 95, 3, WHITE)
    dot(78, 122, 4.6, DARK, INK, 1)
    trace(INK, 1.4, "70 128 Q 78 134 86 128")
    line(INK, 6.6, (38, 118), (44, 176))
    line(TAN, 3.8, (38, 118), (44, 176))
    for i in range(9):
        line(SUN if i % 2 else BRASS, 3, (44, 172), (28 + i * 4, 200 - abs(i - 4)))
    line(BRICK, 3, (39, 178), (50, 176))
    line(INK, 10, (62, 138), (41, 142))
    line("#5f6472", 6.6, (62, 138), (41, 142))
    return finish(p)


@artist("LEAF_FROG")
def puddle_frogs(n, key):
    p = setting(n, "water")
    for x in (28, 46, 204, 218):
        trace(REED, 3, f"{x} 194 Q {x+3} 140 {x-7} 96")
        coat(WALNUT, f"{x-11} 104 L {x-3} 104 L {x-5} 78 L {x-9} 78 Z", INK, 1)
    trace(WHITE, 2, "56 152 Q 74 66 122 60 Q 164 62 178 128")

    def frog(x, y, r, c, leap):
        if leap:
            for d in (-1, 1):
                line(INK, 7, (x + d * r * .5, y + r * .5), (x + d * r * 1.3, y + r * 1.2), (x + d * r * .9, y + r * 1.9))
                line(c, 4, (x + d * r * .5, y + r * .5), (x + d * r * 1.3, y + r * 1.2), (x + d * r * .9, y + r * 1.9))
        else:
            for d in (-1, 1):
                coat(c, f"{x+d*r*.4} {y+r*.2} Q {x+d*r*1.6} {y} {x+d*r*1.3} {y+r*.9} L {x+d*r*.4} {y+r*.9} Z")
        dot(x, y + r * .25, r, c, INK, 1.8, r * .82)
        dot(x, y + r * .5, r * .62, "#e6efb0", None, 1, r * .4)
        for d in (-1, 1):
            dot(x + d * r * .52, y - r * .55, r * .36, c, INK, 1.4)
            dot(x + d * r * .52, y - r * .55, r * .22, SUN)
            dot(x + d * r * .52, y - r * .55, r * .11, DARK)
        trace(INK, 1.6, f"{x-r*.55} {y+r*.1} Q {x} {y+r*.5} {x+r*.55} {y+r*.1}")

    frog(64, 164, 21, "#6d9c45", False)
    frog(122, 170, 23, "#82b14f", False)
    frog(180, 162, 19, "#5c8c50", False)
    frog(124, 78, 21, "#97c255", True)
    for x, y in ((92, 190), (150, 192), (206, 184)):
        dot(x, y, 9, None, WHITE, 1.2, 2.6)
    return finish(p)


@artist("LEAF_FOX")
def mitten_fox(n, key):
    p = setting(n, "ice")
    coat(WHITE, "8 168 Q 90 146 236 164 L 226 204 L 18 204 Z", None)
    coat("#eef3f4", "160 128 Q 214 122 224 82 Q 236 118 214 146 Q 194 164 164 154 Z")
    coat("#cfdce2", "222 84 Q 234 112 216 136 Q 224 108 222 84", None)
    for x, y in ((94, 188), (118, 192), (150, 192), (170, 186)):
        line(INK, 11, (x, 146), (x, y))
        line("#eef3f4", 7.6, (x, 146), (x, y - 18))
        line(DARK, 8.6, (x, y - 17), (x, y - 1), (x - 5, y))
    coat("#eef3f4", "80 142 Q 86 112 126 112 Q 170 110 178 140 Q 172 162 128 160 Q 88 162 80 142")
    wash("#cfdce2", "92 150 Q 130 162 172 148 Q 162 160 126 160 Q 100 160 92 150")
    for a in ("48 96 L 50 58 L 74 82 Z", "82 82 L 100 54 L 106 92 Z"):
        coat("#eef3f4", a)
    wash(ROSE, "54 86 L 54 68 L 67 82 Z")
    wash(ROSE, "88 82 L 97 65 L 100 86 Z")
    coat("#f7fafa", "46 98 Q 58 78 82 80 Q 104 82 108 100 Q 104 122 84 130 L 62 142 Q 54 132 52 120 Q 44 110 46 98")
    eye(66, 104, 3.6, SUN, -1)
    eye(90, 103, 3.6, SUN, -1)
    dot(63, 137, 5, DARK, INK, 1)
    trace(INK, 1.4, "66 140 Q 74 142 80 134")
    for i in range(16):
        x, y = ray(121, 107, 30 + (i * 23) % 52, i * 1.9)
        dot(x, y, 1.7, WHITE)
    return finish(p, "paw")


@artist("LEAF_PIG")
def truffle_pigs(n, key):
    p = setting(n, "grass")
    coat("#6d7d47", "22 182 Q 120 172 224 182 L 214 200 L 34 200 Z", None)

    def pig(x, y, k, c, stripes):
        for d in (-22, -10, 14, 24):
            line(INK, 8 * k + 1.6, (x + d * k, y), (x + d * k, y + 30 * k))
            line(c, 8 * k - 1.2, (x + d * k, y), (x + d * k, y + 29 * k))
        trace(INK, 2.4, f"{x+34*k} {y-8*k} Q {x+48*k} {y-18*k} {x+42*k} {y-4*k}")
        dot(x, y - 4 * k, 36 * k, c, INK, 1.8, 24 * k)
        if stripes:
            for d in (-10, 0, 10):
                trace("#f0cf98", 3 * k + .6, f"{x-14*k} {y+d*k-6*k} Q {x+4*k} {y+d*k-12*k} {x+26*k} {y+d*k-5*k}")
        dot(x - 32 * k, y - 8 * k, 20 * k, c, INK, 1.8, 18 * k)
        for d in (-1, 1):
            coat(c, f"{x-32*k+d*4*k} {y-24*k} L {x-32*k+d*16*k} {y-34*k} L {x-32*k+d*15*k} {y-16*k} Z", INK, 1.4)
        dot(x - 47 * k, y - 4 * k, 8.6 * k, ROSE, INK, 1.4, 7.4 * k)
        dot(x - 50 * k, y - 4 * k, 1.6 * k, DARK)
        dot(x - 44 * k, y - 4 * k, 1.6 * k, DARK)
        dot(x - 37 * k, y - 13 * k, 2.7 * k, DARK)

    pig(90, 134, 1.25, "#7c5243", False)
    pig(150, 172, .5, "#a8703f", True)
    pig(186, 174, .46, "#b27a46", True)
    line(REED, 2, (216, 184), (216, 152))
    flower(216, 148, 6, WHITE)
    pig(214, 180, .4, "#a8703f", True)
    coat(DARK, "30 178 Q 34 166 44 168 Q 54 170 52 180 Z", INK, 1.2)
    return finish(p)


@artist("LEAF_SQUIRREL")
def button_squirrel(n, key):
    p = setting(n, "grass")
    coat("#82623f", "26 184 Q 120 172 222 184 L 210 202 L 36 202 Z")
    coat("#c4602f", "148 176 Q 214 172 208 112 Q 208 66 170 58 Q 194 80 176 104 Q 152 124 146 152 Z")
    coat("#e58a4a", "160 164 Q 200 150 196 108 Q 194 82 184 70 Q 196 94 180 116 Q 160 136 156 160 Z", None)
    coat("#c4602f", "92 180 Q 84 138 112 122 Q 146 122 152 152 Q 154 180 140 182 Z")
    wash("#fbe6c2", "100 176 Q 96 146 114 132 Q 126 148 120 178 Z")
    line(INK, 11, (132, 178), (112, 184))
    line("#c4602f", 7.4, (132, 178), (112, 184))
    dot(106, 104, 25, "#c4602f", INK, 1.8, 23)
    for a in ("88 88 L 84 60 L 102 82 Z", "108 82 L 122 58 L 126 90 Z"):
        coat("#c4602f", a)
    dot(93, 112, 11, "#fbe6c2", None, 1, 9)
    dot(97, 100, 4.6, DARK)
    dot(95.6, 98.4, 1.5, WHITE)
    dot(83, 109, 3.2, WALNUT)
    for y in (111, 115):
        line(PAPER, 1, (92, y), (68, y - 4 + (y - 111) * 2))
    for a in ((104, 138), (118, 142)):
        line(INK, 8, a, (74, 132))
        line("#c4602f", 5, a, (74, 132))
    dot(64, 132, 17, "#4aa3a8", INK)
    dot(64, 132, 12.4, "#76c9c4", INK, 1)
    for x, y in ((60, 128), (68, 128), (60, 136), (68, 136)):
        dot(x, y, 2, DARK)
    for x, y, c in ((40, 188, RED), (170, 190, SUN), (192, 186, "#8c6fc0")):
        dot(x, y, 7, c, INK, 1.2, 4)
    return finish(p)


@artist("LEAF_MOUSE")
def cinder_mice(n, key):
    p = setting(n, "stone")
    coat("#7a4336", "14 184 L 232 184 L 226 202 L 22 202 Z")
    coat("#b4553a", "24 150 L 92 150 L 92 186 L 24 186 Z")
    wash("#f08b46", "30 154 L 86 154 L 86 162 L 30 162 Z")
    for x in (40, 58, 76):
        trace(SUN, 2.4, f"{x} 142 Q {x-7} 130 {x} 120 Q {x+7} 110 {x} 98")

    def mouse(x, y, k, c, back):
        trace("#e59a90", 3, f"{x+18*k} {y+8*k} Q {x+44*k} {y+12*k} {x+40*k} {y-12*k}")
        dot(x, y, 20 * k, c, INK, 1.8, 18 * k)
        dot(x - (0 if back else 15 * k), y - 16 * k, 14 * k, c, INK, 1.8)
        for d in (-1, 1):
            dot(x - (0 if back else 14 * k) + d * 11 * k, y - 29 * k, 8.4 * k, c, INK, 1.6)
            dot(x - (0 if back else 14 * k) + d * 11 * k, y - 29 * k, 5 * k, "#e59a90")
        if back:
            dot(x - 5 * k, y - 17 * k, 2.2 * k, DARK)
            dot(x + 5 * k, y - 17 * k, 2.2 * k, DARK)
            dot(x, y - 12 * k, 2 * k, "#e59a90")
            trace(INK, 1.3, f"{x-5*k} {y-8*k} Q {x} {y-4*k} {x+5*k} {y-8*k}")
        else:
            dot(x - 18 * k, y - 18 * k, 2.4 * k, DARK)
            dot(x - 28 * k, y - 13 * k, 2.4 * k, "#e59a90")

    mouse(58, 136, .92, "#6d6673", True)
    mouse(126, 168, .9, "#7f7683", False)
    mouse(168, 170, .82, "#5d5763", False)
    mouse(206, 172, .76, "#8d8490", False)
    return finish(p)


@artist("LEAF_SANDSEAL")
def sand_seals(n, key):
    p = setting(n, "water")
    coat("#efd6a2", "4 150 Q 120 132 238 152 L 226 206 L 16 206 Z")
    wash("#fbe9c0", "20 158 Q 118 144 220 160 Q 120 152 20 158")

    def seal(x, y, k, c, wave):
        coat(c, f"{x+62*k} {y-10*k} L {x+92*k} {y-40*k} L {x+90*k} {y-22*k} L {x+104*k} {y-26*k} L {x+76*k} {y+2*k} Z")
        coat(c, f"{x-44*k} {y+14*k} Q {x-56*k} {y-34*k} {x-24*k} {y-44*k} Q {x+4*k} {y-40*k} {x+10*k} {y-22*k} Q {x+50*k} {y-26*k} {x+76*k} {y-8*k} Q {x+60*k} {y+16*k} {x} {y+20*k} Q {x-32*k} {y+22*k} {x-44*k} {y+14*k}")
        for a, b in ((14, -12), (30, -8), (44, -4), (22, -2)):
            dot(x + a * k, y + b * k, 3 * k, "#9a8064")
        dot(x - 34 * k, y - 24 * k, 4.4 * k, DARK)
        dot(x - 14 * k, y - 25 * k, 4.4 * k, DARK)
        dot(x - 35 * k, y - 26 * k, 1.5 * k, WHITE)
        dot(x - 15 * k, y - 27 * k, 1.5 * k, WHITE)
        dot(x - 25 * k, y - 16 * k, 12 * k, "#f4e6c8", INK, 1.2, 7.4 * k)
        dot(x - 25 * k, y - 20 * k, 3.8 * k, DARK)
        for d in (-1, 1):
            for q in (-3, 2):
                line(INK, 1, (x - 25 * k + d * 8 * k, y - 15 * k), (x - 25 * k + d * 24 * k, y - 15 * k + q * k))
        if wave:
            coat(c, f"{x+2*k} {y+4*k} Q {x+20*k} {y-34*k} {x+4*k} {y-62*k} Q {x-10*k} {y-50*k} {x-8*k} {y-6*k} Z")
        else:
            coat(c, f"{x-10*k} {y+12*k} L {x+12*k} {y+26*k} L {x+18*k} {y+14*k} Z")

    seal(172, 142, .56, "#bfa583", False)
    seal(92, 172, 1, "#cdb491", True)
    return finish(p)


@artist("LEAF_PIGEON")
def crown_pigeon(n, key):
    p = setting(n, "stone")
    coat("#8f8aa4", "12 182 L 232 180 L 226 202 L 20 204 Z")
    for x in range(30, 226, 32):
        line("#6f6a86", 1.6, (x, 182), (x - 5, 202))

    def pigeon(x, y, k, bow):
        for d in (-6, 8):
            line(INK, 4.4, (x + d * k, y + 26 * k), (x + d * k, y + 46 * k))
            line(ROSE, 2.4, (x + d * k, y + 26 * k), (x + d * k, y + 46 * k))
        coat("#7f88a6", f"{x+34*k} {y-4*k} L {x+72*k} {y+16*k} L {x+34*k} {y+22*k} Z")
        dot(x, y, 38 * k, "#98a1bd", INK, 1.8, 30 * k)
        for i in range(3):
            plume((x - 6 * k, y - 8 * k + i * 9 * k), (x + 46 * k - i * 5 * k, y + 6 * k + i * 8 * k), 12 * k, "#7f88a6", INK, LILAC)
        hx, hy = (x - 44 * k, y + 8 * k) if bow else (x - 28 * k, y - 44 * k)
        line(INK, 25 * k, (x - 22 * k, y - 8 * k), (hx, hy))
        line("#6f9c97", 21 * k, (x - 22 * k, y - 8 * k), (hx, hy))
        dot(hx, hy, 16 * k, "#98a1bd", INK, 1.8)
        dot(hx - 5 * k, hy - 2 * k, 4.4 * k, SUN, INK, 1)
        dot(hx - 5 * k, hy - 2 * k, 2 * k, DARK)
        coat(TAN, f"{hx-13*k} {hy-1*k} L {hx-28*k} {hy+6*k} L {hx-12*k} {hy+8*k} Z", INK, 1.2)
        for i in range(-1, 2):
            line(BRASS, 4 * k, (hx + 2 * k + i * 4 * k, hy - 13 * k), (hx + 2 * k + i * 10 * k, hy - 30 * k + abs(i) * 4 * k))
            dot(hx + 2 * k + i * 10 * k, hy - 31 * k + abs(i) * 4 * k, 3.6 * k, SUN, INK, 1)

    pigeon(194, 160, .56, True)
    pigeon(104, 128, 1.12, False)
    pigeon(30, 170, .42, True)
    coat("#e0b06a", "38 88 L 50 78 L 58 90 L 47 98 Z", INK, 1.2)
    return finish(p, "bird")


def snaffle(x, y, k, shirt, hat, up=False):
    """One raccoon, by the middle. They hold still if there are biscuits."""
    for i in range(6):  # The tail goes on first
        u, v = x - (34 + i * 9) * k, y + (34 - i * 11) * k
        dot(u, v, (15 - abs(i - 3)) * k, INK if i % 2 else "#d9d2da", INK, 1.2)
    for d in (-1, 1):
        coat("#4a4458", f"{x+d*22*k-9*k} {y+38*k} L {x+d*22*k+9*k} {y+38*k} L {x+d*24*k+13*k} {y+66*k} L {x+d*24*k-11*k} {y+66*k} Z")
    coat(shirt, f"{x-24*k} {y-16*k} Q {x-44*k} {y+20*k} {x-32*k} {y+46*k} Q {x} {y+56*k} {x+32*k} {y+46*k} Q {x+44*k} {y+20*k} {x+24*k} {y-16*k} Z")
    for i in range(2):
        trace(PAPER, 5 * k, f"{x-34*k} {y+(8+i*20)*k} Q {x} {y+(18+i*20)*k} {x+34*k} {y+(8+i*20)*k}")
    hy = y - 40 * k
    for d in (-1, 1):
        coat("#4a4458", f"{x+d*16*k} {hy-22*k} Q {x+d*24*k} {hy-50*k} {x+d*38*k} {hy-42*k} Q {x+d*42*k} {hy-26*k} {x+d*32*k} {hy-10*k} Z")
    coat("#9a93a4", f"{x-40*k} {hy+4*k} Q {x-36*k} {hy-34*k} {x} {hy-34*k} Q {x+36*k} {hy-34*k} {x+40*k} {hy+4*k} L {x+50*k} {hy+16*k} Q {x+24*k} {hy+32*k} {x} {hy+32*k} Q {x-24*k} {hy+32*k} {x-50*k} {hy+16*k} Z")
    wash("#e6dfe4", f"{x-46*k} {hy+15*k} Q {x-20*k} {hy+4*k} {x} {hy-8*k} Q {x+20*k} {hy+4*k} {x+46*k} {hy+15*k} Q {x+22*k} {hy+30*k} {x} {hy+30*k} Q {x-22*k} {hy+30*k} {x-46*k} {hy+15*k} Z")
    for d in (-1, 1):
        coat("#4a4458", f"{x+d*4*k} {hy-6*k} Q {x+d*20*k} {hy-20*k} {x+d*38*k} {hy+2*k} Q {x+d*26*k} {hy+14*k} {x+d*6*k} {hy+6*k} Z", None)
        dot(x + d * 17 * k, hy - 3 * k, 6.4 * k, WHITE)
        dot(x + d * 15.6 * k, hy - 2.4 * k, 3.4 * k, DARK)
    dot(x, hy + 11 * k, 6 * k, DARK, None, 1, 4.6 * k)
    trace(INK, 2 * k + .6, f"{x-10*k} {hy+20*k} Q {x} {hy+26*k} {x+10*k} {hy+20*k}")
    if hat == "bobble":
        coat(shirt, f"{x-30*k} {hy-26*k} Q {x-20*k} {hy-60*k} {x} {hy-62*k} Q {x+20*k} {hy-60*k} {x+30*k} {hy-26*k} Z")
        coat(PAPER, f"{x-33*k} {hy-22*k} L {x-31*k} {hy-34*k} Q {x} {hy-42*k} {x+31*k} {hy-34*k} L {x+33*k} {hy-22*k} Q {x} {hy-31*k} {x-33*k} {hy-22*k} Z", INK, 1.4)
        dot(x, hy - 66 * k, 9 * k, PAPER, INK)
    elif hat == "cap":
        coat("#6a5b72", f"{x-34*k} {hy-24*k} Q {x-26*k} {hy-52*k} {x+6*k} {hy-50*k} Q {x+34*k} {hy-48*k} {x+34*k} {hy-26*k} Z")
        coat("#584a62", f"{x+8*k} {hy-28*k} Q {x+42*k} {hy-32*k} {x+56*k} {hy-20*k} Q {x+34*k} {hy-18*k} {x+8*k} {hy-20*k} Z")
    else:
        coat(RED, f"{x-36*k} {hy-16*k} Q {x-28*k} {hy-52*k} {x} {hy-52*k} Q {x+28*k} {hy-52*k} {x+36*k} {hy-16*k} Q {x} {hy-34*k} {x-36*k} {hy-16*k} Z")
        for d in (-1, 1):
            coat(RED, f"{x} {hy-48*k} Q {x+d*10*k} {hy-70*k} {x+d*26*k} {hy-64*k} Q {x+d*24*k} {hy-50*k} {x} {hy-48*k} Z", INK, 1.4)
        for i in range(5):
            dot(x + (i - 2) * 12 * k, hy - (40 - abs(i - 2) * 5) * k, 2.6 * k, PAPER)


def arm(c, w, *pts):
    line(INK, w + 3.4, *pts)
    line(c, w, *pts)
    dot(*pts[-1], w * .72, "#4a4458", INK, 1.4)


def snowbank():
    coat("#eef6fc", "0 184 Q 70 172 128 180 Q 190 188 242 176 L 242 220 L 0 220 Z", None)


@artist("LEAF_SNAFFLER")
def snaffler(n, key):
    p = setting(n, "ice")
    snowbank()
    coat("#e2cfa4", "56 104 Q 34 128 46 166 Q 74 180 98 166 Q 108 130 84 104 Z")
    coat("#b89a6c", "58 106 L 84 106 L 92 88 L 50 90 Z", INK, 1.4)
    snaffle(136, 126, .98, "#c9564c", "bobble")
    arm("#c9564c", 13, (164, 118), (186, 104), (190, 78))
    line(INK, 9, (176, 62), (206, 74))
    line("#c98a52", 5, (176, 62), (206, 74))
    line(INK, 21, (182, 64), (200, 71))
    line("#e0b078", 16, (182, 64), (200, 71))
    arm("#c9564c", 13, (108, 118), (92, 128), (84, 112))
    coat("#7fc0d8", "26 60 L 40 58 L 42 84 L 58 88 L 54 98 L 30 94 Z", INK, 1.4)
    return finish(p, "step")


@artist("LEAF_SLINGER")
def slinger(n, key):
    p = setting(n, "ice")
    snowbank()
    snaffle(112, 128, .98, "#3f8a8c", "cap")
    arm("#3f8a8c", 13, (140, 120), (166, 104), (172, 78))
    trace(WALNUT, 2.4, "172 74 Q 188 52 206 48")
    trace(STEM, 1.4, "132 40 Q 176 8 214 34 Q 232 58 212 76")
    dot(206, 48, 13, "#6b4c36", INK)
    dot(202, 44, 4, "#8f6a4c")
    arm("#3f8a8c", 13, (84, 120), (70, 138), (78, 154))
    coat(IRON, "56 156 L 92 156 L 86 188 L 62 188 Z")
    for x, y in ((64, 153), (75, 150), (85, 154)):
        dot(x, y, 8, "#6b4c36", INK, 1.2)
    for x, y, r in ((206, 118, 7), (190, 142, 5), (218, 150, 4)):
        dot(x, y, r, "#6b4c36")
    return finish(p, "step")


@artist("LEAF_GRUMBLE")
def grumblestone(n, key):
    p = setting(n, "ice")
    snowbank()
    for d in (-1, 1):
        coat("#6b7590", f"{122+d*30-13} 154 L {122+d*30+13} 154 L {122+d*34+15} 188 L {122+d*34-15} 188 Z")
    coat("#7f8aa6", "50 140 L 44 104 L 66 68 L 104 48 L 150 50 L 186 78 L 200 116 L 190 150 L 156 172 L 88 172 Z")
    wash("#a3aec6", "56 104 L 72 74 L 106 56 L 146 58 L 118 84 L 80 100 Z")
    coat("#eef6fc", "66 68 L 104 42 L 152 45 L 186 78 Q 160 70 148 82 Q 130 64 112 78 Q 92 62 66 68 Z", INK, 1.4)
    wash("#8fb07a", "176 122 Q 198 116 196 138 Q 182 154 168 146 Z")
    for d in (-1, 1):
        dot(122 + d * 26, 114, 11, BUTTER, INK)
        dot(122 + d * 24, 116, 5, DARK)
        line(INK, 13, (122 + d * 8, 104), (122 + d * 46, 90))
        line("#5b6480", 9, (122 + d * 8, 104), (122 + d * 46, 90))
    trace(INK, 4, "98 146 Q 122 134 146 146")
    coat("#f0c7c0", "152 40 L 176 48 L 170 72 L 148 62 Z", INK, 1.2)  # Somebody's vest
    return finish(p, "step")


@artist("LEAF_MA")
def ma_snaffle(n, key):
    p = setting(n, "ice")
    snowbank()
    trace(WALNUT, 2.4, "0 42 Q 122 60 242 34")
    for x, c in ((18, "#bfe0de"), (206, "#f6dd9a")):
        coat(c, f"{x} {46 if x < 99 else 41} L {x+26} {49 if x < 99 else 37} L {x+24} 88 L {x+2} 90 Z", INK, 1.4)
    snaffle(118, 122, 1.14, "#5f7fa8", "scarf")
    coat(WHITE, "92 112 Q 118 122 144 112 L 156 168 Q 118 184 80 168 Z")
    coat(TEAL, "104 140 L 132 140 L 130 160 L 106 160 Z", INK, 1.2)
    for x in (111, 124):
        line(TAN, 3.4, (x, 130), (x, 146))
    arm("#9a93a4", 15, (148, 112), (178, 118), (192, 98))
    line(INK, 11, (186, 124), (206, 40))
    line("#d29a62", 7, (186, 124), (206, 40))
    coat("#d29a62", "192 66 L 212 70 L 222 24 L 200 20 Z")
    arm("#9a93a4", 15, (88, 112), (60, 124), (72, 144))
    coat("#a87048", "14 160 L 74 160 L 66 202 L 22 202 Z")
    for x, y in ((24, 156), (38, 150), (52, 153), (65, 157)):
        dot(x, y, 10, WHITE, INK, 1.2)
    return finish(p, "step")


@artist("LEAF_HARROW")
def old_harrow(n, key):
    p = setting(n, "grass")
    for i in range(4):
        trace("#6a4a34", 7, f"{8+i*26} 214 Q {40+i*34} 190 {78+i*38} 178")
    line(INK, 17, (44, 74), (190, 146)); line(TAN, 12, (44, 74), (190, 146))
    for y in (0, 16):
        line(INK, 9, (60, 88), (20, 48 + y)); line("#9a6a42", 5, (60, 88), (20, 48 + y))
    dot(92, 150, 34, "#4a4458", INK); dot(92, 150, 25, "#d8c39a", INK, 1.4); dot(92, 150, 6, "#4a4458")
    for a in range(6):
        line(WALNUT, 3.4, (92, 150), (92 + 25 * cos(a * pi / 3), 150 + 25 * sin(a * pi / 3)))
    line(INK, 13, (140, 160), (214, 118)); line("#9a6a42", 8, (140, 160), (214, 118))
    for i in range(5):
        x, y = 144 + i * 17, 157 - i * 9
        coat(IRON, f"{x-6} {y} L {x+6} {y-4} Q {x+20} {y+20} {x+8} {y+40} Q {x+4} {y+20} {x-6} {y} Z", INK, 1.4)
    for x, y in ((140, 104), (166, 114)):
        dot(x, y, 12, "#4a4458", INK); dot(x + 1, y + 1, 7, "#ffd06a")
    line(INK, 5, (128, 92), (150, 94)); line(INK, 5, (158, 100), (182, 100))
    coat("#e3bd5c", "104 84 Q 146 56 200 94 Q 150 88 104 84 Z"); coat("#e3bd5c", "128 78 Q 134 40 162 46 Q 184 54 180 86 Q 152 74 128 78 Z")
    trace("#d8553f", 6, "129 74 Q 154 70 180 82")
    return finish(p, "step")


@artist("LEAF_SPOUT")
def spout(n, key):
    p = setting(n, "grass")
    coat("#8fcfe4", "50 194 Q 122 170 198 194 Q 122 214 50 194 Z", None)
    coat("#4a4458", "92 184 L 152 184 L 146 196 L 98 196 Z")
    coat("#3f7f78", "106 90 L 138 90 L 142 186 L 102 186 Z"); coat("#6fb0a4", "98 150 L 146 150 L 147 160 L 97 160 Z", INK, 1.4)
    coat("#3f7f78", "94 50 L 150 50 L 144 94 L 100 94 Z"); coat("#d9a84c", "88 42 L 156 42 L 156 53 L 88 53 Z", INK, 1.4)
    coat("#6fb0a4", "96 42 Q 122 4 148 42 Z"); dot(122, 20, 6, "#d9a84c", INK, 1.4)
    coat("#3f7f78", "146 72 Q 188 66 190 98 L 172 100 Q 170 86 146 90 Z"); coat("#d9a84c", "167 97 L 195 96 L 194 106 L 168 106 Z", INK, 1.4)
    line(INK, 11, (96, 52), (46, 30)); line("#5b6480", 7, (96, 52), (46, 30)); line(INK, 10, (46, 30), (30, 84)); line("#5b6480", 6, (46, 30), (30, 84)); dot(29, 88, 8, "#d9a84c", INK)
    for x in (112, 136):
        dot(x, 70, 9, WHITE, INK); dot(x + 2, 71, 4.4, DARK)
    trace(INK, 2.6, "116 86 Q 124 82 132 86")
    for i, y in enumerate((118, 140, 170)):
        trace("#5fb4d6", 7, f"{74-i*4} {y} Q 122 {y+22} {170+i*4} {y}"); trace("#c4ecf6", 2.6, f"{80-i*4} {y+1} Q 122 {y+18} {164+i*4} {y+1}")
    for y, r in ((118, 5), (136, 6), (158, 7)):
        dot(181, y, r, "#8fcfe4", INK, 1.2)
    return finish(p, "step")


@artist("LEAF_DRAUGHT")
def draught(n, key):
    p = setting(n, "ice")
    snowbank()
    coat("#9a6a42", "24 58 L 84 58 L 84 190 L 24 190 Z"); coat("#26304a", "32 66 L 76 66 L 76 188 L 32 188 Z", None); coat("#3f7f8a", "32 66 L 56 78 L 56 198 L 32 188 Z")
    dot(50, 136, 3.6, "#ffd06a", INK, 1)
    hues = ("#d8483f", "#e9b23c", "#3f8f8a", "#f0e4d0", "#7a62a6", "#e07a96", "#4f86c0")
    for i, c in enumerate(hues):
        y, w = 48 + i * 21, 28 + 26 * sin(pi * (.2 + .72 * (1 - i / 6)))
        d = f"{152-w} {y+6} Q 152 {y+26} {152+w} {y} Q {152+w+12} {y-9} {152+w+26} {y+5}"
        trace(INK, 15, d); trace(c, 11, d)
        if i % 2 == 0:
            trace(WHITE, 2, f"{152-w+8} {y+11} Q 152 {y+27} {152+w-8} {y+4}")
    for x in (140, 166):
        dot(x, 40, 6, "#f2fbff", INK, 1.2)
    for y in (30, 96, 160):
        trace("#a9bad6", 2.4, f"196 {y} Q 214 {y-10} 224 {y} Q 228 {y+8} 220 {y+9}")
    return finish(p, "step")


@artist("LEAF_HARP")
def tangle_harp(n, key):
    p = setting(n, "grass")
    for i in range(7):
        x = 90 + i * 14
        trace("#ffeeb8" if i % 3 else "#9be0e8", 2.6, f"{x} {44 + i * 4 + 8 * sin(i)} L {x+2} {178 - i * 13}")
    trace(INK, 17, "72 190 Q 62 110 74 38"); trace("#e0ab4a", 12, "72 190 Q 62 110 74 38")
    trace(INK, 17, "74 40 Q 104 22 126 50 Q 152 80 188 66"); trace("#e0ab4a", 12, "74 40 Q 104 22 126 50 Q 152 80 188 66")
    coat("#a9763a", "68 192 Q 130 168 182 70 L 200 78 Q 164 184 84 204 Z")
    dot(70, 34, 11, "#e0ab4a", INK); dot(70, 34, 4, "#a9763a")
    for d in ("70 196 Q 34 190 14 206", "82 200 Q 122 194 146 210", "66 168 Q 84 146 60 124 Q 48 104 82 90", "64 190 Q 44 172 24 178"):
        trace(INK, 9, d); trace("#6f4a34", 5.4, d)
    for x, y in ((62, 124), (82, 90), (30, 178)):
        flower(x, y, 7, "#e86a7c")
    for x, y in ((122, 158), (142, 142)):
        dot(x, y, 4.6, DARK)
    trace(INK, 2.6, "128 166 Q 142 166 148 154")
    for x, y in ((212, 40), (222, 110), (204, 148)):
        dot(x, y, 6, "#ffd06a", INK, 1.2); line(INK, 2.6, (x + 5, y), (x + 5, y - 24)); line(INK, 3, (x + 5, y - 24), (x + 14, y - 18))
    return finish(p, "step")


@artist("LEAF_SPLOT")
def a_splot(n, key):
    p = setting(n, "grass")
    coat("#6fc0d6", "30 190 Q 60 172 124 174 Q 196 172 222 192 Q 190 210 124 210 Q 58 210 30 190 Z")
    coat("#58b8dc", "72 186 Q 66 130 104 96 Q 122 78 126 40 Q 142 80 160 100 Q 188 134 180 186 Q 126 204 72 186 Z")
    trace(WHITE, 4, "90 160 Q 88 130 108 112")
    for x in (108, 146):
        dot(x, 138, 11, WHITE, INK, 2); dot(x + 1, 140, 5, DARK)
    line(INK, 4, (94, 120), (117, 128)); line(INK, 4, (160, 120), (137, 128))
    trace(INK, 3.4, "114 166 Q 127 156 140 166")
    for x, y in ((48, 120), (204, 104), (212, 150), (40, 158)):
        coat("#9be0ec", f"{x} {y-12} Q {x+9} {y+4} {x} {y+8} Q {x-9} {y+4} {x} {y-12} Z")
    return finish(p, "step")


@artist("LEAF_PLUG")
def the_plug(n, key):
    p = setting(n, "grass")
    coat("#9fb4c4", "28 196 Q 126 172 224 196 Q 126 222 28 196 Z")
    for i in range(15):
        a = pi * (.98 + 1.04 * i / 14)
        x, y = 126 + 74 * cos(a), 122 + 68 * sin(a)
        trace(INK, 9, f"{x} {y} L {126 + 95 * cos(a)} {122 + 88 * sin(a)}"); trace("#c88f35", 5, f"{x} {y} L {126 + 93 * cos(a)} {122 + 86 * sin(a)}")
    coat("#f08a7c", "54 122 Q 18 96 16 128 Q 22 152 56 138 Z"); coat("#f08a7c", "198 122 Q 234 96 236 128 Q 230 152 196 138 Z")
    coat("#f6b84e", "52 126 Q 52 52 126 50 Q 200 52 200 126 Q 198 194 126 196 Q 54 194 52 126 Z")
    coat("#fff0cf", "60 146 Q 126 168 192 146 Q 184 192 126 194 Q 68 192 60 146 Z", None)
    for x in (98, 154):
        dot(x, 106, 17, WHITE, INK, 2); dot(x, 109, 8, DARK); dot(x - 3, 105, 2.6, WHITE)
    line(INK, 6, (76, 80), (108, 90)); line(INK, 6, (176, 80), (144, 90))
    dot(126, 142, 14, "#f08a7c", INK, 2); dot(126, 142, 8, DARK)
    for x, y, r in ((176, 34, 8), (192, 20, 5), (164, 20, 4)):
        dot(x, y, r, "#e9fbff", INK, 1.4)
    return finish(p, "step")


@artist("LEAF_DART")
def a_dart(n, key):
    p = setting(n, "grass")
    trace("#b9c6d8", 3, "18 178 Q 70 196 96 150 Q 112 118 84 112 Q 62 114 78 138 Q 92 152 118 134")
    coat("#d9d3c0", "222 44 L 112 126 L 132 170 Z")
    coat("#fffdf4", "222 44 L 52 88 L 112 126 Z")
    coat("#eee8d6", "222 44 L 132 170 L 156 152 L 170 184 Z")
    trace(INK, 2.4, "222 44 L 112 126")
    for a, b in (((96, 92), (140, 80)), ((104, 102), (150, 86)), ((114, 112), (146, 98))):
        line("#5a7fb8", 2.4, a, b)
    dot(176, 142, 12, "#fffdf4", INK, 2); trace("#d5463c", 3, "169 142 L 175 149 L 185 134")
    line(INK, 4, (150, 66), (164, 70)); line(INK, 4, (184, 60), (174, 68)); dot(162, 76, 4, DARK); dot(178, 71, 4, DARK)
    return finish(p, "step")


@artist("LEAF_HEADWIND")
def the_headwind(n, key):
    p = setting(n, "grass")
    for k in range(6):
        y, w = 200 - 17 * k, 18 + 11 * k
        x = 126 + (6 if k % 2 else -6)
        coat("#9db7dc" if k % 2 else "#c3d6ee", f"{x-w} {y} Q {x} {y+13} {x+w} {y} Q {x+w+4} {y-14} {x} {y-13} Q {x-w-4} {y-14} {x-w} {y} Z")
    coat("#c3d6ee", "46 92 Q 42 40 96 38 Q 128 8 160 38 Q 214 42 206 94 Q 196 128 126 128 Q 56 128 46 92 Z")
    for x in (98, 154):
        dot(x, 78, 20, "#ffcb45", INK, 2); dot(x, 78, 15, WHITE); dot(x, 80, 7, DARK); dot(x - 3, 77, 2.4, WHITE)
    line("#ffcb45", 4, (118, 78), (134, 78))
    line(INK, 7, (74, 48), (110, 58)); line(INK, 7, (178, 48), (142, 58))
    dot(126, 110, 12, "#7f92bd", INK, 2); dot(126, 110, 7, DARK)
    coat("#e2574c", "120 136 L 132 136 L 140 172 L 126 184 L 114 172 Z")
    for d in ("16 100 Q 30 88 40 100", "14 124 Q 32 110 46 124", "214 112 Q 226 100 240 110"):
        trace("#7f92bd", 3.4, d)
    return finish(p, "step")


@artist("LEAF_WICK")
def a_candlewick(n, key):
    p = setting(n, "grass")
    for x, d in ((30, 14), (52, 9)):
        trace("#9a8bb8", 2.6, f"{x} 196 Q {x+14} {150-d} {x+34} 186")
    coat("#d9a441", "84 176 Q 134 196 186 174 L 176 192 Q 134 208 96 193 Z")
    coat("#fff1d6", "106 90 Q 134 80 164 90 L 166 180 Q 134 190 104 181 Z")
    coat("#efdcb4", "106 90 Q 112 84 120 86 L 120 118 Q 114 128 109 116 Z")
    line(INK, 3.4, (134, 86), (137, 72))
    coat("#ffb13d", "137 28 Q 160 54 150 72 Q 137 84 124 71 Q 116 54 137 28 Z")
    coat("#ffe9a0", "138 46 Q 149 60 144 70 Q 137 76 130 69 Q 127 58 138 46 Z")
    for x in (122, 150):
        dot(x, 122, 5.5, DARK); dot(x - 2, 120, 1.8, WHITE)
    line(INK, 3.4, (112, 108), (127, 113)); line(INK, 3.4, (160, 108), (145, 113)); trace(INK, 3, "128 142 Q 136 137 145 142")
    line("#a87830", 7, (118, 198), (112, 214)); line("#a87830", 7, (154, 197), (164, 211))
    return finish(p, "step")


@artist("LEAF_CHANDELIER")
def the_chandelier(n, key):
    p = setting(n, "grass")
    for a, b in (((112, 176), (84, 206)), ((144, 176), (172, 206)), ((128, 180), (128, 212))):
        line(INK, 11, a, b); line("#d9a441", 6.5, a, b)
    for s in (-1, 1):
        for (x, y) in ((58, 78), (94, 58)):
            u, v = 128 + s * x, y + 34
            trace(INK, 9, f"{128+s*34} 128 Q {128+s*x*.8} 146 {u} {v}"); trace("#d9a441", 5, f"{128+s*34} 128 Q {128+s*x*.8} 146 {u} {v}")
            coat("#fff1d6", f"{u-6} {v-24} L {u+6} {v-24} L {u+6} {v} L {u-6} {v} Z"); coat("#ffb13d", f"{u} {v-48} Q {u+9} {v-34} {u} {v-25} Q {u-9} {v-34} {u} {v-48} Z")
            coat("#d4f1ff", f"{u} {v+6} L {u+6} {v+18} L {u} {v+36} L {u-6} {v+18} Z")
    line(INK, 11, (128, 92), (128, 40)); line("#d9a441", 6.5, (128, 92), (128, 42)); coat("#ffb13d", "128 10 Q 142 28 128 40 Q 114 28 128 10 Z")
    coat("#d9a441", "88 112 Q 90 84 128 84 Q 166 84 168 112 Q 170 150 146 172 L 110 172 Q 86 150 88 112 Z")
    for x in (112, 144):
        dot(x, 116, 11, WHITE, INK, 2); dot(x, 118, 5, DARK); dot(x - 2, 116, 1.8, WHITE)
    line(INK, 4.4, (98, 98), (120, 105)); line(INK, 4.4, (158, 98), (136, 105)); trace(INK, 3.2, "118 143 Q 128 136 138 143")
    coat("#a83a58", "128 163 L 106 152 L 106 175 Z"); coat("#a83a58", "128 163 L 150 152 L 150 175 Z"); dot(128, 163, 5, "#ffd267", INK, 1.6)
    return finish(p, "step")


@artist("LEAF_FLUFF")
def a_bit_of_fluff(n, key):
    p = setting(n, "grass")
    for k in range(18):
        a = k * 2 * pi / 18
        x, y = 132 + 50 * cos(a), 146 + 44 * sin(a)
        trace("#857d92", 5, f"{x:.0f} {y:.0f} Q {132+70*cos(a+.1):.0f} {146+62*sin(a+.1):.0f} {132+68*cos(a+.34):.0f} {146+60*sin(a+.34):.0f}")
    for s in (-1, 1):
        coat("#a59db0", f"{132+s*14} 104 Q {132+s*20} 70 {132+s*36} 62 Q {132+s*42} 84 {132+s*32} 112 Z")
    coat("#a59db0", "132 96 Q 186 96 188 146 Q 188 194 132 194 Q 76 194 76 146 Q 78 96 132 96 Z")
    coat("#bdb6c6", "132 104 Q 170 104 174 132 Q 132 120 90 132 Q 94 104 132 104 Z")
    for x in (112, 152):
        dot(x, 140, 12, WHITE, INK, 2); dot(x + 1, 142, 5.5, DARK); dot(x - 1, 140, 1.8, WHITE)
    line(INK, 3.6, (96, 120), (120, 128)); line(INK, 3.6, (168, 120), (144, 128)); trace(INK, 3, "122 166 Q 132 160 142 166")
    for x in (108, 156):
        coat("#857d92", f"{x-14} 192 Q {x} 182 {x+14} 192 Q {x} 206 {x-14} 192 Z")
    return finish(p, "step")


@artist("LEAF_BUNNY")
def the_dust_bunny(n, key):
    p = setting(n, "grass")
    coat("#a84a5a", "22 194 Q 126 170 232 194 Q 126 222 22 194 Z"); trace("#fbf3e2", 3, "44 196 Q 126 180 210 196")
    coat("#a59db0", "104 84 Q 84 38 98 12 Q 118 26 122 78 Z"); coat("#d8a6b0", "106 74 Q 94 42 101 26 Q 112 40 115 72 Z")
    coat("#a59db0", "142 80 Q 152 44 178 42 Q 206 54 204 84 Q 190 82 180 68 Q 164 72 158 86 Z"); coat("#d8a6b0", "160 64 Q 172 52 184 56 Q 196 64 196 74 Q 184 66 176 62 Z")
    coat("#a59db0", "130 118 Q 188 122 188 170 Q 180 202 130 202 Q 78 202 72 170 Q 74 122 130 118 Z")
    coat("#bdb6c6", "130 72 Q 178 72 180 108 Q 176 138 130 140 Q 84 138 80 108 Q 82 72 130 72 Z")
    for k, (x, y) in enumerate(((78, 140), (184, 146), (92, 178), (170, 184), (112, 128), (152, 126))):
        dot(x, y, 9 - k % 3, "#857d92", INK, 1.2)
    for x in (111, 149):
        dot(x, 102, 11, WHITE, INK, 2); dot(x, 104, 5, DARK); dot(x - 2, 102, 1.8, WHITE)
    line(INK, 4, (94, 84), (119, 91)); line(INK, 4, (166, 84), (141, 91))
    coat("#8a5a68", "124 114 L 136 114 L 130 121 Z"); trace(INK, 2.8, "118 131 Q 130 124 142 131")
    for s in (-1, 1):
        for d in (0, 7):
            line(INK, 1.4, (130 + s * 16, 118 + d), (130 + s * 54, 114 + 2 * d))
    coat("#a59db0", "84 194 Q 100 178 118 196 Q 102 212 84 194 Z"); coat("#a59db0", "142 196 Q 160 178 178 194 Q 160 212 142 196 Z")
    coat(WHITE, "182 188 L 206 182 L 210 196 L 186 202 Z"); line("#c8375a", 2.2, (189, 194), (203, 190))
    return finish(p, "step")


@artist("LEAF_PSST")
def a_psst(n, key):
    p = setting(n, "grass")
    coat("#5a4f86", "128 66 Q 170 66 172 116 Q 174 160 188 190 Q 164 182 152 196 Q 138 182 126 196 Q 112 182 98 194 Q 90 180 70 190 Q 84 158 84 116 Q 86 66 128 66 Z")
    coat("#7468a4", "128 76 Q 160 78 162 112 Q 130 100 94 114 Q 96 78 128 76 Z")
    for x in (110, 146):
        dot(x, 116, 12, WHITE, INK, 2); dot(x + 3, 117, 5.5, DARK); dot(x + 1, 115, 1.8, WHITE)
    dot(128, 146, 6, INK)
    coat("#8d82ba", "166 140 Q 188 134 176 150 Q 156 154 144 148 Q 152 140 166 140 Z")
    for k, (x, y) in enumerate(((192, 96), (208, 80), (226, 66))):
        dot(x, y, 4 + 2 * k, WHITE, INK, 1.6)
    return finish(p, "step")


@artist("LEAF_SHUSH")
def the_shush(n, key):
    p = setting(n, "grass")
    coat("#7a68c4", "126 26 Q 198 28 200 112 Q 202 164 224 196 Q 196 184 180 204 Q 160 184 142 206 Q 122 186 104 206 Q 86 184 66 202 Q 54 186 30 194 Q 52 160 52 112 Q 54 28 126 26 Z")
    coat("#a090e4", "126 38 Q 180 40 186 98 Q 126 70 66 98 Q 72 40 126 38 Z")
    for k, (x, y) in enumerate(((78, 134), (176, 138), (92, 168), (160, 170), (126, 180), (70, 160), (188, 164))):
        dot(x, y, 2.4 + k % 2, "#ffe9a0", INK, .8)
    for x in (98, 154):
        dot(x, 100, 19, WHITE, INK, 2.4); dot(x, 103, 9, DARK); dot(x - 3, 99, 3, WHITE)
    line(INK, 4, (74, 72), (112, 76)); line(INK, 4, (178, 72), (140, 76))
    coat("#d8a0b0", "112 136 Q 126 128 140 136 Q 140 150 126 150 Q 112 150 112 136 Z")
    coat("#a090e4", "196 200 Q 198 168 158 166 Q 140 168 134 178 Q 146 192 164 190 Q 176 192 178 204 Z")
    coat("#c0b2f6", "128 126 Q 134 122 139 128 L 150 170 Q 144 178 137 174 Z"); trace(INK, 2, "131 138 Q 136 139 140 136")
    return finish(p, "step")


def main():
    book = load()
    if {p["key"] for p in book} != subjects.keys():
        raise ValueError("every page needs one matching pen study")
    payload = bytearray()
    starts = []
    for p in book:
        key = p["key"]
        starts.append(len(payload))
        payload += encode(subjects[key](p["id"], key))
    for p in everybody():  # These sat for theirs. See tools/faces.py
        starts.append(len(payload))
        payload += encode(Image.open(f"content/faces/{p['key'].lower()}.png"))
    starts.append(len(payload))
    data = b"".join(pack("<I", offset + 4 * len(starts)) for offset in starts)
    Path(sys.argv[1]).write_bytes(data + payload)
    print(len(starts) - 1, "field plates,", len(data + payload), "bytes, one", W * H * 3, "byte image")


if __name__ == "__main__":
    main()
