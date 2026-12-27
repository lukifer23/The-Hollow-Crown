"""Look at everything within reach, in any order, from every moment of every journey. See tests/mash.c.

nosy.py [VISITS [AT_ONCE [SEED [BEFORE]]]]    how many things each child looks at, how many journeys run together, and the shuffle

BEFORE is the last release's package. With that, it plays every journey that's
new or has changed since, and a third of the others. Which third goes by SEED,
so use the release's number, and three in a row cover everything. Leave BEFORE
off to play them all, and do that for a release that's only for reliability.

A byte-identical opening with the same seed generates identical experiments.
Simulate every route to the end but fork those children once per opening.
NOSY_SEPARATE=1 forks them independently as well. Nothing survives this run.
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from rotation import recordings, select, signatures


def common_lines(a, b):
    # Byte comparisons in bulk. Count only commands ending before the
    # first difference, even when a block boundary cuts through one.
    step = 16384
    i = 0
    while i + step <= min(len(a), len(b)) and a[i:i + step] == b[i:i + step]:
        i += step
    end = os.path.commonprefix((a[i:i + step], b[i:i + step]))
    return a.count(b"\n", 0, i + len(end))


def schedule(records, separate):
    # Lexical neighbors cover every shared prefix. Never share a later stretch
    # after a divergence, even if the player returns to exactly the same place.
    ordered = sorted(records, key=records.get)
    plan = {}
    previous = None
    for name in ordered:
        raw = records[name]
        if not raw.endswith(b"\n") or b"\0" in raw:
            raise ValueError(f"Invalid recording {name}")
        same = 0
        if not separate and previous is not None:
            same = common_lines(records[previous], raw)
        plan[name] = (previous if same else None, same, raw.count(b"\n"))
        previous = name
    return plan


def read_results(name, plan, output, visits):
    peer, same, total = plan[name]
    if f"opening {same} lines {total}" not in output.splitlines():
        raise ValueError(f"Recording changed for {name}")
    counts = re.search(r"(\d+) things from (\d+) moments", output)
    if not counts:
        raise ValueError(f"No interaction counts for {name}")
    rows = {}
    for line in output.splitlines():
        if not line.startswith("moment "):
            continue
        fields = line.split()
        tick, number, area, page = map(int, fields[1:5])
        if not 0 < tick <= total or tick in rows or number != len(rows) + 1:
            raise ValueError(f"Bad checkpoint for {name} at {tick}")
        if tick <= same:
            if fields[5:] != ["shared"]:
                raise ValueError(f"Missing shared checkpoint for {name}")
            branch = ()
        else:
            branch = tuple(map(int, fields[5:]))
            if len(branch) != 3 or not all(0 <= n <= visits for n in branch):
                raise ValueError(f"Missing child for {name} at {tick}")
        rows[tick] = (number, area, page, branch)
    if (sum(sum(r[-1]) for r in rows.values()), len(rows)) != tuple(map(int, counts.groups())):
        raise ValueError(f"Interaction totals differ for {name}")
    return rows


def resolve(plan, results):
    # Results can finish in any order. Walk in prefix order so each owner
    # already has a successful experiment for every inherited checkpoint.
    for name, (peer, same, _) in plan.items():
        if not peer:
            continue
        rows = results[name]
        shared = {tick: row for tick, row in results[peer].items() if tick <= same}
        if set(shared) != {tick for tick in rows if tick <= same}:
            raise ValueError(f"Different moments on shared opening of {name} and {peer}")
        for tick, row in shared.items():
            if rows[tick][:3] != row[:3] or not row[3] or rows[tick][3]:
                raise ValueError(f"Unverified moment in {name} at {tick}")
            rows[tick] = row


def exercise(records, visits, together, seed, separate=False):
    if visits <= 0 or together <= 0:
        raise ValueError("Visits and workers must be positive")
    plan = schedule(records, separate)
    with tempfile.TemporaryDirectory() as root:
        # All siblings see one immutable set, even if the outer build changes.
        paths = {}
        for name, raw in records.items():
            if not name.isidentifier():
                raise ValueError(f"Bad route {name}")
            paths[name] = Path(root).resolve() / (name + ".txt")
            paths[name].write_bytes(raw)

        def play(name):
            with tempfile.TemporaryDirectory(dir=root) as folder:
                args = ["build/nosy", folder, paths[name], str(seed), "nosy", str(visits), "report"]
                peer = plan[name][0]
                if peer:
                    args.append(paths[peer])
                run = subprocess.run(args, capture_output=True, text=True)
            if run.returncode:
                raise RuntimeError(f"{name} failed ({run.returncode})\n{run.stdout[-2000:]}\n{run.stderr[-900:]}")
            return name, read_results(name, plan, run.stdout, visits)

        # Start the longest independent tails first, especially odyssey.
        jobs = sorted(plan, key=lambda k: plan[k][1] - plan[k][2])
        with ThreadPoolExecutor(together) as pool:
            results = dict(pool.map(play, jobs))
    unique = [sum(row[-1]) for rows in results.values() for row in rows.values() if row[-1]]
    resolve(plan, results)
    return results, len(unique), sum(unique)


def main():
    visits = int(sys.argv[1]) if len(sys.argv) > 1 else 20
    together = int(sys.argv[2]) if len(sys.argv) > 2 else 4
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    names = ["adventure", "visor", *Path("tests/routes.txt").read_text().split()]
    everybody = len(names)
    if len(set(names)) != everybody:
        sys.exit("Duplicate route")
    if len(sys.argv) > 4:
        names, fresh = select(recordings(names), signatures(sys.argv[4]), seed)
        print(f"{len(fresh)} new or changed: {' '.join(fresh)}")

    records = {name: Path(f"build/{name}.txt").read_bytes() for name in names}
    results, ran, unique = exercise(records, visits, together, seed, os.environ.get("NOSY_SEPARATE") == "1")
    moments = sum(map(len, results.values()))
    things = sum(sum(row[-1]) for rows in results.values() for row in rows.values())
    if moments <= 1000:
        sys.exit("Too few checkpoints")
    print(f"Ran {unique:,} interactions from {ran:,} checkpoints. Verified {moments-ran:,} identical opening checkpoints.")
    print(f"PASS {things:,} things looked at in any order, from {moments:,} moments in {len(results)} journeys of {everybody}")


if __name__ == "__main__":
    main()
