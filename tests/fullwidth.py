"""At full width the world goes straight to the screen, and near things skip the haze.
Draw the same moments the long way round and compare. Leaving out haze may not change
the picture. A desktop driver keeps its own buffers upside down, so the painted ground is
sampled at slightly different spots there. Smooth out that grain before comparing."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops, ImageFilter
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from tour import markers

# Day and night, all four seasons, fog, rain, rooms, flight, the sky, menus and first person
ROUTES = ("adventure homestead visor ridge crossing pasture saltwake march briar midwinter "
          "underdeep um crosswinds wings hereicome kingsrest watch lamps").split()
MOST = 24
LONGEST = 12000  # Later in a journey costs minutes and shows nothing new
worst, ties = [], []


def look(route, width, shots, folder, long_way=None):
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", XDG_DATA_HOME=folder)
    if long_way:
        env["CROWN_LONG_WAY"] = long_way
    cmd = ["build/crown", "--hidden", "--bench", f"{folder}/a.csv", "--width", str(width), "--trace",
           f"build/{route}.txt", "--frames", str(max(shots.values()) + 1)]
    for name, frame in shots.items():
        cmd += ["--snap", str(frame), f"{folder}/{name}.bmp"]
    run = subprocess.run(cmd, env=env, text=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    assert not run.returncode, run.stderr[-600:]
    return run.stderr


def compare(job):
    route, width, ways = job
    every = markers(f"build/{'' if route == 'adventure' else route + '-'}points.txt")
    every = [(name, frame) for name, frame in every.items() if frame < LONGEST]
    shots = dict(every[::max(1, -(-len(every) // MOST))])
    with tempfile.TemporaryDirectory() as a:
        log = look(route, width, shots, a)
        bits = next(int(line.split()[2]) for line in log.splitlines() if line.startswith("Screen depth"))
        assert bits >= 24, f"This display has {bits} bits of depth, so the short way was never taken"
        for way in ways:
            with tempfile.TemporaryDirectory() as b:
                look(route, width, shots, b, way)
                for name in shots:
                    pair = [Image.open(f"{d}/{name}.bmp") for d in (a, b)]
                    assert pair[0].mode == "RGBA" and pair[0].getextrema()[3] == (255, 255), f"{route} {name}: see-through screen"
                    same(way, f"{route} {name} at {width}", *[im.convert("RGB") for im in pair])
    return len(shots) * len(ways)


def same(way, name, one, two):
    if way == "haze":
        # Near things go first, so where two faces meet exactly the other one can
        # win. That's one pixel of the smaller picture, by a shade.
        apart = ImageChops.difference(one, two)
        spots = 640 * 480 - apart.convert("L", (1, 1, 1, 0)).histogram()[0] if apart.getbbox() else 0
        most = max(high for _, high in apart.getextrema())
        assert spots <= 9 and most <= 8, f"{name}: {spots} pixels, {most} levels in {apart.getbbox()}"
        if spots:
            ties.append(name)
    else:
        soft = [im.filter(ImageFilter.BoxBlur(4)) for im in (one, two)]
        apart = ImageChops.difference(*soft).split()
        most = ImageChops.lighter(ImageChops.lighter(apart[0], apart[1]), apart[2])
        worst.append((sum(most.histogram()[7:]), name))


with ThreadPoolExecutor(int(os.environ.get("JOBS", "4"))) as pool:
    jobs = [(r, 640, ("haze", "stretch")) for r in ROUTES] + [(r, 480, ("haze",)) for r in ROUTES[::4]]
    seen = sum(pool.map(compare, jobs))
# Where two surfaces cross, their specks move with the grain. Nothing bigger may.
print("Most pixels over 6 levels apart:", *sorted(worst)[:-6:-1])
assert max(worst)[0] <= 300 and len(ties) <= 2, (max(worst), ties)
print(f"PASS {seen} comparisons on {len(ROUTES)} routes. Haze exact but for {len(ties)} touching edges, "
      f"straight to the screen but for {max(worst)[0]} specks")
