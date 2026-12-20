"""Replay a controller route with a real camera setting change at a landmark."""
import argparse
from pathlib import Path
import tempfile

from tour import capture, markers, gallery
from views import SCREENS


def prepare(script,index,route="inscribe",at="high"):
    points = Path("build")/("points.txt" if route=="adventure" else route+"-points.txt")
    original = (Path("build")/(route+".txt")).read_text().splitlines()
    start = markers(points)[at]+1
    # All eighteen simulation ticks are in menus. Finish with the second
    # back press, preserving every gameplay command on the original timeline.
    pause=[]
    for k in SCREENS["first"][2:]:
        pause.extend((f"0 0 {k} {k}","0 0 0 0"))
    pause.insert(1,pause.pop())
    original[2*start:2*start]=pause
    script.write_text("\n".join(original)+"\n")
    ticks=[]
    for line in points.read_text().splitlines():
        name,i,*other=line.split()
        if int(i)>=start:
            ticks.append(" ".join((name,str(int(i)+len(pause)//2),*other)))
    index.write_text("\n".join(ticks)+"\n")


def visor(names=(),width=480,binary="build/crown",route="inscribe",at="high",verify=True):
    with tempfile.TemporaryDirectory() as d:
        script,index=Path(d)/(route+".txt"),Path(d)/"points.txt"
        prepare(script,index,route,at)
        return capture(names,width,binary,script,index,verify)


if __name__=="__main__":
    arg=argparse.ArgumentParser(description=__doc__)
    arg.add_argument("names",nargs="*")
    arg.add_argument("--route",default="inscribe")
    arg.add_argument("--at",default="high")
    arg.add_argument("--out",type=Path,default=Path("build/visor"))
    arg.add_argument("--width",type=int,default=480)
    arg.add_argument("--trace",action="store_true",help="prepare the Sunmark verification route")
    args=arg.parse_args()
    if args.trace:
        with tempfile.TemporaryDirectory(dir="build") as d:
            script, index = Path(d)/"visor.txt", Path(d)/"visor-points.txt"
            prepare(script, index)
            script.replace("build/visor.txt")
            index.replace("build/visor-points.txt")
        raise SystemExit(0)
    gallery(visor(args.names,args.width,route=args.route,at=args.at,verify=not args.names),args.out)
