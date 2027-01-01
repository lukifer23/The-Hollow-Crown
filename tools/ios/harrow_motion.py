#!/usr/bin/env python3
"""Check both actual rim pegs, the stamp, and Old Harrow's last corner."""
import csv
from math import atan2, cos, hypot, isfinite, remainder, sin, tau
from pathlib import Path
import sys

from motion import compare

START, END = 67550, 68744
RUSHES = (67709, 67896, 68239, 68426)
WAVES = (68103, 68633)
PARK = 68704
RADIUS, TRACK = .382 * 1.18, .545 * 1.18


def angle(row, side):
    # The visible brass peg on the replaced spoke runs in a vertical
    # circle. Read it in the wheel plane, independent of the axle yaw.
    hub, pin = f"hub_{side}_", f"pin_{side}_"
    x, y, z = (row[pin + c] - row[hub + c] for c in "xyz")
    a = row["plow_heading"]
    forward = x * sin(a) + z * cos(a)
    if abs(hypot(forward, y) - .342 * 1.18) > .00001:
        raise ValueError(f"Detached rim pin at {row['tick']}")
    return atan2(forward, y)


def slip(a, b):
    turn = remainder(b["plow_heading"] - a["plow_heading"], tau)
    yaw = a["plow_heading"] + turn / 2
    dx = b["axle_x"] - a["axle_x"]
    dz = b["axle_z"] - a["axle_z"]
    travel = dx * sin(yaw) + dz * cos(yaw)
    error = 0.
    for side, off in (("a", -TRACK), ("b", TRACK)):
        expected = (travel - off * turn) / RADIUS
        delta = angle(b, side) - angle(a, side)
        error = max(error, RADIUS * abs(remainder(delta - expected, tau)))
    return error, abs(turn)


def inspect(path, hz):
    with (path / "frames.csv").open() as f:
        rows = list(csv.DictReader(f))
    if len(rows) != (END - START) * hz // 60:
        raise ValueError(f"Incomplete {hz} Hz sequence")
    peak_gap = peak_error = peak_turn = 0.
    nearest = 100
    hits, starts, west = [], [], []
    live = {}
    previous = None
    for i, row in enumerate(rows):
        tick = START + i * 60 // hz
        phase = .5 if hz == 120 and i % 2 == 0 else 1.
        r = {k: float(v) for k, v in row.items()}
        if (r["tick"], r["phase"], r["area"], r["page"]) != (tick, phase, 88, 2):
            raise ValueError(f"Unexpected sample at {tick} {hz} Hz")
        if not all(isfinite(v) for v in r.values()) or not 0 < r["plow_faces"] <= 2900:
            raise ValueError(f"Missing or invalid machine at {tick}")
        west.append(r["hay_west"])
        if not 0 <= west[-1] <= 16 or r["hay_east"] != 16 or r["hay_north"] != 16:
            raise ValueError(f"Unrelated stack faded at {tick}")
        if r["arm"] < 3.6:
            raise ValueError(f"Camera pushed toward traveler at {tick}")
        if tick == 67690 and (r["eye_y"] < 2.5 or abs(r["x"] - r["eye_x"]) < 1):
            raise ValueError("First warning behind the traveler")
        if tick < PARK:
            gap = hypot(r["axle_x"] - r["harrow_x"], r["axle_z"] - r["harrow_z"])
            if gap > .00001 or r["plow_rest"]:
                raise ValueError(f"Machine left the encounter at {tick}")
        else:
            nearest = min(nearest, hypot(r["axle_x"] - r["x"], r["axle_z"] - r["z"]))
            if r["harrow_fade"] != max(0, PARK + 48 - tick):
                raise ValueError(f"Return length changed at {tick}")
            if tick >= PARK + 49:
                gap = hypot(r["axle_x"], r["axle_z"] - 5.4)
                if gap > .00001 or r["plow_rest"] != 1:
                    raise ValueError(f"Did not park at {tick}")
        if r["harrow_drive"] and abs(remainder(r["plow_heading"] - r["harrow_aim"], tau)) > .00001:
            raise ValueError(f"Pointing off the rush line at {tick}")
        if abs(r["axle_y"] - RADIUS) > .00001 or r["tine_y"] < 0:
            raise ValueError(f"Plow off the ground or below it at {tick}")
        for side, sign in (("a", -1), ("b", 1)):
            dx = r[f"hub_{side}_x"] - r["axle_x"]
            dz = r[f"hub_{side}_z"] - r["axle_z"]
            yaw = r["plow_heading"]
            gap = hypot(dx - sign * TRACK * cos(yaw), dz + sign * TRACK * sin(yaw))
            if gap > .00001 or abs(r[f"hub_{side}_y"] - RADIUS) > .00001:
                raise ValueError(f"Broken axle at {tick}")
            peak_gap = max(peak_gap, abs(r[f"rim_{side}"]))
        if previous:
            error, turn = slip(previous, r)
            peak_error = max(error, peak_error)
            peak_turn = max(turn, peak_turn)
            if error > .00003 or (hz >= 60 and turn > .32 * 60 / hz):
                raise ValueError(f"Slip {error:.6f} m, turn {turn:.4f} at {tick} {phase}")
        previous = r
        if phase == 1.:
            if r["harrow_drive"] == 56:
                starts.append(tick)
            if r["harrow_wave"] == 26:
                if r["tine_y"] > .012:
                    raise ValueError(f"Stamp missed at {tick}")
                hits.append(tick)
            live[tick] = tuple(row.values())[list(row).index("harrow_hp"):]
    if peak_gap > .004 or nearest < 2.:
        raise ValueError(f"Rim gap {peak_gap} or return clearance {nearest} m")
    if min(west) != 0 or max(abs(b - a) for a, b in zip(west, west[1:])) > {30: 7, 60: 4, 120: 3}[hz]:
        raise ValueError("Abrupt or missing hay cutaway")
    if hz >= 60 and tuple(starts) != RUSHES:
        raise ValueError(f"Rushes at {starts}")
    if hz >= 60 and tuple(hits) != WAVES:
        raise ValueError(f"Wave releases at {hits}")
    for at in WAVES:
        if not any(at - 20 < int(r["tick"]) < at and float(r["tine_y"]) > .6 for r in rows):
            raise ValueError(f"No lift ahead of {at}")
    print(f"{hz} Hz, {len(rows)} frames, peak rim gap {peak_gap*1000:.2f} mm, "
          f"roll error {peak_error*1000:.3f} mm, turn {peak_turn:.3f} rad, "
          f"return clearance {nearest:.2f} m")
    return live


def main(paths):
    if len(paths) != 3:
        raise ValueError("Expected 30, 60 and 120 Hz directories.")
    slow, base, fast = (inspect(p, hz) for p, hz in zip(paths, (30, 60, 120)))
    if base != fast or any(base[t] != v for t, v in slow.items()):
        raise ValueError("Encounter or rig changes with display cadence.")
    if not compare(paths[1], paths[2], continuous=True, hz30=paths[0]):
        raise ValueError("Mismatched Metal frames or camera.")
    print("PASS four rushes, both stamps, return and rest")


if __name__ == "__main__":
    try:
        main([Path(s) for s in sys.argv[1:]])
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(str(error))
