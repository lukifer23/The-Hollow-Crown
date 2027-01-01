"""The River Warden on the earned crossing, including the whole padded bout."""
import csv
import math
import sys
from pathlib import Path
from motion import compare


def point(row, prefix):
    return tuple(float(row[prefix+"_"+axis]) for axis in "xyz")


def pad_distance(row):
    """Tip to the borrowed shaft including its cushion, in world metres."""
    tip = point(row,"tip")
    start, end = point(row,"loan"),point(row,"spare")
    line = tuple(y-x for x,y in zip(start,end))
    fraction = sum((t-x)*d for t,x,d in zip(tip,start,line))/sum(d*d for d in line)
    closest = tuple(x+d*max(0,min(1,fraction)) for x,d in zip(start,line))
    return math.dist(tip,closest),fraction


def lesson(rows, hz):
    # The pilot deliberately gets the opening stroke wrong. The exact
    # answer is a game event. The soft landing is a visual nine ticks later.
    strokes = []
    for row in rows:
        if row["page"] != "61":
            continue
        shaft,tip,loan,spare = (point(row,k) for k in ("shaft","tip","loan","spare"))
        if (point(row,"hand1") != shaft or abs(math.dist(shaft,tip)-3.047)>.0001 or
                abs(math.dist(loan,spare)-3.047*.533)>.0001):
            raise ValueError(f"Loose grip or stretching oar at {row['tick']}.")
        if not int(row["land"]):
            continue
        if not strokes or int(row["land"]) > int(strokes[-1][-1]["land"]):
            strokes.append([])
        strokes[-1].append(row)
    if len(strokes) != 8:
        raise ValueError(f"Missing a turn of padded oars at {hz} Hz.")
    for k,(stroke,direction) in enumerate(zip(strokes,(-1,-1,1,0,1,-1,0,1))):
        hit = min(stroke,key=lambda r:abs(float(r["age"])-9))
        guarded = k > 0
        if (int(hit["turn"]) != max(0,k-1) or int(hit["dir"]) != direction or
                int(hit["missed"]) != 1 or bool(int(hit["blocked"])) != guarded or
                int(hit["guard"]) != (direction if guarded else 1) or
                abs(float(hit["age"])-9) > (1 if hz == 30 else 0)):
            raise ValueError(f"Incorrect result on stroke {k} at {hz} Hz.")
        tip = point(stroke[0],"tip")
        if (direction and tip[0]*direction < 2.3) or (not direction and tip[1] < 6.9):
            raise ValueError(f"Unclear windup on stroke {k}.")
        gap,where = pad_distance(hit)
        # A 30 Hz frame can miss the nearest point by one simulation tick.
        if not guarded:
            if gap < 1:
                raise ValueError("A missed stroke visually met the block.")
        elif not (.05 < gap < (.42 if hz==30 else .22) and
                  (.69 < where < 1 if direction else .29 < where < .61)):
            raise ValueError(f"Missed guard {k} at {hz} Hz, gap {gap:.3f}, location {where:.3f}.")
    if not any(int(r["turn"])==6 and int(r["talk"]) for r in rows):
        raise ValueError("Missing the conversation after the seventh block.")


def inspect(path, hz, bout):
    with (path/"warden.csv").open() as fp:
        rows = list(csv.DictReader(fp))
    with (path/"frames.csv").open() as fp:
        frames = list(csv.DictReader(fp))
    if not rows or len(rows)!=len(frames):
        raise ValueError(f"Missing River Warden poses in {path}.")
    last = None
    shift = speed = 0.
    for row,frame in zip(rows,frames):
        name = row["tick"]
        if any(row[k]!=frame[k] for k in ("frame","tick","page")) or not int(row["triangles"]):
            raise ValueError(f"Missing River Warden at {name}.")
        if any(not math.isfinite(float(v)) for v in row.values()):
            raise ValueError(f"Invalid coordinate at {name}.")
        for i in ("0","1"):
            shoulder, elbow, hand = (point(row,k+i) for k in ("shoulder","elbow","hand"))
            if not (abs(math.dist(shoulder,elbow)-1.216)<.0001 and
                    abs(math.dist(elbow,hand)-1.193)<.0001 and
                    1.05 < math.dist(shoulder,hand) < 2.38):
                raise ValueError(f"Dislocated shoulder, elbow or wrist at {name}.")
        cup, rim = point(row,"cup"),point(row,"rim")
        if (abs(math.dist(cup,point(row,"hand0"))-math.hypot(.492,.118,.169))>.0001 or
                abs(math.dist(cup,rim)-.101)>.0001 or abs(cup[1]-rim[1])>.0001):
            raise ValueError(f"Dropped or tilted cup at {name}.")
        if last:
            def step(k):
                return math.dist(point(row,k),point(last,k))*hz/60
            # The two camera cuts pick up and put away both oars.
            if row["page"]==last["page"]:
                repeated = frame["changed_pixels"]=="0"
                if repeated and (hz!=120 or name!=last["tick"] or name!=first):
                    raise ValueError(f"Frozen frame at {name}.")
                shift = max(shift,step("elbow0"),step("elbow1"))
                speed = max(speed,step("tip"))
                if shift>.226 or speed>1.16 or step("hand1")>.25 or step("reed")>.104:
                    raise ValueError(f"Sudden lurch at {name}, elbow {shift:.3f}, tip {speed:.3f}.")
            else:
                first = name
            if step("cup")>.048 or step("lip")>.088:
                raise ValueError(f"Abrupt change of speech or teacup pose at {name}.")
        else:
            first = name
        last = row
    if max(float(r["voice"]) for r in rows)<.8 or min(float(r["eyes"]) for r in rows)>.12:
        raise ValueError("Incomplete greeting or blink.")
    if bout:
        lesson(rows,hz)
    elif not any(int(r["talk"]) and float(r["voice"])>.87 for r in rows):
        raise ValueError("The Warden never spoke.")
    print(f"Warden at {hz} Hz, {len(rows)} poses, peak elbow {shift:.3f} and tip {speed:.3f} m/tick")
    return [tuple(v for k,v in row.items() if k!="frame") for row in rows]


def check(label, slow, normal, fast):
    if not compare(normal,fast,hz30=slow,lit_room=34):
        raise ValueError("Mismatched scene samples.")
    a,b,c = [inspect(path,hz,label=="softBop") for path,hz in zip((slow,normal,fast),(30,60,120))]
    if a!=b[::2] or b!=c[1::2]:
        raise ValueError("The River Warden changed pose with display rate.")
    print(f"PASS {label}, {len(a)+len(b)} identical common character poses.")


if __name__=="__main__":
    check(sys.argv[1],*(Path(p) for p in sys.argv[2:]))
