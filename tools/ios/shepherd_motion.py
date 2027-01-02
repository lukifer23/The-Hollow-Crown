"""Check the flint kid's rescue and both crossings from rendered world coordinates."""
import csv
import math
import os
from pathlib import Path
import subprocess
from statistics import median
import sys

from motion import compare, FLIGHT, matching_ticks
from stride_motion import joint


LEGS = {"herdSong": (0, 112), "gather": (1, 420), "liftOff": (2, 653), "rideAlong": (3, 650)}
FIELDS = FLIGHT + ("voyage", "wing_age", "wing_beat", "wing_fold", "glance", "look_tilt")


def anatomy(path, frames, name, hz):
    with (path/"sailback.csv").open() as f:
        trace = list(csv.DictReader(f))
    voyage = LEGS[name][0]
    if len(trace) != len(frames):
        raise ValueError("Missing sailback samples")
    for i, (row, frame) in enumerate(zip(trace, frames)):
        if (row["frame"] != frame["frame"] or row["tick"] != frame["tick"] or
                any(not math.isfinite(float(v)) for v in row.values()) or
                not 0 < int(row["faces"]) <= 10100 or not 0 < int(row["sail_faces"]) <= 3560 or
                not 0 <= float(row["fold"]) <= 1 or (i and not int(frame["changed_pixels"]))):
            raise ValueError(f"Missing, repeated or over-budget animal in {path} at frame {i}")
        age = float(frame["wing_age"]) if voyage else (i+1)*60/hz - (1 if hz==30 else 0)
        if (abs(float(row["age"])-age) > .0001 or
                abs(float(row["fold"])-(float(frame["wing_fold"]) if voyage else 1)) > .00001):
            raise ValueError(f"Wrong fold or pose time at {frame['tick']}")
    if not voyage:
        jaw = [float(r["jaw"]) for r in trace]
        if max(float(r["blink"]) for r in trace) < .91 or max(jaw)-min(jaw) < .058:
            raise ValueError("Whistle lacks a blink or a listening response")
    peak = {}
    for field, count, limit in (("muzzle",1,.41), ("tail",1,.5), ("knee",4,.41),
                                ("foot",4,.41), ("wrist",2,.45), ("elbow",2,.43)):
        for k in range(count):
            key = field+str(k) if count>1 else field
            points = [joint(row,key) for row in trace]
            steps = list(map(math.dist, points, points[1:]))
            speed = max(steps)*hz/60
            if speed > limit or (field in ("muzzle","tail") and min(steps)==0):
                raise ValueError(f"Stalled or jumping {key}, {speed:.5f} m/tick")
            peak[field] = max(peak.get(field,0), speed)
            if field != "foot":
                continue
            weight = [float(row[f"contact{k}"]) for row in trace]
            if max(weight)!=1 or min(weight)!=(0 if voyage else 1):
                raise ValueError(f"Missing {key} contact")
            for i,(row,w) in enumerate(zip(trace,weight)):
                gap = float(row[f"gap{k}"])
                if (not 0<=w<=1 or gap < -.00005 or (w==1 and (gap > .00005 or
                        (i and weight[i-1]==1 and steps[i-1]>.00005)))):
                    raise ValueError(f"Unstable or buried {key} at {row['tick']}")
    if voyage>=2:
        for side in range(2):
            edges = [joint(r,f"clasp{side}") for r in trace]
            tips = [joint(r,f"hem{side}") for r in trace]
            if (min(int(r["splits"]) for r in trace)<1 or
                    abs(edges[0][1]-1.32)>.001 or max(math.dist(edges[0],e) for e in edges)>.0001 or
                    max(math.dist(tips[0],e) for e in tips)<.28 or
                    max(map(math.dist,tips,tips[1:]))*hz/60>.041):
                raise ValueError("Lost cloak attachment or wind response")
    print(f"{hz} Hz {name}, peak travel per tick in m " + ", ".join(f"{k} {v:.4f}" for k,v in peak.items()))
    return trace


def inspect(path, name, hz):
    with (path/"frames.csv").open() as f:
        rows = list(csv.DictReader(f))
    voyage, length = LEGS[name]
    if len(rows) != math.ceil(length * hz / 60) or not set(FIELDS).issubset(rows[0]):
        raise ValueError(f"Incomplete sailback trace in {path}")
    joints = anatomy(path, rows, name, hz)
    if not voyage:
        return joints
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
    return [dict(joint, **{k:row[k] for k in FIELDS}) for joint,row in zip(joints,rows)]


def check_horizon(path):
    # On the descent the valley floor crosses the bottom of the painted
    # peaks. Scan adjacent lines through the mist below the treetops and
    # again at the right shoulder. A missing panorama would also be flat,
    # so keep the snowy caps in a separate upper strip.
    with (path/"frames.csv").open() as f:
        rows = list(csv.DictReader(f))
    first, count = 212, 7
    if len(rows) < first+count:
        raise ValueError("Missing descent samples")
    center = rows[first+count//2]
    if (int(center["tick"]) != 8010 or abs(float(center["eye_y"])-87.25439) > .01
            or abs(float(center["pitch"])-.464832) > .001
            or abs(float(center["yaw"])+1.121903) > .001):
        raise ValueError("Recheck the ridge windows at this camera")
    w, h = 864, 594
    filters = f"select='between(n,{first},{first+count-1})',scale={w}:{h}:flags=area,format=gray"
    frames = subprocess.check_output([
        "ffmpeg", "-nostdin", "-loglevel", "error", "-xerror", "-i", path/"metal.mp4",
        "-vf", filters, "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"])
    if len(frames) != count*w*h:
        raise ValueError("Incomplete ridge sequence")
    floor, slope, caps = [], [], []
    for i in range(count):
        image = frames[i*w*h:(i+1)*w*h]

        def jump(x0, x1, y0, y1):
            return median(max(abs(image[y*w+x]-image[(y+1)*w+x]) for y in range(y0, y1))
                          for x in range(x0, x1))

        floor.append(jump(10, 307, 148, 209))
        slope.append(jump(422, 537, 52, 143))
        band = sorted(image[:w*41])
        caps.append(band[len(band)*19//20]-band[len(band)//20])
    print(f"Valley at 8007–8013, median luma jumps {floor} and {slope}, peaks {caps}")
    if max(floor)>16 or max(slope)>32 or min(caps)<20:
        raise ValueError("Inspect the valley mist, eastern shoulder and snow line at ticks 8007–8013")


def check(name, slow, normal, fast):
    a, b, c = (inspect(path, name, hz) for path, hz in zip((slow, normal, fast), (30, 60, 120)))
    fields = set(a[0])-{"frame"}
    if (not compare(normal, fast, activity="ride", hz30=slow) or
            not matching_ticks(a, b[::2], fields) or not matching_ticks(b, c[1::2], fields)):
        raise ValueError(f"{name} changed with cadence")
    if name == "rideAlong" and os.getenv("REVIEW_QUALITY") in ("2", "3"):
        width = int(os.getenv("REVIEW_WIDTH", "0"))
        height = int(os.getenv("REVIEW_HEIGHT", "0"))
        if width >= 864 and height > 0 and abs(width/height - 864/594) < .003:
            check_horizon(normal)


if __name__ == "__main__":
    if len(sys.argv) != 5 or sys.argv[1] not in LEGS:
        sys.exit("Usage: shepherd_motion.py marker 30Hz-dir 60Hz-dir 120Hz-dir")
    check(sys.argv[1], *(Path(p) for p in sys.argv[2:]))
