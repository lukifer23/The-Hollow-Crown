#!/usr/bin/env python3
"""Verify the game actions behind the simulator's field control gestures."""
import argparse
import csv
import math
from pathlib import Path


def verify_skill(path):
    with path.open(newline="") as f:
        play = [{k: float(v) for k, v in row.items()}
                for row in csv.DictReader(f) if all(row.values()) and
                row["page"] == "2" and row["area"] == "0"]
    # Starweave is form 12. A single release spends the next 56 game
    # ticks in this move, even if UIKit delivers several callbacks together.
    weave = [i for i, r in enumerate(play) if r["form"] == 12]
    if not weave:
        return False
    turns = sum(r["guard"] and (i == 0 or not play[i-1]["guard"]) for i, r in enumerate(play))
    if turns != 2 or not weave[0] or not play[weave[0]-1]["guard"]:
        raise ValueError("Expected a canceled hold followed by a guarded skill")
    if (weave[-1]-weave[0]+1 != len(weave) or play[weave[0]]["attack"] < 51 or
            play[weave[-1]]["attack"] > 6 or any(r["form"] not in (-1, 12) for r in play)):
        raise ValueError("Expected exactly one full Starweave")
    if any(r["speed"] > .5 for r in play):
        raise ValueError("A deliberate skill drag steered the traveler")
    print("PASS canceled guard slide, then one full Starweave with no extra attack or drift")
    return True


def verify(path, right=False):
    with path.open(newline="") as f:
        rows = [{k: float(v) for k, v in row.items()}
                for row in csv.DictReader(f) if all(row.values()) and row["page"] == "2"]
    aiming = [r for r in rows if r["draw_percent"] >= 0]
    if not aiming or bool(aiming[0].get('right_stick')) != right:
        return False

    def require(check, detail):
        if not check:
            raise ValueError(f"{path.name} failed {detail}")

    def seconds(frames):
        return sum(r["dt_ms"] for r in frames) / 1000

    # Draw once to roll, then aim a second arrow and let it fly. Match
    # the release against the live combat log, including the quiet gap
    # between the two drags.
    roll = next((r for r in rows if r["frame"] > aiming[0]["frame"] and r["dodge"]), None)
    require(roll is not None, "dodge from the draw control")
    canceled = [r for r in aiming if r["frame"] < roll["frame"]]
    require(seconds(r for r in canceled if r["draw_percent"] == 100) > .18, "full draw before roll")
    aiming = [r for r in aiming if r["frame"] > roll["frame"]]
    require(aiming, "second draw after roll")
    transition = [r for r in rows if canceled[-1]["frame"] < r["frame"] <= roll["frame"]]
    require(seconds(transition) < .12, "roll on lift")
    quiet = [r for r in rows if canceled[0]["frame"] <= r["frame"] < aiming[0]["frame"]]
    require(not any(r["charged_arrows"] or r["quick_arrows"] for r in quiet), "roll released an arrow")
    print(f"PASS slide from Draw to Dodge, {seconds(transition)*1000:.1f} ms to roll and no arrow")
    ready = [r for r in aiming if r["draw_percent"] == 100]
    require(seconds(ready) > .45, "sustained full draw")
    require(not any(r["charged_arrows"] for r in aiming), "held arrows stay nocked")
    before, after = aiming[0], aiming[-1]
    heading = math.degrees(math.remainder(after["heading"]-before["heading"], 2*math.pi))
    pitch = math.degrees(after["aim_pitch"]-before["aim_pitch"])
    flight = [r for r in rows if r["charged_arrows"]]
    require(flight and flight[0]["frame"] > after["frame"], "charged shot after lift")
    def launches(key):
        return sum(max(0, int(r[key]) - (int(rows[i-1][key]) if i else 0))
                   for i, r in enumerate(rows))

    require(launches("charged_arrows") == 1, "one charged arrow")
    # In the mirrored grip a look gesture used to clip Shoot outside
    # its visible rim. A turning camera alone cannot prove free look.
    require(not any(r["quick_arrows"] or r["form"] == 4 for r in rows
                    if r["frame"] > after["frame"]), "unintended shot after aimed release")
    require(18 < (heading if right else -heading) < 25, f"aiming sweep ({heading:.2f} degrees)")
    require(-10 < pitch < -4, f"aiming tilt ({pitch:.2f} degrees)")
    # Check the ordered walk, pause, extension and release before the
    # dodge or layout change.
    travel = [r for r in rows if r["frame"] > flight[0]["frame"] and not r["dodge"]]
    dash = [r for r in travel if r["speed"] > 6.2]
    require(seconds(dash) >= .40, "sprint from the stick rim")
    before_dash = [r for r in travel if r["frame"] < dash[0]["frame"]]
    # A sprint crosses walking speed for a frame or two. Measure the walk
    # only up to the last full stop, leaving those acceleration frames out.
    stop = max((r["frame"] for r in before_dash if r["speed"] < .2), default=-1)
    walk = [r for r in before_dash if r["frame"] < stop and 4 <= r["speed"] < 5]
    require(seconds(walk) >= .30, "full-speed walk before extension")
    pause = [r for r in before_dash if r["frame"] > walk[-1]["frame"] and r["speed"] < .2]
    require(seconds(pause) >= .10, "stop between stick contacts")
    require(any(r["frame"] > dash[-1]["frame"] and r["speed"] < .2 for r in travel),
            "release after sprint")
    print(f"PASS stick walk {max(r['speed'] for r in walk):.2f} m/s, "
          f"release, sprint {max(r['speed'] for r in dash):.2f} m/s and stop")
    if right:
        require(all(r["right_stick"] for r in aiming), "right stick and left aim area")
        fastest = max(r["speed"] for r in rows)
        require(fastest > 3, "walk from right half")
        final = rows[-1]
        look = math.degrees(math.remainder(final["heading"]-after["heading"], 2*math.pi))
        require(look > 6, "free camera drag on the left")
        print(f"PASS right stick, {fastest:.2f} m/s peak, {seconds(ready):.2f} s full draw, "
              f"aim {heading:+.1f}°, charged release and free look {look:+.1f}°")
        return True
    quick = launches("quick_arrows")
    require(quick >= 2, f"repeat on one hold ({quick} quick arrows)")
    require(any(r["staff_shots"] for r in rows), "staff shot")
    require(any(r["dodge"] for r in rows if r["frame"] > after["frame"]), "evade")
    require(any(r["parry"] for r in rows), "parry window")
    guard = seconds(r for r in rows if r["guard"] and r["speed"] > .5)
    fastest = max(r["speed"] for r in rows if not r["dodge"])
    require(guard > .22, f"walking under guard ({guard:.2f} s)")
    require(fastest > 5.6, f"run ({fastest:.2f} m/s)")
    print(f"PASS {quick} quick shots, staff, full draw {seconds(ready):.2f} s, aim {heading:+.1f}° "
          f"tilt {pitch:+.1f}°, charged release, dodge, moving guard {guard:.2f} s, "
          f"sprint peak {fastest:.2f} m/s")
    return True


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--right-stick", action="store_true")
    parser.add_argument("--skill", action="store_true")
    args = parser.parse_args()
    if args.skill:
        if not any(verify_skill(p) for p in sorted(args.directory.glob("trace-*.csv"))):
            raise SystemExit("No Starweave in simulator traces")
    elif not any(verify(p, args.right_stick) for p in sorted(args.directory.glob("trace-*.csv"))):
        raise SystemExit("No aimed shot found in simulator traces")
