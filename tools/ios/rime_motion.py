"""The courier in motion, including consecutive pickups and the Wind Door approach."""
import csv
import math
import os
from pathlib import Path
import sys

from motion import compare
from stride_motion import joint


TICKS = {"wings": 285, "banking": 192, "swift": 206, "gate": 245}


def distance(row, a, b):
    return math.dist(joint(row, a), joint(row, b))


def span(values):
    data = list(values)
    return max(data) - min(data)


def limb(row, index):
    keys = [name+str(index) for name in ("hip", "knee", "ankle", "foot", "claw")]
    lengths = (.84016, .79090, .29778, .33062) if index < 2 else (.83852, .99622, .48375, .37031)
    segments = [distance(row, a, b) for a, b in zip(keys, keys[1:])]
    if any(abs(x-y) > .00005 for x, y in zip(segments, lengths)):
        raise ValueError(f"Leg {index} stretched at {row['tick']}")
    angles = []
    for i in range(3):
        a, b = segments[i:i+2]
        c = distance(row, keys[i], keys[i+2])
        cosine = (a*a+b*b-c*c)/(2*a*b)
        angle = math.degrees(math.acos(max(-1., min(1., cosine))))
        if not 36 < angle < 172:
            raise ValueError(f"Folded or locked joint {keys[i+1]} at {row['tick']}")
        angles.append(angle)
    return angles


def seat(row):
    if (not .062 < distance(row, "waist", "pad") < .147 or
            abs(distance(row, "boot0", "boot1")-1.316) > .00005):
        raise ValueError(f"Rider left the saddle at {row['tick']}")
    for k in ("0", "1"):
        if (abs(distance(row, "rider_hip"+k, "rider_knee"+k)-.369) > .00005 or
                abs(distance(row, "rider_knee"+k, "shin"+k)-.326) > .00005 or
                distance(row, "shin"+k, "boot"+k) > .00005 or
                not .13 < distance(row, "boot"+k, "stirrup"+k) < .15 or
                distance(row, "grip"+k, "hand"+k) > .00005 or
                not .23 < distance(row, "hand"+k, "socket"+k) < .41 or
                not .012 < float(row["slack"+k]) < .084 or float(row["catch"+k]) > .00005):
            raise ValueError(f"Lost grip, rein or stirrup on side {k} at {row['tick']}")


def inspect(name, path, hz):
    with (path/"rime.csv").open() as f, (path/"frames.csv").open() as g:
        rows, frames = list(csv.DictReader(f)), list(csv.DictReader(g))
    dt = 60/hz
    if len(rows) != math.ceil(TICKS[name]/dt) or len(frames) != len(rows):
        raise ValueError(f"Incomplete flight in {path}")
    splits = (0, 0, 1, 2)[int(os.getenv("REVIEW_QUALITY", "2"))]
    angles = [[] for _ in range(4)]
    # World-space limits per simulation tick except for the two free
    # corners of Stormweave, measured in the rider's local coordinates.
    limits = {"waist": .51, "tail": .54, "eye": .64}
    for key, limit in (("fan", .54), ("primary", .77), ("grip", .51), ("boot", .51), ("hem", .05)):
        for k in ("0", "1"):
            limits[key+k] = limit
    for k in range(4):
        limits[f"claw{k}"] = .53
    peak = dict.fromkeys(limits, 0.)
    renewals = 0
    for i, (r, frame) in enumerate(zip(rows, frames)):
        if (frame["page"] != "2" or frame["mount"] != "2" or frame["area"] != "12" or
                r["tick"] != frame["tick"] or r["frame"] != frame["frame"] or
                any(not math.isfinite(float(v)) for v in r.values()) or
                int(r["faces"]) not in (6028, 11688) or int(r["splits"]) != splits or
                r["outfit"] != "65" or (i and not int(frame["changed_pixels"]))):
            raise ValueError(f"Missing, invalid or static courier frame {i} in {path}")
        seat(r)
        for k in range(4):
            angles[k].append(limb(r, k))
        if not i:
            continue
        previous = rows[i-1]
        for key in peak:
            a, b = (frames[i-1], frame) if key == "eye" else (previous, r)
            step = math.dist(joint(a, key), joint(b, key))
            peak[key] = max(peak[key], step)
            if step > limits[key]*dt:
                raise ValueError(f"{key} jumped {step:.6f} m at {r['tick']} and {hz} Hz")
        if abs(float(r["pressure"])-float(previous["pressure"])) > .096*dt:
            raise ValueError(f"Stroke reset during the boost at {r['tick']}")
        if int(r["boost"]) > int(previous["boost"]) > 0:
            renewals += 1
    for k, samples in enumerate(angles):
        if any(span(values) < 10 for values in zip(*samples)):
            raise ValueError(f"Frozen limb on leg {k}")
    for k in ("0", "1"):
        if (span(distance(r, "primary"+k, "tip"+k) for r in rows) < .13 or
                max(math.dist(joint(rows[0], "hem"+k), joint(r, "hem"+k)) for r in rows) < .11):
            raise ValueError(f"Missing wing flex or coat motion on side {k}")
    if (span(distance(r, "fan0", "fan1") for r in rows) < .58 or
            span(distance(r, "waist", "pad") for r in rows) < .024 or
            span(float(r["tuck"]) for r in rows) < .36):
        raise ValueError("Frozen tail fan, saddle or tucked legs")
    if name == "swift" and (not renewals or max(float(r["speed"]) for r in rows) < 25.9):
        raise ValueError("The ride skipped the overlapping feather boost")
    print(f"{name} {hz} Hz, {len(rows)} frames, {renewals} renewals, max primary step "
          f"{max(peak['primary0'], peak['primary1']):.5f} m, max lens step {peak['eye']:.5f} m")
    return rows


def check(name, slow, normal, fast):
    a, b, c = (inspect(name, path, hz) for path, hz in zip((slow, normal, fast), (30, 60, 120)))
    if not compare(normal, fast, flight=True, hz30=slow):
        raise ValueError(f"Frame differences with cadence in {name}")
    for first, second in ((a, b[::2]), (b, c[1::2])):
        for x, y in zip(first, second):
            changed = [key for key in x if key != "frame" and x[key] != y[key]]
            if changed:
                raise ValueError(f"Rime changed at tick {x['tick']} in {name}, {changed}")


if __name__ == "__main__":
    if len(sys.argv) != 5 or sys.argv[1] not in TICKS:
        sys.exit("Usage: rime_motion.py marker 30Hz-dir 60Hz-dir 120Hz-dir")
    check(sys.argv[1], *(Path(p) for p in sys.argv[2:]))
