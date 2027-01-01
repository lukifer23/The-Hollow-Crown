#!/usr/bin/env python3
"""Compare matched, lossless High Metal captures of the two Millstone fights."""
import argparse
import hashlib
import subprocess
from pathlib import Path

from PIL import Image, ImageChops

from motion import read
from weapons import point, projected

WIDTH, HEIGHT = 960, 660
AREA = WIDTH * HEIGHT
# First tick, length, enemy, loss of field focus, screen area budget.
SHOTS = {"parry": (872, 276, 2, 1087, .035),
         "arrow": (1871, 251, 3, 2080, .016)}
TRACE = {"focus", "eligible", "sight", "sight_x", "sight_y", "sight_z",
         "tree_calls", "tree_faces", "tree_overflow", "boughs"}
VARIABLE = {"gpu_ms", "changed_pixels", "mean_rgb_delta", "moving", "raw"}


def movie(path):
    return subprocess.Popen(["ffmpeg", "-loglevel", "error", "-xerror", "-nostdin",
                             "-threads", "1", "-i", str(path / "metal.mp4"),
                             "-pix_fmt", "bgra", "-f", "rawvideo", "-"],
                            stdout=subprocess.PIPE)


def picture(stream, row):
    data = stream.stdout.read(AREA * 4)
    if len(data) != AREA * 4 or hashlib.sha256(data).hexdigest() != row["raw"]:
        raise ValueError(f"Lossless BGRA mismatch at {row['tick']}. Record with REVIEW_LOSSLESS=1.")
    return Image.frombytes("RGB", (WIDTH, HEIGHT), data, "raw", "BGRX")


def coverage(before, after, row):
    """Ignore small shifts from reordering triangles, including dither and rounding."""
    r, g, b = ImageChops.difference(before, after).split()
    delta = ImageChops.lighter(r, ImageChops.lighter(g, b))
    mask = delta.point(lambda v: 255 if v > 8 else 0)
    x, y = projected(row, point(row, "sight_"))
    u, v = round(WIDTH/2 + x*HEIGHT), round(HEIGHT/2 - y*HEIGHT)
    core = mask.crop((u-11, v-11, u+11, v+11))
    return mask.histogram()[255], core.histogram()[255]


def compare(marker, old, new):
    start, count, foe, lost, limit = SHOTS[marker]
    size, before = read(old, 1, False)
    other, after = read(new, 1, False)
    if (size != other or not size.endswith(f" {WIDTH}x{HEIGHT}") or
            len(before) != count or len(after) != count or int(before[0]["tick"]) != start):
        raise ValueError("Use the full 60 Hz High captures at 960 x 660.")
    common = set(before[0]) - VARIABLE - TRACE
    if not TRACE.issubset(after[0]) or not common.issubset(after[0]):
        raise ValueError("Incomplete pose or canopy recordings.")
    changed, core = [], []
    last = None
    with movie(old) as a, movie(new) as b:
        for i, (x, y) in enumerate(zip(before, after)):
            tick = i + start
            mismatch = sorted(k for k in common if x[k] != y[k])
            if mismatch:
                raise ValueError(f"Different state or scene at {tick}: {mismatch}")
            left, right = picture(a, x), picture(b, y)
            engaged = tick < lost
            if int(y["focus"]) != (foe if engaged else -1) or int(y["eligible"]) != engaged:
                raise ValueError(f"Unexpected combat focus at {tick}.")
            if int(y["tree_overflow"]) or int(y["tree_calls"]) > 4 or int(y["tree_faces"]) > 1372:
                raise ValueError(f"Canopy budget exceeded at {tick}.")
            amount = float(y["sight"])
            # The archer opens a menu one tick after the kill. This cuts
            # the fade immediately, even after returning to play.
            ends = 2081 if marker == "arrow" else lost + 9
            if ((tick < ends and y["page"] != "2") or not 0 <= amount <= 1 or
                    (amount > 0) != (tick < ends)):
                raise ValueError(f"Incorrect opening interval at {tick}.")
            if engaged:
                last = point(y, "sight_")
            elif amount and (point(y, "sight_") != last or amount >= float(after[i-1]["sight"])):
                raise ValueError(f"Tracking after loss of sight at {tick}.")
            if x["raw"] != y["raw"]:
                if not amount:
                    raise ValueError(f"Image changed outside combat at {tick}.")
                pixels, center = coverage(left, right, y)
            else:
                pixels, center = 0, 0
            if pixels > AREA * limit:
                raise ValueError(f"Opening covers {pixels/AREA:.2%} at {tick}.")
            if tick >= lost and y["page"] == "2" and abs(pixels - changed[-1]) > .009 * AREA:
                raise ValueError(f"Sudden canopy change at {tick}.")
            changed.append(pixels)
            core.append(center)
        for stream in a, b:
            if stream.stdout.read(1) or stream.wait():
                raise ValueError("Movie longer than the recording or damaged stream.")
    hits = sum(n > 5 for n in core)
    if hits < (20 if marker == "parry" else 1):
        raise ValueError(f"No sustained change near the {marker} target.")
    print(f"PASS {marker}, {count} matched pairs, {len(common)} shared fields, "
          f"{sum(n > 0 for n in changed)} with visible changes, {hits} near aim, "
          f"peak {max(changed)} px ({max(changed)/AREA:.2%}) at {changed.index(max(changed))+start}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("marker", choices=SHOTS)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    args = parser.parse_args()
    try:
        compare(args.marker, args.before, args.after)
    except (OSError, ValueError, KeyError) as error:
        parser.error(str(error))
