"""A sewn book grows with the cottage. The bit identifies a tale, never its order."""
from pathlib import Path
import json
import sys
from routines import check, unique

# A story can follow a souvenir into storage. Neither depends on its socket.
PAGES = {1: "READING_CHAIR", 2: "BRASS_WORK", 4: "FOX_FRAME", 8: "LOFT_CUPS", 16: "TIDE_SHIP",
         64: "SHEPHERD_TOY"}


def compile_tales(book):
    check(book.keys() == {"schema", "tales"} and book["schema"] == 1, "bad book")
    tales = book["tales"]
    check(len(tales) == len(PAGES), "missing tale")
    ids, words = set(), set()
    out = ["static const Tale tales[] = {"]
    for t in tales:
        bit = t["bit"]
        after = bit == 1
        check(t.keys() == {"bit","source","title","pages"} | ({"postscript"} if after else set()),
              "page fields")
        check(type(bit) is int and bit not in ids and bit in PAGES
              and t["source"] == PAGES[bit], "binding")
        ids.add(bit)
        pages = t["pages"] + ([t["postscript"]] if after else [])
        check(2 <= len(t["pages"]) and len(pages) <= 6, "length")
        for line in [t["title"], *pages]:
            check(isinstance(line, str) and line == line.strip() and 0 < len(line) <= 145 and
                  line.isascii() and line.isprintable() and line not in words, "tale text")
            words.add(line)
        out.append('    {%d, %s, %s, %d, {%s}},' % (bit, t["source"], json.dumps(t["title"]),
                                                    len(pages), ", ".join(map(json.dumps,pages))))
    return "\n".join(out + ["};", ""])


if __name__ == "__main__":
    data = json.loads(Path("content/bedtime.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_tales(data))
