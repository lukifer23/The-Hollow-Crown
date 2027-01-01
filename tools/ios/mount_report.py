"""Verify measured movement after UIKit choices in isolated travel journeys."""
import csv
from itertools import groupby
import math
from pathlib import Path
import sys

from audit import pages


def read(directory, test):
    files = list(directory.glob(f"trace-test{test}-*.csv"))
    if len(files) != 1:
        raise ValueError(f"Expected one recording of test{test}")
    with files[0].open(newline="") as stream:
        # XCTest can terminate the app while it writes the final line.
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(stream) if all(r.values())]
    if not rows or any(a["frame"]+1 != b["frame"] for a,b in zip(rows,rows[1:])):
        raise ValueError("Empty or discontinuous travel trace")
    return rows


def sailback(rows):
    legs = [(route, list(group)) for route, group in groupby(rows, key=lambda f:f["sail_voyage"]) if route]
    if [leg for leg, _ in legs] != [2, 3]:
        raise ValueError("Expected one ascent and one return journey")
    ground = [f for f in rows if f["page"] == pages.index("PLAY")]
    if not ground or not any(f["world_x"] > 391 for f in ground) or abs(ground[-1]["world_x"]-296.95) > .01:
        raise ValueError("Missing a landing on the correct side of the perch")
    first = next(i for i,r in enumerate(rows) if r["page"] == pages.index("WIND_TALE"))
    if any(f["xp"] != ground[0]["xp"] + 40 for f in rows[first:]):
        raise ValueError("The whistle must reward the traveler exactly once, before departure")
    for route, leg in legs:
        if (leg[-1]["sail_tick"] >= 659 or
                any(b["sail_tick"]-a["sail_tick"] != b["ticks"] for a,b in zip(leg, leg[1:]))):
            raise ValueError(f"Skipped flight time or missing early landing on {route}")
    up = legs[0][1]
    turn = max(abs(f["sail_glance"]) for f in up)
    pitch = max(abs(f["sail_tilt"]) for f in up)
    if turn < .15 or pitch < .02 or not any(f["sail_centering"] for f in up):
        raise ValueError("The camera drag or Center did not reach the simulation")
    if abs(up[-1]["sail_glance"])+abs(up[-1]["sail_tilt"]) > .0001:
        raise ValueError("Center did not complete")
    print(f"PASS both sailback landings and one reward, panned {math.degrees(turn):.1f} degrees, "
          f"tilted {math.degrees(pitch):.1f} degrees and centered")


def rowan(rows, right):
    play = [r for r in rows if r["page"] == pages.index("PLAY")]
    def phase(r):
        return "call" if r["whistle"] else "ride" if r["riding"] else "foot"
    groups = [(state, list(group)) for state, group in groupby(play, key=phase)]
    if [s for s,_ in groups] != ["foot", "call", "ride", "foot", "call", "ride", "foot"]:
        raise ValueError("Expected exactly two whistles and two rides")
    if any(r["dodge"] or r["guard"] or r["attack"] for r in play):
        raise ValueError("An orchard gesture escaped into combat")
    if any(bool(r["right_stick"]) != right for _,g in groups[1:] for r in g):
        raise ValueError("The riding controls changed grip")
    distance = []
    for index in (1, 4):
        before = groups[index-1][1][-1]
        call, ride = groups[index][1], groups[index+1][1]
        if any(b["whistle"]-a["whistle"] != b["ticks"] for a,b in zip([before]+call, call)):
            raise ValueError("Whistle dropped a tick or restarted")
        if call[-1]["whistle"] + ride[0]["ticks"] < 25 or call[-1]["whistle"] >= 25:
            raise ValueError("Mounted before the whistle was complete")
        if any(abs(r["heading"] - before["heading"]) > .0002 for r in call + ride[:1]):
            raise ValueError("Whistling moved the camera")
        if any(r["riding"] != 1 for r in ride):
            raise ValueError("Started the timed circuit instead of calling Rowan")
        travel = math.hypot(ride[-1]["world_x"] - ride[0]["world_x"], ride[-1]["world_z"] - ride[0]["world_z"])
        if travel < 3 or max(r["speed"] for r in ride) < 11 or ride[-1]["speed"] > .2:
            raise ValueError(f"Ride {index//3 + 1} did not gallop and stop")
        distance.append(travel)
    jump = max(r["travel_y"] for r in groups[2][1])
    if jump < .3 or any(r["travel_y"] for r in groups[3][1]):
        raise ValueError("Missing jump or early dismount")
    print(f"PASS Rowan tap and slide, two whistles, stick {distance[0]:.2f} m, "
          f"Gallop drag {distance[1]:.2f} m, jump {jump:.2f} m, two clean dismounts")


if __name__ == "__main__":
    if len(sys.argv)==2:
        sailback(read(Path(sys.argv[1]), "Sailback"))
    elif len(sys.argv)==3 and sys.argv[2]=="--rowan":
        rowan(read(Path(sys.argv[1]), "Rowan"), False)
    elif len(sys.argv)==3 and sys.argv[2]=="--right-rein":
        rowan(read(Path(sys.argv[1]), "RightRein"), True)
    else:
        sys.exit("Usage: mount_report.py trace-directory [--rowan|--right-rein]")
