#!/usr/bin/env python3
"""Report measurements from a DF_PROFILE run without extrapolating device FPS."""
import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(fraction * len(ordered))-1)] if ordered else 0


def match_timings(frames):
    # A recycled command buffer and an asynchronous drawable callback
    # describe earlier frames. Link both by submission number, including
    # across a menu transition. The last few can still be in flight.
    if "gpu_frame" not in frames[0]:
        return False
    by_number = {row["frame"]: row for row in frames}
    if len(by_number) != len(frames):
        raise ValueError("duplicate frame number")
    gpu = {r["gpu_frame"]: r["gpu_ms"] for r in frames if r["gpu_frame"] >= 0}
    for row in frames:
        row["gpu_ms"] = gpu.get(row["frame"],0)
        frame = row["display_frame"]
        if frame in by_number:
            original = by_number[frame]
            original["shown_at"] = row["display_sec"]
            original["delay"] = row["display_delay_ms"]
    return True


def display_summary(frames):
    shown = [f for f in frames if f.get("shown_at",0)>0]
    skipped = sum(f.get("shown_at",-1)==0 for f in frames)
    missing = sum(f["presented"] and "shown_at" not in f for f in frames)
    peak = max(f["metal_kib"] for f in frames)/1024
    allocation = f"{peak:.1f} MiB" if peak else "unavailable"
    print(f"Drawable timestamps {len(shown)}, zero {skipped}, unreported {missing}. "
          f"Peak Metal {allocation}.")
    if "local_lights" in frames[0]:
        print(f"Peak local lights {max(f['local_lights'] for f in frames):.0f}, "
              f"peak effect sprites {max(f['particles'] for f in frames):.0f}.")
    if "plants" in frames[0]:
        print(f"Peak ground plants {max(f['plants'] for f in frames):.0f}, "
              f"peak plant draws {max(f['plant_draws'] for f in frames):.0f}.")
    if "precipitation" in frames[0]:
        print(f"Peak falling and splashing particles {max(f['precipitation'] for f in frames):.0f}.")
    if len(shown)<2:
        print("Presentation cadence unavailable on this target.")
        return
    times = sorted(f["shown_at"] for f in shown)
    intervals = [(b-a)*1000 for a,b in zip(times,times[1:])]
    latency = [f["delay"] for f in shown if f["delay"]>0]
    if times[-1] > times[0]:
        print(f"Displayed {len(intervals)/(times[-1]-times[0]):.2f}/s, "
              f"p95 {percentile(intervals,.95):.2f} ms, p99 {percentile(intervals,.99):.2f} ms. "
              f"Submission to display p95 {percentile(latency,.95):.2f} ms.")


def play_summary(frames, require_play):
    play = [row for row in frames if int(row["page"]) == 2]
    if not play and not require_play:
        return
    seconds = sum(r["dt_ms"] for r in play)/1000
    if seconds + .25 < require_play:
        raise ValueError(f"Expected at least {require_play}s of play, recorded {seconds:.2f}s")
    if not play or seconds <= 0:
        return
    submitted = sum(r["presented"] for r in play)
    if require_play and (not submitted or play[-1]["audio_samples"] <= play[0]["audio_samples"]):
        raise ValueError("No ongoing drawable or audio submission in the play session")
    n = max(1,min(len(play)//4,600))
    early = statistics.median(row["rss_kib"] for row in play[n:2*n] or play[:n])
    late = statistics.median(row["rss_kib"] for row in play[-n:])
    slow = sum(r["dt_ms"] > 1500/max(1,r["hz"]) for r in play)
    print(f"Play {seconds:.2f}s, {submitted:.0f} scheduled, {submitted/seconds:.2f}/s, "
          f"{slow} intervals above 1.5x target. "
          f"Median RSS early {early/1024:.1f} MiB, late {late/1024:.1f} MiB.")


def audio_summary(frames, require_play):
    if "audio_stereo" not in frames[-1]:
        return
    end = frames[-1]
    if require_play and end["audio_errors"]:
        raise ValueError(f'AudioQueue reported {int(end["audio_errors"])} failures')
    print(f"Audio {int(end['audio_starts'])} starts, {int(end['audio_errors'])} errors, "
          f"{int(end['audio_active'])} nonzero pairs, {int(end['audio_stereo'])} stereo pairs.")
    print(f"Longest audio render {end['audio_mix_us']/1000:.3f} ms, "
          f"longest active refill interval {end['audio_gap_us']/1000:.3f} ms, "
          f"{int(end['audio_long_gaps'])} intervals over queue duration.")


def summarize(path, warmup, require_play=0):
    groups = defaultdict(list)
    with path.open(newline="") as fp:
        data = csv.DictReader(fp)
        # If the app is still writing, ignore a partially flushed final line.
        frames = [{k: float(v) for k, v in row.items()} for row in data if all(row.values()) and row["audio_samples"].isdecimal()]
    if not frames:
        raise ValueError(f"no complete frames in {path}")
    matched = match_timings(frames)
    for i, row in enumerate(frames):
        if i < warmup:
            continue
        row["cpu"] = row["sim_ms"] + row["draw_ms"] + row["present_ms"]
        groups[int(row["page"]), int(row["area"]), int(row["width"]), int(row["height"])].append(row)
    audio = int(frames[-1]["audio_samples"] - frames[0]["audio_samples"])
    elapsed = sum(row["dt_ms"] for row in frames[1:])/1000
    print(f"{path.name}   {len(frames)} callbacks, {elapsed:.2f}s, {audio} queued samples, "
          f"peak RSS {max(f['rss_kib'] for f in frames)/1024:.1f} MiB")
    if matched:
        display_summary(frames)
    audio_summary(frames, require_play)
    play_summary(frames, require_play)
    if "actor_triangles" in frames[0]:
        posed = [r for r in frames if r["rigs"]]
        if posed:
            print(f"Close-up actors on {len(posed)} frames, peaks of {max(r['rigs'] for r in posed):.0f} rigs,"
                  f" {max(r['actor_triangles'] for r in posed):.0f} triangles,"
                  f" {max(r['mesh_kib'] for r in posed):.0f} KiB bind data,"
                  f" {max(r['rig_bytes'] for r in posed):.0f} bytes of poses and batches.")
    print(f"Skipping {warmup} startup frames in the table. Cadence uses display-link intervals. "
          + ("GPU times matched by frame number." if matched else "GPU times trail by up to three submissions."))
    print("page/area  resolution  frames  queued/s    p95dt    p99dt  cpu p95  gpu p95"
          "   tris  draws   KB/frame  resident  passes" + ("  shadows  caster tris" if "shadow_levels" in frames[0] else ""))
    for (page, area, w, h), group in groups.items():
        def p(key, q=.95):
            return percentile([row[key] for row in group], q)

        def avg(key):
            return statistics.fmean(row[key] for row in group)

        gpu = [r["gpu_ms"] for r in group if r["gpu_ms"] > 0]
        gpu_time = f"{percentile(gpu, .95):7.2f}" if gpu else "    n/a"
        fps = 1000 * avg("presented") / avg("dt_ms")
        print(f"{page:4}/{area:<3}  {w:4}x{h:<4}   {len(group):5}  {fps:8.2f}"
              f"  {p('dt_ms'):7.2f}  {p('dt_ms', .99):7.2f}  {p('cpu'):7.2f}  {gpu_time}"
              f" {avg('triangles'):6.0f} {avg('draws'):6.1f} {avg('upload_bytes')/1000:10.1f}"
              f" {avg('resident_draws'):9.1f}  {avg('passes'):6.2f}"
              + (f"  {avg('shadow_levels'):7.2f}  {avg('shadow_triangles'):11.0f}" if "shadow_levels" in group[0] else ""))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("capture", type=Path, nargs="+")
    cli.add_argument("--warmup", type=int, default=60, help="discard this many initial frames")
    cli.add_argument("--require-play", type=float, default=0, help="minimum gameplay seconds for the simulator session")
    args = cli.parse_args()
    for capture in args.capture:
        summarize(capture, args.warmup, args.require_play)
