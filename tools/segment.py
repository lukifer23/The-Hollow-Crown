"""Prove and export a shorter, seeded replay for supervised iteration only.

Run after ./build.sh package and ./build.sh build/segment.
Example: python3 tools/segment.py odyssey sixDays build/storm-check
The output contains synthetic travelers. Keep it outside the installation.
"""
import argparse
import fcntl
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
from fresh import fresh


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_waybells(raw, marker):
    """Wait over two destinations and reconsider a third. Only in a copy."""
    blank = b"0 0 0 0 0 0\n"

    def tap(number):
        return f"0 0 {number} {number} 0 0\n".encode() + blank

    # Two ticks per frame. Find whole visits by the *buttons*, so a longer
    # walk to the door doesn't move the pause onto an unrelated command.
    lines = raw.splitlines(keepends=True)
    split = 2 * marker
    suffix = b"".join(lines[split:])
    accept, right, left = tap(1), tap(32), tap(16)
    positions = []
    for times in (1, 3, 5):
        visit = accept + right * times + accept
        if suffix.count(visit) != 1:
            raise ValueError(f"Expected exactly one bell visit with {times} right presses")
        offset = suffix.index(visit)
        if offset and suffix[offset-1:offset] != b"\n":
            raise ValueError("A bell press must begin on a complete command")
        positions.append(split + suffix[:offset].count(b"\n"))
    mill, wood, home = positions
    if not (mill + 6 < wood and wood + 10 < home):
        raise ValueError("The three bell visits changed order")
    # Waver briefly on the way to Blackroot. On the way back, spend
    # enough time on another destination to leave a partial preparation.
    for i, extra in [(home + 2, right + blank * 44 + left),
                     (wood + 8, blank * 120),
                     (wood + 4, blank * 16 + left + right),
                     (mill + 4, blank * 120)]:
        lines[i:i] = [extra]
    return b"".join(lines)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("route", choices=["adventure", "visor", *Path("tests/routes.txt").read_text().split()])
    cli.add_argument("marker")
    cli.add_argument("output", type=Path)
    cli.add_argument("--read-waybells", action="store_true",
                     help="Roost diagnostic only. Add two one-second waits and two changes of mind.")
    args = cli.parse_args()
    if args.read_waybells and (args.route, args.marker) != ("roost", "markedInChalk"):
        cli.error("--read-waybells needs roost markedInChalk")
    if args.output.exists():
        cli.error("Choose a new output directory")
    lock = open("build/.lock", "a")
    fcntl.flock(lock, fcntl.LOCK_EX)
    fresh("build/segment", "build/crown", "build/arm/crown")
    name = args.route
    verify = {"adventure": "story", "visor": "inscribe"}.get(name, name)
    trace = Path(f"build/{name}.txt")
    points = Path("build/points.txt" if name == "adventure" else f"build/{name}-points.txt")
    marker = [int(f) for line in points.read_text().splitlines()
              for key, f, *_ in [line.split()] if key == args.marker]
    if len(marker) != 1:
        cli.error("Choose a unique named moment in the journey")
    raw = trace.read_bytes()
    package = Path("build/hollow-crown-preview")
    with tarfile.open(package / "journeys.tar.xz") as archive:
        if archive.extractfile(trace.name).read() != raw:
            cli.error("Recording has changed since packaging")
    executable = sha((package / "crown").read_bytes())
    if executable != sha(Path("build/arm/crown").read_bytes()):
        cli.error("ARM build has changed since packaging")
    with tempfile.TemporaryDirectory(dir="build") as tmp:
        work = Path(tmp)
        original = raw
        if args.read_waybells:
            raw = read_waybells(original, marker[0])
            trace = work / "roost.txt"
            trace.write_bytes(raw)
        run = subprocess.run([Path("build/segment").resolve(), trace.resolve(), verify,
                              str(marker[0])], cwd=work, stdout=subprocess.PIPE, check=True)
        start, frames, offset = map(int, run.stdout.splitlines()[-1].split())
        dest = work / "seed"
        assert frames > 0 and 0 < start <= marker[0] < start + frames
        assert raw[:offset].count(b"\n") == 2 * start and raw[offset:].count(b"\n") == 2 * frames
        local = dest / trace.name
        local.write_bytes(raw[offset:])
        subprocess.run(["build/crown", "--hidden", "--width", "480", "--bench", work / "frames.csv",
                        "--seed", dest, "--trace", local, "--frames", str(frames), "--verify-" + verify],
                       check=True)
        with (work / "frames.csv").open() as stream:
            assert sum(1 for _ in stream) == frames + 1
        files = {p.name: sha(p.read_bytes()) for p in dest.iterdir()}
        report = dict(route=name, verify=verify, marker=args.marker, start=start, frames=frames,
                      whole=start + frames, arm=executable, recording=sha(raw), files=files)
        if args.read_waybells:
            # Preserve both identities. Never count the variation as
            # footage or timings of a straight packaged journey.
            report.update(diagnostic="read-waybells", packaged=sha(original))
        (dest / "segment.json").write_text(json.dumps(report, sort_keys=True, indent=2) + "\n")
        shutil.copytree(dest, args.output)
        print(f"PASS {name}, both banks match. Start at frame {start}, replay {frames} of {start + frames}.")


if __name__ == "__main__":
    main()
