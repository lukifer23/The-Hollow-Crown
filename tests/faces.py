"""You can see whoever's talking, whichever side you walked up from."""
import os
from pathlib import Path
import re
import subprocess
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from fresh import fresh

fresh("build/sights")
PAGES = int(re.search(r"FOLK_PAGES = (\d+)", Path("src/game/everybody.h").read_text())[1])
seen, busy = [], []
for first in range(0, PAGES, 32):
    run = subprocess.run(["build/sights"], env=dict(os.environ, SEEN="1", CHAT=f"{first} {first + 32}", OUT="/nonexistent"),
                         capture_output=True, text=True)
    hidden = [line for line in run.stderr.splitlines() if line.startswith("HIDDEN")]
    assert not hidden and run.returncode == 0, hidden or run.stderr[-400:]
    seen += re.findall(r"^SEEN \d+ (.*)", run.stderr, re.M)
    busy += re.findall(r"^QUIET \d+ (.*)", run.stderr, re.M)
# Some people ask you something first, or only come on their own morning.
assert len(seen) + len(busy) == PAGES and len(busy) <= 14, busy
print(f"PASS {len(seen)} people, and you can see all of them when they talk")
