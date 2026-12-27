"""Spoil the saves from every moment of every journey. See tests/battered.c.

battered.py [EACH [SEED [--with-default]]]    trials per save and seed
--with-default also tries the eight original copies on each clean save.

Each worker plays all its recordings, in prefix order. Only successful
experiments on identical openings carry over to the next journey. The
results are private to this run. Set BATTERED_SEPARATE=1 to repeat them.
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from nosy import schedule


def counts_for(name, output, label, each, shared, checked):
    counts = re.search(rf"^{label}PASS {name}\.txt, (\d+) moments, (\d+) spoiled, (\d+) forged: "
                       r"(\d+) refused and (\d+) played$", output, re.M)
    old = re.search(rf"^{label}shared (\d+) moments, (\d+) spoiled, (\d+) refused and (\d+) played$", output, re.M)
    if not counts or not old or not checked:
        raise ValueError(f"Incomplete save test for {name}")
    n, bad, forged, refused, played = map(int, counts.groups())
    total = n, bad, refused, played
    reused = tuple(map(int, old.groups()))
    if (forged != refused + played or forged != n * each or bad > forged or
            reused[0] * each != sum(reused[2:]) or any(a > b for a, b in zip(reused, total)) or
            (not shared and any(reused))):
        raise ValueError(f"Inconsistent save counts for {name}")
    return total, reused


def spoil(name, commands, seed, each, lines, shared=0, prior=None, paired=False):
    suffixes = ("", "-fixed") if paired else ("",)
    if (not name.isidentifier() or bool(shared) != bool(prior) or
            (paired and seed < 2) or (prior and len(prior) != len(suffixes))):
        raise ValueError(f"Bad save test input for {name}")
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder).resolve()
        trace = root / (name + ".txt")
        trace.write_bytes(commands)
        if shared:
            for suffix, proof in zip(suffixes, prior):
                (root / ("opening" + suffix)).write_bytes(proof)
        args = ["build/battered", root, trace, str(seed), str(each), str(shared), str(lines)]
        if paired:
            args.append("--with-default")
        run = subprocess.run(args, capture_output=True, text=True)
        if run.returncode:
            raise ValueError(f"{name} failed\n{run.stdout[-900:]}{run.stderr[-900:]}")
        checked = tuple((root / ("checked" + suffix)).read_bytes() for suffix in suffixes)
    results = [counts_for(name, run.stdout, "", each, shared, checked[0])]
    if paired:
        results.append(counts_for(name, run.stdout, "fixed ", 8, shared, checked[1]))
        if any(a[0] != b[0] for a, b in zip(*results)):
            raise ValueError(f"Different clean save counts for {name}")
    return tuple(results), checked


def exercise(records, each, seed, workers, separate=False, inspect=None, paired=False):
    if not records or each <= 0 or workers <= 0:
        raise ValueError("Need recordings, positive trials and workers")
    plan = schedule(records, separate)
    # Divide at route boundaries, keeping neighbors together and accounting
    # for long journeys with few shared saves. No worker waits on another.
    target = sum(n - shared for _, shared, n in plan.values()) / workers
    groups = [[]]
    size = 0
    for name, (_, shared, n) in plan.items():
        if groups[-1] and len(groups) < workers and size + (n - shared) / 2 > target:
            groups.append([])
            size = 0
        groups[-1].append(name)
        size += n - shared

    def play(group):
        results, errors = {}, []
        last = data = None
        for name in group:
            peer, shared, n = plan[name]
            if not last:
                shared = 0
            if shared and last != peer:
                raise ValueError(f"Missing opening of {name}")
            try:
                rows, data = spoil(name, records[name], seed, each, n, shared, data if shared else None, paired)
            except ValueError as error:
                # Keep checking independent journeys. Never inherit a failed run.
                errors.append(str(error))
                last = data = None
                continue
            if inspect:
                inspect(name, data)
            results[name] = rows
            last = name
        return results, errors

    results, errors = {}, []
    with ThreadPoolExecutor(workers) as pool:
        for group, failed in pool.map(play, groups):
            results.update(group)
            errors.extend(failed)
    if errors:
        raise ValueError(f"FAIL {len(errors)} of {len(records)} journeys\n" + "\n".join(errors[:5]))
    if results.keys() != records.keys():
        raise ValueError("Missing save tests")
    return tuple({name: rows[i] for name, rows in results.items()} for i in range(2 if paired else 1))


def main():
    each = int(sys.argv[1]) if len(sys.argv) > 1 else 8
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    if sys.argv[3:] not in ([], ["--with-default"]):
        sys.exit("Expected EACH SEED [--with-default]")
    paired = len(sys.argv) == 4
    names = Path("tests/routes.txt").read_text().split() + ["adventure", "visor"]
    if len(set(names)) != len(names):
        sys.exit("Duplicate route")
    records = {name: Path(f"build/{name}.txt").read_bytes() for name in names}
    workers = int(os.environ.get("JOBS", min(4, os.cpu_count() or 2)))
    runs = exercise(records, each, seed, workers, os.environ.get("BATTERED_SEPARATE") == "1", paired=paired)
    print(f"Seed {seed}, {each} copies")
    report(runs[0])
    if paired:
        print("Seed 1, 8 copies on the same clean journeys")
        report(runs[1])


def report(results):
    whole = [sum(values) for values in zip(*(a for a, _ in results.values()))]
    shared = [sum(values) for values in zip(*(b for _, b in results.values()))]
    n, bad, refused, played = [a - b for a, b in zip(whole, shared)]
    print(f"PASS {len(results)} journeys, {whole[0]:,} moments. {n:,} distinct, {shared[0]:,} checked again by bank and inputs.")
    print(f"Ran {bad:,} spoiled saves, none opened. {refused + played:,} forged: {refused:,} refused and {played:,} played safely")
    print(f"Shared {shared[1]:,} spoiled, {shared[2]:,} refused and {shared[3]:,} played")


if __name__ == "__main__":
    main()
