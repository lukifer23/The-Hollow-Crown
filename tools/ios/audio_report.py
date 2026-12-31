#!/usr/bin/env python3
"""Validate real queue refills across simulator launches and backgrounding."""
import argparse
import csv
from itertools import groupby
from pathlib import Path


def check(path, no_gaps=False):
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
    resumed = 0
    first_delays = []
    for run, records in groupby(rows,key=lambda r:int(r["audio_starts"])):
        segment = list(records)
        start, end = segment[0], segment[-1]
        if run>1 and int(end["audio_samples"])-int(start["audio_samples"])>11025 and (
                int(end["audio_active"])>int(start["audio_active"])):
            resumed += 1
        if run and end.get("audio_first_us"):
            first_delays.append(int(end["audio_first_us"])/1000)
    since_change = 0.
    longest = 0.
    for before, after in zip(rows, rows[1:]):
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
    if first_delays:
        phase = ("priming","starting","running","pausing","paused")[int(last["audio_peak_phase"])]
        print(f"  Queue {int(last['audio_queue_us'])/1000:.2f} ms. Peak in run {last['audio_peak_run']} "
              f"on refill {last['audio_peak_call']} while {phase}. "
              f"Time to first refill, ms {', '.join(f'{x:.2f}' for x in first_delays)}")
    if last.get("audio_paused_calls"):
        print(f"  Device IO {int(last['audio_device_io_us'])/1000:.2f} ms. "
              f"While pausing or paused, {last['audio_paused_calls']} returns, "
              f"{last['audio_paused_gaps']} over queue duration, "
              f"max {int(last['audio_paused_max_us'])/1000:.2f} ms.")
    if no_gaps and int(last["audio_long_gaps"]):
        raise ValueError(f"Late refill on {path.name}")
    return resumed, stereo


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("directory", type=Path)
    cli.add_argument("--require-resume", action="store_true")
    cli.add_argument("--min-resumes",type=int,default=0)
    cli.add_argument("--no-gaps",action="store_true")
    args = cli.parse_args()
    stats = [check(p,args.no_gaps) for p in sorted(args.directory.glob("trace-*.csv"))]
    if not stats:
        raise ValueError(f"No launches in {args.directory}")
    required=max(args.min_resumes,int(args.require_resume))
    if max(resume for resume,_ in stats)<required:
        raise ValueError(f"Expected {required} resumes with continued nonzero samples in one launch")
    if required and not any(stereo for _, stereo in stats):
        raise ValueError("No stereo output in the suite")
    print(f"PASS {len(stats)} simulator audio traces, {sum(r for r, _ in stats)} resumed sessions with continued samples")


if __name__ == "__main__":
    main()
