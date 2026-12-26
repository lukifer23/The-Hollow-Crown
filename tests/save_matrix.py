"""Run the save matrix on every supplied route with a fresh, disposable store."""
from pathlib import Path
import subprocess
import sys
import tempfile

runner, traces = sys.argv[1:], []
while runner and runner[-1].endswith(".txt"):
    traces.append(Path(runner.pop()).resolve())
assert traces and runner
runner[-1] = str(Path(runner[-1]).resolve())
for path in reversed(traces):
    with tempfile.TemporaryDirectory() as work:
        subprocess.run([*runner, path, path.stem], cwd=work, check=True)
