"""Check reuse, tampering, regeneration and interruptions on a tiny local set."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def check():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for name in ("tests", "tools", "build"):
            (root / name).mkdir()
        for name in ("trace.sh", "replays.sh", "tour.py", "views.py", "visor.py"):
            shutil.copy(Path("tools") / name, root / "tools")
        (root / "tests/routes.txt").write_text("inscribe\n")
        game = root / "build/adventure"
        game.write_text("""#!/bin/sh
set -eu
echo "$2" >>calls
test ! -e interrupt || test "$2" != inscribe
printf '0 0 0 0\\n0 0 0 0\\n0 0 0 0\\n0 0 0 0\\n' >"$1/$3"
printf 'high 0 0 0 0 0\\nlater 1 0 0 0 0\\n' >"$1/points.txt"
""")
        game.chmod(0o700)
        os.utime(game, (1, 1))
        log = root / "calls"

        def run(expect, force=False, fail=False):
            before = log.stat().st_size if log.exists() else 0
            command = subprocess.run(
                ["bash", "tools/trace.sh"], cwd=root, capture_output=True,
                env=dict(os.environ, JOBS="1", RECORD_AGAIN=str(int(force))),
            )
            assert bool(command.returncode) == fail, command.stderr
            assert (log.stat().st_size != before) == expect, command.stdout

        run(True)
        run(False)
        run(True, force=True)
        run(False)
        for name in ("inscribe.txt", "visor-points.txt", "points.txt", ".recordings.sha256"):
            f = root / "build" / name
            original = f.read_bytes()
            f.write_bytes(original + b"x")
            run(True)
            assert f.read_bytes() == original
            run(False)
        (root / "build/visor.txt").unlink()
        run(True)
        for f in (game, root / "tools/views.py", root / "tools/tour.py"):
            with f.open("a") as out:
                out.write("\n# Different input\n")
            run(True)
            run(False)
        flag = root / "interrupt"
        flag.touch()
        (root / "tests/routes.txt").write_text("inscribe\nridge\n")
        run(True, fail=True)
        assert not (root / "build/ridge.txt").exists()
        flag.unlink()
        run(True)
        run(False)
        assert (root / "build/ridge.txt").is_file()
    print("PASS recording reuse, forced recording, content and recipe changes, interruption and repair")


if __name__ == "__main__":
    check()
