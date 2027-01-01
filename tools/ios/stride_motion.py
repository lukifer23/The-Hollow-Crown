"""Check the same stick journey at three refresh rates and four camera placements."""
import csv
import math
from pathlib import Path
import sys

from motion import compare


RATES = (30, 60, 120)
VIEWS = ("normal", "right", "front", "rear")


SOLE = ("heel", "ball", "toe")
# Steady portions of the stick route, after each change in speed.
PACES = (
    ("creep", 2315, 2378), ("walk", 2391, 2464), ("jog", 2476, 2528),
    ("run", 2542, 2600), ("sprint", 2614, 2658), ("guard right", 2695, 2738),
    ("guard left", 2744, 2788), ("backpedal", 2796, 2862),
)


def joint(row, name, axes="xyz"):
    return tuple(float(row[name+"_"+axis]) for axis in axes)


def bend(r, a, b, c):
    first, middle, last = (joint(r, k) for k in (a, b, c))
    x, y = math.dist(first, middle), math.dist(middle, last)
    cosine = (x*x+y*y-math.dist(first, last)**2)/(2*x*y)
    return math.degrees(math.acos(min(1, max(-1, cosine))))


def loaded(r):
    return not float(r["airborne"]) and not float(r["seated"]) and abs(float(r["lift"])) < .00001


def clearance(r, k):
    return float(r[k+"_y"]) - float(r[k+"_y0"])


def mechanics(frames, pairs, hz):
    # Watch the assembled model. A plausible animation clock can still
    # leave a boot behind, bend a joint backwards or skate down the road.
    limits = {30: (41, 26), 60: (28, 16), 120: (17, 9)}
    knee_limit, elbow_limit = limits[hz]
    slides, knees, elbows = [], [], []
    for i, (frame, pair) in enumerate(zip(frames, pairs)):
        where = f"{hz} Hz sample {i}, tick {frame['tick']}"
        if (frame["blade"] != "1" or abs(math.dist(joint(frame, "hand"), joint(frame, "point"))-1.293) > .00002
                or i and math.dist(joint(frames[i-1], "point"), joint(frame, "point")) * hz > 29):
            raise ValueError(f"Sword carry broke at {where}")
        if math.dist(*(joint(r, "ankle") for r in pair)) < .15:
            raise ValueError(f"Feet crossed at {where}")
        for leg, r in enumerate(pair):
            label = f"{where}, leg {leg}"
            for a, b, length in (("hip", "knee", .369), ("knee", "shin", .326), ("shin", "ankle", 0),
                                 ("shoulder", "elbow", .253), ("elbow", "wrist", .230645)):
                if abs(math.dist(joint(r, a), joint(r, b)) - length) > .00002:
                    raise ValueError(f"{a} to {b} stretched at {label}")
            floor = min(clearance(r, k) for k in SOLE)
            if floor < -.0001 or loaded(r) and floor > .01:
                raise ValueError(f"Bad ground contact at {label}, {floor:.5f} m")
            knee = bend(r, "hip", "knee", "shin")
            elbow = bend(r, "shoulder", "elbow", "wrist")
            if not (38 <= knee <= 167 and 58 <= elbow <= 158):
                raise ValueError(f"Joint out of range at {label}")
            if i:
                last = pairs[i-1][leg]
                if (abs(knee - knees[-2]) > knee_limit or abs(elbow - elbows[-2]) > elbow_limit
                        or math.dist(joint(last, "ankle"), joint(r, "ankle")) * hz > 15):
                    raise ValueError(f"Joint snapped at {label}")
                if loaded(r) and loaded(last):
                    # Rocking from heel to toe moves the ankle. At least one
                    # part of the loaded sole must stay on its world mark.
                    drift = min((math.dist(joint(last, k, "xz"), joint(r, k, "xz"))
                                 for k in SOLE if max(clearance(last, k), clearance(r, k)) < .012),
                                default=math.inf)
                    if drift > .001:
                        raise ValueError(f"Boot slid {drift*1000:.3f} mm at {label}")
                    slides.append(drift)
            knees.append(knee)
            elbows.append(elbow)
    for name, start, end in PACES:
        span = [pair for pair in pairs if start <= int(pair[0]["tick"]) <= end]
        contacts = [sum(map(loaded, pair)) for pair in span]
        for leg in range(2):
            if not any(loaded(pair[leg]) for pair in span) or max(float(p[leg]["lift"]) for p in span) < .03:
                raise ValueError(f"Missing load or swing on leg {leg} in {name}")
        if name in ("creep", "walk") and (min(contacts) < 1 or max(contacts) != 2):
            raise ValueError(f"Missing weight transfer in {name}")
        if name in ("run", "sprint") and (min(contacts) != 0 or max(contacts) != 1):
            raise ValueError(f"Missing flight or single support in {name}")
    if not slides or not any(all(float(r["airborne"]) for r in p) for p in pairs):
        raise ValueError("No support or jump observed")
    print(f"{hz} Hz, {len(slides)} successive loaded contacts, peak drift {max(slides)*1000:.3f} mm, "
          f"knee {min(knees):.1f} to {max(knees):.1f}, elbow {min(elbows):.1f} to {max(elbows):.1f} degrees")


def read(directory, hz, check_joints=False):
    with (directory / "frames.csv").open() as f:
        frames = list(csv.DictReader(f))
    with (directory / "walk.csv").open() as f:
        rows = list(csv.DictReader(f))
    if (len(rows) != 2 * len(frames) or len(frames) * 60 != 832 * hz or
            int(frames[0]["tick"]) != 2276):
        raise ValueError(f"Incomplete bell road in {directory}")
    # No manual look gesture on this road. Passing the market post
    # once snapped the shoulder down by nine degrees in a single frame.
    for a, b in zip(frames, frames[1:]):
        if math.degrees(abs(float(b["pitch"]) - float(a["pitch"]))) * hz > 120:
            raise ValueError(f"Pitch jumped at {b['tick']} in {directory}")
    pairs = []
    for i, frame in enumerate(frames):
        pair = []
        for leg in range(2):
            raw = rows[2*i+leg]
            if (int(raw.pop("frame")) != i or int(raw["leg"]) != leg or
                    raw["tick"] != frame["tick"] or not all(math.isfinite(float(v)) for v in raw.values())):
                raise ValueError(f"Invalid joint trace in {directory}, frame {i}, leg {leg}")
            pair.append(raw)
        pairs.append(pair)
    if check_joints:
        mechanics(frames, pairs, hz)
    eye = tuple(frames[0]["eye_"+axis] for axis in "xyz")
    return pairs, eye


def match(a, b, label):
    if len(a) != len(b):
        raise ValueError(f"Different numbers of poses at {label}")
    for i, (left, right) in enumerate(zip(a, b)):
        for x, y in zip(left, right):
            if x != y:
                fields = ", ".join(k for k in x if x[k] != y.get(k))
                raise ValueError(f"{label}, sample {i}, tick {x['tick']} leg {x['leg']} differs in {fields}")


def check(paths):
    reference = {}
    eyes = set()
    for i, view in enumerate(VIEWS):
        slow, play, fast = paths[3*i:3*i+3]
        print(view)
        if not compare(play, fast, hz30=slow, continuous=True):
            raise ValueError(f"State or pixels changed with refresh rate in the {view} view")
        traces = {}
        for hz, path in zip(RATES, (slow, play, fast)):
            traces[hz], eye = read(path, hz, check_joints=view == "normal")
            if hz == 60:
                if eye in eyes:
                    raise ValueError(f"Repeated camera at {view}")
                eyes.add(eye)
            if i:
                match(reference[hz], traces[hz], f"normal / {view} at {hz} Hz")
        if not i:
            reference = traces
        match(traces[30], traces[60][::2], f"{view} 30 / 60 Hz")
        match(traces[60], traces[120][1::2], f"{view} 60 / 120 Hz")
    print("PASS both arms, legs and boot contacts independent of camera and display cadence")


if __name__ == "__main__":
    if len(sys.argv) != 1 + len(RATES) * len(VIEWS):
        sys.exit("Usage: stride_motion.py {normal,right,front,rear}-{30,60,120}Hz")
    check(list(map(Path, sys.argv[1:])))
