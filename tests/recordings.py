"""Check reuse, tampering, regeneration and interruptions on a tiny local set."""
import csv
import hashlib
import json
import lzma
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from segment import read_waybells
import pair_travel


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


def must_refuse(test, *args):
    try:
        test(*args)
    except ValueError:
        return
    raise AssertionError("Mismatched travel recordings were accepted")


def journeys():
    row = dict.fromkeys(pair_travel.SAME + pair_travel.TIMES, "0")
    row.update(frame="0", ms="7", area="7", command_to_swap_ms="6", upload_bytes="2048",
               gate_fallback="1", rss_kib="1000")
    second = dict(row, frame="1", source_area="7", gate_fallback="0", upload_bytes="0")
    a = [row, second]
    b = [dict(row, ms="4", command_to_swap_ms="3"), second]
    totals, changes = pair_travel.match(a, b, 2)
    assert totals[0]["ms"] == 14 and totals[1]["ms"] == 11 and len(changes) == 1
    for bad in ({"tris": "2"}, {"width": "640"}, {"source_area": "8"}, {"save_ms": ".1"},
                {"ms": "inf"}, {"frame": "0"}, {"upload_bytes": "-4096"}, {"command_to_swap_ms": "9"}):
        must_refuse(pair_travel.match, a, [row, dict(second, **bad)], 2)
    must_refuse(pair_travel.match, a, b[:1], 2)
    must_refuse(pair_travel.match, a, b, 3)
    with tempfile.TemporaryDirectory() as directory:
        first, later = (Path(directory) / k for k in ("before", "after"))
        for directory in (first, later):
            directory.mkdir()
            files = {"roost.txt": b"0 0 0 0 0 0\n"*4, "dawn-0-1.save": b"synthetic bank"}
            for name, data in files.items():
                (directory / name).write_bytes(data)
            details = dict(route="roost", frames=2, start=4, whole=6, marker="aBell", arm=directory.name,
                           files={k: hashlib.sha256(v).hexdigest() for k, v in files.items()})
            (directory / "segment.json").write_text(json.dumps(details))
            with directory.with_suffix(".csv").open("w", newline="") as frames:
                log = csv.DictWriter(frames, fieldnames=list(row))
                log.writeheader()
                log.writerows(a if directory == first else b)
        assert pair_travel.inputs(first)[1] == pair_travel.inputs(later)[1]
        pair_travel.compare(first, later)
        must_refuse(pair_travel.compare, first, first)
        details["marker"] = "somewhereElse"
        (later / "segment.json").write_text(json.dumps(details))
        must_refuse(pair_travel.compare, first, later)
        (first / "roost.txt").write_bytes(b"changed")
        must_refuse(pair_travel.inputs, first)
        (later / "dawn-0-1.save").write_bytes(b"changed")
        must_refuse(pair_travel.inputs, later)
    print("PASS paired travel inputs, submissions, saves, timing and rejected mismatches")


def check():
    waits()
    journeys()
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for name in ("tests", "tools", "build"):
            (root / name).mkdir()
        for name in ("trace.sh", "replays.sh", "journeys.sh", "tour.py", "views.py", "visor.py"):
            shutil.copy(Path("tools") / name, root / "tools")
        (root / "tests/routes.txt").write_text("inscribe\n")
        game = root / "build/adventure"
        scratch = root / "isolated travelers"
        scratch.mkdir()
        game.write_text("""#!/bin/sh
set -eu
echo "$2" >>calls
case "$1" in
    "$TMPDIR/"*) ;;
    *) exit 29 ;;
esac
test ! -e interrupt || test "$2" != inscribe
if test -e brief && test "$2" = ridge; then n=3; else n=4; fi
printf '%d\\t%d\\t0\\t0\\t2\\t2\\t0\\t-1\\t-1\\t-1\\t0\\t0\\t0\\t0\\t0\\t-1\\t\\t\\t\\t\\n' "$n" "$n" >"$1/visits.tsv"
printf '2\\t0\\t0\\t0\\tOrrin\\tThe bell is ringing.\\n' >"$1/spoken.tsv"
if test -e late && test "$2" = ridge; then
    printf '7\\t0\\t0\\t0\\tOrrin\\tLate!\\n' >>"$1/spoken.tsv"
fi
printf '0 0 0 0\\n0 0 0 0\\n0 0 0 0\\n0 0 0 0\\n' >"$1/$3"
printf 'high 0 0 0 0 0\\nlater 1 0 0 0 0\\n' >"$1/points.txt"
if test -e short && test "$2" = ridge; then
    : >"$1/$3"
fi
if test -e repeat && test "$2" = ridge; then
    echo 'high 1 0 0 0 0' >>"$1/points.txt"
fi
if test ! -e silent || test "$2" != ridge; then
    echo "PASS $2 flags=aa coins=12 XP=220"
fi
""")
        game.chmod(0o700)
        os.utime(game, (1, 1))
        log = root / "calls"

        def run(expect, force=False, fail=False):
            before = log.stat().st_size if log.exists() else 0
            command = subprocess.run(
                ["bash", "tools/trace.sh"], cwd=root, capture_output=True,
                env=dict(os.environ, JOBS="1", RECORD_AGAIN=str(int(force)), TMPDIR=str(scratch)),
            )
            assert bool(command.returncode) == fail, command.stderr
            assert (log.stat().st_size != before) == expect, command.stdout
            assert not list(scratch.iterdir())
            assert not list((root / "build").glob("traces.*"))

        run(True)
        run(False)
        # Identical bytes after a relink should not replay the whole roster.
        previous = game.read_bytes()
        game.write_bytes(previous)
        assert game.stat().st_mtime_ns >= (root / "build/points.txt").stat().st_mtime_ns
        run(False)
        run(True, force=True)
        run(False)
        for name in ("inscribe.txt", "visor-points.txt", "points.txt", "visits.tsv", "spoken.tsv", ".recordings.sha256"):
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
        # The dispatcher treats these as control words or runs them in a
        # separate fixture. Reject collisions before starting the producer.
        roster = root / "tests/routes.txt"
        for reserved in ("check0", "checkriver", "start", "finish", "groups", "flagarch", "inscribe"):
            roster.write_text(f"inscribe\n{reserved}\n")
            run(False, fail=True)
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
        late = root / "late"
        late.touch()
        run(True, fail=True)
        assert not (root / "build/ridge.txt").exists()
        late.unlink()
        silent = root / "silent"
        silent.touch()
        run(True, fail=True)
        assert not (root / "build/ridge.txt").exists()
        silent.unlink()
        run(True)
        run(False)
        assert (root / "build/ridge.txt").is_file()
        # A producer can report success without writing a route. A late
        # failure while staging must leave every prior file untouched.
        good = {p: p.read_bytes() for p in (root / "build").glob("*") if p.is_file()}
        for name in ("short", "brief"):
            flag = root / name
            flag.touch()
            run(True, force=True, fail=True)
            assert all(p.read_bytes() == data for p, data in good.items())
            flag.unlink()
            run(False)
        packing(root)
    print("PASS recording reuse, forced recording, content and recipe changes, duplicate names, interruption and repair")


if __name__ == "__main__":
    check()
