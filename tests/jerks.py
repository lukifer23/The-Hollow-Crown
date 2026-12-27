"""Follow everything with joints through every journey, and look for anything
that's in one place and then another. See tests/jerks.c.

With "2 4", only the second quarter of the journeys, so that several can run at once.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from motion import Motion, partition

names = sorted(Path("tests/routes.txt").read_text().split() + ["adventure", "visor"])
if sys.argv[1:] == ["--remaining"]:
    names = sorted(partition(names)[1])
else:
    part, parts = map(int, sys.argv[1:3]) if len(sys.argv) > 2 else (0, 1)
    names = [name for i, name in enumerate(names) if i % parts == part % parts]
suite = Motion(names)
for name in names:
    trace = Path(f"build/{name}.txt")
    frames = len(trace.read_text().splitlines()) // 2
    with tempfile.TemporaryDirectory() as folder:
        run = subprocess.run(["build/jerks", "--hidden", "--width", "320", "--bench", folder + "/a.csv", "--trace", str(trace), "--frames", str(frames)],
                             env=dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy"), capture_output=True, text=True)
    assert run.returncode == 0, (name, run.stderr[-600:])
    suite.record(name, run.stdout, frames)
suite.finish()
