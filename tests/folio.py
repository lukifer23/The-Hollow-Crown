"""Compiled illustrated leaves, fixed type advances and stable record order."""

from copy import deepcopy
from pathlib import Path
import re
import struct
import sys

sys.path.insert(0, str(Path("tools").resolve()))
from folio import everybody, load, register

rows = load()
assert register({"version": 1, "plates": list(reversed(rows))}) == rows
for key, value in (
    ("name", ""),
    ("key", "FOLD_LAMB"),
    ("id", 4),
    ("group", "TRAILS"),
    ("home", "\\n" * 100),
    ("text", "\n"),
):
    data = deepcopy(rows)
    data[-1][key] = value
    try:
        register({"version": 1, "plates": data})
    except ValueError:
        pass
    else:
        raise AssertionError(key)

widths = list(map(int, re.findall(r"\d+", Path("build/width.h").read_text())))
assert len(widths) == 192


def width(text, headline=False):
    return sum(widths[ord(c) - 32 + 96 * headline] for c in text)


def lines(text, limit=282):
    line = ""
    total = 1
    for word in text.split():
        assert width(word) <= limit
        if width((line + " " + word).strip()) > limit:
            total += 1
            line = word
        else:
            line = (line + " " + word).strip()
    return total


for row in rows:
    assert width(row["name"], True) < 240 and width(row["name"]) < 172, row["key"]
    assert max(width(row["home"]), width(row["type"])) <= 240, row["key"]
    for key in ("text", "look", "note"):
        assert lines(row[key]) <= 6, row
folk = everybody()
for row in folk:
    assert width(row["name"], True) < 240 and max(width(row["home"]), width(row["type"])) <= 268, row
    assert width(row["home"].split(",")[0]) <= 174, row
    for key in ("text", "look", "note"):
        assert lines(row[key]) <= 7 and len(row[key]) <= 157, row
assert width("Catches   9999     Best   58 cm") < 282
payload = Path("build/fieldink.bin").read_bytes()
index = struct.unpack_from("<" + "I" * (len(rows) + len(folk) + 1), payload)
assert index[0] == 4 * len(index) and index[-1] == len(payload)
for a, b in zip(index, index[1:]):
    assert 384 < b - a <= 384 + 248 * 216
    i = a + 384
    decoded = 0
    while i < b:
        if payload[i] < 128:
            decoded += 1
            i += 1
        else:
            assert 130 <= payload[i] <= 255 and payload[i + 1] < 128
            decoded += payload[i] - 127
            i += 2
    assert i == b and decoded == 248 * 216
print(
    f"PASS {len(rows)} matched subjects, {len(folk)} people, handheld text fit and {len(payload)} bytes of pocket illustrations"
)
