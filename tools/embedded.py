"""Key .incbin data for Zig and check the complete asset block after linking."""
from hashlib import sha256
from pathlib import Path
import re
import sys


def packed():
    block = bytearray()
    entries = []
    for line in Path("src/render/assets.S").read_text().splitlines():
        if line.startswith(".balign "):
            block.extend(b"\0" * (-len(block) % int(line.split()[1])))
        elif ".incbin" in line:
            name = re.fullmatch(r'\w+: \.incbin "(build/\w+\.bin)"', line)[1]
            data = Path(name).read_bytes()
            if not data:
                raise ValueError(f"Empty asset {name}")
            entries.append((name, len(block), len(data)))
            block.extend(data)
    if not entries:
        raise ValueError("Missing asset list")
    return block, entries


def verify(program, block, entries):
    binary = Path(program).read_bytes()
    if block not in binary:
        # Point to the first difference even on a stripped cross build.
        offset = binary.find(block[:4096])
        if offset >= 0:
            for name, start, length in entries:
                if binary[offset+start:offset+start+length] != block[start:start+length]:
                    raise ValueError(f"{program} has stale or incomplete {name}")
        raise ValueError(f"{program} does not contain this build's full asset block")
    print(f"PASS {program} matches {len(entries)} packed assets ({len(block)} bytes)")


if __name__ == "__main__":
    block, entries = packed()
    if sys.argv[1] == "--key":
        if sorted(sys.argv[2:]) != sorted(name for name, _, _ in entries):
            sys.exit("Makefile ART and assets.S are out of step")
        print(sha256(block).hexdigest())
    else:
        for program in sys.argv[1:]:
            try:
                verify(program, block, entries)
            except ValueError as error:
                sys.exit(str(error))
