#!/usr/bin/env python3
"""Validate real queue refills across simulator launches and backgrounding."""
import argparse
import csv
from pathlib import Path


def check(path):
    with path.open(newline="") as stream:
        rows = [row for row in csv.DictReader(stream) if all(row.values())]
    if not rows:
        raise ValueError(f"No complete callbacks in {path}")
    last = rows[-1]
    queued = int(last["audio_samples"])
    active = int(last["audio_active"])
    stereo = int(last["audio_stereo"])
    starts = int(last["audio_starts"])
    errors = int(last["audio_errors"])
    if not starts or not active or queued < 22050 or errors:
        raise ValueError(f"{path.name} started {starts}, queued {queued}, nonzero {active}, errors {errors}")
    if queued % 256 or stereo > active + 256:
        raise ValueError(f"Inconsistent stereo counters on {path.name}")
    # A second start by itself is inconclusive. Require another half
    # second of new samples, including actual nonzero input to the queue.
    resumed = False
    since_change = 0.
    longest = 0.
    for before, after in zip(rows, rows[1:]):
        if int(after["audio_starts"]) > int(before["audio_starts"]) > 0:
            resumed |= (queued-int(after["audio_samples"]) > 11025 and
                        active > int(after["audio_active"]))
        if after["audio_samples"] == before["audio_samples"] and int(before["audio_starts"]):
            since_change += float(after["dt_ms"])
        else:
            since_change = 0.
        longest = max(longest, since_change)
    if longest > 1000:
        raise ValueError(f"No audio progress for {longest:.1f} ms on {path.name}")
    print(f"{path.name}   {starts} starts, {queued} frames, {active} nonzero, {stereo} different L/R. "
          f"Refill max {int(last['audio_gap_us'])/1000:.2f} ms, "
          f"{last['audio_long_gaps']} over queue duration, mix max {int(last['audio_mix_us'])/1000:.3f} ms.")
    return resumed, stereo


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--require-resume", action="store_true")
    args = cli.parse_args()
    stats = [check(p) for p in sorted(args.directory.glob("trace-*.csv"))]
    if not stats:
        raise ValueError(f"No launches in {args.directory}")
    if args.require_resume and not any(resume for resume, _ in stats):
        raise ValueError("No resumed output with continued nonzero samples")
    if args.require_resume and not any(stereo for _, stereo in stats):
        raise ValueError("No stereo output in the suite")
    print(f"PASS {len(stats)} simulator audio traces, {sum(r for r, _ in stats)} with resumed output")


if __name__ == "__main__":
    main()
