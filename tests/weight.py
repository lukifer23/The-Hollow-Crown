"""How much each stretch of country asks of the handheld.

On a real Tekko a frame under 30,000 triangles is almost never late. Over
35,000, one in four is. So a busy view in each place has a limit, and a longer
story or a prettier tree has to fit inside it. See docs/VALIDATION.md.
"""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile

LIMITS = {0: ("Hearthvale", 45500), 7: ("Windmere", 41000), 8: ("Bellwater", 32500), 10: ("The White Spine", 31000),
          13: ("Blackroot", 43500), 31: ("Bellbough", 48000), 33: ("The Drowned March", 35500)}
trace = Path("build/readyornot.txt")
with tempfile.TemporaryDirectory() as folder:
    out = Path(folder, "run.csv")
    subprocess.run(["build/crown", "--hidden", "--bench", out, "--width", "480", "--trace", trace,
                    "--frames", str(len(trace.read_text().splitlines()) // 2)], check=True, capture_output=True)
    seen = {}
    with out.open() as lines:
        for row in csv.DictReader(lines):
            seen.setdefault(int(row["area"]), []).append(int(row["tris"]))
heavy = False
for area, (name, limit) in LIMITS.items():
    counts = sorted(seen[area])
    assert len(counts) > 500, name
    busy = counts[len(counts) * 95 // 100]
    heavy |= busy > limit
    print(f"{'FAIL' if busy > limit else 'PASS'} {name}: {busy:,} triangles in a busy view, {limit:,} allowed")
sys.exit(heavy)
