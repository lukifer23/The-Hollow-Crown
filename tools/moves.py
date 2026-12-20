"""Review the equipped model, both hands and the stages of each swing in-game."""
import argparse
import tempfile
from pathlib import Path

from tour import capture, markers, gallery
from views import A, DOWN, X, Y, RIGHT, R, L

MOTIONS = {
    "cut": (0, 5, 7, 9, 12, 14, 17, 21),
    "back": (0, 4, 6, 8, 10, 11, 14, 18),
    "sun": (0, 6, 10, 12, 13, 14, 16, 23),
    "counter": (0, 3, 6, 9, 10, 11, 15, 21),
    "draw": (0, 4, 7, 10, 14, 15, 17, 22),
    "cast": (0, 5, 9, 10, 12, 13, 16, 21),
    "slip": (0, 3, 6, 8, 10, 13, 16, 21),
    "mend": (0, 5, 9, 12, 17, 20, 24, 32),
    "swing": (0, 5, 10, 14, 17, 20, 27, 36),
    "toll": (0, 10, 15, 21, 26, 30, 32, 34, 37, 41, 48, 56),
    "sight": (0,4,7,11,16,28,37,38,39,42,47,53),
    "wheel": (0, 5, 8, 11, 14, 17, 20, 23, 26, 29, 32, 35, 38, 43),
    "weave": (0,5,10,14,17,18,21,25,29,32,35,40,46,52),
    "dive": (0,4,8,11,14,16,18,21,24,29,34,38),
    "guard": (7,)
}


def moves(names=(), turn=0, width=480, binary="build/crown"):
    at_pack = markers("build/points.txt")["equipment"]
    lines = Path("build/adventure.txt").read_text().splitlines()[:2*(at_pack+1)]
    frames = []
    def snap(name):
        if len(lines)%2:
            step()
        frames.append(f"{name} {len(lines)//2-1} 0 0 0 0")
    def step(button=0):
        lines.append(f"0 0 {button} {button}")
    def press(button):
        step(button)
        step()
    for weapon in ("steel","ash","glass"):
        if not names or "pack" in names:
            snap(weapon)
        press(DOWN)
    press(X)
    press(Y)
    for i in range(abs(turn)):
        press(R if turn>0 else L)
    for key,points in MOTIONS.items():
        if not names or key in names:
            step(A)
            start=len(lines)
            for age in points:
                while len(lines)<start+3*age:
                    step()
                snap(f"{key}{age}")
        press(RIGHT)
    with tempfile.TemporaryDirectory() as d:
        route,index=Path(d)/"demonstrate.txt",Path(d)/"poses.txt"
        route.write_text("\n".join(lines)+"\n")
        index.write_text("\n".join(frames)+"\n")
        return capture(width=width,binary=binary,route=route,index=index)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("names", nargs="*",help="Choose from pack, "+", ".join(MOTIONS))
    p.add_argument("--turn",type=int,default=0)
    p.add_argument("--out",type=Path,default=Path("build/moves"))
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--binary",default="build/crown")
    options=vars(p.parse_args())
    out=options.pop("out")
    gallery(moves(**options),out)
