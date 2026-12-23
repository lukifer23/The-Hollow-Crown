"""Prove topic IDs and page fit against the same glyph widths the game loads."""
import json
import re
import sys
from copy import deepcopy
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path("tools").resolve()))
from conversations import compile_book, unique

data = json.loads(Path("content/conversations.json").read_text(), object_pairs_hook=unique)
text = Path("build/conversations.inc").read_text()
assert compile_book(data) == text
rows = [t for p in data["people"] for t in p["topics"]]
sizes = list(map(int, re.findall(r"\d+", Path("build/width.h").read_text().split("{")[1])))
def width(s):
    return sum(sizes[ord(c)-32] for c in s)


def height(s):
    out = 1
    w = 0
    for word in s.split():
        if w + width(word) > 560:
            out += 1
            w = 0
        w += width(word) + width(" ")
    return out


for t in rows:
    assert width(t["ask"]) <= 468, t["key"]
    for field in ("reply", "again"):
        assert height(t[field]) <= 3, t["key"]
    assert "later" not in t or height(t["later"]["say"]) <= 3, t["key"]

# Changing book order must not change a single persisted topic bit.
other = deepcopy(data)
other["people"].reverse()
for p in other["people"]:
    p["topics"].reverse()
assert compile_book(other).split("};",1)[0] == text.split("};",1)[0]

def invalid_topic(d, i, **changes):
    d["people"][0]["topics"][i].update(changes)

for mutation in (
    lambda d: d.update(schema=2),
    lambda d: d["people"].pop(),
    lambda d: d["people"][0].update(id=2),
    lambda d: d["people"][0].update(speaker="GHOST"),
    lambda d: invalid_topic(d,0,when="NEVER"),
    lambda d: invalid_topic(d,0,after=["IRIS_BARGE", "IRIS_STAIR"]),
    lambda d: invalid_topic(d,0,after=["HOBB_EARLY", "HOBB_LATE"]),
    lambda d: invalid_topic(d,0,key="PIP_APRON"),
    lambda d: invalid_topic(d,0,slot=2),
    lambda d: invalid_topic(d,0,slot=32),
    lambda d: invalid_topic(d,0,slot=0),
    lambda d: invalid_topic(d,0,after=["TALLA_BOWL"]),  # circular, two other speakers
    lambda d: invalid_topic(d,0,after=["MISSING"]),
    lambda d: invalid_topic(d,0,after=["VICO_BARLEY","ORLA_SCHOOL"]),
    lambda d: invalid_topic(d,0,ask="Talla gave you that apron?"),
    lambda d: invalid_topic(d,0,again=rows[0]["reply"]),
    lambda d: invalid_topic(d,0,reply=""),
    lambda d: invalid_topic(d,0,reply="a"*146),
    lambda d: invalid_topic(d,1,when="MADE_PIPES"),  # no first meeting
    lambda d: invalid_topic(d,0,later={"when":"ANYTIME","say":"Now."}),  # never the first answer
    lambda d: invalid_topic(d,0,later={"when":"NEVER","say":"Now."}),
    lambda d: invalid_topic(d,0,later={"when":"DAWN_HOME","say":"a"*146}),
    lambda d: invalid_topic(d,0,later={"when":"DAWN_HOME"}),
):
    broken = deepcopy(data)
    mutation(broken)
    try:
        compile_book(broken)
    except ValueError:
        continue
    raise AssertionError("impossible book accepted")

print(f"PASS {len(data['people'])} speakers, {len(rows)} stable topics and {2*len(rows)} answers within three lines")

# The chair panel uses exactly the same font, line count and text width.
from bedtime import PAGES, compile_tales
book = json.loads(Path('content/bedtime.json').read_text(), object_pairs_hook=unique)
bound = Path('build/bedtime.inc').read_text()
assert compile_tales(book) == bound
pages = 0
for t in book["tales"]:
    assert width(t["title"]) * 1.4 < 395
    for text in t["pages"] + ([t["postscript"]] if "postscript" in t else []):
        assert height(text) <= 3 and max(width(word) for word in text.split()) <= 560, text
        pages += 1
for changes in ({"bit": 8}, {"source": "UNKNOWN"}, {"pages": ["One"]},
                {"postscript": ""}, {"title": "Invisible\nname"}):
    copy = deepcopy(book)
    copy["tales"][0].update(changes)
    try:
        compile_tales(copy)
    except ValueError:
        continue
    raise AssertionError("Invalid bedtime story accepted")
print(f"PASS {len(PAGES)} stories and {pages} short pages at the cottage")
