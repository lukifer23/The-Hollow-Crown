#!/usr/bin/env python3
"""Verify the game actions behind the simulator's field control gestures."""
import argparse
import csv
import math
from pathlib import Path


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

    ready = [r for r in aiming if r["draw_percent"] == 100]
    require(seconds(ready) > .45, "sustained full draw")
    require(not any(r["charged_arrows"] for r in aiming), "held arrows stay nocked")
    before, after = aiming[0], aiming[-1]
    heading = math.degrees(math.remainder(after["heading"]-before["heading"], 2*math.pi))
    pitch = math.degrees(after["aim_pitch"]-before["aim_pitch"])
    require(abs(heading) > 6, f"aiming drag ({heading:.2f} degrees)")
    flight = [r for r in rows if r["charged_arrows"]]
    require(flight and flight[0]["frame"] > after["frame"], "charged shot after lift")
    require(max(r["charged_arrows"] for r in flight) == 1, "one charged arrow")
    if right:
        require(heading > 6 and all(r["right_stick"] for r in aiming), "right stick and left aim area")
        fastest = max(r["speed"] for r in rows)
        require(fastest > 3, "walk from right half")
        final = rows[-1]
        look = math.degrees(math.remainder(final["heading"]-after["heading"], 2*math.pi))
        require(look > 6, "free camera drag on the left")
        print(f"PASS right stick, {fastest:.2f} m/s walk, {seconds(ready):.2f} s full draw, "
              f"aim {heading:+.1f}°, charged release and free look {look:+.1f}°")
        return True
    require(any(r["quick_arrows"] for r in rows), "quick shot")
    require(any(r["staff_shots"] for r in rows), "staff shot")
    require(any(r["dodge"] for r in rows if r["frame"] > after["frame"]), "evade")
    require(any(r["parry"] for r in rows), "parry window")
    guard = seconds(r for r in rows if r["guard"] and r["speed"] > .5)
    fastest = max(r["speed"] for r in rows if not r["dodge"])
    require(guard > .22, f"walking under guard ({guard:.2f} s)")
    require(fastest > 5.6, f"run ({fastest:.2f} m/s)")
    print(f"PASS quick shot, staff, full draw {seconds(ready):.2f} s, aim {heading:+.1f}° "
          f"tilt {pitch:+.1f}°, charged release, dodge, moving guard {guard:.2f} s, "
          f"sprint peak {fastest:.2f} m/s")
    return True


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--right-stick", action="store_true")
    args = parser.parse_args()
    if not any(verify(p, args.right_stick) for p in sorted(args.directory.glob("trace-*.csv"))):
        raise SystemExit("No aimed shot found in simulator traces")
