#!/usr/bin/env python3
"""Compare raw Metal frames at common ticks of 30, 60 and 120 Hz replays."""
import argparse
import csv
import math
from pathlib import Path

from march import march_motion
from weapons import MOVES, weapon_motion


JOINTS = ("left", "right", "head")
POSITIONS = tuple(f"{name}_{axis}" for name in JOINTS for axis in "xyz")
PERFORMANCE = ("character","tool","form","attack","strike","guard","fold","tension",
               "recover","dodge","facing","aim","contact","stride","air","struck",
               "arrows","charged","through") + POSITIONS


FLIGHT_POINTS = ("seat","port","starboard","root")
FLIGHT = ("mount","roll","tilt","flap","loop","mail","stage_age") + tuple(
    name + "_" + axis for name in FLIGHT_POINTS for axis in "xyz")


def flight_performance(frames, samples):
    """Check the final rider transform and both outer spars against the same flight."""
    if not set(FLIGHT).issubset(frames[0]):
        raise ValueError("Missing flight trace. Record the flight again.")
    mounts = {f["mount"] for f in frames}
    if mounts not in ({"1"},{"2"}):
        raise ValueError("A continuous clip must feature one flying mount.")
    if any(not math.isfinite(float(f[k])) for f in frames for k in FLIGHT):
        raise ValueError("Invalid flight coordinates or missing rider.")
    paths = {n: [[float(f[n+"_"+k]) for k in "xyz"] for f in frames] for n in FLIGHT_POINTS}
    if min(map(math.dist,paths["port"],paths["starboard"]))<2.5:
        raise ValueError("The wings collapsed during flight.")
    # View and joints move in arcs. The mount's world position must be a
    # straight half step between the authored 60 Hz positions. Skip the
    # first half frame because its preceding position is outside the clip.
    if samples==2:
        root = paths["root"]
        error = max(math.dist(root[i],[(a+b)*.5 for a,b in zip(root[i-1],root[i+1])])
                    for i in range(2,len(frames),2))
        if error>.00005:
            raise ValueError(f"Missed flight position by {error*1000:.2f} mm.")
        for field in ("flap","loop","stage_age","roll","tilt"):
            values=[float(f[field]) for f in frames]
            for i in range(2,len(frames),2):
                if field in ("flap","loop","stage_age") and abs(values[i-1]-values[i+1])>1:
                    continue   # A button press or a new attack has a fresh timer.
                if abs(values[i]-(values[i-1]+values[i+1])*.5)>.00001:
                    raise ValueError(f"Discontinuous {field} at {frames[i]['tick']}.")
    steps = {n:max(map(math.dist,points,points[1:])) for n,points in paths.items()}
    print(f"Rider {steps['seat']:.4f} m, port {steps['port']:.4f} m, "
          f"starboard {steps['starboard']:.4f} m maximum steps at {samples*60} Hz")
    if steps["seat"]*samples>.55 or max(steps.values())*samples>.77:
        raise ValueError("A rider or wingtip jumped during flight.")


def combat_performance(frames, move):
    """Measure the final, skinned wrists and neck, including every 120 Hz half-step."""
    if any(key not in frames[0] for key in PERFORMANCE):
        raise ValueError("Missing combat trace. Regenerate both recordings.")
    if len(frames)<4 or any(row["character"]!="1" for row in frames):
        raise ValueError(f"Expected the traveller on every frame of {move}.")
    joints = [tuple(tuple(float(row[name+"_"+axis]) for axis in "xyz") for name in JOINTS)
              for row in frames]
    if not all(math.isfinite(c) for pose in joints for xyz in pose for c in xyz):
        raise ValueError(f"Invalid joint coordinates during {move}.")
    step = max(math.dist(a,b) for prev,now in zip(joints,joints[1:]) for a,b in zip(prev,now))
    deviation = max(math.dist(b,[(u+v)*.5 for u,v in zip(a,c)])
                    for i in range(2,len(joints)-1,2) for a,b,c in zip(*joints[i-1:i+2]))
    print(f"{move} at 120 Hz, peak joint step {1000*step:.1f} mm, "
          f"midpoint deviation {1000*deviation:.1f} mm")
    if step>.19 or deviation>.065:
        raise ValueError(f"A wrist or the neck jumps during {move}.")
    ticks = frames[1::2]
    contacts = [r for r in ticks if int(r["attack"]) and float(r["strike"])==int(r["contact"])]
    if not contacts or any(abs(math.remainder(float(r["facing"])-float(r["aim"]),math.tau))>.0001
                           for r in contacts):
        raise ValueError(f"Character and target direction must agree on contact during {move}.")
    if move=="parry":
        if (max(float(r["guard"]) for r in ticks)<.99 or not int(contacts[0]["struck"]) or
                int(contacts[0]["contact"])!=5):
            raise ValueError("Expected a full guard followed by a connecting counter.")
    else:
        launches = [now for prev,now in zip(ticks,ticks[1:]) if int(now["arrows"])>int(prev["arrows"])]
        if len(launches)!=(1 if move=="eaststring" else 2) or launches!=contacts:
            raise ValueError(f"Arrows must leave the string on each release during {move}.")
        if any(bool(int(r["charged"]))!=(move=="eaststring") for r in launches):
            raise ValueError(f"Unexpected bow charge during {move}.")
        if move=="lunge" and max(int(r["dodge"]) for r in ticks)<15:
            raise ValueError("Expected a dodge ahead of the bow draw.")


def door_crossing(frames, samples):
    """Check an actual doorway, including the very first frame in the new room."""
    entries = 0
    cut_tick = None
    for i in range(1, len(frames)):
        a, b = frames[i-1:i+1]
        entering = a["area"] != b["area"]
        if entering:
            entries += 1
            if b["page"] != "2" or i % samples:
                raise ValueError(f"Unexpected area change at {b['tick']}.")
            boom = math.hypot(float(b["eye_x"])-float(b["x"]),float(b["eye_z"])-float(b["z"]))
            if not 0 < boom < 6 or int(b["shadow_triangles"])<=0 or b["raw"] == a["raw"]:
                raise ValueError(f"Stale doorway frame at {b['tick']}, boom {boom:.2f} m.")
            print(f"Door {a['area']} to {b['area']} at {b['tick']}, first boom {boom:.2f} m.")
        if entering or a["page"]!=b["page"]:
            cut_tick = b["tick"]
            continue
        if b["page"]=="2" and b["tick"]!=cut_tick:
            move = math.dist([float(a[k]) for k in ("eye_x","eye_y","eye_z")],
                             [float(b[k]) for k in ("eye_x","eye_y","eye_z")])
            if b["raw"]==a["raw"] or move*samples>.32:
                raise ValueError(f"Repeated movement or camera jump at {b['tick']}, {move:.3f} m.")
    if entries != 1:
        raise ValueError(f"Expected one doorway, saw {entries}.")


def city_orbit(frames, samples):
    # forest/tide is at model tick 113. The first 65 ticks lead up to the
    # marker, then the player turns right as the automatic reveal finishes.
    for i, frame in enumerate(frames):
        age = 113 - 65 + (i+1)/samples - 1
        u = min(age/170, 1.)
        angle = .17 + .452*u*u*(3-2*u) + .027*max(0,age-113)
        expected = (-math.sin(angle)*14.15, 34., 26.-math.cos(angle)*14.15)
        actual = [float(frame[k]) for k in ("eye_x","eye_y","eye_z")]
        if (abs(float(frame["yaw"])-angle) > .00001 or abs(float(frame["pitch"])-.624) > .00001
                or math.dist(expected,actual) > .0001):
            raise ValueError(f"The city camera left its orbit at {frame['tick']}.")
    # Maximum rail speed = radius times maximum manual + eased angular speed.
    return 14.15*(.027 + .452*1.5/170)


def hair_motion(frames, samples, expected):
    def tip(f):
        return tuple(float(f["hair_"+axis]) for axis in "xyz")
    if "hair_corners" not in frames[0]:
        raise ValueError("Regenerate the recording with hair tracking.")
    if any(int(f["hair_corners"])<=0 for f in frames):
        raise ValueError("Lost the traveler's hairstyle in the Metal batch.")
    if expected=="hood":
        if any(int(f["hair_style"])!=2 or int(f["hair_tips"]) or float(f["hair_peak"]) for f in frames):
            raise ValueError("The fixed hood picked up hair motion.")
        return
    if any(min(int(f["hair_fixed"]), int(f["hair_tips"])) < 1 for f in frames):
        raise ValueError("Lost the traveler's pinned roots or moving tips.")
    peak = max(float(f["hair_peak"]) for f in frames)
    step = [math.dist(tip(a),tip(b)) for a,b in zip(frames,frames[1:])]
    moving = sum(s>1e-6 for s in step)
    print(f"Hair {moving} of {len(step)} steps changed, peak {peak:.4f} m, "
          f"largest step {max(step):.4f} m at {60*samples} Hz.")
    if (not .001 < peak < .25 or any(not math.isfinite(s) for s in step) or
            max(step)*samples > .06 or moving < len(step)*.95):
        raise ValueError("Hair motion stopped or jumped relative to the head.")


CLOCKWORK = ("brass","gear","iris","stroke","lift","blow","core","wind","pulse","attacks",
             "fist0_x","fist0_y","fist0_z","fist1_x","fist1_y","fist1_z")


def keeper_motion(frames, samples):
    if any(k not in frames[0] for k in CLOCKWORK):
        raise ValueError("Regenerate the recording with the keeper's joint trace.")
    if any(int(f["brass"])!=1 or not int(f["shadow_triangles"]) for f in frames):
        raise ValueError("Lost the keeper or its casters.")
    def fist(row,hand):
        return tuple(float(row[f"fist{hand}_{k}"]) for k in "xyz")
    blows=set()
    peak=0
    for a,b in zip(frames,frames[1:]):
        if a["gear"]==b["gear"] or a["iris"]==b["iris"]:
            raise ValueError(f"The escapement stopped at tick {b['tick']}.")
        if not 0<=float(b["stroke"])<=.057 or not 0<float(b["core"])<=1:
            raise ValueError("Invalid axle excursion or core intensity.")
        peak=max(peak,*(math.dist(fist(a,i),fist(b,i)) for i in range(2)))
        if a["attacks"]!=b["attacks"]:
            if int(a["wind"])!=1 or int(b["wind"]) or float(b["blow"])<.98:
                raise ValueError("The punch and contact tick disagree.")
            blows.add(int(b["pulse"]))
    if blows!={0,1} or max(float(f["lift"]) for f in frames)<.99 or peak*samples>.31:
        raise ValueError("Missing the single strike, the wave or a smooth arm swing.")
    print(f"Brass keeper at {60*samples} Hz, both releases, peak fist step {1000*peak:.1f} mm")


def crypt_motion(path,frames,hz,kind):
    # Use the same opponent across its wind-up, contact, interruption and
    # defeat. Another sentinel in the room cannot satisfy this check.
    target={"undertow":"28","sentinel":"22","wisp":"27"}[kind]
    seen=[]
    for f in frames:
        f["enemy"]=None
    with (path/"actors.csv").open() as stream:
        for row in csv.DictReader(stream):
            if row["id"]!=target:
                continue
            i=int(row["frame"])
            if (not 0<=i<len(frames) or frames[i]["tick"]!=row["tick"] or
                    frames[i]["enemy"] is not None or row["kind"]!=kind):
                raise ValueError(f"Invalid {kind} actor trace at frame {i}.")
            frames[i]["enemy"]={k:v for k,v in row.items() if k!="frame"}
            if int(row["triangles"]):
                seen.append(row)
    if len(seen)<hz or max(float(r["raise"]) for r in seen)<.98:
        raise ValueError(f"Missing {kind} preparation or visible model.")
    if (not any(int(r["fading"]) for r in seen) or
            any(bool(int(r["lit"]))==bool(int(r["fading"])) for r in seen)):
        raise ValueError(f"Missing or illuminated {kind} collapse.")
    def position(r,point):
        return tuple(float(r[point+"_"+axis]) for axis in "xyz")
    bounds={"helm":.19}
    if kind!="wisp":
        bounds.update(hand=.29,grip=.29,tip=.75 if kind=="undertow" else .47)
    if kind=="undertow":
        bounds["bell"]=.29
        if (max(float(r["summon"]) for r in seen)<.98 or
                any(float(r["drop"])>.01 for r in seen if float(r["summon"])>0)):
            raise ValueError("Calling the wisps must not replay the canceled strike.")
        close=[f for f in frames if float(f["arm"])<.5]
        if not close or any(f["character"]!="1" or f["enemy"] is None or
                            not int(f["enemy"]["triangles"]) for f in close):
            raise ValueError("Lost a combatant while passing the column.")
    if kind=="sentinel" and max(float(r["shield"]) for r in seen)<.99:
        raise ValueError("The sentinel never raised its shield.")
    releases=[]
    peak=0
    for a,b in zip(seen,seen[1:]):
        if int(b["frame"])!=int(a["frame"])+1:
            raise ValueError(f"Missing {kind} rig at tick {b['tick']}.")
        if a["attacks"]!=b["attacks"]:
            if not int(a["wind"]) or int(b["wind"]) or float(b["drop"])<.98:
                raise ValueError(f"Missed {kind} contact at {b['tick']}.")
            releases.append(b["tick"])
        for point,limit in bounds.items():
            step=math.dist(position(a,point),position(b,point))
            if not math.isfinite(step) or step*hz>limit*60:
                raise ValueError(f"{kind} {point} discontinuity at {b['tick']}, {step:.4f} m.")
            peak=max(peak,step)
    if len(releases)!=1:
        raise ValueError(f"Expected one visible {kind} release, got {releases}.")
    print(f"{kind} at {hz} Hz, first displayed release {releases[0]}, largest step {peak:.4f} m")


def crypt_passage(frames, hz):
    """The journey includes doors, a round trip to the title, dialogue and the map."""
    delta = 60 / hz
    peak = moving = cuts = 0
    previous = None
    for f in frames:
        if (f["area"], f["page"]) != ("35", "2"):
            previous = None
            continue
        tick = f["tick"]
        if not int(f["character"]) or not int(f["shadow_triangles"]):
            raise ValueError(f"Missing traveler or shadow casters in the crypt at {tick}.")
        if previous is None:
            # Without an outgoing pose in this scene there is nothing
            # to interpolate from. Only this first tick can hold still.
            cut = tick
            cuts += 1
        else:
            step = math.dist([float(f["eye_"+k]) for k in "xyz"],
                             [float(previous["eye_"+k]) for k in "xyz"])
            repeated = f["changed_pixels"] == "0"
            advance = float(f["pose"]) - float(previous["pose"])
            if tick == cut:
                if hz != 120 or step or advance or not repeated:
                    raise ValueError(f"Unstable first frame after a cut at {tick}.")
            elif repeated or advance != delta or step > .32*delta:
                raise ValueError(f"Crypt hitch at {tick} phase {f['phase']}, "
                                 f"{step:.4f} m, {advance} pose ticks, repeat={repeated}.")
            else:
                moving += 1
                peak = max(peak, step)
        previous = f
    pages = {r["page"] for r in frames if r["area"] == "35"}
    if cuts < 11 or not {"0","3","8"} <= pages or moving < hz*55:
        raise ValueError("Incomplete Low Crypt passage, include the return and reload.")
    print(f"Low Crypt at {hz} Hz, {cuts} arrivals, {moving} continuous intervals, "
          f"maximum camera step {peak:.4f} m")


def read(path, samples, continuous, combat=None, flight=False, door=False, activity=False,
         lit_room=None, hair=False, keeper=False, stride=1, crypt=None, passage=False, weapons=None):
    hz=60*samples//stride
    with (path/"frames.csv").open() as fp:
        frames = list(csv.DictReader(fp))
    records = (path/"raw.txt").read_text().splitlines()
    size = next(line for line in records if line.startswith("#dimensions"))
    hashes = [line.rsplit(",",1)[-1].strip() for line in records if line and line[0]!="#"]
    if not frames or len(frames)%samples or len(hashes)!=len(frames):
        raise ValueError(f"Missing frames in {path}.")
    start = int(frames[0]["tick"])
    duplicates = 0
    furthest = 0
    for i,(frame,digest) in enumerate(zip(frames,hashes)):
        if (int(frame["frame"])!=i or int(frame["tick"])!=start+stride*(i//samples) or
                float(frame["phase"])!=(1+i%samples)/samples):
            raise ValueError(f"Unexpected sample {i} in {path}.")
        if activity and (frame["page"]!=frames[0]["page"] or frame["area"]!=frames[0]["area"] or
                         float(frame["pose"])!=float(frames[0]["pose"])+i/samples):
            raise ValueError(f"Activity cut or skipped pose at {frame['tick']} in {path}.")
        if lit_room is not None and (int(frame["area"])!=lit_room or not int(frame["shadow_triangles"])):
            raise ValueError(f"Missing shadow geometry in room {lit_room} at {frame['tick']}.")
        frame["raw"] = digest
        if i%samples==samples-1:
            frame["uploads"] = sum(int(f["cell_loads"]) for f in frames[i-samples+1:i+1])
            if frame["uploads"]>1:
                raise ValueError(f"Multiple terrain uploads on tick {frame['tick']} in {path}.")
        if i:
            if frame["changed_pixels"]=="0":
                duplicates += 1
            step = math.sqrt(sum((float(frame[k])-float(frames[i-1][k]))**2
                                 for k in ("eye_x","eye_y","eye_z")))
            if not math.isfinite(step):
                raise ValueError(f"Invalid camera coordinates at frame {i}.")
            furthest = max(furthest,step)
    print(f"{len(frames)} frames, {duplicates} adjacent RGB repeats at {hz} Hz, "
          f"maximum camera step {furthest:.4f} m")
    if door:
        door_crossing(frames,samples)
    if flight:
        flight_performance(frames,samples)
    limit = .64 if flight else .32
    if activity in ("keepsake","engraving"):
        # turnBand releases the control at the engraving marker. Verify its
        # first resting tick as well as every display sample under input.
        item=int(frames[0]["keepsake"])
        if item<0 or any(int(f["keepsake"])!=item or not int(f["shadow_triangles"]) for f in frames):
            raise ValueError("Missing keepsake or shadow casters in the rotating display.")
        for a,b in zip(frames,frames[1:]):
            step=math.remainder(float(b["spin"])-float(a["spin"]),math.tau)
            released=activity=="engraving" and b["tick"]==frames[-1]["tick"]
            expected=0. if released else .037
            if abs(step*samples-expected)>.00001:
                raise ValueError(f"Unexpected rotation at tick {b['tick']} and phase {b['phase']}.")
        fixed=frames[samples-1::samples]
        if activity=="engraving":
            if int(fixed[0]["reveal"]) or not int(fixed[-1]["reveal"]):
                raise ValueError("The engraving must be revealed during this turn.")
            for frame in fixed:
                if int(frame["reveal"])!=(abs(float(frame["spin"]))>math.pi-.36):
                    raise ValueError("Engraving moved away from its original trigger angle.")
    if activity=="city":
        limit=city_orbit(frames,samples)
    if (continuous or flight) and (duplicates or furthest*samples>limit*stride):
        raise ValueError(f"Repeated frame or camera jump at {hz} Hz.")
    if combat and samples==2:
        combat_performance(frames,combat)
    if keeper:
        keeper_motion(frames,samples)
    if hair:
        hair_motion(frames,samples,hair)
    if crypt:
        crypt_motion(path,frames,hz,crypt)
    if passage:
        crypt_passage(frames,hz)
        march_motion(path,frames,hz)
        # An open conversation once dropped a distant sentinel's pose.
        # Keep joint coverage across that precise cut even if culling changes.
        if not any(a["page"] == "2" and b["page"] == "3" and
                   22 in a["march"] and 22 in b["march"] and int(b["tick"]) == 58786
                   for a,b in zip(frames,frames[1:])):
            raise ValueError("Missing the sentinel's step into dialogue at 58786.")
    if weapons:
        weapon_motion(path, frames, hz, weapons)
    return size,frames[samples-1::samples]


def compare(slow,fast,continuous=False,footsteps=False,crossing=False,combat=None,flight=False,door=False,activity=False,lit_room=None,hair=False,keeper=False,hz30=None,crypt=None,passage=False,weapons=None):
    size,a = read(slow,1,continuous,flight=flight,door=door,activity=activity,lit_room=lit_room,hair=hair,keeper=keeper,crypt=crypt,passage=passage,weapons=weapons)
    other,b = read(fast,2,continuous,combat,flight,door,activity,lit_room,hair,keeper,crypt=crypt,passage=passage,weapons=weapons)
    if size!=other or len(a)!=len(b) or a[0]["tick"]!=b[0]["tick"]:
        raise ValueError("Different dimensions or simulation ticks.")
    checks = ("page","area","pose","x","z","eye_x","eye_y","eye_z","yaw","pitch",
              "triangles","plants","shadow_triangles","uploads","raw")
    sight = ("focus","eligible","sight","sight_x","sight_y","sight_z",
             "tree_calls","tree_faces","tree_overflow","boughs")
    if "sight" in a[0] or "sight" in b[0]:
        if any(k not in a[0] or k not in b[0] for k in sight):
            raise ValueError("Incomplete canopy trace. Regenerate both recordings.")
        checks += sight
    if "arm" in a[0] and "arm" in b[0]:
        checks += ("arm","aside","lens_x","lens_y","lens_z","lens_pitch")
    if crypt:
        checks += ("enemy",)
    if passage:
        checks += ("march",)
    if weapons:
        checks += ("weapons",)
    if keeper:
        checks += CLOCKWORK
    if "hair_peak" in a[0] or "hair_peak" in b[0]:
        keys = ("hair_style","hair_corners","hair_fixed","hair_tips","hair_x","hair_y","hair_z","hair_peak")
        if any(k not in a[0] or k not in b[0] for k in keys):
            raise ValueError("Incomplete hair trace. Regenerate both recordings.")
        checks += keys
    if activity in ("keepsake","engraving"):
        checks += ("spin","keepsake","reveal")
    if flight:
        checks += FLIGHT
    if combat or "character" in a[0] or "character" in b[0]:
        if any(key not in a[0] or key not in b[0] for key in PERFORMANCE):
            raise ValueError("Incomplete joint trace. Regenerate both recordings.")
        checks += PERFORMANCE
    for key in ("impressions","scuffs"):
        if key in a[0] or key in b[0] or footsteps:
            if key not in a[0] or key not in b[0]:
                raise ValueError(f"No {key} counts. Regenerate both recordings.")
            checks += (key,)
        if footsteps and sum(int(row[key])>0 for row in a)<10:
            raise ValueError(f"Too few frames with {key} to check walking effects.")
    for key in ("crossing_triangles","crossing_faces"):
        if key in a[0] or key in b[0] or crossing:
            if key not in a[0] or key not in b[0]:
                raise ValueError(f"No {key} counts. Regenerate both recordings.")
            checks += (key,)
        if crossing and sum(int(row[key])>0 for row in a)<10:
            raise ValueError(f"Too few frames with {key} to check the foreground mask.")
    if "crossing_faces" in checks and any(
            int(row["crossing_faces"]) and not int(row["crossing_triangles"]) for row in a+b):
        raise ValueError("A face uses an ordered mask without a matching body.")
    aligned = matching_ticks(a,b,checks)
    if hz30:
        size30,c=read(hz30,1,continuous,lit_room=lit_room,stride=2,crypt=crypt,passage=passage,weapons=weapons)
        if size!=size30 or len(c)!=len(a[::2]) or c[0]["tick"]!=a[0]["tick"]:
            raise ValueError("Different dimensions or simulation ticks at 30 Hz.")
        if any(k not in c[0] for k in checks) or ("sight" in c[0]) != ("sight" in checks):
            raise ValueError("Mismatched 30 Hz trace. Regenerate all three recordings.")
        # As at 120 Hz, count all uploads since the last shared
        # endpoint. Reading only even ticks silently discards terrain
        # work on the odd ones. The first sample has no prior interval.
        paired = [dict(row, uploads=row["uploads"] + (a[i-1]["uploads"] if i else 0))
                  for i, row in enumerate(a) if not i % 2]
        aligned=matching_ticks(c,paired,checks) and aligned
    return aligned


def matching_ticks(a,b,checks):
    differences = 0
    for left,right in zip(a,b):
        fields = [f for f in checks if left[f]!=right[f]]
        if fields:
            differences += 1
            if differences<=5:
                print(f"Tick {left['tick']} differs in {', '.join(fields)}")
    print(f"{len(a)-differences} of {len(a)} common ticks match in state, camera and raw BGRA")
    return not differences


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("hz60",type=Path)
    parser.add_argument("hz120",type=Path)
    parser.add_argument("--hz30",type=Path,
                        help="Also verify a display draw on alternate simulation ticks.")
    parser.add_argument("--passage",action="store_true",
                        help="Check the Low Crypt walk including room changes and save reload.")
    parser.add_argument("--crypt",choices=("undertow","sentinel","wisp"),
                        help="Require a live attack, continuous joints and extinguished armor or cage.")
    parser.add_argument("--keeper",action="store_true",
                        help="Require the keeper's visible gears and both kinds of contact.")
    parser.add_argument("--footsteps",action="store_true",
                        help="Require active foot particles and projected ground marks at both rates.")
    parser.add_argument("--crossing",action="store_true",
                        help="Require both faces and geometry to cross the camera sightline.")
    parser.add_argument("--weapons",choices=MOVES,help="Check projected weapon contact and flight by slot.")
    parser.add_argument("--combat",choices=("parry","lunge","arrow","eaststring"),
                        help="Check joint motion and contact against the replayed combat move.")
    parser.add_argument("--flight",action="store_true",
                        help="Check flight joints, midpoints, repeats and 0.64 m/tick camera limit.")
    parser.add_argument("--door",action="store_true",
                        help="Check the room cut, first eye, shadows and motion on both sides of a door.")
    parser.add_argument("--activity",choices=("ride","city","keepsake","engraving"),
                        help="Require continuous movement within one activity at every display sample.")
    parser.add_argument("--hair",choices=("loose","hood"),help="Check the traveler’s motion within the head rig.")
    parser.add_argument("--lit-room",type=int,
                        help="Require the expected room and active casters on every display sample.")
    parser.add_argument("--continuous",action="store_true",
                        help="Reject repeats or camera steps above 0.32 metres per tick on continuous moves.")
    args = parser.parse_args()
    try:
        raise SystemExit(0 if compare(args.hz60,args.hz120,args.continuous,args.footsteps,args.crossing,args.combat,args.flight,args.door,args.activity,args.lit_room,args.hair,args.keeper,args.hz30,args.crypt,args.passage,args.weapons) else 1)
    except (ValueError, OSError, StopIteration) as error:
        parser.error(str(error) or "Missing dimensions in raw.txt.")
