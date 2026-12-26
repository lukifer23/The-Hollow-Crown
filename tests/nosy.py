"""Look at everything within reach, in any order, from every moment of every journey. See tests/mash.c.

nosy.py [VISITS [AT_ONCE [SEED [BEFORE]]]]    how many things each child looks at, how many journeys run together, and the shuffle

BEFORE is the last release's package. With that, it plays every journey that's
new or has changed since, and a third of the others. Which third goes by SEED,
so use the release's number, and three in a row cover everything. Leave BEFORE
off to play them all, and do that for a release that's only for reliability.
"""
from concurrent.futures import ThreadPoolExecutor
import io
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import tempfile

visits = sys.argv[1] if len(sys.argv) > 1 else "20"
together = int(sys.argv[2]) if len(sys.argv) > 2 else 4
seed = sys.argv[3] if len(sys.argv) > 3 else "1"
names = ["adventure", "visor"] + Path("tests/routes.txt").read_text().split() # New ones go on the end, so everybody keeps their number
everybody = len(names)
if len(sys.argv) > 4:
    with tarfile.open(sys.argv[4]) as package:
        files = {m.name: package.extractfile(m).read() for m in package if m.isfile()}
    for name, data in list(files.items()):
        if name.endswith("journeys.tar.xz"): # Since 1.34 they've gone together
            with tarfile.open(fileobj=io.BytesIO(data)) as inside:
                files.update({m.name: inside.extractfile(m).read() for m in inside if m.isfile()})
    before = {Path(name).stem: data for name, data in files.items() if name.endswith(".txt")}
    assert len(before) > 100, "That isn't a package with the journeys in it"
    fresh = [n for n in names if before.get(n) != Path(f"build/{n}.txt").read_bytes()]
    names = [n for i, n in enumerate(names) if n in fresh or i % 3 == int(seed) % 3]
    print(f"{len(fresh)} new or changed: {' '.join(fresh)}")

def play(name):
    with tempfile.TemporaryDirectory() as folder:
        run = subprocess.run(["build/nosy", folder, os.path.abspath(f"build/{name}.txt"), seed, "nosy", visits], capture_output=True, text=True)
    return run.returncode, (run.stdout + run.stderr)[-900:]

with ThreadPoolExecutor(together) as pool:
    results = list(pool.map(play, names))
failed = [text for code, text in results if code]
print("\n".join(failed))
things = moments = 0
for _, text in results:
    if found := re.search(r"(\d+) things from (\d+) moments", text):
        things, moments = things + int(found[1]), moments + int(found[2])
assert moments > 1000
print(f"{'FAIL' if failed else 'PASS'} {things:,} things looked at in any order, from {moments:,} moments in {len(results)} journeys of {everybody}")
sys.exit(bool(failed))
