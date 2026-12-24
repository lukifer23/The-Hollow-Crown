"""Look at everything within reach, in any order, from every moment of every journey. See tests/mash.c.

nosy.py [VISITS [AT_ONCE [SEED]]]    how many things each child looks at, how many journeys run together, and the shuffle
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

visits = sys.argv[1] if len(sys.argv) > 1 else "20"
together = int(sys.argv[2]) if len(sys.argv) > 2 else 4
seed = sys.argv[3] if len(sys.argv) > 3 else "1"
names = Path("tests/routes.txt").read_text().split() + ["adventure", "visor"]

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
print(f"{'FAIL' if failed else 'PASS'} {things:,} things looked at in any order, from {moments:,} moments in {len(results)} journeys")
sys.exit(bool(failed))
