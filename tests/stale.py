"""Would every program be built again if a file it reads had changed?

Most objects keep a .d file and look after themselves. A rule that compiles C
straight into a program has to name its headers, and forgetting one leaves an
old test passing for an old reason.
"""
import os
import re
import subprocess
import sys

SDL = subprocess.run(["pkg-config", "--cflags", "sdl2"], capture_output=True, text=True, check=True).stdout.split()


def reaches(needs, graph):
    """Everything make would look at, through the objects it links."""
    seen, left = set(), list(needs)
    while left:
        n = left.pop()
        if n not in seen:
            seen.add(n)
            left += graph.get(n, ())
    return seen


def rules(db):
    for m in re.finditer(r"^(build/[^\s:]+):([^=\n]*)\n((?:#.*\n)*)((?:\t.*\n)+)", db, re.M):
        if re.search(r"^\t.*\$\((?:ARM|CC)\)", m[4], re.M) and "-MMD" not in m[4]:
            yield m[1], {os.path.normpath(w) for w in m[2].split("|")[0].split()}


def headers(source):
    r = subprocess.run(["cc", "-MM", "-MG", "-std=c11", "-D_GNU_SOURCE", *SDL, "-Isrc", "-Isrc/game", "-Isrc/platform",
                        "-Isrc/render", "-Isrc/audio", "-Ibuild", source], capture_output=True, text=True)
    assert not r.returncode, r.stderr[-600:]
    return {os.path.normpath(w) for w in r.stdout.replace("\\\n", " ").split()[1:]} - {source}


def missing(needs, graph, known):
    used = set()
    for s in needs:
        if s.endswith(".c"):
            if s not in known:
                known[s] = headers(s) if os.path.exists(s) else set()
            used |= known[s]
    return sorted(u for u in used - reaches(needs, graph) if u.startswith(("src/", "tests/", "build/")))


if __name__ == "__main__":
    db = subprocess.run(["make", "-pnrR"], capture_output=True, text=True).stdout
    graph = {}
    for m in re.finditer(r"^([^\s:#=][^:=\n]*):([^=\n]*)$", db, re.M):
        for t in m[1].split():
            graph.setdefault(os.path.normpath(t), set()).update(os.path.normpath(w) for w in m[2].split("|")[0].split())
    looked, known, wrong, caught = 0, {}, [], False
    for target, needs in rules(db):
        if not any(n.endswith(".c") for n in needs):
            continue
        looked += 1
        lost = missing(needs, graph, known)
        if lost:
            wrong.append(f"{target} reads {len(lost)} files make isn't told about: {', '.join(lost[:6])}")
        if target == "build/film":  # Forget one on purpose. It has to notice
            caught = "tests/catalogues.h" in missing(needs - {"tests/catalogues.h"}, graph, known)
    print("\n".join(wrong), end="\n" if wrong else "")
    assert looked and caught, "This check has stopped working. Has the Makefile changed shape?"
    if wrong:
        sys.exit(f"FAIL {len(wrong)} of {looked}")
    print(f"PASS {looked} programs compiled straight from C are built again when a header changes, one left out on purpose is caught")
