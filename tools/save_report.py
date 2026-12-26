"""Join saveprobe events with the matching production-format frame CSV.

python3 tools/save_report.py frames.csv[.gz] [saves.csv[.gz]]
Both inputs use the same trace, profile and run. Durations are milliseconds.
"""
import argparse
from collections import Counter, defaultdict
import csv
import gzip
import math
from pathlib import Path


def rows(path):
    opener = gzip.open if path.suffix == ".gz" else open
    with opener(path, "rt", newline="") as stream:
        yield from csv.DictReader(stream)


def report(name, values):
    x = sorted(values)
    n = len(x)
    if not n:
        return
    show = lambda p: f"{x[int(n * p)]:8.3f}" if n * (1 - p) >= .999 else "       -"
    print(f"{name:21} {n:7} {show(.5)} {show(.95)} {show(.99)} {max(x):8.3f}"
          f" {sum(a > 60 for a in x):6} {sum(a > 100 for a in x):6}")


def analyze(frames, requests):
    totals, stages = defaultdict(list), defaultdict(list)
    by_frame, triggers = defaultdict(float), Counter()
    sizes, same, prev = [], 0, -1
    if requests:
        for event in rows(requests):
            tick, frame = int(event["tick"]), int(event["frame"])
            if tick <= prev or frame != tick // 2 or event["ok"] != "1":
                raise ValueError(f"Failed or out-of-order request at tick {tick}")
            prev = tick
            for key in ("total", "index", "snapshot", "persist", "bank_reads", "codec",
                        "create", "write", "file_sync", "close", "rename", "dir_sync", "board",
                        "step_to_save", "step_to_swap"):
                value = float(event[key])
                if not math.isfinite(value) or value < 0:
                    raise ValueError(f"Invalid {key} at tick {tick}")
                stages[key].append(value)
            same += int(event["unchanged"])
            sizes.append(int(event["bytes"]))
            triggers[event["trigger"]] += 1
            by_frame[frame] += float(event["total"])
        if not sizes:
            raise ValueError("No requests")
    rss, consecutive, missed, longest = 0, 0, 0, (0, 0, "", 0)
    slowest = (0, 0, "", 0)
    for i, row in enumerate(rows(frames)):
        phase, ms, save = row["phase"], float(row["ms"]), float(row["save_ms"])
        if i != int(row["frame"]) or not math.isfinite(ms + save) or min(ms, save) < 0:
            raise ValueError(f"Invalid frame {i}")
        if requests:
            # save_ms encloses the inner probe, including its clock overhead.
            amount = by_frame.pop(i, 0)
            if bool(save) != bool(amount) or amount - save > .002:
                raise ValueError(f"Unmatched frame {i}, reported {save} vs probed {amount}")
        totals["all"].append(ms)
        totals[phase].append(ms)
        if save:
            totals["frames with saves"].append(ms)
            totals["save work"].append(save)
            slowest = max(slowest, (save, i, phase, ms))
        longest = max(longest, (ms, i, phase, save))
        rss = max(rss, int(row["rss_kib"]))
        consecutive = consecutive + 1 if ms >= 30 else 0
        missed = max(missed, consecutive)
    if not totals or by_frame:
        raise ValueError("Missing frame data")
    print("Milliseconds                n   median      p95      p99      max    >60   >100")
    for key, values in totals.items():
        report(key, values)
    print(f"Peak RSS {rss} KiB. Longest run at or above 30 ms was {missed} frames.")
    print("Longest frame %.3f at %d (%s), %.3f in saves" % longest)
    if slowest[0]:
        print("Longest save work %.3f at %d (%s), frame %.3f" % slowest)
    if sizes:
        print(f"{sum(sizes)} bytes written, {min(sizes)} to {max(sizes)} per request, "
              f"{same} unchanged since last successful request for the slot")
        print("Triggers", *[f"{k}={n}" for k, n in sorted(triggers.items())])
        for key, values in stages.items():
            report(key, values)
        for name, select in (("first quarter", slice(0, len(sizes) // 4)),
                             ("last quarter", slice(3 * len(sizes) // 4, None))):
            report(name, stages["total"][select])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("frames", type=Path)
    cli.add_argument("requests", type=Path, nargs="?")
    args = cli.parse_args()
    analyze(args.frames, args.requests)
