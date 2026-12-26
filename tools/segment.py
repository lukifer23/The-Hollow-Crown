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


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("route", choices=["adventure", "visor", *Path("tests/routes.txt").read_text().split()])
    cli.add_argument("marker")
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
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
        (dest / "segment.json").write_text(json.dumps(report, sort_keys=True, indent=2) + "\n")
        shutil.copytree(dest, args.output)
        print(f"PASS {name}, both banks match. Start at frame {start}, replay {frames} of {start + frames}.")


if __name__ == "__main__":
    main()
