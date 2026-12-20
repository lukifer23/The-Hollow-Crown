"""Review characters on the same controller commands, at handheld resolution."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image
from tour import capture, gallery, markers
from views import SPRINT, Y
from looks import looks
from footwork import motion

ROUTES={
    "adventure":"cloak mantle arrival lane orrin talla equipment livery hound guardian windup shell wings nest cinder cinderbook wardrobe festival",
    "village":"apprentice pip toss welcome vico marn bellkeeper forge lift clang raised strike ivi una len fen bite reel",
    "spar":"close braids steel ash plunge nock guard closeShot stretch parried swing sunfall staff armored counter shuffle",
    "visor":"chart arrow closeShot stretch parried swing sunfall staff ward resound",
    "visitors":"millVoice glazier oarsman eda jory joryAtWork",
    "parade":"bill lane spring reply rematch spring2 reply2 kites silk rook fan burst ring",
    "wild":"hide flock nosing harebook lambbook fawnbook kitebook",
    "wedding":"mallow southBend wingMap mapTube livingBeech",
    "ride":"ama meadow saddle meadowrace millrace rider license hartbridge",
    "kite":"dozing sleeper stirring rime sanctuary liftOff wings profile hoop airborne hatchlings banking sails",
    "naturalist":"goldenBirds barley flint locket",
    "pasture":"barleyBarn firstEwe bran hillView roseWool turnout",
    "forest":"keeper wick avenue curl spring branch second",
    "glide":"nearUp nearOpen branches nearBank nearFree nearLane",
    "livingday":"patrol toFold morningForge marketDay fieldStudy riverRain dusk nightStreet",
    "tern":"warmFeet lowOverReeds runHome plume lampMaker saltRunner littleCloud",
    "decorator":"opening lowRoost duetRest duetSnooze chairTale turnPage longEnding",
    "kettle":"shellEyes borrowers potSupper",
}
MOTION={
    "walk":dict(name="walk",effort=.4),
    "run":dict(name="run"),
    "jump":dict(name="jump",direction=45),
    "brake":dict(name="brake",direction=90),
    "sword":dict(name="swing",direction=90,angle=146),
    "first":dict(name="swing",first=True),
    "bow":dict(name="sight",weapon=1,first=True),
    "maul":dict(name="toll",weapon=3),
    "weave":dict(name="weave")
}
CASES={"detail":dict(close=True),"choice":{},"rear":dict(reverse=True),"profile":dict(close=True,turn=6)}
NAMES=tuple(CASES)+tuple(ROUTES)+tuple(MOTION)+('corral','quarry')

def corral(binary, width):
    """Use the actual checkpoint restart on the post road. Camera looks north."""
    point = markers("build/ride-points.txt")["rider"]
    commands = Path("build/ride.txt").read_text().splitlines()[:2*(point+1)]
    shots=[]
    for label, frames, stick, key in (
            ("stand",16,0,0), ("walk",66,.23,0), ("trot",42,1,0),
            ("gallop",34,1,SPRINT), ("leap",62,1,SPRINT|Y),
            ("steady",22,0,0), ("pivot",28,-1,0)):
        for n in range(frames):
            commands.append(f"{stick} 0 {key} {key if n==0 else 0}")
            if n%2:
                shots.append(f"{label}{n+1:02} {len(commands)//2-1} 0 0 0 0")
    with TemporaryDirectory() as tmp:
        route, index = Path(tmp)/"mount.txt", Path(tmp)/"stages.txt"
        route.write_text("\n".join(commands)+"\n")
        index.write_text("\n".join(shots)+"\n")
        return capture(route=route, index=index, binary=binary, width=width)


def quarry(binary, width):
    """Stop just before choosing the staff. Watch the stone hound pounce."""
    point = markers("build/points.txt")["hound"]
    commands = Path("build/adventure.txt").read_text().splitlines()[:2*(point-6)]
    shots=[]
    for n in range(118):
        commands.append("0 0 0 0")
        if n%4 == 1:
            shots.append(f"ford{n+1:03} {len(commands)//2-1} 0 0 0 0")
    with TemporaryDirectory() as tmp:
        route, index = Path(tmp)/"ford.txt", Path(tmp)/"stages.txt"
        route.write_text("\n".join(commands)+"\n")
        index.write_text("\n".join(shots)+"\n")
        return capture(route=route,index=index,binary=binary,width=width)


def views(group,binary,width):
    if group=="quarry":
        return quarry(binary,width)
    if group=="corral":
        return corral(binary, width)
    opts=dict(binary=binary,width=width)
    if group in CASES:
        return looks(**opts,**CASES[group])
    if group in MOTION:
        return motion(**opts,**MOTION[group])
    index="points.txt" if group=="adventure" else group+"-points.txt"
    return capture(ROUTES[group].split(), route=f"build/{group}.txt", index=f"build/{index}", **opts)

def pair(current,base,out):
    # Original pixels, with the older build on the left. No frame blending.
    for name,new in current.items():
        with Image.open(base/(name+".png")) as old:
            if old.size != new.size:
                raise ValueError(f"Output dimensions changed at {name}")
            both=Image.new("RGB",(old.width*2,old.height))
            both.paste(old,(0,0))
            both.paste(new,(old.width,0))
            both.save(out/(name+"-pair.png"))

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("groups",nargs="*",help=", ".join(NAMES))
    p.add_argument("--binary",default="build/crown")
    p.add_argument("--out",type=Path,default=Path("build/cast"))
    p.add_argument("--before",type=Path,help="an earlier output directory, captured with the same traces")
    p.add_argument("--width",type=int,default=480)
    args=p.parse_args()
    if not set(args.groups).issubset(NAMES):
        p.error("Unknown group")
    if args.before and args.before.resolve()==args.out.resolve():
        p.error("Keep before and after captures separate")
    for name in args.groups or NAMES:
        shots=views(name,args.binary,args.width)
        gallery(shots,args.out/name)
        if args.before:
            pair(shots,args.before/name,args.out/name)
        print(f"{name} {len(shots)} frames",flush=True)
