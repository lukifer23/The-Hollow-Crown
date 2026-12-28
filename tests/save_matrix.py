"""Rotate all traveler slots on every supplied recording, with independent writable stores."""
from collections import Counter
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

from nosy import schedule


def batches(plan):
    # Only ordinary readers share work. The equipment and dense-save
    # probes have their own accounting and stay entirely independent.
    group = []
    for name, (peer, same, _) in plan.items():
        if group and (same < 1024 or len(group) >= 32 or
                      {"odyssey", "warmbrick"}.intersection((name, peer))):
            yield group
            group = []
        group.append(name)
    if group:
        yield group


def verify(output, names, plan):
    expected = Counter((n, plan[n][1]) for n in names[1:])
    openings = Counter((k, int(t)) for k, t in re.findall(r"^Opening (\w+) (\d+)$", output, re.M))
    if openings != expected:
        raise ValueError(f"Different shared commands for {names}")
    complete = Counter((n, plan[n][2]) for n in names)
    receipts = Counter((k, int(t)) for k, t in re.findall(r"^PASS (\w+): (\d+) ticks,", output, re.M))
    if complete != receipts:
        raise ValueError(f"Missing, duplicate or wrong length save results for {names}")


def leaves(root, names, plan):
    if len(names) == 1:
        yield names[0], root
        return
    i = min(range(1, len(names)), key=lambda k: plan[names[k]][1])
    yield from leaves(root, names[:i], plan)
    yield from leaves(root / f"split-{len(names)}", names[i:], plan)


def run(runner, paths, names, plan, parent, compare):
    with tempfile.TemporaryDirectory(dir=parent) as tmp:
        args = ["--joined"] if len(names) > 1 else []
        for name in names:
            args.extend([paths[name], name])
        if compare:
            args.insert(0, "--compare")
        job = subprocess.run([*runner, *args], cwd=tmp, text=True, stdout=subprocess.PIPE)
        if job.returncode:
            print(job.stdout, file=sys.stderr)
            job.check_returncode()
        verify(job.stdout, names, plan)
        stores = {}
        for route, folder in leaves(Path(tmp), names, plan):
            if compare:
                history = (folder / "mirror/history").read_bytes()
                if not history:
                    raise ValueError(f"No checkpoint history for {route}")
                stores[route] = (route, "history", history)
            for bank in ("live", "mirror"):
                files = list((folder / bank).glob("*.save"))
                if not files:
                    raise ValueError(f"No {bank} banks for {names}")
                for path in files:
                    stat = path.stat()
                    identity = (stat.st_dev, stat.st_ino)
                    if identity in stores:
                        raise ValueError("Branches share a writable bank")
                    stores[identity] = (route, bank, path.name, path.read_bytes() if compare else None)
        return job.stdout, Counter(stores.values())


def main(args):
    compare = args[:1] == ["--compare"]
    direct = args[:1] == ["--separate"]
    runner = list(args[1:] if compare or direct else args)
    paths = {}
    while runner and runner[-1].endswith(".txt"):
        path = Path(runner.pop())
        if not re.fullmatch(r"[a-z][a-z0-9]*", path.stem) or path.stem in paths:
            raise ValueError(f"Bad or repeated route {path}")
        paths[path.stem] = path
    if not runner or not paths:
        raise ValueError("Pass a runner and at least one recording")
    runner[-1] = str(Path(runner[-1]).resolve())
    records = {name: path.read_bytes() for name, path in paths.items()}
    plan = schedule(records, direct)
    saved = 0
    with tempfile.TemporaryDirectory() as parent:
        # Never give different processes a moving source of commands.
        for name, raw in records.items():
            path = Path(parent).resolve() / (name + ".txt")
            path.write_bytes(raw)
            paths[name] = path
        for names in batches(plan):
            if compare and len(names) == 1:
                continue
            start = time.monotonic()
            output, stores = run(runner, paths, names, plan, parent, compare)
            elapsed = time.monotonic() - start
            print(output, end="", flush=True)
            saved += sum(plan[n][1] for n in names[1:])
            if compare:
                start = time.monotonic()
                expect, banks = Counter(), Counter()
                for name in names:
                    text, files = run(runner, paths, [name], plan, parent, compare)
                    expect.update(text.splitlines())
                    banks.update(files)
                actual = Counter(row for row in output.splitlines() if not row.startswith("Opening "))
                if actual != expect or stores != banks:
                    raise ValueError(f"Different journal, save or bank results for {names}")
                print(f"PASS {len(names)} routes, direct {time.monotonic()-start:.2f}s, joined {elapsed:.2f}s")
    if compare and not saved:
        raise ValueError("No shared opening compared")
    print(f"PASS save matrix, {saved:,} identical opening commands shared")


if __name__ == "__main__":
    main(sys.argv[1:])
