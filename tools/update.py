"""Make a smaller, verified staging archive from two local ARM release archives.

No device access. Only matching blocks in the previous executable are reused.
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
            if total > 96 * 1024 * 1024 or len(contents) >= 128:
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


def create(old, new):
    result = {f"{APP}/{n}": data for n, data in new.items() if n != "crown"}
    commands = ["#!/bin/sh", "set -eu", "test $# = 1", 'test -f "$1"',
                'base=$(sha256sum "$1")', 'test "${base%% *}" = ' + digest(old["crown"]),
                f"test ! -e {APP}/crown", "set -C", "{"]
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
        def assemble():
            return subprocess.run(["sh", "assemble.sh", str(base)], cwd=d,
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        base.write_bytes(b"wrong release")
        if assemble().returncode == 0 or (root/APP/"crown").exists():
            raise ValueError("Accepted a different release")
        base.write_bytes(old["crown"])
        run = assemble()
        if run.returncode or any((root/APP/name).read_bytes() != data for name, data in new.items()):
            raise ValueError("Reconstruction failed")
        if assemble().returncode == 0 or (root/APP/"crown").read_bytes() != new["crown"]:
            raise ValueError("Overwrote a release")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("previous", "release", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    old, new = package(args.previous), package(args.release)
    parts = create(old, new)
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
    print("Base", digest(old["crown"]))
    print("Next", digest(new["crown"]))
    print("Stage", digest(args.output.read_bytes()), args.output.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
