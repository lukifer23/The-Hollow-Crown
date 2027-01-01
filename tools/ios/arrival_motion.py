#!/usr/bin/env python3
"""Check the normal walking camera across two real outdoor map cuts."""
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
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
