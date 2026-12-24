"""Film everybody in the valley, and see that they move like people. See tests/film.c."""
import os
import subprocess
import sys
import tempfile

from fresh import fresh

fresh("build/film")
with tempfile.TemporaryDirectory() as folder:
    run = subprocess.run(["build/film", "--hidden", "--width", "640", "--bench", folder + "/a.csv", "--trace", "build/hunt.txt", "--frames", "5"],
                         env=dict(os.environ, FILM=folder, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy"), capture_output=True, text=True)
lines = run.stdout.splitlines()
print("\n".join(line for line in lines if any(w in line for w in ("jumps", "snaps", "like a post", "nobody", "PASS", "FAIL"))) or run.stderr[-600:])
sys.exit(run.returncode)
