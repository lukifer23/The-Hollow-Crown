"""Take a disposable Odyssey pair back to the Crypt, with and without sound.

The negative control is the Options page. The player's slider must differ.
Then inspect every frame from the wisp's wind-up until the next paid roll.
"""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from PIL import Image


def take(seed, path, mode, volume):
    path.mkdir()
    for bank in seed:
        shutil.copyfile(bank, path / bank.name)
    env = dict(os.environ, CROWN_WISP_VOLUME=str(volume), CROWN_SPLIT="1")
    route = f"earned{mode}6"
    out = subprocess.check_output(["build/adventure", path, route], env=env, text=True)
    (path / "log").write_text(out)
    assert f"PASS {route} " in out
    first, end = [(int(re.search(label + r" spark (\d+)", out)[1]) - 1) // 2
                  for label in ("First", "End")]
    steps = (path / "earned.txt").read_bytes().splitlines()
    points = {name: int(i) for name, i, *_ in map(str.split, (path / "points.txt").read_text().splitlines())}
    frames = len(steps) // 2
    assert len(steps) % 2 == 0 and points["byEar"] < points["sentinelSwing"] < points["emptyAgain"]
    assert points["emptyAgain"] < first < end <= points["wantsToRoll"] < points["secondWind"] < frames
    picks = [points[k] for k in ("byEar", "sentinelSwing", "emptyAgain")]
    picks.extend(range(first - 17, frames))
    assert len(set(picks)) == len(picks) <= 512
    cmd = ["build/fullview", "--hidden", "--bench", path / "frames.csv", "--width", "480",
           "--trace", path / "earned.txt", "--frames", str(frames), "--seed", seed[0].parent]
    gallery = {}
    with tempfile.TemporaryDirectory() as tmp:
        for i in picks:
            cmd.extend(["--snap", str(i), Path(tmp, f"{i}.bmp")])
        with (path / "render.log").open("xb") as log:
            subprocess.run(cmd, stdout=log, stderr=log, check=True)
        for i in picks:
            with Image.open(Path(tmp, f"{i}.bmp")) as view:
                rgb = view.convert("RGB")
                gallery[i] = hashlib.sha256(rgb.tobytes()).hexdigest()
                rgb.save(path / f"{i}.png")
    return steps, points, first, end, gallery


def compare(seed, dest, mode):
    normal, a, first, end, left = take(seed, dest / f"{mode}-7", mode, 7)
    quiet, b, other, gone, right = take(seed, dest / f"{mode}-0", mode, 0)
    assert a == b and first == other and end == gone and len(normal) == len(quiet)
    changes = [(i, x, y) for i, (x, y) in enumerate(zip(normal, quiet)) if x != y]
    assert len(changes) == 7
    for i, wait, down in changes:
        assert i < 2 * a["byEar"] and wait == b"0 0 0 0 0 0" and down == b"0 0 1024 1024 0 0"
    assert left.keys() == right.keys()
    assert [i for i in left if left[i] != right[i]] == [a["byEar"]]
    print(f"PASS {mode} slider {a['byEar']}, spark {first} to {end}, "
          f"roll {a['wantsToRoll']} to {a['secondWind']}, {len(left) - 1} matched views")


def main():
    if not __debug__:
        raise SystemExit("Run with assertions")
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("odyssey", type=Path, help="Freshly recorded synthetic Odyssey directory")
    p.add_argument("output", type=Path, help="New directory")
    args = p.parse_args()
    seed = [args.odyssey / f"dawn-0-{i}.save" for i in range(2)]
    before = [bank.read_bytes() for bank in seed]
    args.output.mkdir()
    for mode in range(3):
        compare(seed, args.output, mode)
        assert [bank.read_bytes() for bank in seed] == before


if __name__ == "__main__":
    main()
