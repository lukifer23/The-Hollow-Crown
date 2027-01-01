"""Check world-space contacts, gait and body articulation on the earned wolf routes."""
import csv
import math
import sys
from collections import defaultdict
from pathlib import Path

from motion import compare


def point(row, part):
    return tuple(row[part+"_"+axis] for axis in "xyz")


def angle(a, b, c):
    cosine = sum((x-y)*(z-y) for x,y,z in zip(a,b,c))/(math.dist(a,b)*math.dist(b,c))
    return math.degrees(math.acos(max(-1,min(1,cosine))))


def inspect(rows, frames, hz, actor, mobile, *, mesh=(2354,6002), air_ticks=12):
    size = rows[0]["scale"]
    peak = slide = 0
    held, steps = [0]*4, [0]*4
    last = None
    airborne = 0
    for row in rows:
        where = f"wolf {actor} at {int(row['tick'])}, {hz} Hz"
        index = int(row["frame"])
        frame = frames[index]
        if (row["scale"]!=size or size<=0 or row["triangles"] not in mesh or
                any(not math.isfinite(v) for v in row.values()) or
                any(row[k]!=int(frame[k]) for k in ("tick","page"))):
            raise ValueError(f"Invalid wolf sample, {where}")
        # A hit flash can lighten the original warning color.
        crest = int(row["crest"])
        hot = (crest >> 16)>=248 and ((crest >> 8)&255)>(crest&255) and (crest&255)<150
        if hot!=bool(row["windup"]):
            raise ValueError(f"Attack crest out of sync, {where}")
        if (row["chin_y"]-row["chin_floor"]<.065*size or
                row["tail_y"]-row["tail_floor"]<.068*size):
            raise ValueError(f"Buried chin or tail, {where}")
        if last and last["frame"]+1!=index:
            last = None  # left the frustum or reloaded
            airborne = 0
        if last:
            moving = math.dist(point(last,"root"),point(row,"root"))>.0001
            interval = 60/hz
            if row["page"]!=last["page"]:
                interval = max(interval,1)
        support = 0
        for i in range(4):
            leg = str(i)
            socket,hip,knee,hock,ankle,pad,toe = [point(row,name+leg) for name in
                                                 ("socket","hip","knee","hock","ankle","pad","toe")]
            lengths = (.355,.393,.1584) if i<2 else (.394,.407,.274)
            if math.dist(socket,hip)>.202*size or any(
                    abs(math.dist(a,b)/size-length)>.00006 for a,b,length in
                    zip((hip,knee,hock),(knee,hock,ankle),lengths)):
                raise ValueError(f"Loose shoulder or changing bone lengths on leg {leg}, {where}")
            flexion, wrist = angle(hip,knee,hock),angle(knee,hock,ankle)
            if not (18<flexion<169 and 54<wrist<180):
                raise ValueError(f"Abnormal bend on leg {leg}, {where}, {flexion:.2f} / {wrist:.2f}")
            on_ground = row["lift"+leg]==0
            if on_ground:
                support += 1
                if abs(pad[1]-row["ground"+leg])>.00002:
                    raise ValueError(f"Floating pad on leg {leg}, {where}")
            if toe[1]-row["toe_floor"+leg]<-.003*size:
                raise ValueError(f"Buried toe on leg {leg}, {where}")
            if not last:
                continue
            knee_step = math.dist(knee,point(last,"knee"+leg))/size/interval
            pad_step = math.dist(pad,point(last,"pad"+leg))/size/interval
            peak = max(peak,knee_step)
            # Cadence scales in body lengths. The pup has to bound
            # down an adult-sized escort lane, including a hill.
            limit = .25 if actor<5 else .57 if actor==5 else .43
            if max(knee_step,pad_step)>limit:
                raise ValueError(f"Sudden step {knee_step:.3f}/{pad_step:.3f} on leg {leg}, {where}")
            if on_ground and not last["lift"+leg]:
                held[i] += int(moving)
                slide = max(slide,pad_step,math.dist(toe,point(last,"toe"+leg))/size)
                if slide>.00006:
                    raise ValueError(f"Sliding pad or toe on leg {leg}, {where}, {slide:.6f}")
            if on_ground and last["lift"+leg]>0:
                steps[i] += 1
        airborne = 0 if support else airborne+1
        if airborne>(0 if actor<5 else math.ceil(air_ticks*hz/60)):
            raise ValueError(f"Lost ground support, {where}")
        last = row
    if mobile and (min(steps)<4 or min(held)<math.floor(10*hz/60)):
        raise ValueError(f"Missing stance or swing on wolf {actor} at {hz} Hz, {held}/{steps}")
    return sum(held),sum(steps),peak


def scene(name, actors):
    expected = {"wolfTrot":{0,1,2,3,4}, "kevinWalks":{0,1,3,4,5},
                "ashWolf":{6,7}, "eastWolf":{12,13}}
    if actors.keys()!=expected[name]:
        raise ValueError(f"Unexpected wolves in {name}, {list(actors)}")
    if name=="wolfTrot":
        mother = actors[0]
        if not all(any(r[k]>.84 for r in mother) for k in ("trot","joy","sit","blink")):
            raise ValueError("Missing Dumpling's trot, greeting, sit or blink.")
        if any(r["awake"] or r["lie"]!=1 for r in actors[4]):
            raise ValueError("Somebody woke Potato.")
        if not any(r["sit"] and r["awake"] for r in actors[3]):
            raise ValueError("Missing the pup watching the road.")
        support = {tuple(i for i in range(4) if r[f"lift{i}"]==0) for r in mother if r["trot"]>.8}
        if not {(0,3),(1,2)}.issubset(support):
            raise ValueError(f"No alternating diagonal support, {support}")
    elif name=="kevinWalks":
        if not any(r["bound"]>.98 for r in actors[5]) or not any(r["sit"]>.94 for r in actors[5]):
            raise ValueError("Kevin never ran or sat down.")
        if not (any(r["awake"]==0 for r in actors[0]) and any(r["awake"]>.98 for r in actors[0])):
            raise ValueError("Dumpling failed to wake.")
    else:
        # One of the east pair is interrupted before contact.
        contacts = {6:1187,7:1246,12:23128}
        for actor,rows in actors.items():
            if not (any(r["windup"]>=36 for r in rows) and
                    any(r["retreat"] and r["bound"]>.85 for r in rows)):
                raise ValueError(f"Missing wind-up or flight from battle on wolf {actor}")
            if actor in contacts and not any(r["wind"]>.93 for r in rows):
                raise ValueError(f"Wolf {actor} lunged without crouching")
            if actor==13 and any(r["wind"]>.07 or r["attacks"] for r in rows):
                raise ValueError("Interrupted wolf finished its crouch or attack")
            lunges = [r for r in rows if r["pounce"]>=13 and not r["retreat"]]
            if actor in contacts:
                if not any(abs(r["tick"]-contacts[actor])<=1 and r["leap"]>.97 and r["attacks"]==1
                           and all(r[f"lift{i}"]>.08 for i in range(4)) for r in lunges):
                    raise ValueError(f"Missed contact on wolf {actor}")
            elif lunges:
                raise ValueError("The interrupted attack reached contact.")


def read(path, name, hz):
    with (path/"frames.csv").open() as f:
        frames = list(csv.DictReader(f))
    actors = defaultdict(list)
    poses = [[] for _ in frames]
    with (path/"wolves.csv").open() as f:
        for raw in csv.DictReader(f):
            at = int(raw["frame"])
            poses[at].append(tuple(v for k,v in raw.items() if k!="frame"))
            actors[int(raw["id"])].append({k:float(v) for k,v in raw.items()})
    scene(name,actors)
    plants = steps = 0
    peak = 0
    for actor,rows in actors.items():
        moving = actor in (1,2) or actor>=5 or (actor==0 and name=="wolfTrot")
        count,landed,knee = inspect(rows,frames,hz,actor,moving)
        plants += count
        steps += landed
        peak = max(peak,knee)
    print(f"{name} at {hz} Hz, {sum(map(len,poses))} poses, {plants} planted intervals, "
          f"{steps} landings, peak knee travel {peak:.3f} per tick at unit scale")
    return poses


def check(name, slow, normal, fast):
    if not compare(normal,fast,hz30=slow):
        raise ValueError("Mismatched raw Metal frames.")
    a,b,c = [read(p,name,hz) for p,hz in zip((slow,normal,fast),(30,60,120))]
    if a!=b[::2] or b!=c[1::2]:
        raise ValueError(f"{name} changed at different presentation rates.")
    print(f"PASS {name} at {len(a)+len(b)} common frames")


if __name__=="__main__":
    check(sys.argv[1],*(Path(arg) for arg in sys.argv[2:]))
