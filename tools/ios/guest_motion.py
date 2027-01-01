"""Hollis at the map desk, including both ends of a wave and the turn to greet us."""
import csv
import math
from pathlib import Path
import sys

from motion import compare
from stride_motion import RATES, bend, clearance, joint


VIEWS = ("front", "left", "right", "back", "field")
# Marker, first tick, duration and expected habit in manners.h.
CLIPS = (("byTheMapmaker", 3104, 240, 5), ("greetingHollis", 3620, 218, 1))


def angle(a, b, key):
    v, w = joint(a, key), joint(b, key)
    d = sum(x*y for x, y in zip(v, w)) / (math.hypot(*v) * math.hypot(*w))
    return math.degrees(math.acos(min(1, max(-1, d))))


def mechanics(rows, hz, habit):
    elbow, wrist, tip, roll, slide, flex, support = [], [], [], [], [], [], []
    lifted = [0, 0]
    raised = 0
    for i, row in enumerate(rows):
        where = f"tick {row['tick']}, frame {i} at {hz} Hz"
        weight = float(row["weight"])
        # The old transition into a different idle habit at the end
        # of the wave folded the elbow through 179 degrees.
        if (int(row["habit"]) not in (0, habit) or not 0 <= weight <= 1 or
                int(row["open"]) != int(weight > .001)):
            raise ValueError(f"Unexpected gesture at {where}")
        if weight > .94:
            raised += 1
            if not .07 < float(row["finger_y"])-float(row["eye_y"]) < .2:
                raise ValueError(f"Hand missed the brow or wave at {where}")
        flex.append(180-bend(row, "shoulder", "elbow", "knuckle"))
        if not 19 < flex[-1] < 110 or 180-bend(row, "elbow", "wrist", "finger") > 60:
            raise ValueError(f"Elbow or wrist folded at {where}")
        if (math.dist(joint(row, "palm"), joint(row, "wrist")) > .013 or
                not .169 < math.dist(joint(row, "wrist"), joint(row, "finger")) < .21):
            raise ValueError(f"Hand lost the cuff at {where}")
        for a, b, length in (("shoulder", "elbow", .253), ("elbow", "forearm", 0),
                              ("elbow", "wrist", .230645), ("elbow", "knuckle", .30105)):
            if abs(math.dist(joint(row, a), joint(row, b)) - length) > .00002:
                raise ValueError(f"{a} to {b} stretched at {where}")
        if float(row["lift0"]) and float(row["lift1"]):
            raise ValueError(f"Both feet left the ground at {where}")
        for k in ("0", "1"):
            for a, b, length in (("hip", "knee", .369), ("knee", "shin", .326), ("shin", "boot", 0)):
                if abs(math.dist(joint(row, a+k), joint(row, b+k)) - length) > .00002:
                    raise ValueError(f"{a} to {b} stretched on leg {k} at {where}")
            if not 14 < 180-bend(row, "hip"+k, "knee"+k, "shin"+k) < 75:
                raise ValueError(f"Knee locked or folded on leg {k} at {where}")
            gap = min(clearance(row, name+k) for name in ("heel", "ball", "toe"))
            lift = float(row["lift"+k])
            if not -.001 < gap < .09 or (not lift and gap > .008):
                raise ValueError(f"Boot left the slope on leg {k} at {where}")
            if not lift:
                support.append(gap)
                if i and not float(rows[i-1]["lift"+k]):
                    slide.append(math.dist(*(joint(r, "ball"+k, "xz") for r in (rows[i-1], row))))
                    if slide[-1] > .0004:
                        raise ValueError(f"Supporting boot slipped at {where}")
            elif gap > .031:
                lifted[int(k)] += 1
        if not i:
            continue
        prev = rows[i-1]
        elbow.append(math.dist(joint(prev, "elbow"), joint(row, "elbow")))
        wrist.append(math.dist(joint(prev, "wrist"), joint(row, "wrist")))
        tip.append(math.dist(joint(prev, "finger"), joint(row, "finger")))
        roll.append(max(angle(prev, row, key) for key in ("sleeve", "cuff")))
        if (elbow[-1]*hz > 2.25 or wrist[-1]*hz > 2.55 or tip[-1]*hz > 5 or
                roll[-1]*hz > 495 or angle(prev, row, "waist")*hz > 160 or
                max(angle(prev, row, axis) for axis in ("across", "along"))*hz > 1110):
            raise ValueError(f"Pose jumped at {where}")
    if (raised < hz*(.47 if habit == 1 else 1.5) or
            any(float(r["weight"]) for r in (rows[0], rows[-1])) or
            max(flex)-min(flex) < 45 or (habit == 1 and min(lifted) < hz*.12) or
            (habit == 5 and any(lifted))):
        raise ValueError(f"Incomplete gesture or footwork at {hz} Hz")
    print(f"{hz} Hz peak elbow {1000*max(elbow):.2f} mm, fingertip {1000*max(tip):.2f} mm, "
          f"sleeve {max(roll):.2f} deg, planted slip {1000*max(slide):.3f} mm, "
          f"clearance {1000*min(support):.2f} to {1000*max(support):.2f} mm")


def read(path, hz, first, ticks):
    with (path/"guest.csv").open() as stream:
        rows = list(csv.DictReader(stream))
    with (path/"frames.csv").open() as stream:
        frames = list(csv.DictReader(stream))
    if len(rows)*60 != ticks*hz or len(rows) != len(frames):
        raise ValueError(f"Incomplete map desk scene in {path}")
    eyes = set()
    for i, (row, frame) in enumerate(zip(rows, frames)):
        if (int(row.pop("frame")) != i or int(row["tick"]) != first + i*60//hz or
                row["tick"] != frame["tick"] or not all(math.isfinite(float(v)) for v in row.values())):
            raise ValueError(f"Invalid joint trace in {path}, frame {i}")
        eyes.add(joint(frame, "eye"))
    if len(eyes) != 1:
        raise ValueError(f"Camera drifted in {path}")
    return rows, eyes.pop()


def check_clean(root, marker, view):
    normal, = (root/view).glob(f"stride-{marker}-60Hz.*")
    clean, = (root/"clean").glob(f"stride-{marker}-60Hz.*")
    if (normal/"guest.csv").read_bytes() != (clean/"guest.csv").read_bytes():
        raise ValueError(f"HUD changed the character at {marker}")
    fields = ("tick", "phase", "page", "area", "pose", "x", "z", "eye_x", "eye_y", "eye_z",
              "yaw", "pitch", "plants", "precipitation", "moving", "town", "close", "horizon",
              "actors", "shadow_triangles", "character", "tool", "form")
    with (normal/"frames.csv").open() as a, (clean/"frames.csv").open() as b:
        for left, right in zip(csv.DictReader(a), csv.DictReader(b), strict=True):
            if (any(left[k] != right[k] for k in fields) or
                    int(right["triangles"]) >= int(left["triangles"])):
                raise ValueError(f"Unexpected change in scene-only replay at tick {left['tick']}")


def check(root):
    for marker, first, ticks, habit in CLIPS:
        reference, eyes = {}, set()
        for view in VIEWS:
            print(marker, view)
            paths = []
            for hz in RATES:
                path, = (root/view).glob(f"stride-{marker}-{hz}Hz.*")
                paths.append(path)
            if not compare(paths[1], paths[2], hz30=paths[0], continuous=True):
                raise ValueError(f"State or raw pixels changed with rate in {view}")
            traces = {}
            for hz, path in zip(RATES, paths):
                rows, eye = read(path, hz, first, ticks)
                traces[hz] = rows
                if hz == 60:
                    if eye in eyes:
                        raise ValueError(f"Repeated camera at {view}")
                    eyes.add(eye)
                if hz not in reference:
                    mechanics(rows, hz, habit)
                    reference[hz] = rows
                elif rows != reference[hz]:
                    raise ValueError(f"Camera changed the pose at {hz} Hz in {path}")
            if traces[30] != traces[60][::2] or traces[60] != traces[120][1::2]:
                raise ValueError(f"Display cadence changed the pose at {marker} in {view}")
        check_clean(root, marker, "left" if habit == 1 else "front")
    print("PASS the mapmaker's reach, greeting, planted turns and recovery at all three rates")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: guest_motion.py motion-suite-directory")
    check(Path(sys.argv[1]))
