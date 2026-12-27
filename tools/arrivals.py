"""Read one benchmark per run. Arrival and unfinished work stay visible.

python3 tools/arrivals.py frames.csv[.gz] ...
The command column starts at the first scripted tick. It excludes controller
hardware. Ordering and bounds are included in the three generation stages.
Painting is included in upload time. Peak RSS is the process high water mark.
"""
import argparse
from collections import Counter
import math
from pathlib import Path
from save_report import rows, report


def analyze(path):
    print(path.name)
    phases = {"play": [], "flight": [], "arrival": []}
    print(" frame   from>to     ms  command  save  scene  props  ground   marks   weld  upload  KiB  status")
    work = Counter()
    made = Counter()
    unused = {}
    misses = Counter()
    previous = None
    peak = 0
    longest = slow = 0
    for i, r in enumerate(rows(path)):
        if int(r["frame"]) != i or None in r or None in r.values():
            raise ValueError(f"Incomplete frame {i}")
        if "source_area" not in r:
            raise ValueError("Use a --bench recording from Time in Avarra or later")
        src, dest = int(r["source_area"]), int(r["area"])
        if previous is not None and previous != src:
            raise ValueError(f"Broken area sequence at {i}")
        previous = dest
        ms, cmd = float(r["ms"]), float(r["command_to_swap_ms"])
        if not all(math.isfinite(x) and x >= 0 for x in (ms, cmd)) or cmd > ms + .1:
            raise ValueError(f"Check command timing at {i}")
        slow = slow + 1 if ms > 30 else 0
        longest = max(slow, longest)
        peak = max(peak, int(r["rss_kib"]))
        district = int(r["district"])
        for key in ("evicted_area", "cancelled_area"):
            lost = int(r[key])
            if lost in unused:
                work["unused_ms"] += unused.pop(lost)
        if district >= 0:
            if int(r["district_vertices"]) > int(r["district_corners"]):
                raise ValueError(f"More output than input at {i}")
            if district != dest:
                unused[district] = unused.get(district, 0.) + float(r["stream_ms"])
            if int(r["map_built"]):
                made[district] += 1
            for key in ("district_corners", "district_vertices", "district_sorts",
                        "sort_ms", "paint_ms", "weld_ms", "props_ms", "landmarks_ms", "ground_ms"):
                work[key] += float(r[key])
            # Older recordings lack these columns. Do not present their
            # unmeasured allocation and copy counts as zero.
            if "district_allocs" in r:
                for key in ("district_allocs", "spill_bytes", "paint_bytes", "vertex_bytes"):
                    value = int(r[key])
                    if value < 0:
                        raise ValueError(f"Negative {key} at {i}")
                    work[key] += value
                sent = int(r["paint_bytes"]) + int(r["vertex_bytes"])
                if sent > int(r["upload_bytes"]):
                    raise ValueError(f"District uploads exceed frame total at {i}")
        unused.pop(dest, None)
        miss = int(r["gate_fallback"])
        if miss:
            misses[dest] += 1
        if src != dest and i:
            phases["arrival"].append(ms)
        elif r["phase"] in ("play", "flight"):
            phases[r["phase"]].append(ms)
        if i and src == dest and not miss and ms <= 100 and not int(r["gate_cancel"]):
            continue
        status = ("first" if not i else "finish now" if miss else
                  "cached" if int(r["map_hit"]) else "room" if int(r["room_built"]) else "other")
        if int(r["gate_cancel"]):
            status += " cancel " + r["cancelled_area"]
        stages = ("save_ms", "stream_ms", "props_ms", "ground_ms", "landmarks_ms", "weld_ms", "upload_ms")
        print(f"{i:6}  {src:4}>{dest:<3} {ms:6.1f} {cmd:7.1f}",
              " ".join(f"{float(r[k]):6.2f}" for k in stages), int(r["upload_bytes"]) // 1024, status)
    if previous is None:
        raise ValueError("Empty benchmark")
    print("                       frames   median      p95      p99    worst    >60   >100")
    for name, values in phases.items():
        report(name, values)
    print("Peak KiB", peak, "most successive intervals over 30 ms", longest)
    print("Remote builds", dict(made), "immediate completions", dict(misses))
    print("Preview ms discarded", round(work.pop("unused_ms", 0), 2),
          "still unused at end", round(sum(unused.values()), 2))
    print("District work", {k: round(v, 2) for k, v in work.items()})


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("frames", type=Path, nargs="+")
    for item in cli.parse_args().frames:
        analyze(item)
