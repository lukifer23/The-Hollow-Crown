"""Audit XP and practice against the ordinary recordings made by make trace."""
import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from gzip import compress
from pathlib import Path
import os
import subprocess
import tempfile


def require(ok, *why):
    if not ok:
        raise ValueError(why)


def reconcile(name, visits, rows):
    # Only a change of traveler may change practice without an award.
    # Journal visits freeze the actual traveler at every XP gain.
    entered, xp = set(), Counter()
    last = 0
    for row in visits.splitlines():
        values = row.split(b"\t")
        end, span, a, b = map(int, values[:4])
        require(end == last + span, name, "gap", last, end)
        last = end
        if a < 0 or b < 0:
            entered.add(end)
        if int(values[10]):
            xp[end] = int(values[10])

    totals, net = Counter(), Counter()
    sources, changes = [], set()
    previous = 0
    for row in rows.splitlines():
        tick, kind, field, start, finish, unit, effect = row.split("\t")
        tick, start, finish = int(tick), int(start), int(finish)
        require(previous <= tick <= last and tick > 0, name, tick, last)
        previous = tick
        key = tick, field
        if kind == "award":
            require(0 <= finish <= start and unit and effect, name, row)
            totals[key] += finish
            sources.append((tick, field, start, finish, unit, effect, "", "", "", ""))
        elif kind == "change":
            require(tick in entered and key not in totals, name, "unexplained change", row)
            changes.add(tick)
        else:
            require(kind == "net" and key not in net, name, "unsettled award", row)
            net[key] = finish - start
            sources.append((tick, field, "", "", "", "", start, finish, unit, effect))
    require(net == totals, name, "net change differs from grants", net - totals, totals - net)
    gains = Counter({t: n for (t, field), n in net.items() if field == "XP"})
    require(gains == xp, name, "XP mismatch", gains - xp, xp - gains)
    return sources, last, sum(xp.values()), len(changes)


def match(name, records):
    with tempfile.TemporaryDirectory() as d:
        folder = Path(d)
        stages = ["start", "finish"] if name == "adventure" else [name]
        for stage in stages:
            run = subprocess.run(
                ["bash", "-ec", 'source tools/replays.sh; runJourneyCase "$@"',
                 "witness", stage, folder / "log", "build/gains", d, stage, "route"],
                env=dict(os.environ, CROWN_VISITS="1", XDG_DATA_HOME=d),
                text=True, stdout=subprocess.PIPE)
            require(run.returncode == 0, name, stage, run.stdout)
        points = "points.txt" if name == "adventure" else name + "-points.txt"
        for local, original in [("route", name + ".txt"), ("points.txt", points)]:
            require((folder / local).read_bytes() == (Path("build") / original).read_bytes(),
                    name, "changed", local)
        for book in records:
            require((folder / book).read_bytes() == records[book][name], name, book)
        return reconcile(name, records["visits.tsv"][name], (folder / "gains.tsv").read_text())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new .tsv.gz report")
    parser.add_argument("routes", nargs="*", help="default to all independent recordings")
    parser.add_argument("--jobs", type=int, choices=range(1, 7), default=2)
    args = parser.parse_args()
    choices = ["adventure", *Path("tests/routes.txt").read_text().splitlines()]
    names = args.routes or choices
    require(set(names) <= set(choices) and len(set(names)) == len(names), "check journey names")
    require(not args.output.exists(), "choose a new file", args.output)
    subprocess.run(["bash", "tools/trace.sh", "--verify"], check=True)
    books = {}
    for file in ("visits.tsv", "spoken.tsv"):
        records = books[file] = defaultdict(bytearray)
        for name in names:
            records[name] = bytearray()
        with (Path("build") / file).open("rb") as stream:
            for line in stream:
                trip, row = line.split(b"\t", 1)
                records[trip.decode()].extend(row)
    result = ["route\ttick\tskill\tasked\tapplied\tsite\tfunction\tbefore\tafter\toldDepth\tnewDepth\n"]
    with ThreadPoolExecutor(args.jobs) as pool:
        for name, (rows, ticks, xp, loads) in zip(names, pool.map(lambda n: match(n, books), names)):
            for row in rows:
                result.append(name + "\t" + "\t".join(map(str, row)) + "\n")
            print(name, ticks, "ticks,", xp, "XP,", loads, "traveler changes excluded")
    with args.output.open("xb") as out:
        out.write(compress("".join(result).encode(), mtime=0))


if __name__ == "__main__":
    main()
