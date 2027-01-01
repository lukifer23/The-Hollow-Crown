"""Validate the launch, growing wake and travel of actual hostile projectiles."""
import csv
import math
import sys
from pathlib import Path

from motion import compare
from weapons import point, check_wake


def read(path, expected, hz):
    owners = {actor for _, actor in expected}
    with (path/"shots.csv").open() as stream:
        shots = list(csv.DictReader(stream))
    with (path/"frames.csv").open() as stream:
        frames = list(csv.DictReader(stream))
    seen = set()
    start, clear, starts = set(), set(), []
    short = 0
    per_frame = [[] for _ in frames]
    for s in shots:
        i, owner, slot = (int(s[k]) for k in ("frame", "owner", "slot"))
        if (not 0 <= i < len(frames) or frames[i]["tick"] != s["tick"] or
                not 0 <= slot < 16 or (i, slot) in seen):
            raise ValueError("Invalid shot index")
        seen.add((i, slot))
        per_frame[i].append({k: v for k, v in s.items() if k != "frame"})
        if float(s["left"]) <= 0:
            if int(s["drawn"]):
                raise ValueError("Expired shot still drawn")
            continue
        if owner < 0 and not int(s["reflected"]):
            continue
        # Hunt leaves the field with a bolt still alive. While the
        # title owns the screen that saved frame must not leak through.
        if frames[i]["page"] == "0":
            if int(s["drawn"]):
                raise ValueError("Battle projectile drawn over the title")
            continue
        if not int(s["drawn"]):
            raise ValueError(f"Missing live projectile at {s['tick']}")
        if float(frames[i]["phase"]) == 1 and (math.dist(point(s, ""), point(s, "sim_")) > .0001 or
                                               s["left"] != s["sim_left"]):
            raise ValueError(f"Simulation position changed at tick {s['tick']}")
        travel = check_wake(s)
        if owner in owners:
            if travel <= (0.126 if hz == 30 else .0001):
                if float(frames[i]['phase']) == 1:
                    start.add(owner)
                    starts.append((int(s['tick']), owner))
            if travel >= .981:
                clear.add(owner)
            elif travel > .0001:
                short += 1
    # At 30 Hz the first recorded point can be one tick past launch.
    if hz == 30:
        first = int(frames[0]["tick"])
        expected = [(t+(t-first)%2, k) for t,k in expected]
    if starts != expected:
        raise ValueError(f"Unexpected launches at {hz} Hz, {starts}")
    if start != owners or clear != owners or short < len(owners)*3:
        raise ValueError(f"Missing launch or full wake for {owners} at {hz} Hz, found {start}, {clear}")
    print(f"{hz} Hz, {len(start)} hostile sources, {short} partial wakes, {len(seen)} samples")
    return per_frame


def check(name, slow, normal, fast):
    if not compare(normal, fast, hz30=slow):
        raise ValueError("Mismatched raw Metal frames")
    releases = {"arrow": [(1946, 3), (2073, 3)], "visorLash": [(2401, 6), (2487, 7)],
                "wispSpark": [(58539, 27), (58539, 27)]}[name]
    a, b, c = [read(p, releases, hz) for p, hz in zip((slow, normal, fast), (30, 60, 120))]
    if a != b[::2] or b != c[1::2]:
        raise ValueError("Projectile history changed between rates")
    print(f"PASS {name}, {len(a)+len(b)} matching frames with all shot records")


if __name__ == "__main__":
    check(sys.argv[1], *(Path(arg) for arg in sys.argv[2:]))
