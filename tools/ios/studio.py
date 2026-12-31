"""Full-density fitting room, using the game's original landscape curves."""

from pathlib import Path
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw
from block_texture import compress

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import atelier


def window():
    # Keep the original random stream, including the wall decoration.
    # The Apple shader paints the brocade out to the edge of the display.
    atelier.wall()
    atelier.vista = Image.new("RGB", atelier.size)
    atelier.d = ImageDraw.Draw(atelier.vista)
    atelier.landscape()
    atelier.stage = Image.new("RGBA", atelier.size)
    atelier.mount()
    scale = atelier.S
    assert scale == 3
    panel = Image.new("RGBA", (288*scale, 480*scale))
    panel.paste(atelier.stage.crop((0, 0, 272*scale, 480*scale)), (8*scale, 0))
    return panel


def main(output):
    with TemporaryDirectory(dir=output.parent) as folder:
        folder = Path(folder)
        path = folder / "studio.bin"
        with path.open("wb") as stream:
            stream.writelines(compress(folder, window(), 0, block=4, levels=4))
        path.replace(output)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
