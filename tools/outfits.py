"""Compare each suit on a traveler in the journal through real pad inputs."""
import argparse
from pathlib import Path
import tempfile

from tour import capture, gallery
from views import A, DOWN, RIGHT, LEFT, X, Y, SELECT

DESIGNS=("wayfarer","guard","post","glass","storm","quilt")


def outfits(style=1, coat=0, width=480, binary="build/crown",turn=0):
    lines=[]
    frames=[]
    def tap(k):
        lines.extend((f"0 0 {k} {k}","0 0 0 0"))
    def shot(name):
        frames.append(f"{name} {len(lines)//2-1} 0 0 0 5")
    tap(A)
    for _ in range(coat):
        tap(RIGHT)
    tap(DOWN)
    for _ in range(style):
        tap(RIGHT)
    tap(A)
    tap(SELECT)
    shot("tabs")
    tap(LEFT)
    tap(LEFT)
    for _ in range(abs(turn)):
        lines.extend([f"0 0 0 0 {1 if turn>0 else -1} 0"]*2)
    for name in DESIGNS:
        shot(name)
        tap(Y)
        shot(name+"_back")
        tap(X)
        shot(name+"_detail")
        tap(Y)
        shot(name+"_zoom")
        tap(X)
        tap(DOWN)
    with tempfile.TemporaryDirectory() as temp:
        route,index=Path(temp)/"outfits.txt",Path(temp)/"outfits-points.txt"
        route.write_text("\n".join(lines)+"\n")
        index.write_text("\n".join(frames)+"\n")
        return capture(width=width, binary=binary, route=route, index=index)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--style",type=int,choices=range(7),default=1)
    p.add_argument("--coat",type=int,choices=range(6),default=0)
    p.add_argument("--turn",type=int,default=0)
    p.add_argument("--out",type=Path,default=Path("build/outfits"))
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--binary",default="build/crown")
    options=vars(p.parse_args())
    out=options.pop("out")
    gallery(outfits(**options),out)
