"""Make a smaller, verified staging archive from two local ARM release archives.

No device access. Reuse matching executable blocks and, on request, identical replays.
Run assemble.sh inside a fresh staging directory, never over an installation.
"""
import argparse
import gzip
import hashlib
import io
from pathlib import Path
import re
import subprocess
import tarfile
import tempfile

APP = "hollow-crown-preview"
WINDOW = 16384


def digest(data):
    return hashlib.sha256(data).hexdigest()


def package(path):
    contents = {}
    total = 0
    with tarfile.open(path, "r:gz") as archive:
        for member in archive:
            total += member.size
            # 1.33 held 135 files, about 181 MiB before compression. Bound
            # legacy expansion separately from the compact packages.
            if total > 256 * 1024 * 1024 or len(contents) >= 192:
                raise ValueError(f"Package too large in {path}")
            name = member.name.removeprefix(APP + "/")
            if (member.name == name or not member.isfile() or name in contents or
                    not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,80}", name) or
                    not 0 < member.size < 64 * 1024 * 1024):
                raise ValueError(f"Unexpected archive member {member.name}")
            contents[name] = archive.extractfile(member).read()
    names = set(contents) - {"SHA256SUMS"}
    entries = set(contents["SHA256SUMS"].decode("ascii").splitlines())
    if "crown" not in names or entries != {f"{digest(contents[n])}  {n}" for n in names}:
        raise ValueError(f"Invalid manifest in {path}")
    return contents


def instructions(old, new):
    # Search sparse windows and then extend exact matches. An insertion in
    # front of an unchanged atlas does not invalidate its following blocks.
    start = offset = 0
    while offset + WINDOW <= len(new):
        via = old.find(new[offset:offset + WINDOW])
        if via < 0:
            offset += WINDOW
            continue
        if offset > start:
            yield None, new[start:offset]
        size = WINDOW
        while (offset + size + WINDOW <= len(new) and
               old[via + size:via + size + WINDOW] == new[offset + size:offset + size + WINDOW]):
            size += WINDOW
        yield via, size
        offset += size
        start = offset
    if start < len(new):
        yield None, new[start:]


def create(old, new, reuse=False):
    shared = sorted(n for n, data in new.items() if reuse and n.endswith((".txt", "journeys.tar.xz"))
                    and old.get(n) == data)
    result = {f"{APP}/{n}": data for n, data in new.items() if n != "crown" and n not in shared}
    commands = ["#!/bin/sh", "set -eu", "test $# = 1", 'test -f "$1"',
                'base=$(sha256sum "$1")', 'test "${base%% *}" = ' + digest(old["crown"]),
                f"test ! -e {APP}/crown", "set -C"]
    if shared:
        commands.append('folder=$(dirname "$1")')
        for name in shared:
            commands.extend([f'test -f "$folder/{name}" && test ! -L "$folder/{name}" || exit 1',
                             f'cat "$folder/{name}" > {APP}/{name}'])
    commands.append("{")
    for n, (offset, data) in enumerate(instructions(old["crown"], new["crown"])):
        if offset is None:
            part = f"part-{n:04d}"
            result[part] = data
            commands.append(f"    cat {part}")
        else:
            commands.append(f'    tail -c +{offset + 1} "$1" | head -c {data}')
    commands.extend(["} > " + APP + "/crown", f"cd {APP}", "sha256sum -c SHA256SUMS",
                     "chmod +x crown launch.sh", "test -x ./crown", ""])
    result["assemble.sh"] = "\n".join(commands).encode()
    return result


def check(parts, old, new):
    with tempfile.TemporaryDirectory() as d:
        root = Path(d)
        (root/APP).mkdir()
        for name, data in parts.items():
            (root/name).write_bytes(data)
        base = root/"base"
        for name, data in old.items():
            if name.endswith((".txt", "journeys.tar.xz")):
                (root/name).write_bytes(data)

        def assemble(where=d):
            return subprocess.run(["sh", "assemble.sh", str(base)], cwd=where,
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        base.write_bytes(b"wrong release")
        if assemble().returncode == 0 or (root/APP/"crown").exists():
            raise ValueError("Accepted a different release")
        base.write_bytes(old["crown"])
        shared = sorted(n for n in new if n.endswith((".txt", "journeys.tar.xz")) and f"{APP}/{n}" not in parts)
        if shared:
            # Reject a missing or changed re-used recording in a disposable
            # subdirectory. The staging executable must never be runnable.
            for contents in (None, b"damaged recording"):
                with tempfile.TemporaryDirectory(dir=d) as trial:
                    stage = Path(trial)
                    (stage/APP).mkdir()
                    for name, data in parts.items():
                        (stage/name).write_bytes(data)
                    copy = root/shared[0]
                    if contents is None:
                        copy.unlink()
                    else:
                        copy.write_bytes(contents)
                    result = assemble(stage)
                    target = stage/APP/"crown"
                    if not result.returncode or (target.exists() and target.stat().st_mode & 0o111):
                        raise ValueError("Accepted a missing or corrupted trace")
                    copy.write_bytes(old[shared[0]])
        run = assemble()
        if run.returncode or any((root/APP/name).read_bytes() != data for name, data in new.items()):
            raise ValueError("Reconstruction failed")
        if assemble().returncode == 0 or (root/APP/"crown").read_bytes() != new["crown"]:
            raise ValueError("Overwrote a release")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("previous", "release", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--reuse-traces", action="store_true",
                        help="Copy unchanged journeys or .txt files from beside the old executable")
    args = parser.parse_args()
    old, new = package(args.previous), package(args.release)
    parts = create(old, new, args.reuse_traces)
    check(parts, old, new)
    with args.output.open("xb") as raw:
        with gzip.GzipFile(filename="", fileobj=raw, mode="wb", mtime=0) as out:
            with tarfile.open(fileobj=out, mode="w|") as archive:
                for path, data in parts.items():
                    info = tarfile.TarInfo(path)
                    info.size = len(data)
                    info.mode = 0o755 if path.endswith(".sh") else 0o644
                    archive.addfile(info, io.BytesIO(data))
    print("Verified reconstruction, base mismatch and overwrite protection")
    if args.reuse_traces:
        count = sum(n.endswith((".txt", "journeys.tar.xz")) and f"{APP}/{n}" not in parts for n in new)
        print("Verified unchanged replays", count)
    print("Base", digest(old["crown"]))
    print("Next", digest(new["crown"]))
    print("Stage", digest(args.output.read_bytes()), args.output.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
