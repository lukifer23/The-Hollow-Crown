"""Make the printable booklet, docs/manual/hollow-crown.pdf. Six A5 pages.

The map comes from the same table as the one in the game (src/game/farmap.c), so
a place that moves there moves here. Needs Chrome or Chromium for the PDF.

manual.py           writes the HTML and the PDF
manual.py --check   fails if the committed HTML is out of date
"""
from pathlib import Path
import html
import re
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parent.parent
page = root / "docs/manual/hollow-crown.html"


def stops():
    text = (root / "src/game/farmap.c").read_text()
    row = re.compile(r'\[(MAP_\w+)\] = \{(\w+), (\d+), (\d+), (-1|MAP_\w+), (true|false),\s*"([^"]*)",\s*"([^"]*)"\}')
    found = [m.groups() for m in row.finditer(text)]
    count = len(re.findall(r"^\s*\[MAP_\w+\] = \{", text, re.M))
    assert found and len(found) == count, (len(found), count)
    return found


def names():
    text = (root / "src/game/sites.c").read_text() + (root / "src/game/region.c").read_text()
    for path in (root / "src/game").glob("*.c"):
        body = path.read_text()
        if re.search(r"\bplaces\[AREAS\]\s*=", body):
            text = body[re.search(r"\bplaces\[AREAS\]\s*=", body).start():]
            break
    return dict(re.findall(r'\[(\w+)\] = \{\s*"([^"]+)"', text))


def world():
    called, where, key, ways = names(), {}, [], []
    found = stops()
    for stop, area, x, y, *_ in found:
        where[stop] = (int(x), int(y))
    svg = ['<svg viewBox="18 56 600 268" class="map">']
    for stop, area, x, y, before, danger, *_ in found:
        if before != "-1":
            a, b = where[before], where[stop]
            svg.append(f'<line x1="{a[0]}" y1="{a[1]}" x2="{b[0]}" y2="{b[1]}" class="{"risk" if danger == "true" else "road"}"/>')
    for n, (_, area, x, y, before, danger, *_rest) in enumerate(found, 1):
        svg.append(f'<circle cx="{x}" cy="{y}" r="8.5" class="{"danger" if danger == "true" else "stop"}"/>'
                   f'<text x="{x}" y="{int(y) + 3.4}">{n}</text>')
    svg.append("</svg>")
    for n, (_, area, x, y, before, danger, about, way) in enumerate(found, 1):
        name, red = html.escape(called[area]), "danger" if danger == "true" else ""
        way = way.replace(" You never have to go in.", "")
        key.append(f'<li class="{red}"><b>{name}</b></li>')
        ways.append(f'<li class="{red}"><b>{name}.</b> {html.escape(way or about)}</li>')
    return "\n".join(svg), "\n".join(key), "\n".join(ways)


STYLE = """
@page { size: A5; margin: 0 }
* { box-sizing: border-box }
body { margin: 0; font: 10.4pt/1.42 "Liberation Sans", Arial, sans-serif; color: #1b2036; background: #fff }
section { width: 148mm; height: 209.5mm; padding: 12mm 12mm 10mm; page-break-after: always; overflow: hidden; position: relative }
section:last-child { page-break-after: auto }
h1, h2 { font-family: "Liberation Serif", Georgia, serif; line-height: 1.1; margin: 0 0 4mm }
h1 { font-size: 34pt; margin-top: 10mm } h2 { font-size: 20pt; color: #7a3020 }
img { width: 100%; border-radius: 2mm; display: block; margin: 4mm 0 }
table { border-collapse: collapse; width: 100% } td { padding: 1.35mm 2mm; border-bottom: .25mm solid #e2d6bd; vertical-align: top }
td:first-child { font-weight: bold; white-space: nowrap; width: 34mm }
p { margin: 0 0 3mm } ul { margin: 0; padding-left: 5mm } li { margin-bottom: 1.7mm }
.cover { background: #f7ecd6 } .small { font-size: 8.6pt; color: #555c76 }
.map { width: 100%; background: #f4e4bf; border: .6mm solid #7a5030; border-radius: 1.5mm }
.map line { stroke: #8a5232; stroke-width: 2.6; stroke-dasharray: 5 3 } .map line.risk { stroke: #a99a80; stroke-width: 1.8; stroke-dasharray: 2 3 }
.map circle { fill: #1f5159; stroke: #f8dc8a; stroke-width: 1.2 } .map circle.danger { fill: #8d2f35 }
.map text { font: bold 9.4px "Liberation Sans", Arial; fill: #fff; text-anchor: middle }
ol { columns: 2; column-gap: 6mm; font-size: 8.2pt; line-height: 1.28; padding-left: 5.5mm; margin: 3mm 0 0 }
ol.names { columns: 3; font-size: 9.6pt; margin-top: 5mm }
ol li { break-inside: avoid; margin-bottom: 1.15mm } li.danger b { color: #8d2f35 }
"""


def book():
    chart, places, ways = world()
    return f"""<!DOCTYPE html>
<!-- Made by tools/manual.py. Change it there. -->
<html lang="en"><head><meta charset="utf-8"><title>The Hollow Crown</title><style>{STYLE}</style></head><body>
<section class="cover"><h1>The Hollow Crown</h1>
<p>The sun came up this morning. Nobody in Avarra has seen that for three hundred years. Somebody ought to go and find out why. <b>That’s you.</b></p>
<img src="../shots/manual/lane.jpg" alt="A traveler walks into Brindlewick">
<p>You can also go fishing, bake something, build a snowman, fly on a dragon or follow a sheep. There’s no wrong way round, and nothing in here is in a hurry.</p>
<p class="small">The last two pages have a map with every place’s name on it. If you’d rather find them yourself, stop before that.</p></section>
<section><h2>The buttons</h2><table>
<tr><td>Left stick</td><td>Walk</td></tr><tr><td>Right stick</td><td>Look around</td></tr>
<tr><td>A</td><td>Talk, open, pick up, say yes</td></tr><tr><td>B</td><td>Go back. In a fight, jump out of the way</td></tr>
<tr><td>Y</td><td>Jump</td></tr><tr><td>X</td><td>Swing your sword. Hold it for something bigger</td></tr>
<tr><td>L1</td><td>Hold to guard. Just in time is even better</td></tr><tr><td>R1</td><td>Magic</td></tr>
<tr><td>R2</td><td>Hold to draw your bow, let go to shoot</td></tr><tr><td>L2</td><td>Run</td></tr>
<tr><td>Left, Right</td><td>Change weapon</td></tr><tr><td>Up</td><td>Hold to call your horse, when you’ve got one</td></tr>
<tr><td>Down</td><td>Use your quick item. On a dragon, hold it to come home</td></tr>
<tr><td>Click a stick</td><td>“What shall I do next?”</td></tr><tr><td>Select</td><td>Your journal</td></tr>
<tr><td>Start</td><td>Everything else</td></tr><tr><td>Start, then L1</td><td>The world map</td></tr>
<tr><td>Start, then R2</td><td>“What was I doing?”</td></tr></table></section>
<section><h2>Your first morning</h2><ul>
<li>Walk up the road to the bell in the middle of the village. Talk to <b>Orrin</b>.</li>
<li>The <b>arrow</b> at the top of the screen points at what’s next in your story. You don’t have to follow it.</li>
<li><b>Papers on the bell</b> are from people who need a hand.</li>
<li>Pick a blue flower. Somebody is going to want one.</li>
<li>If <b>X Stories</b> or <b>R1 Questions</b> is gold when you’re talking, that’s what you came for.</li>
<li>A <b>red sign</b> means fighting. You never have to go in.</li></ul>
<img src="../shots/perspective/ideas.jpg" alt="A traveler and a rabbit beside the road">
<p>Not sure what next? Press <b>Start</b>, or click a stick. The game thinks of some ideas, and little gold lights show you the way.</p></section>
<section><h2>If something goes wrong</h2><table>
<tr><td>You got bonked</td><td>It’s all right. You’ll be somewhere safe with all your things.</td></tr>
<tr><td>It’s too hard</td><td>Start, Settings, and turn Difficulty to Story.</td></tr>
<tr><td>Your finger’s tired</td><td>In Settings, set Running to Always. With “Camera turns itself” you only need one stick.</td></tr>
<tr><td>You’re lost</td><td>Ring a golden bell on a post. It takes you anywhere you’ve been.</td></tr>
<tr><td>You’re stuck on a puzzle</td><td>Press Y. If there’s a clue, that’s where it is. Or leave it. It’ll wait.</td></tr>
<tr><td>You’re up on a dragon</td><td>Hold Down to come home.</td></tr>
<tr><td>You’re stopping</td><td>Start, then Save now. Wait for “Saved” before you turn it off.</td></tr>
<tr><td>It says there’s a card problem</td><td>Leave the handheld on. Try Save now again. Your last good save is still there.</td></tr></table>
<h2 style="margin-top:9mm">For whoever’s helping</h2>
<p>Three people can each have a traveler of their own. The game saves by itself about every half a minute, and keeps two copies.</p>
<p>The first story has two fights in it. After that, the main story can be finished without beating anybody. It can be put down in the middle of almost anything. There’s no internet, no account and nothing to buy.</p>
<p class="small">All the solutions are in the guide that comes with the project. The story, pictures and music were made for this game. The lettering is Liberation Sans and Serif, under the SIL Open Font License, and it runs on SDL2. You can copy the game and this booklet and share them, under the Apache License 2.0.</p></section>
<section><h2>Everywhere</h2>{chart}
<p class="small" style="margin-top:3mm"><b>Red</b> places are dangerous, and you never have to go in. The Far Shore and the dragon roads aren’t on here, because they aren’t on the map in the game either.</p>
<ol class="names">{places}</ol></section>
<section><h2>How to get there</h2><ol>{ways}</ol></section>
</body></html>
"""


def main():
    text = book()
    if "--check" in sys.argv:
        assert page.exists() and page.read_text() == text, "The booklet is out of date. Run python3 tools/manual.py"
        print(f"PASS printable booklet, {len(stops())} places from the game's own map")
        return
    page.parent.mkdir(exist_ok=True)
    page.write_text(text)
    chrome = next((c for c in ("google-chrome-stable", "google-chrome", "chromium") if shutil.which(c)), None)
    if not chrome:
        sys.exit("Wrote the HTML. Install Chrome or Chromium for the PDF")
    with tempfile.TemporaryDirectory() as home:
        subprocess.run([chrome, "--headless", "--disable-gpu", f"--user-data-dir={home}", "--no-pdf-header-footer",
                        f"--print-to-pdf={page.with_suffix('.pdf')}", page.as_uri()], check=True, capture_output=True)
    print(page.with_suffix(".pdf"), page.with_suffix(".pdf").stat().st_size)


main()
