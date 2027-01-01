#!/usr/bin/env python3
"""Follow the Spout across a drain and back to Dot's promised bucket."""
import csv
from math import dist, hypot, isfinite
from pathlib import Path
import sys

from motion import compare

START, END = 62994, 63940
DRAIN, LAST, HOME = 63226, 63343, 63391
CUTS = ((63260, 122), (63287, 68), (63318, 32), (LAST, 0))


def inspect(path, hz):
    with (path / "frames.csv").open() as f:
        frames = list(csv.DictReader(f))
    if len(frames) != (END - START) * hz // 60:
        raise ValueError(f"Incomplete Spout sequence at {hz} Hz")
    common = {}
    last = None
    worst = slip = lift = 0.
    hops = bounds = pours = 0
    tipped = spilled = refilled = False
    for i, frame in enumerate(frames):
        tick = START + i * 60 // hz
        phase = .5 if hz == 120 and not i % 2 else 1.
        if (int(frame["tick"]), float(frame["phase"]), int(frame["area"])) != (tick, phase, 89):
            raise ValueError(f"Unexpected view at {tick}, {phase}")
        r = {k[5:]: float(v) for k, v in frame.items() if k.startswith("pump_")}
        if not all(isfinite(v) for v in r.values()) or not 1800 <= r["faces"] <= 3500:
            raise ValueError(f"Missing pump or unexpected body budget at {tick}")
        expected = next((v for t, v in reversed(CUTS) if tick >= t), 160)
        dying = LAST <= tick < HOME
        if r["hp"] != expected or r["return"] != (HOME - tick if dying else 0):
            raise ValueError(f"Damage or return clock changed at {tick}")
        if DRAIN <= tick < LAST and r["stun"] != 169 - (tick - DRAIN):
            raise ValueError(f"Lost drain stun at {tick}")
        if phase == 1:
            common[tick] = r
        shoe, cap, grip, pivot, mouth = [
            tuple(r[k + "_" + d] for d in "xyz") for k in ("shoe", "cap", "grip", "pivot", "mouth")
        ]
        if dist((shoe[0], shoe[2]), (r["shadow_x"], r["shadow_z"])) > .00001:
            raise ValueError(f"Detached shadow at {tick}")
        if not 0 <= shoe[1] <= .631 or not -.301 <= r["stroke"] <= .181:
            raise ValueError(f"Unbounded shoe or piston at {tick}")
        if DRAIN + 15 <= tick < LAST and (shoe[1] or r["dry"] < .999):
            raise ValueError(f"Hovering or flowing during the drain stun at {tick}")
        if tick < LAST:
            lift = max(lift, shoe[1])
            if dist((shoe[0], shoe[2]), (r["x"], r["z"])) > .31:
                raise ValueError(f"Foot separated from the live encounter at {tick}")
        error = abs(dist(pivot, grip) - hypot(.502, .841))
        worst = max(worst, error)
        if error > .00001:
            raise ValueError(f"Handle stretch at {tick}")
        if last:
            a, b, c, d = last
            if not a[1] and shoe[1]:
                if tick < LAST:
                    hops += 1
                else:
                    bounds += 1
            if tick < DRAIN and not shoe[1] and not a[1] and r["speed"]:
                slip = max(slip, dist(a, shoe))
            budget = 60 / hz
            if max(dist(a, shoe), dist(cap, b), dist(grip, c), dist(mouth, d)) > .314 * budget + .00001:
                raise ValueError(f"Discontinuous joint at {tick}, {phase}")
        last = shoe, cap, grip, mouth
        if bool(r["pail"]) != (tick >= HOME):
            raise ValueError(f"Bucket appeared away from home at {tick}")
        if r["pail"]:
            if dist(shoe, (0, 0, 4.6)) > .00001 or not 620 <= r["pail"] <= 1300:
                raise ValueError(f"Moved pump or bad pail at {tick}")
            if r["bottom"] < .09 or r["water"] > r["lip_y"] + .00001:
                raise ValueError(f"Bucket through ground or water above rim at {tick}")
            if r["spill"]:
                if r["flow"] or abs(r["water"] - r["lip_y"] + .003) > .00001:
                    raise ValueError(f"Water pouring through the wall at {tick}")
                spilled = True
                pours += 1
            tipped |= r["tip"] > 1.76
            refilled |= tipped and r["flow"] > .9 and r["water"] > .31
    if (hops, bounds) != (9, 2) or slip > .00001 or lift < .25:
        raise ValueError(f"Bad gait at {hz} Hz, {hops} hops, {bounds} bounds, slip {slip}, lift {lift}")
    if not (tipped and spilled and refilled and 32 <= pours * 60 / hz <= 39):
        raise ValueError(f"Incomplete bucket cycle at {hz} Hz, {pours} pour frames")
    print(f"PASS {hz} Hz, {len(frames)} samples, slip {slip:.6f} m, "
          f"handle error {worst:.6f} m, {pours} pouring")
    return common


def main(paths):
    if len(paths) != 3:
        raise ValueError("Expected 30, 60 and 120 Hz directories.")
    slow, base, fast = (inspect(p, hz) for p, hz in zip(paths, (30, 60, 120)))
    if base != fast or any(base[t] != v for t, v in slow.items()):
        raise ValueError("Encounter or rig changes with display cadence.")
    if not compare(paths[1], paths[2], hz30=paths[0]):
        raise ValueError("Mismatched Metal frames or camera.")
    print("PASS nine approach hops, drain, two return bounds, fill, pour and refill")


if __name__ == "__main__":
    try:
        main([Path(s) for s in sys.argv[1:]])
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(str(error))
