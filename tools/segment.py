"""Prove and export a shorter, seeded replay for supervised iteration only.

Run after ./build.sh package and ./build.sh build/segment.
Example: python3 tools/segment.py odyssey sixDays build/storm-check
The output contains synthetic travelers. Keep it outside the installation.
"""
import argparse
import fcntl
import hashlib
import io
import json
import re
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


def read_waybells(raw, marker, wait=60, reconsider=True):
    """Hold two selections for a fixed number of frames. Only in a copy."""
    if wait not in (0, 15, 30, 60):
        raise ValueError("Unexpected wait")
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
    changes = [(wood + 8, blank * (2 * wait)), (mill + 4, blank * (2 * wait))]
    if reconsider:
        changes.extend([(home + 2, right + blank * 44 + left),
                        (wood + 4, blank * 16 + left + right)])
    for i, extra in sorted(changes, reverse=True):
        lines[i:i] = [extra]
    return b"".join(lines)


def spans(points, first, through, more, total):
    """Resolve named, inclusive ends. The C runner uses exclusive ends."""
    if len(more) > 7:
        raise ValueError("Use at most eight windows")
    named = {}
    for line in points.splitlines():
        key, frame, *_ = line.split()
        named.setdefault(key, []).append(int(frame))

    def get(moment):
        key, plus, suffix = moment.partition("+")
        if not re.fullmatch(r"[A-Za-z0-9_-]+", key) or (plus and not suffix.isdecimal()):
            raise ValueError(f"Expected a marker or marker+frames, got {moment!r}")
        values = named.get(key, [])
        if len(values) != 1:
            raise ValueError(f"Expected one marker named {key}")
        return values[0] + int(suffix or 0)

    result = {}
    for item in [first + ":" + through, *more]:
        mark, sep, last = item.partition(":")
        if not sep or not re.fullmatch(r"[A-Za-z0-9_-]+", mark) or mark in result:
            raise ValueError("Each window needs a distinct name and an end")
        limit, end = get(mark), get(last) + 1
        if not 0 < limit < end <= total:
            raise ValueError(f"Outside recording or reversed window {item!r}")
        result[mark] = (limit, end)
    return result


def windows(args, work, trace, points, verify, raw, arm):
    total, odd = divmod(raw.count(b"\n"), 2)
    if odd or not raw.endswith(b"\n"):
        raise ValueError("Incomplete recording")
    chosen = spans(points.read_text(), args.marker, args.through, args.also, total)
    program = Path("build/segment").resolve()
    names = [f"{start}:{end}" for start, end in chosen.values()]
    run = subprocess.run([program, trace.resolve(), verify, *names], cwd=work,
                         stdout=subprocess.PIPE, check=True)
    receipts = run.stdout.splitlines()[-len(chosen):]
    export = work / "verified"
    export.mkdir()
    previous = set()
    fingerprint = sha(raw)
    for i, ((name, (limit, end)), row) in enumerate(zip(chosen.items(), receipts, strict=True)):
        start, frames, offset = map(int, row.split())
        if not (0 < start <= limit and start + frames == end and 0 < offset < len(raw)
                and raw[offset-1] == 10 and raw.count(b"\n", 0, offset) == 2 * start):
            raise ValueError(f"Invalid restart for {name}")
        if (start, end) in previous:
            raise ValueError(f"Two requests cover the same restart and end at {name}")
        previous.add((start, end))
        fragment = io.BytesIO(raw)
        fragment.seek(offset)
        for _ in range(2 * frames):
            if not fragment.readline():
                raise ValueError(f"Short recording at {name}")
        source = work / f"seed-{i}"
        dest = export / name
        if any(not re.fullmatch(r"dawn-[0-9]+-[01]\.save", p.name) or p.is_symlink()
               or not p.is_file() for p in source.iterdir()):
            raise ValueError("Unexpected seed file")
        source.rename(dest)
        local = dest / trace.name
        local.write_bytes(raw[offset:fragment.tell()])
        files = {p.name: sha(p.read_bytes()) for p in dest.iterdir()}
        info = dict(diagnostic="window", route=args.route, marker=name, recording=fingerprint,
                    start=start, end=end, frames=frames, whole=total, arm=arm, files=files)
        # Deliberately no --verify-ROUTE on a partial recording. The
        # simulator verified the full route and both banks at this end.
        (dest / "window.json").write_text(json.dumps(info, sort_keys=True, indent=2) + "\n")
    shutil.copytree(export, args.output)
    print(f"PASS {len(chosen)} verified windows from one {args.route} journey")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("route", choices=["adventure", "visor", *Path("tests/routes.txt").read_text().split()])
    cli.add_argument("marker")
    cli.add_argument("output", type=Path)
    cli.add_argument("--keep-frames", action="store_true",
                     help="Write the host benchmark alongside the segment as OUTPUT.csv.")
    choice = cli.add_mutually_exclusive_group()
    choice.add_argument("--bell-frames", type=int, choices=[15, 30, 60],
                        help="Roost diagnostic only. Hold two choices without other changes.")
    choice.add_argument("--read-waybells", action="store_true",
                     help="Roost diagnostic only. Add two one-second waits and two changes of mind.")
    cli.add_argument("--through", help="Export a test window up to this marker or marker+frames (inclusive)")
    cli.add_argument("--also", action="append", default=[], metavar="MARKER:THROUGH",
                     help="Export a further window from the same replay")
    args = cli.parse_args()
    if args.also and not args.through:
        cli.error("--also requires --through")
    if args.through is not None and (not args.through or args.keep_frames or args.read_waybells or args.bell_frames):
        cli.error("Choose a named end without recording changes or --keep-frames")
    diagnostic = args.read_waybells or args.bell_frames
    frame_file = Path(str(args.output) + ".csv")
    if args.keep_frames and frame_file.exists():
        cli.error("Choose a new frame recording")
    if diagnostic and (args.route, args.marker) != ("roost", "markedInChalk"):
        cli.error("Bell variations need roost markedInChalk")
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
        if args.through:
            subprocess.run(["bash", "tools/trace.sh", "--verify"], check=True)
            try:
                return windows(args, work, trace, points, verify, raw, executable)
            except ValueError as exc:
                cli.error(str(exc))
        original = raw
        if diagnostic:
            raw = read_waybells(original, marker[0], args.bell_frames or 60, args.read_waybells)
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
        if diagnostic:
            # Preserve both identities. Never count the variation as
            # footage or timings of a straight packaged journey.
            kind = "read-waybells" if args.read_waybells else f"bell-{args.bell_frames}"
            report.update(diagnostic=kind, packaged=sha(original))
        (dest / "segment.json").write_text(json.dumps(report, sort_keys=True, indent=2) + "\n")
        shutil.copytree(dest, args.output)
        if args.keep_frames:
            with frame_file.open("xb") as keep, (work / "frames.csv").open("rb") as frames_in:
                shutil.copyfileobj(frames_in, keep)
        print(f"PASS {name}, both banks match. Start at frame {start}, replay {frames} of {start + frames}.")


if __name__ == "__main__":
    main()
