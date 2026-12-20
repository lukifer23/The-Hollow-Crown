"""Review characters on the same controller commands, at handheld resolution."""
import argparse
from pathlib import Path

from PIL import Image
from tour import capture, gallery
from looks import looks
from footwork import motion

ROUTES={
    "adventure":"cloak mantle arrival lane orrin talla equipment livery hound guardian windup shell wings nest cinder cinderbook wardrobe festival",
    "village":"apprentice pip toss welcome vico marn bellkeeper forge lift clang raised strike ivi una len fen bite reel",
    "spar":"close braids steel ash plunge nock guard closeShot stretch parried swing sunfall staff armored counter shuffle",
    "visor":"chart arrow closeShot stretch parried swing sunfall staff ward resound",
    "visitors":"millVoice glazier oarsman eda jory joryAtWork",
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
NAMES=tuple(CASES)+tuple(ROUTES)+tuple(MOTION)

def views(group,binary,width):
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
