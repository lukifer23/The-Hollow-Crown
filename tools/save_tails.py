"""How often a save waits a long time for the card, and which part waits.

Usage: python3 tools/save_tails.py REQUESTS.csv[.gz] ...
Reads the files --save-times writes. Give one unit's files at a time. Different
routes and releases ask for different saves, so compare tails, not averages.
"""
import csv
import gzip
import sys
from pathlib import Path

STAGES = ("read_ms", "encode_ms", "create_ms", "write_ms", "file_sync_ms", "close_ms", "rename_ms", "dir_sync_ms")
OVER = (20, 30, 50, 100, 150)


def rank(values, share):
    """The nearest rank, or nothing when fewer than ten samples lie beyond it."""
    if len(values) * (1 - share) < 10:
        return None
    return sorted(values)[int(share * (len(values) - 1))]


def rows(path):
    opener = gzip.open if Path(path).suffix == ".gz" else open
    with opener(path, "rt", newline="") as f:
        r = csv.DictReader(f)
        # A joined report has a row for every frame, and most of those aren't saves
        if "revision" not in r.fieldnames or "read_ms" not in r.fieldnames:
            raise SystemExit(f"{path} isn't a --save-times file")
        return list(r)


def main(paths):
    saves, bad = [], 0
    for path in paths:
        previous = None
        for r in rows(path):
            if r["durable"] != "1":
                bad += 1
                continue
            at = int(r["frame"])
            saves.append((float(r["total_ms"]), {k: float(r[k]) for k in STAGES}, Path(path).name, at,
                          None if previous is None else at - previous))
            previous = at
    if not saves:
        raise SystemExit("No timed saves")
    total = [s[0] for s in saves]
    print(f"{len(paths)} runs, {len(saves):,} saves, {bad} that didn't reach the card")
    for name, share in (("median", .5), ("p95", .95), ("p99", .99), ("p99.9", .999)):
        v = rank(total, share)
        print(f"  {name:7}", "too few to say" if v is None else f"{v:.2f} ms")
    print(f"  longest {max(total):.2f} ms")
    for ms in OVER:
        n = sum(t > ms for t in total)
        print(f"  over {ms:3} ms: {n:4}  {100 * n / len(total):.2f}%")
    slow = [s for s in saves if s[0] > 30]
    held = {}
    for _, stages, *_ in slow:
        k = max(stages, key=stages.get)
        held[k] = held.get(k, 0) + 1
    print("  over 30 ms, longest part:", ", ".join(f"{k[:-3]} {n}" for k, n in sorted(held.items(), key=lambda x: -x[1])) or "none")
    print("  the worst ten: total, longest part, frame, frames since the save before, run")
    for t, stages, run, at, gap in sorted(saves, key=lambda s: -s[0])[:10]:
        k = max(stages, key=stages.get)
        print(f"    {t:7.2f}  {k[:-3]} {stages[k]:.2f}  {at}  {'first' if gap is None else gap}  {run}")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
