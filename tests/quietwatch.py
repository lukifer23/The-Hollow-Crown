"""Compare the two watches using the real pause menu and matching controller walks.

Run from the project root after building adventure and fullview. Pass a new,
disposable directory. Use SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
on the host. Nothing in this comparison infers personal understanding of
the timing. The rail controller reads the visible target state and the
exact remaining drop time. The sled controller knows a solution.
"""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

from PIL import Image


def take(dest, route, volume):
    folder = dest / f"{route}-{volume}"
    folder.mkdir()
    with (folder / "log").open("xb") as log:
        subprocess.run(["build/adventure", folder, route, f"{route}.txt"],
                       env=dict(os.environ, CROWN_WATCH_VOLUME=str(volume)),
                       stdout=log, stderr=log, check=True)


def active(steps, lo, hi, button):
    def held(k):
        return int(steps[k].split()[2]) & button
    return [i // 2 for i in range(2 * lo, 2 * hi) if held(i) and not held(i - 1)]


def scenes(route, steps, marks):
    picks = {marks["byEar"]}
    if route == "warmbrick":
        for start, end in (("aLittleSled", "aRoadInMyPocket"), ("needleKit", "twoStars")):
            assert marks[start] < marks[end]
            picks.update(range(marks[start], marks[end] + 1))
    else:
        for start, end, count in (("emptyHand", "aSmallSpring", 4), ("standFast", "secondWatch", 6)):
            lo, hi = marks[start] - 1, marks[end] + 2
            guards = active(steps, lo, hi, 16)
            answers = active(steps, lo, hi, 4)
            assert len(guards) == len(answers) == count
            for guard, answer, next_one in zip(guards, answers, guards[1:] + [hi]):
                assert guard < answer < next_one
                picks.update(range(guard - 28, answer + 6))
            print(route, start, list(zip(guards, answers)), flush=True)
        # The hand without a ring mimics the next blow. Keep that whole decision.
        assert marks["twoBrightHands"] < marks["thinBoards"]
        picks.update(range(marks["twoBrightHands"], marks["thinBoards"] + 1))
        picks.update(marks[k] for k in ("hollowForge", "aSafeRetreat", "lanternRail", "aRingOfLight"))
    assert 1 < len(picks) <= 512 and min(picks) >= 0 and max(picks) * 2 < len(steps)
    return sorted(picks)


def draw(folder, route, frames):
    gallery = {}
    pics = folder / "pictures"
    pics.mkdir()
    with tempfile.TemporaryDirectory() as tmp:
        cmd = ["build/fullview", "--hidden", "--bench", Path(tmp, "frames.csv"),
               "--width", "480", "--trace", folder / f"{route}.txt", "--frames", str(max(frames) + 1)]
        for frame in frames:
            cmd.extend(["--snap", str(frame), Path(tmp, f"{frame}.bmp")])
        with (pics / "log").open("xb") as log:
            subprocess.run(cmd, stdout=log, stderr=log, check=True)
        for frame in frames:
            with Image.open(Path(tmp, f"{frame}.bmp")) as image:
                assert image.size == (640, 480)
                rgb = image.convert("RGB")
                gallery[frame] = hashlib.sha256(rgb.tobytes()).hexdigest()
                rgb.save(pics / f"{frame}.png")
    return gallery


def compare(dest, route):
    normal, muted = (dest / f"{route}-{v}" for v in (7, 0))
    for folder, volume in ((normal, 7), (muted, 0)):
        log = (folder / "log").read_text()
        lesson = "rails" if route == "odyssey" else "sleds"
        assert f"PASS {route} " in log
        assert f"Both {lesson} at volume {volume} after reload, 145 XP and no change of vote" in log
    lines = (normal / "points.txt").read_bytes()
    assert lines == (muted / "points.txt").read_bytes()
    marks = {name: int(t) for name, t, *_ in map(str.split, lines.decode().splitlines())}
    a, b = [(p / f"{route}.txt").read_bytes().splitlines() for p in (normal, muted)]
    assert len(a) == len(b) and len(a) % 2 == 0
    changes = [(i, x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y]
    assert len(changes) == 7
    for i, wait, left in changes:
        assert i < marks["byEar"] * 2 and wait == b"0 0 0 0 0 0" and left == b"0 0 1024 1024 0 0"
    picks = scenes(route, a, marks)
    first, second = (draw(place, route, picks) for place in (normal, muted))
    assert [k for k in picks if first[k] != second[k]] == [marks["byEar"]]
    print("PASS", route, "different slider", marks["byEar"], "matched watch frames", len(picks) - 1, flush=True)


def main():
    if not __debug__:
        raise SystemExit("Run with assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    dest = parser.parse_args().output
    dest.mkdir()
    for route in ("warmbrick", "odyssey"):
        for volume in (7, 0):
            take(dest, route, volume)
        compare(dest, route)


if __name__ == "__main__":
    main()
