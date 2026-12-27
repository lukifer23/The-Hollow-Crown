"""Spoil the saves from every moment of every journey. See tests/battered.c.

battered.py [EACH [SEED]]    how many times over for each save, and which ways
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

each = sys.argv[1] if len(sys.argv) > 1 else "8"
seed = sys.argv[2] if len(sys.argv) > 2 else "1"
names = Path("tests/routes.txt").read_text().split() + ["adventure", "visor"]

def spoil(name):
    with tempfile.TemporaryDirectory() as folder:
        run = subprocess.run(["build/battered", folder, os.path.abspath(f"build/{name}.txt"), seed, each], capture_output=True, text=True)
    return run.returncode, (run.stdout + run.stderr)[-900:]

# The longest first, or everybody waits for it at the end
names.sort(key=lambda n: -os.path.getsize(f"build/{n}.txt"))
workers = int(os.environ.get("JOBS", min(4, os.cpu_count() or 2)))
with ThreadPoolExecutor(workers) as pool:
    results = list(pool.map(spoil, names))
failed = [text for code, text in results if code]
print("\n".join(failed[:5]))
total = [sum(int(n) for _, text in results for n in re.findall(rf"(\d+) {what}", text)) for what in ("moments", "spoiled", "forged", "refused", "played")]
print("{} {} journeys, {:,} moments. {:,} spoiled saves, none opened. {:,} forged: {:,} refused and {:,} played safely".format("FAIL" if failed else "PASS", len(results), *total)
      if not failed else f"FAIL {len(failed)} of {len(results)} journeys")
sys.exit(bool(failed))
