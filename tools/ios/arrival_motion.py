#!/usr/bin/env python3
"""Check the walking camera at two outdoor map cuts and three indoor approaches."""
import argparse
import csv
import math
from pathlib import Path

from motion import compare

# First PLAY tick, last tick of the departure from the entry pad.
ENTRIES = {"highTide": (109, 145388, 145431), "notMuchOfIt": (119, 29827, 29922)}


def position(row, key):
    return tuple(row[key + "_" + a] for a in "xyz")


def inspect(path, name, mode, hz):
    area, start, end = ENTRIES[name]
    grip = "right" if mode == "right" else "left"
    first = int(mode == "eyes")
    info = f"Camera test, movement {grip}, steady {int(mode == 'steady')}, first person {first}"
    if info not in (path / "log").read_text().splitlines():
        raise ValueError(f"Wrong capture options at {path}")
    with (path / "frames.csv").open() as f:
        trace = list(csv.DictReader(f))
    keys = ("tick area page x z arm eye_x eye_y eye_z pitch yaw lens_x lens_y lens_z "
            "lens_pitch first_person character lens_scale").split()
    rows = [{k: float(row[k]) for k in keys} for row in trace if start <= int(row["tick"]) <= end]
    if len(rows) != (end - start + 1) * hz // 60 or any(
            row["area"] != area or row["page"] != 2 or row["first_person"] != first or
            not all(map(math.isfinite, row.values())) for row in rows):
        raise ValueError(f"Missing or invalid {name} entry at {hz} Hz")
    # Do not blend the last room with the next world on a half-tick.
    # Elsewhere every sample of this animated approach must advance.
    if any(not int(r["changed_pixels"]) and not (
            hz == 120 and int(r["tick"]) == start and float(r["phase"]) == 1)
            for r in trace if start <= int(r["tick"]) <= end):
        raise ValueError(f"Unexpected repeated image on {name} at {hz} Hz")
    if mode in ("eyes", "steady"):
        if any(math.dist(position(r, "eye"), position(r, "lens")) > .0001 or
               abs(r["pitch"] - r["lens_pitch"]) > .00001 for r in rows):
            raise ValueError(f"Unwanted correction with {mode} at {name}")
        return

    # Measure the actual rendered eye through the lift and return. The
    # first and last frames of the cut itself belong to different worlds.
    a = rows[0]
    sign = -1 if grip == "right" else 1
    side = ((a["eye_x"] - a["x"]) * math.cos(a["yaw"]) -
            (a["eye_z"] - a["z"]) * math.sin(a["yaw"])) * sign
    if not (1.2 < a["arm"] < 2 and .38 < side / a["arm"] < .55 and
            .4 < a["eye_y"] - a["lens_y"] < .68 and a["pitch"] < .34 and
            all(r["character"] for r in rows)):
        raise ValueError(f"Traveler hides the path or is missing at {name}")
    if rows[-1]["arm"] < 3.6 or any(
            abs(r["eye_y"] - r["lens_y"]) > .0001 or abs(r["pitch"] - r["lens_pitch"]) > .00001 or
            abs(r["lens_scale"] - 1) > .0001 for r in rows if r["arm"] >= 3.6):
        raise ValueError(f"Entry lift failed to settle on {name}")
    peak = max(math.dist(position(a, "eye"), position(b, "eye")) for a, b in zip(rows, rows[1:]))
    tilt = max(abs(a["pitch"] - b["pitch"]) for a, b in zip(rows, rows[1:]))
    if peak * hz > 11 or tilt * hz > 1:
        raise ValueError(f"Jump in {name} {grip} at {hz} Hz, {peak:.5f} m, {tilt:.6f} rad")
    print(f"{name} {grip} {hz} Hz, {side:.3f} m offset, peak step {peak:.4f} m, {tilt:.4f} rad")


# Area and tick range of the actual kitten reply. Include both page
# changes. Looking only at the PLAY samples misses a shoulder swap.
SHELVES = {"humbugKitten": (58, 321, 352), "shadowKitten": (60, 3642, 3674),
           "wardrobeKitten": (61, 7108, 7140), "hatboxKitten": (62, 1364, 1395),
           "breadKitten": (59, 4730, 4761), "cuckooKitten": (63, 6069, 6100)}


def shelf_turn(path, name, mode, hz):
    area, first, last = SHELVES[name]
    with (path / "frames.csv").open() as f:
        frames = list(csv.DictReader(f))
    info = f"Camera test, movement {mode}, steady 0, first person 0"
    # The pilot labels a complete two-tick replay frame, so a reply
    # ending on an odd tick still has one tick to run after the mark.
    marker = last - last % 2
    if (info not in (path / "log").read_text().splitlines() or len(frames) != 106 * hz // 60 or
            int(frames[0]["tick"]) != marker - 97):
        raise ValueError(f"Wrong approach at {path}")
    keys = "tick page area x z pitch eye_x eye_y eye_z first_person changed_pixels".split()
    rows = [{k: float(frame[k]) for k in keys} for frame in frames]
    step = tilt = reply = 0
    for i, r in enumerate(rows):
        talk = first <= r["tick"] <= last
        if (not all(map(math.isfinite, r.values())) or r["area"] != area or r["first_person"] or
                r["page"] != (3 if talk else 2) or not .43 <= r["eye_y"] <= 4.55):
            raise ValueError(f"Wrong view at {path} frame {i}")
        if not i:
            continue
        prev = rows[i - 1]
        dx = math.dist(position(prev, "eye"), position(r, "eye"))
        step = max(step, dx)
        tilt = max(tilt, abs(r["pitch"] - prev["pitch"]))
        if prev["page"] != r["page"]:
            reply = max(reply, dx)
        # At 120 Hz static replies and the first tick back stay at
        # simulation cadence. Walking and turning must still advance.
        if not talk and r["tick"] != last + 1 and not r["changed_pixels"]:
            raise ValueError(f"Frozen walk at {path} frame {i}")
    # The pilot runs and turns up to .04 radians per tick. Include
    # both the steady turn and the short boom rising above the books.
    if step * hz > 20 or tilt * hz > 4 or reply > .025:
        raise ValueError(f"Jump at {path}, step {step:.4f} m, tilt {tilt:.4f} rad, reply {reply:.4f} m")
    print(f"{name} {mode} {hz} Hz peak step {step:.4f} m, pitch {tilt:.4f} rad, reply {reply:.4f} m")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--shelves", action="store_true")
    args = parser.parse_args()
    if args.shelves:
        for name in SHELVES:
            for mode in ("left", "right"):
                paths = {}
                for hz in (30, 60, 120):
                    path, = (args.root / mode).glob(f"opendoors-{name}-{hz}Hz.*")
                    shelf_turn(path, name, mode, hz)
                    paths[hz] = path
                if not compare(paths[60], paths[120], hz30=paths[30]):
                    raise ValueError(f"Different shared ticks on {name} with {mode} grip")
        print(f"PASS {len(SHELVES)} earned approaches and replies on both grips")
        return
    for name in ENTRIES:
        for mode in ("left", "right", "steady", "eyes"):
            paths = {}
            for hz in ((60,) if mode in ("eyes", "steady") else (30, 60, 120)):
                path, = (args.root / mode).glob(f"*-{name}-{hz}Hz.*")
                inspect(path, name, mode, hz)
                paths[hz] = path
            if len(paths) > 1 and not compare(paths[60], paths[120], hz30=paths[30]):
                raise ValueError(f"Different output at the same ticks in {name} with {mode} grip")
    print("PASS High Tide and the Old Post Road, both grips, first person and Steady")


if __name__ == "__main__":
    main()
