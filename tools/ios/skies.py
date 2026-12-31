#!/usr/bin/env python3
"""Check the ten island backdrops in a cover-size hereicome capture."""
from argparse import ArgumentParser
from pathlib import Path
from statistics import median
from PIL import Image
from audit import frames


def check(directory):
    root = directory/"hereicome"
    painted = [f for f in frames(root/"frames.tsv") if "islandSky" in f]
    areas = {f["area"] for f in painted if f["page"] in {"PLAY", "POT_FLIGHT"}}
    palettes = {f["islandSky"] for f in painted}
    caps = {f["skyQuality"] for f in painted}
    if len(areas) != 10 or len(palettes) != 8 or len(caps) != 1:
        raise ValueError(f"missing island views {areas}, palettes {palettes}, caps {caps}")
    cap = caps.pop()
    if any(f["skyTextures"] != (2 if cap >= 2 else 0) for f in painted):
        raise ValueError("unexpected panorama texture residency")

    def window(name, box=(.28, .205, .705, .337)):
        with Image.open(root/f"{name}.png") as image:
            w, h = image.size
            if (w, h) != (2034, 1398):
                raise ValueError("capture the Duo cover at 2034 by 1398")
            l, t, r, b = box
            return image.crop((int(l*w), int(t*h), int(r*w), int(b*h))).convert("RGB")

    # Clear sky on the left of the moving teapot. Sample a whole column
    # of averaged rows to discriminate a gradient from flat strips even
    # when a filter or dithering introduces subpixel variation.
    sky = window("ringsOfSteam", (.01, .03, .115, .76))
    levels = sky.convert("L").resize((1, sky.height), Image.Resampling.BOX).get_flattened_data()
    step = max(abs(a-b) for a, b in zip(levels, levels[1:]))
    if step > 1 or len(set(levels)) < 36 or levels[-1] <= levels[0]:
        raise ValueError(f"stepped or inverted flight sky, largest step {step}, levels {len(set(levels))}")
    # The same patch is empty before the reveal and populated at its end.
    before, after = (sum(window(key).convert("L").histogram()[161:])
                     for key in ("starlessIsle", "everythingThereIs"))
    if before or after < 500:
        raise ValueError(f"star reveal changed, {before} to {after} bright pixels")
    grey, colour = (window(key).resize((1, 1), Image.Resampling.BOX).getpixel((0, 0))
                    for key in ("um", "allOfIt"))
    if max(grey)-min(grey) > 6 or colour[0]-colour[2] < 15:
        raise ValueError(f"Um colour progression changed {grey} to {colour}")
    times = [s[2] for f in painted for s in f["samples"]]
    timing = f", {len(times)} samples, median GPU {median(times):.3f} ms" if times else ""
    print(f"PASS quality {cap}, {len(areas)} areas, {len(painted)} skies, "
          f"{len(set(levels))} luminance levels, {step} largest step, "
          f"{before} to {after} bright pixels{timing}")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("directories", type=Path, nargs="+")
    for directory in parser.parse_args().directories:
        check(directory)
