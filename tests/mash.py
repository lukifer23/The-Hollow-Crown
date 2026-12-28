"""Press everything, from a different moment in every journey. See tests/mash.c.

mash.py [MINUTES [RUNS]]    simulated minutes per route and runs per route
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import subprocess
import sys
import tempfile

minutes = int(sys.argv[1]) if len(sys.argv) > 1 else 10
runs = int(sys.argv[2]) if len(sys.argv) > 2 else 1
if len(sys.argv) > 3 or min(minutes, runs) < 1:
    raise SystemExit("Use positive MINUTES and RUNS per route")
names = Path("tests/routes.txt").read_text().split() + ["adventure", "visor"]

def play(job):
    trial, i = job
    with tempfile.TemporaryDirectory() as folder:
        run = subprocess.run(["build/mash", folder, os.path.abspath(f"build/{names[i]}.txt"), str(max(100, len(names)) * trial + i), str(minutes)], capture_output=True, text=True)
    return run.returncode, (run.stdout + run.stderr)[-900:]

workers = int(os.environ.get("JOBS", max(1, (os.cpu_count() or 2) - 2)))
with ThreadPoolExecutor(workers) as pool:
    results = list(pool.map(play, [(c, i) for c in range(runs) for i in range(len(names))]))
failed = [text for code, text in results if code]
print("\n".join(failed[:5]))
print(f"{'FAIL' if failed else 'PASS'} {len(results)} input runs, {minutes} simulated minutes each, {len(failed)} failures")
sys.exit(bool(failed))
