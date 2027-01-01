"""Trace the road guardian, the interrupted maul fight and the clockwork lane."""
import csv
import math
import sys
from pathlib import Path

from motion import compare
from wolf_motion import inspect, point


def check_bite(rows, frames):
    bites = [r for r in rows if r["pounce"] == 14]
    if [(r["tick"], r["attacks"]) for r in bites] != [(3534, 1), (3632, 2)]:
        raise ValueError("Missing the guarded bite or the sidestep")

    def gap(r):
        f = frames[int(r["frame"])]
        if f["character"] != "1" or float(f["guard"]) < .99:
            raise ValueError("The traveler did not raise the shield")
        nose = point(r, "nose")
        hand = tuple(float(v) for v in point(f, "left"))
        along = ((hand[0]-nose[0])*math.sin(r["yaw"]) +
                 (hand[2]-nose[2])*math.cos(r["yaw"]))
        return along, abs(hand[1]-nose[1])

    for r in bites:
        windup = rows[int(r["frame"])-9]
        if not (windup["windup"] == 9 and windup["wind"] > .95 and not windup["jaw_closed"]
                and r["jaw_closed"] == r["leap"] == 1 and min(r[f"lift{i}"] for i in range(4)) > .1):
            raise ValueError(f"Jaw, stance or push-off missed contact at {r['tick']}")
    distance, height = gap(bites[0])
    if not (-.02 < distance < .16 and height < .12 and
            gap(rows[int(bites[0]["frame"])-9])[0]-distance > .22 and gap(bites[1])[0] > .75):
        raise ValueError(f"Incorrect bite reach relative to the shield hand, {distance} / {height}")


def check_maul(rows):
    if any(r["attacks"] or r["pounce"] or r["jaw_closed"] > .25 for r in rows):
        raise ValueError("The interrupted bite landed")
    before, struck = rows[119:121]
    if not (before["windup"] == 4 and struck["retreat"] == 48 and struck["tick"] == 3222 and
            not struck["windup"] and before["lift0"] > .1 and struck["lift0"] > .07 and
            rows[127]["lift0"] == 0):
        raise ValueError("The maul failed to cancel the warning or snapped the front paw")
    if not (20 <= max(r["sparks"] for r in rows) <= 60 and
            not any(r["sparks"] for r in rows[:127]) and not rows[-1]["sparks"]):
        raise ValueError("Missing, excessive or mistimed defeat sparks")
    turn = [abs(math.remainder(b["yaw"]-a["yaw"], math.tau)) for a, b in zip(rows, rows[1:])]
    if max(turn) > .168 or sum(turn[28:55]) < 2:
        raise ValueError("Missing or discontinuous turn toward the player")


def check_rush(rows):
    if not (rows[20]["windup"] == 47 and rows[66]["windup"] == 1 and rows[66]["fold"] == 1 and
            rows[67]["rush"] == 34 and rows[81]["fold"] == 0 and rows[94]["rush"] == 7 and
            rows[95]["stun"] == 60 and rows[95]["rush"] == 0 and rows[95]["impact"] > .2 and
            rows[102]["spring"] == 0 and rows[115]["impact"] == 0):
        raise ValueError("Clockwork drive or recoil out of sync")
    for i in range(4):
        lifted = [j for j,r in enumerate(rows) if r[f"lift{i}"] > 0]
        if lifted != list(range(62+i, 99+i)):
            raise ValueError(f"Bolt lost the staggered takeoff or landing on leg {i}")
    for a, b in zip(rows, rows[1:]):
        turn = math.remainder(b["key_angle"]-a["key_angle"], math.tau)
        target = .439 if b["rush"] else -.095 if b["windup"] else 0 if b["stun"] else .031
        if abs(turn-target) > .00002:
            raise ValueError(f"Loose winding key at {b['tick']}")


def read(path, name, hz):
    with (path/"frames.csv").open() as source:
        frames = list(csv.DictReader(source))
    with (path/"wolves.csv").open() as source:
        rows = [{k:float(v) for k,v in raw.items()} for raw in csv.DictReader(source)]
    toy = name == "lane"
    actor, mesh = (19, (3959,7962)) if toy else (18, (3268,5920))
    # The foundry pilot continues through a title cut after the hound dissolves.
    ticks = {"houndBite":302, "hunt":168, "lane":154}[name]
    if len(rows) != ticks*hz//60 or any(r["id"] != actor or r["frame"] != i for i,r in enumerate(rows)):
        raise ValueError(f"Missing or duplicated hound in {name} at {hz} Hz")
    plants, steps, knee = inspect(rows, frames, hz, actor, name == "houndBite",
                                  mesh=mesh, air_ticks=44 if toy else 12)
    if hz == 60:
        if name == "hunt":
            check_maul(rows)
        elif toy:
            check_rush(rows)
        else:
            check_bite(rows, frames)
    print(f"{name} at {hz} Hz, {len(rows)} poses, {plants} moving stance intervals, "
          f"{steps} landings, peak knee travel {knee:.3f} per tick at unit scale")
    return [{k:v for k,v in row.items() if k != "frame"} for row in rows]


def check(name, slow, normal, fast):
    if not compare(normal, fast, hz30=slow):
        raise ValueError(f"Different Metal replay at a shared tick in {name}")
    a, b, c = (read(p, name, hz) for p,hz in zip((slow,normal,fast), (30,60,120)))
    if a != b[::2] or b != c[1::2]:
        raise ValueError(f"Different joint, warning or attack at a shared tick in {name}")
    print(f"PASS {name}, {len(a)+len(b)} common hound poses")


if __name__ == "__main__":
    check(sys.argv[1], *(Path(arg) for arg in sys.argv[2:]))
