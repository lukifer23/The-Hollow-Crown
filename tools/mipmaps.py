"""Pack complete power-of-two RGB565 mip chains, little endian, largest first."""
from array import array
import sys
from PIL import Image


def bake(path, image):
    size = image.width
    if size != image.height or size < 2 or size & (size - 1) or image.mode != "RGB":
        raise ValueError("expected square power-of-two RGB map")
    with path.open("wb") as out:
        while size:
            rgb = iter(image.tobytes())
            raw = array("H", ((r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
                              for r, g, b in zip(rgb, rgb, rgb)))
            if sys.byteorder != "little":
                raw.byteswap()
            if len(raw) * raw.itemsize != size * size * 2:
                raise ValueError("invalid RGB565 size")
            out.write(raw.tobytes())
            size //= 2
            if size:
                image = image.resize((size, size), Image.Resampling.BOX)
