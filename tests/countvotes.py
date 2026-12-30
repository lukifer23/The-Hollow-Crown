"""Optional input fork at the two dawn wheels, starting at character creation.

Use paired controller ticks throughout. A vote cannot be committed from
the tally. Leaving it makes the player consider the cost and confirm again.
Keep the primary recording and all its markers intact.
"""
from pathlib import Path
import argparse
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from tour import markers

A, B, X = 1, 2, 4


def input_frame(key):
    return [f"0 0 {key} {key} 0 0\n".encode("ascii"), b"0 0 0 0 0 0\n"]


def fork(source, name):
    if name not in ("meeting", "odyssey"):
        raise ValueError("Use meeting or odyssey")
    points = markers(source / (name + "-points.txt"))
    frames = (source / (name + ".txt")).read_bytes().splitlines(keepends=True)
    cost = "returnedCost" if name == "meeting" else "sharedCost"
    first, second = points[cost], points["askedTwice"]
    if first >= second or len(frames) % 2:
        raise ValueError("Missing wheel, or incomplete route")
    for frame in (first, second):
        if frames[2 * frame + 2:2 * frame + 4] != input_frame(A):
            raise ValueError(f"Expected a fresh A after {frame}")
    # Reading at the first wheel, then while thinking over the other
    # proposal. Two presses of A on either tally must leave it open.
    visits = {
        first: (X, A, A, X),
        second: (X, A, A, B, A),
    }
    result = dict(points)
    for frame, keys in sorted(visits.items(), reverse=True):
        at = 2 * (frame + 1)
        frames[at:at] = [tick for k in keys for tick in input_frame(k)]
        result = {k: v + (len(keys) if v > frame else 0) for k, v in result.items()}
    result.update(firstCount=result[cost] + 3, costAgain=result[cost] + 4,
                  lastCount=result["askedTwice"] + 3, startOver=result["askedTwice"] + 4,
                  sureAgain=result["askedTwice"] + 5)
    return b"".join(frames), result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", choices=("meeting", "odyssey"))
    parser.add_argument("new_folder", type=Path)
    args = parser.parse_args()
    data, points = fork(Path("build"), args.name)
    args.new_folder.mkdir()
    (args.new_folder / (args.name + ".txt")).write_bytes(data)
    for marker in ("firstCount", "costAgain", "lastCount", "startOver", "sureAgain"):
        print(marker, points[marker])


if __name__ == "__main__":
    main()
