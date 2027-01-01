"""Check the same stick journey at three refresh rates and four camera placements."""
import csv
import math
from pathlib import Path
import sys

from motion import compare


RATES = (30, 60, 120)
VIEWS = ("normal", "right", "front", "rear")


def read(directory, hz):
    with (directory / "frames.csv").open() as f:
        frames = list(csv.DictReader(f))
    with (directory / "walk.csv").open() as f:
        rows = list(csv.DictReader(f))
    if (len(rows) != 2 * len(frames) or len(frames) * 60 != 832 * hz or
            int(frames[0]["tick"]) != 2276):
        raise ValueError(f"Incomplete bell road in {directory}")
    # No manual look gesture on this road. Passing the market post
    # once snapped the shoulder down by nine degrees in a single frame.
    for a, b in zip(frames, frames[1:]):
        if math.degrees(abs(float(b["pitch"]) - float(a["pitch"]))) * hz > 120:
            raise ValueError(f"Pitch jumped at {b['tick']} in {directory}")
    pairs = []
    for i, frame in enumerate(frames):
        pair = []
        for leg in range(2):
            raw = rows[2*i+leg]
            if (int(raw.pop("frame")) != i or int(raw["leg"]) != leg or
                    raw["tick"] != frame["tick"] or not all(math.isfinite(float(v)) for v in raw.values())):
                raise ValueError(f"Invalid joint trace in {directory}, frame {i}, leg {leg}")
            pair.append(raw)
        pairs.append(pair)
    eye = tuple(frames[0]["eye_"+axis] for axis in "xyz")
    return pairs, eye


def match(a, b, label):
    if len(a) != len(b):
        raise ValueError(f"Different numbers of poses at {label}")
    for i, (left, right) in enumerate(zip(a, b)):
        for x, y in zip(left, right):
            if x != y:
                fields = ", ".join(k for k in x if x[k] != y.get(k))
                raise ValueError(f"{label}, sample {i}, tick {x['tick']} leg {x['leg']} differs in {fields}")


def check(paths):
    reference = {}
    eyes = set()
    for i, view in enumerate(VIEWS):
        slow, play, fast = paths[3*i:3*i+3]
        print(view)
        if not compare(play, fast, hz30=slow, continuous=True):
            raise ValueError(f"State or pixels changed with refresh rate in the {view} view")
        traces = {}
        for hz, path in zip(RATES, (slow, play, fast)):
            traces[hz], eye = read(path, hz)
            if hz == 60:
                if eye in eyes:
                    raise ValueError(f"Repeated camera at {view}")
                eyes.add(eye)
            if i:
                match(reference[hz], traces[hz], f"normal / {view} at {hz} Hz")
        if not i:
            reference = traces
        match(traces[30], traces[60][::2], f"{view} 30 / 60 Hz")
        match(traces[60], traces[120][1::2], f"{view} 60 / 120 Hz")
    print("PASS both arms, legs and boot contacts independent of camera and display cadence")


if __name__ == "__main__":
    if len(sys.argv) != 1 + len(RATES) * len(VIEWS):
        sys.exit("Usage: stride_motion.py {normal,right,front,rear}-{30,60,120}Hz")
    check(list(map(Path, sys.argv[1:])))
