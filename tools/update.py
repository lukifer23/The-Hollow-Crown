"""Make a smaller, verified staging archive from two local ARM release archives.

No device access. Reuse matching executable blocks and, on request, identical replay data.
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


def common_recording_bytes(old, new):
    # Appending a journey often leaves most of the xz stream unchanged.
    # Compare complete blocks of bytes. Never assume that a route name
    # or even a matching manifest entry implies the same compressed data.
    length = min(len(old), len(new))
    prefix = 0
    while (prefix + WINDOW <= length and
           old[prefix:prefix+WINDOW] == new[prefix:prefix+WINDOW]):
        prefix += WINDOW
    # Tiny savings are worth less than a second trip through the old file.
    return prefix if prefix >= 4*WINDOW else 0


def create(old, new, reuse=False):
    shared = sorted(n for n, data in new.items() if reuse and n.endswith((".txt", "journeys.tar.xz"))
                    and old.get(n) == data)
    archive = "journeys.tar.xz"
    prefix = 0
    if reuse and archive in new and archive in old and archive not in shared:
        prefix = common_recording_bytes(old[archive], new[archive])
    result = {f"{APP}/{n}": data for n, data in new.items()
              if n != "crown" and n not in shared and not (prefix and n == archive)}
    commands = ["#!/bin/sh", "set -eu", "test $# = 1", 'test -f "$1"',
                'base=$(sha256sum "$1")', 'test "${base%% *}" = ' + digest(old["crown"]),
                f"test ! -e {APP}/crown", "set -C"]
    if shared or prefix:
        commands.append('folder=$(dirname "$1")')
        for name in shared:
            commands.extend([f'test -f "$folder/{name}" && test ! -L "$folder/{name}" || exit 1',
                             f'cat "$folder/{name}" > {APP}/{name}'])
    if prefix:
        commands.extend([f'test -f "$folder/{archive}" && test ! -L "$folder/{archive}" || exit 1',
                         f'prior=$(sha256sum "$folder/{archive}")',
                         'test "${prior%% *}" = ' + digest(old[archive]),
                         "{", f'    head -c {prefix} "$folder/{archive}"'])
        if prefix < len(new[archive]):
            result["part-0000"] = new[archive][prefix:]
            commands.append("    cat part-0000")
        commands.append("} > " + APP + "/" + archive)
    commands.append("{")
    for n, (offset, data) in enumerate(instructions(old["crown"], new["crown"]), start=1):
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
        recordings = root/"previous"
        recordings.mkdir()
        base = recordings/"crown"
        for name, data in old.items():
            if name.endswith((".txt", "journeys.tar.xz")):
                (recordings/name).write_bytes(data)

        def assemble(where=d):
            return subprocess.run(["sh", "assemble.sh", str(base)], cwd=where,
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        base.write_bytes(b"wrong release")
        if assemble().returncode == 0 or (root/APP/"crown").exists():
            raise ValueError("Accepted a different release")
        base.write_bytes(old["crown"])
        shared = sorted(n for n in new if n.endswith((".txt", "journeys.tar.xz")) and f"{APP}/{n}" not in parts)
        if shared:
            # Exercise the partial archive first if there are also many
            # unchanged single-file recordings from a legacy package.
            record = "journeys.tar.xz" if "journeys.tar.xz" in shared else shared[0]
            for case in ("missing", "changed", "link"):
                with tempfile.TemporaryDirectory(dir=d) as trial:
                    stage = Path(trial)
                    (stage/APP).mkdir()
                    for name, data in parts.items():
                        (stage/name).write_bytes(data)
                    copy = recordings/record
                    copy.unlink()
                    if case == "changed":
                        copy.write_bytes(old[record][:-1] + bytes([old[record][-1] ^ 1]))
                    if case == "link":
                        (stage/"copy").write_bytes(old[record])
                        copy.symlink_to(stage/"copy")
                    result = assemble(stage)
                    target = stage/APP/"crown"
                    if not result.returncode or (target.exists() and target.stat().st_mode & 0o111):
                        raise ValueError("Accepted a missing or corrupted trace")
                    copy.unlink(missing_ok=True)
                    copy.write_bytes(old[record])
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
                        help="Reuse identical recording bytes from beside the previous executable")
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
        shared = [n for n in new if n.endswith((".txt", "journeys.tar.xz")) and f"{APP}/{n}" not in parts]
        size = sum(len(new[n]) if old[n] == new[n] else common_recording_bytes(old[n],new[n]) for n in shared)
        print("Verified reused recording bytes", size)
    print("Base", digest(old["crown"]))
    print("Next", digest(new["crown"]))
    print("Stage", digest(args.output.read_bytes()), args.output.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
