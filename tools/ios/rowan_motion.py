"""Verify Rowan's world-space gait and rider at shared and intermediate display samples."""
import csv
from itertools import groupby
import math
import os
from pathlib import Path
import sys

from motion import compare, matching_ticks
from stride_motion import joint


TICKS = {"meadowrace": 226, "newbest": 106, "hartJump": 128, "hartbridge": 115,
         "homeward": 215, "westBank": 126, "underTheSun": 350}


def bend(row, k):
    # The prominent backwards hinge is a hock. The rear knee (stifle)
    # is a different joint, forward of it and pivoting from the hip.
    start = f"socket{k}" if k < 2 else f"stifle{k-2}"
    a, b, c = (joint(row, x) for x in (start, f"knee{k}", f"ankle{k}"))
    u, v = math.dist(a, b), math.dist(b, c)
    if not (.305 < u < .575 and .38 < v < .48):
        raise ValueError(f"Collapsed or stretched leg {k} at {row['tick']}")
    cosine = (u*u + v*v - math.dist(a, c)**2) / (2*u*v)
    return math.degrees(math.acos(min(1, max(-1, cosine))))


def check_road(name, frames, rows, hz):
    gates = {int(r["riding"]) for r in rows}
    if name == "meadowrace" and gates != {2, 3, 4} or name == "newbest" and gates != {8, 9, 1}:
        raise ValueError(f"Missing race transition at {name}")
    if name == "hartJump":
        flight = [r for r in rows if float(r["y"]) > .002]
        if (len(flight) < .73*hz or max(float(r["y"]) for r in flight) < 1.7 or
                any(int(r["held"]) for r in flight) or max(float(r["land"]) for r in rows) < 11):
            raise ValueError("Missing launch, suspension or landing")
    if name in ("hartbridge", "westBank"):
        heights = [float(f["eye_y"]) for f in frames if -5.95 < float(f["x"]) < -5.07]
        if len(heights) < 2 or max(heights)-min(heights) > .035:
            raise ValueError("Camera jumped on the old lip of the Bellwater bridge")
    if name in ("homeward", "underTheSun"):
        alley = [f for f in frames if -17 < float(f["x"]) < -6]
        if not alley or min(float(f["arm"]) for f in alley) < 3.25:
            raise ValueError("Hanging sign shortened the mounted camera")
        # The lens can be clear while the sign still cuts through the
        # rider's pack. Use the final coverage of the board and hangers.
        sign = [int(r["sun_sign"]) for f, r in zip(frames, rows)
                if abs(float(f["x"])+9.67) <= 1.2]
        if not sign or any(sign) or not any(0 < int(r["sun_sign"]) < 16 for r in rows):
            raise ValueError("Sun sign crossed the saddle or disappeared without a fade")
        if name == "underTheSun":
            porch = [f for f in alley if abs(float(f["eye_x"])+7) < 1.13]
            if not porch or max(float(f["eye_z"]) for f in porch) > 11.96:
                raise ValueError("Mounted camera caught on the porch")
    if name != "underTheSun":
        return

    def masks(lo, hi):
        return [int(r["held"]) for r in rows if lo < float(r["speed"]) < hi]

    walk, trot, gallop = masks(2, 3), masks(6, 8), masks(12, 13)
    if (not {5, 6, 9, 10}.issubset(walk) or not {0, 6, 9}.issubset(trot) or
            sum(mask in (0, 6, 9) for mask in trot) < len(trot)*.93):
        raise ValueError("Missing four-beat walk or diagonal trot")
    single = [k for k, _ in groupby(gallop) if k in (1, 2, 4, 8)]
    if (0 not in gallop or not any(single[i:i+4] == [4, 8, 2, 1] for i in range(len(single)-3)) or
            any(int(r["held"]) != 15 or float(r["speed"]) for r in rows[-hz//4:])):
        raise ValueError("Missing gallop lead, suspension or settled halt")


def check_rider(rows,name,hz):
    mail = name != "meadowrace"
    quality = int(os.getenv("REVIEW_QUALITY", "2"))
    # The first two profiles move the garment on its joints without
    # extra tessellation. The upper two keep the clasp pinned to ribs.
    splits = (0,0,1,2)[quality]
    peak = 0.
    limits = {"rider_knee":.342, "boot":.341, "grip":.415, "tailcoat":.536}
    for i, row in enumerate(rows):
        def separation(a,b):
            return math.dist(joint(row,a),joint(row,b))
        if int(row["post"]) != mail or int(row["splits"]) != splits:
            raise ValueError(f"Missing riding coat in {name} at {row['tick']}")
        if abs(separation("stud0","stud1")-.612)>.00005:
            raise ValueError("Collar width changed")
        if mail:
            if (abs(separation("seal","scroll")-math.hypot(.212,.201))>.00005 or
                    not .4<separation("waist","seal")<.564):
                raise ValueError(f"Lost or stretched the post at {row['tick']}")
        for k in ("0","1"):
            if (float(row["catch"+k])>.00005 or float(row["heel_gap"+k])>.00005 or
                    abs(separation("rider_knee"+k,"boot"+k)-.326)>.00005 or
                    abs(separation("stirrup"+k,"boot"+k)-math.hypot(.092,.103))>.00005 or
                    separation("hand"+k,"grip"+k)>.00005):
                raise ValueError(f"Broken stirrup, shin or rein {k} at {row['tick']}")
            if (not .29<separation("grip"+k,"stud"+k)<.59 or
                    not .002<float(row["slack"+k])<.075):
                raise ValueError(f"Rein {k} outside its reach at {row['tick']}")
            if math.dist(joint(rows[0],"clasp"+k),joint(row,"clasp"+k))>(.00015 if splits else .038):
                raise ValueError(f"Shifting clasp at {row['tick']}")
            if i:
                for part,limit in limits.items():
                    label=part+k
                    step=math.dist(joint(rows[i-1],label),joint(row,label))
                    if step>limit*60/hz:
                        raise ValueError(f"Abrupt {label} {step:.4f} m at {row['tick']}")
                peak=max(peak,math.dist(joint(rows[i-1],"hem"+k),joint(row,"hem"+k)))
    if peak>.167*60/hz:
        raise ValueError(f"Cloth jerked by {peak:.4f} m in {name} at {hz} Hz")
    for k in ("0","1"):
        # Require the knee to flex independently of the saddle bob.
        lengths=[math.dist(joint(r,"boot"+k),joint(r,"waist")) for r in rows]
        flex=max(lengths)-min(lengths)
        cloth=[math.dist(joint(r,"hem"+k),joint(rows[0],"hem"+k)) for r in rows]
        if flex<.01 or max(cloth)<.03:
            raise ValueError(f"Stiff rider {k} in {name}, {flex:.4f} knee and {max(cloth):.4f} hem")


def check_coat(rows, name):
    # The horn root moves with the skull. Only the bell may swing.
    links = [("pin0", "bell0", .14), ("pin1", "bell1", .14),
             ("dock", "tuft", math.hypot(.066,.21)),
             ("tuft", "tip", math.hypot(.148,.153)),
             ("tip", "tail", math.hypot(.241,.096))]
    for a, b, length in links:
        error = max(abs(math.dist(joint(r,a),joint(r,b))-length) for r in rows)
        if error > .00005:
            raise ValueError(f"Detached {a}/{b} in {name}, {error:.6f} m")
    # A billboard or a rigid rotated tail cannot change these spans.
    for a,b in (("dock","tip"),("tuft","tail"),("ear0","ear1"),("bell0","nose")):
        spans = [math.dist(joint(r,a),joint(r,b)) for r in rows]
        if max(spans)-min(spans) < .002:
            raise ValueError(f"Static {a}/{b} in {name}")


def inspect(name, path, hz):
    with (path/"rowan.csv").open() as f, (path/"frames.csv").open() as g:
        rows, frames = list(csv.DictReader(f)), list(csv.DictReader(g))
    dt = 60/hz
    if len(rows) != math.ceil(TICKS[name]/dt) or len(rows) != len(frames):
        raise ValueError(f"Incomplete recording in {path}")
    peak = dict(foot=0., knee=0., chest=0., waist=0., nose=0., tail=0., eye=0., bend=0., slip=0.)
    pairs, plants = [0]*4, [0]*4
    for i, (row, frame) in enumerate(zip(rows, frames)):
        if (frame["page"] != "2" or not int(row["riding"]) or row["frame"] != frame["frame"] or
                row["tick"] != frame["tick"] or int(row["faces"]) not in (4896, 8698) or
                any(not math.isfinite(float(v)) for v in row.values()) or
                float(row["age"]) != float(frame["pose"]) or
                abs(float(row["age"])-float(rows[0]["age"])-i*dt) > .0001 or
                (i and not int(frame["changed_pixels"]))):
            raise ValueError(f"Missing, static or over-budget pose in {path} frame {i}")
        separation = math.dist(joint(row, "waist"), joint(row, "saddle"))
        if not .13 < separation < .32:
            raise ValueError(f"Rider left saddle at {row['tick']}")
        if i:
            before = rows[i-1]
            for key in ("chest", "waist", "nose", "tail", "eye"):
                a, b = (frames[i-1], frame) if key == "eye" else (before, row)
                step = math.dist(joint(a, key), joint(b, key))
                if key == "chest":
                    # Test the thorax in the moving vertical frame of
                    # the actual jump, including takeoff and touchdown.
                    x, y, z = joint(row, key)
                    step = math.dist(joint(before, key), (x, y-float(row["y"])+float(before["y"]), z))
                peak[key] = max(peak[key], step)
        for k in range(4):
            support = int(row["held"]) & (1 << k)
            height = float(row[f"floor{k}"])
            if (float(row[f"seam{k}"]) > .00005 or float(row[f"gap{k}"]) > .00005 or
                    height < -.002 or (support and abs(height) > .00005)):
                raise ValueError(f"Joint detached or missed ground on leg {k}, frame {i}")
            angle = bend(row, k)
            if not 28 < angle < 169:
                raise ValueError(f"Locked or inverted leg {k}, frame {i}")
            if not i:
                continue
            if support and int(before["held"]) & (1 << k):
                pairs[k] += 1
                for part in ("foot", "toe"):
                    peak["slip"] = max(peak["slip"], math.dist(joint(before, part+str(k)),
                                                              joint(row, part+str(k))))
            elif support:
                plants[k] += 1
            for key in ("foot", "knee"):
                peak[key] = max(peak[key], math.dist(joint(before, key+str(k)), joint(row, key+str(k))))
            peak["bend"] = max(peak["bend"], abs(angle-bend(before, k)))
    if min(pairs) < 1 or min(plants) < 2 or peak["slip"] > .00005:
        raise ValueError(f"Missing repeated contact or sliding sole in {path}, {pairs}, {plants}, {peak}")
    for key, limit in dict(foot=.5, knee=.47, chest=.242, waist=.305, nose=.635,
                           eye=.39, tail=.48, bend=39).items():
        if peak[key] > limit*dt:
            raise ValueError(f"{key} jumped at {hz} Hz in {name}, {peak[key]}")
    check_coat(rows, name)
    check_rider(rows, name, hz)
    check_road(name, frames, rows, hz)
    print(f"{hz} Hz {name}, {len(rows)} frames, {sum(pairs)} planted intervals, "
          + ", ".join(f"{k} {v:.6f}" for k, v in peak.items()))
    return rows


def check(name, slow, normal, fast):
    a, b, c = (inspect(name, path, hz) for path, hz in zip((slow, normal, fast), (30, 60, 120)))
    keys = set(a[0])-{"frame"}
    if (not compare(normal, fast, activity="ride", hz30=slow) or
            not matching_ticks(a, b[::2], keys) or not matching_ticks(b, c[1::2], keys)):
        raise ValueError(f"{name} changed with cadence")


if __name__ == "__main__":
    if len(sys.argv) != 5 or sys.argv[1] not in TICKS:
        sys.exit("Usage: rowan_motion.py marker 30Hz-dir 60Hz-dir 120Hz-dir")
    check(sys.argv[1], *(Path(p) for p in sys.argv[2:]))
