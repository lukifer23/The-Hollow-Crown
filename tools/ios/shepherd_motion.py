"""Check the flint kid's rescue and both crossings from rendered world coordinates."""
import csv
import math
from pathlib import Path
import sys

from motion import compare, FLIGHT, matching_ticks


LEGS = {"gather": (1, 420), "liftOff": (2, 653), "rideAlong": (3, 650)}
FIELDS = FLIGHT + ("voyage", "wing_age", "wing_beat", "wing_fold", "glance", "look_tilt")


def inspect(path, name, hz):
    with (path/"frames.csv").open() as f:
        rows = list(csv.DictReader(f))
    voyage, length = LEGS[name]
    if len(rows) != math.ceil(length * hz / 60) or not set(FIELDS).issubset(rows[0]):
        raise ValueError(f"Incomplete sailback trace in {path}")
    first = float(rows[0]["wing_age"])
    points = {key: [] for key in ("seat", "root", "port", "starboard", "eye")}
    spans, glances = [], []
    for i, row in enumerate(rows):
        age = first + i * 60 / hz
        if (int(row["mount"]) != 3 or int(row["voyage"]) != voyage or
                any(not math.isfinite(float(row[k])) for k in FIELDS) or
                abs(float(row["wing_age"])-age) > .0001 or
                abs(float(row["wing_beat"])-age*.105) > .00002 or (i and not int(row["changed_pixels"]))):
            raise ValueError(f"Missing or repeated flight pose at {row['tick']} in {path}")
        for key, path3 in points.items():
            path3.append(tuple(float(row[key+"_"+k]) for k in "xyz"))
        root = points["root"][-1]
        if voyage == 1:
            if (row["x"], row["z"]) != (rows[0]["x"], rows[0]["z"]):
                raise ValueError("The traveler moved with the kid")
        elif math.dist((root[0], root[2]), (float(row["x"]), float(row["z"]))) > .00002:
            raise ValueError(f"Traveler and dragon disagree at {age}")
        if voyage != 1 or age >= 95:
            height = math.dist(root, points["seat"][-1])
            if abs(height-(.64347 if voyage == 1 else .80728)) > .001:
                raise ValueError(f"Passenger slipped at {age} ({height:.5f} m)")
        spans.append(math.dist(points["port"][-1], points["starboard"][-1]))
        glances.append(float(row["glance"]))
    if min(spans) < 1 or max(spans) < 12 or min(spans) > 1.5:
        raise ValueError("Missing folded or extended wings")
    step = {k: max(map(math.dist, p, p[1:])) for k, p in points.items()}
    for key, limit in (("eye", .58), ("root", .38), ("seat", .39), ("port", .74), ("starboard", .74)):
        if step[key] * hz/60 > limit:
            raise ValueError(f"{key} moved {step[key]:.5f} m in one {hz} Hz frame")
    if voyage == 3:
        distances = list(map(abs, glances))
        sweep = distances[distances.index(max(distances)):]
        if sweep[0] < 1.5 or sweep[-1] or any(a < b or a-b > .064*60/hz for a, b in zip(sweep, sweep[1:])):
            raise ValueError("Center snapped, reversed or failed to return to the path")
    print(f"{hz} Hz {name}, peak steps in m " + ", ".join(f"{k} {v:.4f}" for k,v in step.items()))
    return rows


def check(name, slow, normal, fast):
    a, b, c = (inspect(path, name, hz) for path, hz in zip((slow, normal, fast), (30, 60, 120)))
    if (not compare(normal, fast, activity="ride", hz30=slow) or
            not matching_ticks(a, b[::2], FIELDS) or not matching_ticks(b, c[1::2], FIELDS)):
        raise ValueError(f"{name} changed with cadence")


if __name__ == "__main__":
    if len(sys.argv) != 5 or sys.argv[1] not in LEGS:
        sys.exit("Usage: shepherd_motion.py marker 30Hz-dir 60Hz-dir 120Hz-dir")
    check(sys.argv[1], *(Path(p) for p in sys.argv[2:]))
