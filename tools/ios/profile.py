#!/usr/bin/env python3
"""Report measurements from a DF_PROFILE run without extrapolating device FPS."""
import argparse
from array import array
import csv
import math
from itertools import groupby
import statistics
from collections import defaultdict
from pathlib import Path

from queue_timing import queue_progress


class Frame:
    """A trace can exceed 100k frames. Share one column index across the run."""
    __slots__ = ("columns", "samples", "shown_at", "delay", "cpu", "other_cpu")

    def __init__(self, columns, row):
        self.columns = columns
        self.samples = array("d", map(float, row))

    def __contains__(self, key):
        return key in self.columns or hasattr(self, key)

    def __getitem__(self, key):
        if key in self.columns:
            return self.samples[self.columns[key]]
        return getattr(self, key)

    def __setitem__(self, key, value):
        if key in self.columns:
            self.samples[self.columns[key]] = value
        else:
            setattr(self, key, value)

    def get(self, key, default=None):
        return self[key] if key in self else default


def read_frames(path, *, live=False):
    with path.open(newline="") as fp:
        rows = csv.reader(fp)
        header = next(rows, [])
        columns = {k: i for i, k in enumerate(header)}
        if len(header) != len(columns) or "audio_samples" not in columns:
            raise ValueError(f"invalid frame columns in {path}")
        frames = []
        for i, row in enumerate(rows, 2):
            if len(row) != len(header) or "" in row or not row[columns["audio_samples"]].isdecimal():
                # Only an in-progress trace can end in a partially flushed row.
                if live and next(rows, None) is None:
                    break
                raise ValueError(f"incomplete frame at {path} line {i}")
            frames.append(Frame(columns, row))
    if not frames:
        raise ValueError(f"no complete frames in {path}")
    return frames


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


def delivery_summary(frames):
    # The callback reports an earlier drawable. Bucket by the page and
    # rate on the original submission, including across a change of rate.
    # A 33 ms delay costs four 120 Hz intervals but two at 60 Hz.
    groups = defaultdict(list)
    for row in frames:
        if row.get("shown_at", 0) > 0 and row.get("delay", 0) > 0:
            key = ("play" if row["page"] == 2 else "other pages", int(row["hz"]))
            groups[key].append(row["delay"])
    for (section, hz), delays in sorted(groups.items()):
        p95 = percentile(delays, .95)
        print(f"Submission to display, {section}, requested {hz} Hz, {len(delays)} samples. "
              f"Median {percentile(delays, .5):.2f} ms, p95 {p95:.2f} ms, "
              f"p99 {percentile(delays, .99):.2f} ms, {p95*hz/1000:.2f} requested intervals at p95.")


def shown_pairs(frames, include=None, *, page=2):
    # A title frame can target 60 Hz while walking targets 120 Hz. Never
    # charge a room for a menu or the load of another scene. Keep missed
    # presentations inside the interval between two actual drawables.
    def group(r):
        # Preserve the gap in the overall rate. An audio queue restart
        # marks a new active interval even when the page did not change.
        return (tuple(int(r[k]) for k in ("page", "area", "hz", "width", "height")),
                int(r.get("audio_starts", 0)), include is None or include(r))

    for (key, _, selected), visit in groupby(frames, key=group):
        if key[0] != page or not selected:
            continue
        shown = sorted((r for r in visit if r.get("shown_at", 0) > 0), key=lambda f: f["shown_at"])
        for a, b in zip(shown, shown[1:]):
            yield key, a, b, (b["shown_at"] - a["shown_at"]) * 1000


def play_intervals(frames, include=None, *, page=2):
    by_area = defaultdict(list)
    for key, _, _, ms in shown_pairs(frames, include, page=page):
        by_area[key].append(ms)
    return by_area


def displayed_play(frames):
    for (_, area, hz, w, h), intervals in play_intervals(frames).items():
        length = sum(intervals)/1000
        if length <= 0:
            continue
        misses = sum(gap > 1500/max(hz, 1) for gap in intervals)
        print(f"Shown between restarts in area {area}, {w}x{h} at {hz} Hz. {len(intervals)} intervals, "
              f"{length:.2f}s, {len(intervals)/length:.2f}/s, "
              f"p95 {percentile(intervals,.95):.2f} ms, p99 {percentile(intervals,.99):.2f} ms, "
              f"{misses} intervals above 1.5x target.")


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
          f"{slow} target intervals above 1.5 periods. "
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
    queue_progress(frames)


def link_summary(frames):
    if not frames or "metal_link" not in frames[0]:
        return
    kinds = {r["metal_link"] for r in frames}
    if len(kinds) != 1:
        raise ValueError("Display link changed within a launch")
    metal = bool(kinds.pop())
    if metal and any(r["drawable_wait_ms"] for r in frames):
        raise ValueError("Metal display link asked for a second drawable")
    name = "Metal display link" if metal else "Layer acquisition"
    valid = [r for r in frames if "cpu" in r and r["presented"]]
    expired = sum(r["budget_ms"] <= 0 for r in valid)
    late = sum(0 < r["budget_ms"] < r["cpu"] for r in valid)
    touches = [r["touch_to_step_ms"] for r in frames if r["touch_to_step_ms"] >= 0]
    print(f"{name}. Of {len(valid)} frames, {expired} started past the callback target "
          f"and {late} more crossed it during submission.")
    if touches:
        unit = "sample" if len(touches) == 1 else "samples"
        print(f"UIKit contact to next step, {len(touches)} {unit}. "
              f"Median {percentile(touches,.50):.3f} ms, p95 {percentile(touches,.95):.3f} ms.")


def summarize(path, warmup, require_play=0):
    groups = defaultdict(list)
    frames = read_frames(path, live=True)
    matched = match_timings(frames)
    for i, row in enumerate(frames):
        if i < warmup:
            continue
        row["cpu"] = row["sim_ms"] + row["draw_ms"] + row["present_ms"]
        if "drawable_wait_ms" in row:
            # Both measurements belong to this callback. GPU completion
            # and actual display time are matched separately above.
            waiting = row["stream_wait_ms"] + row["drawable_wait_ms"]
            if min(row["stream_wait_ms"], row["drawable_wait_ms"]) < 0 or waiting > row["draw_ms"] + .005:
                raise ValueError(f"Invalid Metal wait time on frame {int(row['frame'])}")
            row["other_cpu"] = max(0., row["cpu"] - waiting)
        groups[int(row["page"]), int(row["area"]), int(row["width"]), int(row["height"])].append(row)
    link_summary(frames)
    if "drawable_w" in frames[0]:
        keys=("drawable_w","drawable_h","points_w","points_h",
              "safe_left","safe_top","safe_right","safe_bottom","hud_scale")
        for dw,dh,pw,ph,l,t,r,b,scale in dict.fromkeys(tuple(row[k] for k in keys) for row in frames):
            if min(dw,dh,pw-l-r,ph-t-b,scale)<=0:
                raise ValueError("Invalid drawable or safe area")
            print(f"Display {pw:g} × {ph:g} pt, safe {pw-l-r:g} × {ph-t-b:g} pt, "
                  f"drawable {dw:g} × {dh:g} px, HUD scale {scale:.3f}.")
    audio = int(frames[-1]["audio_samples"] - frames[0]["audio_samples"])
    elapsed = sum(row["dt_ms"] for row in frames[1:])/1000
    print(f"{path.name}   {len(frames)} callbacks, {elapsed:.2f}s, {audio} queued samples, "
          f"peak RSS {max(f['rss_kib'] for f in frames)/1024:.1f} MiB")
    if matched:
        display_summary(frames)
        delivery_summary(frames)
        displayed_play(frames)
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
          "   tris  draws   KB/frame  resident  passes" + ("  shadows  caster tris" if "shadow_levels" in frames[0] else "")
          + ("   stream p95  drawable p95  rest p95" if "drawable_wait_ms" in frames[0] else ""))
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
              + (f"  {avg('shadow_levels'):7.2f}  {avg('shadow_triangles'):11.0f}" if "shadow_levels" in group[0] else "")
              + (f"  {p('stream_wait_ms'):11.3f}  {p('drawable_wait_ms'):12.3f}  {p('other_cpu'):8.3f}"
                 if "other_cpu" in group[0] else ""))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("capture", type=Path, nargs="+")
    cli.add_argument("--warmup", type=int, default=60, help="discard this many initial frames")
    cli.add_argument("--require-play", type=float, default=0, help="minimum gameplay seconds for the simulator session")
    args = cli.parse_args()
    for capture in args.capture:
        summarize(capture, args.warmup, args.require_play)
