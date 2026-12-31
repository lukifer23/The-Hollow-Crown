"""Would a fresh copy build? Everything that reads a generated header has to say so.

A folder that's been built before already has the headers, and make remembers who
read them, so a missing line only ever shows up on somebody else's computer. This
asks make for its rules from a folder with nothing built in it.
"""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path.cwd()
include = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
files = {}
for path in [*root.glob("src/**/*.h"), *root.glob("tests/*.h")]:
    files.setdefault(path.name, path)
reads = {name: set(include.findall(path.read_text())) for name, path in files.items()}

with tempfile.TemporaryDirectory() as tmp:
    for name in ("Makefile", "src", "tests", "tools", "content"):
        (Path(tmp) / name).symlink_to(root / name)
    rules = subprocess.run(["make", "-pnq", "desktop"], cwd=tmp, capture_output=True, text=True).stdout
needs = {}
for line in rules.splitlines():
    target, mark, rest = line.partition(": ")
    if mark and target.startswith("build/"):
        needs.setdefault(target, set()).update(rest.replace("|", " ").split())
made = {Path(t).name for t in needs if t.endswith(".h")}
assert len(made) > 3, made


def everything(name, seen):
    for other in reads.get(name, ()):
        if other not in seen:
            seen.add(other)
            everything(other, seen)
    return seen


missing, checked = [], 0
for path in sorted(root.glob("src/**/*.c")):
    first = set(include.findall(path.read_text()))  # By path. Two of them are called contents.c
    for header in sorted(set().union(first, *(everything(h, set()) for h in first)) & made):
        for kind in ("native", "cross"):
            target = f"build/{kind}/{path.relative_to(root).with_suffix('.o')}"
            checked += 1
            if f"build/{header}" not in needs.get(target, ()):
                missing.append(f"{target} reads {header} and doesn't say so in the Makefile")
if missing:
    raise SystemExit("FAIL a fresh copy won't build\n" + "\n".join(missing))
print(f"PASS a fresh copy knows what to make first, {checked} readers of {len(made)} generated headers")
