"""Review a verified recording set once, or just the listed journeys."""
from collections import Counter
from pathlib import Path
import subprocess
import sys
import tempfile

from fresh import fresh


def main(selected):
    fresh("build/menureview")
    if Path("tests/menureview.c").stat().st_mtime > Path("build/menureview").stat().st_mtime:
        sys.exit("Rebuild build/menureview")
    verify = ["bash", "tools/trace.sh", "--verify"]
    subprocess.run(verify, check=True)
    roster = ["adventure", *Path("tests/routes.txt").read_text().splitlines(), "visor"]
    routes = selected or roster
    if len(routes) != len(set(routes)) or not set(routes) <= set(roster):
        sys.exit("Only distinct, recorded journeys are accepted")
    token = Path("build/.recordings.sha256").read_bytes()
    visits, ink = Counter(), Counter()
    pages = None
    ticks = 0
    for route in routes:
        source = Path("build", route + ".txt")
        name = {"adventure": "story", "visor": "inscribe"}.get(route, route)
        with tempfile.TemporaryDirectory() as tmp:
            log = subprocess.check_output(["build/menureview", source, tmp, name], text=True)
        lines = log.splitlines()
        if not lines or not lines[-1].startswith("END "):
            sys.exit(f"{route} did not finish")
        count, play, last = map(int, lines[-1].split()[1:])
        expected = set(range(last + 1)) - {play}
        if count != source.read_bytes().count(b"\n") or pages is not None and expected != pages:
            sys.exit(f"Command count or page list changed in {route}")
        pages = expected
        ticks += count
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
    print(f"PASS {len(routes)} routes, {ticks} ticks, {len(visits)} pages, "
          f"{sum(visits.values())} menu ticks, {sum(ink.values())} with text")
    print("Play, art, contrast and comprehension need separate checks")


if __name__ == "__main__":
    main(sys.argv[1:])
