"""Render all facial expressions at 3x from the original bind-space curves.

The first 512 rows keep the original eye and mouth coordinates.
Six extra rows hold intermediate lid positions for each face.
Filter the original supersampled panels with premultiplied coverage to keep
fine lashes, freckles and speech strokes free of dark seams at distance.
"""

from pathlib import Path
import sys
from tempfile import TemporaryDirectory

from block_texture import compress

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import portraits


def build():
    scale = 3
    paper = Image.new("RGBa", (512 * scale, 832 * scale))

    def place(panel, x, y, width, height):
        size = (width * scale, height * scale)
        if panel.width < size[0] or panel.height < size[1]:
            raise ValueError("The source drawing must exceed the final resolution")
        cell = panel.convert("RGBa").resize(size, Image.Resampling.LANCZOS)
        paper.paste(cell, (x * scale, y * scale))

    for i in range(8):
        for j in range(8):
            if j in (3, 4):
                panel = portraits.eye(i, 0, supersampled=True, closure=.5 if j == 3 else 1)
            else:
                panel = portraits.eye(i, j, supersampled=True)
            place(panel, 64 * i, 52 * j, 64, 52)
        for j, step in enumerate((1, 2, 3, 5, 6, 7)):
            panel = portraits.eye(i, 0, supersampled=True, closure=step/8)
            place(panel, 64 * i, 512 + 52 * j, 64, 52)
    for i in range(12):
        place(portraits.mouth(i, supersampled=True), 128 * (i % 4), 420 + 30 * (i // 4), 128, 30)
    return paper


if __name__ == "__main__":
    output = Path(sys.argv[1])
    paper = build()
    # Preserve the premultiplied bytes without converting back to straight
    # alpha. Color and coverage must filter together through the mip chain.
    pixels = Image.frombytes("RGBA", paper.size, paper.tobytes())
    with TemporaryDirectory(dir=output.parent) as d:
        temp = Path(d)
        file = temp / "expressions.bin"
        with file.open("wb") as stream:
            stream.writelines(compress(temp, pixels, 0, block=4, levels=4))
        file.replace(output)
