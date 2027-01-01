#!/usr/bin/env python3
"""Verify the real-time story route and report vault and companion frame costs."""
import argparse
import csv
from pathlib import Path

from profile import match_timings, percentile, play_intervals

PLAY, WORLD, VAULT, KEEPER = 2, 0, 1, 1


def report(directory, require_companions=False):
    def check(ok, detail):
        if not ok:
            raise ValueError(f"{directory.name} failed {detail}")

    status = (directory / "status").read_text().strip()
    check(status.startswith("PASS "), status)
    observed, expected = map(int, status.split()[1].split("/"))
    check(observed == expected and observed > 0, "incomplete recording")
    with (directory / "frames.csv").open(newline="") as src:
        frames = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(src)]
    check(frames and sum(f["ticks"] for f in frames) == expected, "tick count")
    check(all(f["frame"] == i for i, f in enumerate(frames)), "missing frame")
    check(frames[-1]["page"] == PLAY and frames[-1]["area"] == WORLD, "return to the field")
    check(frames[-1]["audio_samples"] > 0 and not any(f["audio_errors"] for f in frames),
          "audio queue")
    check(match_timings(frames), "frame IDs")
    vault = [f for f in frames if f["page"] == PLAY and f["area"] == VAULT]
    fight = [f for f in vault if f["opponent"] == KEEPER]
    check(vault and fight, "no keeper encounter")
    check(any(0 < f["opponent_hp"] < 145 for f in fight) and
          any(f["opponent_hp"] <= 0 for f in fight), "damage and defeat")
    check(any(f["attack"] for f in fight), "no attacks during the fight")
    check(all(f["local_lights"] and f["shadow_draws"] and f["shadow_triangles"] for f in vault),
          "interior shadows or lights")
    print(f"PASS {expected} ticks, {len(vault)} vault frames, {len(fight)} with the keeper, "
          f"{max(f['triangles'] for f in fight):.0f} peak fight triangles, "
          f"{frames[-1]['health']:.0f} health at the end.")
    groups = [("Vault", vault), ("Keeper", fight)]

    def together(f):
        return f["page"] == PLAY and f["area"] == WORLD and f.get("reed") and f.get("cinder")

    party = [f for f in frames if together(f)]
    if require_companions or party:
        ticks = sum(f["ticks"] for f in party)
        check(together(frames[-1]) and ticks >= 1600, "short companion walk")
        check(max(f["speed"] for f in party) > 6.5, "no companion sprint")
        check(any(f["guard"] for f in party), "no moving guard")
        print(f"PASS both companions for {ticks:.0f} field ticks, {len(party)} frames, "
              f"peak {max(f['triangles'] for f in party):.0f} triangles")
        groups.append(("Companions", party))
    for label, group in groups:
        print(label, end="")
        for key in ("dt_ms", "sim_ms", "draw_ms", "gpu_ms", "drawable_wait_ms"):
            times = [f[key] for f in group if key != "gpu_ms" or f[key] > 0]
            if times:
                print(f"  p95 {key} {percentile(times, .95):.3f}", end="")
        print()
        # Split the fight from the approach, and keep gaps between
        # separate visits or refresh-rate changes out of both samples.
        def include(f):
            if label == "Companions":
                return together(f)
            return f["area"] == VAULT and (label == "Vault" or f["opponent"] == KEEPER)

        for (_, _, hz, width, height), values in play_intervals(frames, include).items():
            seconds = sum(values) / 1000
            if seconds <= 0:
                continue
            print(f"  {label} {width}x{height} at {hz} Hz, {len(values)} intervals in {seconds:.3f} s,"
                  f" {len(values)/seconds:.2f} displayed/s, p95 {percentile(values,.95):.3f} ms,"
                  f" p99 {percentile(values,.99):.3f} ms")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--companions", action="store_true", help="require the extended homestead route")
    args = parser.parse_args()
    report(args.directory, args.companions)
