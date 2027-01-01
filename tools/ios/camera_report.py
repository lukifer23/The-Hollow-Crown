#!/usr/bin/env python3
"""Check actual travel-stick direction, camera response and release in the simulator."""
import argparse
import csv
import math
from pathlib import Path


def delta(a, b):
    return math.remainder(b["heading"] - a["heading"], math.tau)


def seconds(frames):
    return sum(f["dt_ms"] for f in frames) / 1000


def gestures(path):
    with path.open(newline="") as f:
        run = []
        for r in csv.DictReader(f):
            if not all(r.values()):
                continue  # the process can stop during the last sample
            row = {k: float(v) for k, v in r.items()}
            if row["page"] == 2 and math.hypot(row["stick_x"], row["stick_z"]) > .18:
                run.append(row)
            elif run:
                yield run
                run = []
        if run:
            yield run


def check(frames, expected):
    if seconds(frames) < 1:
        raise ValueError("Missing sustained touch")
    steps = [delta(a, b) for a, b in zip(frames, frames[1:])]
    angle = math.degrees(sum(steps))
    if abs(angle-expected) > (5 if expected else .25):
        raise ValueError(f"Expected {expected} degrees, got {angle:.2f}")
    peak = max(abs(step) / max(1, f["ticks"]) for step, f in zip(steps, frames[1:]))
    if peak > .049:
        raise ValueError(f"Camera moved {peak:.4f} radians per step")
    if sum(map(abs, steps)) - abs(sum(steps)) > .03:
        raise ValueError("Camera reversed direction during a fixed hold")
    if any(r["guard"] or r["attack"] or r["dodge"] for r in frames):
        raise ValueError("Steering touched a combat action")
    last = frames[-1]
    rest = [r for r in frames if last["frame"]-r["frame"] <= 11]
    if any(abs(delta(r, last)) > .014 for r in rest):
        raise ValueError("The camera kept turning at the end of a fixed hold")
    print(f"PASS {seconds(frames):.2f} s, turn {angle:.2f} degrees, "
          f"peak {math.degrees(peak):.2f} degrees/tick, speed {max(r['speed'] for r in frames):.2f} m/s")


def check_look(paths):
    for path in paths:
        with path.open(newline="") as f:
            survey = []
            for r in csv.DictReader(f):
                if not all(r.values()) or r["page"] != "2" or r["camera_follow"] != "0":
                    continue
                row = {k: float(v) for k, v in r.items()}
                if int(row["touch_cues"]) & 512:
                    survey.append([])
                if survey:
                    survey[-1].append(row)
        if not survey:
            continue
        if len(survey) != 3:
            raise ValueError("Expected three deliberate center holds")
        for i, frames in enumerate(survey):
            if max(r["speed"] for r in frames) > .03:
                raise ValueError("A look gesture moved the traveler")
            if any(abs(r["stick_x"]) + abs(r["stick_z"]) > .01 for r in frames):
                raise ValueError("A look gesture also sent a movement vector")
            turn = sum(delta(a, b) for a, b in zip(frames, frames[1:]))
            tilt = frames[-1]["aim_pitch"] - frames[0]["aim_pitch"]
            if i < 2 and (tilt * (-1 if not i else 1) < .10 or abs(turn) > .01):
                raise ValueError(f"Expected pure vertical look, got {turn}, {tilt}")
            if i == 2 and (turn < .35 or abs(tilt) > .02):
                raise ValueError(f"Expected pure horizontal look, got {turn}, {tilt}")
            print(f"PASS stationary look, turn {math.degrees(turn):.1f}, tilt {math.degrees(tilt):.1f} degrees")
        return
    raise ValueError("The stick never switched to look mode")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    paths = list(cli.parse_args().directory.glob("trace-testOneThumbCamera-*.csv"))
    if len(paths) != 2:
        raise ValueError(f"Expected two launches. Found {len(paths)} traces")
    sequences = sorted(([f for f in gestures(path) if seconds(f) > .25] for path in paths), key=len)
    free, follow = sequences
    if len(free) != 1 or len(follow) != 5:
        raise ValueError(f"Unexpected gesture counts {len(free)}, {len(follow)}")
    if any(r["camera_follow"] for r in free[0]) or not all(r["camera_follow"] for run in follow for r in run):
        raise ValueError("Camera mode did not match the setting")
    if max(r["stick_x"] for r in free[0]) < .9:
        raise ValueError("Free camera needs a full lateral stick")
    check(free[0], 0)
    check_look(paths)
    for frames, expected in zip(follow, (0, 90, -90, 45, 0)):
        check(frames, expected)
    if max(r["speed"] for r in follow[-1]) < 6.8:
        raise ValueError("Stick did not reach sprint after turning")
    print("PASS manual sidestep, cottage retreat, both turns, diagonal and one-thumb sprint")


if __name__ == "__main__":
    main()
