#!/usr/bin/env python3
"""Reconcile recorded commands with one-tick touch branches, keeping raw differences."""
import argparse
from collections import Counter, defaultdict
import csv
from io import StringIO
from pathlib import Path
import sys

import audit

RESULTS = ("exact", "cursor", "idle", "sound", "release", "open")
MOVES = {"left", "right", "up", "down", "zoom-in", "zoom-out", "turn-right", "turn-left"}
CHECKS = audit.root / "docs/ios/pilot-actions.tsv"


def branches(f):
    issues = [(kind, text) for kind, text in audit.inspect(f) if kind in {"input", "reel-release"}]
    edges = f.get("edges", [])
    where = f"{f['route']} tick {f['tick']} ({f['page']})"

    def check(ok, what):
        if not ok:
            raise ValueError(f"{where}: {what}")

    # Direct exits no longer produce a pilot difference. Inspect the
    # actual command frame so a missing or renamed button cannot pass.
    if f["page"] in {"SUPPLIES", "MOVES", "MONEY", "WORKSHOP"} and f["command"][0] == 8192:
        exits = [h[4:] for h in f["hits"] if h[6] == 8192]
        check(exits == [(0, 0, 8192, "Resume game")], "missing direct return to play")
    check(len(issues) == len(edges), "missing or extra gesture probe, rerun the Metal replay")
    for (kind, text), e in zip(issues, edges):
        result, move, index = e["result"], e["move"], e["index"]
        check(result in RESULTS, "unrecognized gesture result")
        check((result == "release") == (kind == "reel-release"), "wrong gesture class")
        held, hit = e["held"], e["hit"]
        keys = 15 << 8
        for h in f["hits"]:
            keys |= h[6]
        pressed, down = f["command"][:2]
        check(e["missing"] == (0 if result == "release" else (pressed | down) & ~keys),
              "command mask mismatch")
        if move == "tap":
            check(0 <= index < len(f["hits"]), "missing tap")
            target, value, key, label = f["hits"][index][4:]
            check(label, "unlabeled tap")
        else:
            check(index == -1 and (move in MOVES or move == "none"), "unknown gesture")
            label = move
        check((move == "none") == (result in {"idle", "sound", "open"}), "branch without gesture")
        if move in {"turn-right", "turn-left"}:
            check(f["page"] == e["page"] == "KEEPSAKES" and pressed == 0
                  and down == (32 if move == "turn-right" else 16) and result == "exact"
                  and hit == held == 0, "model drag must match a held turn without buttons")
        if f["page"] == "ALBUM" and text == "accept":
            check(result == "exact" and move == "tap" and e["page"] == "ALBUM" and
                  label in {"Long night", "First morning"} and key == 0 and hit == held == 1,
                  "memory side did not use the normal page turn")
        if f["page"] == "RECAP" and text in {"book", "menu"}:
            check(result == "exact" and move == "tap" and e["page"] == "PLAY"
                  and label == "Resume" and target == 0 and hit == held == key,
                  "story did not resume the journey")
        if result == "release":
            check(move == "tap" and f["page"] == "ANGLING" and target == 0 and
                  key == hit == held == 1 and (label, e["page"]) in
                  {("Return", "PLAY"), ("Try again", "ANGLING")}, "reel up answered or fresh tap failed")
        if result == "cursor":
            check(f["page"] == "PAUSE", "only a parked Pause cursor is allowed")
        if f["page"] == "PAUSE" and text == "back":
            check(result in {"exact", "cursor"} and e["page"] == "PLAY" and move == "tap" and
                  (target, value, key, hit, held) == (1, 0, 1, 1, 1), "Resume did not restore play")
        if f["page"] == "OPTIONS" and text == "accept":
            check(result == "exact" and e["page"] == "OPTIONS" and move == "tap" and
                  (target, value, key, hit, held) == (1, 12, 2048, 2048, 2048),
                  "camera switch differs from pilot")
        yield text, result, label


def summary(directory, full):
    paths = sorted(directory.glob("*/frames.tsv"))
    if not paths:
        raise ValueError("No recorded routes")
    if full:
        required = set((audit.root / "tests/routes.txt").read_text().splitlines()) | {"adventure"}
        if required != {p.parent.name for p in paths}:
            raise ValueError("Run the full campaign into a separate directory")
    groups = defaultdict(Counter)
    sample = {}
    counts = Counter()
    for p in paths:
        for f in audit.frames(p):
            if "command" not in f:
                continue
            for text, result, label in branches(f):
                key = f["page"], text
                counts[result] += 1
                groups[key][result] += 1
                if key not in sample or (result == "open" and sample[key][2] != "open"):
                    sample[key] = f["route"], f["tick"], result, label
    buf = StringIO()
    writer = csv.writer(buf, delimiter="\t", lineterminator="\n")
    writer.writerow(("page", "pilot difference", "total", *RESULTS, "example", "tick", "result", "gesture"))
    for k, c in sorted(groups.items()):
        writer.writerow((*k, sum(c.values()), *(c[r] for r in RESULTS), *sample[k]))
    print(f"{len(paths)} routes, {len(groups)} groups, {sum(counts.values())} observations")
    print(", ".join(f"{counts[r]} {r}" for r in RESULTS))
    return buf.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="compare the complete sweep with the reviewed index")
    mode.add_argument("--export", type=Path, help="write all groups for manual review")
    args = parser.parse_args()
    result = summary(args.directory, args.export or args.check)
    if args.export:
        args.export.write_text(result)
    if args.check and result != CHECKS.read_text():
        print("Gesture results changed. Export to build/ and inspect the differences.", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
