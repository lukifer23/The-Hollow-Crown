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
    fastest = slide = 0.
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
                reach = math.dist(hip,ankle)/scale
                cosine = (reach**2-thigh**2-shin**2)/(2*thigh*shin)
                if not -.34 < cosine < .98:
                    raise ValueError(f"Bad knee angle on {name}.")
                bends[side].append(math.acos(cosine))
                low = min(heel[1],toe[1])-center[1]
                if not -.0001 < low < .212*scale:
                    raise ValueError(f"Boot left the floor on {name}.")
                lifts[side] += low > .056*scale
                contacts.append((low < .0001,heel,toe))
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
                for (down,h,t),(was,u,v) in zip(contacts,last[2]):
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
          f"largest planted shift {1000*slide:.3f} mm, peak scaled step {fastest:.4f} m per tick")
