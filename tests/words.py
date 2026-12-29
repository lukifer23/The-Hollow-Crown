"""Read every line a player can see and check that it agrees with the story.

Who is she, he or they. Whose diary it is. How names are spelled. No words
that don't belong in a story for children. docs/NARRATIVE.md says why.
"""
import json
from pathlib import Path
import re
import sys

LITERAL = re.compile(r'"(?:\\.|[^"\\\n])*"(?:\s*"(?:\\.|[^"\\\n])*")*')
PIECE = re.compile(r'"((?:\\.|[^"\\\n])*)"')
WHO = {
    "she": "Ama Andarna Bess Bettany Dilly Dot Duchess Eda Iris Ivi Juniper Mabel Madder Marn Marram Maud "
           "Mallow Orla Penny Posy Rime Sasha Sedge Talla Tansy Una Vesper Yara Ondra Hettie Reed Malka Veska Neris",
    "he": "Boom Bram Brock Claude Gerald Hobb Hollis Jory Joss Orrin Rowan Tor Vico Wick",
    "they": "Burdock Cobb Eider Fig Izzy Nod Nought Perrin Quill Thistle Tibb Tuck",
}
FORM = {"she": "she", "her": "she", "hers": "she", "herself": "she", "he": "he", "his": "he", "him": "he", "himself": "he"}
SPELLED = "Brindlewick Hearthvale Bellwater Windmere Blackroot Bellbough Saltwake Bellcut Willowwood Emberfall Hushwater " \
          "Owlhold Avarra Starweave Sunsteel Greywater".split()
UNKIND = re.compile(r"\b(kill\w*|murder\w*|blood\w*|corpse|dead|die|dies|hell|damn\w*|stupid|idiot|shut up)\b", re.I)
# A die is also a stamp, the word below is a game and dead leaves are only leaves.
KIND_ENOUGH = re.compile(r"\b(the|a|broken|spoiled|smith's|his|her|one|this|that|bitten) die\b|die's|dead (leaves|leaf|end|straight|of night|letter|zone)|stops? it dead|three dies", re.I)


NAMES = {name: form for form, names in WHO.items() for name in names.split()}
SENTENCE = re.compile(r"(?:^|[.!?] )(" + "|".join(NAMES) + r")\b(?!'s)([^.!?]*)")
PLACES = {name.lower(): name for name in SPELLED}
SPELLING = re.compile(r"\b(?:" + "|".join(sorted({n[:4] for n in SPELLED})) + r")\w+")
# A short speech is copied to Game.msg. Longer pieces need a real page.
# Chapters and memory cards, the casebook, Maud's journal and loose
# pages go straight to the paragraph renderer instead.
PAPER = re.compile(r"(?:static )?const Chapter\b|static StoryCard\b|const char \*(?:fileText|cupWords|loosePage)\(")


def too_long(lines):
    header = Path("src/game/game.h").read_text()
    capacity = int(re.search(r"char msg\[(\d+)\]", header)[1])
    for where, words in lines:
        size = len(words.encode())
        if size < capacity or not where.startswith("src/game/"):
            continue
        file, line = where.split(":")
        above = Path(file).read_text().splitlines()[:int(line)]
        owner = next((x for x in reversed(above) if x and x[0].isalpha()), "")
        if not PAPER.match(owner):
            yield where, f"Check speech of {size} bytes for a {capacity - 1} byte line: {words[:42]}"


def source():
    for path in sorted(Path("src").rglob("*.c")):
        text = path.read_text()
        for found in LITERAL.finditer(text):
            words = "".join(PIECE.findall(found[0])).replace('\\"', '"')
            if len(words) > 11 and " " in words:
                yield f"{path}:{text.count(chr(10), 0, found.start()) + 1}", words


def content():
    def walk(value, where):
        if isinstance(value, str):
            if " " in value:
                yield where, value
        elif isinstance(value, (list, dict)):
            for key, item in value.items() if isinstance(value, dict) else enumerate(value):
                yield from walk(item, f"{where}.{key}")
    for path in sorted(Path("content").glob("*.json")):
        yield from walk(json.loads(path.read_text()), str(path))
    for n, line in enumerate(Path("content/everybody.txt").read_text().splitlines()):
        if "|" in line and not line.startswith("#"):
            _, _, name, does, _, met, clue, known = (cell.strip() for cell in line.split("|"))
            yield from ((f"content/everybody.txt:{n + 1}", words) for words in (f"{name}. {does}", met, clue, known))


def slips(where, words):
    # Only a sentence that opens with the name and names nobody else is a sure thing.
    for name, rest in SENTENCE.findall(words):
        if re.search(r"\b[A-Z][a-z]+", rest) or re.search(r"\b(and|who|says|said|asked|told|asks|tells|thinks)\b", rest):
            continue
        for word in re.findall(r"\b(she|hers?|herself|he|his|him|himself)\b", rest):
            if FORM[word] != NAMES[name]:
                yield f"{name} is '{NAMES[name]}', not '{word}'"
                break
    for word in SPELLING.findall(words):
        name = PLACES.get(word.lower())
        if name and word not in (name, name.upper()):
            yield f"{name} is spelled '{word}'"
    if UNKIND.search(KIND_ENOUGH.sub("", words)):
        yield f"'{UNKIND.search(KIND_ENOUGH.sub('', words))[0]}' doesn't belong in this story"


def diary():
    """The recap is the traveler's own book. It says I, never you."""
    text = Path("src/game/recap.c").read_text()
    for found in re.finditer(r"memory\s*=\s*([^;]*);", text):
        for part in LITERAL.finditer(found[1]):
            words = "".join(PIECE.findall(part[0]))
            if re.search(r"\b(you|your|you're|you've)\b", re.sub(r"'[^']*'", "", words), re.I) and "could tell you" not in words:
                yield f"src/game/recap.c:{text.count(chr(10), 0, found.start()) + 1}", "the diary says 'you': " + words[:70]


# Deliberately bad readings must still draw attention.
assert list(slips("track", "Reed tucks his ears in."))
assert list(slips("map", "Go back to WindMere."))
assert not list(slips("story", "Rowan followed her home, said Ama. Reed tucked her ears in."))
assert list(too_long([("src/game/crypt.c:1", "You can hear a bell. " * 9)]))


lines = list(source()) + list(content())
wrong = [(where, slip) for where, words in lines for slip in slips(where, words)] + list(diary()) + list(too_long(lines))
for where, slip in wrong:
    print("FAIL", where, slip)
print(f"{'FAIL' if wrong else 'PASS'} {len(lines):,} lines read, {len(wrong)} slips")
sys.exit(bool(wrong))
