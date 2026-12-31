#!/usr/bin/env python3
"""Verify accepted rail calls in the real High Watch simulator fight."""
import argparse
import csv
from pathlib import Path

# BY_* from rival.h. The cue follows the accepted move on the next frame.
CUT, GUARD, ARROW, SPARK = 1, 2, 3, 4
CALL_CUE = 128


def check(path):
    calls, cues = [], []
    feathers, breaths = [], []
    previous = 0
    with path.open(newline="") as stream:
        for row in csv.DictReader(stream):
            if not all(row.values()):
                continue
            move = int(row["tick_call"])
            if move and move != previous:
                calls.append(move)
            if int(row["touch_cues"]) & CALL_CUE:
                cues.append(move or previous)
            previous = move
            if int(row["tick_feathers"]) >= 0:
                feathers.append(int(row["tick_feathers"]))
                breaths.append(int(row["tick_breaths"]))
    if calls != [GUARD, SPARK, ARROW, CUT] or cues != calls:
        raise ValueError(f"{path.name} accepted {calls} with feedback for {cues}")
    if not feathers or max(feathers) != 6 or max(breaths) != 3 or min(breaths) >= 3:
        raise ValueError(f"{path.name} missing opening or Captain's response")
    print(f"PASS Tick accepted Guard, Spark, Arrow and Cut in order, {len(cues)} confirmed cues, "
          f"{len(feathers)} frames at the rail, {min(feathers)} feathers remaining.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    args = cli.parse_args()
    paths = list(args.directory.glob("trace-testCallForTick-*.csv"))
    if len(paths) != 1:
        raise SystemExit(f"Expected one rail fight, found {len(paths)}")
    check(paths[0])
