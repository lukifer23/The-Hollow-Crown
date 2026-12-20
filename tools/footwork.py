"""Inspect actual control response, including airborne and planted frames."""
import argparse
from math import sin,cos,radians
from pathlib import Path
import tempfile

from tour import capture, markers, gallery
from views import SCREENS,B,L,R,RIGHT,SHOT,SPRINT,X,Y

STEPS={
    "hop": (1, 3, 6, 8, 11, 13, 15, 16),
    "jump": (2,7,13,21,30,39,44,48),
    "run": (2, 5, 8, 11, 14, 17, 20, 23),
    "walk": (2, 5, 8, 11, 14, 17, 20, 23),
    "guard": (1,2,3,4,6,8,11,15),
    "wall": (30,54,66,82,94,98,102,106),
    "switch": tuple(range(2,38,2)),
    "quick": tuple(range(2,52,2)) + tuple(range(74,100,2)),
    "cancel": tuple(range(6,32,2)),
    "sight": tuple(range(2,48,4))+tuple(range(48,78,2)),
    "strafe": tuple(range(2,82,4)),
    "shuffle": tuple(range(2,62,2)),
    "reverse": tuple(range(2,68,2)),
    "brake": tuple(range(2,40,2)),
    "turn": tuple(range(2,70,2)),
    "toll": tuple(range(2,62,2)),
    "swing": tuple(range(2,40,2)),
    "swoop": tuple(range(12,72)),
    "dive": tuple(range(2,64,2)),
    "wheel": tuple(range(2,48,2)),
    "weave": tuple(range(2,58,2)),
    "kindle": tuple(range(2,32,2)),
    "chain": tuple(range(2,84,2))
}


def motion(name="hop", direction=90, angle=0, weapon=0, width=480, binary="build/crown", first=False, effort=1.0):
    # The entrance to the High Watch has space and light from all sides.
    route,gate=("foundry","ready") if weapon==3 else ("spar","high")
    if name=="swoop":
        route,gate="kestrel","firstBlade"
        first=not first  # this route arrives at the bridge in first person
    if name=="wheel":
        gate="lesson"
    if name=="weave":
        route,gate="weave","closeView" if first else "waitForIt"
        weapon,first=0,False  # Both branches enter with the staff already drawn.
    if name=="kindle":
        weapon=2
    at_gate=markers(f"build/{route}-points.txt")[gate]
    start=Path(f"build/{route}.txt").read_text().splitlines()[:2*(at_gate+1)]
    if first:
        for key in SCREENS["first"][2:]:
            start.extend((f"0 0 {key} {key}","0 0 0 0"))
    for _ in range(weapon%3):
        start.extend((f"0 0 {RIGHT} {RIGHT}","0 0 0 0"))
    turn=radians(angle)
    while abs(turn)>.0001:
        u=min(max(turn,-.04),.04)
        start.append(f"0 0 0 0 {u/.04} 0")
        turn-=u
    if name=="wall":
        start.extend(["0 0 0 0 0 1"]*10)
    if name!="weave":
        start.extend(["0 0 0 0"]*60)
    if len(start)%2:
        start.append("0 0 0 0")
    aim=radians(direction-angle)
    snaps={}
    with tempfile.TemporaryDirectory() as tmp:
        route,index=Path(tmp)/"footwork.txt",Path(tmp)/"moments.txt"
        for parity in (0,1):
            points=[n for n in STEPS[name] if n%2==parity]
            if not points:
                continue
            commands=start+["0 0 0 0"]*parity
            frames=[]
            for n in range(1,max(points)+1):
                x,z=effort*sin(aim),effort*cos(aim)
                if name=="reverse" and n>=25:
                    x,z=-x,-z
                if name=="turn" and n<16:
                    x,z=0,effort
                if name=="brake" and n>=19:
                    x=z=0
                if name in ("guard","chain","toll","swing","switch","quick","cancel","sight","wheel","kindle","weave","dive"):
                    x=z=0
                key={"hop":B,"jump":Y,"run":SPRINT,"walk":0,"guard":L if n<=9 else 0,
                     "sight":L|SHOT if n<=56 else 0,
                     "strafe":L|SHOT if n<=56 else 0,
                     "shuffle":L,"reverse":L,"brake": SPRINT, "turn":SPRINT,
                     "swoop":Y if n<=36 else X if n==37 else 0,
                     "dive":Y if n==1 else X if n==21 else 0,
                     "wheel":L|X if n==1 else 0,
                     "weave":L|X if n==1 else 0, "kindle":R if n==1 else 0,
                     "chain":X,"toll":X if n<=24 else 0,"swing":X if n<=3 else 0,
                     "wall":X if n>=94 else 0,
                     "switch":RIGHT if n in (2,14,26) else 0,
                     "quick": SHOT if 2<=n<=49 else R if n>=76 else 0,
                     "cancel":X if n<=12 else L}[name]
                press = n==(94 if name=="wall" else 1)
                if name=="switch" or name=="quick":
                    press = n in ((2,14,26) if name=="switch" else (2,76))
                if name=="swoop":
                    press = n in (1,37)
                    x,z=0,effort
                if name=="dive" and n==21:
                    press=True
                if name=="cancel" and n==13:
                    press = True
                commands.append(f"{x} {z} {key} {key if press else 0}")
                if n in points:
                    frames.append(f"{name}{n} {len(commands)//2-1} 0 0 0 2")
            route.write_text("\n".join(commands)+"\n")
            index.write_text("\n".join(frames)+"\n")
            snaps.update(capture(width=width,binary=binary,route=route,index=index))
    return {f"{name}{n}":snaps[f"{name}{n}"] for n in STEPS[name]}


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("name",choices=STEPS)
    p.add_argument("--first",action="store_true")
    p.add_argument("--angle",type=float,default=0,help="camera turn in degrees from north")
    p.add_argument("--direction",type=float,default=90,help="world heading in degrees from north")
    p.add_argument("--effort",type=float,default=1.0,help="Stick deflection after dead-zone shaping")
    p.add_argument("--weapon",type=int,choices=range(4),default=0,
                   help='0 sword, 1 bow, 2 staff or 3 Bell maul')
    p.add_argument("--out",type=Path,default=Path("build/footwork"))
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--binary",default="build/crown")
    options=vars(p.parse_args())
    out=options.pop("out")
    gallery(motion(**options),out)
