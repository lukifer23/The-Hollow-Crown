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
# Anchor these to the walk, including when a new chapter shifts the grid.
# The Flying Teapot's handle, the cottage boards and the West Yard door.
pins = {
    # The same stove on the way in, as the storm shrinks and as we walk away.
    "um": [("badWinter", n, "The Bad Winter") for n in (-15, 15, 45)],
    "odyssey": [("allFour", -121, "The Starless Isles"), ("herbsHome", 15, "Hillside cottage"),
                # Both sides of the lamp at the Three Buckets in Saltwake.
                ("jamPrint", -260, "Hearthvale"),
                # Arrive at Old Marmalade with the skyline still loading.
                ("aSecondKnock", -34, "Hearthvale"), ("aSecondKnock", -30, "Hearthvale"),
                ("afterUp", -4, "Warm Rock"), ("afterUp", 0, "Warm Rock")],
    "warmrock": [("afterUp", 0, "Warm Rock")],
    # Both sides of the gold line, the bell's charge, cover and a moving cart.
    "shutters": [("coldSupper", 0, "Hearthvale"), ("highLight", 0, "The Slate Cut"),
                 ("threeChairs", 0, "Hearthvale")],
    "gatewatch": [("brassRing", 0, "The Slate Cut"), ("guardHere", 0, "The Slate Cut")],
    # The two lamp posts, including the driver after the first run.
    "lampglass": [("byMarn", 0, "Hearthvale"), ("hettiesTurn", 0, "Bellwater Falls"),
                  ("holdingLight", 0, "Hearthvale")],
    "nightride": [("lateBench", 0, "Bellwater Falls")],
    # Mill door in front of the wall, just after the paired socks.
    "eightdoors": [("sockBank", -7, "Bellwater Falls")],
    # Check a moving witness and coach as well as both runners and the warning.
    "turnglass": [("postBySupper", 0, "Hearthvale"), ("gooseLine", 0, "Hares' Turn"),
                  ("postOnTheMove", 0, "Hares' Turn")],
    "turnbell": [("postByWater", 0, "Bellwater Falls"), ("heldByLight", 0, "Hares' Turn"),
                 ("hareSpring", 0, "Hares' Turn"), ("changingPlaces", 0, "Hares' Turn"),
                 ("glassOnWheels", 0, "Hares' Turn")],
    # Both new landmarks, looking up the road, at the slot and back in daylight.
    "knocker": [("lostMail", 0, "Hares' Turn"), ("redArrival", 0, "Hearthvale"),
                ("blueApproach", 0, "Bellwater Falls"), ("blueArrival", 0, "Bellwater Falls"),
                ("postAtDawn", 0, "Hearthvale")],
    "cushion": [("blueCloth", 0, "Hares' Turn"), ("lastWindow", 0, "Bellwater Falls"),
                # Turn past the lamp and Rufus after the last delivery.
                # The old gap put the lens inside the tin on the next frame.
                ("kettleBox", 0, "Hearthvale"), ("kettleBox", 78, "Hearthvale")],
    "innkeys": [("blueArrival", 0, "Bellwater Falls"), ("backWithBoth", 0, "Hares' Turn")],
    # The flag from the path, then the rope, button and spray in motion.
    "plimsoll": [("byTheFlag", 0, "Hearthvale"), ("halfway", 0, "Hearthvale")],
    "wayside": [("halfARick", 0, "Hearthvale"), ("roofAndBench", 0, "Hearthvale")],
    "goodhands": [("nearlySpilled", 0, "Hearthvale"), ("levelRail", 0, "Hearthvale")],
    "onelamp": [("standingThere", 0, "The Low Crypt"), ("twoHandles", -4, "Owlhold")],
    "oldfriend": [("tickOnHerStool", 0, "The High Watch"), ("giltFeather", 0, "The High Watch")],
    "cloudcup": [("riverDrop", 0, "Hearthvale"), ("rainBoat", 0, "Hearthvale")],
    # The camera used to cut the wash in half at the hot stone.
    "treasures": [("hotPan", -2, "Emberfall")],
    "yard": [("outToBrock", -45, "The West Yard")],
    # The same boards on the way to the cottage and back to the yard.
    "crosswinds": [("sixBlankPages", -353, "The big room"), ("bothFeetOffTheGround", -215, "The big room")],
}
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
        expected = []
        if name in pins:
            points = Path(f"build/{name}-points.txt").read_text()
            for anchor, offset, room in pins[name]:
                point, = re.findall(rf"^{anchor} (\d+) ", points, re.M)
                tick = int(point) + offset
                assert 0 < tick < frames - 1, (name, anchor)
                expected.append((tick, room))
            expected.sort()
            env["CROWN_FLASH_AT"] = ",".join(str(k) for k, _ in expected)
        run = subprocess.run(["build/twice", "--hidden", "--width", "480", "--bench", folder + "/a.csv", "--trace", str(trace), "--frames", str(frames)],
                             env=env, capture_output=True, text=True)
    assert run.returncode == 0, (name, run.stderr[-600:])
    seen = [(int(k), room) for k, room in re.findall(r"^Also inspected frame (\d+) in (.+)$", run.stdout, re.M)]
    assert seen == expected, (name, seen, expected)
    if name == "odyssey":
        # Exercise a genuine cold return and the settled horizon. These
        # draws must never turn into one warm picture repeated five times.
        anchor, = re.findall(r"^aSecondKnock (\d+) ", points, re.M)
        arrival = int(anchor) - 34
        terrain = {int(t): (int(r), int(c), int(p)) for t, r, c, p in re.findall(
            r"^Terrain at (\d+) rows (\d+) cells (\d+) paint (\d+)$", run.stdout, re.M)}
        assert terrain[arrival][0] > 0 and terrain[arrival + 4] == (0, 0, 0), terrain
        assert any(arrival < int(t) <= arrival + 4 for t in re.findall(
            r"^Terrain settled at (\d+)$", run.stdout, re.M)), "missing upload follow-through"
        print(f"Old Marmalade {arrival} rows/cells/paint {terrain[arrival]} to {terrain[arrival + 4]}")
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
    moved = re.findall(r"^0 moving by itself, .*", run.stdout, re.M)
    if moved:
        raise AssertionError(f"{name} changed while standing still: {moved[:4]}")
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
