"""The traveler's mantle and Knot under a sprint, reversal, jump and guard."""
import math
from pathlib import Path
import sys

from motion import compare
from stride_motion import RATES, joint, match, read


def inspect(pairs, hz):
    # Work in chest and head space so running across the world does not
    # count as motion. The first two points are the outer seams at 1.32 m.
    speed = {}
    for side in (0, 1):
        rows = [pair[side] for pair in pairs]
        edge = joint(rows[0], "clasp")
        if abs(edge[0] - (.202 if side else -.202)) > .001 or abs(edge[1]-1.32) > .001:
            raise ValueError("Did not find the outer neckline")
        if any(int(r["splits"]) < 1 or math.dist(joint(r, "clasp"), edge) > .0001 for r in rows):
            raise ValueError(f"Lost a mantle attachment at {hz} Hz")
        for key in ("local_hem", "local_tip", "local_middle"):
            points = [joint(r, key) for r in rows]
            step = max(math.dist(a, b) for a,b in zip(points, points[1:])) * hz / 60
            if step > .06 or step < .01:
                raise ValueError(f"{key} jumped or stopped at {hz} Hz, side {side}, step {step:.5f}")
            speed[key] = max(speed.get(key, 0), step)
        if any(joint(r, "local_tip")[2] > -.37 or joint(r, "local_middle")[2] > -.4 for r in rows):
            raise ValueError("Lock folded forward toward the head")
    span = [math.dist(joint(a, "local_tip"), joint(b, "local_tip")) for a,b in pairs]
    if min(span) < .26 or max(span) > .56 or max(span)-min(span) < .10:
        raise ValueError("Lost independent movement of the outer locks")
    # Follow the sudden stick release and the change from air to ground.
    # A cape locked to instantaneous speed would finish on the first frame.
    by_tick = {int(a["tick"]): (a,b) for a,b in pairs}
    for side in (0, 1):
        for start, end in ((2660, 2670), (3028, 3038)):
            a, b = by_tick[start][side], by_tick[end][side]
            if start == 2660 and (float(a["speed"]) or float(b["speed"])):
                raise ValueError("Missing sprint release")
            if start == 3028 and (not float(by_tick[3026][side]["airborne"]) or float(a["airborne"])):
                raise ValueError("Missing landing")
            if (joint(b, "local_hem")[2]-joint(a, "local_hem")[2] < .11 or
                    joint(b, "local_middle")[2]-joint(a, "local_middle")[2] < .065):
                raise ValueError(f"Missing follow-through after {start} at {hz} Hz")
    print(f"{hz} Hz, tip spread {min(span)*1000:.1f} to {max(span)*1000:.1f} mm, "
          f"largest step per tick {max(speed.values())*1000:.2f} mm")


def check(directory):
    views = set()
    reference = {}
    for camera in ("normal", "shoulder", "profile", "rear"):
        print(camera)
        paths = []
        for hz in RATES:
            path, = (directory/camera).glob(f"stride-onTheBank-{hz}Hz.*")
            paths.append(path)
        if not compare(paths[1], paths[2], hz30=paths[0], continuous=True, hair="loose"):
            raise ValueError(f"State or pixels changed with refresh rate for {camera}")
        shots = {}
        for hz, path in zip(RATES, paths):
            pairs, eye = read(path, hz, window=(2530, 644))
            if hz == 60:
                if eye in views:
                    raise ValueError(f"Repeated viewpoint for {camera}")
                views.add(eye)
            if camera == "normal":
                inspect(pairs, hz)
                reference[hz] = pairs
            else:
                match(reference[hz], pairs, f"normal / {camera} at {hz} Hz")
            shots[hz] = pairs
        match(shots[30], shots[60][::2], f"{camera} at 30 / 60 Hz")
        match(shots[60], shots[120][1::2], f"{camera} at 60 / 120 Hz")
    print("PASS pinned shoulders, loose ends and landing recovery through all four cameras")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: cloth_motion.py capture-directory")
    check(Path(sys.argv[1]))
