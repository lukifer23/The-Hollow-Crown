"""Original 640×480 launcher art. Draw only the 293×61 left-hand card."""
import os
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


def card(hot):
    w, h = 293, 61
    face = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(face)
    navy = "#0b1730"
    gold = "#ffca50"
    cream = "#fff3cd"
    sky = "#65e7ca"
    # Dusk behind the type, firelight behind the peaks.
    for y in range(h):
        for x in range(w):
            a = max(0, 1 - ((x - 51) ** 2 + (1.45 * (y - 36)) ** 2) ** .5 / 62)
            face.putpixel((x, y), (int(21 + 36 * hot + a * 110),
                                   int(38 + 7 * hot + a * 61),
                                   int(64 + 20 * hot + a * 36)))
    d.polygon([(3, 29), (21, 42), (37, 35), (56, 49), (69, 39),
               (86, 43), (104, 25), (131, 57), (3, 57)], "#24465b")
    d.polygon([(3, 35), (15, 42), (24, 39), (48, 53), (75, 43), (83, 46),
               (90, 39), (105, 48), (115, 44), (135, 60), (3, 60)], "#122138")
    for x, y in [(13, 19), (79, 15), (90, 30), (107, 11), (125, 36),
                 (236, 11), (246, 48), (246, 34), (268, 14), (279, 47)]:
        d.rectangle((x, y, x + 1, y + 1), cream)

    def gem(x, y, a, b, color):
        d.polygon([(x, y - b), (x + a, y), (x, y + b), (x - a, y)], color)

    for x, y in [(17, 30), (85, 22), (100, 39), (248, 18)]:
        gem(x, y, 3, 4, cream)
    # The empty ring in the crown, and the three points catching the dawn.
    d.ellipse((29, 12, 72, 54), outline="#ffb968", width=2)
    d.ellipse((34, 17, 67, 50), fill="#b65f34")
    d.ellipse((35, 18, 66, 49), fill="#ffda79")
    d.polygon([(24, 19), (41, 30), (50, 9), (60, 30), (77, 19),
               (68, 49), (33, 49)], navy)
    d.polygon([(27, 23), (42, 33), (50, 14), (59, 33), (74, 23),
               (66, 43), (35, 43)], gold)
    d.polygon([(28, 24), (41, 37), (35, 42)], "#d27337")
    d.polygon([(73, 24), (60, 37), (66, 42)], "#d27337")
    d.polygon([(50, 14), (50, 24), (42, 33)], cream)
    for x, y in [(26, 21), (75, 21), (50, 11)]:
        gem(x, y, 3, 4, cream)
    d.rectangle((34, 42, 67, 45), "#ac512c")
    d.rectangle((34, 45, 67, 47), gold)
    gem(50, 36, 9, 11, navy)
    gem(50, 36, 5, 7, sky)
    gem(49, 34, 2, 3, cream)
    for x in (38, 63):
        gem(x, 39, 2, 2, "#923a29")

    def lettering(text, center, size, spacing, color, family):
        path = Path(os.getenv("FONT_DIR", "/usr/share/fonts/liberation"))
        font = ImageFont.truetype(str(path / f"Liberation{family}-Bold.ttf"), size)
        x = (348 - sum(font.getlength(c) + spacing for c in text) + spacing) / 2
        for c in text:
            d.text((round(x), center), c, font=font, anchor="lm", fill=color,
                   stroke_width=1, stroke_fill=navy)
            x += font.getlength(c) + spacing

    lettering("THE HOLLOW", 17, 16, 2, cream if hot else sky, "Sans")
    lettering("CROWN", 40, 28, 4, gold if hot else cream, "Serif")
    if hot:
        d.polygon([(256, 20), (271, 30), (256, 40)], gold)
    d.rounded_rectangle((0, 0, w - 1, h - 1), radius=13,
                        outline=gold if hot else "#447888", width=4)
    mask = Image.new("L", (w, h))
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), radius=13, fill=255)
    return Image.composite(face, Image.new("RGB", (w, h), navy), mask)


if __name__ == "__main__":
    for hot in (0, 1):
        card(hot).save(f"build/tile-{hot}.png")
