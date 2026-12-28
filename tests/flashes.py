"""Play every journey, and look for anything that flashes. See tests/twice.c.

With "2 4", only the second quarter of the journeys, so that several can run at once.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from fresh import fresh

fresh("build/twice")

BIG = 50  # Pixels of 640 by 480. Less than that is a crease between two leaves
part, parts = map(int, sys.argv[1:3]) if len(sys.argv) > 2 else (0, 1)
names = Path("tests/routes.txt").read_text().split() + ["adventure", "visor"]
failed = looks = confirmations = sources = total = omitted = 0
interval = int(os.environ.get("LOOK", "60"))
assert 0 < interval <= 2147483647 and parts > 0
for i, name in enumerate(sorted(names)):
    if i % parts != part % parts:
        continue
    trace = Path(f"build/{name}.txt")
    ticks = trace.read_bytes().count(b"\n")
    assert ticks and ticks % 2 == 0, name
    frames = ticks // 2
    with tempfile.TemporaryDirectory() as folder:
        env = dict(os.environ, LOOK=str(interval), SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
        env.pop("CROWN_FLASH_AT", None)
        if name == "odyssey":
            # Just before the fourth star rises the teapot handle fills
            # the foreground. Keep that view even when earlier walks move.
            points = Path("build/odyssey-points.txt").read_text()
            end, = re.findall(r"^allFour (\d+) ", points, re.M)
            handle = int(end) - 121
            assert 0 < handle < frames - 1
            env["CROWN_FLASH_AT"] = str(handle)
        run = subprocess.run(["build/twice", "--hidden", "--width", "480", "--bench", folder + "/a.csv", "--trace", str(trace), "--frames", str(frames)],
                             env=env, capture_output=True, text=True)
    assert run.returncode == 0, (name, run.stderr[-600:])
    if name == "odyssey":
        assert run.stdout.splitlines().count(f"Also inspected frame {handle}") == 1
    summary, = re.findall(r"^Checked flashes (\d+) frames (\d+) looks (\d+) followups (\d+) sources$", run.stdout, re.M)
    count, inspected, again, measured = map(int, summary)
    assert count == frames and measured <= again <= inspected and inspected + again <= count, (name, summary)
    if "CROWN_ALL_DRAWS" not in env:
        skipped, = re.findall(r"^Omitted (\d+) unobserved draws$", run.stdout, re.M)
        assert int(skipped) + inspected + again <= count
        omitted += int(skipped)
    if interval == 60:
        assert inspected > 0, f"No sampled play on {name}"
    looks += inspected
    confirmations += again
    sources += measured
    total += count
    found = re.findall(r"^\d+ pixels.*\n(?:  .*\n)*", run.stdout, re.M)
    found = [f for f in found if int(f.split()[0]) >= BIG and "only paint" not in f]
    if found:
        failed += 1
        print(f"FAIL {name}\n" + "".join(found[:4]) + "Ask addr2line -f -i -e build/twice about those addresses")
assert total > 0
if parts == 1 and interval == 60:
    assert sources, "No 480-wide confirmation images"
    if "CROWN_ALL_DRAWS" not in os.environ:
        assert omitted, "Replayed every unobserved frame"
print(f"Skipped {omitted} unobserved draws in the flash probe")
print(f"{'FAIL' if failed else 'PASS'} {total} frames, {looks} looks, {confirmations} next frames "
      f"({sources} with source images), {failed} journeys with something flashing")
sys.exit(failed > 0)
