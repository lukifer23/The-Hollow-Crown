#!/usr/bin/env python3
"""The Draught's red door. Check the whole latch cycle on Dot's earned route."""
import csv
import math
from pathlib import Path
import sys

from motion import compare

START, SLAM, RELEASE, END = 72292, 72351, 72521, 72582


def inspect(path, hz):
    with (path / "frames.csv").open() as f:
        rows = list(csv.DictReader(f))
    if len(rows) != (END - START) * hz // 60:
        raise ValueError(f"Incomplete {hz} Hz trace in {path}")
    live = {}
    peak = 0.
    levels = []
    for i, row in enumerate(rows):
        at = START + i * 60 // hz
        phase = .5 if hz == 120 and i % 2 == 0 else 1.
        delay = RELEASE - at if SLAM <= at < RELEASE else 0
        # The target in Game still points to the door until the
        # traveler runs out of range. No active prompt during the latch.
        target = at < 72418
        fields = {"tick": at, "phase": phase, "page": 2, "area": 90,
                  "door_left": delay, "door_target": target, "door_offered": target and not delay}
        for key, expect in fields.items():
            if float(row[key]) != expect:
                raise ValueError(f"{at} {hz} Hz {key} got {row[key]}, expected {expect}")
        if at <= SLAM + 1 and int(row["draught_stun"]) != delay:
            raise ValueError(f"Wrong impact timing at {at}")
        level = int(row["door_coverage"])
        if not 0 <= level <= 16 or (at <= RELEASE and level != 16):
            raise ValueError(f"Door obscured before the crossing at {at}")
        if at >= RELEASE:
            levels.append(level)
            if float(row["arm"]) < 4.:
                raise ValueError(f"Post pushed lens into the traveler at {at}")
        angle = float(row["door_angle"])
        if int(row["door_faces"]) <= 0 or not 0 <= angle <= 1.48:
            raise ValueError(f"Missing or invalid door at {at}")
        if phase == 1.:
            if at < SLAM or at >= RELEASE:
                if angle < 1.22:
                    raise ValueError(f"Red door did not open at {at}")
            elif delay >= 14:
                if angle:
                    raise ValueError(f"Door missed the jamb at {at}")
            else:
                stride = 2 if hz == 30 else 1
                # A 30 Hz pair can straddle the first tick out of the jamb.
                moving = min(stride, 14 - delay)
                if not .07 < (angle - live[at-stride][0]) / moving < .12:
                    raise ValueError(f"Stalled or discontinuous reopening at {at}")
            live[at] = (angle, row["door_faces"], row["draught_stun"], level)
            if hz == 120 and at > START:
                half = float(rows[i-1]["door_angle"])
                if abs(half - .5*(angle + live[at-1][0])) > 1.e-6:
                    raise ValueError(f"Half step discontinuity at {at}")
        # The knob's end is 1.2 m from the hinge and .136 m off
        # the leaf plane. Read both actual mesh endpoints on every sample.
        c, s = math.cos(angle), math.sin(angle)
        for name, reference in (("pivot", (-6.72, 1.05, 2.)),
                                ("knob", (-6.72+1.2*c+.136*s, 1.05, 2.+1.2*s-.136*c))):
            point = [float(row[name+"_"+a]) for a in "xyz"]
            error = math.dist(point, reference)
            if not error <= 1.e-5:
                raise ValueError(f"{name} slipped by {error} m at {at}")
            peak = max(peak, error)
    cut = levels.index(0)
    if (levels[-1] != 16 or not any(0 < q < 16 for q in levels[:cut]) or
            not any(0 < q < 16 for q in levels[cut:]) or
            levels != sorted(levels[:cut], reverse=True) + sorted(levels[cut:])):
        raise ValueError(f"Unexpected door coverage through crossover at {hz} Hz")
    print(f"PASS red door {hz} Hz, {len(rows)} samples, peak fitting error {peak:.7f} m")
    return live


def main(paths):
    if len(paths) != 3:
        raise ValueError("Expected the 30, 60 and 120 Hz slam folders.")
    p30, p60, p120 = paths
    if not compare(p60, p120, continuous=True, hz30=p30):
        raise ValueError("Mismatched Metal frames or camera.")
    slow, base, fast = [inspect(p, hz) for p, hz in zip(paths, (30, 60, 120))]
    if base != fast or any(base[t] != v for t, v in slow.items()):
        raise ValueError("Door or stun changes with display cadence.")
    print(f"PASS slam at {SLAM}, no prompt during cooldown, open at {RELEASE}")


if __name__ == "__main__":
    try:
        main([Path(s) for s in sys.argv[1:]])
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(str(error))
