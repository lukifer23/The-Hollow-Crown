"""Use the ordinary depth buffer on arrival and on the walk back to the rope."""
import os
from pathlib import Path
import subprocess
import tempfile

with tempfile.TemporaryDirectory() as scratch:
    for width in (320, 400, 480, 640):
        subprocess.run(["build/bellview", "--hidden", "--width", str(width), "--bench",
                        str(Path(scratch) / f"{width}.csv"), "--frames", "1"],
                       env=dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="offscreen"),
                       check=True)
