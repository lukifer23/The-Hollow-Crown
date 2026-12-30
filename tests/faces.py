"""You can see whoever's talking, whichever side you walked up from."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from PIL import Image
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from fresh import fresh

fresh("build/sights")
PAGES = int(re.search(r"FOLK_PAGES = (\d+)", Path("src/game/everybody.h").read_text())[1])
seen, busy, angles, crossings, ridge, keeper = [], [], [], [], [], []
cart = []
for first in range(0, PAGES, 32):
    run = subprocess.run(["build/sights"], env=dict(os.environ, SEEN="1", CHAT=f"{first} {first + 32}", OUT="/nonexistent"),
                         capture_output=True, text=True)
    hidden = [line for line in run.stderr.splitlines() if line.startswith("HIDDEN")]
    assert not hidden and run.returncode == 0, hidden or run.stderr[-400:]
    cart += re.findall(r"^CART (mill|market) (\d+) approaches around (\d+) sides", run.stderr, re.M)
    keeper += re.findall(r"^KEEPER (\d+) approaches", run.stderr, re.M)
    angles += re.findall(r"^GLASSHOUSE (\d+) approaches", run.stderr, re.M)
    ridge += re.findall(r"^RIDGE (Winnow|Lint|Sennet|Pellen|Neris) (\d+) approaches twice", run.stderr, re.M)
    crossings += re.findall(r"^CROSSING (Pinda|Tavi|Netty|Venn|Hester) (\d+) approaches", run.stderr, re.M)
    seen += re.findall(r"^SEEN \d+ (.*)", run.stderr, re.M)
    busy += re.findall(r"^QUIET \d+ (.*)", run.stderr, re.M)
# Some people ask you something first, or only come on their own morning.
assert len(seen) + len(busy) == PAGES and len(busy) <= 13, busy
assert sorted(loc for loc, _, _ in cart) == ["market", "mill"] and "Jemima  /  Three wheels" in seen
assert all(int(n) >= 8 and int(sides) >= 3 for _, n, sides in cart), cart
print("PASS the bucket maker on the road and at the stall", cart)
assert sorted(name for name, _ in crossings) == ["Hester", "Netty", "Pinda", "Tavi", "Venn"]
assert all(int(count) > 0 for _, count in crossings)
assert "Tavi  /  Clock mender" in seen and "Pinda  /  Map seller" in seen
assert "Netty  /  Post runner" in seen and "Venn  /  Boatbuilder" in seen
assert "Hester  /  Signal keeper" in seen
print("PASS greetings by sea", crossings)
assert len(angles) == 1 and int(angles[0]) > 0 and "Cress  /  Gardener" in seen
assert sorted(name for name, _ in ridge) == ["Lint", "Neris", "Pellen", "Sennet", "Winnow"]
assert all(int(count) > 0 for _, count in ridge)
assert {"Winnow  /  Baker", "Lint  /  One warm brick", "Sennet  /  Ridge post"} <= set(seen)
assert {"Sivren  /  Bellkeeper", "Mince  /  Oven mice"} <= set(seen)
assert {"Pellen  /  Last post", "Neris  /  Maker of reeds"} <= set(seen)
print("PASS Ashbank and the post road at two visits each", ridge)
assert "Queen Veska" in seen and len(keeper) == 1 and int(keeper[0]) > 0
print(f"PASS Veska's eyes on the first two frames from {keeper[0]} approaches")
assert "Talla  /  Smith" in seen
print(f"PASS Cress at the glasshouse from {angles[0]} approaches and Talla before the forge opens")
print(f"PASS {len(seen)} people, and you can see all of them when they talk")


def pixels(folder, name, box):
    with Image.open(Path(folder) / (name + ".bmp")) as im:
        assert im.size == (640, 480)
        patch = im.crop(box).convert("RGB")
        return (patch.get_flattened_data() if hasattr(patch, "get_flattened_data")
                else patch.getdata())


# A camera can have a clear line to the back of a hat. Check material inside
# the head, above the captions, at the actual 480-wide play setting. Leave
# room for differences in antialiasing. These are fixed views, not portraits
# composited by the test. Check all six mornings at the show.
with tempfile.TemporaryDirectory() as folder:
    def frames(**settings):
        subprocess.run(["build/sights", "--hidden", "--width", "480", "--trace",
                        "build/hunt.txt", "--frames", "2", "--bench", f"{folder}/{next(iter(settings))}.csv"],
                       env=dict(os.environ, OUT=folder, SIGHTS="", **settings),
                       check=True, stdout=subprocess.PIPE)

    warm = (39, 40, 42, 44)  # Velvet's coat, the Major, Lady Almost and Grandpa
    eyes = (41, 43, 45, 128, 129, 130)
    frames(FACES=" ".join(map(str, (*warm, *eyes, 105))))
    for k in (*warm, *eyes, 105):
        box = (277, 105, 370, 183) if k < 128 else (238, 84, 348, 185)
        face = pixels(folder, f"chat{k:03}", box)
        if k in warm:
            assert sum(r > 100 and r > 1.25*g and b < .8*r for r, g, b in face) > 800, k
        elif k in eyes:
            assert sum(r < 80 and g < 70 and b < 90 for r, g, b in face) > 80, k
        else:
            assert sum(r > 190 and g > 175 and b > 170 for r, g, b in face) > 1500, k  # Parsnip
    # A long name, level and playtime used to run onto the scenery at the
    # right. No warm landscape colours should enter the cool strip of type.
    frames(WINTER_WINDOWS="1")
    # The old integer wall normal dropped both angled components. Two
    # straight boards still showed teal, but the crossbars fell off and
    # the boards sat across the glass. Check both hinges and each sill.
    for ending in ("street", "watch"):
        street = ending == "street"
        for x in (176, 349):
            board = pixels(folder, ending + "Loft", (x - 12, 119, x + 12, 185))
            teal = sum(b > 110 and g > 100 and b > 1.6*r for r, g, b in board)
            assert (teal > 1200 if street else teal < 30), (ending, x, teal)
        for i, y in enumerate((49, 112, 180, 250)):
            light = pixels(folder, ending + "Tower", (310, y - 9, 330, y + 9))
            warm_pane = sum(r > 125 and g > 88 and r > 1.6*b for r, g, b in light)
            lit = not street and i >= 2
            assert (warm_pane > 280 if lit else warm_pane < 12), (ending, i, warm_pane)
    print("PASS both shutters and all four tower lights after each settlement")
    frames(BIG_NUMBERS="1")
    # One application, including a tour through the real controls. A closer
    # look must not replace the people list, or bring that list into the preview.
    def sheet(name):
        with Image.open(Path(folder) / (name + ".bmp")) as im:
            assert im.size == (640, 480)
            return im.convert("RGB").tobytes()
    assert sheet("town") == sheet("backToTown")
    assert len({sheet(n) for n in ("valley", "region", "town", "world", "preview", "previewSpot")}) == 6
    pin = (544, 51, 574, 79)
    def pin_red(name):
        return sum(r > 200 and g < 119 and b < 130 for r,g,b in pixels(folder, name, pin))
    assert pin_red("mapBaker") > 100 and pin_red("firstMorning") == 0
    assert sum(r > 188 and g > 135 and b < 159 for r,g,b in pixels(folder, "mapBaker", (58, 400, 229, 426))) > 400
    assert sum(r > 170 and g < 201 and b < 160 for r,g,b in pixels(folder, "mapWarning", (448, 339, 606, 373))) > 560
    # Where the line, pier and stairs actually are. In particular there
    # isn't a door in the middle of the south wall of the upper walk.
    for room, x, y in ((127,180,363), (130,142,252), (134,180,399),
                       (135,180,400), (141,121,134), (156,180,397)):
        under = pixels(folder, f"area{room:03}", (x-1, y-1, x+27, y+6))
        assert sum(g > 218 and b > 193 and r < 170 for r,g,b in under) >= 120, room
    print("PASS local and world maps, baker pin, optional danger and six marked ways out")
    # The shelf reserves 24 pixels for the slot number. The swatch moves
    # with the text. Include the final digits of the longest possible time.
    for name, box in (("longJourney", (105, 180, 429, 205)), ("longName", (81, 226, 412, 244)),
                      ("longPause", (102, 123, 540, 144))):
        strip = pixels(folder, name, box)
        assert not any(r > 1.05*g and r > 1.1*b for r, g, b in strip), name
        assert sum(g > 180 and b > 180 for r, g, b in strip) > 450, name

    # Largest clock beside the largest earlier estimate. Keep space to
    # distinguish the label from the value and show the old log separately.
    def numerals(page, box):
        return sum(g > 160 and b > 136 and r < .77*g for r, g, b in pixels(folder, page, box))
    for y in (68, 105, 142):
        assert numerals("clockOpen", (344, y, 464, y + 30)) > 510
        assert not numerals("clockOpen", (302, y, 337, y + 30))
    assert numerals("clockOpen", (321, 302, 464, 333)) > 490
    assert numerals("clockShelf", (162, 300, 324, 332)) > 490
    assert numerals("hoursAndDays", (342, 58, 474, 84)) > 510
print("PASS eleven close views and three long travel records")
print("PASS local time, this visit and separate historical estimate at 480 wide")
