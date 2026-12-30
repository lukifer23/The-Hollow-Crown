"""Take the traveler who finished Odyssey shopping, cancel, buy, reload and look up.

Pass the synthetic directory with the controller's own odyssey.txt, points.txt
and paired banks, then a new output path. Uses the same recordings and game
as the normal tests. The masks below check for lost details, not legibility.
"""
import argparse
import csv
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

from PIL import Image


# Area, window on the 640 by 480 display, characteristic colors there.
# In particular, distinguish the nursery frills from an empty violet sign,
# the three gulls from the bench and the cork line from a pair of shutters.
SIGHTS = {
    "threeNewts": (44, (175, 125, 428, 292), {"342456": 5800, "ca99e2": 4100, "e8788a": 210}),
    "catchIt": (31, (274, 120, 400, 338), {"773f27": 810, "763f27": 675, "a17e3f": 530}),
    "noSeconds": (0, (58, 135, 415, 306), {"7a3b24": 1000, "ad8e41": 550, "a4a4a4": 225}),
    "sleepHere": (44, (210, 123, 382, 307), {"fff488": 2300, "71ac96": 675}),
    "fishRack": (0, (203, 108, 415, 283), {"b7ecd8": 1540, "59b6a6": 775}),
    "netRack": (0, (196, 112, 421, 362), {"267276": 1920, "174960": 1490}),
}


def visible(image, name):
    _, box, expected = SIGHTS[name]
    rgb = image.convert("RGB").crop(box)
    colors = {color: n for n, color in rgb.getcolors(rgb.width * rgb.height)}
    return all(colors.get(tuple(bytes.fromhex(color)), 0) >= n for color, n in expected.items())


def render(path, game, points, frames):
    picks = {points[k] - step: (k, step) for k in SIGHTS for step in (0, 12, 24)}
    assert len(picks) == 3 * len(SIGHTS) and min(picks) > 0 and max(picks) < frames
    table = path / f"{game}.csv"
    cmd = [f"build/{game}", "--hidden", "--width", "480", "--bench", table, "--trace", path / "partners.txt",
           "--frames", str(frames), "--seed", path / "before"]
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", LP_NUM_THREADS="1")
    with tempfile.TemporaryDirectory() as tmp:
        for frame in sorted(picks):
            cmd.extend(["--snap", str(frame), Path(tmp, f"{frame}.bmp")])
        with (path / f"{game}.log").open("xb") as log:
            subprocess.run(cmd, stdout=log, stderr=log, check=True, env=dict(env, XDG_DATA_HOME=tmp))
        shots = {}
        with table.open() as f:
            for row in csv.DictReader(f):
                i = int(row["frame"])
                if i not in picks:
                    continue
                key, step = picks[i]
                assert row["page"] == "2" and int(row["area"]) == SIGHTS[key][0]
                with Image.open(Path(tmp, f"{i}.bmp")) as image:
                    assert image.size == (640, 480)
                    shots[key, step] = image.convert("RGB")
                    if not step and game == "crown":
                        image.save(path / f"{key}.png")
    assert len(shots) == len(picks)
    return shots


def compare(seed, out):
    for name in ("odyssey.txt", "odyssey-points.txt"):
        assert (seed / name.removeprefix("odyssey-")).read_bytes() == (Path("build") / name).read_bytes()
    out.mkdir()
    copy = out / "before"
    copy.mkdir()
    banks = [seed / f"dawn-0-{i}.save" for i in range(2)]
    original = [bank.read_bytes() for bank in banks]
    for bank in banks:
        shutil.copyfile(bank, copy / bank.name)
        shutil.copyfile(bank, out / bank.name)
    result = subprocess.check_output(["build/adventure", out, "partners"], text=True)
    (out / "log").write_text(result)
    assert "PASS partners flags=" in result
    points = {name: int(i) for name, i, *_ in map(str.split, (out / "points.txt").read_text().splitlines())}
    ticks = len((out / "partners.txt").read_bytes().splitlines())
    assert not ticks % 2 and points["supper"] < points["lowQueue"] < points["morningLoaf"]
    assert points["morningLoaf"] < points["bunsDown"] < points["firstBowl"] < points["stillWaiting"]
    left, right = (render(out, game, points, ticks // 2) for game in ("crown", "fullview"))
    for key, image in left.items():
        assert image.tobytes() == right[key].tobytes(), key
    for key in SIGHTS:
        assert visible(left[key, 0], key), key
        assert not any(visible(left[k, 0], key) for k in SIGHTS if k != key), key
    assert [bank.read_bytes() for bank in banks] == [b.read_bytes() for b in sorted(copy.glob("*.save"))] == original
    print(f"PASS {len(left)} street views across both renderers and {len(SIGHTS)} distinct details")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run with assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("odyssey", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    compare(args.odyssey, args.output)
