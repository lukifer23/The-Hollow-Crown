"""Let each speaker finish a gesture on existing desktop gameplay routes.

Insert idle commands at real conversation markers. The optional recording
output is another normal --trace file with matching frame markers.
"""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
from tour import capture, gallery, markers

SPEAKERS = {
    "village": ("pip", "vico", "marn", "bellkeeper", "talla", "ivi", "una", "len", "fen"),
    "ride": ("ama",),
    "river": ("orla", "nim"),
    "hunt": ("veil",),
    "snow": ("yara",),
    "visitors": ("glazier", "ferryman"),
}
# Approximate time for each speaker's first emphasis, in 30 fps frames.
PEAK = dict(pip=26, vico=41, marn=27, bellkeeper=49, talla=37, ivi=42, una=48, len=45,
            fen=32, ama=23, orla=32, nim=40, veil=58, yara=40, glazier=31, ferryman=37)


def write_route(route, names, moments, file, index):
    starts = markers(f"build/{route}-points.txt")
    original=Path(f"build/{route}.txt").read_text().splitlines()
    out,frames=[],[]
    cursor=0
    for name in names:
        end=2*(1+starts[name])
        assert end>=cursor
        out.extend(original[cursor:end])
        cursor=end
        for age in moments or [PEAK[name]]:
            frame=len(out)//2-1+age
            key=name+str(age) if moments else name
            frames.append(f"{key} {frame} 0 0 0 3")
        out.extend(["0 0 0 0"]*(2*max(103, max(moments, default=0))))
    file.write_text("\n".join(out)+"\n")
    index.write_text("\n".join(frames)+"\n")


def lines(names=(), moments=(), width=480, save=None):
    seen={}
    with TemporaryDirectory() as tmp:
        folder=save or Path(tmp)
        folder.mkdir(exist_ok=True,parents=True)
        for route,people in SPEAKERS.items():
            visit=[x for x in people if not names or x in names]
            if not visit:
                continue
            path=folder/(route+".txt")
            idx=folder/(route+"-points.txt")
            write_route(route,visit,moments,path,idx)
            seen.update(capture(width=width,route=path,index=idx))
    return seen


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("names",nargs="*")
    p.add_argument("--at",nargs="+",type=int,default=[])
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--out",type=Path,default=Path("build/lines"))
    p.add_argument("--trace",action="store_true")
    a=p.parse_args()
    if not all(n in PEAK for n in a.names):
        p.error("Choose from "+", ".join(PEAK))
    if len(a.at)>10 or any(t<0 or t>360 for t in a.at):
        p.error("Choose up to 10 moments from frames 0 to 360.")
    gallery(lines(a.names,a.at,a.width,a.out if a.trace else None),a.out)
