"""Use the ordinary depth buffer on arrival and on the walk back to the rope."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

if sys.argv[1:] not in ([], ["--presets"]):
    raise SystemExit("Usage: bellview.py [--presets]")
with tempfile.TemporaryDirectory() as scratch:
    for width in ((320, 400, 640) if sys.argv[1:] else (480,)):
        subprocess.run(["build/bellview", "--hidden", "--width", str(width), "--bench",
                        str(Path(scratch) / f"{width}.csv"), "--frames", "1"],
                       env=dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="offscreen"),
                       check=True)
