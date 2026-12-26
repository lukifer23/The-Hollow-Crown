"""Check reuse, tampering, regeneration and interruptions on a tiny local set."""
import hashlib
import lzma
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from segment import read_waybells


def packing(root):
    dest = root / "build/hollow-crown-preview"
    dest.mkdir()
    packed = dest / "journeys.tar.xz"
    stamp = root / "build/.journeys.sha256"
    raw = root / "build/inscribe.txt"
    program = root / "tools/journeys.sh"

    def pack(reuse=False, fail=False):
        command = subprocess.run(["bash", "tools/journeys.sh"], cwd=root, capture_output=True)
        assert bool(command.returncode) == fail, command.stderr
        assert (b"Verified the full archive" in command.stdout) == reuse, command.stdout

    pack()
    original = packed.read_bytes()
    fields = (dest / "journeys.list").read_text().splitlines()
    assert [line.split()[0] for line in fields] == ["adventure", "inscribe", "ridge", "visor"]
    pack(True)
    packed.write_bytes(original[:-1])
    pack()
    assert original == packed.read_bytes()
    with program.open("a") as output:
        output.write("\n# Change packing instructions\n")
    pack()
    pack(True)
    # Even matching receipt bytes and a valid XZ stream are insufficient.
    # The complete decoded stream must still match the current tar.
    packed.write_bytes(lzma.compress(lzma.decompress(original) + b"extra"))
    receipt = subprocess.check_output(
        ["sha256sum", "tools/journeys.sh", "build/hollow-crown-preview/journeys.tar.xz"], cwd=root,
    )
    stamp.write_bytes(receipt)
    pack()
    assert original == packed.read_bytes()
    before = raw.read_bytes()
    raw.write_bytes(before + b"1 2 3 4\n")
    pack(fail=True)
    assert packed.read_bytes() == original and not list(root.glob("build/packing.*"))
    raw.write_bytes(before.replace(b"0", b"1", 1))
    pack()
    assert packed.read_bytes() != original
    assert hashlib.sha256(raw.read_bytes()).hexdigest() in (dest / "journeys.list").read_text()
    pack(True)
    print("PASS complete tar comparison, recovery from damaged archive and changed recordings")


def waits():
    tick = b"0 0 0 0 0 0\n"
    a = b"0 0 1 1 0 0\n" + tick
    r = b"0 0 32 32 0 0\n" + tick
    l = b"0 0 16 16 0 0\n" + tick
    first, second, third = [a + r * n + a + tick * 4 for n in (1, 3, 5)]
    before = first + tick
    after = first + second + third
    expected = (before + a + r + tick * 120 + a + tick * 4 +
                a + r + tick * 16 + l + r + r * 2 + tick * 120 + a + tick * 4 +
                a + r + tick * 44 + l + r * 5 + a + tick * 4)
    assert read_waybells(before + after, 5) == expected
    for broken in (third + first + second, first + second, first + after, b"1" + after):
        try:
            read_waybells(broken, 0)
        except ValueError:
            continue
        raise AssertionError("Accepted an ambiguous or missing waybell visit")


def check():
    waits()
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for name in ("tests", "tools", "build"):
            (root / name).mkdir()
        for name in ("trace.sh", "replays.sh", "journeys.sh", "tour.py", "views.py", "visor.py"):
            shutil.copy(Path("tools") / name, root / "tools")
        (root / "tests/routes.txt").write_text("inscribe\n")
        game = root / "build/adventure"
        game.write_text("""#!/bin/sh
set -eu
echo "$2" >>calls
test ! -e interrupt || test "$2" != inscribe
printf '0 0 0 0\\n0 0 0 0\\n0 0 0 0\\n0 0 0 0\\n' >"$1/$3"
printf 'high 0 0 0 0 0\\nlater 1 0 0 0 0\\n' >"$1/points.txt"
if test -e repeat && test "$2" = ridge; then
    echo 'high 1 0 0 0 0' >>"$1/points.txt"
fi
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
        repeat = root / "repeat"
        repeat.touch()
        run(True, fail=True)
        assert not (root / "build/ridge.txt").exists()
        repeat.unlink()
        run(True)
        run(False)
        assert (root / "build/ridge.txt").is_file()
        packing(root)
    print("PASS recording reuse, forced recording, content and recipe changes, duplicate names, interruption and repair")


if __name__ == "__main__":
    check()
