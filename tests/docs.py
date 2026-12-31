"""Check local links, old anchors and every retained section, without git or network."""
import subprocess
import sys
from collections import Counter
import hashlib
import json
from pathlib import Path
import posixpath
import re
from urllib.parse import unquote

START = "<!-- retained text begins -->\n"
END = "<!-- retained text ends -->"
LINK = re.compile(r"\]\(([^)\s]+)\)")
CUSTOM = re.compile(r'<a (?:name|id)="([^"]+)"></a>')


def slug(text):
    text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", text)
    text = text.replace(chr(96), "").replace("*", "").strip().lower()
    return re.sub(r"[^\w\- ]", "", text).replace(" ", "-")


def headings(text):
    """GitHub-style heading suffixes, including duplicate subheads across releases."""
    used, result = set(), []
    fence = None
    for n, line in enumerate(text.splitlines()):
        if line.lstrip().startswith((chr(96) * 3, "~~~")):
            key = line.lstrip()[:3]
            if not fence:
                fence = key
            elif key == fence:
                fence = None
            continue
        match = re.match(r"(#+) (.+)", line)
        if fence or not match:
            continue
        title = match[2].strip()
        base = key = slug(title)
        suffix = 0
        while key in used:
            suffix += 1
            key = f"{base}-{suffix}"
        used.add(key)
        result.append((n, len(match[1]), title, key))
    return result


def address(source, url):
    if re.match(r"(?:https?:|mailto:)", url):
        return None
    path, _, anchor = unquote(url).partition("#")
    if not path:
        return source, anchor
    return posixpath.normpath(posixpath.join(posixpath.dirname(source), path)), anchor


def normalized(source, body, reverse):
    # Only the destinations of Markdown links may move. Include image names,
    # evidence and anchor identities in the digest, rebased at repository root.
    def restore(match):
        pair = address(source, match[1])
        if not pair:
            return match[0]
        file, anchor = reverse.get(pair, pair)
        return "](" + file + ("#" + anchor if anchor else "") + ")"
    return LINK.sub(restore, body)


def sha(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def records(index, texts, anchors):
    reverse, parts, count = {}, {}, 0
    for source, original in index["sources"].items():
        pages = original["parts"]
        parts[source] = []
        for path in pages:
            page = texts[path]
            assert page.count(START) == page.count(END) == 1, path
            body = page.split(START)[1].split(END)[0]
            parts[source].append((path, body))
        old = headings("".join(t for _, t in parts[source]))
        assert len(old) == original["sections"], source
        count += len(old)
        i = 0
        for path, body in parts[source]:
            for _, _, title, local in headings(body):
                assert old[i][2] == title and local in anchors[path], (path, title)
                former = old[i][3]
                assert former in anchors[source], (source, former)
                assert (path, local) not in reverse
                reverse[path, local] = source, former
                i += 1
        assert i == len(old)
    for source, pages in parts.items():
        restored = "".join(normalized(p, t, reverse) for p, t in pages)
        assert sha(restored) == index["sources"][source]["normalized"], "Record changed in " + source
    print(f"PASS {count} retained headings, all previous anchors and {len(parts)} reconstructed documents")


def front_page(texts):
    # A release used to mean copying a large part of the changelog here.
    # Check the short introduction against its owners on disk.
    readme = texts["README.md"]
    release = re.search(r"^\| \*\*([0-9.]+[a-z]? · [^|*]+)\*\* \|", texts["docs/CHANGELOG.md"], re.M)
    if not release:
        raise SystemExit("Missing latest release in the changelog")
    for path in ("README.md", "docs/HANDOFF.md", "docs/VALIDATION.md"):
        intro = texts[path].partition("\n## Play" if path == "README.md" else "\n## ")[0]
        if release[1] not in intro:
            raise SystemExit(f"{path} should introduce {release[1]}")
    last = re.search(r"Q_\w+\s*=\s*(\d+),\s*QUEST_COUNT\b", Path("src/game/game.h").read_text())
    people = re.search(r"FOLK_PAGES\s*=\s*(\d+)", Path("src/game/everybody.h").read_text())
    if not last or not people:
        raise SystemExit("Check the story and people counts in the headers")
    for figure in (f"{int(last[1]) + 1} stories", f"{people[1]} people and friends"):
        if f"**{figure}**" not in readme:
            raise SystemExit(f"Check {figure} on the front page")
    images = re.findall(r"!\[[^\]]*\]\(([^)]+)\)", readme)
    total = sum(Path(url).stat().st_size for url in images if not url.startswith("http"))
    print(f"PASS {release[1]}, {len(images)} front page images, {total:,} local bytes")


def main():
    paths = [Path("README.md"), Path("THIRD_PARTY.md"), *sorted(Path("docs").rglob("*.md"))]
    texts = {p.as_posix(): p.read_text() for p in paths}
    anchors, bad = {}, []
    for f, text in texts.items():
        hits = [h[3] for h in headings(text)] + CUSTOM.findall(text)
        anchors[f] = set(hits)
        for name, n in Counter(hits).items():
            if n > 1:
                bad.append(f"{f} has {n} anchors named {name}")
    total = 0
    for f, text in texts.items():
        for url in LINK.findall(text):
            pair = address(f, url)
            if not pair:
                continue
            total += 1
            path, fragment = pair
            if path.startswith(("/", "../")) or not Path(path).exists():
                bad.append(f"{f} missing {url}")
            elif fragment and path.endswith(".md") and fragment not in anchors[path]:
                bad.append(f"{f} anchor {url}")
    if bad:
        raise SystemExit("\n".join(bad))
    print(f"PASS {total} local links and images across {len(paths)} documents")
    front_page(texts)
    records(json.loads(Path("docs/archive/records.json").read_text()), texts, anchors)
    # The booklet's map and directions come from the game's own table.
    subprocess.run([sys.executable, "tools/manual.py", "--check"], check=True)


if __name__ == "__main__":
    main()
