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

from PIL import Image, ImageChops, ImageStat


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


def colored(image, box, expected):
    rgb = image.convert("RGB").crop(box)
    colors = {color: n for n, color in rgb.getcolors(rgb.width * rgb.height)}
    return all(colors.get(tuple(bytes.fromhex(color)), 0) >= n for color, n in expected.items())


def visible(image, name):
    _, box, expected = SIGHTS[name]
    return colored(image, box, expected)


def neighbors(day, night):
    # In both watches the draft excluder is there. Only the late queue
    # has the scarves. Only Twill's quiet bell has the sock on its tongue.
    for images, late in ((day, False), (night, True)):
        window = images["threeNewts", 0]
        assert colored(window, (190, 180, 395, 301), {"ffdf9d": 600, "9c4776": 400, "dc556b": 345})
        assert colored(window, (211, 212, 390, 283), {"f45c6e": 345, "6de4b8": 151}) == late
        bell = images["catchIt", 0]
        box = (191, 70, 325, 335)
        assert colored(bell, box, {"ffbe33": 240, "ffff8b": 200})
        assert colored(bell, box, {"dfb9ff": 115, "776399": 130}) == late
        bench = images["noSeconds", 0]
        spoons = [colored(bench, (x, 255, x + 33, 313), {"a19980": 33, "bbb194": 29})
                  for x in (247, 283, 323)]
        assert spoons == [not late, True, not late], spoons


HANDLES = ("callBrock takeTheDay watchArrives waitForHim shareTheHandles takeTheWeight brocksPot "
           "takeTheNight dotsPost oneSideOpen standOpposite saveTheSoup dotsPot").split()


def watch_change(images):
    # Pennant, lantern and chosen rings. In the night drill the open
    # side is opposite Dot. The recorded player tries both.
    assert colored(images["watchArrives", 0], (110, 102, 199, 216), {"ffca65": 75})
    assert colored(images["dotsPost", 0], (431, 90, 531, 210), {"bca556": 53})
    for name in ("shareTheHandles", "standOpposite", "oneSideOpen"):
        for side, x in enumerate((110, 375)):
            gold = colored(images[name, 0], (x, 219, x + 130, 335), {"ffca65": 260})
            assert gold == (side == int(name == "oneSideOpen")), (name, side)


YARD = ("firstBall", "goOn", "goodGirl", "friendsAtLast")
PAGES = ("myKey", "twoEars", "onDuty", "afterDark", "oneFold")
FENCE = ("beforePaw", *YARD, "myRoad", *PAGES, "samePlace")


def beside(shots):
    # Sasha's dark muzzle and red collar, next to the traveler at the
    # basket. The old straight return hid both on both visits.
    return all(colored(shots[k, 0], (335, 235, 406, 343),
                       {"c54036": 22, "ab382f": 15, "2c2028": 13}) for k in ("firstBall", "friendsAtLast"))


def basket(shots):
    # Ignore the scene under the translucent panel. Both returns must offer
    # the same throw. Chasing and carrying each have a different action.
    def letters(key):
        panel = shots[key, 0].crop((126, 407, 514, 438))
        return {(x, y) for x in range(panel.width) for y in range(panel.height)
                if panel.getpixel((x, y))[0] > 235 and panel.getpixel((x, y))[1] > 170}

    first, chase, carry, again = map(letters, YARD)
    assert first == again and min(map(len, (first, chase, carry))) > 300
    assert len(chase ^ first) > 300 and len(carry ^ first) > 300 and len(chase ^ carry) > 300


def memories(shots):
    """Check which leaf the player sees, including the one that moves over."""
    sheet = Image.open("build/chapters.png").convert("RGB")
    assert sheet.size == (1344, 3456)
    leaves = {k: shots[k, 0].crop((43, 49, 299, 341)) for k in ("beforePaw", *PAGES)}
    assert leaves["beforePaw"].tobytes() == leaves["afterDark"].tobytes()
    for i, key in enumerate(PAGES, 139):
        x, y = i % 8 * 168, i // 8 * 192
        paper = sheet.crop((x, y, x + 168, y + 192))
        score = ImageStat.Stat(ImageChops.difference(leaves[key], paper.resize((256, 292), Image.Resampling.BILINEAR)))
        assert max(score.mean) < 4.5, (key, score.mean)
    assert len({x.tobytes() for x in leaves.values()}) == 5


def render(path, game, points, frames, journey):
    cart = journey == "handles"
    scenes, steps = (HANDLES, (0,)) if cart else (SIGHTS, (0, 12, 24))
    if journey == "fence":
        scenes, steps = FENCE, (0,)
    picks = {points[k] - step: (k, step) for k in scenes for step in steps}
    assert len(picks) == len(scenes) * len(steps) and min(picks) > 0 and max(picks) < frames
    table = path / f"{game}.csv"
    cmd = [f"build/{game}", "--hidden", "--width", "480", "--bench", table, "--trace", path / f"{journey}.txt",
           "--frames", str(frames), "--seed", path / "before"]
    if journey == "fence":
        cmd.append("--verify-fence")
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
                if journey == "fence":
                    page = 2 if key in YARD else 39 if key == "samePlace" else 74
                    assert int(row["page"]) == page, key
                elif cart:
                    assert row["page"] == "127" and row["area"] == "125"
                else:
                    assert row["page"] == "2" and int(row["area"]) == SIGHTS[key][0]
                with Image.open(Path(tmp, f"{i}.bmp")) as image:
                    assert image.size == (640, 480)
                    shots[key, step] = image.convert("RGB")
                    if not step and game == "crown":
                        image.save(path / f"{key}.png")
    assert len(shots) == len(picks)
    return shots


def trip(seed, out, journey):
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
    result = subprocess.check_output(["build/adventure", out, journey], text=True)
    (out / "log").write_text(result)
    assert f"PASS {journey} flags=" in result
    points = {name: int(i) for name, i, *_ in map(str.split, (out / "points.txt").read_text().splitlines())}
    ticks = len((out / f"{journey}.txt").read_bytes().splitlines())
    assert not ticks % 2
    if journey == "fence":
        assert all(points[a] < points[b] for a, b in zip(FENCE, FENCE[1:]))
    elif journey == "handles":
        assert all(points[a] < points[b] for a, b in zip(HANDLES, HANDLES[1:]))
    else:
        assert points["supper"] < points["lowQueue"] < points["morningLoaf"]
        assert points["morningLoaf"] < points["bunsDown"] < points["firstBowl"] < points["stillWaiting"]
    left, right = (render(out, game, points, ticks // 2, journey) for game in ("crown", "fullview"))
    for key, image in left.items():
        assert image.tobytes() == right[key].tobytes(), key
    if journey == "fence":
        memories(left)
        basket(left)
        assert beside(left), "Sasha vanished behind the traveler at the basket"
        switched = dict(left)
        switched["twoEars", 0] = left["onDuty", 0]
        try:
            memories(switched)
        except AssertionError:
            pass
        else:
            raise AssertionError("A swapped friendship page escaped detection")
    assert [bank.read_bytes() for bank in banks] == [b.read_bytes() for b in sorted(copy.glob("*.save"))] == original
    return left


def compare(seed, out):
    day = trip(seed, out, "partners")
    for key in SIGHTS:
        assert visible(day[key, 0], key), key
        assert not any(visible(day[k, 0], key) for k in SIGHTS if k != key), key
    print(f"PASS {len(day)} street views across both renderers and {len(SIGHTS)} distinct details")
    night = trip(seed, out / "moonlight", "moonlight")
    neighbors(day, night)
    handles = trip(seed, out / "handles", "handles")
    watch_change(handles)
    fence = trip(seed, out / "fence", "fence")
    print(f"PASS {len(fence)} home views, six page visits, five distinct prints, swapped print rejected")
    print(f"PASS {len(night)} evening views and {len(handles)} watch views across both renderers")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run with assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("odyssey", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    compare(args.odyssey, args.output)
