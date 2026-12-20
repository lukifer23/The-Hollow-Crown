"""Rehearse the chase camera with live steering, jump and pause commands."""
import argparse
from pathlib import Path
import tempfile

from tour import capture, gallery, markers

BOUGHS = ("loaf", "lute", "row", "book")


def branches(names=BOUGHS,width=480,samples=18):
    # A replay frame spans two ticks. The second course includes a
    # twenty-tick freeze plus the pause/resume commands.
    times=markers("build/forest-points.txt")
    with tempfile.TemporaryDirectory() as d:
        index=Path(d)/"checkpoints.txt"
        lines=[]
        for bough in names:
            for i in range(samples):
                frame=round(i*268/(samples-1))
                hold=11 if bough=="lute" and frame>60 else 0
                lines.append(f"{bough}{i:02} {times[bough]+frame+hold} 0 0 13 29\n")
        index.write_text("".join(lines))
        return capture(width=width,route="build/forest.txt",index=index)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bough",nargs="*",help="loaf, lute, row and/or book")
    parser.add_argument("--out",type=Path,default=Path("build/boughs"))
    parser.add_argument("--width",type=int,default=480)
    parser.add_argument("--samples",type=int,default=18,help="2-24 samples per ride")
    args=parser.parse_args()
    names=args.bough or BOUGHS
    if not 2<=args.samples<=24 or len(names)>4 or not set(names)<=set(BOUGHS):
        parser.error("Expected up to four named boughs and 2-24 samples per ride")
    gallery(branches(names,args.width,args.samples),args.out)
