"""Run the same small branches twice and compare every child."""
import os
from pathlib import Path
import subprocess
import tempfile
from unittest.mock import patch
import battered
from nosy import common_lines, exercise, schedule, read_results, resolve


def refuses(function, *args):
    try:
        function(*args)
    except ValueError:
        return
    raise AssertionError("Accepted an unverified checkpoint")


def damaged_saves(samples):
    # Compare not just sums but every checked bank, tick, running totals
    # and next random draw. A copy can inherit from a route that itself
    # inherited a shorter opening. Nothing from a different run is trusted.
    seen = {}
    baseline, = battered.exercise(samples, 3, 1523, 1, True, seen.__setitem__)
    for workers in (1, 2):
        checked = {}
        shared, = battered.exercise(samples, 3, 1523, workers, False, checked.__setitem__)
        assert seen == checked and sum(row[1][0] for row in shared.values()) > 0
        assert all(total == baseline[name][0] for name, (total, _) in shared.items())
        if workers == 1:
            assert shared["copy"][1] == shared["long"][0]
            assert shared["long"][1] == shared["short"][0]
    fixed = {}
    original, = battered.exercise(samples, 8, 1, 1, True, fixed.__setitem__)
    joined = {}
    fresh, other = battered.exercise(samples, 3, 1523, 1, False, joined.__setitem__, paired=True)
    for name in samples:
        assert joined[name] == seen[name] + fixed[name]
        assert fresh[name][0] == baseline[name][0] and other[name][0] == original[name][0]
    short = samples["short"]
    length = short.count(b"\n")

    def reject(earlier, seed=1523, each=3, lines=length):
        refuses(battered.spoil, "short", short, seed, each, lines, length, (earlier,))

    before, = seen["short"]
    reject(before, seed=1524)
    reject(before, each=2)
    reject(before, lines=length + 1)
    reject(before[:-1])
    # Change one byte in the first bank, leaving the command history alone.
    pos = before.index(b"DAWN")
    reject(before[:pos] + bytes([before[pos] ^ 1]) + before[pos + 1:])
    proof = joined["short"]
    for invalid in (proof[:1], proof[::-1], (proof[0], proof[1][:pos]), (proof[1], proof[1])):
        refuses(battered.spoil, "short", short, 1523, 3, length, length, invalid, True)
    refuses(battered.spoil, "short", short, 1, 3, length, 0, None, True)


def test():
    # Prefix ending part way through a line never claims that command.
    a = b"0 0 1 1\n"
    b = b"0 0 1 11\n"
    raw = {"one": a + a + b, "two": a + b + b, "three": a + b + b}
    for extra in (0, 1, 16383, 16384, 16385, 32767):
        start = a * (extra // len(a)) + b" " * (extra % len(a))
        for end in (a, b, b"", a + b):
            left, right = start + a, start + end
            assert common_lines(left, right) == os.path.commonprefix((left, right)).count(b"\n")
    plan = schedule(raw, False)
    assert [p[1] for p in plan.values()] == [0, 1, 3]
    assert all(p[1] == 0 for p in schedule(raw, True).values())
    refuses(schedule, {"a": b"0 0"}, False)
    refuses(read_results, "two", plan, "opening 1 lines 3\nmoment 2 1 3 2 shared\n0 things from 1 moments", 3)
    refuses(read_results, "one", plan, "opening 0 lines 3\nmoment 1 1 3 2 2 2\n4 things from 1 moments", 3)
    a = {1: (1, 3, 2, (1, 2, 3))}
    refuses(resolve, plan, {"one": a, "two": {}})
    refuses(resolve, plan, {"one": a, "two": {1: (1, 4, 2, ())}})
    # Both traces have real saves. The shorter is fully shared.
    trace = Path("build/peak.txt").read_bytes().splitlines(keepends=True)
    samples = {key: b"".join(trace[:n]) for key, n in [("short", 440), ("long", 760), ("copy", 760)]}
    samples["different"] = samples["long"] + b"0 0 0 0\n"
    # Use the existing short comparison to challenge each accelerated
    # walk against the full grid and fresh occupant queries.
    with patch.dict(os.environ, NOSY_GRID="1"):
        together, ran, _ = exercise(samples, 2, 2, 48)
    separate, full, _ = exercise(samples, 2, 2, 48, True)
    assert together == separate and 0 < ran < full
    # Make exactly one child fail, with unread commands buffered at the fork.
    # The remaining experiments still have to see the same whole recording.
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "long.txt"
        path.write_bytes(samples["long"])
        (Path(tmp) / "nosy1-0").mkdir()
        failed = subprocess.run(["build/nosy", tmp, str(path), "48", "nosy", "2", "report"],
                                text=True, capture_output=True)
        assert failed.returncode == 1 and failed.stdout.count("cannot start a separate save folder") == 1
        assert "opening 0 lines 760" in failed.stdout and "incomplete interaction trace" not in failed.stdout
        assert f"things from {len(separate['long'])} moments" in failed.stdout
    damaged_saves(samples)
    print("PASS damaged bank openings, exact draws, different seeds and changed banks")
    print(f"PASS same moment, location and three results at {full} checkpoints, {ran} distinct")


if __name__ == "__main__":
    test()
