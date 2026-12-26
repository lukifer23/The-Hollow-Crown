"""Select unchanged routes by permanent ordinal and compare complete recordings.

The registration list is append-only. A newly recorded journey joins every
rotation until the next release has an identical controller trace.
"""
import hashlib
import io
from pathlib import Path
import tarfile


def signature(recording):
    return hashlib.sha256(recording).digest()


def signatures(package):
    seen = {}

    def read(archive, nested=False):
        for entry in archive:
            if not entry.isfile():
                continue
            path = Path(entry.name)
            if not nested and path.name == "journeys.tar.xz":
                with tarfile.open(fileobj=io.BytesIO(archive.extractfile(entry).read()), mode="r|xz") as inner:
                    read(inner, True)
            if path.suffix == ".txt":
                if path.stem in seen or not 0 < entry.size < 64 * 1024 * 1024:
                    raise ValueError(f"Invalid or duplicate recording {path}")
                seen[path.stem] = signature(archive.extractfile(entry).read())
    with tarfile.open(package) as outer:
        read(outer)
    if len(seen) <= 100:
        raise ValueError("Expected a recent package with its journeys")
    return seen


def select(current, before, seed):
    changed = [name for name in current if before.get(name) != current[name]]
    always = set(changed)
    return [name for i, name in enumerate(current) if name in always or i % 3 == seed % 3], changed


def recordings(names):
    if len(set(names)) != len(names):
        raise ValueError("Duplicate route registration")
    return {name: signature(Path(f"build/{name}.txt").read_bytes()) for name in names}


def check(names, package):
    current = recordings(names)
    assert signatures(package) == current
    # Two changed siblings and a new journey in addition to the unchanged set.
    previous = dict(current)
    for i in (0, 1):
        previous[names[i]] = b"changed"
    del previous[names[-1]]
    for start in (131, 132, 133):
        visits = dict.fromkeys(names, 0)
        for seed in range(start, start + 3):
            chosen, changed = select(current, previous, seed)
            assert changed == [names[0], names[1], names[-1]]
            for name in chosen:
                visits[name] += 1
        for name, number in visits.items():
            assert number == (3 if name in changed else 1), name
    print(f"PASS all {len(names)} routes in three rotations, all new or changed in each")
