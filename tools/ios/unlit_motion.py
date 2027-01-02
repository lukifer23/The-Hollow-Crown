"""Check two real Unlit Rooms crossings, including the extra dimlings."""
import csv
from collections import defaultdict
import math
from pathlib import Path
import sys

from motion import compare


def read(path):
    with path.open() as f:
        for fields in csv.DictReader(f):
            row = {key: float(value) for key, value in fields.items()}
            if not all(map(math.isfinite, row.values())):
                raise ValueError(f"Non-finite sample in {path}")
            yield row


def point(row, name):
    return tuple(row[name + "_" + axis] for axis in "xyz")


def movement(a, b, name):
    return math.dist(point(a, name), point(b, name))


def inspect(rows, hz):
    planted = landings = held = 0
    worst = 0
    step = 60 / hz
    last = None
    changed = -math.inf
    for r in rows:
        if r["faces"] < 1 or r["gap"] > .00001:
            raise ValueError(f"Missing model or detached handle at {r}")
        if r["fade"]:
            if r["cap"] and r["low"] < -.0001:
                raise ValueError(f"Cap below floor at {r}")
            if r["cap"] and r["fade"] <= 14 and max(r["heel"], r["rim"]) > .004:
                raise ValueError(f"Bell balancing on an ornament at {r}")
            continue
        for part, ground in (("foot", "ground"), ("other", "other_ground")):
            if abs(r[part+"_y"] - r[ground] - r["lift"]) > .0001:
                raise ValueError(f"Foot detached from the hop at {r}")
        if not 0 <= r["lift"] <= .24:
            raise ValueError(f"Invalid lift at {r}")
        if not last or r["frame"] != last["frame"] + 1:
            last = r
            held = 0
            continue
        # A turn at the edge of the play camera used to swap the
        # snuffer's mesh back and forth for a single simulation step.
        if r["cap"] and r["faces"] != last["faces"]:
            if (r["frame"] - changed) * step <= 1:
                raise ValueError(f"One-step model change at {r}")
            changed = r["frame"]
        if r["speed"] == 0 and r["lift"] > 0:
            held += step
            if held > 20:
                raise ValueError(f"Stopped in midair at {r}")
        else:
            held = 0
        if last["lift"] and not r["lift"]:
            landings += 1
        stride = max(movement(r, last, part) for part in ("foot", "other"))
        if not r["lift"] and not last["lift"]:
            planted += 1
            worst = max(worst, stride)
            if stride > .0001:
                raise ValueError(f"Sliding on the floor at {r}")
        limit = .105 if r["cap"] else .12
        if (abs(r["lift"]-last["lift"]) > .058*step or stride > .12*step or
                movement(r, last, "tip") > limit*step or
                abs(math.remainder(last["heading"]-r["heading"], math.tau)) > .185*step):
            raise ValueError(f"Discontinuous hop or impact at {r}")
        last = r
    return planted, landings, worst


def review(path, hz, late):
    frames = list(read(path/"frames.csv"))
    poses = [{} for _ in frames]
    actors = defaultdict(list)
    warnings = defaultdict(int)
    for row in read(path/"unlit.csv"):
        n = int(row["frame"])
        actor = int(row["id"])
        if (not 0 <= n < len(frames) or actor in poses[n] or
                row["tick"] != frames[n]["tick"] or bool(row["curious"]) != late):
            raise ValueError(f"Unexpected unlit resident at {n} in {path}")
        if row["warning"]:
            expected = 1 if row["glow"] and not row["broken"] else 2
            if row["warning"] != expected:
                raise ValueError(f"Wrong incoming puff warning at {row}")
            warnings[expected] += 1
        actors[actor].append(row)
        poses[n][actor] = {k: v for k, v in row.items() if k != "frame"}
    if set(actors) != ({81, 82} if late else set(range(72, 78))):
        raise ValueError(f"Missing residents in {path}: {sorted(actors)}")
    plants = landings = launches = 0
    worst = 0
    for actor, rows in actors.items():
        count, steps, slide = inspect(rows, hz)
        if count < hz*.32 or (not late and (not steps or max(r["lift"] for r in rows) < .1)):
            raise ValueError(f"Too few steps for {actor} at {hz} Hz")
        if late and max(r["foot_y"] - r["ground"] for r in rows if r["fade"]) < .7:
            raise ValueError(f"Dimling {actor} never rose away")
        plants += count
        landings += steps
        worst = max(worst, slide)
    if late:
        if (any(movement(frames[0], r, "eye") > .001 for r in frames) or
                poses[0] or poses[-1]):
            raise ValueError("Expected the whole visit at a fixed camera position")
    else:
        if not warnings[1] or not warnings[2]:
            raise ValueError(f"Need both warnings at {hz} Hz, got {dict(warnings)}")
        print(f"{hz} Hz, {warnings[1]} Guard your Glow, {warnings[2]} Move sideways")
        # The display can miss the exact launch at 30 Hz. Only test origins
        # that were actually submitted together with the attacking creature.
        for bolt in read(path/"shots.csv"):
            cap = poses[int(bolt["frame"])].get(bolt["owner"])
            if (not cap or not cap["cap"] or bolt["reflected"] or
                    bolt["x"] != bolt["origin_x"] or bolt["z"] != bolt["origin_z"]):
                continue
            if not bolt["drawn"] or movement(cap, bolt, "tip") > .0001:
                raise ValueError(f"The breath missed its nozzle at {bolt}")
            launches += 1
        if launches < {30: 1, 60: 3, 120: 6}[hz]:
            raise ValueError(f"Only {launches} simultaneous launches at {hz} Hz")
        if not any(r["cap"] and 0 < r["fade"] <= 8 for rows in actors.values() for r in rows):
            raise ValueError("The fallen cap was never observed at rest")
    print(f"{hz} Hz, {sum(map(len, poses))} poses, {plants} planted intervals, "
          f"{landings} landings, {launches} launch frames, peak slide {1000*worst:.4f} mm")
    return poses


def check(name, slow, normal, fast):
    if not compare(normal, fast, hz30=slow):
        raise ValueError(f"Mismatched Metal frames for {name}")
    a, b, c = [review(path, hz, name == "smallDim")
               for path, hz in zip((slow,normal,fast), (30,60,120))]
    if a != b[::2] or b != c[1::2]:
        raise ValueError(f"{name} poses differed with presentation rate")
    print(f"PASS {name}, {len(a)+len(b)} common frames and {sum(map(len, a+b))} actor poses")


if __name__ == "__main__":
    check(sys.argv[1], *(Path(arg) for arg in sys.argv[2:]))
