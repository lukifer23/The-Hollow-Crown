"""Only reuse bytes which can reconstruct the complete, verified release."""
from pathlib import Path
import sys
import tempfile
import subprocess
import tarfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from update import APP, WINDOW, check, common_recording_bytes, create, digest


def release(files):
    items = {"crown": b"game", "launch.sh": b"#!/bin/sh", **files}
    manifest = "".join(f"{digest(data)}  {name}\n" for name, data in items.items())
    return {**items, "SHA256SUMS": manifest.encode()}


def transfers():
    member = "journeys.tar.xz"
    prior = b"x" * (5 * WINDOW) + b"old"
    old = release({member: prior})
    for fresh, expected in ((prior, 0), (prior + b"tail", 5*WINDOW),
                            (prior[:4*WINDOW], 4*WINDOW), (prior[:4*WINDOW-1], 0),
                            (prior[:-3] + b"new", 5*WINDOW), (b"new" + prior[3:], 0)):
        new = release({member: fresh, "crown": b"extended game"})
        if prior != fresh:
            assert common_recording_bytes(prior,fresh) == expected
        for reuse in (True, False):
            pieces = create(old,new,reuse)
            assert (f"{APP}/{member}" not in pieces) == (reuse and (expected > 0 or prior == fresh))
            if expected and reuse:
                assert pieces.get("part-0000",b"") == fresh[expected:]
            check(pieces,old,new)

    legacy = release({"road.txt": b"1 2 3 4\n", "dive.txt": b"0\n"})
    check(create(legacy,legacy,True),legacy,legacy)
    check(create(legacy,old,True),legacy,old)
    check(create(old,legacy,True),old,legacy)


def order():
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        (root/"build"/APP).mkdir(parents=True)
        (root/"tools").mkdir()
        (root/"tests").mkdir()
        for name in ("journeys.sh","replays.sh"):
            (root/"tools"/name).write_bytes(Path("tools",name).read_bytes())
        (root/"tests/routes.txt").write_text("first\nodyssey\nsecond\n")
        player_order = ["adventure","first","odyssey","second","visor"]
        source = {name: f"{name}\n0\n".encode() for name in player_order}
        for name,data in source.items():
            (root/"build"/(name+".txt")).write_bytes(data)
        subprocess.run(["bash","tools/journeys.sh"],cwd=root,check=True)
        dest = root/"build"/APP
        assert [r.split()[0] for r in (dest/"journeys.list").read_text().splitlines()] == player_order
        with tarfile.open(dest/"journeys.tar.xz", "r:xz") as archive:
            assert archive.getnames() == ["adventure.txt","first.txt","second.txt","visor.txt","odyssey.txt"]
            for name,data in source.items():
                assert data == archive.extractfile(name+".txt").read()


if __name__ == "__main__":
    transfers()
    order()
    print("PASS staged archive prefix, changed tail, missing source, damage, links, legacy packages and order")
