"""Compare fresh standalone and joined controller tests, on the same architecture."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time


def play(runner, root, job):
    root.mkdir()
    start = time.monotonic()
    result = subprocess.run([*runner, root, job], check=True, stdout=subprocess.PIPE,
                            env=dict(os.environ, CROWN_PROOF_STORE=str(root)))
    rows = {}
    for line in result.stdout.splitlines():
        assert not line.startswith(b"FAIL "), line
        match = re.fullmatch(rb"PASS ([a-zA-Z0-9]+) flags=[0-9a-f]+ coins=[0-9]+ XP=[0-9]+", line)
        if match:
            name = match[1].decode()
            assert name not in rows, line
            rows[name] = line
    return rows, time.monotonic() - start


def same(left, right):
    names = {path.name for path in left.iterdir()}
    assert "steps.proof" in names and (left / "steps.proof").stat().st_size
    assert any(name.endswith(".save") for name in names), names
    assert {path.name for path in right.iterdir()} == names
    for name in names:
        with (left / name).open("rb") as a, (right / name).open("rb") as b:
            while True:
                chunk = a.read(65536)
                assert chunk == b.read(65536), (right.name, name, a.tell())
                if not chunk:
                    break


def compare(runner, only=None):
    routes = Path("tests/routes.txt").read_text().splitlines()
    groups = {}
    seen = set()
    with tempfile.TemporaryDirectory() as tmp:
        for line in subprocess.check_output([*runner, tmp, "groups"], text=True,
                                            env=dict(os.environ, CROWN_PROOF_STORE=tmp)).splitlines():
            if line.startswith("branch "):
                _, root, name = line.split()
                assert root in routes and name in routes and name not in seen
                seen.add(name)
                groups.setdefault(root, []).append(name)
    assert groups and (only is None or only in groups)
    for root, names in groups.items():
        if only is not None and only != root:
            continue
        with tempfile.TemporaryDirectory() as tmp:
            shared = Path(tmp) / "together"
            rows, joined = play(runner, shared, "branch-" + root)
            assert set(rows) == set(names)
            elapsed = 0
            for name in names:
                with tempfile.TemporaryDirectory(dir=tmp) as folder:
                    direct = Path(folder) / name
                    proof, wall = play(runner, direct, name)
                    assert proof == {name: rows[name]}
                    same(direct, shared / name)
                    elapsed += wall
            print(f"PASS {root} all {len(names)} paths, inputs, states and banks, "
                  f"separate {elapsed:.2f}s, joined {joined:.2f}s", flush=True)


if __name__ == "__main__":
    compare(sys.argv[1:], os.environ.get("BRANCH"))
