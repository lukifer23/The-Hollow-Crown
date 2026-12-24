"""Review characters on the same controller commands, at handheld resolution."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image
from tour import capture, gallery, markers
from views import SPRINT, Y, A, B, START, SELECT, LEFT, UP, DOWN, R
from looks import looks
from footwork import motion

ROUTES={
    "score":"chart oneRecord diary una lesson",
    "lamp":"collar reed named beacon",
    "adventure":"cloak mantle arrival lane orrin talla equipment livery hound guardian windup shell wings nest cinder cinderbook wardrobe festival",
    "kitchen":"kettle hearth",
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
NAMES=tuple(CASES)+tuple(ROUTES)+tuple(MOTION)+('corral','quarry','pinions','steadyflight','lake','alight','eggshell','hightower','decor','haunch','burrow','sidelong','cottage')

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


def pinions(binary, width):
    """Wake Rime and follow the outbound wingbeats and the bank off the cold perch."""
    key = markers("build/kite-points.txt")
    samples = []
    for label, start, stride, count in (
            ("wake","sleeper",1,76), ("lift","liftOff",2,79), ("bank","cold",3,52)):
        for i in range(count):
            samples.append(f"{label}{i:02} {key[start]+i*stride} 0 0 0 0")
    with TemporaryDirectory() as tmp:
        path = Path(tmp)/"beats.txt"
        path.write_text("\n".join(samples)+"\n")
        return capture(route="build/kite.txt",index=path,binary=binary,width=width)


def steadyflight(binary, width):
    # Switch on Steady camera through Settings. The extra pause never
    # advances flight. Start from an ordinary new traveler each time.
    cmds=Path("build/kite.txt").read_text().splitlines()
    steps=(START,DOWN,DOWN,DOWN,DOWN,A,UP,UP,UP,UP,A,B,B)
    keys=[line for mask in steps for line in (f"0 0 {mask} {mask}", "0 0 0 0")]
    cmds[4:4]=keys
    key=markers("build/kite-points.txt")
    samples=["reduce 9 0 0 0 0"]
    for name in ("liftOff","wings","profile","banking","swift","sails"):
        samples.append(f"{name} {key[name]+len(steps)} 0 0 0 0")
    with TemporaryDirectory() as tmp:
        route, index = Path(tmp)/"steady.txt",Path(tmp)/"stages.txt"
        route.write_text("\n".join(cmds)+"\n")
        index.write_text("\n".join(samples)+"\n")
        return capture(route=route,index=index,binary=binary,width=width)


def lake(binary, width):
    """Compare the northbound approach across the ice with the curled silhouette."""
    at=markers("build/kite-points.txt")["gold"]
    with TemporaryDirectory() as tmp:
        path=Path(tmp)/"shore.txt"
        path.write_text("".join(f"snow{i:02} {at+i*5} 0 0 0 0\n" for i in range(77)))
        return capture(route="build/kite.txt",index=path,binary=binary,width=width)


def friends(group,binary,width):
    """Stop at the watchtower. Stay together outside or send Cinder home."""
    rest=group=="eggshell"
    at=markers("build/points.txt")["cinder" if rest else "hill"]
    cmds=Path("build/adventure.txt").read_text().splitlines()[:2*(at+1)]
    shots=[]
    if rest:
        for n,(key,label) in enumerate(((SELECT,''),(LEFT,'order'),(A,'atBell'),(B,'emptyShell'),
                                        (A,'inspect'),(B,''),(START,''),(UP,''),(A,''),(A,'reloadShell'),
                                        (SELECT,''),(LEFT,''),(A,'comeBack'),(B,'byNest'))):
            cmds.extend((f"0 0 {key} {key}", "0 0 0 0"))
            if label:
                shots.append(f"{label} {at+n+1} 0 0 0 0")
        cmds.extend(("0 0 1 1","0 0 0 0"))
        for n in range(49):
            cmds.extend(("0 0 0 0","0 0 0 0"))
            if n in (9,25,41):
                shots.append(f"shellSong{n:02} {len(cmds)//2-1} 0 0 0 0")
    else:
        for n in range(316):
            # Back into the door, where the side posts can hide the whole path.
            move="-.294 -.956 64 0" if n>=234 else "0 0 0 0"
            cmds.append(move)
            if n%4==1:
                shots.append(f"pause{n+1:03} {len(cmds)//2-1} 0 0 0 0")
    with TemporaryDirectory() as tmp:
        route, index=Path(tmp)/"companions.txt",Path(tmp)/"stages.txt"
        route.write_text("\n".join(cmds)+"\n")
        index.write_text("\n".join(shots)+"\n")
        return capture(route=route,index=index,binary=binary,width=width)


def decor(binary,width):
    """Follow an owner from the front door to the loom and back to the reading chair."""
    steps=markers("build/decorator-points.txt")
    start=steps["firstChest"]
    frames={"doorway":start-16,"loom":start-4,"rugs":start-2}
    frames.update({key:steps[key] for key in ("firstChest","duckArrived","stillWrapped",
                   "chairPreview","mothCost","mothCheck","shelfView8","willReplace","fullHouse",
                   "storeBasket","fromFloor")})
    with TemporaryDirectory() as tmp:
        shows=Path(tmp)/"knot.txt"
        shows.write_text("".join(f"{name} {at} 0 0 0 0\n" for name,at in frames.items()))
        return capture(route="build/decorator.txt",index=shows,binary=binary,width=width)


def walkout(group,binary,width):
    """Check landings on-axis and diagonally. Each starts at a played milestone."""
    route,key,steps={
        "haunch":("ride","rider", (
            ("break",18,0,0,0), ("walk",42,0,.243,0), ("rise",42,.57,.84,SPRINT),
            ("bank",44,-.19,1,SPRINT|Y), ("after",24,-1,0,SPRINT))),
        "burrow":("lamp","beacon", (
            ("settle",180,0,0,0), ("bound",76,-.615,.759,0), ("run",86,-.33,.949,SPRINT),
            ("greet",216,0,0,0))),
        "sidelong":("lamp","beacon", (
            ("past",64,-.615,.759,0),("lope",76,-1,0,0), ("dash",54,-1,0,SPRINT),
            ("halt",58,0,0,0))),
        "cottage":("decorator","duetRest", (
            ("enter",2,0,0,R),("browse",2,0,0,DOWN),("shelves",2,0,0,R),
            ("mirror",2,0,0,LEFT),("close",2,0,0,B)))
    }[group]
    at=markers(f"build/{route}-points.txt")[key]
    moves=Path(f"build/{route}.txt").read_text().splitlines()[:2*(at+1)]
    shows=[]
    for label,duration,x,z,button in steps:
        for i in range(duration):
            moves.append(f"{x} {z} {button} {button if i==0 else 0}")
            if i%2 and (duration<100 or (i-1)%8==0):
                shows.append(f"{label}{i+1:02} {len(moves)//2-1} 0 0 0 0")
    with TemporaryDirectory() as d:
        path=Path(d)/"next.txt"
        index=Path(d)/"scenes.txt"
        path.write_text("\n".join(moves)+"\n")
        index.write_text("\n".join(shows)+"\n")
        return capture(route=path,index=index,binary=binary,width=width)


def views(group,binary,width):
    if group in ("haunch","burrow","sidelong","cottage"):
        return walkout(group,binary,width)
    if group=="kitchen":
        return capture(ROUTES[group].split(),width,binary,"build/village.txt","build/village-points.txt")
    if group=="decor":
        return decor(binary,width)
    if group=="hightower":
        return capture(("tower","gate"),binary=binary,width=width)
    if group in ("alight","eggshell"):
        return friends(group,binary,width)
    if group=="lake":
        return lake(binary,width)
    if group=="steadyflight":
        return steadyflight(binary,width)
    if group=="pinions":
        return pinions(binary,width)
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
