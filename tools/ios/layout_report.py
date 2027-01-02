#!/usr/bin/env python3
"""Check control reuse across doors, Metal suspension and audio during editing."""
import argparse
import csv
from pathlib import Path

from profile import read_frames

PAD_CHECK = "10"


def crossings(rows, name):
    if not rows or "grip_builds" not in rows[0]:
        raise ValueError(f"{name} lacks UIKit control counts")
    for i, (before, now) in enumerate(zip(rows, rows[1:]), 1):
        if before["page"] == now["page"] == 2 and before["area"] != now["area"]:
            yield i


def check_grip(rows, i, name, rebuild, *, pause=False):
    # dfHostFrame records the count before UIKit applies pending layouts.
    # Look through five later callbacks. Dot pauses two ticks after the
    # first return from Briar Edge. Stop at the first pause submission so
    # opening play again cannot be charged to crossing the area boundary.
    start, arrival = rows[i-1], rows[i]
    # A slow callback can cover two simulation ticks. If the preceding
    # submission was the first play frame after dialogue, its buttons
    # must already be present when the new area submits. Count that
    # build separately and reject any extra work on either side.
    resumed = i >= 2 and rows[i-2]["page"] != 2
    before = arrival["grip_builds"] - start["grip_builds"]
    if before != int(resumed) or arrival["grip_builds"] < 1:
        raise ValueError(f"{name} expected {int(resumed)} prior builds at {i}, saw {before:g}")
    end = arrival
    for n, row in enumerate(rows[i:i+6], 1):
        if row["frame"] != start["frame"] + n or row["area"] != rows[i]["area"]:
            raise ValueError(f"{name} incomplete crossing at {i}")
        end = row
        if pause and row["page"] == 4:
            break
        if row["page"] != 2:
            raise ValueError(f"{name} unexpected page at {i}")
    if end["frame"] < start["frame"] + 6 and not (pause and end["page"] == 4):
        raise ValueError(f"{name} missing follow-up frames at {i}")
    builds = end["grip_builds"] - arrival["grip_builds"]
    if builds != int(rebuild):
        raise ValueError(f"{name} expected {int(rebuild)} builds at {i}, saw {builds:g}")


def quiet_grip(rows):
    # The four SETTLED_IT transitions in the 75022-command Dot recording.
    # The foe remains visible for STILL_TICKS. A presentation may cover
    # more than one command, or show the same tick twice at 120 Hz.
    settled = {91: 59139, 89: 63343, 88: 68704, 90: 72469}
    folded = set()
    for i in range(1, len(rows)-1):
        before, row = rows[i-1], rows[i]
        area, tick = row["area"], row["journey_tick"]
        if row["page"] != 2 or before["page"] != 2 or area != before["area"]:
            continue
        builds = rows[i+1]["grip_builds"] - row["grip_builds"]
        fold = False
        if area in settled:
            flag = 1 << (21 + int(area) - 88)
            if bool(int(row["second_book"]) & flag) != (tick >= settled[area]):
                raise ValueError(f"Dot settlement mismatch in {area:g} at {tick:g}")
            fold = before["journey_tick"] < settled[area] + 48 <= tick
        if builds != int(fold):
            raise ValueError(f"Dot tick {tick:g} expected {int(fold)} builds in play, saw {builds:g}")
        if fold:
            folded.add(area)
    if folded != settled.keys():
        raise ValueError(f"Dot folded combat shortcuts in {folded}")


def dotsbook(directory):
    if not (directory / "status").read_text().startswith("PASS 75022/75022"):
        raise ValueError("need a complete Dot recording")
    rows = read_frames(directory / "frames.csv")
    changes = list(crossings(rows, "Dot"))
    hollows = {88, 89, 90, 91}
    exits = set()
    armed = 0
    for i in changes:
        first = rows[i]
        area = rows[i-1]["area"]
        armed += first["weapon"] != 0
        # Each exit puts the combat shortcuts back after a settled hollow.
        if area in hollows:
            exits.add(area)
        early_pause = area == 36 and first["area"] == 13 and first["journey_tick"] < 45000
        check_grip(rows, i, f"Dot tick {first['journey_tick']:g}", area in hollows, pause=early_pause)
    if len(changes) != 46 or armed != 34 or exits != hollows:
        raise ValueError(f"Dot crossed {len(changes)} times, {armed} armed, exits {exits}")
    quiet_grip(rows)
    print("PASS Dot kept the grip at 42 crossings, folded attacks after four fades "
          "and restored them at all four exits")


def doors(directory):
    # Each trace uses a real visit. The clock house includes a press held
    # through a crossing, a release and a new tap back inside.
    expected = {"testClockDoor": (0, 63, 0, 63), "testClockExit": (63, 0),
                "testSugarDoor": (0, 58), "testActionInReach": (3, 0, 3),
                "testHandInReach": (3, 0, 3)}
    kept = rebuilt = 0
    for name, route in expected.items():
        files = list(directory.glob(f"trace-{name}-*.csv"))
        if not files and name != "testClockDoor":
            continue
        if len(files) != 1:
            raise ValueError(f"{name} needs one complete visit")
        rows = read_frames(files[0], live=True)
        changes = list(crossings(rows, name))
        visits = tuple((rows[i-1]["area"], rows[i]["area"]) for i in changes)
        if visits != tuple(zip(route, route[1:])):
            raise ValueError(f"{name} expected {route}, saw {visits}")
        for i in changes:
            home = 3 in (rows[i-1]["area"], rows[i]["area"])
            check_grip(rows, i, name, home)
            kept += not home
            rebuilt += home
    print(f"PASS unchanged grip across {kept} doors, Room layout changed at {rebuilt} crossings")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    route = parser.add_mutually_exclusive_group()
    route.add_argument("--doors", action="store_true", help="check clock house control reuse")
    route.add_argument("--dotsbook", action="store_true", help="check a fixed display on Dot's trip")
    args = parser.parse_args()
    if args.dotsbook:
        dotsbook(args.directory)
        return
    if args.doors:
        doors(args.directory)
        return
    covered = []
    peak = 0.
    for path in args.directory.glob("trace-*.csv"):
        with path.open(newline="") as trace:
            rows = [r for r in csv.DictReader(trace) if all(r.values())]
        longest = 0
        for a, b in zip(rows, rows[1:]):
            if a["page"] != PAD_CHECK:
                continue
            peak = max(peak, float(a["draw_ms"]))
            if b["page"] == PAD_CHECK and a["audio_starts"] == b["audio_starts"]:
                # The real mixer keeps delivering PCM between the last Metal
                # submission before the editor and the first after dismissal.
                span = int(b["audio_samples"]) - int(a["audio_samples"])
                longest = max(longest, span)
        if longest >= 22050:
            covered.append(longest / 22050)
    if peak >= 500:
        raise SystemExit(f"Layout page blocked Metal for {peak:.2f} ms")
    if len(covered) < 2:
        raise SystemExit("Missing continuous audio across either layout session")
    print(f"PASS {len(covered)} layout launches, longest editor visit {max(covered):.2f} s "
          f"with continuous queue progression, max layout page draw {peak:.2f} ms")


if __name__ == "__main__":
    main()
