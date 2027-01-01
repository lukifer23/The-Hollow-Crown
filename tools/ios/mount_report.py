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


if __name__ == "__main__":
    if len(sys.argv)!=2:
        sys.exit("Usage: mount_report.py trace-directory")
    sailback(read(Path(sys.argv[1]), "Sailback"))
