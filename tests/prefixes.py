"""Run the same small branches twice and compare every child."""
from pathlib import Path
from nosy import exercise, schedule, read_results, resolve


def refuses(function, *args):
    try:
        function(*args)
    except ValueError:
        return
    raise AssertionError("Accepted an unverified interaction checkpoint")


def test():
    # Prefix ending part way through a line never claims that command.
    a = b"0 0 1 1\n"
    b = b"0 0 1 11\n"
    raw = {"one": a + a + b, "two": a + b + b, "three": a + b + b}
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
    together, ran, _ = exercise(samples, 2, 2, 48)
    separate, full, _ = exercise(samples, 2, 2, 48, True)
    assert together == separate and 0 < ran < full
    print(f"PASS same moment, location and three results at {full} checkpoints, {ran} distinct")


if __name__ == "__main__":
    test()
