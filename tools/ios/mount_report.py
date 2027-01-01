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


def courier(rows):
    """Trace the five approaches, the rejected seal, each reply and the two Gate choices."""
    play, mail = pages.index("PLAY"), pages.index("AIRMAIL")
    ground = [r for r in rows if r["page"] == play and not r["wing_flight"]]
    air = [r for r in rows if r["wing_flight"] == 2]
    if not air or not ground or ground[0]["frame"] >= air[0]["frame"]:
        raise ValueError("Missing launch from the Sanctuary of the Wind")
    if (rows[-1]["page"] != play or rows[-1]["area"] != ground[0]["area"] or
            abs(ground[-1]["world_z"]-59.2) > .01 or any(f["wing_home"] for f in air)):
        raise ValueError("Did not return through South Gate")
    for r in rows:
        if air[0]["frame"] <= r["frame"] <= air[-1]["frame"]:
            if r["page"] not in (play, mail) or r["area"] != air[0]["area"]:
                raise ValueError("Left the flight during a delivery")
    # We take Line up once per leg or pin an address, then hold the stick
    # until Rime brakes. These are the original landing centers in airmail.c.
    stops = [(1,46,21,-25), (2,51,35,43), (0,-49,28,-12), (3,-24,45,62), (4,0,14,-72)]
    moving = [f for f in air if f["ticks"] and f["stick_z"] > .5]
    legs = [list(v) for _,v in groupby(moving, key=lambda f:f["wing_goal"])]
    if [leg[0]["wing_goal"] for leg in legs] != [dest[0] for dest in stops]:
        raise ValueError("Unexpected order of posts")
    for leg, (stop,x,y,z) in zip(legs,stops):
        end = leg[-1]
        if not all(f["wing_guide"] for f in leg) or max(f["wing_speed"] for f in leg) < 10:
            raise ValueError(f"Steering or throttle lost on approach to post {stop}")
        if (math.hypot(end["world_x"]-x,end["world_z"]-z) >= 13 or
                end["wing_altitude"] > y+11 or abs(end["wing_speed"]) > .1):
            raise ValueError(f"Failed to hover in reach of post {stop}")
    journey = [r for r in rows if r["frame"] >= air[0]["frame"]]
    # First bell, listen, pin. Repeat for the next bell. No pin after
    # the third. Light the fire, decline landing, then confirm it.
    windows = [list(group) for page,group in groupby(journey,key=lambda r:r["page"]) if page == mail]
    rewards = (12,0,0,12,0,0,12,0,45,0,0)
    if len(windows) != len(rewards):
        raise ValueError("Missing letter, reply, pin, fire or landing decision")
    xp = journey[0]["xp"]
    for i, (window,reward) in enumerate(zip(windows,rewards)):
        if any(abs(row[k]-window[0][k]) > .001 for row in window for k in ("world_x","world_z")):
            raise ValueError(f"Rime moved during reading {i+1}")
        if window[-1]["xp"] != xp+reward:
            raise ValueError(f"Expected {reward} XP at reading {i+1}")
        xp += reward
    awards = [r["xp"]-p["xp"] for p,r in zip(journey,journey[1:]) if p["xp"] != r["xp"]]
    if awards != [12,12,12,45] or any(r["coins"] != journey[0]["coins"] for r in journey):
        raise ValueError(f"Missing or repeated delivery reward or unexpected trade {awards}")
    print("PASS Sky Courier, three letters, five guided stops, 81 XP once and a landing through South Gate")


def dragon(rows, test):
    right = test == "RightWing"
    sea = test == "Rime"
    groups = [(k,list(v)) for k,v in groupby(rows,key=lambda f:f["wing_flight"]) if k]
    if [k for k,_ in groups] != ([2,2,2] if sea else [1]):
        raise ValueError("Unexpected flight interruption or missing pause")
    if sea:
        for i, expected in enumerate((("PAUSE","HELP","PAUSE"),("AIRMAIL",))):
            start, end = groups[i][1][-1], groups[i+1][1][0]
            menus = [int(r["page"]) for r in rows if start["frame"] < r["frame"] < end["frame"]]
            if [k for k,_ in groupby(menus)] != [pages.index(n) for n in expected]:
                raise ValueError(f"Missing Rime reading sequence {expected}")
            if any(abs(end[k]-start[k])>.001 for k in ("wing_altitude","wing_goal","world_x","world_z")):
                raise ValueError("The dragon moved while reading")
    air = [f for f in groups[-1][1] if f["ticks"]]
    if not air or any(r["right_stick"] != right for r in air):
        raise ValueError("Wrong grip on takeoff")
    ground = [f for f in rows if f["page"] == pages.index("PLAY") and not f["wing_flight"]]
    if not ground or rows[-1]["page"] != pages.index("PLAY") or rows[-1]["area"] != ground[0]["area"]:
        raise ValueError("Expected a landing at the original stop")
    courses = [list(v) for _,v in groupby(air,key=lambda r:r["wing_goal"])]
    if sum(r["wing_next"] for r in rows)!=1 or any(r["wing_previous"] for r in rows):
        raise ValueError("Expected exactly one Next tap and no other direction commands")
    goals = [leg[0]["wing_goal"] for leg in courses]
    if goals != ([1,2] if sea else [0,1,0]) or not any(r["wing_guide"] for r in courses[1]):
        raise ValueError(f"Unexpected route or missing guidance {goals}")
    if not sea:
        # Helping the hedgehogs at the blanket returns the pin to the
        # geese automatically. Only a real pickup may end the guided leg.
        first = courses[2][0]
        if (any(r["wing_labels"] for r in courses[0]+courses[1]) or
                max(r["wing_steady"] for r in courses[1])<78 or
                first["xp"] != air[0]["xp"]+20 or
                any(r["wing_labels"] != 2 or r["xp"] != first["xp"] or r["wing_guide"]
                    for r in courses[2]) or
                ground[-1]["wing_labels"]!=2 or ground[-1]["xp"] != first["xp"]):
            raise ValueError("Expected one Rain label and 20 XP through landing")
    manual = courses[0]
    if any(r["wing_loop"] or r["wing_flap"] or r["wing_home"] or r["wing_guide"] for r in manual):
        raise ValueError("A drag fired a separate action")
    pushes = [list(v) for fast,v in groupby(air,key=lambda f:f["wing_boost"]) if fast]
    if len(pushes)!=1 or any(f["stick_z"]<.4 for f in pushes[0]):
        raise ValueError("Boost must engage only on a forward push")
    fast = pushes[0]
    speed = max(f["wing_speed"] for f in fast)
    sign = -1 if right else 1
    bank = max(-sign*f["wing_bank"] for f in fast)
    look = max(sign*f["wing_orbit"] for f in manual)
    if speed < (15 if sea else 16 if right else 18) or bank < .08 or look < .12:
        raise ValueError(f"Missing boost, bank or look ({speed}, {bank}, {look})")
    brakes = [f for f in manual if f["frame"]>fast[-1]["frame"] and f["stick_z"]<-.7]
    if not brakes or min(f["wing_speed"] for f in brakes) > (-2 if sea else 1):
        raise ValueError("Did not brake with the stick")
    slides = [(k,list(v)) for k,v in groupby(manual,key=lambda r:r["wing_lift"])]
    if [k for k,_ in slides] != [0, 1, -1, 0, -1, 0]:
        raise ValueError("Altitude reversal lost contact, oscillated or stuck")
    rise = slides[1][1]
    dive = slides[2][1]
    gained = rise[-1]["wing_altitude"] - rise[0]["wing_altitude"]
    lost = max(r["wing_altitude"] for r in dive) - dive[-1]["wing_altitude"]
    if gained < 2 or lost < 1 or sum(r["ticks"] for r in slides[-1][1])<12:
        raise ValueError("Altitude slide did not move in both directions and release")
    if sea:
        if max(f["wing_home"] for f in air)<54 or abs(ground[-1]["world_z"]-59.2)>.01:
            raise ValueError("Rime did not complete the journey home")
    elif not any(r["wing_loop"] for r in air) or not any(r["wing_flap"] for r in air):
        raise ValueError("Missed Flap or Loop")
    reward = "" if sea else ", Rain collected with 20 XP"
    print(f"PASS {test} boost {speed:.2f} m/s, bank {math.degrees(bank):.1f} degrees, brake, "
          f"rise {gained:.2f} m, dive {lost:.2f} m, one Next tap{reward} and landing")


if __name__ == "__main__":
    if len(sys.argv)==2:
        sailback(read(Path(sys.argv[1]), "Sailback"))
    elif len(sys.argv)==3 and sys.argv[2]=="--rowan":
        rowan(read(Path(sys.argv[1]), "Rowan"), False)
    elif len(sys.argv)==3 and sys.argv[2]=="--right-rein":
        rowan(read(Path(sys.argv[1]), "RightRein"), True)
    elif len(sys.argv)==3 and sys.argv[2]=="SkyCourier":
        courier(read(Path(sys.argv[1]), "SkyCourier"))
    elif len(sys.argv)==3 and sys.argv[2] in ("HopHill", "RightWing", "Rime"):
        dragon(read(Path(sys.argv[1]),sys.argv[2]),sys.argv[2])
    else:
        sys.exit("Usage: mount_report.py trace-directory [--rowan|--right-rein|HopHill|RightWing|Rime|SkyCourier]")
