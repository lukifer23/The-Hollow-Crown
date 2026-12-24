"""Stop if a test program is older than the source it's meant to be testing."""
from pathlib import Path
import sys


def fresh(*programs, folders=("src",)):
    source = [p for f in folders for p in Path(f).rglob("*") if p.suffix in (".c", ".h")]
    for program in map(Path, programs):
        late = [p for p in source if p.stat().st_mtime > program.stat().st_mtime] if program.exists() else ["anything"]
        if late:
            sys.exit(f"FAIL {program} is older than {late[0]}. Build it first")


if __name__ == "__main__":
    fresh(*sys.argv[1:])
    print("PASS " + ", ".join(sys.argv[1:]) + " built from this source")
