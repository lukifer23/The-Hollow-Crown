"""Join --save-times or saveprobe events with the matching production-format frame CSV.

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


def analyze(frames, requests, *, on_request=None, on_frame=None, quiet=False):
    totals, stages = defaultdict(list), defaultdict(list)
    by_frame, triggers = defaultdict(float), Counter()
    sizes, same, prev = [], 0, -1
    packaged = False
    if requests:
        for event in rows(requests):
            tick, frame = int(event["tick"]), int(event["frame"])
            packaged = "durable" in event
            if tick <= prev or frame != tick // 2 or event["durable" if packaged else "ok"] != "1":
                raise ValueError(f"Failed or out-of-order request at tick {tick}")
            prev = tick
            if packaged:
                keys = ("total_ms", "input_to_swap_ms", "read_ms", "encode_ms", "create_ms",
                        "write_ms", "file_sync_ms", "close_ms", "rename_ms", "dir_sync_ms")
                if not (0 < int(event["revision"]) <= 0xffffffff and 96 <= int(event["bytes"]) <= 8192):
                    raise ValueError(f"Invalid generation or size at tick {tick}")
            else:
                keys = ("total", "index", "snapshot", "persist", "bank_reads", "codec",
                        "create", "write", "file_sync", "close", "rename", "dir_sync", "board",
                        "step_to_save", "step_to_swap")
                same += int(event["unchanged"])
            for key in keys:
                value = float(event[key])
                if not math.isfinite(value) or value < 0:
                    raise ValueError(f"Invalid {key} at tick {tick}")
                stages[key.removesuffix("_ms")].append(value)
            amount = stages["total"][-1]
            if packaged:
                io = sum(float(event[k]) for k in keys[2:])
                if io > amount + .0001 or amount > float(event["input_to_swap_ms"]) + .0001:
                    raise ValueError(f"Overlapping or mismatched stages at tick {tick}")
            sizes.append(int(event["bytes"]))
            triggers[event["trigger"]] += 1
            by_frame[frame] += amount
            if on_request:
                on_request(event)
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
            if bool(save) != bool(amount) or amount - save > .002 or (packaged and save - amount > .002):
                raise ValueError(f"Unmatched frame {i}, reported {save} vs probed {amount}")
        if on_frame:
            on_frame(row)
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
    if quiet:
        return
    print("Milliseconds                n   median      p95      p99      max    >60   >100")
    for key, values in totals.items():
        report(key, values)
    print(f"Peak RSS {rss} KiB. Longest run at or above 30 ms was {missed} frames.")
    print("Longest frame %.3f at %d (%s), %.3f in saves" % longest)
    if slowest[0]:
        print("Longest save work %.3f at %d (%s), frame %.3f" % slowest)
    if sizes:
        print(f"{sum(sizes)} bytes written, {min(sizes)} to {max(sizes)} per request")
        if not packaged:
            print(f"{same} unchanged since last successful request for the slot")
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
