"""Which main stories need somebody beaten? The README and the booklet say two fights.

Plays every recorded journey back with tests/peace.c. If this list changes, the
words have to change with it.
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

fresh("build/peace", folders=("src/game", "src/platform", "src/audio"))
fights = {("The Bell That Rang at Dawn", "Face the stone hound"),
          ("The Bell That Rang at Dawn", "Return to the brass keeper"),
          ("The Hour They Kept", "Return a beam at the sun")}  # Or a shield at the three mirrors. See vesper.c
page = Path("src/render/contents.c").read_text().split("static const char *storyKind(int id) {")[1]
page = page.split('return "The Age of Dawn"')[0]
main = re.findall(r"case (Q_\w+):", page)
names = dict(re.findall(r'\[(Q_\w+)\] = "([^"]+)"', Path("src/game/journal.c").read_text()))
roads = [str(Path("build") / (p.name[:-11] + ".txt")) for p in sorted(Path("build").glob("*-points.txt"))]
roads = [r for r in roads if Path(r).exists()]
assert len(roads) > 150, "Record the journeys first"
with tempfile.TemporaryDirectory() as room:
    run = subprocess.run(["build/peace", room, *roads], capture_output=True, text=True)
assert run.returncode == 0, run.stderr[-600:]
rows = [line.split("\t") for line in run.stdout.splitlines()]
titles = {names[q] for q in main if q in names}
assert len(main) == len(titles) == 24, (len(main), len(titles), [q for q in main if q not in names])
unseen = [r[2] for r in rows if r[0] == "story" and r[2] in titles and r[3] == "0"]
assert not unseen, ("Never played", unseen)
found = {(r[2], r[3]) for r in rows if r[0] == "fight" and r[2] in titles}
if found != fights:
    sys.exit(f"FAIL these changed: {sorted(found ^ fights)}")
print(f"PASS {len(titles)} main stories and Age of Dawn stories. Two fights in the first, and a choice with Vesper")
