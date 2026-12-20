"""Photograph real outfit and face selections from one session in the creator."""
import argparse
import tempfile
from pathlib import Path

from tour import capture, gallery
from views import A, DOWN, UP, RIGHT, LEFT, R, X, Y, SELECT

# The colour order is shared with the creation screen.
CASES = [
    ("knot",   (0,0,0,0,0)),
    ("wind",   (1,1,2,2,1)),
    ("hood",   (2,2,4,4,2)),
    ("waves",  (3,3,6,3,3)),
    ("braids", (4,4,3,1,4)),
    ("curls",  (5,5,1,5,5)),
    ("crest",  (1,6,5,6,3)),
]


def field_looks(width,binary,reverse):
    # Confirm every look in a fresh character slot. Rotate the real
    # shoulder camera to see the field model at the valley entrance.
    shots={}
    with tempfile.TemporaryDirectory() as d:
        route,index=Path(d)/"play.txt",Path(d)/"points.txt"
        for name,values in CASES:
            keys=[A]
            for n,v in enumerate(values):
                if n:
                    keys.append(DOWN)
                keys.extend([RIGHT]*v)
            keys.append(A)
            lines=[]
            for k in keys:
                lines.extend((f"0 0 {k} {k}","0 0 0 0"))
            if not reverse:
                lines.extend(["0 0 0 0 1 0"]*78)
            lines.extend(["0 0 0 0"]*30)
            route.write_text("\n".join(lines)+"\n")
            index.write_text(f"{name} {len(lines)//2-1} 0 0 0 2\n")
            shots.update(capture(width=width,binary=binary,route=route,index=index))
    return shots


def looks(close=False, reverse=False, turn=0, width=480, binary="build/crown", field=False, trims=False):
    if field:
        return field_looks(width,binary,reverse)
    lines=[]
    frames=[]

    def press(key):
        lines.extend((f"0 0 {key} {key}", "0 0 0 0"))

    press(A)
    # Give the camera sixteen ticks to settle and avoid catching a blink
    # midway through the line-up of face samples.
    if close:
        press(X)
        for _ in range(8):
            press(0)
    if reverse:
        press(Y)
    for _ in range(turn):
        press(R)

    cases=CASES
    previous=(0,0,0,0,0)
    if trims:
        for key in (RIGHT,DOWN,RIGHT,RIGHT,RIGHT,RIGHT,DOWN,RIGHT,RIGHT,RIGHT,SELECT):
            press(key)
        cases=[("sun",(0,0,0,0)),("pine",(1,1,4,1)),("swallow",(2,2,3,2))]
        previous=(0,0,0,0)
    for name, values in cases:
        for i,(v,old) in enumerate(zip(values,previous)):
            if i:
                press(DOWN)
            for _ in range(abs(v-old)):
                press(RIGHT if v>old else LEFT)
            if trims and i<3:
                press(0)
                frames.append(f"{name}{i} {len(lines)//2-1} 0 0 0 1")
        previous=values
        frames.append(f"{name} {len(lines)//2-1} 0 0 0 1")
        press(DOWN)
    with tempfile.TemporaryDirectory() as temp:
        route,index=Path(temp)/"choose.txt",Path(temp)/"choose-points.txt"
        route.write_text("\n".join(lines)+"\n")
        index.write_text("\n".join(frames)+"\n")
        return capture(width=width,binary=binary,route=route,index=index)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--trims",action="store_true")
    p.add_argument("--field",action="store_true")
    p.add_argument("--close",action="store_true")
    p.add_argument("--reverse",action="store_true")
    p.add_argument("--turn", type=int,default=0)
    p.add_argument("--out",type=Path, default=Path("build/looks"))
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--binary",default="build/crown")
    options=vars(p.parse_args())
    out=options.pop("out")
    gallery(looks(**options),out)
