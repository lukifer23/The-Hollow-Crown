"""Check actual submitted joints for the three sentinels and Undertow."""
import csv
import math
from collections import defaultdict


def march_motion(path, frames, hz):
    def point(row, name):
        return tuple(float(row[name+"_"+axis]) for axis in "xyz")

    people = defaultdict(list)
    for frame in frames:
        frame["march"] = {}
    with (path/"actors.csv").open() as stream:
        for row in csv.DictReader(stream):
            if row["kind"] == "wisp" or not int(row["triangles"]) or int(row["fading"]):
                continue
            i, actor = int(row["frame"]), int(row["id"])
            if not 0 <= i < len(frames) or frames[i]["tick"] != row["tick"] or actor in frames[i]["march"]:
                raise ValueError("Unmatched or duplicate boot trace.")
            frames[i]["march"][actor] = tuple(v for k, v in row.items() if k != "frame")
            people[actor].append(row)
    if set(people) != {22, 23, 24, 28}:
        raise ValueError("Missing a sentinel or the captain in the march.")

    planted = travel = 0
    fastest = slide = spin = 0.
    for actor, group in people.items():
        last = None
        bends = [[], []]
        lifts = [0, 0]
        walking = 0
        for row in group:
            name = f"{row['kind']} {actor} at {row['tick']}"
            scale = float(row["scale"])
            center = point(row, "at")
            if scale != (1.42 if actor == 28 else 1.):
                raise ValueError(f"Unexpected scale for {name}.")
            right = tuple(b-a for a, b in zip(point(row,"hip0"),point(row,"hip1")))
            if not .397 < math.hypot(*right)/scale < .399:
                raise ValueError(f"Pelvis split on {name}.")
            for which in ("ankle", "knee"):
                gap = sum((b-a)*v for a, b, v in zip(point(row,which+"0"),point(row,which+"1"),right))
                if not gap/math.hypot(*right)/scale > .26:
                    raise ValueError(f"Crossed {which}s on {name}.")
            contacts = []
            for side in (0,1):
                shoulder = point(row, "shoulder"+str(side))
                elbow = point(row, "elbow"+str(side))
                wrist = point(row, "hand" if side else "grip")
                upper = math.dist(shoulder, elbow)/scale
                lower = math.dist(elbow, wrist)/scale
                if not (abs(upper-.445)<.001 and abs(lower-.435)<.001 and
                        .28 < math.dist(shoulder, wrist)/scale < .872):
                    raise ValueError(f"Broken arm on {name}.")
                hip,knee,ankle,heel,toe = (point(row,part+str(side)) for part in
                                          ("hip","knee","ankle","heel","toe"))
                thigh,shin = math.dist(hip,knee)/scale,math.dist(knee,ankle)/scale
                if not (abs(thigh-.449)<.001 and abs(shin-.423)<.001 and
                        abs(math.dist(heel,toe)/scale-.494)<.001):
                    raise ValueError(f"Stretched or broken leg on {name}.")
                heading = math.atan2(-right[2],right[0])
                aim = math.atan2(toe[0]-heel[0],toe[2]-heel[2])
                if abs(math.remainder(heading-aim,math.tau)) > 1.15:
                    raise ValueError(f"Twisted boot on {name}.")
                reach = math.dist(hip,ankle)/scale
                cosine = (reach**2-thigh**2-shin**2)/(2*thigh*shin)
                if not -.34 < cosine < .98:
                    raise ValueError(f"Bad knee angle on {name}.")
                bends[side].append(math.acos(cosine))
                low = min(heel[1],toe[1])-center[1]
                if not -.0001 < low < .212*scale:
                    raise ValueError(f"Boot left the floor on {name}.")
                lifts[side] += low > .056*scale
                contacts.append((low < .0001,heel,toe,aim))
            if not any(c[0] for c in contacts):
                raise ValueError(f"Both boots airborne on {name}.")
            i = int(row["frame"])
            if last and last[0]+1 == i:
                moving = math.dist(center,last[1])*hz > .13
                walking += moving
                for joint in ("elbow0","elbow1","knee0","knee1"):
                    change = math.dist(point(row,joint),point(last[3],joint))
                    if change*hz/60 > .232*scale:
                        raise ValueError(f"Discontinuous {joint} on {name}.")
                for (down,h,t,angle),(was,u,v,prior) in zip(contacts,last[2]):
                    rate = abs(math.remainder(angle-prior,math.tau))*hz/60
                    spin = max(spin,rate)
                    if rate > .257:
                        raise ValueError(f"Boot turned {math.degrees(rate):.1f} degrees per tick on {name}.")
                    change = max(math.dist(h,u),math.dist(t,v))
                    fastest = max(fastest,change/scale*hz/60)
                    if down and was:
                        slide = max(slide,change)
                        if change > .0001:
                            raise ValueError(f"Boot slid {change*1000:.2f} mm on {name}.")
                        planted += moving
                    if change*hz/60 > .212*scale:
                        raise ValueError(f"Boot jumped {change:.4f} m on {name}.")
            last = i,center,contacts,row
        travel += walking
        if walking < hz//2 or min(lifts) < hz//12 or min(max(b)-min(b) for b in bends) < .48:
            raise ValueError(f"Missing alternating steps or knee flexion for {actor}.")
    print(f"Watch at {hz} Hz, {travel} moving intervals, {planted} moving contacts, "
          f"largest planted shift {1000*slide:.3f} mm, peak scaled step {fastest:.4f} m per tick, "
          f"peak turn {math.degrees(spin):.1f} degrees per tick")


def compare_profiles(paths):
    """Only the mesh may change when a suit approaches or quality changes."""
    if len(paths) != 4:
        raise ValueError("Supply Low, Balanced, High and Ultra recordings.")
    first = None
    for quality,path in enumerate(paths):
        with (path/"frames.csv").open() as stream:
            frames = list(csv.DictReader(stream))
        if len(frames) != 2288 or int(frames[0]["tick"]) != 55634:
            raise ValueError("Expected the same 60 Hz approach to the captain.")
        march_motion(path,frames,60)
        samples, armors = [], defaultdict(set)
        for frame in frames:
            view = tuple(frame[k] for k in ("tick","x","z","eye_x","eye_y","eye_z","yaw","pitch"))
            samples.append(view)
        with (path/"actors.csv").open() as stream:
            for row in csv.DictReader(stream):
                faces = int(row.pop("triangles"))
                samples.append((bool(faces),*row.values()))
                if not faces or int(row["fading"]):
                    continue
                kind = row["kind"]
                armors[kind].add(faces)
                limit = {"sentinel":1450,"undertow":1800,"wisp":1050}[kind]
                if quality < 2 and faces > limit:
                    raise ValueError(f"Heavy {kind} on light profile at {row['tick']}.")
        for kind in ("sentinel","undertow","wisp"):
            if not armors[kind] or (quality >= 2 and kind != "wisp" and
                                    not min(armors[kind]) < 1800 < max(armors[kind])):
                raise ValueError(f"Missing {kind} or its distance transition on profile {quality}.")
        if first is None:
            first = samples
        if first != samples:
            raise ValueError(f"Changing quality altered the camera, action or pose on profile {quality}.")
    print(f"PASS all four profiles, {len(frames)} common views and "
          f"{len(first)-len(frames)} matching actor samples.")


if __name__ == "__main__":
    import sys
    from pathlib import Path
    compare_profiles([Path(p) for p in sys.argv[1:]])
