"""Review a verified recording set once, or just the listed journeys."""
from collections import Counter
import argparse
import gzip
import hashlib
import json
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from fresh import fresh


def read_observations(lines, count):
    tables = {"TUNE": 5, "EFFECT": 4, "PURSE": 5, "MONEY": 12, "TILL": 9, "STAKE": 6, "DRAW": 4, "BILL": 4}
    rows = {k: [] for k in tables}
    for line in lines:
        kind, *values = line.split()
        if kind == "PAGE":
            continue
        if kind not in tables or len(values) != tables[kind]:
            raise ValueError(f"Unknown observation {line}")
        rows[kind].append(list(map(int, values)))
    if len(rows["MONEY"]) != 1 or not rows["TUNE"] or rows["TUNE"][0][0] != 1:
        raise ValueError("Missing account or opening music")
    for kind in ("TUNE", "PURSE"):
        last = 0
        for tick, *_ in rows[kind]:
            if not last < tick <= count:
                raise ValueError(f"Unordered {kind} tick {tick}")
            last = tick
    for _, _, off, _, _ in rows["TUNE"]:
        if off not in (0, 1):
            raise ValueError("Invalid mute flag")
    for _, first, events, quiet in rows["EFFECT"]:
        if not (1 <= first <= count and 0 <= quiet <= events):
            raise ValueError("Invalid sound count")
    active, peak, full, near, income, spent, credits, debits, calls, working, day, cap = rows["MONEY"][0]
    if not (0 <= full <= near <= active <= count and 0 <= peak <= cap and
            0 <= working <= calls <= count and day > 0):
        raise ValueError("Bad purse or trade clock")
    deltas = [end - start for _, _, _, start, end in rows["PURSE"]]
    if any(not 0 <= value <= cap for *_, start, end in rows["PURSE"] for value in (start, end)):
        raise ValueError("Out-of-range transfer")
    if (sum(max(d, 0) for d in deltas), -sum(min(d, 0) for d in deltas),
            sum(d > 0 for d in deltas), sum(d < 0 for d in deltas)) != (income, spent, credits, debits):
        raise ValueError("Unreconciled purse")
    withdrawals = Counter()
    for tick, business, amount, left in rows["DRAW"]:
        if not (1 <= tick <= count and amount > 0 and left >= 0):
            raise ValueError("Invalid collection")
        withdrawals[business] += amount
    bills = Counter()
    for tick, business, amount, left in rows["BILL"]:
        if not (1 <= tick <= count and business == 0 and amount > 0 and left >= 0):
            raise ValueError("Invalid delivery bill")
        bills[business] += amount
    for tick, _, stage, cash, alternate, rate in rows["STAKE"]:
        if not (1 <= tick <= count and stage > 0 and min(cash, alternate, rate) >= 0):
            raise ValueError("Invalid investment")
    for i, quote, added, wages, capped, at_limit, taken, left, carried in rows["TILL"]:
        if (min(quote, added, wages, capped, at_limit, taken, left) < 0 or quote != added + capped
                or added + carried != (taken + bills.pop(i, 0)) * day + left
                or at_limit > working or withdrawals.pop(i, 0) != taken):
            raise ValueError("Unreconciled business")
    if withdrawals or bills:
        raise ValueError("Missing account")
    return dict(ticks=count, **rows)


def main(selected):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--audit", type=Path, help="Save music, effect and account observations as new JSON.gz")
    parser.add_argument("--audio", type=Path, help="New directory for selected mono 22050 Hz signed 16-bit PCM")
    parser.add_argument("--hear", action="append", default=[], help="Record this route during the review. Repeatable.")
    parser.add_argument("routes", nargs="*")
    args = parser.parse_args(selected)
    if args.audit and args.audit.exists():
        sys.exit(f"Refusing to overwrite {args.audit}")
    selected = args.routes
    fresh("build/menureview")
    if any(Path("tests", f).stat().st_mtime > Path("build/menureview").stat().st_mtime
           for f in ("menureview.c", "roadbook.c", "roadbook.h")):
        sys.exit("Rebuild build/menureview")
    verify = ["bash", "tools/trace.sh", "--verify"]
    subprocess.run(verify, check=True)
    roster = ["adventure", *Path("tests/routes.txt").read_text().splitlines(), "visor"]
    routes = selected or roster
    if len(routes) != len(set(routes)) or not set(routes) <= set(roster):
        sys.exit("Only distinct, recorded journeys are accepted")
    hear = set(args.hear)
    if bool(hear) != bool(args.audio) or len(hear) != len(args.hear) or not hear <= set(routes):
        parser.error("Pair --audio with one --hear per distinct route in this review")
    if args.audio:
        args.audio.mkdir()
    token = Path("build/.recordings.sha256").read_bytes()
    visits, ink = Counter(), Counter()
    pages = None
    ticks = 0
    observations = {}
    for route in routes:
        source = Path("build", route + ".txt")
        commands = source.read_bytes().count(b"\n")
        name = {"adventure": "story", "visor": "inscribe"}.get(route, route)
        with tempfile.TemporaryDirectory() as tmp:
            extra = ["--pcm"] if route in hear else []
            log = subprocess.check_output(["build/menureview", source, tmp, name, *extra], text=True)
            if extra:
                with (Path(tmp) / "journey.pcm").open("rb") as pcm, (args.audio / f"{route}.pcm").open("xb") as out:
                    shutil.copyfileobj(pcm, out)
                    if out.tell() != 735 * commands:
                        sys.exit(f"Short or long audio recording in {route}")
        lines = log.splitlines()
        if not lines or not lines[-1].startswith("END "):
            sys.exit(f"{route} did not finish")
        count, play, last = map(int, lines[-1].split()[1:])
        expected = set(range(last + 1)) - {play}
        if count != commands or pages is not None and expected != pages:
            sys.exit(f"Command count or page list changed in {route}")
        pages = expected
        ticks += count
        observations[route] = read_observations(lines[:-1], count)
        for line in lines[:-1]:
            if line.startswith("PAGE "):
                page, n, labels = map(int, line.split()[1:])
                if page not in pages or not 0 <= labels <= n:
                    sys.exit(f"Bad totals in {route}")
                visits[page] += n
                ink[page] += labels
        print(f"PASS {route} {count} ticks", flush=True)
    subprocess.run(verify, check=True)
    if token != Path("build/.recordings.sha256").read_bytes():
        sys.exit("The recordings changed during the review")
    if not visits or not sum(ink.values()):
        sys.exit("No menu labels found")
    if set(routes) == set(roster) and visits.keys() != pages:
        sys.exit(f"Unvisited pages {sorted(pages - visits.keys())}")
    if args.audit:
        report = dict(recordings=hashlib.sha256(token).hexdigest(), journeys=observations)
        with args.audit.open("xb") as stream:
            stream.write(gzip.compress(json.dumps(report, separators=(",", ":")).encode(), mtime=0))
        cues = {r[1] for trip in observations.values() for r in trip["TUNE"]}
        sounds = {r[0] for trip in observations.values() for r in trip["EFFECT"]}
        print(f"PASS {len(cues)} requested themes, {len(sounds)} effect IDs and reconciled trade ticks")
    print(f"PASS {len(routes)} routes, {ticks} ticks, {len(visits)} pages, "
          f"{sum(visits.values())} menu ticks, {sum(ink.values())} with text")
    print("Play, art, contrast and comprehension need separate checks")


if __name__ == "__main__":
    main(sys.argv[1:])
