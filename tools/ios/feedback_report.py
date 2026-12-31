#!/usr/bin/env python3
"""Check UIKit haptic requests against real simulator touch journeys."""
import argparse
import csv
from collections import Counter
from pathlib import Path

# Match DFTouchCue in DFGameHost.h.
RUN, SKILL, GEAR, LOWER, BOW, TOLL, ENABLE, SCENE = 1, 2, 4, 8, 16, 32, 64, 256
SCENE_TAPS = ("testTouchVillage", "testBellBoardByTouch", "testCradleHall")


def check(directory):
    for method in ("testWeaponsOutsideCottage", "testSwitchedSides", "testGuardSkills",
                   "testBellMaul", "testThumbLayout", *SCENE_TAPS):
        traces = sorted(directory.glob(f"trace-{method}-*.csv"))
        if not traces:
            continue
        hits = Counter()
        for path in traces:
            last = None
            with path.open(newline="") as stream:
                for row in csv.DictReader(stream):
                    if not all(row.values()):  # a cold relaunch can cut off the last row
                        continue
                    mask = int(row["touch_cues"])
                    for cue in (RUN, SKILL, GEAR, LOWER, BOW, TOLL, ENABLE, SCENE):
                        if mask & cue:
                            hits[cue] += 1
                    # UIKit refreshes after the draw. The next logged frame
                    # can be one or more simulation ticks past the cue.
                    if mask & BOW and not any(r and r["draw_percent"] == "100" and r["form"] == "10"
                                              for r in (last, row)):
                        raise ValueError(f"{path.name} frame {row['frame']} bow cue before full draw")
                    if mask & TOLL and not any(r and r["form"] == "9" and 17 <= 60-int(r["attack"]) < 28
                                               for r in (last, row)):
                        raise ValueError(f"{path.name} frame {row['frame']} outside the maul window")
                    last = row
        if method in ("testWeaponsOutsideCottage", "testSwitchedSides"):
            # One fully held draw slides into Dodge. The next fires.
            passed = hits[BOW] == 2 and hits[LOWER] == 1 and hits[RUN] == 1
        elif method in SCENE_TAPS:
            # In the village, neither holding nor dragging on Orrin counts.
            passed = hits[SCENE] == 1
        elif method == "testGuardSkills":
            passed = hits[SKILL] >= 1
        elif method == "testBellMaul":
            passed = hits[TOLL] == 1 and hits[GEAR] >= 1
        else:
            passed = len(traces) >= 2 and hits == Counter({ENABLE: 1})
        if not passed:
            raise ValueError(f"{method} unexpected feedback requests {dict(hits)}")
        print(f"PASS haptics {method} across {len(traces)} launches, requests {dict(hits)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    check(parser.parse_args().directory)
