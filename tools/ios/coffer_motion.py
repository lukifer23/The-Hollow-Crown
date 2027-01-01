#!/usr/bin/env python3
"""Verify the earned hunt reward, the rolling lid and the first frame back."""
import csv
import math
from pathlib import Path
import sys

from motion import compare
from weapons import point, projected

FIELDS = ("river", "claimed", "coins", "tea", "xp", "lid", "lip_x", "lip_y",
          "lip_z", "chest_faces", "offered")


def verify(folder, hz):
    with (folder / "frames.csv").open() as source:
        frames = list(csv.DictReader(source))
    rows = {}
    exposed = []
    reply = set()
    center = None
    for r in frames:
        tick = int(r["tick"])
        clock = tick - 1 + float(r["phase"])
        if int(r["area"]) != 0 or int(r["page"]) != (3 if 1124 <= tick < 1146 else 2):
            raise ValueError(f"Different scene at {clock}.")
        won = tick >= 1124
        if int(r["claimed"]) != won or int(r["offered"]) != (1111 <= tick < 1124):
            raise ValueError(f"Missing or stale action at {clock}.")
        if tick >= 1111:
            actual = tuple(int(r[key]) for key in ("coins", "tea", "xp"))
            if actual != ((19, 4, 33) if won else (7, 2, 23)):
                raise ValueError(f"Unexpected inventory {actual} at {clock}.")
        t = min(1., max(0., (clock-1124)/32))
        expected = t*t*(3-2*t)
        if not math.isclose(float(r["lid"]), expected, abs_tol=1e-6):
            raise ValueError(f"Lost lid motion at {clock}.")
        faces = int(r["chest_faces"])
        if faces > 640 or (1124 <= tick < 1146 and not faces):
            raise ValueError(f"Bad chest range {faces} at {clock}.")
        if 1124 <= tick < 1146:
            reply.add(tuple(r[k] for k in ("eye_x","eye_y","eye_z","yaw","pitch")))
            lip = point(r, "lip_")
            if center is None:
                if tick != 1124:
                    raise ValueError("Start on an even tick to include the first lid sample.")
                center = (lip[0], lip[1], lip[2]+.38)
            at = (center[0], center[1]+.38*math.sin(expected*math.pi),
                  center[2]-.38*math.cos(expected*math.pi))
            if not math.dist(at, lip) < .00002:
                raise ValueError(f"Leading edge missed its circular track at {clock}.")
            u, v = projected(r, lip)
            if abs(u) > .36 or not .04 < v < .5:
                raise ValueError(f"Lid off center or behind reply at {clock}.")
            exposed.append(lip)
        if clock.is_integer():
            rows[tick] = tuple(r[k] for k in FIELDS)
    if len(reply) != 1 or len(exposed) != 22*hz//60 or not {1124,1146}.issubset(rows):
        raise ValueError("Missing reward or unstable camera.")
    peak = max(map(math.dist, exposed, exposed[1:]))
    print(f"{hz} Hz, {len(exposed)} motion samples in the reply, "
          f"largest lip step {peak*1000:.1f} mm, {max(int(r['chest_faces']) for r in frames)} faces")
    return rows


def main(paths):
    if len(paths) != 3:
        raise ValueError("Expected the 30, 60 and 120 Hz hunt hoard folders.")
    p30, p60, p120 = paths
    if not compare(p60, p120, hz30=p30):
        raise ValueError("Mismatched Metal frames or camera.")
    slow, base, fast = [verify(p, hz) for p, hz in zip(paths, (30,60,120))]
    if base != fast or any(base[t] != v for t, v in slow.items()):
        raise ValueError("Different lid, inventory or action on shared frames.")
    print(f"PASS river chest, {len(slow)+len(base)} matching samples, "
          "12 coins, 2 teas, 10 XP exactly once")


if __name__ == "__main__":
    try:
        main([Path(s) for s in sys.argv[1:]])
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(str(error))
