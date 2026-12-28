"""A tiny open sheet and a closed, partly inside-out box through the offline mesh tool."""
from pathlib import Path
import subprocess
import tempfile


def mesh(name, points, faces):
    vertices = "".join("    {%d,%d,%d,WAIST},\n" % p for p in points)
    colors = "".join("    {%d,%d,%d,COAT,%d},\n" % f for f in faces)
    return (f"static const JointPoint {name}_points[]={{\n" + vertices + "};\n"
            f"static const Facet {name}_faces[]={{\n" + colors + "};\n")


points = [(x, y, z) for z in (-400, 400) for y in (-400, 400) for x in (-400, 400)]
# Put the far wall last, well past the first sixteen candidates.
quads = [(0, 2, 3, 1), (0, 1, 5, 4), (1, 3, 7, 5), (3, 2, 6, 7), (2, 0, 4, 6), (4, 5, 7, 6)]
shell = []
for a, b, c, d in quads:
    shell.extend([(a, b, c, 7), (a, c, d, 6)])
inside = [(0, 0, 0, 4)] * 16
source = shell[:6] + inside + shell[6:]
# Reversing every other triangle must also repair the winding in the output.
turned = [(a, c, b, tint) if i % 2 else (a, b, c, tint)
          for i, (a, b, c, tint) in enumerate(source)]
expected = [(a, b, c, tint + (16 if a != b else 0)) for a, b, c, tint in source]
sheet = mesh("paper", points, [shell[0], shell[1]])

with tempfile.TemporaryDirectory() as folder:
    header = Path(folder) / "sample.h"
    header.write_text(mesh("box", points, turned) + sheet)
    subprocess.run(["build/backs", header], check=True)
    assert header.read_text() == mesh("box", points, expected) + sheet
    for bad in (-1, len(points)):
        header.write_text(mesh("bad", points, [(0, 1, bad, 2)]))
        before = header.read_bytes()
        assert subprocess.run(["build/backs", header]).returncode == 4
        assert header.read_bytes() == before
print("PASS offline winding, open and degenerate faces, separate meshes, invalid points")
