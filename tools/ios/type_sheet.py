"""Rasterize the game's glyphs, logo and vector icon drawings at four times density."""
from pathlib import Path
import os
import sys

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from icons import draw_icons

SCALE = 4
fonts = Path(os.environ["FONT_DIR"])
sheet = Image.new("L", (512*SCALE, 512*SCALE))
pen = ImageDraw.Draw(sheet)


def face(family, size):
    return ImageFont.truetype(str(fonts / f"Liberation{family}-Bold.ttf"), size*SCALE)


# Keep the engine's advance widths and atlas coordinates in logical units.
# The console generator still produces width.h and drives every fit proof.
for size, cell, columns, top, family in [(19, 24, 21, 0, "Sans"), (27, 32, 16, 120, "Serif")]:
    font = face(family, size)
    for glyph in range(96):
        y, x = divmod(glyph, columns)
        pen.text(((cell*x+1)*SCALE, (top+cell*y)*SCALE), chr(glyph+32), font=font, fill=255)

for line, top, size, spacing in [("T H E", 312, 21, 3), ("HOLLOW CROWN", 336, 52, 1)]:
    font = face("Serif", size)
    x = (sheet.width - sum(font.getlength(c)+spacing*SCALE for c in line))/2
    for c in line:
        pen.text((round(x), top*SCALE), c, font=font, fill=255)
        x += font.getlength(c)+spacing*SCALE

draw_icons(sheet, SCALE)
pen.rectangle((0, 508*SCALE, 4*SCALE-1, 512*SCALE-1), fill=255)
destination = Path(sys.argv[1])
temporary = destination.with_suffix(".tmp")
temporary.write_bytes(sheet.tobytes())
temporary.replace(destination)
