"""Verify the real scripted route using named moments across timing changes."""
import csv
from itertools import chain, groupby, islice
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from tour import capture, markers

# The Tekko composites a 640 by 480 picture. Use its normal 480-wide
# world pass throughout the release. Retain the original low and high
# settings as an explicit, separate preset sweep.
tekko = sys.argv[1:] == ["--tekko"]
if tekko or sys.argv[1:] == ["--presentation"]:
    from presentation import Presentation
    presentation = Presentation(joints=tekko)
    if tekko and os.environ.get("CROWN_KEEP_SHOTS"):
        folder = Path(tempfile.mkdtemp(prefix="stills.", dir="build"))
        print("Keeping review pictures in", folder, flush=True)
        presentation.keep_shots(os.environ["CROWN_KEEP_SHOTS"], folder)
    capture = presentation.capture
elif sys.argv[1:] and sys.argv[1:] != ["--presets"]:
    raise SystemExit("Usage: graphics.py [--tekko|--presentation|--presets]")
else:
    presentation = None

low_width, high_width = (320, 640) if "--presets" in sys.argv else (480, 480)

views=capture(("bridge","tower","guardian","nest","home","brassHit","downTheHill","indoorsAgain",
               "hound","windup","equipment"),
              verify=True)
for name, im in views.items():
    assert im.size==(640,480)
    if name in ("bridge","tower","guardian"):
        # Teal cloak should remain visible below the center of the viewport.
        x, y = (191,308) if name=="guardian" else (240,245)
        torso=iter(im.crop((x,y,x+50,y+78)).tobytes())
        assert sum(g>75 and g>r*1.6 and b>r*1.6 for r,g,b in zip(torso,torso,torso))>900, name+' traveler occluded'
    if name=="guardian":
        # The warning bar used to cover the brass head in close combat.
        cap=iter(im.crop((258,80,326,146)).tobytes())
        assert sum(r>190 and r>1.4*g and g>1.5*b for r,g,b in zip(cap,cap,cap))>530, 'hidden helm'
    if name=="bridge":
        left=iter(im.crop((315,300,347,369)).tobytes())
        assert sum(r>110 and r>g*1.32 and b<g for r,g,b in zip(left,left,left))>1050, 'bridge missing'
print('PASS rendered bell investigation, bridge, guardian, choice and homecoming')
# The Keeper takes 21 health. A protected traveler at 79 used to see
# the same red border on the path outside and in the cottage.
def wound_picture(image, wounded):
    def count(box, color):
        rgb = iter(image.crop(box).tobytes())
        return sum(color(r, g, b) for r, g, b in zip(rgb, rgb, rgb))

    for y in (0, 474):
        red = count((0, y, 640, y + 6),
                    lambda r, g, b: r >= 173 and 45 <= g < 132 and 35 <= b < 107 and r > 1.5 * g)
        assert red >= 3600 if wounded else red < 600, ("damage border", y, red, wounded)
    bar = count((43, 20, 172, 30), lambda r, g, b: r > 236 and g < 130 and b < 105)
    assert 990 <= bar <= 1050, ("health after blow", bar)
    tail = count((146, 22, 172, 28), lambda r, g, b: r > 220 and g > 218 and b > 185)
    assert tail >= 145 if wounded else tail == 0, ("trail of lost health", tail)

wound_picture(views["brassHit"], True)
for place in ("downTheHill", "indoorsAgain"):
    wound_picture(views[place], False)
print("PASS the Keeper hits once, no damage flash on the road or indoors")

# The hound appears before the player has to take a hit. Each button group
# has its own space. The wave names Y and Starweave names the staff.
def lit_letters(name, box):
    rgb = iter(views[name].crop(box).tobytes())
    return sum(g > 172 and (r > 202 or b > 155) for r, g, b in zip(rgb, rgb, rgb))

for left, right in ((146, 236), (263, 367), (399, 495)):
    assert lit_letters("hound", (left, 433, right, 455)) > 300, "first defense"
assert lit_letters("windup", (234, 14, 250, 34)) > 30, "wave button"
assert lit_letters("windup", (570, 349, 607, 370)) > 60, "staff controls"
assert lit_letters("equipment", (285, 398, 375, 417)) == 0, "counter clipped by trim"
print("PASS first defense, wave, staff controls and two-line sword advice")

views=capture(("oneRecord","otherRecord","listen","echoes","evening","morning"),
              route="build/score.txt", index="build/score-points.txt", verify=True)
# The translucent paper shows the stream underneath. Compare foreground
# strokes while the record list changes to directions for the other wing.
def distinct_views(images, minimum):
    """Keep every older sample and check new views without a second exact count."""
    assert len(images) >= minimum, (minimum, list(images))
    seen = {}
    for name, im in images.items():
        pixels = im.tobytes()
        assert pixels not in seen, (name, seen.get(pixels))
        seen[pixels] = name


def changed_ink(rect):
    a,b = (views[name].crop(rect).convert("L").tobytes() for name in ("oneRecord","otherRecord"))
    assert sum(v > 150 for v in a) > 750 and sum(v > 150 for v in b) > 750
    return sum(abs(i-j) > 48 for i,j in zip(a,b))

assert changed_ink((50,186,580,303)) == 0
assert changed_ink((50,318,580,395)) > 1800
assert views["listen"].tobytes() != views["echoes"].tobytes()
for name, sounding in (("listen", 1), ("echoes", 0)):
    for index,x in enumerate((177,251,325,396)):
        p=iter(views[name].crop((x,136,x+56,222)).tobytes())
        bright=sum(1 for r,g,b in zip(p,p,p) if g>188 and r>181 and b>173)
        assert (bright>1000)==(index==sounding), (name,index,bright)
print('PASS visible note matches each sampled pipe strike')

views=capture(("hidden", "awake", "skyboat", "frombelow"), route="build/river.txt",
              index="build/river-points.txt", verify=True)
# Check for broad fields of cloak colour at the dock, on the moving ferry
# and at the exit. A foreground dial or a spray burst can obscure them.
for name, box in (("skyboat", (235,188,322,304)), ("awake", (130,209,350,378)),
                  ("frombelow", (213,250,315,350))):
    p=iter(views[name].crop(box).tobytes())
    assert sum(r>87 and r>g*1.7 and b>g for r,g,b in zip(p,p,p))>2000, name
p=iter(views["hidden"].crop((296,211,345,270)).tobytes())
assert sum(r>225 and g>151 and b<131 for r,g,b in zip(p,p,p))>800
print("PASS waterfall star, visible rider, landing and crown on reload")

snow=capture(("line","skating","sleeper","rime"),route="build/snow.txt",
             index="build/snow-points.txt",verify=True)
for name,box in (("line",(307,365,334,391)),("skating",(303,247,340,287))):
    p=iter(snow[name].crop(box).tobytes())
    assert sum(r>68 and r>1.55*g and r>b*1.06 for r,g,b in zip(p,p,p))>92,name+' skater invisible'
for name,awake in (("sleeper",False),("rime",True)):
    p=iter(snow[name].crop((273,159,331,213)).tobytes())
    assert (sum(r>192 and g>121 and b<132 for r,g,b in zip(p,p,p))>296)==awake,name
print("PASS overhead skater at the pier and in flight, sleeping and open eyes")

from looks import looks
portraits=looks(close=True)
assert len(portraits)==7
for name,im in portraits.items():
    # Both eyes pick up window light. A missing face panel shows the backdrop
    # through the temples, including on the lowest-light complexion.
    for left in (74,134):
        box=im.crop((left,135,left+48,202))
        data=iter(box.tobytes())
        dark=sum(r<87 and g<63 and b<83 for r,g,b in zip(data,data,data))
        data=iter(box.tobytes())
        glint=sum(r>194 and g>181 and b>143 for r,g,b in zip(data,data,data))
        assert dark>55 and glint>4,(name,left,dark,glint)
print("PASS seven traveler portraits, both painted eyes visible")

from moves import moves
from PIL import Image, ImageChops, ImageStat
poses=moves(("pack","sun","draw","cast","slip","mend","weave"))
# Each view must present a visibly different loadout on the traveler's half.
def difference(a,b,crop):
    view=ImageChops.difference(poses[a],poses[b]).crop(crop)
    return sum(max(px)>50 for px in zip(*[iter(view.tobytes())]*3))
for a,b in (("steel","ash"),("ash","glass"),("steel","glass")):
    assert difference(a,b,(22,92,248,383))>2000,(a,b)
for a,b in (("sun10","sun14"),("draw7","draw17"),("cast9","cast16"),("slip6","slip13"),("mend12","mend24"),("weave10","weave25")):
    assert difference(a,b,(227,128,438,363))>3000,(a,b)
print("PASS distinct gear, sword swing, bow draw, Slipcut and three staff moves")
marks=capture(("amber","ward","stove","rising","leap","restored"),width=low_width,
              route="build/inscribe.txt",index="build/inscribe-points.txt",verify=True)
for i,name in enumerate(("amber","ward","stove")):
    x=193+i*170
    # Each pair of marks lights a different location, and both slots show an icon.
    halo=iter(marks[name].crop((x-34,76,x+34,143)).tobytes())
    assert sum(r>175 and g>130 and b<137 for r,g,b in zip(halo,halo,halo))>145,(name,x)
    for y in (282,323):
        ink=iter(marks[name].crop((199,y,232,y+30)).tobytes())
        assert sum(g>159 and b>149 and r<151 for r,g,b in zip(ink,ink,ink))>36,(name,y)
print(f"PASS three different Sunmark pairs at {low_width} wide and verified field replay")

spar=capture(("high","stretch","timer","record","wheel","turntable"),route="build/spar.txt",
             index="build/spar-points.txt",verify=True)
for name,crop in (("high",(319,185,369,229)), ("stretch",(285,182,330,229))):
    data=iter(spar[name].crop(crop).tobytes())
    assert sum(r>162 and r>1.85*g and b<85 for r,g,b in zip(data,data,data))>125,name+" missing target"
# Count red glove pixels above the target and the gold clock numerals.
data=iter(spar["stretch"].crop((339,134,383,178)).tobytes())
assert sum(r>127 and r>1.9*g and b<96 for r,g,b in zip(data,data,data))>150
data=iter(spar["timer"].crop((449,309,619,344)).tobytes())
assert sum(r>188 and g>126 and b<147 for r,g,b in zip(data,data,data))>185
for name,frame in (("wheel", (65,172,218,246)), ("turntable", (225,123,455,213))):
    data=iter(spar[name].crop(frame).tobytes())
    assert sum(r>230 and g>168 and b<133 for r,g,b in zip(data,data,data))>870,name+' hidden sweep'
print("PASS Captain Clack, visible wind-up, rematch clock and both Sunwheel arcs")

from outfits import outfits,DESIGNS
fits=outfits(style=3,coat=1,width=low_width,turn=5)
for i,name in enumerate(DESIGNS):
    for other in DESIGNS[:i]:
        for view in ("","_back"):
            cropped=ImageChops.difference(fits[name+view],fits[other+view]).crop((46,194,228,380))
            changed=sum(max(px)>45 for px in zip(*[iter(cropped.tobytes())]*3))
            assert changed>3400,(name,other,view,changed)
print(f"PASS six different front and back outfit silhouettes at {low_width}x{low_width * 3 // 4}")

from visor import visor
hands=visor(("arrow","stretch","swing","resound","restored"),width=low_width)
# The arrow hand and pale string must remain visible on the archer's right.
line=iter(hands["arrow"].crop((330,174,397,321)).tobytes())
assert sum(r>206 and g>201 and b>164 for r,g,b in zip(line,line,line))>225
# Distinguish the cut from the raised shield in the lower left corner.
left=ImageChops.difference(hands["swing"], hands["resound"]).crop((23,244,237,390))
assert sum(max(px)>45 for px in zip(*[iter(left.tobytes())]*3))>11000
# Retain both eyes of the stone hound on the rising path. A view pitched
# too far toward the ground shows only the forelegs when the cast ends.
for x in (252,333):
    glint=iter(hands["restored"].crop((x,128,x+62,232)).tobytes())
    assert sum(g>112 and b>118 and r<.76*g for r,g,b in zip(glint,glint,glint))>12,x
print(f"PASS first-person draw, cut, guard, uphill framing and skill replay at {low_width}")

stage=capture(("rook","rush","ring","mirror","rewardShield"), width=low_width,route="build/parade.txt",
              index="build/parade-points.txt",verify=True)
for moment in ("rush","ring"):
    # Teal feathers and red clock have to survive below the status bars.
    region=stage[moment].crop((273,72,511,232))
    pixels=list(zip(*[iter(region.tobytes())]*3))
    assert sum(r>195 and g<120 and b<105 for r,g,b in pixels)>130,moment
    assert sum(b>120 and b>r*1.6 and g>98 for r,g,b in pixels)>175,moment
reward=ImageChops.difference(stage["rook"],stage["rewardShield"]).crop((270,130,600,381))
assert sum(max(px)>65 for px in zip(*[iter(reward.tobytes())]*3))>5100
print(f"PASS parade at {low_width}, clock and tail above the traveler, prize and reload")

# The two-handed blow has to read on the low setting. Follow its colour
# into the release cue, then check the animal stays clear of the traveler's
# head as the wave reaches it. The same bottom row should hold the reward.
forge=capture(("near","nearLift","hunt","bowed","stilled","fireflies","theMaulNow",
               "takeTheWeight","myTurn","replySpent","guardRemembered","beforeCasting"),
              width=low_width,route="build/foundry.txt",index="build/foundry-points.txt",verify=True)
def samples(frame, box, accept):
    rgb=iter(forge[frame].crop(box).tobytes())
    return sum(accept(r,g,b) for r,g,b in zip(rgb,rgb,rgb))
def lift_blue(frame):
    return samples(frame,(408,100,621,241),lambda r,g,b: g>153 and b>r*1.47 and b>192)
assert lift_blue("nearLift") > lift_blue("near")+1400, "missing blue release cue"
for frame in ("hunt","bowed"):
    assert samples(frame,(221,115,305,220),lambda r,g,b: b>r*1.18 and b>g*1.12 and b>42)>2300,frame
assert samples("bowed",(66,241,420,368),lambda r,g,b: g>202 and b>203 and r<151)>1210
assert samples("stilled",(222,122,322,225),lambda r,g,b: r>234 and g>172)>1710
for frame in ("bowed","stilled","fireflies"):
    assert samples(frame,(68,428,572,460),lambda r,g,b: r>230 and g>172 and b<177)>811,frame
print(f"PASS maul blue release, hound visibility, wave, embers and steady reward at {low_width}")

# The centered chase camera used to hide the entire landing site under
# a wing. The rider must move left, leaving room for the three post bells.
sea=capture(("wings","eggs","pears","sails","hearth","fire","swift"),
            width=low_width,route="build/kite.txt",index="build/kite-points.txt",verify=True)
def pixels_in(frame,bounds,fn):
    p=iter(frame.crop(bounds).tobytes())
    return sum(fn(r,g,b) for r,g,b in zip(p,p,p))

def sky_pixels(frame,bounds,fn):
    return pixels_in(sea[frame],bounds,fn)
for frame in ("eggs","pears","sails","hearth","fire"):
    assert sky_pixels(frame,(90,72,302,256),lambda r,g,b:r>101 and r>1.5*g and r>1.37*b)>800, frame
site=(325,105,558,326)
for frame in ("eggs","sails"):
    assert sky_pixels(frame,site,lambda r,g,b:r>101 and r>1.5*g and r>1.37*b)>8800, frame
assert sky_pixels("pears",site,lambda r,g,b: g>96 and b>114 and r*1.5<g and b<g*1.8)>12700
def sparks(frame):
    return sky_pixels(frame,(372,151,438,256),lambda r,g,b:r>200 and r>g*1.13 and b<110)
assert sparks("fire")>sparks("hearth")+970, "hearth fire hidden"
def plumage(frame):
    return sky_pixels(frame,(75,182,559,334),lambda r,g,b:b>116 and b>1.6*r and r>1.08*g)
assert plumage("swift")>plumage("wings")+610, "reward colours absent"
print(f"PASS island approaches, rider, fire and flight colours at {low_width}")

# A rushed change to the close bow can put a hand or the string over the
# plate. Check both views and the persistent feather finish after reload.
vanes=capture(("windstring","eaststring","bluebow"),width=low_width,route="build/trail.txt",
              index="build/trail-points.txt",verify=True)
def signal_colors(name,box):
    line=iter(vanes[name].crop(box).tobytes())
    red=blue=0
    for r,g,b in zip(line,line,line):
        red += r>175 and g<101 and b<99
        blue += b>139 and g>143 and r<105
    return red,blue

assert signal_colors("windstring",(302,226,326,255))[0]>88, "first person vane hidden"
assert signal_colors("eaststring",(438,240,467,272))[0]>75, "third person vane hidden"
assert signal_colors("bluebow",(430,229,464,274))[1]>170, "relit vane missing"
assert signal_colors("bluebow",(4,248,58,290))[1]>125, "kingfisher feathers missing"
print(f"PASS {low_width}-wide aim, field signals and Kingfisher after reload")

from lines import lines
talk = lines(("pip","una","fen"),(1,38,103),width=low_width)
for speaker in ("pip","una","fen"):
    moving=talk[speaker+"38"]
    quiet=talk[speaker+"103"]
    for bounds,minimum in (((183,118,402,288),920),((264,95,370,189),127)):
        pixels=ImageChops.difference(moving,quiet).crop(bounds)
        changed=sum(max(px)>37 for px in zip(*[iter(pixels.tobytes())]*3))
        assert changed>minimum,(speaker,bounds,changed)
    assert moving.crop((35,342,599,435)).tobytes()==quiet.crop((35,342,599,435)).tobytes()
print(f"PASS talking faces, hands and stable subtitles at {low_width}x{low_width * 3 // 4}")

book=capture(("review","thread","diamonds","passOrrin","tea"), width=low_width,verify=True,
             route="build/quilt.txt",index="build/quilt-points.txt")
for name,fn in (("review",lambda r,g,b:b>2*r and b>92),("thread",lambda r,g,b:r>2*b and r>115)):
    n=pixels_in(book[name],(40,167,97,213),fn)
    assert n>720,(name,n)
for name,box in (("diamonds",(74,204,194,296)),("passOrrin",(215,243,323,337))):
    n=pixels_in(book[name],box,lambda r,g,b:g>88 and g>r*1.6 and b>r*1.5)
    assert n>560,(name,n)
print("PASS re-stitching, field coat visible past bellkeeper and continued quilt")

threaded = capture(("waitForIt","link","visorCharge","visorLink","visorReturn"),width=low_width,
                   route="build/weave.txt",index="build/weave-points.txt",verify=True)
def ribbon(name):
    return pixels_in(threaded[name],(157,148,477,285),
                     lambda r,g,b: b>214 and 125<=r<190 and abs(g-r)<12)
assert ribbon("link")>95 and ribbon("visorLink")>500
assert ribbon("visorLink")>ribbon("visorReturn")+340
assert pixels_in(threaded["visorCharge"],(137,246,297,374),
                 lambda r,g,b: 101<r<180 and r>g*1.7 and g>b)>1460
assert pixels_in(threaded["visorCharge"],(407,50,620,237),
                 lambda r,g,b: b>130 and r>1.3*g and g<118)>1110
assert pixels_in(threaded["waitForIt"],(322,408,502,450),
                 lambda r,g,b: r>200 and g>147 and b<145)>212
print(f"PASS Starweave guard hint, open hand, crystal, braid and fade at {low_width}x{low_width * 3 // 4}")

forest=capture(("wick","branch","spring","dark","crumb","tide"),width=low_width,
               route="build/forest.txt", index="build/forest-points.txt", verify=True)
for name,bounds,fn,minimum in (
        ("wick",(240,201,365,286),lambda r,g,b:g>148 and g-r>90 and b>151,708),
        ("wick",(388,12,465,98),lambda r,g,b:r>220 and g>115,1140),
        ("branch",(296,183,367,245),lambda r,g,b:g>169 and b>184 and b-r>75,146),
        ("spring",(164,202,456,378),lambda r,g,b:r>193 and g>128 and b<118,725),
        ("tide",(280,116,359,189),lambda r,g,b:r>151 and r>b*1.42 and g>98,739)):
    n=pixels_in(forest[name],bounds,fn)
    assert n>minimum,(name,n,minimum)
def wick_amber(name):
    return pixels_in(forest[name],(458,105,600,251),lambda r,g,b:r>226 and g>198 and b<195)
assert wick_amber("crumb")>wick_amber("dark")+1100
print(f"PASS Wick's scarf and flame, high spark, leaf, lit house and miniature bell at {low_width}")

glide=capture(("bank","free","nearFree","treeLily","rose","green","reply","postcard","foxStitch","foxComplete","nextJourney",
               "roseLetter","roseThread"),
              width=low_width, route="build/glide.txt",index="build/glide-points.txt",verify=True)
sunlit=lambda r,g,b:r>205 and g>168 and b<148
for name,bounds,fn,minimum in (
        ("bank",(304,138,358,214),sunlit,395),
        ("free",(148,154,290,252),sunlit,316),
        ("free",(335,194,461,267),sunlit,276),
        ("nearFree",(20,248,161,401),sunlit,460),
        ("nearFree",(492,281,621,426),sunlit,640),
        ("treeLily",(236,275,377,382),lambda r,g,b:r>195 and r>g*1.37 and b>126,520),
        ("rose",(142,166,471,267),lambda r,g,b:r>105 and b>1.6*g and r>1.6*g,1410),
        ("green",(142,166,471,267),lambda r,g,b:g>95 and g>1.5*r and g>b,1760),
        ("reply",(177,99,379,239),lambda r,g,b:r>180 and r>1.6*g and g>b,4863),
        ("postcard",(47,128,303,312),lambda r,g,b:r>195 and b>127 and r>g,9476),
        ("postcard",(337,128,593,312),lambda r,g,b:g>108 and g>1.5*r,5300)):
    n=pixels_in(glide[name],bounds,fn)
    assert n>minimum,(name,n,minimum)
assert pixels_in(glide["foxComplete"],(52,184,249,218), lambda r,g,b:g>180 and b>138 and g>r*1.25) > 320
assert pixels_in(glide["foxStitch"],(18,319,212,349),lambda r,g,b:g>180 and b>138 and g>r*1.25)>185
assert glide["foxComplete"].tobytes() != glide["nextJourney"].tobytes()
assert glide["roseLetter"].crop((307,151,585,341)).tobytes()==glide["roseThread"].crop((307,151,585,341)).tobytes()
assert pixels_in(glide["roseLetter"],(301,355,493,381),lambda r,g,b:g>180 and r<145 and b>125)>400
assert pixels_in(glide["roseThread"],(301,355,493,381),lambda r,g,b:r>202 and g<190 and b>130)>400
print(f"PASS petal, mantle, lily, two postcards, same saved reply and different wing dyes at {low_width}")

def check_landscapes(frames, detour=False):
    rooms=returns=0
    evictions=cancelled=0
    loads=hits=pieces=0
    for row in frames:
        assert 1 <= int(row["map_slots"]) <= 3
        # One village mip chain at 1024, two full remote chains at 512.
        # The two remote geometry buffers remain paired with their paint.
        assert 0 < int(row["terrain_tex_kib"]) <= 4096
        assert 0 < int(row["geometry_kib"]) <= 15000
        assert not int(row["gate_fallback"])
        # Reed visits the Tooth Gap, then continues inside it. Room
        # geometry has its own budget. No landscape work may hide there.
        if detour and row["render_area"] == "157":
            assert not any(int(row[k]) for k in ("map_built", "map_hit", "map_evicted",
                                                 "gate_pieces", "gate_pending", "gate_cancel", "room_evicted"))
            if int(row["room_built"]):
                assert row["phase"] == "transition" and 0 < int(row["room_bytes"]) <= 544 * 1024
                rooms += 1
            else:
                assert not int(row["room_bytes"])
            assert int(row["upload_bytes"]) == int(row["room_bytes"])
            returns += int(row["room_hit"])
        else:
            assert 0 <= int(row["upload_bytes"]) <= 128 * 1024
        assert 0 <= int(row["gate_pieces"]) <= 6
        assert 0 <= int(row["gate_pending"]) <= 129
        evictions+=int(row['map_evicted'])
        cancelled+=int(row['gate_cancel'])
        pieces += int(row["gate_pieces"])
        loads += int(row["map_built"])
        hits += int(row["map_hit"])
        if int(row["map_hit"]):
            assert not int(row["map_built"]) and not int(row["map_evicted"]) and not int(row["upload_bytes"])
        if int(row["map_built"]):
            assert int(row["upload_bytes"]) > 0
    if detour:
        assert loads==4 and hits>=8 and evictions==2 and cancelled==2, (loads,hits,evictions,cancelled)
        assert rooms == returns == 1, (rooms, returns)
        assert not int(row["gate_pending"])
        assert 4*129<pieces<6*129
        print("PASS four roads out and back with two reversals, bounded scenery and no cold entry")
        return
    assert not (evictions or cancelled)
    assert loads == 2 and hits >= 6 and pieces==258, (loads,hits,pieces)
    print("PASS village and both remote landscapes retained across title and return")

cut=capture(("morning","noon","highWing","lowWing","firstBlade","firstWind",
             "firstCut","rise","talon","cleave","wake"),width=low_width,verify=True,
            route="build/kestrel.txt",index="build/kestrel-points.txt",metrics=check_landscapes)
def blueSteel(r,g,b):
    return g>128 and b>160 and b-r>89
def goldEdge(r,g,b):
    return r>179 and g>141 and b<109
for name,bounds,fn,minimum in (
        ("highWing",(166,101,324,231),goldEdge,285),
        ("lowWing",(301,274,610,376),blueSteel,641),
        ("firstBlade",(397,61,634,279),goldEdge,800),
        ("firstWind",(392,62,563,197),blueSteel,750),
        ("firstCut",(374,128,559,272),goldEdge,610),
        ("talon",(231,126,371,301),blueSteel,742),
        ("wake",(129,301,409,393),blueSteel,321)):
    n=pixels_in(cut[name],bounds,fn)
    assert n>minimum,(name,n)
blade=lambda k:pixels_in(cut[k],(38,119,113,263),blueSteel)
assert blade("noon")>blade("morning")+578
print(f"PASS Sunsteel inlays, Kestrel lesson, first-person wind-up, trail and plume at {low_width}")

# No whole-map work at an outdoor page edge. The starting band is always
# resident, even during a cold miss. Every traversal must exercise reuse.
def check_stream(frames, expected=11, changes=(), min_walls=6):
    # A single RGB565 slot, including all ten mips. Only a complete image
    # may enter service. The routes below travel the whole width of a band.
    size = sum(2 * (512 >> level)**2 for level in range(10))
    remaining = 0
    finished = []
    loads=drops=peak=visible=middle=indexed=hidden=ridges=surveys=0
    for row in frames:
        assert not int(row['map_built']) and not int(row['upload_bytes'])
        assert int(row['cell_built']) in (0,1)
        assert 0 <= int(row['cell_bytes']) <= 8000*48
        assert sum(int(row[k]) for k in ("near_tris","horizon_tris","static_tris","actor_tris"))==int(row["tris"])
        assert 0<=int(row['index_bytes'])<=(16*16+2*8*8)*112*6
        assert int(row['index_bytes'])%6==0
        mask=int(row['survey_mask'])
        assert 0<=mask<16 and bool(mask)==bool(int(row['index_bytes']))
        surveys|=mask
        middle=max(middle,int(row['middle_cells']))
        hidden=max(hidden,int(row['wall_cuts']))
        ridges=max(ridges,int(row['ridge_cuts']))
        indexed=max(indexed,int(row['index_bytes']))
        assert 0 <= int(row['cache_cells']) <= 36
        assert 0 <= int(row['cell_pending']) < 36
        assert int(row['hills_kib']) < 16384
        assert 0 < int(row['cache_rows']) <= 24
        sent = int(row['ink_bytes'])
        assert 0 <= sent <= 65536
        assert int(row['cell_built'])+int(row['row_built'])+bool(sent) <= 1
        sheet = int(row['ink_sheet'])
        assert sheet in (-1, 2, 3)
        if sent:
            remaining = (remaining or size) - sent
            assert remaining == int(row["ink_pending"]) and remaining >= 0
            if remaining:
                assert sheet == -1
            else:
                finished.append(sheet)
        elif remaining:
            assert sheet == -1
        elif sheet != -1:
            assert sheet == (finished[-1] if finished else 3)
        assert int(row['fields_tex_kib'])<=4140
        loads+=int(row['cell_built'])
        drops+=int(row['cell_evicted'])
        assert loads-drops==int(row['cache_cells'])
        peak=max(peak, int(row['near_cells']))
        visible=max(visible,int(row['far_cells']))
    assert tuple(finished) == changes and not remaining, (finished, remaining)
    assert surveys==expected,(surveys,expected)
    assert peak>=7 and visible>=25 and drops>=36
    assert middle>=6 and hidden>=min_walls and ridges>=6 and indexed>4000, (middle,hidden,ridges,indexed)
    print("PASS continuous route, one upload budget, bounded retention",loads,drops,peak,visible)

valley=capture(("skyline","oats","greywater","overlook","valley","homeward"),
               route="build/longroad.txt", index="build/longroad-points.txt",
               width=480, verify=True, metrics=check_stream)
assert pixels_in(valley["greywater"], (205,55,437,302),
                 lambda r,g,b:g>176 and b>182 and r<g*.77)>650
assert pixels_in(valley["oats"], (64,121,597,321),
                 lambda r,g,b:r>196 and g>131 and b<91)>1900
assert pixels_in(valley["valley"], (33,65,373,408),
                 lambda r,g,b:b>140 and g>99 and r<g*.69)>1300
print("PASS Greywater Veil, crops, regional chart and seven records")

flight=capture(("lookDown","overBridge","overRoofs","southRoad"),route="build/ridge.txt",
               index="build/ridge-points.txt",width=low_width,verify=True)
for frame in ("lookDown","overBridge","overRoofs"):
    for x in (100,352):
        n=pixels_in(flight[frame], (x,121,x+185,344),
                    lambda r,g,b: g>172 and r>157 and b<111)
        assert n>600,(frame,x,n)
    n=pixels_in(flight[frame], (228,24,403,100),lambda r,g,b: r>198 and g<108 and b<115)
    assert n<800,(frame,"spurious warning",n)
print(f"PASS high glide over Greywater and Brindlewick, no ground warnings at {low_width}")
rider=capture(("hartJump","arrowEast","readyToDrop","lowDive","backFromDive"),
              route="build/crossing.txt",index="build/crossing-points.txt",width=480,verify=True)
assert pixels_in(rider["lowDive"],(231,114,418,367),blueSteel)>120
assert rider["readyToDrop"].tobytes()!=rider["backFromDive"].tobytes()
print("PASS mounted crossing, shot, folded dive and safe reload")

day=capture(("float","bite","reel","supperWalk","nightStreet","tomorrow",
             "buyingOnions","morningForge","vicosRound","study"),
            route="build/livingday.txt",index="build/livingday-points.txt",verify=True)
# The spray and the copper float stay clear of the storm, the banner
# remains legible, and warm windows and faces stand out from a dark sky.
for name,box,predicate,minimum in (
        ("float",(302,209,336,241), lambda r,g,b:r>121 and r>g*1.6 and g>b, 95),
        ("bite",(185,370,472,397), lambda r,g,b:r>204 and g>160 and b<170, 290),
        ("reel",(248,373,467,398), lambda r,g,b:r>204 and g>160 and b<170, 660),
        ("supperWalk",(230,187,306,254), lambda r,g,b:r>179 and r>1.26*g and g>b, 820),
        ("nightStreet",(242,204,296,252), lambda r,g,b:r>84 and r>1.18*g and g>b, 420),
        ("nightStreet",(73,198,155,316), lambda r,g,b:r>220 and g>180 and b<190, 210),
        ("nightStreet",(183,61,490,133), lambda r,g,b:b<103 and b>r*1.4, 17100),
        ("tomorrow",(183,61,490,133), lambda r,g,b:b>130 and g>124, 3300)):
    count=pixels_in(day[name],box,predicate)
    assert count>minimum,(name,box,count)
print("PASS shower, float, bite, reel, sunset, lit traveler and windows, next morning")

recovery=capture(("needDawn","freeRest","rekindled","backAgain"),
                 route="build/secondchance.txt",index="build/secondchance-points.txt",verify=True)
teal=lambda r,g,b:g>175 and b>135 and g>r*1.27
assert pixels_in(recovery["freeRest"],(255,440,394,474),teal)>180
def banner(im):
    return pixels_in(im,(18,319,214,348),teal)
assert banner(recovery["rekindled"])>185 and banner(recovery["backAgain"])<120
print("PASS Marn offers dawn, lamp completion feedback and no repeated banner after continue")

case=capture(("sightSheaf","sightReed","sightWheel","wren","birdshop","towpathDone"),
             route="build/unmarked.txt",index="build/unmarked-points.txt",verify=True,width=480)
assert pixels_in(case["sightSheaf"],(283,178,365,297),lambda r,g,b:r>145 and r>1.56*g)>430
assert pixels_in(case["sightReed"],(241,204,412,282),lambda r,g,b:r>99 and r>1.17*g and r>1.05*b)>3800
assert pixels_in(case["sightWheel"],(369,174,427,314),lambda r,g,b:g>132 and b>151 and g>r*1.28)>1800
assert pixels_in(case["wren"],(405,179,604,386),lambda r,g,b:r>185 and r>1.11*g and r>1.6*b)>2500
assert pixels_in(case["towpathDone"],(49,180,272,225),teal)>320
print("PASS three real Toll House views, Tippet and the finished towpath")

mill=capture(("pumpHall","launchBoat","postSent","rainStair","worksDone","paperMap","firstWater"),width=low_width,
             route="build/mill.txt",index="build/mill-points.txt",verify=True)
# The paper skiff travels from the south-west dock to the north-east post.
paper=lambda r,g,b:r>225 and g>182 and b<220 and r>b*1.18
assert pixels_in(mill["launchBoat"],(50,369,146,412),paper)>536
assert pixels_in(mill["postSent"],(243,80,328,141),paper)>420
assert pixels_in(mill["rainStair"],(309,145,640,355),lambda r,g,b:g>138 and b>150 and r<114)>5000
school=capture(("purl","litPump","schoolDock","trout"),route="build/school.txt",
               index="build/school-points.txt",verify=True)
# The sky, collar and cream cheek pads must survive the close camera.
assert pixels_in(school["purl"],(204,100,405,236),lambda r,g,b:r>224 and g>213 and b>130)>2500
assert pixels_in(school["purl"],(231,208,381,283),lambda r,g,b:g>118 and b>100 and r<70)>570
assert pixels_in(school["trout"],(153,94,461,241),lambda r,g,b:r>171 and g>95 and b<104)>220
print("PASS helm, flowing intake, both endings, Purl and the school catch")

# Route dots skirting the right bank. The exploration reward stays clear
# when the shortcut and save notices appear at the same time.
assert pixels_in(mill["paperMap"], (257,169,272,309), paper)>225
assert pixels_in(mill["firstWater"],(18,341,303,377),paper)>520
postmark=capture(("holdY","letterDone","lastLetter","mailHome","deliveredBox","pinnedMap",
                  "postList","nearTasks","doneList"),width=480,route="build/postmark.txt",
                 index="build/postmark-points.txt",verify=True,metrics=check_landscapes)
assert pixels_in(postmark["holdY"],(521,12,551,46),teal)>95
assert pixels_in(postmark["letterDone"],(49,180,272,225),teal)>320
assert pixels_in(postmark["lastLetter"],(132,166,300,256),paper)>520
assert pixels_in(postmark["mailHome"],(392,294,595,330),teal)>680
assert pixels_in(postmark["deliveredBox"],(44,82,580,111),teal)>820
assert pixels_in(postmark["pinnedMap"],(382,96,604,177),paper)>310
assert pixels_in(postmark["postList"],(91,364,415,390),paper)>660
assert pixels_in(postmark["doneList"],(48,124,82,188),teal)>145
assert pixels_in(postmark["nearTasks"],(510,120,585,338),teal)>730
print("PASS guided Fox journey, reply, checks, chosen map pin, return and local quest list")
arches=capture(("orchardArch","summitArch","bellArch","fallsArch","wickArch","notLost",
                "readAboutReed","keepTheBell","bellOnTheWorld","backToReed",
                "aThreadOfWool","wayDownForReed","wayToTheArch","hereAtTheArch","aLittleCollar",
                "explorerPreview","findingThePass","helpingOnThePass",
                "aloneOnThePass","lightsOnThePass","downThePass","woolSouth",
                "bloomForReed","backToTheLantern",
                "byTheLantern","reedListens","longEars","onePaw","stillForLen",
                "buttonsOnFoot","recoverTrail","findAName","howYouGrow","underTheWick"),
               width=480,route="build/detour.txt",index="build/detour-points.txt",verify=True,
               metrics=lambda rows: check_landscapes(rows,True))
def check_detour_map(views):
    # Browsing the hare still points at Orrin. The wrong starbloom
    # marker is several streets farther south, and never belongs here.
    def pin(r, g, b):
        return r < 160 and g > 196 and b > 174

    here = views["keepTheBell"]
    assert pixels_in(here, (189, 278, 216, 313), pin) > 165
    assert pixels_in(here, (196, 323, 228, 356), pin) == 0
    titles = []
    for page in ("readAboutReed", "backToReed"):
        # Compare the title strokes without the moving landscape behind them.
        ink = iter(views[page].crop((51, 143, 387, 181)).tobytes())
        titles.append({i for i, (r, g, b) in enumerate(zip(ink, ink, ink))
                       if r > 205 and g > 162 and b < 136})
        assert pixels_in(views[page], (272, 91, 304, 132), pin) > 90
    assert len(titles[0]) > 1350 and len(titles[0] ^ titles[1]) < 20
    print("PASS read about Reed, visit both maps, keep Orrin and return to Reed")


def check_trip(views):
    def teal(r, g, b):
        return r < 159 and g > 189 and b > 169

    def gold(r, g, b):
        return r > 221 and g > 156 and b < 128

    def cream(r, g, b):
        return r > 216 and g > 212 and b > 183

    # The note, clue and step describe the same crossing. Compare strokes
    # on the solid panel, ignoring the world visible through the paper.
    body, stops = [], []
    for page in ("aThreadOfWool", "wayDownForReed", "wayToTheArch", "hereAtTheArch", "aLittleCollar"):
        view = views[page]
        assert pixels_in(view, (40, 104, 390, 132), teal) > 520, page
        assert pixels_in(view, (99, 355, 501, 398), teal) > 530, page
        stops.append(view.crop((100, 355, 501, 398)).tobytes())
        ink = iter(view.crop((36, 201, 602, 343)).tobytes())
        body.append({i for i, rgb in enumerate(zip(ink, ink, ink)) if cream(*rgb)})
    assert stops[0] == stops[1] == stops[2] == stops[3] != stops[4]
    assert min(map(len, body)) > 1100
    assert all(len(a ^ b) > 650 for a, b in zip(body, body[1:]))

    # A preview moves the cursor without moving the tick beside the
    # current choice. The turn, arch and flower use different cues.
    for name, cursor, current in (("explorerPreview", 1, 0), ("findingThePass", 3, 1),
                                  ("helpingOnThePass", 4, 3)):
        y, tick = 123 + 37 * cursor, 123 + 37 * current
        assert pixels_in(views[name], (56, y - 14, 85, y + 14), gold) > 30, name
        assert pixels_in(views[name], (470, tick - 14, 511, tick + 14), teal) > 36, name
        assert not pixels_in(views[name], (470, y - 14, 511, y + 14), teal)
    assert pixels_in(views["aloneOnThePass"], (199, 12, 627, 48), lambda r,g,b: b < 94) < 3200
    assert pixels_in(views["lightsOnThePass"], (550, 15, 618, 46), gold) > 160
    assert pixels_in(views["downThePass"], (519, 14, 550, 43), teal) > 95
    for name in ("woolSouth", "bloomForReed"):
        assert pixels_in(views[name], (526, 15, 618, 42), teal) > 230, name
        assert pixels_in(views[name], (136, 408, 504, 436), gold) > 420, name
    # The brass kingfisher once crossed the lens on the final approach.
    for name in ("bloomForReed", "backToTheLantern"):
        assert pixels_in(views[name], (45, 81, 597, 344),
                         lambda r,g,b: r > 192 and 89 < g < 153 and 21 < b < 73) < 5200, name
    # Reed stays in sight as he turns his ears to the flood lantern.
    fur = lambda r,g,b: r > 190 and g > 146 and b > 111
    before, facing = (pixels_in(views[name], (350,305,437,397), fur)
                      for name in ("byTheLantern","reedListens"))
    assert before > 820 and facing > before + 380, (before, facing)
    # The lantern gives both XP and coins. Each amount has its own space.
    assert pixels_in(views["underTheWick"], (427,19,508,54), cream) > 185
    assert pixels_in(views["underTheWick"], (511,19,618,54), cream) > 260
    # Every leaf has two separately readable columns and its own heading.
    titles = set()
    for name in ("buttonsOnFoot", "recoverTrail", "findAName", "howYouGrow"):
        page = views[name]
        assert pixels_in(page, (35, 98, 230, 400), teal) > 1100, name
        assert pixels_in(page, (245, 98, 594, 406), cream) > 3300, name
        assert pixels_in(page, (81, 19, 402, 77), gold) > 365, name
        titles.add(page.crop((81, 19, 402, 77)).tobytes())
    assert len(titles) == 4
    print("PASS returning notes, progressive clues, guidance, prompts and a clear view at Minnow Bend")


check_trip(arches)
check_detour_map(arches)
for name in ("orchardArch","summitArch","bellArch","fallsArch","wickArch"):
    assert pixels_in(arches[name],(265,51,488,237),lambda r,g,b:r>215 and 146<g and b<151)>150,name
print("PASS colored arch seals and the long way home to Reed")

sails=capture(("paperSun","paperMoth","paperSwan","classOfSeven"),width=low_width,
              route="build/homestead.txt", index="build/homestead-points.txt", verify=True)
# Look for each folded silhouette and the whole front edge above the controls.
assert pixels_in(sails["paperSun"],(249,100,391,237),lambda r,g,b:r>219 and g>76 and b<101)>2100
assert pixels_in(sails["paperMoth"],(175,101,465,250),lambda r,g,b:r>183 and b>90 and g<145)>1800
assert pixels_in(sails["paperSwan"],(175,95,454,251),lambda r,g,b:r>185 and b>123 and g>200)>1250
for shape in ("paperSun","paperMoth","paperSwan"):
    assert pixels_in(sails[shape],(208,247,421,308),lambda r,g,b:r>169 and g>96 and b<202)>2600
for i in range(7):
    x=62+86*i
    assert pixels_in(sails["classOfSeven"],(x-32,165,x+33,320),lambda r,g,b:r>185 and g>118 and b>92)>120
print(f"PASS all three paper folds at {low_width}, intact hulls and seven matching boats above the loom")

nature=capture(("barley","flint","locket","owlBook","paperOwl","window","watchman"),
               width=low_width,route="build/naturalist.txt",index="build/naturalist-points.txt",verify=True)
# A real sketch, a guide read outdoors, the shadow cutout and its smaller copy on the gable.
plum=lambda r,g,b:r<116 and b>48 and r>g*1.4
amber=lambda r,g,b:r>180 and g>118 and b<138
cream=lambda r,g,b:r>183 and b>143 and g>180
assert pixels_in(nature["barley"],(300,212,368,350),cream)>1200
assert pixels_in(nature["flint"],(242,140,411,370),plum)>810
assert pixels_in(nature["locket"],(245,155,388,325),lambda r,g,b:b>98 and b>g*1.39 and r>53)>4100
assert pixels_in(nature["owlBook"],(304,335,548,359),amber)>410
assert pixels_in(nature["paperOwl"],(64,156,182,312),plum)>7000
assert pixels_in(nature["window"],(310,120,364,174),plum)>320
assert pixels_in(nature["window"],(310,120,364,174),amber)>330
assert pixels_in(nature["watchman"],(282,442,450,468),teal)>290
print("PASS three hillside sketches, outdoor Y prompt, Tor's paper owl, lit window and Ivi's return")

def flower_metrics(stream):
    turns=0
    for row in stream:
        assert 0<=int(row['wing_framed'])<=int(row['insects'])<=42
        assert 0<=int(row['nectar_tris'])<=14*180
        if int(row["plate_bytes"]):
            turns+=1
    # Fan, darner, moth and the index. The note for an open page is free.
    assert 4<=turns<=10

insects=capture(("fanFlight","backward","lanterns","twoEyes","fourOars","rootWhisper","threeNotes"),
                width=480,route="build/nectar.txt",index="build/nectar-points.txt",
                verify=True,metrics=flower_metrics)
close_wings=(153,138,494,355)
assert pixels_in(insects["fanFlight"], close_wings,lambda r,g,b:r>223 and g>90 and b<101)>1200
assert pixels_in(insects["backward"], close_wings,lambda r,g,b:b>218 and g>205 and b>r*1.23)>600
assert pixels_in(insects["lanterns"], close_wings,lambda r,g,b:r>211 and g>219 and b<192)>500
wings=(31,91,279,307)
assert len({insects[name].crop(wings).tobytes() for name in ("twoEyes","fourOars","rootWhisper")})==3
assert insects["rootWhisper"].crop(wings).tobytes()==insects["threeNotes"].crop(wings).tobytes()
print("PASS orchard eyespots, river needles, moth lights and all three research plates")

# Catch a trunk hiding the stag at the tight bend, as well as lost antlers
# or an empty page after switching between illustration and notes.
stag=capture(("antlerLight","underBough","whitePage","antlerNote","leafBack","groveChart"),
             width=480,route="build/listener.txt",index="build/listener-points.txt",verify=True)
for key,coat,tines in (("antlerLight",3500,2500),("underBough",525,450)):
    view=(30,103,610,380)
    assert pixels_in(stag[key],view,lambda r,g,b:r>177 and g>206 and b>215)>coat,key
    assert pixels_in(stag[key],view,lambda r,g,b:r>189 and r>g*1.13 and g>b*1.7)>tines,key
assert pixels_in(stag["leafBack"],(32,93,262,306),lambda r,g,b:g>r*1.4 and g>b*1.07 and g>70)>3800
assert stag["whitePage"].crop(wings).tobytes()==stag["antlerNote"].crop(wings).tobytes()
# Eighth of ten, so the list has scrolled three rows and it sits fifth.
assert pixels_in(stag["leafBack"],(294,204,572,233),amber)>480
assert pixels_in(stag["leafBack"],(294,231,572,260),amber)<180
print("PASS white coat and copper tines on both approaches, stag plate, Mosscloak lining")

# A change of view should not require a second upload of the same plate.
def book_metrics(stream):
    changes=0
    for row in stream:
        sent=int(row["plate_bytes"])
        assert sent in (0,248*216*3)
        if sent:
            changes+=1
            assert int(row["calls"])==3 and int(row["tris"])==0
            assert int(row["upload_bytes"])==0 and float(row["plate_ms"])>=0.
    assert 7<=changes<=26,changes


bound=capture(("trailsTab","branch","liveFawn","patrol","watchFeet"),width=low_width,
              route="build/leaves.txt",index="build/leaves-points.txt",verify=True,metrics=book_metrics)
ink=(31,91,279,307)
assert bound["trailsTab"].crop(ink).tobytes()==bound["branch"].crop(ink).tobytes()
assert bound["patrol"].crop(ink).tobytes()==bound["watchFeet"].crop(ink).tobytes()
assert pixels_in(bound["patrol"],ink,lambda r,g,b:r<101 and b>r*1.2)>4800
assert bound["liveFawn"].crop(ink).tobytes()!=bound["branch"].crop(ink).tobytes()
print("PASS pocket study, live model, stable ink between notes and one image per page change")

# The 0.66 Tekko could show a black disc even when an RGB crop passed.
# --proof-book separately checks final alpha on a composited surface.
lamps=capture(("drawFirst","crabPattern","hornPattern","owlPattern","oneReady","firstHanging",
               "gooseKept","torStory"),width=480,route="build/lamps.txt",
              index="build/lamps-points.txt",verify=True)
cuts=[]
for name in ("drawFirst","crabPattern","hornPattern","owlPattern"):
    crop=lamps[name].crop((59,145,219,305))
    assert pixels_in(crop,(0,0,160,160),plum)>2200, name
    assert pixels_in(crop,(0,0,160,160),cream)>4600, name
    for prior in cuts:
        assert ImageStat.Stat(ImageChops.difference(prior,crop)).mean[0]>21
    cuts.append(crop)
assert pixels_in(lamps["firstHanging"],(34,410,558,444),teal)>420
assert pixels_in(lamps["gooseKept"],(378,29,610,85),teal)>300
assert pixels_in(lamps["torStory"],(37,184,341,223),teal)>300
print("PASS four distinct patterns before sketching, hanging lamp and Tor's journal receipt")

# Four rooms at most and never more than 2 MiB of them together. One large room may
# take 704 KiB of that, and then older rooms have to go, oldest first and no sooner
# than they must.
def room_budget(frames, evicted=None):
    order=[]
    held={}
    for row in frames:
        assert 0 < int(row['geometry_kib']) <= 15000
        count = int(row['room_slots'])
        size = int(row['room_bytes'])
        area = int(row['render_area'])
        built, hit, drop = (int(row[k]) for k in ('room_built','room_hit','room_evicted'))
        assert built+hit <= 1 and (built or not drop)
        assert size <= 704*1024 and bool(size) == bool(built)
        assert size <= int(row['upload_bytes'])
        for _ in range(drop):
            assert len(order)==4 or sum(held.values())+size > 2048*1024
            victim = order.pop(0)
            if evicted is not None:
                evicted.append((victim, area))
            held.pop(victim)
        if built:
            assert area not in order and row['phase'] in ('transition','first')
            order.append(area)
            held[area]=size
        if hit:
            assert area in order and not size
            order.remove(area)
            order.append(area)
        assert count == len(order) <= 4 and sum(held.values()) <= 2048*1024
        yield area, built, hit, drop

def with_nursery(frames, minimum):
    # Watch the actual room. A frame returning to the title may still
    # remember the player's last area while drawing a different place.
    limits = dict(tris=21100, actor_tris=9400, calls=14, room_bytes=412*1024)
    high = dict.fromkeys(limits, 0)
    seen = 0
    for row in frames:
        if row["render_area"] == "128":
            seen += 1
            for name in limits:
                high[name] = max(high[name], int(row[name]))
        yield row
    assert seen >= minimum and high['room_bytes'] > 0, (seen, high)
    for name, value in high.items():
        assert value <= limits[name], (name, value, limits[name])
    print("PASS willow nursery", seen, "frames", high)


def fair_budget(frames, kitchen):
    # Backstage must stay off the GPU. The miniature uses the same page as
    # the traveling theatre but has its own instruments and lighting.
    n = high = 0
    for row in frames:
        if row['page'] == "107" and (row['render_area'] == "3") == kitchen:
            n += 1
            high = max(high, int(row['tris']))
            assert int(row['tris']) == int(row['actor_tris']) and not int(row['static_tris'])
            assert 0 < int(row['calls']) <= 4 and not int(row['room_bytes'])
            assert not int(row['upload_bytes']) and not int(row['gate_pending'])
        yield row
    assert n >= (300 if kitchen else 950) and 0 < high <= (5000 if kitchen else 4600), (n, high)
    print("PASS music box" if kitchen else "PASS puppet theatre", n, "frames, peak", high)


def ship_budget(frames, early):
    # The two cabins can coexist in the room cache. Steering uses a
    # moving sea and no room mesh. Do not upload the deck behind it.
    seen = [0, 0, 0]
    builds, hits = [0, 0], [0, 0]
    peaks = [[0] * 4 for _ in seen]
    for row in frames:
        area = int(row["render_area"])
        if area in (129, 130):
            slot = area - 129
            if not int(row["static_tris"]):
                assert not slot and row["page"] == "108"
                assert int(row["tris"]) == int(row["actor_tris"])
                assert not any(int(row[k]) for k in ("upload_bytes", "room_hit", "gate_pending"))
                slot = 2
            else:
                builds[slot] += int(row["room_built"])
                hits[slot] += int(row["room_hit"])
            seen[slot] += 1
            for i, key in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[slot][i] = max(peaks[slot][i], int(row[key]))
        yield row
    minimum = (960, 850, 1770) if early else (600, 850, 980)
    limits = ((11000, 5300, 10, 200*1024), (12400, 6400, 9, 205*1024), (3200, 3200, 7, 0))
    for n, low, peak, limit in zip(seen, minimum, peaks, limits):
        assert n >= low and all(a <= b for a, b in zip(peak, limit)), (n, low, peak, limit)
    assert builds == [1, 1] and min(hits) >= 6, (builds, hits)
    print("PASS deck, galley and open sea", seen, peaks, "room hits", hits)


def grove_budget(rows, early):
    # The river, board, traveler and keeper share a room. Returning from a
    # board or a bout must not rebuild the fixed banks or stream the valley.
    n = drawn = stage = board = built = hits = 0
    returned = restored = 0
    crossed = False
    high = [0] * 4
    for row in rows:
        area = int(row["render_area"])
        crossed |= area == 135
        if area == 131:
            if crossed:
                # After four different landings, Pinda has a new line.
                # Preserve the original first-visit budget separately.
                if not returned:
                    assert int(row["room_built"]) and not int(row["room_hit"])
                returned += 1
                restored += int(row["room_built"])
            n += 1
            if int(row["static_tris"]):
                drawn += 1
            else:
                assert row["page"] == "109"
                assert int(row["tris"]) == int(row["actor_tris"])
                stage += 1
            if row["page"] == "109" and int(row["static_tris"]):
                board += 1
            assert not int(row["gate_pending"])
            built += int(row["room_built"])
            if not crossed:
                hits += int(row["room_hit"])
            for j, key in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                high[j] = max(high[j], int(row[key]))
        yield row
    assert built - restored == 1 and hits >= 10, (built, hits)
    if early:
        assert not crossed and not returned
    else:
        assert returned >= 110 and restored == 1, (returned, restored)
    # On the open floor the river itself is absent. The late traveler
    # steps onto that floor, then switches to the untimed clappers.
    assert n - returned >= 3380 and drawn - returned >= 3000 and board >= 390, (n, drawn, board)
    assert stage >= (550 if early else 30), stage
    assert all(0 < v <= limit for v, limit in zip(high, (27500, 8500, 16, 645*1024))), high
    print("PASS Tallrain, river, board and floor", drawn, board, stage, "peaks", high, "room hits", hits)


def sand_budget(rows):
    # Reloading shows the title landscape, even while the old traveler
    # still has a desert position. Charge the scene we actually drew.
    high = [[0]*4, [0]*4]
    visits = [[0]*3, [0]*3]
    for row in rows:
        area = int(row["render_area"]) - 132
        if area in (0, 1):
            visit, peak = visits[area], high[area]
            visit[0] += 1
            visit[1] += int(row["room_built"])
            visit[2] += int(row["room_hit"])
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            for i, key in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peak[i] = max(peak[i], int(row[key]))
        yield row
    for i, (seen, builds, hits) in enumerate(visits):
        assert seen >= (1350, 870)[i] and builds == 1 and hits >= 3, (i, visits)
        assert all(0 < x <= b for x, b in zip(high[i], (23400, 11900, 16, 400*1024))), high
    print("PASS sand and cistern counts, cold builds, hits and peaks", visits, high)


def quay_budget(rows):
    high = [0]*4
    seen = builds = hits = 0
    for row in rows:
        if int(row["render_area"]) == 134:
            seen += 1
            builds += int(row["room_built"])
            hits += int(row["room_hit"])
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            for i, key in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                high[i] = max(high[i], int(row[key]))
        yield row
    assert seen >= 3000 and builds == 1 and hits >= 6, (seen, builds, hits)
    assert all(0 < x <= b for x,b in zip(high, (18600, 8000, 16, 405*1024))), high
    print("PASS one build across both tides, frames, hits and peaks", seen, hits, high)


def wood_budget(rows):
    seen = builds = hits = 0
    high = [0]*4
    for row in rows:
        if int(row["render_area"]) == 135:
            seen += 1
            builds += int(row["room_built"])
            hits += int(row["room_hit"])
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            for i,key in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                high[i] = max(high[i], int(row[key]))
        yield row
    assert seen >= 2550 and builds == 1 and hits >= 5, (seen, builds, hits)
    assert all(0 < x <= b for x,b in zip(high,(18000,5100,14,425*1024))), high
    print("PASS one clearing for both crossings, frames, hits and peaks", seen, hits, high)


def sleeve_budget(frames, returning):
    # New visits to the same rooms, with the same limits. Keep the
    # four-room cache alive across the last page of the earlier journey.
    limits = {66: (10500, 5100, 8, 170), 129: (11000, 5300, 10, 200),
              130: (12400, 6400, 9, 205), 131: (27500, 8500, 16, 645),
              132: (23400, 11900, 16, 400), 134: (18600, 8000, 16, 405),
              135: (18000, 5100, 14, 425)}
    order = (132, 134, 135, 131) if returning else (135, 131, 132, 134)
    visits, builds, hits, calls = [], {}, {}, {}
    for row in frames:
        a = int(row["render_area"])
        if a in limits:
            tris, actors, batches, kib = limits[a]
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            assert 0 < int(row["tris"]) <= tris and int(row["actor_tris"]) <= actors, (a, row)
            assert int(row["calls"]) <= batches and int(row["room_bytes"]) <= kib * 1024
            builds[a] = builds.get(a, 0) + int(row["room_built"])
            hits[a] = hits.get(a, 0) + int(row["room_hit"])
            if row["page"] == "113":
                calls[a] = calls.get(a, 0) + 1
                if a in order and a not in visits:
                    visits.append(a)
        yield row
    assert list(order) == visits and set(builds) == set(limits), (visits, builds)
    assert calls[130] >= 130 and calls[66] >= 20, calls
    for a in order:
        assert builds[a] <= 1 and builds[a] + hits[a] >= 1, (a, builds, hits)
    # On a second trip to the chosen landing the room must still be there.
    assert hits[order[0]] >= 2 and all(builds[a] <= 2 for a in (66,129,130)), (builds,hits)
    print("PASS Nettle at four landings, builds, hits and views", visits, builds, hits, calls)


def buttonline_budget(frames):
    rows = iter(frames)
    opening = islice(rows, markers("build/buttonline-points.txt")["oneEnd"])
    list(room_budget(chain(opening, sleeve_budget(rows, False))))


def supper_budget(frames):
    built = hits = supper = 0
    peaks = [0, 0, 0, 0]
    for row in frames:
        if int(row["render_area"]) == 136:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            built += int(row["room_built"])
            hits += int(row["room_hit"])
            supper += row["page"] == "114"
            for i, col in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[i] = max(peaks[i], int(row[col]))
        yield row
    assert built == 1 and hits >= 2 and supper >= 300, (built, hits, supper)
    assert all(0 < v <= limit for v, limit in zip(peaks, (23100, 9300, 13, 525*1024))), peaks
    print("PASS under the pears, views, builds, returns and peaks", supper, built, hits, peaks)


def first_supper(frames):
    list(room_budget(supper_budget(frames)))


def ash_budget(frames, road):
    # Each location is revisited. Its static room should be drawn once,
    # then retained while the windows, oven, taps, dog and weather change.
    for_town = {137: [0, 0, 0], 138: [0, 0, 0]}
    # Four distinct rooms fill the cache beyond the arch. Each must
    # survive the entire descent. Only after that can the Cut and
    # Ashbank each need one fresh build on the way back to Winnow.
    above = {area: [0, 0, 0] for area in range(139, 143)}
    home = {137: [0, 0, 0], 138: [0, 0, 0]}
    peak_wood = [0, 0, 0, 0]
    uphill = False
    peaks = [0, 0, 0, 0]
    for row in frames:
        area = int(row["render_area"])
        if area == 143:  # Kiln Yard starts a new four-room circuit.
            yield row
            yield from frames
            break
        if area in above:
            uphill = True
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            count = above[area]
            count[0] += int(row["room_built"])
            count[1] += int(row["room_hit"])
            count[2] += row["page"] == "116"
            for i, col in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peak_wood[i] = max(peak_wood[i], int(row[col]))
        if area in for_town:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            if uphill:
                assert all(above[a][0] == 1 for a in above) and above[139][1] >= 1
            count = (home if uphill else for_town)[area]
            count[0] += int(row["room_built"])
            count[1] += int(row["room_hit"])
            count[2] += row["page"] == "115"
            for i, col in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[i] = max(peaks[i], int(row[col]))
        yield row
    assert all(builds == 1 and hits >= 2 and views >= 10
               for builds, hits, views in for_town.values()), for_town
    assert for_town[138][2] >= (600 if road else 40), for_town
    assert all(0 < x <= limit for x, limit in zip(peaks, (14200, 7200, 12, 256*1024))), peaks
    print("PASS Ashbank and Cinder Cut, builds, hits, views and peaks", for_town, peaks)
    assert all(builds == 1 and hits >= 1 for builds, hits, _ in above.values()), above
    assert above[139][2] >= (900 if road else 8) and above[142][2] >= 2, above
    assert all(0 < x <= limit for x, limit in zip(peak_wood, (14800, 5700, 12, 352*1024))), peak_wood
    assert all(builds == 1 for builds, _, _ in home.values()), home
    print("PASS Grey Mile, hall, loft and reed box", above, peak_wood, "downhill", home)


def abbey_budget(frames, shortcut):
    # The long investigation fills all four slots.
    # The rose skips the loft and keeps Ashbank for the walk home.
    rooms = {area: [0, 0, 0] for area in (143, 144, 145, 146)}
    back = [0, 0]
    peaks = [0] * 4
    for row in frames:
        area = int(row["render_area"])
        if area in rooms:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            count = rooms[area]
            count[0] += int(row["room_built"])
            count[1] += int(row["room_hit"])
            count[2] += row["page"] == "117"
            for i, col in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[i] = max(peaks[i], int(row[col]))
        elif area == 137 and rooms[143][0]:
            back[0] += int(row["room_built"])
            back[1] += int(row["room_hit"])
        elif area == 41 and any(back):
            yield row
            yield from frames
            break
        yield row
    for area, (built, hits, views) in rooms.items():
        if area == 145 and shortcut:
            assert (built, hits, views) == (0, 0, 0), rooms
        else:
            assert built == 1 and hits >= 1 and views >= 3, rooms
    assert rooms[146][2] >= 30 and rooms[143][2] >= 8, rooms
    assert back == ([0, 1] if shortcut else [1, 0]), back
    assert all(0 < x <= limit for x, limit in zip(peaks, (14300, 5900, 12, 288*1024))), peaks
    print("PASS Glass Abbey", "rose" if shortcut else "choir", rooms, peaks, "home", back)


def works_budget(frames, hammer):
    # After coming back from the valley the three shops and Kiln Yard
    # fit in four slots. The street must change with no fresh upload.
    counts = {a: [0, 0, 0] for a in (147, 148, 149)}
    order, returning = [], []
    peaks = [0] * 4
    for row in frames:
        area = int(row["render_area"])
        if area in counts:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            seen = counts[area]
            if int(row["room_built"]):
                order.append(area)
            seen[0] += int(row["room_built"])
            seen[1] += int(row["room_hit"])
            seen[2] += row["page"] == "118"
            for i, col in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[i] = max(peaks[i], int(row[col]))
        elif order and area in (143, 137):
            if int(row["room_built"]) or int(row["room_hit"]):
                returning.append((area, int(row["room_hit"])))
        elif order and area == 41:
            yield row
            yield from frames
            break
        yield row
    assert order == ([147, 149, 148] if hammer else [147, 148, 149]), order
    assert returning == [(143, 1), (137, 0)], returning
    for area, (builds, hits, views) in counts.items():
        assert builds == 1 and hits >= {147: 5, 148: 1, 149: 0}[area], counts
        assert views >= {147: 480 if hammer else 108, 148: 68, 149: 6}[area], counts
    assert all(0 < x <= limit for x, limit in zip(peaks, (10200, 4150, 8, 224*1024))), peaks
    print("PASS First Furnace", "hammer" if hammer else "gauges", counts, peaks, "home", returning)


def relay_budget(frames, upstairs):
    # Sending the order back must never load the high walk. Both routes
    # see the key board change when they return to the same cached room.
    built, hits, time_at_wire = [], {150: 0, 151: 0}, {150: 0, 151: 0}
    home, cradle = False, []
    peaks = [0] * 4
    for row in frames:
        area = int(row["render_area"])
        if area == 41 and built:
            home = True
        if area in hits:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            if home:
                # The sealed route returns via the cradle. Emberfall
                # displaced the relay room after the original key visits.
                assert area == 150 and not upstairs
                if int(row["room_built"]) or int(row["room_hit"]):
                    cradle.append((area, int(row["room_hit"])))
            else:
                if int(row["room_built"]):
                    built.append(area)
                hits[area] += int(row["room_hit"])
                time_at_wire[area] += row["page"] == "119"
            for i, k in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[i] = max(peaks[i], int(row[k]))
        yield row
    assert home and cradle == ([] if upstairs else [(150, 0)]), cradle
    assert built == ([150, 151] if upstairs else [150]), built
    assert hits[150] >= (3 if upstairs else 2) and time_at_wire[150] >= 42, (hits, time_at_wire)
    if upstairs:
        assert hits[151] >= 1 and time_at_wire[151] >= 46, (hits, time_at_wire)
    else:
        assert not hits[151] and not time_at_wire[151], (hits, time_at_wire)
    assert all(0 < n <= cap for n, cap in zip(peaks, (9400, 3950, 8, 208*1024))), peaks
    print("PASS relay", built, hits, time_at_wire, peaks)


def winter_budget(frames, rail):
    # Finish the original court, table and breakfast checks before
    # counting a second journey on a changed watch. Do not reset the
    # outer room LRU across the boundary.
    trip, key = ("odyssey", "allEightyTwo") if rail else ("warmbrick", "woodenPeople")
    marks = markers(f"build/{trip}-points.txt")
    start = marks[key]
    spring = marks["thirdLamp" if rail else "lastBrick"]
    seen = []
    for later, rows in groupby(frames, lambda row: int(row["frame"]) >= start):
        seen.append(later)
        yield from (practice_budget(rows, rail) if later else palace_budget(rows, rail, spring))
    assert seen == [False, True], (trip, key, seen)


def practice_budget(frames, rail):
    # Both complete walks still hold the furnace from breakfast.
    # The bell detour fills slot four with the foundry. The lift must
    # reuse the lower gear, then only the sled route rebuilds the jig room.
    changes, views, peaks = [], [0] * 4, [0] * 4
    for row in frames:
        area = int(row["render_area"])
        if area == 147 or 152 <= area <= 156:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            if int(row["room_built"]) or int(row["room_hit"]):
                changes.append((area, int(row["room_hit"])))
            if area in (147, 153, 154, 155):
                views[0 if area == 147 else area - 152] += row["page"] == "120"
            for i, k in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                if area == 147:
                    assert int(row[k]) <= (10200, 4150, 8, 224*1024)[i], (k, row[k])
                else:
                    peaks[i] = max(peaks[i], int(row[k]))
        yield row
    expected = [(147, 1), (152, 0), (154, 0), (154, 1)]
    if not rail:
        expected.extend([(154, 1), (152, 1), (153, 0), (154, 1)])
    expected.extend([(155, 0), (155, 1), (154, 1), (152, 1), (147, int(rail))])
    assert changes == expected, (changes, expected)
    assert views[0] >= 6 and (views[1] == 0 if rail else views[1] >= 30), views
    assert min(views[2:]) >= (340 if rail else 30), views
    assert all(0 < n <= cap for n, cap in zip(peaks, (9400, 5500, 8, 208*1024))), peaks
    print("PASS Practice, jig and return", "guard" if rail else "sled", changes, views, peaks)


def palace_budget(frames, rail, spring):
    # The plummet is a detour. Four rooms from the court to the table
    # must fit together either way, including a ride down and back up.
    changes, views, peaks = [], [0] * 5, [0] * 4
    ride = []
    for row in frames:
        area = int(row["render_area"])
        # From the second invitation at the spring through the first
        # return to Emberfall. The traveler quits and continues on arrival.
        if int(row["frame"]) >= spring and (not ride or ride[-1][0] != 41):
            if int(row["room_built"]) or int(row["room_hit"]):
                ride.append((area, int(row["room_hit"])))
        if 152 <= area <= 156:
            assert int(row["static_tris"]) and not int(row["gate_pending"])
            if int(row["room_built"]) or int(row["room_hit"]):
                changes.append((area, int(row["room_hit"])))
            views[area - 152] += row["page"] == "120"
            for i, k in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                peaks[i] = max(peaks[i], int(row[k]))
        yield row
    expected = [(152, 0)]
    if not rail:
        expected.extend([(153, 0), (152, 1)])
    expected.append((152, 1))
    for gear in (154, 155):
        expected.append((gear, 0))
        if not rail:
            expected.append((gear, 1))
    expected.extend([(156, 0), (152, 1), (156, 1), (156, 1), (152, 1)])
    if rail:
        # Back through the works to breakfast, then a separate trip
        # up with the watch after both landings have been evicted.
        expected.extend([(156, 0), (152, 0)])
        # The watch climbs farther than the cache can hold. Only
        # Continue at the speaking table should reuse a room.
        expected.extend([(156, 0), (156, 1), (152, 0)])
        assert ride == [(156, 0), (156, 1), (152, 0), (147, 0),
                        (143, 0), (137, 0), (41, 0)], ride
    else:
        # The short cart loop, including Continue, fits in four rooms.
        assert ride == [(143, 1), (143, 1), (137, 1), (41, 1)], ride
    assert changes == expected, changes
    assert views[0] >= 6 and views[4] >= 11, views
    assert (views[1] == 0 if rail else views[1] >= 5), views
    assert min(views[2:4]) >= (240 if rail else 75), views
    assert all(0 < n <= cap for n, cap in zip(peaks, (9400, 5500, 8, 208*1024))), peaks
    print("PASS spring ride and Continue", ride)
    print("PASS palace, gears and return lift", "guard" if rail else "crews", changes, views, peaks)


def gallery_trip(frames):
    above = abbey_budget(ash_budget(iter(frames), False), False)
    evicted = []
    relay = relay_budget(works_budget(above, False), False)
    list(room_budget(winter_budget(relay, False), evicted))
    assert [a for victim, a in evicted if victim == 150] == [41, 155], evicted


def vault_budget(rows):
    # Only the lift and vault detour after all 93 stories. Keep the
    # original route's counts independent and the same four cache slots.
    changes, depths, peaks = [], [0] * 3, [0] * 4
    for row in rows:
        area = int(row["render_area"])
        if area in (41, 42, 44, 46, 137, 143, 147, 152, 153, 154):
            if row["phase"] != "menu":
                assert int(row["static_tris"]) and not int(row["gate_pending"])
            if int(row["room_built"]) or int(row["room_hit"]):
                changes.append((area, int(row["room_hit"])))
            if area in (153, 44, 46):
                depths[(153, 44, 46).index(area)] += row["page"] == ("120" if area == 153 else "2")
            if area in (152, 153, 154):
                for i, k in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                    assert int(row[k]) <= (9400, 5500, 8, 208*1024)[i], (area, k, row[k])
            elif area in (41, 42, 44, 46):
                for i, k in enumerate(("tris", "actor_tris", "calls", "room_bytes")):
                    peaks[i] = max(peaks[i], int(row[k]))
        yield row
    assert changes == [
        (41, 0), (137, 0), (143, 0), (147, 0), (152, 0), (154, 0), (152, 1),
        (153, 0), (154, 1), (154, 1), (152, 1), (147, 1), (143, 0), (137, 0),
        (41, 0), (42, 0), (44, 0), (46, 0), (44, 1), (42, 1), (41, 1)], changes
    assert all(n >= target for n, target in zip(depths, (30, 350, 145))), depths
    assert all(0 < n <= cap for n, cap in zip(peaks, (25000, 8600, 12, 660*1024))), peaks
    print("PASS foundry by lift, bell in Hushwater and all three rooms reused", depths, peaks)


def room_journey(frames):
    builds=hits=drops=0
    evicted = []
    rows = iter(frames)
    opening = islice(rows, markers("build/odyssey-points.txt")["allSeventyFour"] + 1)
    shore = grove_budget(sand_budget(quay_budget(wood_budget(opening))), False)
    rooms = with_nursery(fair_budget(ship_budget(shore, False), True), 1350)
    def to_the_tangle():
        yield from rooms
        # Earlier eviction evidence belongs to that chapter alone.
        river = [area for victim, area in evicted if victim == 131]
        assert len(river) == 1 and river[0] in (132,133,134,135), river
        print("PASS Tallrain evicted for", river[0], "and restored once on the return from Farstep")
        return_trip = markers("build/odyssey-points.txt")["oneMoreVisit"]
        seen = []
        for late, part in groupby(rows, lambda row: int(row["frame"]) >= return_trip):
            seen.append(late)
            if late:
                yield from vault_budget(part)
            else:
                above = abbey_budget(ash_budget(supper_budget(sleeve_budget(part, True)), True), True)
                yield from winter_budget(relay_budget(works_budget(above, True), True), True)
        assert seen == [False, True]

    for area,built,hit,drop in room_budget(to_the_tangle(), evicted):
        builds+=built
        hits+=hit
        drops+=drop
    assert builds >= 10 and hits >= 4 and builds-4 <= drops < builds, (builds,hits,drops)
    print("PASS four-room cache, journey entries / hits / evictions",builds,hits,drops)

def room_stair(frames):
    made=[]
    hits=0
    for area,built,hit,drop in room_budget(frames):
        if built: made.append(area)
        hits+=hit
    assert made == [23,24,26,25] and hits>=4,(made,hits)
    print("PASS one build per chamber through retreats, ladder and resumes",made,hits)

def room_vesper(frames):
    seen=[]
    hits=drops=0
    for area,built,hit,drop in room_budget(frames):
        if built: seen.append(area)
        hits+=hit
        drops+=drop
    assert seen==[23,24,26,25,27,28] and hits>=9 and drops==2,(seen,hits,drops)
    print("PASS all six chambers, saved locks, lift and return",seen,hits,drops)

works_views = ("ironStair stiffSocks firstFurnace aLittleStove furnacePlan chiefEngineer everyTap "
               "oneGone twoGone threeCold twoWarm firstJaw secondJaw twoFreshJaws sunkStore thePorter "
               "overThePool floatHook byThePost brassPea crocusRun wasteHeat longWhiteRoot halfTheBed "
               "spareHeat warmFlowers workRota eastWheel threeRepairs oneShift firstShift "
               "shiftAfterShift pegsOfIron atTheWash outOfTheOven").split()
relay_views = ("letterUp watchRoom sealByWire relayMap orderInRed closeTheLetter heldEmber firstShutter "
               "noFires adviceAtOne bellOne bellTwo bellThree bellFour stayedWarm makerOfKeys theSecondHand "
               "keysKept onlyACopy ironAndInk").split()
house_views = ("insideWinter throughGlass flueMap theFloorAbove aPairEach flueWithFour oneAcross "
               "oneMore courtInBalance redOrBlue overTheCourt keyUnderWool whatSheDid streetTerms watchTerms "
               "eitherSide reconsider aFinalChoice afterTheKey backToBread pleaseSit passTheHeel "
               "ordinaryMorning streetWatch mySeat").split()
quiet_house = house_views + ("intoTheHouse engineersVault plumbWrong plumbTrue passTheRail crewBench "
                             "tooManyBells allFourBells loftRings voicesMeet plumbHint fifthHint "
                             "allFive linenRings singingLinen brickCart warmSock lastBrick "
                             "woodenPeople dayOff aLittleSled fourTrials noClock oneSmallHint "
                             "twoWatchers firstStep keepMySled whereILeftIt oneWatcher littleHat "
                             "aRoadInMyPocket silentFoundry oldClappers aCarriedNote bellLip "
                             "needleKit aSilverLine lastDrift twoHome twoStars threeStops bentIron "
                             "pitchOfTheBell gransCoat paperRunner aboveTheAsh sixPairs receiptDue "
                             "twelveSocks silverEye cheaperLine foundersCrack carryANote tryAPip").split()
red_house = house_views + ("malkaPoints armOfBrass useYourCuff restHere goldenValve guardTheWheel "
                           "brassCatch secondArm armOfGlass turnTheMirror fifthValve highGuard "
                           "reflectedHand upperCatch gloveOff beforeTheLamps nubOutside nubSky "
                           "lampsForNub watchAtRest thirdLamp mantelLamp aLongWick afterTheWatch allEightyTwo hollowForge aSafeRetreat emptyHand aSmallSpring "
                           "lanternRail aRingOfLight standFast twoBrightHands thinBoards secondWatch "
                           "winterGate beetleBoots orchardInWinter allEightyThree "
                           "fourTurns fasterAnswer appleBranches restInTheShade soundTravels "
                           "firstFireAgain pastTheLastPage unlitFromHere lightFromHere crystalLesson "
                           "bucketBill readTheRut aWheelAhead allEightyFour supperBill anotherDuck "
                           "billWest oneKnock placeRemembered underCanvas allEightyFive "
                           "loudNight allEightySix allEightySeven allEightyEight allEightyNine allNinety allNinetyOne allNinetyTwo allNinetyThree goodCups olwensDoor breakfastTin fourSmallSignatures returningPartner awayFromThePress twoByRight guardDuty catchOar lateCoat nextToCinder lookingBackHome coldHere lightHere "
                           "lightAndSeed springHere sixFingers takeALook lateBalance lateCraft "
                           "twoOldMarks rootLesson lightLesson glassPetals rootsAndGlass").split()
walk_views = relay_views + ("queenOnTheWalk circleInThePane keeperOfTheLastFire herBareHand unlitPane "
                            "lightTheLoft boyAtTheSill whoseHouse fromTheAbbey showThePipe countAgain "
                            "windowSun allEightyOne").split()
hammer_views = works_views + ("underTenTons letItFall catchOne aLoosePin secondFall coolGrate restTheHammers allEighty").split()
chapters = ("dawnCard", "songCard", "roadCard", "waterCard", "classCard",
            "goldCard", "flightCard", "cityCard", "foxCard", "mealPrint", "letterPrint", "coastPrint",
            "housePrint", "goldenPrint", "guestPrint", "heronCut","pennyCut","stagCut","pressCut","returnCut")
returns = ("lampBook threadBook postBook fawnBook faceBook kingfisherBook patchBook ringBook "
           "woolBook fifthVoiceBook mittensBook sevenBoatsBook torBook cartBook pennyBook "
           "heelBook audienceBook bowBook longTripBook minuteBook oarBook stepBook buttonSleeveBook "
           "supperBook warmBook countBook hearingBook hoursBook keyBook settlementBook watchBook "
           "axleBook duckBook flockBook flagBook pressBook crossingBook avisBook nightCartBook "
           "twoDoorsBook breakfastBook").split()
case = capture(chapters + tuple(returns) + ("pauseBook", "storyTypes", "greenLetter", "lightInGold", "engraving", "sevenNames", "rubbing", "underWheel",
                "keelFirst", "lastDrawing", "wholeBook", "allNineteen", "fullCircle", "allTwenty", "weddingDoor",
                "allTwentyOne", "threeOnFoot", "freshBlanket", "personal", "littleDoor", "twoMarks", "allTwentyTwo", "launchWire", "allTwentyThree", "allTwentyFour", "allTwentyFive", "nightBorrower", "fiveSuns", "walkHome",
                "allCabinets","study","letterHome","paperEnding","allTwentySix","allTwentySeven","allTwentyEight","allTwentyNine","allThirty","allThirtyOne","allThirtyTwo","allThirtyThree","allThirtyFour","allThirtyFive","allThirtySix","allThirtySeven","allThirtyEight","allThirtyNine","allForty","insideTheRim","litSky","snailSky","aSeaAbove","nightMail","skyAtHome","sweetDreams","glowFromIris","uphillAndDown","fiveLines","fullCompany","buyCordial","theCompany","fortyThree","mist","oldRecording","heronTailor","tallaAtForge","vicoBox","sixBrakes","torDone","torGift","breadCrust","sixBlankPages","paperTree","torHouse","littleWing","wetBoots","trough",
                "lateFrost","shadowOfTheCatch","acrossTheFlow","iceInTheReeds","theWaterTurns","twoDrops","aNoseForApples","whereItGoes","safePassage",
                "letItSink", "lightFromLeft", "passItAlong", "daylightThrough",
                "aboveTheTeaJars", "theKitchenClock", "theCupboardMarch", "theLastTooth", "allSixtyNine",
                "whereNorthLives", "fourPlacesSet", "allSeventy",
                "shiningSix", "aFigHasStairs", "wrongClapper", "allSeventyOne",
                "onTheLip", "aSecondFlower", "offUnderGlass", "allSeventyTwo",
                "aDryRoll", "aNameToEachOar", "throwAhead", "allSeventyThree",
                "aFootMeets", "secondLedge", "theLastCall", "smallPrints", "allSeventyFour",
                "personalLetter", "oneClaw", "lightsOut", "fourPulls", "twoLoops",
                "soupStillHot", "firstBell", "someoneElse", "atTheRain", "atTheGarden",
                "atTheSteps", "atTheTrees", "fullTin", "allSeventyFive",
                "greenLintel", "pearLeaf", "yardGate", "placeCard", "gardenPlan", "pearBells",
                "walkingFruit", "littleFerry", "firstStroke", "nextLoaf", "breadAboard", "ferryPost",
                "clockStove", "coldPot", "threeCooks", "stillHot", "theLastPlace", "ourWatch",
                "homeBySupper", "roundTheTable", "companyForOne", "afterThePlates",
                "onAnotherNight", "marnsNews", "allSeventySix",
                "whiteGutters", "breadStory", "townPipes", "theKeeper", "theCut", "waxSeal",
                "brassCollar", "catchLesson", "waitOnTheRoad", "ridgeRetry", "ridgeIce",
                "headDown", "ridgeGuard", "ridgeStrike", "sweepWarning", "lateFork", "bagHedge",
                "mailThrough", "uphillPost", "ovenCold", "aWarmBrick", "borrowedCoals", "hotDrain",
                "breadRisen", "larkOnTheDoor", "twoLoaves", "firstCrust", "ringBender",
                "holdsLonger", "ondrasTongs", "warmAgain", "allSeventySeven",
                "redThread", "inTheBirches", "postStory", "greyMap", "theRunner", "twoAtTheGate",
                "twoKindsOfLeap", "splitTrack", "lostTheFire", "oneBelow", "overTheBag",
                "changeOfWind", "postThrough", "breathingWood", "makersEar", "reedIn", "reedOut",
                "theQuietReed", "elevenPricks", "afterTheCount", "runnersRibbon", "byThePrice",
                "allSeventyEight",
                "kilnYard", "floorPlan", "warmLead", "thumbMark", "elevenCharges", "fourNotes", "whatCounts",
                "fallingUp", "upThePipe", "weighed", "atTheBench", "calledOut", "settledPage", "oneOpenPie",
                "twoLids", "findTheWing", "lateMinutes", "allSeventyNine") + tuple(hammer_views + walk_views + red_house),
               width=low_width, route="build/odyssey.txt", index="build/odyssey-points.txt", verify=True,metrics=room_journey)
pin_driver = {name: case[name] for name in hammer_views}
high_walk = {name: case[name] for name in walk_views}
red_rail = {name: case[name] for name in red_house}
hearing = {name: case[name] for name in (
                "kilnYard", "floorPlan", "warmLead", "thumbMark", "elevenCharges", "fourNotes", "whatCounts",
                "fallingUp", "upThePipe", "weighed", "atTheBench", "calledOut", "settledPage", "oneOpenPie",
                "twoLids", "findTheWing", "lateMinutes", "allSeventyNine")}
ridge_post = {name: case[name] for name in ("redThread", "inTheBirches", "postStory", "greyMap", "theRunner", "twoAtTheGate",
                "twoKindsOfLeap", "splitTrack", "lostTheFire", "oneBelow", "overTheBag",
                "changeOfWind", "postThrough", "breathingWood", "makersEar", "reedIn", "reedOut",
                "theQuietReed", "elevenPricks", "afterTheCount", "runnersRibbon", "byThePrice",
                "allSeventyEight")}
high_road = {name: case[name] for name in (
                "whiteGutters", "breadStory", "townPipes", "theKeeper", "theCut", "waxSeal",
                "brassCollar", "catchLesson", "waitOnTheRoad", "ridgeRetry", "ridgeIce",
                "headDown", "ridgeGuard", "ridgeStrike", "sweepWarning", "lateFork", "bagHedge",
                "mailThrough", "uphillPost", "ovenCold", "aWarmBrick", "borrowedCoals", "hotDrain",
                "breadRisen", "larkOnTheDoor", "twoLoaves", "firstCrust", "ringBender",
                "holdsLonger", "ondrasTongs", "warmAgain", "allSeventySeven")}
assert case["allSeventy"].tobytes() != case["allSixtyNine"].tobytes()
assert case["allSeventyOne"].tobytes() != case["allSeventy"].tobytes()
assert case["allSeventyThree"].tobytes() != case["allSeventyTwo"].tobytes()
assert case["allSeventyTwo"].tobytes() != case["allSeventyOne"].tobytes()
assert case["allSeventyFour"].tobytes() != case["allSeventyThree"].tobytes()
assert case["allSeventyFive"].tobytes() != case["allSeventyFour"].tobytes()
# The Casebook below takes its own set of pictures. Keep the connected
# journey's supper with the other endings before that name is reused.
late_pear = {name: case[name] for name in ("allSeventyFive",
                "greenLintel", "pearLeaf", "yardGate", "placeCard", "gardenPlan", "pearBells",
                "walkingFruit", "littleFerry", "firstStroke", "nextLoaf", "breadAboard", "ferryPost",
                "clockStove", "coldPot", "threeCooks", "stillHot", "theLastPlace", "ourWatch",
                "homeBySupper", "roundTheTable", "companyForOne", "afterThePlates",
                "onAnotherNight", "marnsNews", "allSeventySix")}
late_stitch = {name: case[name] for name in ("personalLetter", "oneClaw", "lightsOut", "fourPulls",
               "twoLoops", "soupStillHot", "firstBell", "someoneElse", "atTheRain", "atTheGarden",
               "atTheSteps", "atTheTrees", "fullTin", "allSeventyFive")}
late_wood = {name: case[name] for name in ("aFootMeets", "secondLedge", "theLastCall", "smallPrints", "allSeventyFour")}
late_quay = {name: case[name] for name in ("aDryRoll", "aNameToEachOar", "throwAhead", "allSeventyThree")}
late_garden = {name: case[name] for name in ("onTheLip", "aSecondFlower", "offUnderGlass", "allSeventyTwo")}
late_river = {name: case[name] for name in ("shiningSix", "aFigHasStairs", "wrongClapper", "allSeventyOne")}
music_box = {name: case[name] for name in ("aboveTheTeaJars", "theKitchenClock", "theCupboardMarch", "theLastTooth", "allSixtyNine")}
nursery_pages = {name: case[name] for name in ("lateFrost", "shadowOfTheCatch", "acrossTheFlow", "iceInTheReeds", "theWaterTurns", "twoDrops", "aNoseForApples", "whereItGoes", "safePassage")}
brake = {name: case[name] for name in ("letItSink", "lightFromLeft", "passItAlong", "daylightThrough")}
# The actual atlas, in reading order. Detect a cropped print, swapped page
# or a black texture on the GLES2 path at reduced world resolution.
printed = Path("build/chapters.bin").read_bytes()
rows = len(printed)//(1344*192*3)
assert len(printed)==1344*192*rows*3 and 6<=rows # The game takes four rows at a time
sheet = Image.frombytes("RGB",(1344,192*rows),printed)
story_prints = int(re.search(r'STORY_PRINTS = (\d+)', Path('src/game/game.h').read_text())[1])
def print_at(i):
    x, y = i%8*168, i//8*192
    return sheet.crop((x,y,x+168,y+192))

def check_clue(im, col):
    original = print_at(story_prints+col)
    painted = im.crop((440,49,608,241))
    assert max(ImageStat.Stat(ImageChops.difference(painted,original)).mean)<2.1, col
    assert pixels_in(painted,(14,24,154,167),amber)>650
for name, i in zip(chapters, (*range(15), *range(17,22)), strict=True):
    plate = print_at(i)
    delta = ImageChops.difference(plate,case[name].crop((47,95,215,287)))
    assert max(ImageStat.Stat(delta).mean) < 2.1, name
    assert pixels_in(case[name],(53,309,591,362),teal) > 550, name
# Same continuous Odyssey replay. Each finished story has its own
# picture and type. A valid texture on the wrong leaf is still a failure.
camp_lamp = story_prints+3  # immediately after the three loose drawings
assert len(set(print_at(i).tobytes() for i in range(camp_lamp+1))) == camp_lamp+1
for name, i in zip(returns, range(94,135), strict=True):
    im = case[name]
    delta = ImageChops.difference(print_at(i), im.crop((47,95,215,287)))
    assert max(ImageStat.Stat(delta).mean) < 2.1, name
    assert pixels_in(im,(223,26,427,60),teal) > 230, name
    assert pixels_in(im,(244,135,597,302),cream) > 2600, name
    assert pixels_in(im,(53,309,591,362),teal) > 800, name
    assert pixels_in(im,(80,377,595,410),amber) > 380, name
    assert pixels_in(im,(50,424,596,453),cream) > 1750, name
print("PASS 41 returns, illustrations, section, story, afterthought, journal link and controls")
assert pixels_in(case["pauseBook"],(379,395,490,425),teal)>180
assert pixels_in(postmark["mailHome"],(251,443,383,470),teal)<8
assert pixels_in(case["storyTypes"],(48,397,207,420),amber)>285
vesper = capture(("vesper","aimedAtMe","sunFan","lowWave","returnedRay","lastFortyThree",
                   "goldMantle","wingStitch","wingsInCourt"),
                  width=low_width, route="build/vesper.txt", index="build/vesper-points.txt",
                  verify=True,metrics=room_vesper)
for name in ("vesper","sunFan","lowWave"):
    assert pixels_in(vesper[name],(130,56,517,330),amber)>800, name
assert pixels_in(vesper["returnedRay"],(0,237,218,424),teal)>900
assert pixels_in(vesper["lastFortyThree"], (35,341,591,429),cream)>1100
for name in ("goldMantle","wingStitch"):
    # The cloth uses dark peacock enamel. Check the body separately from the fine brass trim.
    assert pixels_in(vesper[name],(40,125,244,369),lambda r,g,b:b>88 and g>88 and r<52 and abs(g-b)<44)>2400, name
    assert pixels_in(vesper[name],(73,158,214,308),amber)>680, name
    # The seventh outfit scrolls up two rows with ten in the list.
    assert pixels_in(vesper[name],(294,204,572,233),amber)>480,name
    assert pixels_in(vesper[name],(294,231,572,260),amber)<180,name
    assert pixels_in(vesper[name],(283,329,618,396),cream)>980
print("PASS Vesper at all three clasps, ray, bells, and both faces of the seventh outfit")
sky = capture(("skyPrint","satchelPrint","pocketChart","chartLines","firstSky","mouthOfFire",
               "windward","crossedGlass","herRider","fiveFromAbove","lastGuard","astronomer"),
              width=low_width, route="build/orbits.txt", index="build/orbits-points.txt", verify=True,metrics=room_stair)
for i, name in ((15,"skyPrint"),(16,"satchelPrint")):
    delta = ImageChops.difference(print_at(i),sky[name].crop((47,95,215,287)))
    assert max(ImageStat.Stat(delta).mean) < 2.1, name
    assert pixels_in(sky[name],(53,309,591,362),teal) > 550, name
print("PASS all seventeen story prints, questions and journal category at native UI resolution")
# A north-up chart and the tide table stay clear of the text box.
for name in ("pocketChart","chartLines"):
    assert pixels_in(sky[name],(160,34,474,231),lambda r,g,b:r>210 and r>g+18 and b<170)>38000,name
    assert pixels_in(sky[name],(221,50,414,230),lambda r,g,b:r<125 and g<97)>2000,name
assert pixels_in(sky["herRider"], (240,12,400,146),lambda r,g,b:r>218 and g>198)>7200
assert pixels_in(sky["lastGuard"],(76,24,585,286),amber)>5200
for x,y in ((135,242),(252,175)):
    assert pixels_in(sky["windward"],(x-10,y-14,x+10,y+14),amber)>16
print("PASS vault charts, cat's letter, needle through both gaps and the open wings")
ice = lambda r,g,b: b > 170 and b > r*1.4 and g > 146
leaf = lambda r,g,b: g > 170 and g > 1.25*r and g > b*1.12
assert pixels_in(case["greenLetter"], (92,170,210,266),
                 lambda r,g,b: r > 210 and 68 < g < 152 and b < 105) > 1800
assert pixels_in(case["lightInGold"], (24,197,94,300), ice) > 290
assert pixels_in(case["lightInGold"], (210,195,271,298), leaf) > 180
for name in ("engraving", "sevenNames"):
    assert pixels_in(case[name], (90,190,185,293), leaf) > 110
assert case["engraving"].crop((305,190,590,344)).tobytes() != case["sevenNames"].crop((305,190,590,344)).tobytes()
for name in ("rubbing","underWheel"):
    assert pixels_in(case[name], (52,330,561,406), amber) > 1800
assert pixels_in(case["keelFirst"], (205,42,425,236), lambda r,g,b:r<131 and g>130 and b>94)>1500
assert pixels_in(case["wholeBook"], (41,333,260,381), teal)>190
rose = lambda r,g,b: r > 205 and 80 < g < 174 and b > 112 and b > g*1.07
assert pixels_in(case["allNineteen"], (60,338,560,400), amber)>2400
assert pixels_in(case["fullCircle"], (34,160,530,367), rose)>415
assert pixels_in(case["allTwenty"], (54,298,420,347), amber)>485
for paint in (teal,rose):
    assert pixels_in(case["weddingDoor"], (342,182,390,267), paint)>49
assert pixels_in(case["allTwentyOne"], (54,298,460,354), amber)>495
assert pixels_in(case["threeOnFoot"], (45,105,595,367), rose)>1050
assert pixels_in(case["freshBlanket"], (208,210,382,389),
                 lambda r,g,b:r>142 and r>1.75*g and b>75 and b>g*1.33)>1450
print("PASS one character through 21 stories, Fox, two fires, school, wreath and saddle blanket")

flock = capture(("firstEwe", "oneHome", "hillView", "twoBells", "allAtGannet",
                 "turnout","turnoutReload","breakfast"),
                width=low_width, route="build/pasture.txt", index="build/pasture-points.txt", verify=True)
for name,minimum in (("firstEwe", 450), ("hillView", 3000), ("twoBells", 1100)):
    assert pixels_in(flock[name], (45,105,595,367), rose)>minimum
assert pixels_in(flock["allAtGannet"], (45,105,595,367), rose)<180
assert pixels_in(flock["breakfast"], (45,105,595,367), rose)>770
assert pixels_in(flock["turnout"], (45,105,595,367), rose)<180
print("PASS pink wool up the hill, white in the yard and pink after the next morning climb")

# Residents beyond the village belong in the scene even if their IDs
# follow the Waterworks props. Check the faces as well as the captions.
def check_trees(rows):
    draws = [r for r in rows if int(r["cover_calls"])]
    assert len(draws) > 500
    assert max(int(r["cover_calls"]) for r in draws) <= 16
    assert max(int(r["cover_tris"]) for r in draws) <= 1400
    assert not any(int(r["cover_fallback"]) for r in draws)


family = capture(("willowEdge", "willowShade", "willowLight", "riverbound", "glazier", "ferryman", "joryAtWork", "classSteps", "coolPanes", "twoChoices",
                  "sunCatcher", "westRanks"), width=low_width, route="build/visitors.txt",
                 index="build/visitors-points.txt", verify=True, metrics=check_trees)
bluegreen = lambda r,g,b: r<131 and g>130 and b>94
ivory = lambda r,g,b: r>195 and b>153 and g>177
brass = lambda r,g,b: r>193 and g>130 and b<152
assert pixels_in(family["glazier"], (232,75,415,265), brass) > 2000
assert pixels_in(family["ferryman"], (236,121,403,259), ivory) > 6800
assert pixels_in(family["joryAtWork"], (245,109,384,257), ivory) > 1200
assert pixels_in(family["twoChoices"], (178,437,497,471), brass) > 500
# Entering the school and waiting outside have separate prompts.
assert pixels_in(family["sunCatcher"], (41,418,240,450), bluegreen) > 610
assert pixels_in(family["sunCatcher"], (254,418,460,450), ivory) > 520
assert pixels_in(family["westRanks"], (52,349,428,387), brass) > 320
pane = (252,173,388,307)
assert pixels_in(family["classSteps"], pane, brass) > 3000
assert (pixels_in(family["coolPanes"], pane, bluegreen) >
        pixels_in(family["classSteps"], pane, bluegreen) + 570)
red = lambda r,g,b: r>150 and g<r*.66 and b<r*.63
for scene in ("willowEdge", "willowShade", "willowLight", "riverbound"):
    assert pixels_in(family[scene], (201,250,330,360), red) > 2000, scene + " hidden cloak"
    assert pixels_in(family[scene], (212,20,515,43), ivory) > 780, scene + " missing directions"
print("PASS visible cloak, moving destinations and bounded tree coverage in Willowwood")
print("PASS Eda and Jory, inspect from a conversation, People, working steps and patch colors")

# At the lowest resolution the key must read separately from the boards.
# Check both colors before solving, the connected line and the lit bird
# on return. The two views of the school are on the southern path.
lark = capture(("schoolHouse", "schoolPlan", "copiedChalk", "keelPrint", "threeRings",
                "chalkKey", "signedSlate", "emptyBeak", "carvedKey", "wingDoor",
                "followLight", "connected", "eightNames", "blueParcel", "schoolAfter"),
               width=low_width, route="build/lark.txt", index="build/lark-points.txt", verify=True)
assert pixels_in(lark["copiedChalk"], (104,34,506,210), bluegreen)>3200
assert pixels_in(lark["schoolPlan"], (108,143,316,366), bluegreen)>1300
for paint in (bluegreen, brass):
    assert pixels_in(lark["keelPrint"], (220,46,422,211), paint)>2000
# Same board, with and without the rubbing. Look for the open bow of
# the key and both wards, not just the gold border around the hull.
key_area=(381,130,466,250)
assert pixels_in(lark["copiedChalk"],key_area,brass)<180
assert pixels_in(lark["emptyBeak"],key_area,brass)<10
for picture in (lark["chalkKey"],case["lastDrawing"]):
    assert pixels_in(picture,key_area,brass)>2600
    assert pixels_in(picture,(424,146,434,155),brass)==0
    assert pixels_in(picture,(394,210,413,222),brass)>135
    assert pixels_in(picture,(399,234,411,243),brass)>80
    assert pixels_in(picture,(399,224,411,230),brass)<10
assert pixels_in(lark["carvedKey"],(361,114,411,178),brass)>640
assert pixels_in(lark["wingDoor"],(242,54,309,130),bluegreen)>65
fingerprints=[lark["signedSlate"].getpixel((x,265)) for x in range(185,456,44)]
assert len(set(fingerprints))==7 and min(map(max,fingerprints))>210
glass = (12,45,394,410)
dim, ray, sun = [pixels_in(lark[name], glass, brass)
                 for name in ("threeRings", "connected", "eightNames")]
assert ray>dim+4200 and sun>ray+4000, (dim, ray, sun)
assert pixels_in(lark["followLight"], (456,365,595,401), ivory)>300
assert pixels_in(lark["blueParcel"], (230,414,448,454), ivory)>510
roof = (237,107,381,192)
assert pixels_in(lark["schoolAfter"], roof, brass)>pixels_in(lark["schoolHouse"], roof, brass)+740
print(f"PASS slate, brass key, school map, lit glass, parcel cupboard and changed roof at {low_width}")

def check_sunhart(rows):
    # countryLife submits Mallow before the traveler. Both must survive
    # the actor counter update, including on the outside of a bend.
    spots = markers("build/wedding-points.txt")
    watch = {spots[name] for name in ("mallow", "southBend", "wingMap", "livingBeech")}
    for row in rows:
        frame = int(row["frame"])
        if frame in watch:
            assert int(row["actors"]) >= 2, (frame, row["actors"])
            watch.remove(frame)
    assert not watch

wedding = capture(("mallow", "lockedTube", "wingMap", "mapTube", "oldVows", "sixSprigs", "livingBeech", "ringBook", "sunhartMap"),
                  width=low_width, route="build/wedding.txt", index="build/wedding-points.txt", verify=True, metrics=check_sunhart)
check_clue(wedding["lockedTube"],0)
check_clue(wedding["mapTube"],1)
assert pixels_in(wedding["mallow"], (61,82,218,311), ivory)>1900
assert pixels_in(wedding["wingMap"], (284,100,484,238), teal)>850
assert pixels_in(wedding["oldVows"], (22,420,321,463), bluegreen)>590
assert pixels_in(wedding["sixSprigs"], (208,50,500,89), bluegreen)>805
assert pixels_in(wedding["livingBeech"], (444,156,628,368), ivory)>9100
assert pixels_in(wedding["ringBook"], (53,311,558,370), bluegreen)>700
# At the tree the chart follows the player 69 px toward the south.
assert pixels_in(wedding["sunhartMap"], (115,235,226,352), rose)>265
print(f"PASS pale hart, hawk, twine, six buds, completed circle and pink map trail at {low_width}")

south = capture(("edgeLook", "moonGate", "threePanes", "runner", "scrollNorth", "scrollSouth"),
                width=480, verify=True, metrics=lambda f:check_stream(f,15,(2,3)),
                route="build/bellcut.txt", index="build/bellcut-points.txt")
azure = lambda r,g,b: g > 120 and b > 116 and r < g*.68
assert pixels_in(south["threePanes"], (170,132,473,267), azure) > 16200
assert pixels_in(south["runner"], (167,131,454,266), azure) > 1190
assert pixels_in(south["moonGate"], (287,142,355,213),
                 lambda r,g,b: b>198 and g>221 and r<175) > 300
for name, low in (("scrollSouth",True),("scrollNorth",False)):
    assert (pixels_in(south[name], (117,254,290,409), azure) > 245) == low
print("PASS southern skyline, signal panes, sledge impression, both map sheets and streaming")

# Pip at the restored bell, the cottage above all three types of planters,
# both stamp choices, and the three seated faces. A clear point at the
# center of a portrait previously allowed a post across half of Pip's face.
assert pixels_in(case["personal"], (354,90,440,196), amber)>450
assert pixels_in(case["littleDoor"],(273,182,364,283),amber)>1450
assert pixels_in(case["allTwentyTwo"],(54,298,460,354),amber)>450
meal=capture(("personal","apology","twoMarks","theGift","anotherDay"),
             width=480,route="build/social.txt",index="build/social-points.txt",verify=True)
for x in (40,334):
    a,b=(meal["twoMarks"],case["twoMarks"]) if x==40 else (case["twoMarks"],meal["twoMarks"])
    assert pixels_in(a,(x+8,424,x+251,426),amber)>400
    assert pixels_in(b,(x+8,424,x+251,426),amber)==0
for rect in ((88,66,195,179),(259,35,384,160),(444,72,564,185)):
    assert pixels_in(meal["apology"],rect,amber)>385,rect
assert pixels_in(meal["theGift"],(225,436,413,472),amber)>228
assert pixels_in(meal["anotherDay"],(225,436,413,472),amber)<60
print("PASS Pip at the restored lantern, three guests, two brass stamps and the cottage bracket")

# A low camera once hid the pipe mouths behind the instruction panel.
# Require all three colored lips, all three working signal panes and
# the rail with a traveler inside it in the real crossing.
post = capture(("pipeKey", "address", "copperAir", "hollowBelow", "inside"),
               width=480,route="build/line.txt",index="build/line-points.txt",verify=True)
for x, y, color in ((213,165,azure),(320,182,amber),(373,165,lambda r,g,b:r>220 and 90<g<200 and b<165)):
    assert pixels_in(post["pipeKey"],(x-21,y-21,x+21,y+21),color)>300, x
for x,y in ((163,181),(266,172),(425,172),(477,181)):
    assert pixels_in(post["pipeKey"],(x-9,y-9,x+9,y+9),lambda r,g,b:max(r,g,b)<100)>208, x
for x,color in ((167,azure),(318,lambda r,g,b:r>120 and g>90 and b<95),(473,lambda r,g,b:r>140 and 70<g<155 and b<95)):
    assert pixels_in(post["address"],(x-47,110,x+47,226),color)>3100
for key in ("copperAir","hollowBelow"):
    assert pixels_in(post[key],(217,218,418,344),amber)>220
    assert pixels_in(post[key],(290,196,351,296),lambda r,g,b:g>55 and b>50 and r<g*.57)>390
assert pixels_in(post["inside"],(46,291,490,337),amber)>610
for x in (192,430):
    assert pixels_in(case["launchWire"],(x-48,134,x+48,236),lambda r,g,b:g>99 and g>r*1.35 and b>65)>350
assert pixels_in(case["allTwentyThree"],(54,298,460,354),amber)>450
print("PASS three pipe voices, three signal panes, both cable views, letter and 23 finished stories before Saltwake")

coast = capture(("firstBrine","windows","turnGlass","wholeCoast"),width=480,
                verify=True, metrics=lambda f:check_stream(f,15,(2,)),
                route="build/saltwake.txt",index="build/saltwake-points.txt")
assert pixels_in(coast["firstBrine"],(130,106,540,304),azure)>1250
assert pixels_in(coast["turnGlass"],(124,55,481,340),lambda r,g,b:r>165 and r>1.64*g and r>1.64*b)>650
assert pixels_in(coast["windows"],(110,115,451,383),lambda r,g,b:r>198 and g>143 and b<136)>1800
assert pixels_in(coast["wholeCoast"],(107,283,300,409),azure)>510
print("PASS Saltwake, loft, Daymark, tidal chart and shared terrain paint")

# A route must be visible on the whole chart both during placement and
# after Continue. Keep the exact cursor and pennant inks at native size.
atlas=capture(("villagePaper","tallMap","noWater","byLoft","walkPreview","southBeyond",
               "wholeJourney","remembered","eraseAsk","homewardCompass","welcomeBell"),
              route="build/flags.txt", index="build/flags-points.txt",verify=True,
              metrics=lambda f:check_stream(f,15,(2,)))
def spots(name,ink,box=(28,61,380,413)):
    return sum(n for n,c in atlas[name].crop(box).convert("RGB").getcolors(640*480)
               if c == tuple(bytes.fromhex(ink)))
assert spots("villagePaper","d46745")>850
assert spots("noWater","ff976c")>=65 and spots("noWater","35799c")>2600
assert spots("byLoft","ffcc69")>=65 and spots("byLoft","6cd0c4")>860
assert spots("tallMap","ff846c")==0
for k in ("wholeJourney","walkPreview","homewardCompass"):
    assert spots(k,"81e6d3")>235 and spots(k,"ff846c")>40, k
assert spots("southBeyond","81e6d3")>=40
assert spots("remembered","ff846c")>85
assert spots("eraseAsk","ff846c",(390,61,607,411))>160
# Arriving returns the needle to Orrin (off to the right, gold).
# The save acknowledgement is teal at the foot of the screen.
assert spots("welcomeBell","ffcc69",(532,9,626,54))>150
assert spots("welcomeBell","ffcc69",(183,110,463,156))>360
assert spots("welcomeBell","81e6d3",(536,378,624,409))>130
print("PASS Brindlewick footprints, salt roofs, wet cursor, preview and restored trail, south arrow and bell arrival")

salt=capture(("brassTag","firstSpark","highNote","plume","lampMaker","runnerPatch","saltRunner",
              "shelfPaint","littleCloud","noHands","teaTime","coastPrint"),width=480,
             route="build/tern.txt",index="build/tern-points.txt",verify=True,
             metrics=lambda f:check_stream(f,15,(2,)))
# The traveling camera used to hide most of the post behind the player's
# head. Check for the bird above the brasswork, then a visibly lit pane.
ember=lambda r,g,b:r>170 and r>1.62*g and g>b
pane=lambda r,g,b:r>209 and g>170 and b<139
for name in ("brassTag","highNote","plume"):
    assert pixels_in(salt[name],(222,53,433,205),ember)>800,name
for name in ("highNote","plume"):
    assert pixels_in(salt[name],(270,191,365,310),pane)>680,name
assert pixels_in(salt["firstSpark"],(270,202,365,276),pane)<680
assert pixels_in(salt["lampMaker"],(238,49,405,178),lambda r,g,b:g>171 and b>135 and g>r*1.35)>900
for name in ("littleCloud","noHands","shelfPaint"):
    assert pixels_in(salt[name],(398,105,494,160),lambda r,g,b:g>150 and b>119 and g>r*1.3)>390,name
assert pixels_in(salt["teaTime"],(39,366,571,413),amber)>50
assert pixels_in(salt["shelfPaint"],(44,379,309,429),amber)>181
# The first crab sketch opens Tor's Window below the current story.
# Check the actual selection, its title, completion tick and header.
def done_row(name, row):
    frame = case[name]
    y = 119 + 37 * row
    assert pixels_in(frame,(40,y,44,y+36),amber) > 130, name
    assert pixels_in(frame,(87,y,389,y+36),amber) > 260, name
    assert pixels_in(frame,(51,y,77,y+36),teal) > 57, name
    assert pixels_in(frame,(405,22,590,59),teal) > 350, name
done_row("allTwentyFour",5)
print("PASS Brass on three lamps, clear sight of the glass, Bess at tea, cup selection, shared schedule and 24 stories")

# A high bed once completely hid two west displays. Take the clockwork
# moth to every socket and require both glass and wood above the controls.
sills = tuple(f"shelfView{i}" for i in range(1,11))
room = capture(sills+("atRest","lowRoost","chairTale","turnPage","longEnding","mothLeft",
                      "mothRight","duetRest","duetSnooze","stillWrapped"),
               width=480, route="build/decorator.txt", index="build/decorator-points.txt",verify=True)
glassWing = lambda r,g,b:g>155 and b>115 and g>r*1.21
goldWood = lambda r,g,b:r>175 and b<137 and 96<g<201
for place in sills:
    assert pixels_in(room[place],(213,66,435,297),glassWing)>725,place
    assert pixels_in(room[place],(215,83,428,280),goldWood)>5900,place
assert pixels_in(room["stillWrapped"],(213,66,435,297),glassWing)<75
assert pixels_in(room["lowRoost"],(213,66,435,297),glassWing)>1940
assert pixels_in(room["atRest"],(215,83,428,280),goldWood)>1700
for a,b,limit in (("mothLeft","mothRight",550),("duetRest","duetSnooze",485),("chairTale","turnPage",174)):
    diff=ImageChops.difference(room[a],room[b])
    assert pixels_in(diff,(198,52,458,293),lambda r,g,b:max(r,g,b)>50)>limit,a
for img in (room["chairTale"],room["longEnding"],case["paperEnding"]):
    assert pixels_in(img,(215,83,428,280),goldWood)>3200
    assert pixels_in(img,(40,343,596,418),lambda r,g,b:r>210 and g>195 and b>160)>1050
# A close companion must not cover the contents of the cottage or obscure
# the first-person view with a screenful of orange wing.
for name in ("study","allCabinets"):
    assert pixels_in(case[name],(0,79,617,412),lambda r,g,b:r>199 and 87<g<194 and b<85)<6300
assert pixels_in(case["letterHome"],(213,66,435,297),glassWing)>610
print("PASS ten glass moth views, sleeping companions, moving pages, two endings and a clear view home")

# Watching the exchanges caught a hidden middle crab, an early spare and
# an animation that only moved on button presses. Use the real production
# camera and both persisted choices from the two coast visits.
kiln = capture(("borrowers","newTenant","newShell","goldenCoat","potSupper","shellEyes",
                "cupboard","lighter","wrongFoot","clay","emptyShelves"), width=480, route="build/kettle.txt",
               index="build/kettle-points.txt",verify=True, metrics=lambda f:check_stream(f,15,(2,)))
check_clue(kiln["emptyShelves"],2)
assert pixels_in(ImageChops.difference(kiln["wrongFoot"],kiln["clay"]), (481,90,520,250),
                 lambda r,g,b:max(r,g,b)>82)>600
honey = lambda r,g,b:r>184 and b<121 and g>116
for k in ("borrowers","newTenant","goldenCoat"):
    for x in (150,293,428):
        assert pixels_in(kiln[k],(x-32,148,x+37,258),lambda r,g,b:max(r,g,b)<72)>315,(k,x)
spare=(482,161,601,274)
assert pixels_in(kiln["borrowers"],spare,honey)<190
assert pixels_in(kiln["newTenant"],spare,honey)>1200
assert pixels_in(kiln["potSupper"],(349,17,491,123),honey)>2540
assert pixels_in(ImageChops.difference(kiln["newShell"],kiln["goldenCoat"]),
                 (369,72,586,271),lambda r,g,b:max(r,g,b)>53)>8200
done_row("allTwentyFive",4)
assert pixels_in(case["nightBorrower"],(230,90,392,277),lambda r,g,b:b>105 and r>117 and g<88)>1500
assert pixels_in(case["fiveSuns"],(44,330,593,426),cream)>1300
print("PASS three crabs, no early spare, moving shell, mast lamp, fort glass, 25 stories and plum glaze at home")

# Stand on both sides of the arch. After going home the same traveler
# crosses Bellcut and meets Bess. The trip home ends at the bell, 256 m
# from the pass sheet. Keep the coast in the slot until the next approach.
# The longer eastward stretch in the Bellcut replay tests the reverse swap.
ward=capture(("laurelHerd","gateGlass","lastMist","noBolt","solarHall","fiveCups","eastWall",
              "cartWay","goldShed","coldCup","homewardBell"), width=low_width,
             route="build/watch.txt", index="build/watch-points.txt", verify=True,
             metrics=lambda f:check_stream(f,15,(2,)))
# Keep each cup rim and corresponding sun above the letters. The fourth
# imprint has a piece missing at the left edge even at the lowest setting.
brass=lambda r,g,b:r>220 and g>169 and b<155
for x,y in ((320,38),(205,112),(434,114),(239,250),(401,250)):
    assert pixels_in(ward["fiveCups"],(x-22,y-22,x+22,y+22),lambda r,g,b:b>r*1.63 and g>r*1.48)>172
burns=[pixels_in(ward["fiveCups"],(x-22,y-22,x+22,y+22),brass)
       for x,y in ((320,89),(249,135),(389,135),(279,210),(364,210))]
assert min(burns)>480 and burns[3]+70<burns[4],burns
brass=lambda r,g,b:r>193 and g>141 and b<164
assert pixels_in(ward["gateGlass"],(294,100,367,172),brass)>1350
assert pixels_in(ward["eastWall"],(253,72,384,143),brass)>1850
assert pixels_in(ward["cartWay"],(40,40,251,238),brass)>135
print(f"PASS fort glass, five cups, missing light, crown, cart and both remote terrain paints at {low_width}")

# New unarmed traveler, east sheet only, at the preferred internal size.
# The flight turns away outside the curtain, before the courtyard wall cuts.
dragon=capture(("kid","duck","herdSong","citadel","honey","rideAlong","perchMap"),
               route="build/sail.txt", index="build/sail-points.txt", width=480,verify=True,
               metrics=lambda frames: check_stream(frames,11,(),min_walls=4))
molt=lambda r,g,b:r>171 and 82<g<225 and b<99 and r>g+30
# Incoming wings stay visible under the compass. The dragon and both
# silhouettes must survive camera occlusion around the birches.
assert pixels_in(dragon["duck"],(70,56,560,262),molt)>3200
assert pixels_in(dragon["herdSong"],(70,56,560,262),molt)>12800
for k in ("citadel","rideAlong","honey"):
    assert pixels_in(dragon[k],(140,175,500,434),molt)>8150,k
for u,v in ((117,266),(285,206)):
    assert pixels_in(dragon["perchMap"],(u-14,v-13,u+14,v+14),honey)>18
done_row("allTwentySix",4)
done_row("allTwentySeven",3)
done_row("allTwentyEight",4)
done_row("allTwentyNine",4)
done_row("allThirty",4)
done_row("allThirtyOne",5)
done_row("allThirtyTwo",5)
done_row("allThirtyThree",5)
done_row("allThirtyFour",5)
done_row("allThirtyFive",5)
done_row("allThirtySix",5)
# Distinct line colors and glints in the cottage. Check the body of each
# drawing, away from controls, arrows and the name of the picture.
skyInk=lambda r,g,b:r>=153 and b>=190 and b>g*1.12
for frame,tint in (("snailSky",amber),("nightMail",skyInk),("aSeaAbove",teal)):
    assert pixels_in(case[frame], (148,80,504,358),tint)>1100,frame
assert pixels_in(case["litSky"],(252,78,442,282),amber)>1130
assert pixels_in(case["skyAtHome"],(220,100,456,208),skyInk)>75
def room_printer(rows):
    seen=[a for a,b,h,d in room_budget(rows) if b]
    assert 30 in seen and seen[-1]==30 and {23,24,25,26,27,28}.issubset(seen),seen
printing=capture(("littleBoots","suspendedSky","twoBoots","aLetterForMe","silverFish","brassRings","shutSatchel","glassSieve"),
                 width=480,route="build/nightprint.txt",index="build/nightprint-points.txt",
                 verify=True,metrics=room_printer)
# A glass bead belongs on the nose, with a dark whisker line on each side.
assert pixels_in(printing["shutSatchel"],(292,149,332,196),lambda r,g,b:g>98 and b>100 and b>r*1.35)>70
for x in (266,331):
    assert pixels_in(printing["shutSatchel"],(x,163,x+32,193),lambda r,g,b:r<135 and g<85)>13
assert pixels_in(printing["littleBoots"],(205,41,544,236),amber)>2800
assert pixels_in(printing["suspendedSky"],(155,58,517,222),amber)>420
for frame in ("twoBoots","aLetterForMe","silverFish"):
    assert pixels_in(printing[frame],(45,65,342,360),teal)>340,frame
assert pixels_in(printing["brassRings"],(406,244,534,350),teal)>100
print("PASS 36 stories, workshop, registration rings, three pictures and a saved dragon sky")
# The very last order and its confirmation used to compete with the
# hint line. Require the selected stop, prices, a real gift and its owner.
assert pixels_in(case["glowFromIris"],(270,128,397,260),amber)>650
assert pixels_in(case["sweetDreams"],(205,105,411,267),lambda r,g,b:r>110 and g>70 and b<120)>800
assert pixels_in(case["buyCordial"],(70,391,301,425),amber)>140
assert pixels_in(case["fiveLines"],(90,283,248,313),cream)>430
assert pixels_in(case["fiveLines"],(315,285,430,310),teal)>300
assert pixels_in(case["fullCompany"],(70,315,552,356),teal)>800
assert pixels_in(case["theCompany"],(173,81,428,198),amber)>255
print("PASS basket, beetle lantern, five stops, company sign, credit, Cancel and 33 complete stories")
for moment in ("fortyThree","mist","oldRecording","heronTailor"):
    assert pixels_in(case[moment],(37,346,599,423),cream)>960,moment
assert pixels_in(case["tallaAtForge"],(273,76,448,111),amber)>140
assert pixels_in(case["torDone"],(37,182,322,223),teal)>300
assert pixels_in(case["torGift"],(40,340,582,429),cream)>1800
# Later visits to Ivi must not inherit the same completion strip.
ivi_strips = []
for name in ("breadCrust", "sixBlankPages"):
    box = (43,420,445,439)
    assert pixels_in(case[name], box, lambda r,g,b: g>182 and b>153 and r<153) > 1090, name
    ivi_strips.append(case[name].crop(box).tobytes())
assert ivi_strips[0] != ivi_strips[1]
for picture in ("paperTree","torHouse"):
    assert pixels_in(case[picture],(220,63,408,236),lambda r,g,b:g>104 and g>r*1.22 and b>70)>480
print("PASS all 28 stories, Tor's answer, paper leaves in preview and on the west window")
assert pixels_in(case["littleWing"],(220,86,403,296),honey)>280
assert pixels_in(case["wetBoots"],(38,338,586,418),cream)>810
print("PASS two perches, sailback rescue, view of the gate, Len's gift and 26 stories")

# The same journey at the lowest internal resolution. The press remains
# readable across the title screen. Its five hooked marks, the hammer stroke
# and the guest's answer are evidence in the world, outside the UI.
def check_halls(frames):
    seen = set()
    triangles = actors = 0
    for row in frames:
        # The title borrows the village even when the last save was indoors.
        area = int(row["render_area"])
        if 19 <= area <= 22:
            seen.add(area)
            assert not int(row["cell_built"]) and not int(row["upload_bytes"])
            triangles = max(triangles, int(row["tris"]))
            actors = max(actors, int(row["actors"]))
    assert seen == {19,20,21,22} and actors>=2 and 1000<triangles<33000, (seen,actors,triangles)
    print("PASS 4 Watch interiors, peak actors and submitted triangles",actors,triangles)

halls=capture(("oneHand","repeatStamp","whichDie","smithFalls","smithSays","twoGuests","imperial",
               "doorway","guestPrint"),width=low_width, route="build/refusal.txt",
               index="build/refusal-points.txt",verify=True,metrics=check_halls)
letters=lambda r,g,b:r<68 and g<72 and b<110
for mid in (111,216,319,424,529):
    assert pixels_in(halls["oneHand"],(mid-33,106,mid+33,164),letters)>370,mid
assert ImageChops.difference(halls["oneHand"],halls["repeatStamp"]).crop((45,99,601,170)).getbbox() is None
assert pixels_in(halls["twoGuests"],(130,213,170,255),teal)>44
assert pixels_in(halls["twoGuests"],(334,376,565,406),teal)>281
assert pixels_in(halls["doorway"],(239,139,401,199),lambda r,g,b:75<r<142 and g<72 and b<98)>1143
assert pixels_in(halls["imperial"],(191,44,444,210),amber)>4105
assert pixels_in(halls["smithSays"],(220,175,416,278),teal)>1200
assert sum(ImageStat.Stat(ImageChops.difference(halls["smithFalls"],halls["smithSays"]).crop((240,0,402,220))).mean)>48
print("PASS five stamped answers, one hammer stroke, two returning shadows and a small refusal")

notes=capture(("firstNotes","easternLead","copiedNote","confirmedHall","leadMap","goalZoom",
               "secondInvitation","inTheBook","oldInvitation","trackedLead","easternCry"),
              width=low_width,route="build/notices.txt",index="build/notices-points.txt",verify=True)
for paper in ("firstNotes","easternLead"):
    assert pixels_in(notes[paper],(47,232,595,324),lambda r,g,b:r>205 and g>190 and b>120)>32000
    assert pixels_in(notes[paper],(47,232,595,324),lambda r,g,b:r<96 and g<82 and b<110)>900
assert pixels_in(notes["leadMap"],(61,180,347,280),teal)>140
assert pixels_in(notes["goalZoom"],(180,150,338,283),teal)>75
assert ImageChops.difference(notes["copiedNote"],notes["confirmedHall"]).crop((45,226,591,390)).getbbox()
# A new lead and a page in the book have different labels. The second
# line of the starbloom hint should contain more than the three-word goal.
def idea_label(name):
    return notes[name].crop((350, 76, 414, 108))
assert ImageChops.difference(idea_label("secondInvitation"), idea_label("inTheBook")).getbbox()
assert not ImageChops.difference(idea_label("oldInvitation"), idea_label("inTheBook")).getbbox()
assert pixels_in(notes["inTheBook"], (302, 326, 560, 351), lambda r,g,b:r<96 and g<82 and b<110) > 100
assert pixels_in(notes["trackedLead"], (370,309,403,338), teal) > 40
assert pixels_in(notes["easternCry"], (354,191,415,222), lambda r,g,b:b>158 and g>145) > 90
print("PASS four notice labels, two invitations, a copied lead, the needle and the new evidence page")

fork=capture(("underPost","directions","lookAgain","myNotes","farmFork","fortPath","twoRoads","arrivedMill"),
             width=480,route="build/signs.txt",index="build/signs-points.txt",verify=True)
pale=lambda r,g,b:r>215 and g>174 and b>120
writing=lambda r,g,b:r>200 and g>153 and b<161
assert pixels_in(fork["farmFork"],(416,184,542,215),pale)>440
assert pixels_in(fork["lookAgain"],(328,101,446,174),pale)>371
assert pixels_in(fork["myNotes"],(327,101,435,132),writing)>161
assert pixels_in(fork["directions"],(42,106,425,209),teal)>810
# While A is offering the inscription, keep Here in place of the distant arrow.
assert pixels_in(fork["arrivedMill"],(525,15,620,47),teal)>138
assert pixels_in(fork["fortPath"],(66,128,362,306),teal)>540
assert pixels_in(fork["twoRoads"],(38,326,529,392),teal)>156
print("PASS painted mill sign, two walked landmarks, first note and the posted road to Last Watch")

brakes=capture(("theCart","redBrake","rightHand","inTheHem","gannetReturn"),
               width=480,route="build/barley.txt",index="build/barley-points.txt",verify=True)
lacquer=lambda r,g,b:r>120 and g<.64*r and b<.49*r
corn=lambda r,g,b:r>180 and g>118 and b<138
assert pixels_in(brakes["theCart"],(145,26,474,239),lacquer)>8200
assert pixels_in(brakes["inTheHem"],(22,15,188,216),lambda r,g,b:g>75 and b>65 and g>r*1.4)>18000
assert pixels_in(brakes["inTheHem"],(22,15,188,216),corn)>3100
for scene,box in (("redBrake",(24,345,245,451)),("rightHand",(401,347,612,449))):
    assert pixels_in(brakes[scene],box,corn)>1670,scene
assert pixels_in(brakes["gannetReturn"],(60,240,350,306),corn)>1180
for scene in ("vicoBox","sixBrakes"):
    assert pixels_in(case[scene],(216,113,394,264),corn)>3800
    assert pixels_in(case[scene],(216,113,394,264),lacquer)>5100
print("PASS red cart, both handle cues, stitched mill, traced Ox road, 29 stories and music box after reload")

def fair_rooms(frames):
    seen=[]
    hits=0
    for area,built,hit,drop in room_budget(frames):
        if built: seen.append(area)
        hits+=hit
        assert not drop
    assert seen==[29] and hits>=1,(seen,hits)

# The side entrance and the weighhouse share a room. Check the clues
# themselves above the text box, including the boot and the tiny hobnail.
market=capture(("brokenWheel","chalkBeetle","heelPrint","theScales","marketStairs","fairPlan",
                "lastBundle","sixLegs","ropeMaker","lampBeetle","twoLamps","pennyWaits","partners"),
               route="build/amber.txt",index="build/amber-points.txt",width=low_width,verify=True,metrics=fair_rooms)
darkink=lambda r,g,b: r<98 and g<71 and b<78
assert pixels_in(market["brokenWheel"], (208,61,449,263), amber)>1300
assert pixels_in(market["chalkBeetle"], (129,57,463,233), cream)>1900
assert pixels_in(market["heelPrint"], (103,84,535,216), darkink)>1300
# Both the pegs and the gap belong to the boot. At a low camera pitch
# the empty counter used to hide the traveler and the entire cloth bundle.
hobnail=lambda r,g,b:r>185 and g>119 and b<118
assert pixels_in(market["heelPrint"],(157,173,190,202),hobnail)>15
assert pixels_in(market["heelPrint"],(246,150,279,179),hobnail)>25
assert pixels_in(market["lastBundle"],(235,239,297,308),lambda r,g,b:r>202 and g>143 and b<120)>480
assert pixels_in(market["marketStairs"],(41,172,614,388),amber)>1480
assert pixels_in(market["fairPlan"],(65,184,323,270),lambda r,g,b:g>98 and b>118 and r<76)>9100
assert pixels_in(market["sixLegs"], (159,94,485,225),darkink)>1350
assert pixels_in(market["lampBeetle"],(157,113,425,287), amber)>2600
assert pixels_in(market["twoLamps"],(163,166,290,337), amber)>290
assert pixels_in(market["pennyWaits"],(382,58,618,91),amber)>233
print("PASS gear, two road marks, canal chart, ruler, beetle, escort and one shared hall mesh")

# Match a pair of separate colored paths as well as a mono print receipt.
# A solved second path must actually light up, even at reduced resolution.
def bough_transfer(frames):
    rows = list(frames)
    assert all(0 < int(row['terrain_tex_kib']) <= 4096 for row in rows)
    assert max(int(row['upload_bytes']) for row in rows) <= 131072
    assert sum(int(row['gate_pieces']) for row in rows) == 3 * 129
    assert sum(int(row['map_built']) for row in rows) == 3
    assert sum(int(row['map_evicted']) for row in rows) == 1
    assert not any(int(row['gate_fallback']) or int(row['gate_cancel']) for row in rows)


lines = capture(("glassHint","glassLine","ourKnock","falseReceipt","twoCircuits","unbroken",
                 "firstCall","answered","copperWire","silkDoor","branchMap"),
                width=low_width, route="build/knock.txt", index="build/knock-points.txt", verify=True, metrics=bough_transfer)
for mark in (amber,teal):
    connected = pixels_in(lines["unbroken"], (80,100,554,338), mark)
    broken = pixels_in(lines["twoCircuits"], (80,100,554,338), mark)
    assert connected > 5000 and connected > broken + 3000
assert pixels_in(lines["glassLine"],(161,144,493,320),amber) > 4350
assert pixels_in(lines["glassHint"],(161,144,493,320),amber) < 3750
assert pixels_in(lines["falseReceipt"],(180,270,457,336),cream)>8000
for caption in ("answered","copperWire"):
    assert pixels_in(lines[caption],(49,345,590,427),cream)>2200, caption
assert pixels_in(lines["silkDoor"],(0,75,640,217),teal)>3600
print("PASS Bellbough outbound and return circuits, stamped answer, call, coil and ribbons")

# The Work page shares the board with leads. At the smallest render width
# every row, its pay and the paper slip must still read.
def light_board(frames):
    rows = list(frames)
    assert max(int(row['upload_bytes']) for row in rows) <= 131072
    assert not any(int(row['gate_fallback']) or int(row['gate_cancel']) for row in rows)

work = capture(("workPage","giveBack","goodLook","walkHome","payDay","thankYou","newSlips"),
               width=low_width, route="build/bounties.txt", index="build/bounties-points.txt",
               verify=True, metrics=light_board)
ink = lambda r,g,b: r<96 and g<82 and b<110
for page in ("workPage","payDay","thankYou","newSlips"):
    for row in range(5):
        y = 76+31*row
        assert pixels_in(work[page],(536,y,592,y+29),amber)>90, (page,row)
    assert pixels_in(work[page],(50,240,594,327),ink)>900, page
for row in range(4):
    assert pixels_in(work["payDay"],(51,78+31*row,76,103+31*row),teal)>60, row
assert ImageChops.difference(work["workPage"],work["giveBack"]).crop((45,330,595,455)).getbbox()
assert pixels_in(work["goodLook"],(189,380,451,389),amber)>300
assert pixels_in(work["walkHome"],(170,330,300,440),cream)>400
wolf = capture(("wolfSlip","ashWolf","offItGoes","wolfThanks"), width=low_width,
               route="build/wolfpack.txt", index="build/wolfpack-points.txt", verify=True,
               metrics=light_board)
grey = lambda r,g,b: 90<r<215 and abs(r-g)<22 and abs(g-b)<34
assert pixels_in(wolf["ashWolf"],(160,60,460,280),grey)>5000
assert pixels_in(wolf["offItGoes"],(180,60,420,240),grey)>2500
print(f"PASS five work slips, pay and paper at {low_width}, a visible goose and two ash wolves")

# Outdoors nothing larger than one 128 KiB slice. The hall itself is one mesh,
# built once at its door and kept, inside the 512 KiB a single room may use.
def hold_budget(frames):
    rows = list(frames)
    built = [int(r['room_bytes']) for r in rows if int(r['room_built'])]
    assert len(built)==1 and 0<built[0]<=512*1024, built
    assert all(int(r['upload_bytes']) <= 131072 for r in rows if not int(r['room_built']))
    assert not any(int(r['gate_fallback']) or int(r['gate_cancel']) for r in rows)

# Owlhold. Lit posts, dark posts and the blue reply have to read at 320.
hold = capture(("nearRoad","nearGold","longRoad","longGold","darkWindow","blueAnswer","blueBlink",
                "lampCut","blueSock","wolfSits"), width=low_width, route="build/owlhold.txt",
               index="build/owlhold-points.txt", verify=True, metrics=hold_budget)
for dark, bright in (("nearRoad","nearGold"),("longRoad","longGold")):
    a, b = (pixels_in(hold[k],(74,98,566,324),amber) for k in (dark,bright))
    assert b > a + 5000, (dark,a,b)
night = lambda r,g,b: b>62 and b>r+24 and b>g+16
assert pixels_in(hold["darkWindow"],(180,60,560,250),night)>9000
answer = lambda r,g,b: b>215 and 130<g<240 and r<190
reply = pixels_in(hold["blueBlink"],(190,200,300,300),answer)
assert reply>80 and reply>pixels_in(hold["blueAnswer"],(190,200,300,300),answer)
plate = print_at(22)
delta = ImageChops.difference(plate,hold["lampCut"].crop((47,95,215,287)))
assert max(ImageStat.Stat(delta).mean) < 2.1
assert pixels_in(hold["blueSock"],(40,200,200,300),lambda r,g,b:b>120 and b>r+50)>300
lilac = lambda r,g,b: b>r+8 and b>90 and abs(r-g)<26
assert pixels_in(hold["wolfSits"],(130,220,560,470),lilac)>9000
print("PASS three road maps, night window, blue reply, the last print, one sock and Dumpling")

# The March is brought in a slice at a time while the traveler is still inside
# Owlhold, so its door opens at once and nothing is sent while walking there.
def march_budget(frames):
    rows = list(frames)
    assert sum(int(r['area'])==33 for r in rows) > 1500
    for n, r in enumerate(rows):
        if int(r['area'])==33:
            assert not int(r['upload_bytes']), (n,r['upload_bytes'])
            assert int(r['tris']) < 45000, (n,r['tris'])
        assert int(r['tris']) < 64000, (n,r['tris'])
        assert not int(r['gate_cancel'])

march = capture(("marchFirst","rowBoard","rowLast","ropeStar","tooHigh","blinkSlate","slateStar",
                 "understood","notThatOne","boatsLow","boatStair","greatBell","bellCut","cupGlow",
                 "nineteenCups","sedge"), width=low_width, route="build/march.txt",
                index="build/march-points.txt", verify=True, metrics=march_budget)
sea = lambda r,g,b: g>r+30 and b>r+30 and g>70
assert pixels_in(march["marchFirst"],(0,180,640,400),sea)>14000
# Each deck that is home shows a tick and teal pegs as well as its height.
pegs = lambda r,g,b: g>205 and b>180 and r<160
home = lambda k: pixels_in(march[k],(52,100,588,250),pegs)
assert home("rowBoard")<60 and home("rowLast")>home("rowBoard")+120, (home("rowBoard"),home("rowLast"))
hint = lambda r,g,b: r>230 and 110<g<180 and b<140
assert pixels_in(march["ropeStar"],(320,275,440,315),hint)>pixels_in(march["rowBoard"],(320,275,440,315),hint)+50
assert pixels_in(march["tooHigh"],(60,336,580,366),hint)>500
# Her marks, my marks and the five rows are all readable at half resolution.
blue = lambda r,g,b: b>225 and g>190 and r<215
assert pixels_in(march["blinkSlate"],(150,112,312,152),blue)>500
assert pixels_in(march["blinkSlate"],(60,200,170,345),lambda r,g,b:b>220 and g>190 and r<190)>1200
assert pixels_in(march["blinkSlate"],(360,200,455,345),amber)>1000
# Y shows her message again from the first blink. The star belongs to Story alone.
assert pixels_in(march["slateStar"],(150,112,312,152),blue)<pixels_in(march["blinkSlate"],(150,112,312,152),blue)-100
assert pixels_in(march["slateStar"],(550,196,584,230),hint)==0
assert pixels_in(march["notThatOne"],(420,112,588,152),hint)>150
assert pixels_in(march["understood"],(60,350,580,376),teal)>400
bronze = lambda r,g,b: g>r+34 and g>b+8 and g>90
assert pixels_in(march["greatBell"],(180,120,460,400),bronze)>9000
delta = ImageChops.difference(print_at(23),march["bellCut"].crop((47,95,215,287)))
assert max(ImageStat.Stat(delta).mean) < 2.1
assert pixels_in(march["cupGlow"],(270,296,296,317),lambda r,g,b:min(r,g,b)>140)>50
print("PASS the March, three boards, five signals, a great bell, its print and a cup after dark")

# The title page: a finished traveler on the overlook, two empty slots, the
# ledger and the question before an erase. The seed is a copy in a folder of
# its own, and nothing pressed here may change it.
def title(folder, *presses):
    rows = ["0 0 0 0 0 0\n"]*48
    for bits in presses:
        rows += [f"0 0 {bits} {bits} 0 0\n"] + ["0 0 0 0 0 0\n"]*47
    with tempfile.TemporaryDirectory() as d:
        trace = Path(d)/"title.txt"
        trace.write_text("".join(rows))
        count = len(rows)//2
        cmd = ["build/crown", "--hidden", "--bench", f"{d}/run.csv", "--width", "480", "--trace",
               str(trace), "--frames", str(count), "--snap", str(count-1), f"{d}/end.bmp"]
        if folder:
            cmd += ["--seed", folder]
        subprocess.run(cmd, check=True, env=dict(os.environ, SDL_VIDEODRIVER="offscreen",
                                                 SDL_AUDIODRIVER="dummy"))
        rows = list(csv.DictReader(open(f"{d}/run.csv")))
        assert max(int(r["tris"]) for r in rows) < 60000
        return Image.open(f"{d}/end.bmp").convert("RGB")


with tempfile.TemporaryDirectory() as folder:
    save = Path(folder)/"dawn-0-0.save"
    save.write_bytes(bytes.fromhex(Path("tests/fixtures/odyssey-074.hex").read_text()))
    before = save.read_bytes()
    A_KEY, DOWN_KEY, X_KEY, Y_KEY = 1, 512, 4, 8
    empty, shelf = title(None), title(folder)
    ledger, question = title(folder, Y_KEY), title(folder, X_KEY)
    # A tap on the last answer must do nothing. It has to be held.
    tapped = title(folder, X_KEY, DOWN_KEY, A_KEY)
    assert sorted(p.name for p in Path(folder).iterdir()) == ["dawn-0-0.save"]
    assert save.read_bytes() == before

gold = lambda r, g, b: r > 225 and 180 < g < 235 and b < 165
mint = lambda r, g, b: r < 150 and g > 200 and 170 < b < 235
def tally(im, box, test):
    data = im.crop(box).tobytes()
    return sum(test(*data[i:i+3]) for i in range(0, len(data), 3))
for page in (empty, shelf, question):
    assert tally(page, (80, 60, 560, 118), lambda r, g, b: r > 235 and g > 215 and 150 < b < 200) > 5000
# The numbers stay in their own column even on a new card. Also check
# the slot on the actual erase confirmation before holding A.
light_ink = lambda r, g, b: r > 212 and g > 175 and b > 76
for page in (empty, shelf):
    for y in (170, 224, 278):
        assert tally(page, (36, y, 53, y + 23), light_ink) > 30
assert tally(question, (285, 169, 339, 190), light_ink) > 150
# Hours end the second line. Skip the number column and the full
# "Nobody here yet" on an empty card, which has no time.
hours = (266, 182, 354, 204)
assert tally(shelf, hours, mint) > 120 > 5 > tally(empty, hours, mint)
# The traveler stands clear of the cards.
assert ImageStat.Stat(ImageChops.difference(shelf, empty).crop((384, 180, 620, 410))).mean[1] > 12
# Twelve lines, each with a figure on the right.
assert all(tally(ledger, (230, 60+28*i, 330, 84+28*i), mint) > 45 for i in range(12))
# Keeping the traveler is the answer already chosen.
assert tally(question, (55, 265, 230, 290), gold) > 350 > 60 > tally(question, (55, 308, 230, 330), gold)
assert tally(tapped, (55, 308, 230, 330), gold) > 350
print("PASS title page, a traveler with their hours, twelve ledger lines and a safe first answer")

# The lamp road. Prints have to read as ground and as drawings at 320, and an
# animal has to be in the glass when the glass says it is there.
road = capture(("lampNotice","owlLens","whoStood","whichWay","mothLens","stillWet","birdOnTop",
                "birdLens","wayHome","lowLamp","otterLens","firstHushfin","fishLens","firstEel",
                "pollardsPot","redStepFish","sashFront","sashBack","ottersCut"), width=low_width,
               route="build/footprints.txt", index="build/footprints-points.txt", verify=True,
               metrics=march_budget)
gold = lambda r,g,b: r>220 and 170<g<235 and b<140
paper = lambda r,g,b: r>228 and g>205 and 150<b<200
earth = lambda r,g,b: r<115 and g<85 and b<75 and r>g
wet = lambda r,g,b: b>95 and b>r+35 and g<120
for page in ("whoStood","stillWet","birdOnTop"):
    assert pixels_in(road[page],(46,280,588,360),paper)>16000, page
assert pixels_in(road["whoStood"],(50,60,265,275),lambda r,g,b:70<r<125 and 45<g<85 and b<65)>2600
assert pixels_in(road["stillWet"],(50,60,265,275),wet)>5000
assert pixels_in(road["birdOnTop"],(50,60,265,275),lambda r,g,b:b>r+20 and r<60 and b<110)>500
assert pixels_in(road["wayHome"],(200,60,265,275),gold)>200
assert pixels_in(road["owlLens"],(260,130,380,300),lambda r,g,b:r>235 and g>225 and b<190)>700
# It rains in the wood at this hour, so the wings are a shade under what they are in the dry
assert pixels_in(road["mothLens"],(240,190,410,330),lambda r,g,b:r>215 and g>190 and b>120)>1700
assert pixels_in(road["birdLens"],(260,100,370,350),lambda r,g,b:r>200 and 110<g<170 and 90<b<150)>300
assert pixels_in(road["otterLens"],(180,120,440,360),lambda r,g,b:55<r<135 and 30<g<90 and b<75)>4500
assert pixels_in(road["fishLens"],(200,180,440,360),lambda r,g,b:r>150 and g>170 and b>180)>700
assert pixels_in(road["firstHushfin"],(200,140,440,260),lambda r,g,b:r>175 and g>190 and b>195)>1000
# Olive and gold, since the fish were drawn again. Nothing else in this frame is both
assert pixels_in(road["firstEel"],(180,120,400,240),lambda r,g,b:r>b+30 and g>b+30 and b<115)>1900
assert pixels_in(road["sashFront"],(60,150,235,400),lambda r,g,b:r>230 and 120<g<200 and b<100)>350
assert pixels_in(road["sashBack"],(60,150,235,400),lambda r,g,b:r>240 and g>190 and b<150)>700
delta = ImageChops.difference(print_at(24),road["ottersCut"].crop((47,95,215,287)))
assert max(ImageStat.Stat(delta).mean) < 2.1
print("PASS five readable prints, five animals in the glass, two catches, the sash and the otter print")

def warden_budget(frames):
    rows = list(frames)
    assert sum(int(r['area'])==31 for r in rows) > 3000
    assert all(int(r['tris']) < 64000 for r in rows)
warden = capture(("wardenWork","kevinWalks","kevinThanks","owlPays","eastWolf"), width=low_width,
                 route="build/wardens.txt", index="build/wardens-points.txt", verify=True,
                 metrics=warden_budget)
for page in ("wardenWork","owlPays","kevinThanks"):
    for row in range(5):
        y = 76+31*row
        assert pixels_in(warden[page],(536,y,592,y+29),amber)>90, (page,row)
for row in (1,2,3):
    assert pixels_in(warden["owlPays"],(51,78+31*row,76,103+31*row),teal)>45, row
assert pixels_in(warden["kevinWalks"],(335,160,395,250),lambda r,g,b:r>120 and r>b+25)>700
assert pixels_in(warden["eastWolf"],(160,120,460,320),grey)>4000
print("PASS the wardens' board, Kevin on the road and two ash wolves in the ferns")

# Under the March. The hall, three panels, two animals, both prints, and a coat
# with a boat on its back. Nothing is sent to the card while anybody walks here.
def choir_budget(frames):
    rows = list(frames)
    inside = [r for r in rows if int(r['area']) in (34,35)]
    assert len(inside) > 2500
    assert sum(int(r['upload_bytes'])>0 for r in inside) <= 2
    assert max(int(r['tris']) for r in inside) < 45000
    assert all(int(r['tris']) < 64000 for r in rows)
CHECK = []
def least(view, name, box, test, count):
    n = pixels_in(view[name], box, test)
    CHECK.append((name, n, count))
    assert n > count, (name, n, count)
choir = capture(("choirFirst","firstRaft","riverWarden","softBop","fiveBells","waterLight","bothAreKind",
                 "paneLens","snailLens","smallProudBell","coatFront","coatBack","sleeperCut","keeperCut"),
                width=low_width, route="build/keeper.txt", index="build/keeper-points.txt", verify=True,
                metrics=choir_budget)
moss = lambda r,g,b: g>r+12 and g>b+8 and 70<g<190
ferry = lambda r,g,b: r>210 and 140<g<200 and b<90
least(choir,"riverWarden",(220,120,400,420),moss,1500)
least(choir,"softBop",(200,120,440,360),moss,1500)
for name in ("fiveBells","waterLight","bothAreKind"):
    least(choir,name,(20,10,620,470),cream,2500)
    least(choir,name,(20,10,620,470),amber,900)
least(choir,"paneLens",(160,120,420,460),lambda r,g,b:r>200 and 90<g<190 and 80<b<190,300)
least(choir,"snailLens",(270,150,370,420),lambda r,g,b:r>190 and g>150 and b<180 and r>b+25,900)
least(choir,"coatBack",(60,150,235,400),ferry,2500)
least(choir,"coatFront",(60,150,235,400),lambda r,g,b:b>r+50 and g>r+50,2500)
for name, i in (("sleeperCut",26),("keeperCut",25)):
    delta = ImageChops.difference(print_at(i),choir[name].crop((47,95,215,287)))
    assert max(ImageStat.Stat(delta).mean) < 2.1, name
print("PASS the drowned choir, three panels, a very large listener, two animals and both prints")

crypt = capture(("lowDoor","safeLamp","sentinelSwing","wispSpark","anchorSwing","stoodDown","cryptMap"),
                width=low_width, route="build/lowcrypt.txt", index="build/lowcrypt-points.txt", verify=True,
                metrics=choir_budget)
warning = lambda r,g,b: r>225 and 95<g<175 and b<115
least(crypt,"lowDoor",(220,140,350,190),lambda r,g,b:r>190 and g<110 and b<100,900)
least(crypt,"safeLamp",(160,300,420,330),amber,60)
least(crypt,"safeLamp",(200,120,640,480),lambda r,g,b:r>b+14 and 90<r<170,20000)
for name in ("sentinelSwing","wispSpark","anchorSwing"):
    least(crypt,name,(0,190,640,480),warning,1200)
least(crypt,"cryptMap",(40,40,300,430),lambda r,g,b:abs(r-90)<9 and abs(g-104)<9 and abs(b-132)<9,14000)
print("PASS the low crypt, its sign, its safe side and three warnings nobody can miss")

def briar_budget(frames):
    rows = list(frames)
    inside = [r for r in rows if int(r['area'])==36]
    assert len(inside) > 2500
    assert all(int(r['tris']) < 40000 for r in inside)
    assert sum(int(r['upload_bytes'])>0 for r in inside) <= 2
def warning_flag(view, name, x, side):
    def cloth(r, g, b):
        return r > 225 and 178 < g < 225 and 78 < b < 130

    def ink(r, g, b):
        return r < 38 and g < 45 and b < 70

    # The point, the field and both strokes. A flat yellow patch fails.
    tip = x + side * 15
    least(view, name, (tip - 2, 236, tip + 3, 245), cloth, 31)
    least(view, name, (x - 11, 228, x + 12, 253), cloth, 440)
    least(view, name, (x - 2, 231, x + 3, 242), ink, 45)
    least(view, name, (x - 2, 245, x + 3, 250), ink, 19)
    least(view, name, (x - 2, 242, x + 3, 245), cloth, 9)


briar = capture(("frozenTub","sevenStones","onTheIce","redSign","lampPost","frogStone","rakeSwing","slowPuff",
                 "bigArms","fromTheLeft","inRoses","briarMap"),
                width=low_width, route="build/briar.txt", index="build/briar-points.txt", verify=True,
                metrics=briar_budget)
ice = lambda r,g,b: b>150 and b>r+14 and g>120
leaves = lambda r,g,b: g>r+14 and g>b
warning_flag(briar, "fromTheLeft", 29, -1)
least(briar,"redSign",(150,100,360,190),lambda r,g,b:r>100 and r>g+45 and r>b+45,1500)
least(briar,"sevenStones",(0,300,260,480),ice,2500)
least(briar,"onTheIce",(90,200,400,480),ice,9000)
least(briar,"frogStone",(120,200,480,440),ice,1200)
least(briar,"lampPost",(180,120,480,340),amber,60)
least(briar,"inRoses",(120,180,500,430),leaves,9000)
for name in ("rakeSwing","slowPuff","bigArms"):
    least(briar,name,(0,150,640,480),lambda r,g,b:r>140 and 60<g<190 and b<130 and r>g+25,900)
least(briar,"briarMap",(30,40,300,440),lambda r,g,b:abs(r-52)<9 and abs(g-96)<9 and abs(b-74)<9,9000)
print("PASS Frost, a red sign, a safe lamp, three warnings and a hedge in roses")

def thorn_budget(frames):
    rows = list(frames)
    for area, enough in ((37,2000),(38,700)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside)
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 2
thorn = capture(("wildMap","thistle","rattleRun","twoPuffs","longRake","threeTicks","thornCourt","kingRuns","crownDown","kingWaiting","beforeWord","kingFlowers","afterWord","roseArch"),
                width=low_width, route="build/thorncourt.txt", index="build/thorncourt-points.txt", verify=True,
                metrics=thorn_budget)
# The same page and notes change together. No sleeping king before the word.
for name, index in (("kingWaiting",camp_lamp), ("beforeWord",camp_lamp),
                    ("kingFlowers",29), ("afterWord",29)):
    painted = thorn[name].crop((47,95,215,287))
    assert max(ImageStat.Stat(ImageChops.difference(painted,print_at(index))).mean) < 2.1, name
assert min(ImageStat.Stat(ImageChops.difference(print_at(29), print_at(camp_lamp))).mean) > 12
least(thorn,"thistle",(200,40,380,290),lambda r,g,b:b>r+20 and b>g+50,2500)
least(thorn,"thistle",(260,50,380,130),lambda r,g,b:r>170 and g>130 and b<140,800)
least(thorn,"rattleRun",(80,90,240,300),lambda r,g,b:r>g+18 and r>b+25 and r<150,7000)
least(thorn,"twoPuffs",(210,120,400,220),lambda r,g,b:b>r+40 and b>100,4500)
for name in ("rattleRun","twoPuffs","longRake","kingRuns"):
    least(thorn,name,(0,150,640,480),lambda r,g,b:r>140 and 60<g<190 and b<130 and r>g+25,1100)
least(thorn,"thornCourt",(30,300,520,330),lambda r,g,b:r>150 and g>110 and b<100,120)
least(thorn,"crownDown",(280,60,360,120),amber,150)
# Bark from the shoulders to the roots, and a beard. He used to look like a broom.
least(thorn,"crownDown",(230,80,420,300),lambda r,g,b:50<r<190 and r>g+8 and g>b+4,9000)
least(thorn,"crownDown",(275,130,320,180),lambda r,g,b:r>140 and abs(r-g)<24 and b>r-60,500)
least(thorn,"roseArch",(90,40,500,290),leaves,22000)
least(thorn,"roseArch",(90,40,500,290),lambda r,g,b:r>150 and r>g+30 and r>b+20,3500)
least(thorn,"threeTicks",(0,80,220,190),lambda r,g,b:b>140 and b>r+30,300)
least(thorn,"threeTicks",(100,140,160,180),lambda r,g,b:r<60 and g<60 and b<70,550)
# The plan stops before the words begin.
assert pixels_in(thorn["wildMap"],(343,95,360,280),lambda r,g,b:abs(r-0x73)<9 and abs(g-0x83)<9 and abs(b-0x94)<9)==0
print("PASS a rival, three hunts, four warnings, a tired king and his roses")

# The inn before and after. Fire, paint, a full house, the line and the lid.
def inn_budget(frames):
    rows = list(frames)
    for area, enough in ((39,1200),(40,400)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside)
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 2
inn = capture(("forSale","dustyRoom","areYouSure","ledger","firstGuest","fullHouse","cellarLine","lidThrow","hettiesTag","partedCurtains","copperLid","ourInn","innOnMap",
               "frostNotes","briarNotes","woodNotes","innMemory","innNotes","potNotes",
               "justTheKeys","packedRepairs","whichJob","workOutside","sixPerDay","lateGarden"),
                width=low_width, route="build/roadhouse.txt", index="build/roadhouse-points.txt", verify=True,
                metrics=inn_budget)
# This innkeeper finished the three hunts but never spoke to the king.
for i, name in ((27,"frostNotes"), (28,"briarNotes"), (camp_lamp,"woodNotes"),
                (30,"innNotes"), (31,"potNotes")):
    delta = ImageChops.difference(print_at(i), inn[name].crop((47,95,215,287)))
    assert max(ImageStat.Stat(delta).mean) < 2.1, name
    least(inn,name,(480,26,568,56),amber,300)
    least(inn,name,(53,309,591,362),teal,1000)
assert inn["innNotes"].crop((47,95,215,287)).tobytes() == inn["innMemory"].crop((47,95,215,287)).tobytes()
assert pixels_in(inn["innMemory"],(480,26,568,56),amber)<5
shutter = lambda r,g,b:b>r+60 and b>g+25 and b>110
# Before the repair the blue curtain used to cover almost this entire
# rectangle. Check the actual cloak too, then the open hoop and label.
assert pixels_in(inn["partedCurtains"],(140,106,490,382),shutter)<8000
least(inn,"partedCurtains",(212,161,354,354),lambda r,g,b:r>133 and r>g+70 and r>b+38,1800)
least(inn,"hettiesTag",(260,134,389,196),lambda r,g,b:r<60 and g<42 and b<44,2100)
least(inn,"hettiesTag",(245,180,347,280),lambda r,g,b:r>165 and g>143 and b<194 and r>b+41,900)
least(inn,"ourInn",(160,60,460,320),shutter,2500)
assert pixels_in(inn["forSale"],(240,60,560,300),shutter)<300
least(inn,"dustyRoom",(0,140,210,240),lambda r,g,b:abs(r-g)<18 and abs(g-b)<22 and 90<r<190,3000)
least(inn,"fullHouse",(20,150,250,240),shutter,3500)
least(inn,"cellarLine",(0,290,640,330),lambda r,g,b:r>200 and g>150 and b<150,450)
least(inn,"lidThrow",(230,120,400,300),lambda r,g,b:r>120 and r>g+45 and g>b+10,6000)
least(inn,"lidThrow",(0,290,330,480),lambda r,g,b:r>150 and 60<g<130 and b<90,1500)
least(inn,"areYouSure",(60,385,310,430),lambda r,g,b:abs(r-0x33)<12 and abs(g-0x64)<12 and abs(b-0x68)<12,4000)
least(inn,"ledger",(48,248,592,282),lambda r,g,b:abs(r-0x33)<12 and abs(g-0x64)<12 and abs(b-0x68)<12,9000)
print("PASS an inn for sale, an inn with a fire in it, and one flying lid")

# A warm town, a mine that breathes and somewhere with a red sign on it.
def ember_budget(frames):
    rows = list(frames)
    for area, enough in ((41,900),(42,900),(43,900)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside)
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 6
ember = capture(("warmDoor","emberfall","bellows","forgeLit","standingBridge","twoCarts","levelBridge","breathingWall",
                 "slowPull","tooth","extraStool","nubsSign","workLine","clinkerRoll","clinkerCold","colossus","bigSitDown",
                 "outByTheLamp","backToSit"),
                width=low_width, route="build/emberfall.txt", index="build/emberfall-points.txt", verify=True,
                metrics=ember_budget)
fire = lambda r,g,b:r>150 and 80<g<150 and b<80 and r>g+45
least(ember,"warmDoor",(240,130,390,230),fire,2500) # No tree in the way of it
rose = lambda r,g,b:r>185 and r>g+55 and g>70 and b<g+15
least(ember,"breathingWall",(150,60,400,260),rose,9000)
sore = lambda r,g,b:r>190 and g<110 and b<95
least(ember,"breathingWall",(150,90,390,260),sore,5000)
assert pixels_in(ember["tooth"],(150,90,390,260),sore)<900
picked = lambda r,g,b:abs(r-0x33)<12 and abs(g-0x64)<12 and abs(b-0x68)<12
least(ember,"bellows",(48,238,220,322),picked,7000)
least(ember,"twoCarts",(272,250,368,322),picked,2500)
least(ember,"workLine",(0,310,640,330),lambda r,g,b:r>200 and g>190 and b<170,900)
least(ember,"clinkerRoll",(0,240,420,480),lambda r,g,b:r>220 and 110<g<200 and b<120,1500)
least(ember,"colossus",(260,60,480,290),lambda r,g,b:b>150 and b>r+10,5000)
least(ember,"nubsSign",(350,150,430,235),lambda r,g,b:r>190 and g<110 and b<100,2000)
print("PASS a door in the snow, a splinter, a level bridge and a machine that has stopped")

# A town in slippers, a lake with its lamps on, one gold eye and some lost dark.
def deep_budget(frames):
    rows = list(frames)
    for area, enough in ((44,1500),(45,700),(46,900)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside)
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 6, area
deep = capture(("knittedLid","hushwater","quietPans","darkLake","firstGlow","lakePatch","blueLake","letterRack","thePillow","lowSong",
                "goldEye","newGap","letterFortyTwo","smallSign","unlitLine","dimlingHop","snufferPuff","bigDim","smallDim","darkNiche",
                "wholeRim","lastGlimmer","stillLit","oneSpark","darkAtLast"),
               width=low_width, route="build/underdeep.txt", index="build/underdeep-points.txt", verify=True,
               metrics=deep_budget)
aqua = lambda r,g,b:g>150 and b>140 and g>r+35
least(deep,"blueLake",(190,250,560,300),aqua,600) # Awake
assert pixels_in(deep["darkLake"],(190,225,560,300),aqua)<300 # And dozing
gold = lambda r,g,b:r>200 and 160<g<235 and b<130
least(deep,"goldEye",(0,60,640,220),gold,20000)
assert pixels_in(deep["lowSong"],(0,80,640,220),gold)<900 # Shut
least(deep,"firstGlow",(60,300,600,470),lambda r,g,b:r>g and g>b-8 and r>125,12000) # Warm light on a cold floor
least(deep,"quietPans",(28,92,216,330),lambda r,g,b:abs(r-0x23)<14 and abs(g-0x2b)<14 and abs(b-0x52)<14,20000)
least(deep,"unlitLine",(0,310,640,330),lambda r,g,b:r>200 and g>180 and b<170,900)
least(deep,"bigDim",(150,60,440,320),lambda r,g,b:b>140 and b>g+40 and r>80,9000)
least(deep,"smallSign",(185,220,250,280),lambda r,g,b:r>120 and r>g+55 and r>b+55,500)
least(deep,"smallDim",(300,150,640,330),lambda r,g,b:b>120 and b>g+40,700)
least(deep,"letterRack",(230,150,470,300),lambda r,g,b:r>215 and g>200 and b>170,3000)
# Same crystal from two sides of the former blink cycle and the last
# active beat. A dark crystal while enemies are still vulnerable is a
# false warning even if each individual frame repeats perfectly.
lit_crystal = lambda r,g,b: g > 170 and b > 155 and g > r + 20
near_stones = (209, 192, 359, 327)
for name in ("wholeRim", "lastGlimmer", "stillLit", "oneSpark"):
    least(deep, name, near_stones, lit_crystal, 1700)
assert pixels_in(deep["darkAtLast"], near_stones, lit_crystal) < 70
print("PASS Unlit Rooms, light through the last beat and darkness at rest")
print("PASS quiet pans, a blue lake, one gold eye and a shadow the size of a cushion")

# A beach made of old window, the sea in both of its places, and one small chair.
def coast_budget(frames):
    rows = list(frames)
    for area, enough in ((47,1800),(48,500),(49,450),(50,1200)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside)
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 6, area
coast = capture(("glassCoast","marram","patientGull","lowTide","doorRaft","kingsRest","observatory","turnedMirror","sixChairs","beachCoatBack",
                 "lookSign","lookLine","bottlerSkid","mirrorProud","calmMirror",
                 "theBlueFlag","sunnyPerch","dragonByTheSea","threeThings",
                 "learnStill","learnBrave","learnKind","returnCoin","wiseRock"),
                width=low_width, route="build/glasscoast.txt", index="build/glasscoast-points.txt", verify=True,
                metrics=coast_budget)
sea = lambda r,g,b:b>r+35 and g>r+20 and b>90
least(coast,"doorRaft",(0,220,640,360),sea,30000) # In
assert pixels_in(coast["lowTide"],(0,250,640,330),sea)<14000 # And out
least(coast,"kingsRest",(200,60,440,130),lambda r,g,b:r<100 and b>r and g<r,3000) # Something round, over the towers
least(coast,"patientGull",(100,230,260,330),lambda r,g,b:min(r,g,b)>175,700)
beam = lambda r,g,b:r>210 and g>195 and b<190
least(coast,"observatory",(0,200,640,300),beam,1200)
least(coast,"turnedMirror",(0,200,640,300),beam,1200)
paint = lambda r,g,b:abs(r-0x29)<20 and abs(g-0x4b)<22 and abs(b-0x78)<26
least(coast,"sixChairs",(190,100,440,280),paint,8000)
assert pixels_in(coast["observatory"],(500,120,640,280),paint)<200 # Not until the light's on it
least(coast,"beachCoatBack",(60,60,260,340),lambda r,g,b:g>r+50 and b>r+40 and g>130,6000)
least(coast,"lookSign",(80,200,220,300),lambda r,g,b:r>100 and r>g+45 and r>b+45,2500)
least(coast,"lookLine",(0,320,640,360),lambda r,g,b:r>190 and g>150 and b<160,1500)
least(coast,"bottlerSkid",(280,180,400,270),lambda r,g,b:g>r+25 and g>b+10,800)
frame = lambda r,g,b:r>150 and g>r*.6 and b<r*.65
least(coast,"mirrorProud",(200,40,440,300),frame,5000)
least(coast,"calmMirror",(200,90,400,330),frame,2500)
print("PASS two tides, one patient gull, six chairs and a mirror who's feeling better")

# Friends can lead to someone you haven't met. Check each change of
# directions, then the signs in the same controller journeys.
hare_story = capture(("empty","aFeatherFirst","aBrushFirst","aHouseFirst","onMyWayToAndarna",
                      "coastRoadClosed","whoIsReed","oneForLen","sameBank",
                      "longEars","collar","reed","named","beacon","reedNotes","backAtBurrow"),
                     width=low_width, route="build/lamp.txt", index="build/lamp-points.txt", verify=True)
pet_action = lambda r,g,b:g>180 and b>145 and r<149
pet_title = lambda r,g,b:r>204 and g>167 and b<155
# Before the key, these were three indistinguishable rooms.
least(hare_story, "aFeatherFirst", (131,216,191,317),
      lambda r,g,b:b>117 and r<79 and b>g+32, 740)
least(hare_story, "aBrushFirst", (104,257,202,307), pet_title, 851)
least(hare_story, "aHouseFirst", (69,225,202,339),
      lambda r,g,b:r>142 and g<79 and b<90, 4073)
for name in ("aFeatherFirst", "aBrushFirst", "aHouseFirst"):
    least(hare_story, name, (306,291,585,336), pet_title, 704)
    least(hare_story, name, (304,358,528,389), pet_action, 308)
least(hare_story, "onMyWayToAndarna", (37,147,178,196), pet_title, 310)
for name in ("empty","whoIsReed","oneForLen","sameBank"):
    least(hare_story, name, (67,175,220,333), lambda r,g,b:r>205 and g>157 and b>105 and r>b+27, 4650)
    least(hare_story, name, (401,134,518,165), pet_title, 164)
    least(hare_story, name, (304,358,498,395), pet_action, 310)
path_notes = [hare_story[n].crop((304,182,593,278)).tobytes() for n in ("empty","oneForLen","sameBank")]
assert len(set(path_notes)) == 3
least(hare_story, "longEars", (310,169,362,215), lambda r,g,b:r>200 and g>135 and b<125, 23)
least(hare_story, "collar", (319,219,352,238), pet_title, 83)
least(hare_story, "collar", (300,343,379,379), lambda r,g,b:80<r<153 and r>g+29 and r>b+27, 67)
least(hare_story, "reed", (348,176,395,204), lambda r,g,b:r>226 and 105<g<179 and b<145, 222)
least(hare_story, "named", (360,265,570,296), pet_action, 375)
least(hare_story, "beacon", (355,302,416,383), lambda r,g,b:min(r,g,b)>177, 340)
for book, name in ((hare_story, "coastRoadClosed"), (coast, "theBlueFlag")):
    least(book, name, (80,229,235,315), pet_title, 1255)
    least(book, name, (392,136,512,165), pet_title, 370)
    least(book, name, (304,358,528,389), pet_action, 308)
least(hare_story, "coastRoadClosed", (306,294,493,318), pet_title, 345)
assert pixels_in(coast["theBlueFlag"], (306,294,493,318), pet_title) < 15
pennant = lambda r,g,b:b>166 and b>r+107 and b>g+40
least(coast, "sunnyPerch", (242,138,301,185), pennant, 553)
least(coast, "dragonByTheSea", (265,103,320,175), pennant, 636)
# Look over the left shoulder. The flag AND the small golden head below it must show.
least(coast, "dragonByTheSea", (308,222,378,275),
      lambda r,g,b:r>166 and r>g+13 and g>b+50, 265)
least(coast, "dragonByTheSea", (538,18,608,46), pet_action, 90)
least(coast, "threeThings", (201,75,433,181), lambda r,g,b:r>160 and g>130 and r>b+57, 3900)
print("PASS Reed's changing directions, tracks and bell, the coast story, Andarna's flag and first hello")



# Evening all day under a lid, one stripe of sun let in, and a very small chair in a very big one.
def city_budget(frames):
    rows = list(frames)
    for area, enough in ((51,1500),(52,900),(53,450),(54,1200)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside)
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 6, area
city = capture(("kingsRestQuay","posy","warmPipe","cityClock","palaceHall","palaceClerk","theVoice","bigRing","sunComesIn","curtainDown","emptyThrone",
                "lampCapeBack","stripeOfSun","armorySign","armoryLine","emptyArmor","standingStill","offDuty"),
               width=low_width, route="build/kingsrest.txt", index="build/kingsrest-points.txt", verify=True,
               metrics=city_budget)
least(city,"palaceHall",(230,100,390,300),lambda r,g,b:r>g+70 and g<70 and b<100,1800) # Shut
gilt = lambda r,g,b:r>190 and g>140 and b<110
least(city,"curtainDown",(260,60,390,260),gilt,3200) # And open
assert pixels_in(city["palaceHall"],(260,60,390,260),gilt)<1200
least(city,"cityClock",(220,0,430,200),lambda r,g,b:r>240 and g>225 and b>180,11000)
least(city,"warmPipe",(90,120,560,290),lambda r,g,b:r<140 and b>200 and g>120,1100)
stripe = lambda r,g,b:r>170 and g>140 and b<170 and r>b+30
least(city,"stripeOfSun",(380,240,640,440),stripe,3200)
assert pixels_in(city["kingsRestQuay"],(380,240,640,440),stripe)<300 # Not until somebody turns the rings
gap = lambda r,g,b:r>230 and g>190 and 120<b<190
least(city,"bigRing",(120,170,560,350),gap,1800)
least(city,"emptyThrone",(250,150,420,270),lambda r,g,b:b>140 and r<140 and b>r+40,1000) # A coat, folded, and nobody
least(city,"lampCapeBack",(60,60,260,400),lambda r,g,b:r<75 and 90<b<190 and g<110,10000)
least(city,"armorySign",(280,180,380,290),lambda r,g,b:r>90 and r>g+35 and r>b+35,1200)
least(city,"armoryLine",(0,300,640,350),lambda r,g,b:r>190 and g>150 and b<160,2100)
steel = lambda r,g,b:abs(r-g)<30 and b>g and r>110
least(city,"emptyArmor",(120,60,300,240),steel,3000)
least(city,"offDuty",(290,150,420,320),steel,2200)
print("PASS one lit window, three rings, a stripe of sun and a chair with nobody in it")

def meeting_budget(frames):
    rows = list(frames)
    for area, enough in ((55,1200),(56,450),(57,1200)):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > enough, (area,len(inside))
        assert all(int(r['tris']) < 40000 for r in inside), (area,max(int(r['tris']) for r in inside))
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 6, area
meeting = capture(("winterSign","flurry","badWinter","snowdrops","rimeOnTheQuay","sedgeInTown","yaraInTown","muddledTable","everybodyFits",
                   "hollowKing","itsWarm","sunStore","afterTheWheel","daylightInTheSquare","finaleDawn","finaleMeanwhile","dawnCoatBack","chairsOutside",
                   "homeBookmark","homeHours","homeMeanwhile"),
                  width=low_width, route="build/meeting.txt", index="build/meeting-points.txt", verify=True, metrics=meeting_budget)
# The choice and its inscription are identical on the return trip.
# The footer must change to offer a way back to the bookmarked memory.
for once, again in (("finaleDawn", "homeHours"), ("finaleMeanwhile", "homeMeanwhile")):
    delta = ImageChops.difference(meeting[once], meeting[again])
    assert not delta.crop((43,49,299,341)).getbbox()
    # The translucent panel still shows the street moving underneath it.
    assert max(hi for lo, hi in delta.crop((320,61,603,345)).getextrema()) <= 6
    assert ImageStat.Stat(delta.crop((55,423,592,451))).mean[0] > 15
least(meeting,"winterSign",(60,120,240,290),lambda r,g,b:r<170 and b>r+15 and g>r,11000)
least(meeting,"flurry",(200,100,330,240),lambda r,g,b:r<230 and b>240 and g>200,900)
least(meeting,"badWinter",(260,170,350,290),lambda r,g,b:r>200 and g>200 and b>200,2100)
least(meeting,"snowdrops",(120,240,460,310),lambda r,g,b:g>r+30 and g>b+30,2900) # Something growing in the bad winter
least(meeting,"rimeOnTheQuay",(230,80,470,290),lambda r,g,b:b>200 and b>r+30,6200)
least(meeting,"sedgeInTown",(190,40,420,140),lambda r,g,b:r>150 and g>140 and b<120,2500) # Her own yellow hat
least(meeting,"yaraInTown",(200,20,420,290),lambda r,g,b:r>140 and g<70 and b<60,2100) # And her own red one
least(meeting,"hollowKing",(220,180,420,310),lambda r,g,b:r>220 and g>160 and b<150,3300)
least(meeting,"itsWarm",(370,20,570,310),lambda r,g,b:r>200 and g>190 and b>140,11000) # Up,and out of the chair
least(meeting,"sunStore",(0,140,640,280),lambda r,g,b:r>190 and g>150 and b<120,6200)
least(meeting,"daylightInTheSquare",(0,0,640,110),lambda r,g,b:g>150 and b>120,22000) # A sky where the lid was
least(meeting,"dawnCoatBack",(30,100,260,430),lambda r,g,b:r>220 and 100<g<180 and 90<b<170,4900)
least(meeting,"chairsOutside",(60,220,230,330),lambda r,g,b:b>r+20 and r<130 and b>70,700)
print("PASS five guests who look like themselves, one very old piece of sunshine, a sky and six chairs on the green")

river = capture(("riverWork","goodEvening","spoonFollows","riverThanks"), width=low_width,
                route="build/riverjobs.txt", index="build/riverjobs-points.txt", verify=True,
                metrics=choir_budget)
for page in ("riverWork","riverThanks"):
    for row in range(5):
        y = 76+31*row
        least(river,page,(536,y,592,y+29),amber,90)
least(river,"spoonFollows",(310,275,400,350),lambda r,g,b:r>b+45 and 80<r<190 and g<130,350)
print("PASS five river slips and an otter who can be seen")

# Another dawn. The first traveler's page, the question, and a light in a place you've stood before.
again = capture(("finishedTravels","whatComesAlong","setOff","sameFace","littleLight","rememberThis","lightsSoFar","windmereLight"),
                width=low_width, route="build/anotherdawn.txt", index="build/anotherdawn-points.txt", verify=True)
glow = lambda r,g,b:r>225 and 180<g<235 and 90<b<160
least(again,"whatComesAlong",(400//4,300,360,320),lambda r,g,b:r>225 and 180<g<235 and b<165,350)
least(again,"setOff",(50,320,140,342),lambda r,g,b:r>225 and 180<g<235 and b<165,200) # "Not yet" is the answer already chosen
least(again,"rememberThis",(230,60,310,160),glow,600)
least(again,"windmereLight",(230,60,310,160),glow,900)
least(again,"littleLight",(200,60,440,190),glow,120)
least(again,"lightsSoFar",(180,396,460,424),lambda r,g,b:r<150 and g>200 and 170<b<235,700)
with tempfile.TemporaryDirectory() as folder:
    (Path(folder)/"dawn-0-0.save").write_bytes(bytes.fromhex(Path("tests/fixtures/hill-087.hex").read_text()))
    hill = title(folder, A_KEY, *[0]*11) # All eight of them, over the log
assert pixels_in(hill,(60,80,520,190),lambda r,g,b:r>225 and 180<g<225 and 90<b<150)>900
print("PASS what comes along, a safe first answer, two little lights and eight on a hill")

# Six front rooms, each its own color, and three shadows on one wall.
def homes_budget(frames):
    rows = list(frames)
    for area in range(58,64):
        inside = [r for r in rows if int(r['area'])==area]
        assert len(inside) > 200, (area,len(inside))
        # 14,000 while they were bare. Furnished, the fullest holds 55 FPS on a Tekko at 17,700.
        assert all(int(r['tris']) < 20000 for r in inside), (area,max(int(r['tris']) for r in inside))
        assert sum(int(r['upload_bytes'])>0 for r in inside) <= 4, area
homes = capture(("sugarMouse","lostProperty","lostAndFound","stillLooking","askCobb","cobbsChair","torHimself","gooseShadow","hareShadow","stagShadow","tallasKitchen","allTogether"),
                width=low_width, route="build/opendoors.txt", index="build/opendoors-points.txt", verify=True,
                metrics=homes_budget)
for name in ("lostAndFound", "stillLooking", "askCobb", "cobbsChair"):
    least(homes, name, (41,344,600,433), cream, 1220)
shade = lambda r,g,b:60<r<100 and 95<g<135 and 115<b<155
for name in ("gooseShadow","hareShadow","stagShadow"):
    least(homes,name,(180,40,420,270),shade,4500)
assert pixels_in(homes["gooseShadow"],(280,40,420,108),shade)==0 # Only one of them needs the ceiling
least(homes,"stagShadow",(280,40,420,108),shade,200)
pink = lambda r,g,b:r>200 and g<190 and b>140 and r>g+30
least(homes,"sugarMouse",(0,60,640,330),pink,18000)
assert pixels_in(homes["tallasKitchen"],(0,60,640,330),pink)<2000
least(homes,"lostProperty",(0,60,640,300),lambda r,g,b:b>r+12 and r>g+8 and b>140,50000)
least(homes,"torHimself",(200,20,360,190),lambda r,g,b:r>200 and 140<g<210 and b<120,2600)
least(homes,"allTogether",(0,80,160,300),lambda r,g,b:r>240 and g>240 and b>225,5000) # A white face, saying three
print("PASS six rooms, a goose, a hare, a stag and a clock that's right")

# Seven more, by the sea and in the big tree.
def calls_budget(first, last):
    def check(frames):
        rows = list(frames)
        for area in range(first,last):
            inside = [r for r in rows if int(r['area'])==area]
            assert len(inside) > 150, (area,len(inside))
            assert all(int(r['tris']) < 20000 for r in inside), (area,max(int(r['tris']) for r in inside))
            assert sum(int(r['upload_bytes'])>0 for r in inside) <= 4, area
    return check
salt = capture(("findBrim","backForLunch","bowlDoor","chowder","tangleDoor","tangle","greenRope","crabInAKnot","secondBowl","rightShell","dryRoom","cushionUp","dryCat"),
               width=low_width, route="build/saltdoors.txt", index="build/saltdoors-points.txt", verify=True, metrics=calls_budget(66,70))
tree = capture(("bakeryDoor","upsideBakery","echoDoor","echoOffice","ropeDoor","twillsRopes","supper"),
               width=low_width, route="build/treedoors.txt", index="build/treedoors-points.txt", verify=True, metrics=calls_budget(70,73))
room = (0,60,640,330)
least(salt,"tangle",room,lambda r,g,b:g>r+15 and g>200 and b>r and b>185,40000)
least(salt,"greenRope",room,lambda r,g,b:80<r<115 and 140<g<165 and b>200,500) # The blue one's still at the bottom
assert pixels_in(salt["crabInAKnot"],room,lambda r,g,b:80<r<115 and 140<g<165 and b>200)<200 # And now it's in a coil
least(salt,"secondBowl",room,lambda r,g,b:r>235 and 195<g<235 and 130<b<190,40000)
least(salt,"rightShell",room,lambda r,g,b:r>225 and 185<g<225 and 170<b<215 and r>b+18,33000)
least(salt,"dryRoom",room,lambda r,g,b:b>g+8 and g>r+25 and b>185,40000)
# Show the red chair, then the sleeping tabby in that same chair.
least(salt,"cushionUp",(199,113,507,284),lambda r,g,b:r>200 and r>g+72 and r>b+92,8000)
tabby = lambda r,g,b:58<r<169 and r>g+18 and g>b+10
lap = (273,124,379,237)
assert pixels_in(salt["dryCat"],lap,tabby)>pixels_in(salt["cushionUp"],lap,tabby)+1100
least(tree,"upsideBakery",room,lambda r,g,b:r>235 and 195<g<235 and 130<b<190,40000)
least(tree,"echoOffice",room,lambda r,g,b:b>g+25 and r>g+8 and b>190,45000)
least(tree,"twillsRopes",room,lambda r,g,b:g>r+15 and r>b+15 and g>190,30000)
far = capture(("toastDoor","toastWorks","goldToast","hatDoor","chimneyHats","bubbleDoor","bubbleHouse","bubbles","quietDoor","midnightKitchen","newtDoor","newtNursery",
               "bookDoor","whisperLibrary","moonBooks","paintDoor","dabsStudio","holdStill","portrait","toyDoor","toyMender","cocoaDoor","chocolateTap"),
              width=low_width, route="build/fardoors.txt", index="build/fardoors-points.txt", verify=True, metrics=calls_budget(73,82))
def paint_near(R,G,B): # A color of paint, a bit lighter or darker
    return lambda r,g,b:abs(r-R)<9 and abs(g-G)<9 and abs(b-B)<9
for name, paint in dict(toastWorks=(252,215,154),midnightKitchen=(216,196,228),toyMender=(240,216,144),chocolateTap=(230,190,160),
                        moonBooks=(192,196,238),holdStill=(253,241,216)).items():
    least(far,name,room,paint_near(*paint),25000)
least(far,"goldToast",room,paint_near(173,146,104),25000)
pears = lambda r,g,b:abs(r-200)<14 and abs(g-208)<14 and 75<b<105
least(far,"holdStill",(400,60,560,260),pears,300)
assert pixels_in(far["portrait"],(200,60,460,230),pears)<60 # Somebody's hung in front of them
least(far,"portrait",(230,60,380,230),paint_near(255,200,138),1500)
print("PASS sixteen doors with a picture by each, one crab in a knot, one dry cat, one gold slice and a portrait where the pears were")

# A cottage before and after. The drawing on the plans changes with it.
grown = capture(("firstPlans","skyAndPlum","newPaint","windowBoxes"), width=low_width, route="build/roomtogrow.txt",
                index="build/roomtogrow-points.txt", verify=True)
sky = lambda r,g,b:140<r<185 and 195<g<225 and 215<b<240
plum = lambda r,g,b:90<r<130 and 50<g<90 and 90<b<130
least(grown,"skyAndPlum",(376,130,588,335),sky,4500)
least(grown,"skyAndPlum",(376,130,588,335),plum,1500)
assert pixels_in(grown["firstPlans"],(376,130,588,335),plum)==0
least(grown,"newPaint",(150,140,460,280),sky,6000)
def visit(name):
    with tempfile.TemporaryDirectory() as folder:
        (Path(folder)/"dawn-0-0.save").write_bytes(bytes.fromhex(Path(f"tests/fixtures/{name}-097.hex").read_text()))
        return title(folder, A_KEY, *[0]*4)
yard = {name: visit(name) for name in ("porch","loft","sunroom")}
least(yard,"porch",(80,220,480,300),lambda r,g,b:r>235 and g>225 and b>195,2200) # Rails
least(yard,"loft",(135,140,430,240),lambda r,g,b:abs(r-0x58)<14 and abs(g-0x36)<14 and abs(b-0x26)<20,7000) # The board of hooks
least(yard,"loft",(380,160,420,200),lambda r,g,b:r>200 and g>140 and b<110,250) # One brass cog
least(yard,"sunroom",(0,90,640,220),lambda r,g,b:b>220 and g>200 and r<225,20000) # Nearly all sky
print("PASS a blue cottage with a plum roof, a porch, ten hooks and a room made of windows")

# Three newcomers, everything they own, and one party.
fresh = capture(("juniper","threePies","gooseCaught","perrin","lullaby","hollis","redFlag"), width=low_width, route="build/newcomers.txt",
                index="build/newcomers-points.txt", verify=True)
def moved(name, *presses, made="098"):
    with tempfile.TemporaryDirectory() as folder:
        (Path(folder)/"dawn-0-0.save").write_bytes(bytes.fromhex(Path(f"tests/fixtures/{name}-{made}.hex").read_text()))
        return title(folder, A_KEY, *[0]*4, *presses)
top = (0,0,640,290)
least(fresh,"juniper",top,lambda r,g,b:r>190 and 70<g<140 and b<80,4500) # Her hair
least(fresh,"gooseCaught",(200,130,460,290),lambda r,g,b:r>215 and g>205 and b>185,2800) # Still there, with the pin
least(fresh,"lullaby",(0,0,220,290),lambda r,g,b:r>215 and 165<g<235 and b<130,10000) # Far too much horn
least(fresh,"redFlag",(250,120,400,220),lambda r,g,b:r>190 and g<100 and b<95,2200)
days = {"party":moved("party"), "vows":moved("party",*[A_KEY]*3), "cake":moved("party",*[A_KEY]*6),
        "housemate":moved("housemate"), "piecart":moved("piecart")}
least(days,"vows",(0,100,130,250),lambda r,g,b:r>215 and 160<g<200 and 170<b<205,800) # Pink layers
least(days,"vows",top,lambda r,g,b:r>240 and 200<g<245 and b<130,1200) # Starblooms
least(days,"cake",(140,150,240,270),lambda r,g,b:r>215 and g>205 and b>185,700) # Who invited the goose?
least(days,"housemate",(230,150,330,260),lambda r,g,b:r>190 and 70<g<140 and b<80,380) # Behind you, watering
least(days,"piecart",(0,150,640,300),lambda r,g,b:r>190 and 130<g<190 and b<120,9000)
print("PASS three newcomers, a goose with a rolling pin, a cake and somebody else in the garden")

# The Muddy Knees Club: a barrow, a rock with something in it, and a hare who stayed to look.
club = capture(("burdock","seeds","knock","fork","atHome","tuft","cart","clubBook",
                "beansOnTheVine","twoSunbeans","sellOrCompost","soldTogether","compost","lockedSeeds","missingCompost"), width=high_width, route="build/muddyknees.txt",
               index="build/muddyknees-points.txt", verify=True)
grown = {"patch":moved("patch",made="099")}
fluff = lambda r,g,b:r>215 and g>175 and b>130
least(club,"burdock",(230,60,420,200),lambda r,g,b:r>190 and 130<g<215 and b<130,4000) # A great deal of hair
least(club,"knock",(110,90,530,310),lambda r,g,b:70<r<165 and abs(r-g)<16 and 8<b-r<45,45000)
least(club,"fork",(30,50,570,200),lambda r,g,b:r>225 and g>220 and 190<b<225,30000)
least(club,"fork",(30,220,570,360),lambda r,g,b:r<110 and g<80 and b<70,9000)
for name in ("atHome","tuft"): # She stays until you've finished reading
    least(club,name,(340,230,420,300),fluff,400)
# Spare the two crops if the traveler wants compost. The cost lights up
# while both are still in the barrow and loses its highlight after sale.
def ready_for_compost(r,g,b):
    return r < 151 and g > 199 and b > 183
least(club, "sellOrCompost", (380,206,551,228), ready_for_compost, 500)
assert pixels_in(club["soldTogether"], (380,206,551,228), ready_for_compost) < 24
least(club, "twoSunbeans", (82,300,242,330), lambda r,g,b: r>234 and 174<=g<=220 and b<131, 570)
least(club,"cart",(40,130,560,160),lambda r,g,b:r>240 and 180<g<215 and b<110,240) # Two ranks
least(grown,"patch",(0,120,640,384),lambda r,g,b:r>200 and 110<g<190 and b<90,2200)
least(grown,"patch",(0,120,640,384),lambda r,g,b:b>185 and g>170 and 110<r<190,400)
least(grown,"patch",(0,120,640,480),lambda r,g,b:80<r<140 and 150<g<205 and 130<b<190,3800)
print("PASS the club's barrow, four beds, a rock, three sets of feet and a hare who stayed to look")

# Eight neighbors, each caught at its favorite trick. Then the Snaffles, before supper and after it.
wild = capture(("sealWave","warmBrick","foxCrouch","foxLeap","foxLands","foxPounce","buttonFound","lastPiglet","countingSnouts","caughtUp","pigeonBow","sweptStep","overTheTop","sixFrames","fullFrames","iviNote","iviThanks"),
               width=low_width, route="build/neighbors.txt", index="build/neighbors-points.txt", verify=True)
least(wild,"sealWave",(40,180,640,300),lambda r,g,b:r>205 and g>185 and b>160,900) # Three bibs
least(wild,"warmBrick",(260,320,400,440),lambda r,g,b:r>230 and 175<g<215 and b<120,2600) # Whoever's first gets the warm bit
least(wild,"foxPounce",(220,130,420,310),lambda r,g,b:r<45 and g<45 and b<60,900) # Two black socks, and no head

def fox_feet(views):
    def mitten(r, g, b):
        return r < 45 and g < 45 and b < 60

    least(views, "foxCrouch", (210, 243, 326, 285), mitten, 440)
    least(views, "foxLeap", (202, 164, 378, 214), mitten, 2110)
    assert not pixels_in(views["foxLeap"], (202, 239, 384, 298), mitten)
    # Back paws separate again when the nose goes under.
    least(views, "foxPounce", (249, 231, 279, 294), mitten, 510)
    least(views, "foxPounce", (282, 231, 307, 294), mitten, 480)
    print("PASS a crouch, paws off the snow and two separate mittens after landing")


fox_feet(wild)
least(wild,"buttonFound",(50,120,480,300),lambda r,g,b:70<r<140 and 35<g<75 and b<60,5000)
least(wild,"lastPiglet",(340,170,560,320),lambda r,g,b:r<70 and g<45 and b<55 and r>=b-8,8000) # Brown, even under a cloud. The ground is far bluer
def watch_badger(im):
    # The same walk can catch either end of the sweep. Keep the 140 px
    # window on one animal, clear of the caption. Require the pale cheeks
    # and dark mask above the coat in that same window.
    columns = [0] * 640
    rgb = iter(im.crop((0,150,640,408)).convert("RGB").tobytes())
    for i, (r,g,b) in enumerate(zip(rgb,rgb,rgb)):
        if min(r,g,b)>105 and max(r,g,b)-min(r,g,b)<45:
            columns[i % 640] += 1
    coat, left = max((sum(columns[x:x+140]),x) for x in range(50,451))
    face = (left,143,left+140,270)
    cheeks = pixels_in(im,face,lambda r,g,b:r>137 and g>146 and b>175)
    mask = pixels_in(im,face,lambda r,g,b:r<25 and g<25 and b<54)
    assert coat>3500 and cheeks>230 and mask>1300, ("broom badger",left,coat,cheeks,mask)


watch_badger(wild["sweptStep"])
least(wild,"overTheTop",(90,110,600,440),lambda r,g,b:g>r+15 and g>b+30 and g>70,3500)
def drawn(image): # Ink on the paper in the frames
    return pixels_in(image,(150,170,390,300),lambda r,g,b:r>215 and g>190 and b>105)
assert drawn(wild["sixFrames"])>1200 and drawn(wild["fullFrames"])>1200
assert ImageChops.difference(wild["sixFrames"].crop((150,190,390,300)),wild["fullFrames"].crop((150,190,390,300))).getbbox()
# Window light can also be pale. Look for the actual paper in the rack,
# and all eight frames above the writing when standing at the board.
def paper_ink(r, g, b):
    return 130 < b < 190 and min(r, g) > 102 and b > r + 5
for view in ("sixFrames", "fullFrames"):
    least(wild, view, (285, 236, 389, 340), paper_ink, 1900)
for view in ("iviNote", "iviThanks"):
    for x in (173, 251, 328, 406):
        for y in (84, 184):
            least(wild, view, (x, y, x + 61, y + 74), paper_ink, 1500)
    for y in (76, 180, 261):
        least(wild, view, (174, y, 470, y + 5), lambda r,g,b:r > 72 and g > 55 and min(r,g) > 1.2*b, 970)
# The two unanswered frames finally fill with a badger and a frog.
for x in (173, 251):
    box = (x, 84, x + 61, 158)
    assert pixels_in(wild["iviNote"], box, paper_ink) - pixels_in(wild["iviThanks"], box, paper_ink) > 620
supper = capture(("gullySign","lookout","comeIn","maAtTheTub","theHeap","heapGone"), width=low_width, route="build/onehotsupper.txt",
                 index="build/onehotsupper-points.txt", verify=True)
least(supper,"gullySign",(220,130,360,190),lambda r,g,b:r>180 and g<85 and b<75,3500) # You can't say it wasn't signed
least(supper,"lookout",(250,180,390,292),lambda r,g,b:r>200 and 150<g<215 and b<120,1400) # A very smart raincoat, and nobody's head in front of it
least(supper,"maAtTheTub",(200,60,640,130),lambda r,g,b:r>200 and g>180 and 110<b<170,1500)
least(supper,"theHeap",(180,220,420,340),lambda r,g,b:r>190 and 140<g<200 and b<110,900)
def gully_budget(frames): # No dearer than anywhere else with a gold line in it
    inside = [r for r in frames if int(r['area'])==82]
    tris = sorted(int(r['tris']) for r in inside)
    assert len(inside)>2000 and tris[len(tris)//2]<17000 and sum(int(r['upload_bytes'])>0 for r in inside)<=2, (len(inside),tris[len(tris)//2])
fight = capture(("snafflerSwing","grumbleRush","wetSheet"), width=low_width, route="build/snaffles.txt",
                index="build/snaffles-points.txt", verify=True, metrics=gully_budget)
orange = lambda r,g,b:r>235 and 125<g<175 and 60<b<125
least(fight,"snafflerSwing",(120,250,400,360),orange,700) # Where not to stand
least(fight,"grumbleRush",(0,170,640,480),orange,2500)
least(fight,"wetSheet",(200,130,420,330),lambda r,g,b:170<r<205 and g>200 and b>200,4500) # Mostly laundry
print("PASS eight neighbors at it, one signed gully, and a family before and after supper")

def pets_budget(frames): # A lived-in room, a yard with a dog in it, and no dearer than anybody else's
    for area, name in ((84,"big room"),(85,"yard")):
        inside = [r for r in frames if int(r['area'])==area]
        tris = sorted(int(r['tris']) for r in inside)
        assert len(inside)>300, name
        print(name, "triangles, middle and most:", tris[len(tris)//2], tris[-1])
        assert tris[len(tris)//2]<17000 and tris[-1]<26000, (name,tris[len(tris)//2],tris[-1])
pets = capture(("stellum","claude","sasha","fetch","walkies","onTheRug","onMyShoulder","twoFaces"), width=low_width, route="build/friends.txt",
               index="build/friends-points.txt", verify=True, metrics=lambda rows: pets_budget(list(rows)))
least(pets,"stellum",(230,60,420,290),lambda r,g,b:r>165 and 105<g<215 and b<80 and r>g+25,3500) # Gold in front, in the light and in the shade
least(pets,"stellum",(230,60,420,290),lambda r,g,b:b>150 and b>r+90 and g<170,1500) # Blue behind
least(pets,"claude",(220,60,450,290),lambda r,g,b:r>205 and g>190 and b>170 and r>b+8,6000) # Mostly fluff
least(pets,"claude",(295,60,395,185),lambda r,g,b:r>150 and 80<g<190 and b<160 and r>g+40,1500) # With an orange face. Only his face: the bench is orange too
least(pets,"sasha",(180,20,500,290),lambda r,g,b:110<r<235 and r>g+8 and g>b+15 and g>85,12000) # A lot of dog
print("PASS a macaw in gold and blue, one very flat cat and a dog the size of a sofa")

dinner = capture(("copperRange","blorp","starJam","cookbook","moneyPage","saveForSweets",
                  "saveOneBloom","oneBloomShort","oneFromHome"), width=low_width, route="build/potluck.txt",
                 index="build/potluck-points.txt", verify=True)
least(dinner,"copperRange",(180,230,340,330),lambda r,g,b:r<110 and 70<g<150 and 90<b<175,800) # A blue range
least(dinner,"starJam",(340,180,580,330),lambda r,g,b:r>170 and 70<g<170 and b<110,9000) # A copper pot
least(dinner,"starJam",(360,190,560,260),lambda r,g,b:r<175 and g>190 and b>150,1200) # With starblooms in it
least(dinner,"blorp",(360,190,560,260),lambda r,g,b:110<r<170 and 110<g<170 and b<120,1200) # And with something else in it
assert ImageChops.difference(dinner["cookbook"].crop((40,70,600,340)),dinner["starJam"].crop((40,70,600,340))).getbbox()
least(dinner,"moneyPage",(460,20,520,60),lambda r,g,b:r>200 and g>150 and b<130,80) # Coins
print("PASS a copper pot, a good jam, a bad one, and a page about money")

angling = capture(("fathom","wheelPerch","fishTank","fishBook"), width=low_width, route="build/gonefishing.txt",
                  index="build/gonefishing-points.txt", verify=True)
caravan_accounts = capture(("secondTeam",), width=low_width, route="build/merchant.txt",
                           index="build/merchant-points.txt", verify=True)

def accounts(inn, wagon, table, rod):
    # A working estimate at both stages of ownership. Check the selection,
    # totals, alternatives and actions separately from the panel itself.
    credit = lambda r, g, b: r < 168 and g > 175 and b > 153 and g > r + 35
    coins = lambda r, g, b: r > 192 and g > 149 and b < 140
    letters = lambda r, g, b: r > 199 and g > 188 and b > 176
    chosen = lambda r, g, b: 40 < r < 75 and 83 < g < 121 and 84 < b < 124
    least(inn, "justTheKeys", (350, 107, 535, 134), chosen, 2320)
    least(inn, "packedRepairs", (448, 357, 500, 390), credit, 112)
    least(inn, "packedRepairs", (164, 357, 214, 390), letters, 111)
    for view, y in (("whichJob", 164), ("workOutside", 280), ("lateGarden", 280)):
        least(inn, view, (39, y-3, 596, y+24), chosen, 10500)
        least(inn, view, (41, y-2, 56, y+24), coins, 12)
        least(inn, view, (326, 431, 448, 465), letters, 152)
    for y in (164, 193, 251):
        least(inn, "lateGarden", (252, y, 347, y+24), credit, 214)
    least(inn, "lateGarden", (58, 356, 426, 384), letters, 919)
    least(inn, "sixPerDay", (119, 429, 243, 463), letters, 241)
    least(inn, "sixPerDay", (390, 120, 495, 153), credit, 222)
    least(wagon, "secondTeam", (390, 120, 495, 153), credit, 222)
    least(wagon, "secondTeam", (49, 339, 172, 364), credit, 301)
    least(wagon, "secondTeam", (50, 187, 257, 218), letters, 322)
    least(table, "saveForSweets", (200, 165, 567, 187), letters, 848)
    least(table, "saveForSweets", (50, 339, 172, 364), credit, 301)
    least(table, "saveForSweets", (50, 134, 183, 159), coins, 364)
    least(rod, "wheelPerch", (320, 425, 405, 453), credit, 241)

accounts(inn, caravan_accounts, dinner, angling)
print("PASS inn quotes, work after opening, jar, caravan, first share and fish prize")
least(angling,"wheelPerch",(260,120,410,220),lambda r,g,b:r>150 and 50<g<120 and b<90,1200) # Red fins, held up
least(angling,"wheelPerch",(260,120,410,220),lambda r,g,b:80<r<215 and 55<g<160 and b<95 and r>b+45,1800) # On a striped brown fish
least(angling,"fishTank",(210,170,470,300),lambda r,g,b:r<110 and 80<g<200 and b>130,6000) # Water, indoors, on purpose
least(angling,"fishBook",(380,140,640,300),lambda r,g,b:r>150 and 50<g<120 and b<90,4000) # The same perch, much bigger
print("PASS one striped perch, on the line, in the tank and in the book")

show = capture(("thinkingItOver","backToSell","whichButton","muddyShow","theFlap","theJudge","aNewJudge","lastOfSix","showTable","redRibbon","onTheTable"), width=low_width, route="build/muddyshow.txt",
               index="build/muddyshow-points.txt", verify=True)
least(show, "thinkingItOver", (99,434,231,460), cream, 310)
least(show, "thinkingItOver", (444,434,546,460), cream, 235)
least(show, "backToSell", (198,78,313,108), amber, 100)
least(show, "backToSell", (45,149,595,180), lambda r,g,b:r<72 and 88<g<120 and 88<b<120, 13800)
least(show, "whichButton", (133,366,505,393), amber, 780)
for name in ("aNewJudge", "lastOfSix"):
    least(show, name, (41,344,600,433), cream, 1220)
least(show,"muddyShow",(60,60,470,200),lambda r,g,b:r>180 and 60<g<110 and b<105,3000) # Red stripes
least(show,"muddyShow",(60,60,470,200),lambda r,g,b:r>225 and g>210 and 170<b<235,3000) # And cream ones
least(show,"theJudge",(190,140,300,210),lambda r,g,b:r>200 and 120<g<220 and b<90,900) # A beak, close up
# Mrs Puddle turns while talking. Find the centre of her pupil in this
# small part of her face, then check both the eye and the reflection in it.
def judge_eye(frame):
    ink = lambda r,g,b: r<80 and g<70 and b<90
    dark = [(x,y) for y in range(128,177) for x in range(305,364)
            if ink(*frame.getpixel((x,y)))]
    assert dark, "Mrs Puddle is out of view"
    x, y = (sum(axis)//len(dark) for axis in zip(*dark))
    assert 318 <= x <= 347 and 144 <= y <= 163, ("Mrs Puddle turned away", x, y)
    pupil = pixels_in(frame, (x-13,y-14,x+14,y+13), ink)
    light = pixels_in(frame, (x-6,y-11,x+8,y+1), lambda r,g,b: min(r,g,b)>220)
    assert pupil > 440 and light > 24, ("Mrs Puddle's eye", x, y, pupil, light)

judge_eye(show["theJudge"])
least(show,"redRibbon",(60,95,220,320),lambda r,g,b:r>190 and g<90 and b<110,5000) # First
assert ImageChops.difference(show["showTable"].crop((60,80,600,310)),show["redRibbon"].crop((60,80,600,310))).getbbox()
print("PASS a striped tent, and a very big red ribbon")

chairs = capture(("seatOrchard","seatMill","seatHarbor","seatPear","card3","chairBoat","card6","chairStump","chairWheel","chairYellow","newsSoFar"), width=low_width, route="build/whatsnext.txt",
                 index="build/whatsnext-points.txt", verify=True)
least(chairs,"card6",(315,215,375,275),lambda r,g,b:r>235 and g>220 and b>180,60) # An owl, in chalk
least(chairs,"card6",(90,105,145,155),lambda r,g,b:r>235 and g>220 and b>180,600) # And Dot, with something to say
least(chairs,"chairYellow",(200,60,470,290),lambda r,g,b:r>225 and 170<g<225 and b<90,300) # Exactly the right size
least(chairs,"newsSoFar",(160,395,480,425),lambda r,g,b:r<150 and g>200 and b>180,300) # How many so far
assert ImageChops.difference(chairs["chairStump"].crop((100,40,540,280)),chairs["chairWheel"].crop((100,40,540,280))).getbbox()
# The rail used to run across the face on the way down to the boats.
for eye in (300,322):
    least(chairs,"seatHarbor",(eye,68,eye+18,85),lambda r,g,b:r<104 and b>110 and g>90 and b>r*1.4,7)
print("PASS twelve spare chairs, and somebody sitting in them")

people = capture(("allSections","somebodysHere","somebodyNew","unasPage","betweenFriends"), width=low_width, route="build/sayhello.txt",
                 index="build/sayhello-points.txt", verify=True)
least(people,"somebodyNew",(60,95,250,305),lambda r,g,b:abs(r-93)<4 and abs(g-76)<4 and abs(b-72)<4,12000) # Only a shadow
least(people,"unasPage",(60,95,250,305),lambda r,g,b:r<150 and g<110 and 110<b<200,4000) # And then a purple coat
assert pixels_in(people["unasPage"],(60,95,250,305),lambda r,g,b:abs(r-93)<2 and abs(g-76)<2 and abs(b-72)<2)<900
least(people,"allSections",(320,68,612,98),lambda r,g,b:r<60 and 70<g<110 and 70<b<110,5000) # On Brindlewick
assert ImageChops.difference(people["unasPage"].crop((320,70,620,330)),people["betweenFriends"].crop((320,70,620,330))).getbbox()
print("PASS a shadow, then Una, then something only a friend would know")

isles = capture(("rimesLamp","starlessIsle","nought","lastStar","allFour","fourNewStars"), width=low_width, route="build/readyornot.txt",
                index="build/readyornot-points.txt", verify=True)
least(isles,"rimesLamp",(80,0,320,240),lambda r,g,b:r>235 and 190<g<225 and 70<b<130,2500) # Lit, and you can't miss it
least(isles,"starlessIsle",(0,110,640,480),lambda r,g,b:60<r<125 and 130<g<195 and 140<b<195,30000) # Somewhere to stand
least(isles,"starlessIsle",(0,0,640,480),lambda r,g,b:25<r<100 and 20<g<75 and 60<b<150,60000) # And a great deal of nothing
least(isles,"nought",(200,100,420,280),lambda r,g,b:r>190 and 130<g<190 and 90<b<145,2500) # A nose worth having
least(isles,"nought",(180,0,420,160),lambda r,g,b:40<r<100 and 90<g<160 and 120<b<215,6000) # And a nightcap
least(isles,"lastStar",(180,20,460,260),lambda r,g,b:r>215 and g>200 and 110<b<190,9000) # Five points
least(isles,"lastStar",(180,120,460,200),lambda r,g,b:r>120 and g<100 and b<90,1500) # No peeking
least(isles,"allFour",(150,120,420,260),lambda r,g,b:r>220 and g>180 and b<185,2500)
near = isles["fourNewStars"].convert("RGB"); bright=[(x,y) for x in range(200,440) for y in range(0,110) if min(near.getpixel((x,y))[:2])>225 and near.getpixel((x,y))[2]>150]
heaps=[]
for q in bright: # Close enough to be one star
    home=next((h for h in heaps if min(abs(q[0]-x)+abs(q[1]-y) for x,y in h)<9),None)
    (home.append(q) if home else heaps.append([q]))
assert sum(len(h)>3 for h in heaps)>=4, [len(h) for h in heaps]
print("PASS a gap in the stars, and who was in it")

evening = capture(("theSnug","somebodysRound","feetUp","jigsaw","allHome","pairs","fourInARow","bookOfColors","smokeFromTheTower"), width=low_width, route="build/eveningin.txt",
                  index="build/eveningin-points.txt", verify=True)
least(evening,"theSnug",(60,90,560,420),lambda r,g,b:r<70 and 95<g<150 and 95<b<160,8000) # Two armchairs
least(evening,"theSnug",(290,200,350,280),lambda r,g,b:r>225 and 110<g<200 and b<100,120) # A fire in
least(evening,"feetUp",(0,180,120,310),lambda r,g,b:b>190 and r<110 and 60<g<190,60) # And it's gone blue
half, whole = (evening[k].crop((12,60,332,420)) for k in ("jigsaw","allHome"))
assert ImageChops.difference(half,whole).getbbox() # Still in pieces, and then not
light = lambda r,g,b:200<r<230 and 225<g<245 and 195<b<220
least(evening,"pairs",(180,60,460,420),light,30000) # Every card face up
least(evening,"fourInARow",(20,120,380,460),lambda r,g,b:r>210 and 50<g<95 and b<80,2500)
least(evening,"bookOfColors",(0,0,640,220),lambda r,g,b:r<215 and g>200 and b>200 and g>r+12,20000) # Duck-egg walls
least(evening,"smokeFromTheTower",(200,40,340,120),lambda r,g,b:r<80 and 80<g<130 and 100<b<150,700) # A pointed blue roof
print("PASS a room with a fire in it, a whole picture, four apples in a row and a tower")

second = capture(("dotsSong","coldGate","jumpTheNotes","downTheDrain","harrowRush","slam","harpAsleep"), width=high_width, route="build/dotsbook.txt",
                 index="build/dotsbook-points.txt", verify=True)
least(second,"coldGate",(300,60,480,200),lambda r,g,b:r>190 and g<100 and b<90,2000) # A red sign at every gate
least(second,"jumpTheNotes",(0,260,640,440),lambda r,g,b:r>170 and 130<g<225 and b<150,3500) # Notes all over the ground
least(second,"downTheDrain",(400,300,640,470),lambda r,g,b:r<40 and g<50 and b<60,4500) # Bars, and dark between them
least(second,"downTheDrain",(520,80,640,430),lambda r,g,b:r<70 and 70<g<140 and 70<b<130,7000) # And a pump over it
least(second,"harrowRush",(0,270,640,440),lambda r,g,b:r>220 and 110<g<190 and b<110,3500) # Which way it's going to go
least(second,"slam",(20,0,200,360),lambda r,g,b:r>140 and g<90 and b<90,6000) # A shut door
least(second,"slam",(300,200,460,290),lambda r,g,b:max(r,g,b)-min(r,g,b)>60,1000) # Seven scarves on the floor
least(second,"harpAsleep",(200,80,420,300),lambda r,g,b:r>170 and 110<g<180 and b<90,800)
print("PASS a gate, a plow, a pump, seven scarves and a harp")

drawer = capture(("firstLabel","balls","blueSockTaken","goodHat"), width=high_width, route="build/loosethreads.txt",
                 index="build/loosethreads-points.txt", verify=True)
card = lambda r,g,b:r>225 and g>220 and b>190
least(drawer,"firstLabel",(190,140,450,230),card,2500) # Eight labels, in two rows
labels = [sum(card(*p) for p in drawer[n].crop((190,140,450,230)).getdata()) for n in ("firstLabel","balls")]
assert labels[1]*2 < labels[0], labels # Five of the eight have gone home
least(drawer,"balls",(190,140,450,230),lambda r,g,b:max(r,g,b)-min(r,g,b)>70 and max(b,g)>r,700) # Wool
least(drawer,"blueSockTaken",(40,180,160,300),lambda r,g,b:b>150 and r<110,700) # Still on its peg, for a minute
least(drawer,"goodHat",(0,90,420,260),lambda r,g,b:r<215 and g>220 and b>225,9000) # A pond
least(drawer,"goodHat",(340,180,490,260),lambda r,g,b:r>180 and 120<g<220 and b<110,250) # A gold band
print("PASS eight labels, a sock, a hat by a pond and some balls of wool")

lost = capture(("whatNext","moreIdeas","wheresTalla","followTheLights","lightsToTheRiver","smallHands"), width=low_width, route="build/whatnow.txt",
               index="build/whatnow-points.txt", verify=True)
paper = lambda r,g,b:abs(r-248)<3 and abs(g-224)<3 and abs(b-176)<3
least(lost,"whatNext",(33,296,607,422),paper,50000) # The card, with something written on it
assert ImageChops.difference(lost["whatNext"].crop((88,158,600,290)),lost["moreIdeas"].crop((88,158,600,290))).getbbox() # X thinks again
glow = lambda r,g,b:r>250 and 180<g<225 and 55<b<130
least(lost,"followTheLights",(300,200,400,320),glow,60)
least(lost,"lightsToTheRiver",(360,170,560,330),glow,150) # Beside you, not behind you
least(lost,"smallHands",(98,70,540,100),lambda r,g,b:r<70 and 80<g<120 and 80<b<120,4000)
print("PASS five ideas, five more, and lights along the way")
year = capture(("firstBud","autumnComes","whump","winterComes","robin","springComes","ducklings","blossom","summerComes"), width=high_width,
               route="build/fourseasons.txt", index="build/fourseasons-points.txt", verify=True)
# Snow has light and shade in it, so the side of a tree away from the sun is nearer gray
sky, turned = (0,0,640,280), ("autumnComes","winterComes","springComes","summerComes")
leaf, snow, petal = lambda r,g,b:r>190 and 90<g<190 and b<90, lambda r,g,b:min(r,g,b)>185, lambda r,g,b:r>200 and g<190 and b>130 and r-g>50
least(year,"autumnComes",sky,leaf,11000)
least(year,"winterComes",sky,snow,60000)
least(year,"springComes",sky,petal,7000)
count = lambda n,test:pixels_in(year[n],sky,test)
assert max(count(n,snow) for n in turned if n != "winterComes") < 12000
assert count("summerComes",petal) < 500 and count("summerComes",leaf) < 3000 # Green again
least(year,"firstBud",sky,petal,1000) # It's awake
least(year,"whump",sky,leaf,3500)
least(year,"robin",sky,snow,90000)
least(year,"robin",sky,lambda r,g,b:r>190 and g<120 and b<90,300) # One red front
least(year,"ducklings",sky,lambda r,g,b:r>110 and g>80 and b<70 and r>g,60)
least(year,"blossom",sky,lambda r,g,b:r>140 and b>95 and r-g>30,9000)
print("PASS a bud that woke up, and all four seasons, one after another")
band = capture(("emptyChairs","quaver","bellTune","climbTune","allTogether","concert"), width=high_width, route="build/onesong.txt", index="build/onesong-points.txt", verify=True)
keys = ((224,87,63),(240,138,58),(242,200,58),(143,206,88),(79,184,160),(95,154,224),(154,122,216),(224,122,184))
for name in ("bellTune","climbTune"): # All eight, whoever's teaching
    for i, want in enumerate(keys):
        least(band,name,(206+50*i,386,240+50*i,420),lambda r,g,b:max(abs(r-want[0]),abs(g-want[1]),abs(b-want[2]))<4,700)
roof = lambda r,g,b:r>140 and g<110 and b<90
least(band,"emptyChairs",(140,60,480,200),roof,900)
least(band,"quaver",(160,60,420,290),lambda r,g,b:r>110 and b>140 and g<110 and b-g>50,600) # A purple coat
least(band,"concert",(140,20,520,240),roof,900)
assert ImageChops.difference(band["emptyChairs"].crop((180,150,440,280)),band["concert"].crop((180,150,440,280))).getbbox()
print("PASS a bandstand, eight colored notes and one concert")
parlor = capture(("findBarley","findTumble","millDoor","afterTheMouse","flourLift","sockDoor","sixSocks",
                  "crumbBakery","luteMaker","raincoatRow","bookbinder","threeBuckets","whiteWindmill","mouseScale","sockMill","sockPairs","sockBank","tinyBites","lutesHum","greenFrog","ownBook","nipShows","bucketSwap","knockHouse",
                  "theFourthWindow","fromTheBakery","fromTheBindery","tailByTheRoad","helloWick","theHiddenCity"), width=high_width, route="build/eightdoors.txt", index="build/eightdoors-points.txt", verify=True)
# All four lamps before ever speaking to Wick. Read the requested
# directions on either side of him, approach, claim and look down.
least(parlor,"theFourthWindow",(47,311,581,350),teal,800)
for name in ("fromTheBakery","fromTheBindery"):
    least(parlor,name,(55,316,588,370),amber,2450)
assert ImageChops.difference(*(parlor[name].crop((55,316,588,370))
                               for name in ("fromTheBakery","fromTheBindery"))).getbbox()
least(parlor,"tailByTheRoad",(130,406,514,439),amber,610)
least(parlor,"helloWick",(424,18,618,54),cream,450)  # First meeting, receipt
least(parlor,"theHiddenCity",(140,120,512,348),amber,2600)
# The blue door used to blank the entire bank after stepping outside.
least(parlor, "sockBank", (28,332,527,390), lambda r,g,b: g-r > 15 and g > b, 14000)
bucket, brass = lambda r,g,b:r>170 and g<110 and b<90 and r-g>90, lambda r,g,b:r>170 and g>120 and b<110
least(parlor,"nipShows",(0,150,640,330),bucket,5500) # Three buckets, and one of them's in the air
least(parlor,"bucketSwap",(0,150,640,330),bucket,5500)
assert ImageChops.difference(parlor["nipShows"].crop((0,150,640,330)),parlor["bucketSwap"].crop((0,150,640,330))).getbbox()
least(parlor,"greenFrog",(0,120,640,290),lambda r,g,b:g>110 and g-r>50 and g-b>50,2600) # You can hardly see it
least(parlor,"tinyBites",(0,120,640,290),lambda r,g,b:r>230 and 190<g<235 and 90<b<140,16000) # A whole pie, nearly
least(parlor,"ownBook",(0,120,640,290),lambda r,g,b:g>110 and g-r>50 and g-b>50,1800) # A small green dragon on the cover
least(parlor,"mouseScale",(0,120,640,290),lambda r,g,b:min(r,g,b)>205,4000)
least(parlor,"whiteWindmill",(0,120,640,290),brass,5500) # A hundred jars
least(parlor,"sockPairs",(0,120,640,290),brass,7500) # Six round doors
least(parlor,"lutesHum",(0,120,640,290),brass,3400)
least(parlor,"knockHouse",(0,150,640,330),bucket,14000) # One red door
# Twenty unpinned calls identify the host on entry. The fourth pinned
# stop is a detour to Nettle with Brim still on the map.
for rooms, names in (
        (salt, "rightShell dryRoom"), (tree, "upsideBakery echoOffice twillsRopes"),
        (far, "toastWorks chimneyHats bubbleHouse midnightKitchen newtNursery whisperLibrary dabsStudio toyMender chocolateTap"),
        (parlor, "crumbBakery luteMaker raincoatRow bookbinder threeBuckets knockHouse")):
    for name in names.split():
        least(rooms,name,(209,19,281,42),teal,240) # Visiting
for rooms, notice, arrival in ((salt,"findBrim","secondBowl"), (parlor,"findBarley","whiteWindmill"),
                               (parlor,"findTumble","sockMill")):
    least(rooms,notice,(46,330,594,358),cream,950)
    least(rooms,arrival,(154,407,496,438),amber,450)
# Both bowls must be visible even on the fast walk from Nettle's.
least(salt,"bowlDoor",(261,117,318,140),paint_near(255,197,94),110)
least(salt,"bowlDoor",(261,139,318,158),paint_near(159,208,216),110)
least(salt,"bowlDoor",(232,276,409,310),amber,200) # Keep the town name too
wool = (lambda r,g,b:r>85 and r>1.8*g and r>2*b, lambda r,g,b:g>79 and g>r*1.53 and g>b*1.26,
        lambda r,g,b:b>104 and b>2*r and b>1.7*g)
least(parlor,"sockDoor",(449,170,495,222),wool[0],340) # Sign on the approach
for j in range(3):
    least(parlor,"sockDoor",(165+90*j,80,224+90*j,132),wool[j],210)
for j in range(6):
    least(parlor,"sixSocks",(216+25*j,120,240+25*j,155),wool[j//2],48)
# One bag of flour must travel on the hoist, beyond the grain of the rope.
def flour_height(name):
    image = parlor[name]
    ys = [y for x in range(148,181) for y in range(103,245)
          if (lambda r,g,b:r>211 and g>189 and 130<b<197 and r-b>54)(*image.getpixel((x,y)))]
    assert len(ys)>90, (name,len(ys))
    return sum(ys)/len(ys)
assert flour_height("flourLift") - flour_height("afterTheMouse") > 27
print("PASS twenty visiting labels, three invitations and arrivals, Tumble's sign and pairs and Barley's working flour hoist")
print("PASS eight rooms, a frog in green and a crab under a bucket")
circus = capture(("trickTin","notQuite","takeABow","upsideDown","beALoaf","highPaw","bigHoop","giveAPaw","rollOver","everybodysHere","stellumFirst","aLoaf","sashaNext","theHoop","theNoise","afterTheShow",
                  "bookBow","hungByToes","waggle","bookLoaf","aLongBlink","highFive","offerPaw","tummy","aVeryLoudDog","yardStory"), width=high_width, route="build/smallcircus.txt", index="build/smallcircus-points.txt", verify=True)
blue, gold, cream = lambda r,g,b:b>140 and b-r>80, lambda r,g,b:r>190 and 130<g<215 and b<90, lambda r,g,b:min(r,g,b)>205

def check_notes(friends, coast, circus):
    # The animal sits in a preview cottage. Only allow a treat when
    # the real traveler could give it. This one is outside, alone.
    row = (307,345,595,372)
    least(friends, "backAtBurrow", row, lambda r,g,b: r>158 and b>r+22 and g>r+8, 345)
    assert pixels_in(friends["backAtBurrow"], row, lambda r,g,b:r>218 and g>206 and b<r-23) == 0
    for views,names in ((friends, ("reedNotes",)), (coast, ("learnStill","learnBrave","learnKind","wiseRock")), (circus, ("yardStory",))):
        for name in names:
            least(views, name, (305,181,600,211), pet_action, 119)
            least(views, name, (305,276,600,392), pet_title, 950)
    for three in (("bookBow","hungByToes","waggle"), ("bookLoaf","aLongBlink","highFive"), ("offerPaw","tummy","aVeryLoudDog")):
        for index,name in enumerate(three):
            least(circus, name, (305,181,600,211), pet_action, 176)
            least(circus, name, (305,216,600,249), pet_title, 300)
            # A different pose, even without the changed instructions.
            for earlier in three[:index]:
                delta = ImageChops.difference(circus[earlier], circus[name])
                assert pixels_in(delta, (26,167,282,400), lambda r,g,b:max(r,g,b)>36) > 1900, (earlier,name)


check_notes(hare_story, coast, circus)

least(circus,"takeABow",(264,80,640,290),blue,5000) # A macaw, right down to the toes
least(circus,"upsideDown",(264,80,640,290),blue,5400)
assert ImageChops.difference(circus["takeABow"].crop((330,80,560,290)),circus["upsideDown"].crop((330,80,560,290))).getbbox()
least(circus,"highPaw",(264,80,640,290),cream,6000)
least(circus,"giveAPaw",(264,80,640,290),lambda r,g,b:r>170 and g<100 and b<110,500) # A red collar
least(circus,"rollOver",(264,80,640,290),cream,4000) # A great deal of tummy
least(circus,"stellumFirst",(264,80,640,290),gold,4000)
least(circus,"theHoop",(264,80,640,290),gold,1400) # Nine gold stripes
least(circus,"theNoise",(264,80,640,290),blue,1100)
least(circus,"afterTheShow",(264,80,640,290),cream,6000)
print("PASS nine tricks, and a very small circus with everybody in it")
osier = capture(("osierFromTheBank","twoShadows","tinHouse","boatHouse","yourBoat","overTheRoofs","overTheKitchen","nellComesHome","theOldRoll","sheHops","eightLanterns","allPresent","nellsWindow"), width=high_width, route="build/sevenwishes.txt", index="build/sevenwishes-points.txt", verify=True)
lake = lambda r,g,b:b>110 and g>r+35 and b>r+50
least(osier,"yourBoat",(0,180,640,440),lake,60000) # It's mostly lake
least(osier,"overTheRoofs",(0,180,640,440),lake,40000)
least(osier,"yourBoat",(240,240,400,440),lambda r,g,b:r>170 and 90<g<175 and b>120 and r-g>40,700) # Rose pink
least(osier,"overTheKitchen",(100,60,580,290),lambda r,g,b:g>100 and b>120 and r<90,18000) # There's a kitchen under the floor
least(osier,"theOldRoll",(180,60,460,290),lambda r,g,b:min(r,g,b)>185 and b>r,450) # Somebody very old, with very white hair
assert ImageChops.difference(osier["theOldRoll"].crop((180,60,460,290)),osier["sheHops"].crop((180,60,460,290))).getbbox()
colors = {k:sum(1 for r,g,b in zip(*[iter(osier["eightLanterns"].crop((180,60,480,290)).tobytes())]*3) if max(r,g,b)>205) for k in (0,)}
assert colors[0]>250, "nobody lit the lanterns"
print("PASS a lake, a pink boat, a kitchen under the floor and everybody home")
fair = capture(("snowThroughTheGate","upTheLane","meetQuoits","meetBodge","aimHere","mindYourThumb","fiveHoops","tinSnowmen","sixLanterns","lampsUpTheLane","parsnipEatsTheTablecloth","theGreatTree","madeByHand","newCoatNewFriend"), width=high_width, route="build/midwinter.txt", index="build/midwinter-points.txt", verify=True)
for name in ("meetQuoits", "meetBodge", "aimHere", "mindYourThumb"):
    least(fair, name, (41,344,600,433), cream, 1220)
snow = lambda r,g,b:b>140 and b>=g>=r and g>115
least(fair,"upTheLane",(0,200,640,440),snow,40000)
least(fair,"snowThroughTheGate",(220,140,420,380),lambda r,g,b:min(r,g,b)>190,500) # It's come under the gate
least(fair,"fiveHoops",(200,120,440,310),lambda r,g,b:r>215 and g>190 and b<190 and r-b>50,150) # A ring, and somewhere to put it
least(fair,"tinSnowmen",(420,120,560,300),lambda r,g,b:max(r,g,b)<60,500) # Five hats
least(fair,"lampsUpTheLane",(200,60,560,290),lambda r,g,b:r>120 and g<100 and b<90,400) # Somebody's coming
least(fair,"theGreatTree",(240,0,440,290),lambda r,g,b:g>r+25 and g>b and g<130,9000)
least(fair,"theGreatTree",(240,0,440,290),lambda r,g,b:max(r,g,b)>200,900) # Every light on it
# Out of the door, with the shed close behind, the lens looks past their right side
least(fair,"newCoatNewFriend",(40,260,200,400),lambda r,g,b:r>150 and g<70 and b<80,5000) # You made that
assert ImageChops.difference(fair["fiveHoops"].crop((0,120,640,400)),fair["tinSnowmen"].crop((0,120,640,400))).getbbox()
print("PASS a gate, five hoops, six lanterns, a very long supper and a red coat")
pot = capture(("notAHouse","floatingTea","bigTeaLeaf","offComesTheCozy","itsATeapot","insideTheTeapot","ringsOfSteam","halfwayRock","mizzle","rumble","herdingClouds","sevenInTheFold","fiveLegs","notHereEither","starAtTheSpoon","numberFive"), width=high_width, route="build/flyingteapot.txt", index="build/flyingteapot-points.txt", verify=True)
china = lambda r,g,b:b>120 and b>r+60 and r<110 and g<150
wool = lambda r,g,b:min(r,g,b)>105 and max(r,g,b)-min(r,g,b)<40
least(pot,"offComesTheCozy",(200,0,440,130),lambda r,g,b:r>170 and g<110 and b<100,1200) # It's come off
least(pot,"offComesTheCozy",(200,170,440,290),china,1500) # And that was under it
least(pot,"insideTheTeapot",(0,60,640,440),lambda r,g,b:b>140 and r<90 and g<140,6000)
least(pot,"ringsOfSteam",(180,180,460,340),china,900)
least(pot,"mizzle",(280,0,480,290),lambda r,g,b:b>r>g and b>110 and r-g>25,4000) # Very purple hair
least(pot,"rumble",(160,20,460,290),lambda r,g,b:b>r+15 and 55<r<130 and b<190,20000) # All cloud, and a nose
least(pot,"sevenInTheFold",(160,180,640,360),wool,5000)
least(pot,"fiveLegs",(240,0,440,170),lambda r,g,b:r>220 and g>200 and 100<b<205,8000) # Found you
least(pot,"notHereEither",(180,20,460,290),lambda r,g,b:r>170 and g<110 and b<100,350) # Crossed out, all four
least(pot,"numberFive",(120,0,560,330),lambda r,g,b:r>220 and g>200 and 100<b<205,900) # Up you go
assert ImageChops.difference(pot["itsATeapot"].crop((160,60,480,380)),pot["numberFive"].crop((160,60,480,380))).getbbox()
print("PASS a cozy that comes off, a teapot, twelve rings, seven sheep and five legs")
sea = capture(("whereTo","dripEnd","dabble","tiddle","threeGutters","waterspout","mrsSpout","bilge","highTide","boing","somebodyHasHiccups","muchBetter","numberSix"), width=high_width, route="build/fellup.txt", index="build/fellup-points.txt", verify=True)
wet = lambda r,g,b:b>140 and g>95 and r<130 and b>r+50
least(sea,"whereTo",(170,180,470,350),lambda r,g,b:r>230 and 170<g<230 and b<130,300) # Drip End, in gold
least(sea,"dripEnd",(130,40,640,150),wet,18000) # The sea, on the ceiling
least(sea,"dabble",(180,0,460,290),lambda r,g,b:r>190 and g>130 and b<110,5000) # Umbrella for a hat
least(sea,"tiddle",(180,0,460,290),lambda r,g,b:r>190 and 60<g<150 and b<90,1500) # That's a lot of hair
least(sea,"waterspout",(200,40,460,330),wet,9000)
least(sea,"mrsSpout",(0,0,560,290),lambda r,g,b:140<r and 70<g<150 and b<110 and r>g+40,20000) # A pan as big as a house
least(sea,"highTide",(300,150,640,400),lambda r,g,b:r>190 and g<190 and b>140,400) # Pink, and bouncy
least(sea,"boing",(60,40,240,420),lambda r,g,b:r>130 and g<90 and b<90,4000) # Red stripes, all the way up
least(sea,"muchBetter",(120,20,560,290),lambda r,g,b:r>140 and 90<g<200 and b<100,20000) # That's one fish
assert ImageChops.difference(sea["dripEnd"].crop((0,60,640,400)),sea["highTide"].crop((0,60,640,400))).getbbox()
print("PASS a sea on the ceiling, five jellyfish, and a fish without any hiccups")
bell = capture(("fiveMoreMinutes","dawdle","missThimble","late","onlyThree","weAreALine","grub","mrPockets","wheeee","longHallway","comeInAtOnce","justItsVoice","numberSeven"), width=high_width, route="build/playtime.txt", index="build/playtime-points.txt", verify=True)
least(bell,"fiveMoreMinutes",(170,150,470,380),lambda r,g,b:r>230 and 170<g<230 and b<130,300) # Dawdle, in gold
assert ImageChops.difference(bell["dawdle"].crop((0,60,640,400)),bell["weAreALine"].crop((0,60,640,400))).getbbox()
least(bell,"weAreALine",(0,60,640,300),lambda r,g,b:r>190 and 110<g<165 and 80<b<130,6000) # A school, with a roof on
least(bell,"dawdle",(0,100,640,400),lambda r,g,b:r>215 and g>215 and b>225,4500) # Clouds. They used to look like rocks
least(bell,"late",(100,20,560,290),lambda r,g,b:r>230 and g>200 and b>215,15000)
least(bell,"wheeee",(0,0,640,480),lambda r,g,b:r>225 and 170<g<215 and b<110,700) # The bell, and somebody in it
least(bell,"longHallway",(0,100,640,400),lambda r,g,b:90<r<150 and 140<g<190 and b>170,3500)
least(bell,"justItsVoice",(100,0,560,290),lambda r,g,b:r>230 and 170<g<225 and b<110,500) # Glasses
least(bell,"justItsVoice",(100,0,560,290),lambda r,g,b:100<r<210 and b>r+20 and g>r,17000) # And all that wind
least(bell,"numberSeven",(120,0,560,330),lambda r,g,b:r>220 and g>200 and 100<b<205,1200)
print("PASS six small clouds in a line, a seesaw, and a wind with glasses on")
over = capture(("holdOnToYourHat","topsy","goodbye","shoesForYourHead","helloAtLast","theOtherWayUp","sevenLanterns","numberEightLeans","numberEightWinks","grandBallroom","uncleLoft","mayIHaveThisOne","numberEight"), width=high_width, route="build/topsy.txt", index="build/topsy-points.txt", verify=True)
least(over,"holdOnToYourHat",(170,130,470,400),lambda r,g,b:r>230 and 170<g<230 and b<130,300) # Topsy, in gold
least(over,"topsy",(0,0,640,130),lambda r,g,b:90<r<150 and 75<g<130 and 135<b<185,9000) # That's the street. It's on the ceiling
least(over,"topsy",(0,60,640,290),lambda r,g,b:r>225 and 110<g<185 and 90<b<145,12000) # And that's the evening
assert ImageChops.difference(over["topsy"].crop((0,60,640,400)),over["theOtherWayUp"].crop((0,60,640,400))).getbbox()
# A very good lantern stays bright on both sides of a swing.
for name in ("numberEightLeans", "numberEightWinks"):
    least(over,name,(200,60,440,290),lambda r,g,b:r>225 and g>200 and 90<b<190,9000)
least(over,"grandBallroom",(0,220,640,420),lambda r,g,b:r>215 and g>195 and 180<b<235,9000) # Somebody's polished it
least(over,"mayIHaveThisOne",(100,0,560,290),lambda r,g,b:150<r<235 and 105<g<180 and b<90,9000) # Brass
print("PASS supper backward, a town on the ceiling, and a Chandelier that can count to three")
def colorful(picture, box): # How much of it isn't gray
    pixels = list(picture.crop(box).getdata())
    return sum(max(p) - min(p) > 40 for p in pixels) / len(pixels)
tongue = capture(("justSayUm","um","whatsername","differentThursday","hatAfterAll","notTheSame","twoTheSame","aQuarterOfIt","allOfIt","biggerInside","youreHot","youCameForMe","underTheRug","flops","numberNine"), width=high_width, route="build/um.txt", index="build/um-points.txt", verify=True)
for name in ("differentThursday", "hatAfterAll"):
    least(tongue, name, (41,344,600,433), cream, 1220)
gray, some, all_of_it = (colorful(tongue[n], (0, 130, 640, 290)) for n in ("whatsername", "twoTheSame", "allOfIt"))
assert gray < .12 < .2 < some < .6 < all_of_it, (gray, some, all_of_it) # It comes back a bit at a time
least(tongue,"um",(0,150,640,420),lambda r,g,b:55<r<110 and 70<g<125 and 130<b<200,5000) # They're all face down, whichever side you're on
least(tongue,"twoTheSame",(0,60,640,290),lambda r,g,b:90<r<170 and 170<g<225 and 80<b<160,9000) # KITES!
least(tongue,"youCameForMe",(180,60,460,290),lambda r,g,b:r>220 and g>205 and 140<b<215,6000) # The one who went first
least(tongue,"flops",(180,0,560,290),lambda r,g,b:r>195 and 180<g and 150<b<225,6000) # Somebody's favorite
print("PASS eight cards that keep a secret, an island that comes back a quarter at a time, and a rabbit")
skyful = capture(("somethingLoud","everybodyCame","theDarkBit","justEyes","shhh","doYouKnowWhatElse","sayItWithUs","hereICome","everythingThereIs","joinThemUp","whatsItCalled","theOnesThatAreUs"), width=high_width, route="build/hereicome.txt", index="build/hereicome-points.txt", verify=True)
def twinkling(picture, box): # Small bright things, on something dark
    return sum(min(p) > 120 for p in picture.crop(box).getdata())
before, after = twinkling(skyful["sayItWithUs"], (240, 0, 400, 40)), twinkling(skyful["hereICome"], (320, 0, 640, 200))
assert after > 250, (before, after) # The whole sky, not some of it
least(skyful,"doYouKnowWhatElse",(180,60,460,280),lambda r,g,b:90<r<190 and 80<g<175 and 150<b<250 and b>r+25,9000) # Purple, and bursting
least(skyful,"theDarkBit",(0,120,640,260),lambda r,g,b:40<r<130 and 35<g<120 and 70<b<200 and b>r+20,20000) # Some very good rocks
least(skyful,"joinThemUp",(60,70,600,360),lambda r,g,b:r>180 and g>170 and b>120,260) # Seven stars, and dots between them
assert ImageChops.difference(skyful["everythingThereIs"], skyful["theOnesThatAreUs"]).crop((280, 60, 480, 200)).getbbox() # They've moved to where they were put
print("PASS ten numbers, a skyful of stars and nine that are yours")
outing = capture(("pipKnowsYou","onAnOuting","cloudFallenDown","waterInAHole","hungProperly","bigStoneHoot","havingASit","hotDinners","allGotNames","goesInAndOut","cameForSupper","everybodyHeard"), width=high_width, route="build/dayout.txt", index="build/dayout-points.txt", verify=True)
least(outing,"cameForSupper",(200,20,440,200),lambda r,g,b:b>r+30 and b>70 and r<110,3000) # A nightcap, going up
least(outing,"cameForSupper",(300,40,640,200),lambda r,g,b:r>120 and g<95 and b<95 and r>g+45,900) # And a scarf that won't hang down
least(outing,"hotDinners",(180,20,460,280),lambda r,g,b:r>150 and 50<g<150 and b<90 and r>g+50,6000) # Grub, near a volcano
least(outing,"cloudFallenDown",(0,150,300,290),lambda r,g,b:b>110 and abs(r-g)<30 and b>r+15 and r>60,6000) # Rumble, being a snowman
distinct_views(outing, 12)
print("PASS nine visitors, one opinion and somebody for supper")
lessons = capture(("overTheStile","auntieBillow","offTheTopStep","aLovelyTurnip","someGlasses","mindTheCurtains","howBigIsCinder","tallerThanTheDoor","bigOnTheBell"), width=high_width, route="build/flyinglessons.txt", index="build/flyinglessons-points.txt", verify=True)
teal = lambda r,g,b:r<90 and g>110 and b>110 and abs(g-b)<50
least(lessons,"overTheStile",(80,280,230,430),teal,1500) # Somebody small, at your side
least(lessons,"offTheTopStep",(200,180,440,340),teal,700) # And up in the air
least(lessons,"aLovelyTurnip",(150,230,240,300),lambda r,g,b:r>130 and b>130 and g<120,60) # A turnip
least(lessons,"mindTheCurtains",(60,120,300,300),lambda r,g,b:r>200 and 110<g<190 and b<90,900) # Wings, by a lamp
little, big = (sum(map(lambda p:teal(*p), lessons[k].crop((200,40,460,290)).getdata())) for k in ("howBigIsCinder","tallerThanTheDoor"))
assert big > 1.6*max(little,1), (little,big) # Taller than the door
least(lessons,"auntieBillow",(180,20,480,290),lambda r,g,b:r>150 and g<110 and b<90,4000)
distinct_views(lessons, 9)
print("PASS three lessons, one turnip and somebody big")
late = capture(("whoAreTheLampsFor","thereIsAKettle","theFastOnes","waxAndStamp","notMuchOfIt","aCrinkle","asFarAsTheLight","aBiggerBasket","theyAllFit","somebodyLitTheirs"), width=high_width, route="build/postroads.txt", index="build/postroads-points.txt", verify=True)
least(late,"theFastOnes",(230,60,480,240),lambda r,g,b:r>190 and 120<g<190 and b<150 and r>b+60,1500) # A shell, close to
least(late,"theFastOnes",(320,60,460,150),lambda r,g,b:b>120 and r<90,150) # And a hat
least(late,"waxAndStamp",(210,240,460,360),lambda r,g,b:r>240 and g>230 and b>200,12000) # One letter to look at
assert ImageChops.difference(late["notMuchOfIt"], late["asFarAsTheLight"]).crop((300, 160, 640, 400)).getbbox() # There's more road than there was
least(late,"asFarAsTheLight",(150,250,640,470),lambda r,g,b:r>140 and g>130 and b>150 and b>=r-6 and abs(r-g)<30,20000)
least(late,"theyAllFit",(150,60,500,280),lambda r,g,b:r>190 and 130<g<210 and b<110,300) # Six roads, all to one place
least(late,"somebodyLitTheirs",(400,240,640,330),lambda r,g,b:r>190 and g>130 and b<140,20) # A long way off
distinct_views(late, 10)
print("PASS one snail, nine lamps and somebody a long way off")
warm = capture(("myBestHandwriting","mindThePaving","warmAsToast","tailPlease","threeAahs","ting","whatWouldItLike","againAgain","onlyForAMinute","afterUp","everybodyCopies","aVerySmallClass","readItAgain","allInARow","itsUs"), width=high_width, route="build/warmrock.txt", index="build/warmrock-points.txt", verify=True)
brassy = lambda r,g,b:r>170 and 110<g<215 and b<110 and r>b+80
least(warm,"readItAgain",(200,60,460,290),brassy,4000) # Parcel, all of them, with a head on
least(warm,"tailPlease",(200,60,520,290),lambda r,g,b:r<100 and g<95 and 45<b<120 and abs(r-g)<25,3000) # Nan's as black as coal
least(warm,"aVerySmallClass",(200,40,460,290),lambda r,g,b:r>190 and g>160 and b<120,300) # Smudge is yellow
least(warm,"aVerySmallClass",(0,40,260,300),lambda r,g,b:b>140 and r>100 and g<r and b>g+30,900) # Doze isn't
assert ImageChops.difference(warm["ting"], warm["againAgain"]).crop((200, 100, 460, 290)).getbbox()
least(warm,"itsUs",(180,100,460,280),lambda r,g,b:r>190 and g>130 and b<150,120) # Nine of them, a long way off
# Between lessons the pools should be visible past Nan's folded wings.
least(warm,"afterUp",(268,171,543,338),lambda r,g,b:b>110 and g>100 and b>r+25 and g>r+15,2800)
distinct_views(warm, 15)
print("PASS six dragons, three small ones and somewhere to be home")
kinds = capture(("sixBlankPages","somebodysAtTheFerry","countsTheLetters","withoutLooking","itsOctober","theNicestThing","veryLongTowel","aGardenOfFrost","twiceTheSize","everybodyKeepStill","nobodyKeptStill","seeAlsoEverybody","rustyHome","steamOnTheLeft","steamOnTheRight","fizzHome","sleetHome"), width=high_width, route="build/sixkinds.txt", index="build/sixkinds-points.txt", verify=True)
for name in ("rustyHome", "steamOnTheLeft", "steamOnTheRight", "fizzHome", "sleetHome"):
    least(kinds, name, (41,344,600,433), cream, 1220)
# A puff once covered an eye. Waiting let Cinder catch up and flipped
# the entire close-up. Check the pupils as well as the moving steam.
for name in ("rustyHome", "steamOnTheLeft", "steamOnTheRight", "fizzHome", "sleetHome"):
    eyes = (315,112,417,159)
    least(kinds, name, eyes, lambda r,g,b: r<80 and g<75 and b<95, 460)
    if name not in ("fizzHome", "sleetHome"):
        assert pixels_in(kinds[name], eyes, lambda r,g,b: r>200 and min(g,b)>177) < 420, name
brass = lambda r,g,b:r>60 and g>.65*r and b<.55*r
rusty = lambda r,g,b:r>60 and g<.55*r and b<.62*r
least(kinds,"countsTheLetters",(170,40,560,310),brass,7000) # Parcel, after dark, and very much there
least(kinds,"withoutLooking",(170,40,560,310),lambda r,g,b:40<b<110 and r<90 and g<75 and b>g+8,30000) # Nan's as black as coal
least(kinds,"itsOctober",(170,40,560,310),rusty,7000) # Rusty is
least(kinds,"theNicestThing",(170,40,560,290),rusty,7000)
least(kinds,"veryLongTowel",(170,40,560,310),lambda r,g,b:b>120 and r>95 and abs(r-g)<30 and b>r,5000) # Fizz, and most of a towel
least(kinds,"aGardenOfFrost",(170,40,560,310),lambda r,g,b:b>150 and g>110 and r<170,12000) # Sleet
least(kinds,"twiceTheSize",(140,0,600,310),lambda r,g,b:b>170 and 110<g<210 and r<130,8000) # Bluebell, with Cinder out of the way
least(kinds,"everybodyKeepStill",(0,60,640,280),lambda r,g,b:b>140 and r<130 and g<190 and b>r+40,5000) # All six of them
least(kinds,"everybodyKeepStill",(0,60,640,280),lambda r,g,b:r>140 and g<90 and b<80,2000)
# The cape can also be red. Look for Rusty above and to the right
# of the easel, between Nan and Sleet, clear of Fizz's near wing.
least(kinds,"everybodyKeepStill",(320,132,393,223),lambda r,g,b:r>78 and r>1.65*g and b<.68*r,475)
distinct_views(kinds, 17)
print("PASS six kinds of dragon, and nobody kept still")
wings = capture(("itSaysStuck","practicingOnTheHill","mindTheLeaves","onTopOfAllTheCloud","nobodyToldTheGeese","twoHedgehogsAndAPicnic","rightOverTheTop","notLooking","somebodyLittleCrying","fourLabels","mindTheDrawers","veryPoliteAboutIt","onlyABitOfRain","halfARainbow","allTheSameHeight","wouldYouLikeASandwich","snowInWhateverMonthItIs","itWasACupboard"), width=high_width, route="build/wings.txt", index="build/wings-points.txt", verify=True)
least(wings,"nobodyToldTheGeese",(0,60,640,420),lambda r,g,b:g>140 and g>r+12 and g>b+6,1200) # Green, for the ones you've been through
least(wings,"onTopOfAllTheCloud",(0,280,640,420),lambda r,g,b:r>120 and g>120 and b>r+8,40000) # It's cloud all the way down
least(wings,"mindTheDrawers",(160,10,500,240),lambda r,g,b:min(r,g,b)>205,14000) # Flannel's very white
least(wings,"halfARainbow",(100,20,420,240),lambda r,g,b:r>190 and g<120 and b<110,500)
least(wings,"halfARainbow",(100,20,420,240),lambda r,g,b:b>190 and r<120 and 130<g<190,300)
least(wings,"wouldYouLikeASandwich",(60,40,560,240),lambda r,g,b:r>140 and g<90 and b<90,2500) # A tartan blanket
distinct_views(wings, 18)
print("PASS on top of all the cloud, and down again with a goose")
peak = capture(("sixDays","theStormPost","overTheRound","fiveSqualls","holdSteady","tilesGoingRound","hail","darkestJustBefore","dudgeon","itsClosing","fromTheFlash","howManyBeats","rightOverhead","itLetsGo","neverTouchedUs","threeHundredYearsBelow","whatWasLeft"), width=high_width, route="build/peak.txt", index="build/peak-points.txt", verify=True)
distinct_views(peak, 17)
least(peak,"darkestJustBefore",(0,60,640,420),lambda r,g,b:r<110 and g<110 and b<140,90000) # It's dark up there
least(peak,"itLetsGo",(0,60,640,420),lambda r,g,b:r>150 and r>b+15,60000) # And then it isn't
least(peak,"howManyBeats",(150,60,490,330),lambda r,g,b:b>190 and r>150,2500) # Five of them, all lit
least(peak,"theStormPost",(160,0,560,290),lambda r,g,b:r<80 and g<60 and b<60,700) # Cut deep
print("PASS five squalls, one storm, and your name on a post")

# The kite leads this rescue. Furl stays above the rider's collar. Both
# pipes and melody have shape cues for travelers playing without sound.
cross_names = "bothFeetOffTheGround theTailOfTheKite bestSoFar threadTheNeedle acrossTheWind ourFirstTime aRedBow catchTheString holdOnTight theQuietWay redSails insideTheCloud theKiteKeeper readingMusic theWayHome oneMoreNote laundryChute letGo sunOnAString".split()
cross = capture(cross_names, width=480, route="build/crosswinds.txt",
                index="build/crosswinds-points.txt", verify=True)
assert len({im.tobytes() for im in cross.values()}) == len(cross_names)
least(cross, "catchTheString", (40, 48, 500, 340),
      lambda r,g,b: r > 164 and g < 90 and b < 90, 2100)
least(cross, "redSails", (154, 52, 425, 210),
      lambda r,g,b: r > 166 and g < 91 and b < 86, 460)
least(cross, "holdOnTight", (215, 216, 247, 277),
      lambda r,g,b: r > 210 and 107 < g < 201 and 85 < b < 165, 26)
least(cross, "theKiteKeeper", (190, 65, 445, 290),
      lambda r,g,b: r > 210 and 107 < g < 201 and 85 < b < 165, 430)
for x,y in [(228,107), (320,231), (413,169)]:
    least(cross, "readingMusic", (x-19,y-19,x+19,y+19),
          lambda r,g,b: r > 160 and g < 90 and b < 96, 300)
assert ImageChops.difference(cross["theWayHome"], cross["oneMoreNote"]).crop((180,50,425,288)).getbbox()
print("PASS two flights, the red kite, Furl aboard, mill door, score and secret")

# On a flight from the cottage the saved room is still the Dragon House.
# Require actual sky, wings and a visible traveler at both ends. HUD text
# alone used to pass the scripted flight over an empty navy rectangle.
roost_names = ("markedInChalk holdThePost blueSlates firstMorning aHighDoor sixBeds sixBedMap parcelPost "
               "roomToLand addressedToHim theLittleBell noDeliveries aLightOutside anotherKey "
               "theSchoolBell flyingWithNan sixLittleLights homeWithNan keysInTheMorning "
               "upByTheLoom nearTheStars roundTheCorner firstWater alreadyWatered notJustYet "
               "oneMorePie oneForDilly frontRow wheelsForTor twoDoorKeys twoHats threeOutWalking "
               "longTin bothHatsBack homeForPie riverPie").split()
room = capture(roost_names, width=480, route="build/roost.txt",
               index="build/roost-points.txt", verify=True)
assert len({im.tobytes() for im in room.values()}) == len(roost_names)
least(room, "notJustYet", (92,268,426,300), amber, 760)
least(room, "notJustYet", (324,433,422,460), cream, 220)


def home_after_the_walk(views):
    # Tor's hair and both eyes must remain below the top of the shot.
    least(views, "wheelsForTor", (280,85,354,148), lambda r,g,b:r>190 and g>125 and b<r-30, 1130)
    # Juniper turns to offer her sandwiches. Keep the river bend in view.
    least(views, "twoHats", (303,115,377,220), lambda r,g,b:r>96 and r>1.28*g and g>b, 4700)
    least(views, "longTin", (414,136,591,172), lambda r,g,b:r<130 and b>175 and g>154, 3260)
    least(views, "homeForPie", (319,120,604,200), lambda r,g,b:r<68 and g<78 and b<95, 2300)
    least(views, "riverPie", (31,337,611,392), lambda r,g,b:min(r,g,b)>205, 2740)


home_after_the_walk(room)
# The brass tube clears the traveler's head. A drop appears on the first label and survives reload.
least(room, "nearTheStars", (304,188,332,209), lambda r,g,b: r>186 and g>119 and b<100, 365)
for marker in ("firstWater", "alreadyWatered"):
    least(room, marker, (323,210,344,244), lambda r,g,b: r>231 and g>198 and 130<b<170, 170)
    beads = pixels_in(room[marker], (323,210,344,244), lambda r,g,b: r<120 and g>185 and b>213)
    assert (beads > 24 if marker == "alreadyWatered" else beads == 0), (marker, beads)
least(room, "sixBedMap", (341,144,590,245), lambda r,g,b: r > 219 and g > 205 and 166 < b < 236, 950)
least(room, "aHighDoor", (165,51,451,330), lambda r,g,b: g > 73 and r < 86 and b > 83, 11000)
least(room, "addressedToHim", (191,68,430,274), lambda r,g,b: r > 164 and g > 105 and b < 72, 4600)
least(room, "theSchoolBell", (166,60,475,280), lambda r,g,b: r < 57 and b < 78 and g < 52, 4400)
for name, box, count in [("flyingWithNan", (300,106,555,294), 2200),
                         ("sixLittleLights", (35,140,333,345), 4600)]:
    least(room, name, box, lambda r,g,b: r > 151 and 52 < g < 168 and b < 90 and r > g+65, count)
least(room, "sixLittleLights", (40,65,600,178), lambda r,g,b: b > 122 and g > 145 and r+12 < b, 9600)
for name in ("roomToLand", "homeWithNan"):
    least(room, name, (118,109,359,393), lambda r,g,b: r > 111 and g < 74 and b > 41, 1400)
for x in (229, 262):
    least(room, "keysInTheMorning", (x-11,143,x+13,181), lambda r,g,b: r > 171 and g > 126 and b < 115, 72)
print("PASS a lit door, both visitors, flight from home, two arrivals and two keys")

# A leg in the dark, guarded delivery and the first evening. The rider
# should stay above the controls even at the bottom of a defensive dive.
post_names = ("sixReplies theOtherWay nightInstructions overTheFerry togetherOnTheStep "
              "snaplock underTheWing theBrassGuard oneTicket underTheHandle theHoods "
              "signalInTheDark aSmallHand throughTheStairs aFalseDive inTheirHands "
              "downToTheWater inTheMorning lastLine everyWindow byReturn aCopyForJoss theOtherSide").split()
outgoing = capture(post_names, width=480, route="build/nightpost.txt",
                   index="build/nightpost-points.txt", verify=True)
assert len({im.tobytes() for im in outgoing.values()}) == len(post_names)
def brass_wing(r,g,b):
    return r > 188 and 96 < g < 220 and b < 133 and r > g+39
def warm_light(r,g,b):
    return r > 222 and g > 146 and b < 155
least(outgoing,"overTheFerry",(78,113,383,370),brass_wing,2000)
least(outgoing,"togetherOnTheStep",(98,91,476,389),brass_wing,3200)
least(outgoing,"snaplock",(135,212,358,388),brass_wing,820)
least(outgoing,"underTheWing",(120,224,332,385),brass_wing,720)
least(outgoing,"theBrassGuard",(285,123,506,324),lambda r,g,b: g>174 and b>158 and g>r+52,145)
least(outgoing,"aFalseDive",(150,83,392,216),brass_wing,960)
for x in (145,320,495):
    box = (x-43,139,x+43,258)
    def lit_glass(r,g,b):
        return r>220 and g>146 and b<205
    bright = pixels_in(outgoing["signalInTheDark"],box,lit_glass)
    dim = pixels_in(outgoing["theHoods"],box,lit_glass)
    assert bright > dim+225,(x,bright,dim)
least(outgoing,"oneTicket",(158,89,393,277),warm_light,1650)
least(outgoing,"aSmallHand",(141,63,410,281),lambda r,g,b: g>170 and b>209 and r+18<b,1950)
least(outgoing,"lastLine",(141,110,492,298),lambda r,g,b:r>224 and g>201 and b>147,3300)
least(outgoing,"theOtherSide",(151,76,391,232),lambda r,g,b: b>166 and g>113 and r+50<b,1950)
for x in (133,200,271,370,440,507):
    box = (x-35,134,x+35,258)
    windows = pixels_in(outgoing["inTheMorning"],box,warm_light)
    dark = pixels_in(outgoing["inTheirHands"],box,warm_light)
    assert windows > dark+60,(x,windows,dark)
least(outgoing,"everyWindow",(340,46,530,170),lambda r,g,b:r>222 and g>198 and b>144,950)
print("PASS the rider below the sweep, high above a feint, three lamps, the last line and six lit houses")

# Read the evidence by shape. The two keys should have different
# teeth. Keep both the ink and the crescent above the conversation.
def river_budget(rows):
    town = [r for r in rows if int(r['area']) == 0]
    assert len(town) > 4000
    for name, limit in (("tris", 43000), ("actor_tris", 9700)):
        values = sorted(int(row[name]) for row in town)
        busy = values[len(values)*95//100]
        print("Brindlewick case", name, busy, "of", limit)
        assert busy <= limit, (name, busy, limit)
clue_names = ("blueAwning washingInk sixPockets wetFootprints sugarMold oneOnAStick "
              "aWetPocket chalkStep highGuard stepBackAcross falseTap secondStroke "
              "inkStaysDry twoAccounts stickyTeeth chairsForThree notQuiteTheft "
              "missingTooth roomForTor travellingRiver lookingOver bothBridges").split()
case = capture(clue_names, route="build/casebook.txt", index="build/casebook-points.txt",
               width=480, verify=True, metrics=river_budget)
assert len({p.tobytes() for p in case.values()}) == len(case)
def brass_key(r,g,b):
    return r > 200 and 104 < g < 236 and b < 146
least(case,"washingInk",(236,136,409,243),lambda r,g,b: r>215 and g>206 and b>179,3500)
least(case,"wetFootprints",(279,128,458,269),brass_key,175)
least(case,"oneOnAStick",(197,71,532,235),lambda r,g,b:r>181 and g<76 and b<129,5000)
least(case,"inkStaysDry",(205,74,464,207),brass_key,2500)
least(case,"inkStaysDry",(270,133,374,244),lambda r,g,b:r<100 and 46<g<130 and b>92,780)
least(case,"twoAccounts",(279,90,602,331),lambda r,g,b:r>211 and g>192 and b>147,46000)
for x in (148,256,359,474):
    least(case,"chairsForThree",(x-41,99,x+42,214),lambda r,g,b:r>126 and r>g*1.24 and r>b*1.37,320)
least(case,"missingTooth",(252,78,388,234),lambda r,g,b:r>208 and g>153 and b<150,700)
for name in ("travellingRiver", "lookingOver"):
    least(case,name,(217,192,444,301),brass_key,680)
from PIL import ImageChops
changed = ImageChops.difference(case["travellingRiver"],case["lookingOver"])
assert pixels_in(changed,(137,79,520,202),lambda r,g,b:r+g+b>118)>1200
print("PASS brass and sugar keys, heel, four faces, drawing and moving exhibition")

# The doors and all four samples should be visible from ordinary play.
# Check the shape of the evidence as well as the captions below it.
def west_budget(rows):
    rooms = [r for r in rows if int(r["area"]) == 124]
    assert len(rooms) > 800
    for field, maximum in (("tris", 34200), ("actor_tris", 5000), ("calls", 100)):
        top = max(int(row[field]) for row in rooms)
        print("West Window", field, top, "of", maximum)
        assert top <= maximum, (field, top, maximum)


west_names = ("aBlueDoor westMorning littleSeal westSix oneShadow bothShadows windingKey coatLoops balloonClaim lastShift "
              "fiveOunces westJournal wrongNumber twoStars buttonsOnThread numberNine westPorter fiveMinutes inscription isel "
              "linen aSpareCup teaWithPosy warmPaws clockRuns aboveTheDoor").split()
west = capture(west_names, route="build/midnight.txt", index="build/midnight-points.txt",
               width=480, verify=True, metrics=west_budget)
assert len({pic.tobytes() for pic in west.values()}) == len(west)


def bright_teal(r, g, b):
    return g > 174 and b > 174 and r < 167


def gold_thread(r, g, b):
    return r > 145 and g > 99 and r > b*1.55 and g > b*1.27


# Five buttons. Two, seven and nine studs on the three slate entries.
for x in (211, 266, 319, 373, 425):
    least(west, "coatLoops", (x-21, 158, x+21, 207), gold_thread, 535)
for y, studs in [(108, 2), (188, 7), (252, 9)]:
    box = (199, y-21, 249, y+22)
    least(west, "lastShift", box, gold_thread, 30*studs)
least(west, "fiveOunces", (206, 176, 426, 285), lambda r,g,b: r>222 and g>202 and b>159, 2800)
least(west, "balloonClaim", (260, 105, 402, 214), lambda r,g,b: r>g*1.7 and r>b*1.3 and r>83, 420)
least(west, "oneShadow", (187, 145, 213, 223), bright_teal, 125)
least(west, "bothShadows", (136, 145, 188, 210), bright_teal, 120)
least(west, "clockRuns", (175, 243, 213, 313), gold_thread, 480)
least(west, "fiveMinutes", (250, 74, 390, 244), gold_thread, 730)
least(west, "linen", (3, 226, 159, 278), lambda r,g,b: g>77 and g>b*1.38 and g>r*1.25, 673)
least(west, "teaWithPosy", (65, 65, 207, 211), lambda r,g,b: b>152 and g>145 and r>134 and b>=r, 612)
least(west, "warmPaws", (131, 122, 195, 224), lambda r,g,b: b>165 and g>147 and r>145 and b>=r, 198)
least(west, "aboveTheDoor", (318, 111, 391, 179), bright_teal, 520)
least(west, "aboveTheDoor", (339, 175, 389, 219), lambda r,g,b: r>83 and r>g*1.7 and r>b*1.25, 222)
print("PASS five buttons, slate, receipts, ticket, both hands, letter, quilt, tea and the window from the square")


def yard_budget(rows):
    floor = [r for r in rows if int(r["area"]) == 125]
    assert len(floor) > 1550 and max(int(r["actors"]) for r in floor) >= 4
    for field, maximum in (("tris", 39000), ("actor_tris", 9000), ("calls", 108), ("room_bytes", 220*1024)):
        top = max(int(row[field]) for row in floor)
        print("Drill yard", field, top, "of", maximum)
        assert top <= maximum, (field, top, maximum)


def save_events(frames, requests):
    from save_report import analyze, rows

    analyze(frames, requests)
    events = list(rows(requests))
    assert len(events) >= 35 and any(r["area"] == "125" for r in events)
    assert {"title", "travel", "activity"} <= {r["trigger"] for r in events}
    bad = requests.with_name("bad.csv")
    for sample in (events[:-1], events + events[-1:], [dict(events[0], durable=0)] + events[1:],
                   [dict(events[0], dir_sync_ms=1e7)] + events[1:]):
        with bad.open("w", newline="") as out:
            writer = csv.DictWriter(out, fieldnames=events[0])
            writer.writeheader()
            writer.writerows(sample)
        try:
            analyze(frames, bad)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted incomplete, duplicate or failed save evidence")


yard_names = ("dotNeedsAHand halfALamp reedPreview bellPreview antlersUp firstCut twoGuards lastWatch "
              "takeTheWeight bothRopes moonBoards sunBoards lookingBack namesInWood "
              "keepTheLight carryTheFlame steadyHands oneMoreStep dotWasHere cleanBoots "
              "theFarShield aFalseCut callOfGuard wickStillLit handsAroundIt").split()
yard = capture(yard_names, route="build/yard.txt", index="build/yard-points.txt",
               width=480, verify=True, metrics=yard_budget, save_times=save_events)
assert len({pic.tobytes() for pic in yard.values()}) == len(yard)


def lit_wicks(views):
    fire = lambda r,g,b:r>190 and g>125 and b<r-30
    # Both lamps stay on the mat before, during and after the guard.
    for k in ("theFarShield", "aFalseCut", "callOfGuard", "wickStillLit"):
        for x in (249,389):
            least(views, k, (x-12,250,x+12,284), fire, 76)
    least(views, "callOfGuard", (261,18,389,43), fire, 238)
    # Keep the L button separate from the word, not the preceding wait cue.
    assert pixels_in(views["callOfGuard"], (286,20,300,42), fire) < 12
    # The printed line has warm edges and a brighter core. Check both
    # here so a palette used by another journey cannot change the test.
    edges = lambda r,g,b:r>183 and b>143 and g>180
    core = lambda r,g,b:min(r,g,b)>205
    least(views, "oneMoreStep", (24,430,606,462), edges, 712)
    # "I've got it. One more step!" starts and ends inside these bands.
    # A longer instruction in the same panel must not stand in for it.
    cue = views["oneMoreStep"]
    bands = (175,200,222,255,300,339,385,422,452,588)
    counts = [pixels_in(cue, (a,431,b,459), core) for a,b in zip(bands,bands[1:])]
    assert counts[0] + counts[-1] < 6 and all(n > floor for n,floor in
        zip(counts[1:-1], (48,90,105,94,117,81,50), strict=True)), counts
    for k in ("keepTheLight", "carryTheFlame"):
        least(views, k, (40,140,590,226), core, 2720)


lit_wicks(yard)


def copper(r, g, b):
    return r > 165 and g > 100 and b < .62*g and r > g


def red_coat(r, g, b):
    return r > 90 and r > g*1.8 and r > b*1.5


def ice(r, g, b):
    return b > 172 and g > 165 and r < 157


least(yard, "twoGuards", (246, 140, 334, 247), red_coat, 480)
least(yard, "twoGuards", (425, 92, 494, 193), lambda r,g,b: b > 171 and g > 122 and b > r, 242)
least(yard, "lastWatch", (210, 32, 434, 61), ice, 612)
least(yard, "moonBoards", (243, 182, 379, 266), ice, 150)
least(yard, "sunBoards", (126, 150, 265, 260), copper, 200)
least(yard, "lookingBack", (296, 233, 400, 322), ice, 80)
for name in ("reedPreview", "bellPreview"):
    least(yard, name, (204, 78, 307, 166), copper, 980)
    least(yard, name, (37, 277, 453, 303), ice, 480)
for name in ("takeTheWeight", "bothRopes"):
    least(yard, name, (263, 45, 370, 142), copper, 2100)
    least(yard, name, (167, 135, 250, 222), red_coat, 1060)
    least(yard, name, (385, 108, 445, 206), copper, 271)
    least(yard, name, (229, 128, 280, 190), ice, 100)
print("PASS both drills, guard window, grips, hands, bell, stage times and directory sync")


def pockets_budget(rows):
    fair, shed = [], []
    for r in rows:
        if r["area"] == "104":
            fair.append(r)
        elif r["area"] == "105":
            shed.append(r)
    assert len(fair) > 1200 and len(shed) > 410
    for name, seen, moving, upper in (("Midwinter", fair, 16800, 672), ("Making Shed", shed, 11600, 190)):
        for field, maximum in (("tris", 35500), ("actor_tris", moving), ("calls", 100), ("room_bytes", upper*1024)):
            top = max(int(row[field]) for row in seen)
            print(name, field, top, "of", maximum)
            assert top <= maximum, (name, field, top, maximum)


fox_names = ("threeLooseStrands findersTogether whatItCosts firstCross middleThread lastKnot aLittleSquareShoe "
             "earsPricked twoTapsBack restOfMe hideAndSeek tickingAgain needFlowers guardingTheBloom").split()
fox = capture(fox_names, route="build/pockets.txt", index="build/pockets-points.txt",
              width=480, verify=True, metrics=pockets_budget)
assert len({pic.tobytes() for pic in fox.values()}) == len(fox)
fox_red = lambda r,g,b: r > 134 and g < .77*r and b < 95
aubergine = lambda r,g,b: r < 94 and g < 61 and b < 87
brass = lambda r,g,b: r > 119 and g > 78 and b < 80 and r > 1.23*g
mint = lambda r,g,b: r < 175 and g > 158 and b > 148

for name in ("aLittleSquareShoe", "earsPricked", "twoTapsBack", "tickingAgain"):
    least(fox, name, (273, 92, 376, 168), fox_red, 1220)
    least(fox, name, (249, 182, 299, 222), brass, 231)
    least(fox, name, (295, 239, 370, 273), aubergine, 410)
    least(fox, name, (125, 276, 520, 310), lambda r,g,b: r > 171 and g > 112 and b < 96, 248)
least(fox, "earsPricked", (272, 79, 372, 109), aubergine, 57)
for name in ("restOfMe", "hideAndSeek"):
    least(fox, name, (258, 55, 383, 138), fox_red, 2020)
    least(fox, name, (289, 217, 352, 255), aubergine, 240)
for name in ("firstCross", "middleThread"):
    least(fox, name, (273, 96, 363, 232), mint, 751)
    least(fox, name, (247, 102, 375, 229), fox_red, 1610)
for name in ("findersTogether", "needFlowers"):
    least(fox, name, (220, 68, 420, 109), mint, 190)
least(fox, "twoTapsBack", (141, 362, 475, 405), mint, 640)
print("PASS the loom, the finder list, three answers and the fox from ears to feet")


def weigh_budget(rows):
    room = [r for r in rows if r["area"] == "126"]
    assert len(room) > 1200
    for field, maximum in (("tris", 25200), ("actor_tris", 8400), ("calls", 84),
                           ("room_bytes", 180*1024)):
        top = max(int(r[field]) for r in room)
        print("Weigh house", field, top, "of", maximum)
        assert top <= maximum, (field, top, maximum)


cup_names = ("oneAndOne yellowApron upToTheLight cutItDown turnRound asTallAsSix "
             "theLastNotch tallestOfAll aFishInTheRoof aBowForKit mumsDayOff").split()
cups = capture(cup_names, route="build/thirdcup.txt", index="build/thirdcup-points.txt",
               width=480, verify=True, metrics=weigh_budget)
assert len({pic.tobytes() for pic in cups.values()}) == len(cups)
# Check both blocks and the actual lift. The caption is already up
# while Maud is coming into view. Wait for her apron to clear it.
apron = lambda r,g,b: r > 200 and g > 175 and b < 110
cap = lambda r,g,b: min(r,g,b) > 185 and r > 225 and g > 206
ink = lambda r,g,b: r < 82 and g < 66 and b < 86
least(cups, "oneAndOne", (128,166,210,238), lambda r,g,b: r > 190 and g < 153 and b < 149, 164)
least(cups, "oneAndOne", (390,166,488,238), lambda r,g,b: r < 169 and g > 166 and b > 170, 820)
assert pixels_in(cups["yellowApron"], (291,163,347,260), apron) < 900
least(cups, "upToTheLight", (291,163,347,260), apron, 2140)
least(cups, "cutItDown", (260,200,359,283), apron, 3780)
least(cups, "cutItDown", (265,35,360,77), cap, 1700)
for x in (264,306):
    least(cups, "cutItDown", (x,94,x+41,128), ink, 68)
for x in (125,382):
    least(cups, "turnRound", (x,87,x+114,247), ink, 1830)
for name in ("asTallAsSix", "theLastNotch"):
    least(cups, name, (230,90,450,176), lambda r,g,b: r > 193 and g > 120 and b < 84, 238)
for name in ("aBowForKit", "mumsDayOff"):
    least(cups, name, (245,40,486,167), lambda r,g,b: r > 102 and g < r*.58 and b < r*.71, 1120)
print("PASS both drums, Maud rising, tea together, the measuring door and Kit's fish")


def theatre_budget(rows):
    # Include the whole ascent, the close-up of the cast and a return
    # trip with everything lit. Offstage rooms share the same route.
    rows = list(rows)
    for area, title, minimum, limits in (
            ("100", "Osier", 760, (38400, 8800, 110, 350 * 1024)),
            ("127", "The drowned stage", 1170, (36400, 7100, 108, 260 * 1024))):
        part = [row for row in rows if row["area"] == area]
        assert len(part) >= minimum
        for field, limit in zip(("tris", "actor_tris", "calls", "room_bytes"), limits):
            high = max(int(r[field]) for r in part)
            print(title, field, high, "of", limit)
            assert high <= limit, (title, field, high, limit)


reeds = capture(("theLowerTown theDryLip howToBrace brassLine aFanOfReeds aBoardInTheWings "
                 "theLastToArrive theTicketOnShore aFullHouse theShowStarts anotherShow").split(),
                route="build/footlights.txt", index="build/footlights-points.txt",
                width=480, verify=True, metrics=theatre_budget)
assert len({pic.tobytes() for pic in reeds.values()}) == len(reeds)


def brass(r, g, b):
    return r > 179 and g > 92 and b < 105


def cheeks(r, g, b):
    return r > 166 and r > 1.16 * g and g > 102 and g > b


def warning_line(r, g, b):
    return r > 187 and g < 116 and b < 87


# Visor and flippers stay in view even at the mouth of the stair.
for name in ("theLowerTown", "theDryLip"):
    least(reeds, name, (258,130,378,353), brass, 1310)
least(reeds, "theDryLip", (241,310,382,361), brass, 197)
least(reeds, "howToBrace", (168,104,347,221), brass, 390)
least(reeds, "brassLine", (183,137,533,337), warning_line, 1290)
least(reeds, "aFanOfReeds", (147,147,438,296), warning_line, 830)
least(reeds, "aBoardInTheWings", (20,69,143,165), lambda r,g,b: g>160 and b>132 and r<158, 810)
# Someone in the chair, knees in front of the seat. Rill and Rue above
# the panel, then the singer on her own on a return to the ticket rail.
least(reeds, "theLastToArrive", (296,109,364,174), cheeks, 1080)
least(reeds, "theLastToArrive", (299,243,372,267), lambda r,g,b: r<75 and r+12<b<102, 680)
# Returning from the last seat, see the blue glass and its rim over
# one shoulder. Both the needle and the A label should mention the ticket.
least(reeds, "theTicketOnShore", (243,204,291,257), lambda r,g,b:r < 64 and 52 < g < 96 and 87 < b < 142, 680)
least(reeds, "theTicketOnShore", (243,204,291,257), lambda r,g,b:r > 147 and g > 142 and b < 134, 270)
least(reeds, "theTicketOnShore", (351,15,446,43), lambda r,g,b:r > 219 and g > 213 and b > 178, 232)
least(reeds, "theTicketOnShore", (189,403,480,441), lambda r,g,b:r > 174 and g > 120 and b < 132, 950)
least(reeds, "theShowStarts", (123,122,256,269), lambda r,g,b: b>86 and b>r*1.52 and g>56, 8400)
least(reeds, "theShowStarts", (420,157,516,283), cheeks, 72)
least(reeds, "anotherShow", (210,102,397,216), brass, 416)
print("PASS hood, flippers, charge line, sweep, shutter, front seat, two actors and an encore")


def school_crossings(rows, returns):
    # The short journey used to hit a warm Windmere while the complete
    # trip dropped it for the Spine. Exercise the real prefix on both.
    seen = False
    stops = cold = 0
    for r in rows:
        sent = int(r["paint_bytes"]) + int(r["vertex_bytes"])
        assert 0 <= sent <= int(r["upload_bytes"])
        assert 0 <= int(r["gate_pending"]) <= 129 and not int(r["district_allocs"])
        if int(r["gate_fallback"]):
            cold += 1
        else:
            assert sent <= 128 * 1024 and int(r["gate_pieces"]) <= 6
        if r["source_area"] == "41" and r["area"] == "7":
            assert not seen and r["map_hit"] == "1" and not sent
            seen = True
        if seen:
            assert not sent and not int(r["map_evicted"]), r["frame"]
            if r["area"] == "31" and r["source_area"] != "31":
                assert r["map_hit"] == "1"
                stops += 1
        yield r
    assert seen and stops >= returns and cold <= 1, (seen, stops, cold)
    print("PASS prepared Windmere and", stops, "warm returns to Bellbough")


# At 480 wide look below the captions. The glass roof used to fill
# the screen while the controller could still finish all three bouts.
school = capture(("theGreenArch glassInTheMorning cressCounts theFirstBed feedTheShoot "
                  "jossAgain theSkater aBoatInTheTub watchTheWater hitThePiles aYardOfIce redValve frostOnCopper sunInTheIce bendTheLight printsInFlour "
                  "aBrownPip leafLikeAHand threeHands thePriceOfGlass aMasterInPearl wakesForLettuce shineFromTheSide "
                  "whenTheShellTurns firstCurrent catchTheReturn aLongerTurn beforeTheSpring cuttingsTake littleLunch").split(),
                 route="build/millrace.txt", index="build/millrace-points.txt",
                 width=480, verify=True, metrics=lambda frames: list(room_budget(with_nursery(school_crossings(frames, 1), 2000))))
assert len({pic.tobytes() for pic in school.values()}) == len(school)
def amber_glass(r, g, b):
    return r > 184 and g > 112 and b < 125

def sap(r, g, b):
    return g > 119 and g > r + 11 and b < 158

def ice_shard(r, g, b):
    return b > 160 and g > 125 and r < 153

least(school, "theGreenArch", (114,137,442,353), lambda r,g,b: g>98 and g>r+36 and b>65, 13900)
least(school, "glassInTheMorning", (70,64,590,192), lambda r,g,b: g>131 and b>123 and r<g-8, 22500)
least(school, "cressCounts", (214,37,401,180), lambda r,g,b: r>139 and g<r*.68 and b<88, 4150)
for name in ("feedTheShoot", "aYardOfIce", "bendTheLight"):
    least(school, name, (23,84,340,378), amber_glass, 1380)
# Check the water inside the rim, the red sail, the boat in the other
# channel and a light above the cooled pipe. A wooden lid, the cloak
# and a passing lamp all used to cover parts of the lesson.
least(school, "jossAgain", (155,94,465,286), ice_shard, 17800)
least(school, "jossAgain", (155,94,465,286), lambda r,g,b: r>151 and g<r*.61 and b<87, 411)
least(school, "theSkater", (248,172,348,248), ice_shard, 695)
least(school, "aBoatInTheTub", (234,201,292,258), lambda r,g,b: r>171 and g>130 and b>64 and r>b+28, 85)
least(school, "sunInTheIce", (268,172,345,263), ice_shard, 510)
least(school, "sunInTheIce", (268,172,345,263), lambda r,g,b: r>177 and g>157 and r>b+20, 200)
least(school, "redValve", (154,70,414,345), lambda r,g,b: r>155 and r>1.7*g and b<96, 490)
least(school, "frostOnCopper", (164,86,464,350), ice_shard, 470)
least(school, "printsInFlour", (82,124,277,308), lambda r,g,b: r>167 and g>130 and 64<b<187, 710)
least(school, "aBrownPip", (181,122,394,288), lambda r,g,b: r>150 and g<99 and b<93, 653)
least(school, "leafLikeAHand", (220,12,466,220), sap, 1370)
least(school, "leafLikeAHand", (184,92,317,232), lambda r,g,b: r>139 and g<92 and b<82, 73)
for name in ("shineFromTheSide", "whenTheShellTurns", "beforeTheSpring"):
    least(school, name, (60,79,570,399), lambda r,g,b: r>146 and r>g*1.3 and b<120, 93400)
least(school, "shineFromTheSide", (201,103,328,217), amber_glass, 650)
least(school, "whenTheShellTurns", (180,265,352,401), ice_shard, 1390)
least(school, "beforeTheSpring", (218,109,383,235), sap, 475)
least(school, "cuttingsTake", (145,104,594,307), sap, 1590)
# Follow the two turns, including the instant when Frost can still
# interrupt the return. The brighter chevrons must switch sides.
def current_pictures(school, water):
    def wax(r, g, b):
        return r >= 246 and 212 <= g <= 229 and 118 <= b <= 139
    left, right = (212,277,278,323), (329,274,395,322)
    for name, open_side, closed in (("firstCurrent", left, right), ("catchTheReturn", right, left)):
        least(school, name, open_side, wax, 385)
        assert pixels_in(school[name], closed, wax) < 110, name
        least(school, name, (221,19,603,43), lambda r,g,b: r<165 and g>208 and b>235, 305)
    least(school, "catchTheReturn", (136,82,314,265),
          lambda r,g,b: r>240 and 110<g<127 and 50<b<70, 150)
    least(school, "aLongerTurn", (174,84,355,240), wax, 140)
    cream = lambda r,g,b: r>241 and g>228 and 198<b<226
    rust = lambda r,g,b: r>241 and 138<g<166 and 94<b<123
    hint = lambda r,g,b: r>243 and 191<g<218 and 96<b<119
    flow = lambda r,g,b: 113<r<142 and g>216 and 194<b<224
    # Ice and drift each meet posts on different rows. Undo changes
    # the row. A hint changes only the explanation under the controls.
    for album, name, y, blocked, line in (
            (school, "watchTheWater", 322, False, flow),
            (school, "hitThePiles", 322, False, rust),
            (water, "acrossTheFlow", 229, False, flow),
            (water, "iceInTheReeds", 229, False, hint),
            (water, "theWaterTurns", 192, True, flow)):
        for x in (30,339):
            least(album, name, (x,y-10,x+5,y+10), cream, 83)
        least(album, name, (363,243,603,277), rust if blocked else cream, 235)
        least(album, name, (363,277,603,304), cream if blocked else rust, 235)
        least(album, name, (363,344,602,400), line, 380)
    for album, x, y in ((school, "watchTheWater", "hitThePiles"), (water, "acrossTheFlow", "iceInTheReeds")):
        assert album[x].crop((30,92,346,399)).tobytes() == album[y].crop((30,92,346,399)).tobytes()
current_pictures(school, nursery_pages)
print("PASS opposite shoulders, the second lane, breathing room and a new current after the turn")
print("PASS nursery light, lessons, field signs, the beetle and three clear sparring windows")

# The peaceful answers are on the connected journey, along with the
# belated Frost lesson and a different way of finding the windfall.
for page in ("shadowOfTheCatch", "iceInTheReeds", "twoDrops"):
    least(nursery_pages, page, (20, 84, 340, 376), amber_glass, 350)
least(nursery_pages, "aNoseForApples", (26, 83, 541, 338), lambda r,g,b: g>105 and b>99 and r<154, 2000)
least(school, "wakesForLettuce", (276, 138, 427, 270), lambda r,g,b: g>102 and b>73 and g>r+22, 775)
least(school, "littleLunch", (130, 157, 248, 266), sap, 110)
for page in ("whereItGoes", "safePassage"):
    least(nursery_pages, page, (227, 146, 410, 248), lambda r,g,b: r>95 and g>r and b<116, 50)
assert nursery_pages['whereItGoes'].tobytes() != nursery_pages['safePassage'].tobytes()
print("PASS a lettuce for Whorl and the extra cutting on the way to Osier")


def hammer_budget(rows):
    frames = list(school_crossings(rows, 3))
    list(room_budget(frames))
    yard = [r for r in frames if r["render_area"] == "125"]
    assert len(yard) >= 390
    high = {k: max(int(r[k]) for r in yard) for k in ("actor_tris", "tris", "calls", "room_bytes")}
    assert 0 < high["room_bytes"] <= 220*1024 and high["calls"] <= 108, high
    assert high["tris"] <= 39000 and high["actor_tris"] <= 9000, high
    print("PASS hammer floor", len(yard), "frames", high)


fixture = capture(("aGentlerPull twentySteps pairOfShoes longAndSlow glassOnTheString threadAndFirefly "
                   "lightUnderThePin firefly acrossTheBoards theColdArm dotsDayOff outByTheBell").split(),
                  width=480, route="build/hammer.txt", index="build/hammer-points.txt",
                  verify=True, metrics=hammer_budget)
assert len({pic.tobytes() for pic in fixture.values()}) == len(fixture)
# The striped row, bow and pin need to be visible behind the directions.
# A full hammer head once hid the traveler inside the frozen shot.
def rose_floor(r, g, b):
    return r>175 and r>1.65*g and b<107

def white_line(r, g, b):
    return min(r,g,b)>194

def new_metal(r, g, b):
    return r>181 and g>120 and r>b+69

def crystal(r, g, b):
    return b>174 and g>156 and b>r+16

def indigo(r, g, b):
    return b>102 and b>1.33*r and b>1.28*g

least(fixture,"aGentlerPull",(63,123,139,272),lambda r,g,b: g>173 and r>105 and b<154,875)
least(fixture,"twentySteps",(292,182,392,228),white_line,44)
least(fixture,"pairOfShoes",(29,120,590,374),crystal,2920)
least(fixture,"longAndSlow",(29,120,590,374),crystal,2550)
least(fixture,"glassOnTheString",(29,120,590,374),crystal,1370)

def home_work(market, forge, river, meal, guard, bow, goose):
    gold = lambda r,g,b: r>205 and g>145 and b<145
    teal = lambda r,g,b: r<160 and g>180 and b>163
    pale = lambda r,g,b: min(r,g,b)>168
    selected = lambda r,g,b: r<81 and 80<g<123 and 82<b<124
    least(market, "whereItGrows", (45,122,595,157), selected, 14300)
    least(market, "wildComb", (45,161,595,196), selected, 14300)
    for name in ("whereItGrows", "wildComb"):
        least(market, name, (50,225,355,252), gold, 250)
        least(market, name, (275,413,394,443), pale, 170)
    # Approaching the hive, its glint should still show above the traveler.
    least(market, "onTheHive", (259,93,300,153), gold, 195)
    least(market, "onTheHive", (177,410,470,436), gold, 430)
    for pictures, name in ((market, "anotherBottle"), (forge, "beforeCasting"), (river, "redStepFish")):
        least(pictures, name, (50,225,391,254), teal, 390)
        least(pictures, name, (397,125,453,200), teal, 55)
    least(forge, "beforeCasting", (50,338,470,376), teal, 450)
    least(river, "redStepFish", (48,263,338,315), pale, 620)
    least(river, "redStepFish", (501,262,581,286), pale, 230)  # Market boats
    least(meal, "cookbook", (501,159,589,190), gold, 125)
    least(meal, "oneBloomShort", (145,365,497,395), gold, 490)
    least(meal, "oneFromHome", (420,124,512,154), gold, 90)
    least(meal, "oneFromHome", (437,35,599,65), gold, 244)
    least(guard, "thePriceOfGlass", (46,324,458,377), teal, 960)
    for name in ("pairOfShoes", "glassOnTheString"):
        least(bow, name, (147,351,490,382), teal, 530)
        least(bow, name, (180,433,451,460), pale, 600)  # Confirm and cancel
        assert pixels_in(bow[name], (30,422,192,461), pale) < 25, name  # No browse keys
    # Wing out, then head turned. Don't mistake the bill for a dark eye.
    least(goose, "theFlap", (201,235,264,290), pale, 1100)
    assert pixels_in(goose["theFlap"], (310,137,353,159), lambda r,g,b:r<80 and g<70 and b<90)>420

fetch = capture(("whereItGrows","wildComb","onTheHive","anotherBottle"), width=480,
                route="build/market.txt", index="build/market-points.txt", verify=True)
home_work(fetch, forge, road, dinner, school, fixture, show)
print("PASS two supply rows, hive, bottle, soup, pantry, paid fittings and a turning judge")

least(fixture,"threadAndFirefly",(29,120,590,374),crystal,1870)
least(fixture,"lightUnderThePin",(242,140,391,363),rose_floor,11500)
least(fixture,"lightUnderThePin",(197,84,352,103),crystal,900)
least(fixture,"lightUnderThePin",(258,309,373,388),indigo,915)
least(fixture,"firefly",(278,198,364,286),new_metal,1550)
least(fixture,"acrossTheBoards",(137,219,503,310),rose_floor,12500)
least(fixture,"theColdArm",(132,112,288,289),crystal,640)
least(fixture,"theColdArm",(184,164,242,230),indigo,360)
least(fixture,"dotsDayOff",(188,55,406,219),rose_floor,5990)
least(fixture,"outByTheBell",(15,92,178,224),crystal,1230)
least(brake,"letItSink",(272,312,361,377),new_metal,840)
for gear_x in (235,320,405):
    box=(gear_x-28,123,gear_x+28,186)
    least(brake,"lightFromLeft",box,new_metal,245)
    least(brake,"passItAlong",box,new_metal,245)
    # Sample the arrow itself, away from reflections along the rim.
    least(brake, "daylightThrough", (gear_x-15,143,gear_x+15,163),
          lambda r,g,b: min(g,b)>146 and r>154 and r+64>g and b+24>r, 72)
least(brake,"daylightThrough",(172,186,253,362),crystal,380)
print("PASS three pins, three gears, the practice bow, Firefly, both rolls and Dot")


# The fish used to cover its own wind flags. Keep them beside the word
# for direction, and keep the pull visible after dark in Bellbough.
fair = capture(("fishOverTheNets noViewAtAll sockOnTheWind stampFromSaltwake atTheInn "
                "putTheKettleOn tooMuchTea steadyAsAGoose aTablecloth slipperyUnderfoot "
                "oneSlipperyStep bootsAtSix theBestSeat theAudience tellTheButtons").split(),
               width=480, route="build/thursday.txt", index="build/thursday-points.txt",
               verify=True, metrics=lambda rows: list(room_budget(fair_budget(rows, False))))
assert len({pic.tobytes() for pic in fair.values()}) == len(fair)
least(fair,"sockOnTheWind",(454,16,528,55),new_metal,160)
least(fair,"sockOnTheWind",(260,91,430,204),rose_floor,410)
least(fair,"noViewAtAll",(97,104,305,247),rose_floor,1430)
least(fair,"putTheKettleOn",(343,180,418,257),lambda r,g,b: min(r,g,b)>136 and max(r,g,b)-min(r,g,b)<62,280)
least(fair,"slipperyUnderfoot",(336,232,403,318),new_metal,161)
least(fair,"oneSlipperyStep",(264,165,375,323),lambda r,g,b: g>173 and b>153 and r<139,153)
least(fair,"theBestSeat",(27,222,224,384),rose_floor,4000)
least(fair,"theAudience",(149,149,596,290),new_metal,2900)
for name in ("tellTheButtons","bootsAtSix","aTablecloth"):
    least(fair,name,(57,335,595,412),white_line,600)
least(music_box,"theKitchenClock",(398,31,555,76),lambda r,g,b: g>174 and b>164 and r<156,124)
least(music_box,"theCupboardMarch",(46,119,189,238),new_metal,400)
least(music_box,"theLastTooth",(87,173,215,273),rose_floor,1150)
assert pixels_in(music_box["aboveTheTeaJars"],(383,129,579,401),lambda r,g,b: r>241 and 175<g<224 and b<121)<6000
print("PASS all three towns, the wind, goose, bells, audience and music box")


# Keep the boat beside the daymark, both readings, the control weight and
# all four supper places in the picture. The street needs lit windows even
# with the sun down. Without emissive panes this last count falls to zero.
ship = capture(("lastBoatOut theLongTable withAKitchen noClovesWithFish theReturnRope "
                "firstWatch acrossTheTide withTheStone weightBelow aCommonBrick roundTheSpit "
                "homeWater aSeatAtSea nightHelm fourPlacesSet").split(),
               width=480, route="build/longtable.txt", index="build/longtable-points.txt",
               verify=True, metrics=lambda rows: list(room_budget(ship_budget(rows, True))))
assert len({pic.tobytes() for pic in ship.values()}) == len(ship)
least(ship,"lastBoatOut",(75,132,245,297),lambda r,g,b: r<100 and g>70 and b>87 and g>r+36,1670)
least(ship,"theLongTable",(80,201,562,358),new_metal,5000)
least(ship,"withAKitchen",(15,136,206,298),crystal,200)
least(ship,"noClovesWithFish",(267,199,410,260),new_metal,320)
least(ship,"theReturnRope",(170,82,492,263),new_metal,650)
least(ship,"withTheStone",(134,152,172,178),new_metal,148)
least(ship,"weightBelow",(118,118,135,157),new_metal,120)
least(ship,"aCommonBrick",(373,65,415,119),lambda r,g,b: r>163 and r>g*1.7 and b<103,400)
least(ship,"aSeatAtSea",(63,160,533,270),new_metal,480)
least(ship,"nightHelm",(243,91,409,325),lambda r,g,b: r>105 and r>g*1.29 and b<110,180)
least(ship,"fourPlacesSet",(186,81,340,216),lambda r,g,b: r<92 and g>77 and b>100 and b>r+51,420)
for name in ("firstWatch","acrossTheTide","roundTheSpit","homeWater","aSeatAtSea"):
    least(ship,name,(56,390,582,462),white_line,260)
print("PASS daymark, flag ropes, kitchen, north readings, watches, homecoming and supper")

river = capture(("theBlankInTheMiddle eastward lastFerry twoPencils paperFerry aLengthOfLine "
                 "mothBoard mothAnswers fanBoard fanAnswers ibisBoard ibisAnswers rubberFromAFig "
                 "ferryBook myRiver underSixBells heRingsForBoats answeringStrike ferryCatch "
                 "twoShadows ferryAtLast twoForTheMap firstOranges tomorrowsRun orangePeel allInOnePiece").split(),
                width=480, route="build/tallrain.txt", index="build/tallrain-points.txt",
                verify=True, metrics=lambda rows: list(room_budget(grove_budget(rows, True))))
assert len({pic.tobytes() for pic in river.values()}) == len(river)
least(river,"theBlankInTheMiddle",(46,69,583,108),white_line,90)
least(river,"eastward",(210,69,395,167),lambda r,g,b: r>145 and r>2*g and b<74,125)
least(river,"lastFerry",(0,112,103,250),rose_floor,640)
least(river,"twoPencils",(219,147,409,271),new_metal,350)
least(river,"paperFerry",(75,178,550,279),crystal,490)
least(river,"aLengthOfLine",(60,181,570,258),crystal,78)
assert len({river[name].tobytes() for name in ("mothBoard","fanBoard","ibisBoard")}) == 3
for name in ("mothBoard","fanBoard","ibisBoard"):
    least(river,name,(142,105,502,331),lambda r,g,b: g>227 and b>229 and r<222,1550)
    least(river,name,(139,109,490,318),new_metal,27000)
for name in ("mothAnswers","fanAnswers","ibisAnswers"):
    least(river,name,(240,253,400,343),white_line,346)
least(river,"rubberFromAFig",(132,191,290,279),lambda r,g,b: r>120 and r>g*1.6 and b<91,770)
least(river,"ferryBook",(111,135,462,204),new_metal,201)
least(river,"myRiver",(133,94,314,317),crystal,300)
least(river,"underSixBells",(177,132,424,283),new_metal,455)
least(river,"heRingsForBoats",(215,74,411,151),new_metal,249)
least(river,"answeringStrike",(132,141,291,288),white_line,76)
least(river,"ferryCatch",(430,210,521,300),rose_floor,97)
least(river,"twoShadows",(208,150,441,323),lambda r,g,b: r>g*1.6 and g<52 and b>30,680)
least(river,"twoForTheMap",(350,65,540,192),lambda r,g,b: r>141 and r>2*g and b<74,1050)
least(river,"firstOranges",(227,182,323,256),lambda r,g,b: r>142 and r>g*1.3 and b<58,300)
least(river,"tomorrowsRun",(172,195,413,278),new_metal,485)
least(river,"orangePeel",(157,100,258,233),lambda r,g,b: r>148 and r>g*1.4 and b<58,730)
least(river,"allInOnePiece",(246,113,346,204),lambda r,g,b: r>216 and g>111 and g<214 and b<104,600)
least(late_river,"shiningSix",(185,122,429,269),lambda r,g,b: b>151 and r<159 and g>147,325)
least(late_river,"aFigHasStairs",(175,164,431,276),crystal,340)
least(late_river,"wrongClapper",(402,189,568,254),white_line,144)
least(late_river,"wrongClapper",(372,142,596,352),new_metal,540)
least(late_river,"allSeventyOne",(110,297,466,338),new_metal,100)
print("PASS river strips, signals, bell floor, night ferry, both oranges and the galley")

garden = capture(("aLooseTooth aBrassTooth sundrift twoGloves taviNotes clockOfThree "
                  "twoTeeth shadeOfThree clockOfFive theStarAtTen shadeOfFive underGlass "
                  "onePourAhead twoInFive sixPulls toothAndWheel theMinuteBetween aFreeMinute "
                  "inTheMarket aPairOfCups offInTheSun passTheSugar theCatchLens").split(),
                 width=480, route="build/sundrift.txt", index="build/sundrift-points.txt",
                 verify=True, metrics=lambda rows: list(room_budget(sand_budget(rows))))
assert len({pic.tobytes() for pic in garden.values()}) == len(garden)


def clear_water(r, g, b):
    return r < 97 and g >= 112 and b > 147 and b > r+60


# One cue for the clock, another for its selected hand. An empty glass
# should not gain a painted waterline until after the first pour.
least(garden,"clockOfFive",(227,96,382,234),lambda r,g,b:b > 48 and b > r+32 and b > g+20,6500)
least(garden,"clockOfFive",(227,96,382,234),lambda r,g,b:r > 120 and g > 86 and r > b+43,366)
least(garden,"twoTeeth",(203,90,300,187),new_metal,132)
least(garden,"twoTeeth",(320,152,593,203),new_metal,61)
least(garden,"shadeOfFive",(47,104,178,260),white_line,233)
assert pixels_in(garden["onePourAhead"],(67,170,137,274),clear_water)<32
least(garden,"twoInFive",(67,220,137,274),clear_water,2280)
least(garden,"twoInFive",(205,198,278,273),clear_water,3610)
least(garden,"sixPulls",(67,168,137,274),clear_water,4800)
least(garden,"toothAndWheel",(210,114,480,342),new_metal,1010)
least(garden,"aPairOfCups",(177,140,458,279),lambda r,g,b: r>145 and r>b+35,242)
least(garden,"twoGloves",(224,209,410,280),lambda r,g,b:r>118 and r>g*1.4 and g<108,320)
for key in ("taviNotes","aFreeMinute","theCatchLens","theMinuteBetween","passTheSugar"):
    least(garden,key,(48,418,590,465),white_line,160)
least(late_garden,"onTheLip",(67,168,137,274),clear_water,4330)
least(late_garden,"aSecondFlower",(164,116,495,281),lambda r,g,b:b>151 and r>135 and b>g+19,440)
least(late_garden,"allSeventyTwo",(111,297,466,338),new_metal,100)
print("PASS the minute garden, clock hands, water levels, both meetings and the catch lens")


quay = capture(("aPaperBoat bluePennant trestle highTrestle aDoorMissing theTwoSlips whatMoved "
                "aBunBox ringStayed anEmptyRing aRedThread bowOnTheMove aDryRoll oneLongName "
                "oneLessDoor aWindTail onePlankLeft throwAhead allThreeLines").split(),
               width=480, route="build/trestle.txt", index="build/trestle-points.txt",
               verify=True, metrics=lambda rows: list(room_budget(quay_budget(rows))))
assert len({pic.tobytes() for pic in quay.values()}) == len(quay)

# The thread must be visible above the choices. Keep the two possible
# places to tie it legible, even on the opposite crossing at low tide.
def thread_red(r, g, b):
    return r > 120 and g < 80 and b < 75

def house_blue(r, g, b):
    return b > 75 and b > r+48 and b > g+22

least(quay,"bluePennant",(94,77,558,231),house_blue,8000)
least(quay,"anEmptyRing",(246,111,389,212),thread_red,700)
least(quay,"aRedThread",(170,70,352,198),house_blue,4450)
least(quay,"aDryRoll",(298,84,474,223),thread_red,1700)
least(late_quay,"aDryRoll",(146,76,315,208),thread_red,1100)
least(quay,"oneLessDoor",(250,203,358,285),thread_red,320)
least(quay,"aWindTail",(252,68,418,239),lambda r,g,b:r>110 and b>r+13 and b>g+30,360)
for stage in (quay, late_quay):
    least(stage,"throwAhead",(26,108,592,233),house_blue,22000)
    least(stage,"throwAhead",(84,278,568,316),lambda r,g,b:b>172 and g>174 and r<155,310)
# The shipwrights' choice stays visible on the finished boat.
def blade_red(r, g, b):
    return r > 140 and r > 3*g and r > 3*b

def brass_plate(r, g, b):
    return r > 126 and 67 < g < 135 and b < 41

blades = (137,102,553,180)
plaque = (240,256,431,280)
least(late_quay,"aNameToEachOar",blades,blade_red,1750)
least(quay,"oneLongName",plaque,brass_plate,1100)
assert pixels_in(late_quay["aNameToEachOar"],plaque,brass_plate) < 100
assert pixels_in(quay["oneLongName"],blades,blade_red) < 100
least(late_quay,"allSeventyThree",(111,297,466,338),new_metal,100)
print("PASS the two landings, the marked door, satchel, wind tail, skiff and 73 stories")



# First the standing camp, then the calls and the keepers. Even when
# they switch places every surface in the clearing shares one room.
wood = capture(("aNoteInside afterRail fortyPines youSneezed redSignal singingNest forkedStave "
                "oneStepAhead theThreeToes twoOrders heelAndFork fourStraps aRootPack aRootRune "
                "aLowWhistle markingTime doNotStandHere atTheBuckle theHook theOpenHand "
                "forTheNextOne aSecondNote oneAndTwo aFootMeets littleStride fortyCuts byTheTent "
                "tinyHouses").split(),
               width=480, route="build/farstep.txt", index="build/farstep-points.txt",
               verify=True, metrics=lambda rows: list(room_budget(wood_budget(rows))))
assert len({pic.tobytes() for pic in wood.values()}) == len(wood)
def keeper_gold(r,g,b):
    return r>161 and r>g and g>b+52

def first_leaf(r,g,b):
    return g>125 and g>r+41 and g>b+20

def blue_call(r,g,b):
    return b>148 and g>127 and b>r+82

def red_twine(r,g,b):
    return r>120 and r>g+57 and r>b+50

# Eyes and foliage-green coat, both warnings in the same shot, moving
# tracks and the two distinct memorials, with and without a horn.
least(wood,"afterRail",(293,182,356,228),red_twine,540)
least(wood,"redSignal",(254,191,394,267),lambda r,g,b:g>50 and g>r+32 and b>r+25,2200)
least(wood,"redSignal",(301,130,356,148),lambda r,g,b:b>128 and g>145 and r>130 and b+18>r,12)
least(wood,"doNotStandHere",(218,178,384,346),red_twine,460)
least(wood,"doNotStandHere",(319,119,445,290),lambda r,g,b:r>182 and b>124 and r>g+53,145)
least(wood,"doNotStandHere",(373,139,478,302),lambda r,g,b:r>177 and g>95 and b<91,4300)
least(wood,"aSecondNote",(281,92,334,128),keeper_gold,445)
assert pixels_in(late_wood["smallPrints"],(281,92,334,128),keeper_gold)<45
for stage,note in ((wood,"aSecondNote"),(late_wood,"smallPrints")):
    least(stage,note,(401,86,493,161),first_leaf,290)
    least(stage,"aFootMeets",(75,145,564,226),blue_call,220)
    least(stage,"aFootMeets",(75,226,564,288),keeper_gold,260)
for step in ("secondLedge","theLastCall"):
    least(late_wood,step,(75,145,564,226),blue_call,380)
    least(late_wood,step,(75,226,564,288),keeper_gold,440)
assert late_wood["secondLedge"].tobytes() != late_wood["theLastCall"].tobytes()
least(late_wood,"allSeventyFour",(85,305,250,340),new_metal,190)
print("PASS the call, Hester, both keepers, three spans, both trails and 74 stories")

# Read the linked eyes and four ends at both resolutions. Include
# the old traveler's crab and the new traveler's lamp maker.
stitch = capture(("oneEnd personalLetter wrongButton clipOnLamp shoreChoice lightsOut "
                    "fourPulls twoLoops soupStillHot firstBell someoneElse passenger atTheTrees "
                    "woodButton atTheRain rattleButton atTheGarden glassButton atTheSteps bagButton "
                    "fiveCalls aDayOff firstStop enoughButtons fullTin").split(),
                 width=480, route="build/buttonline.txt", index="build/buttonline-points.txt",
                 verify=True, metrics=buttonline_budget)
assert len({im.tobytes() for im in stitch.values()}) == len(stitch)
for pictures in (stitch, late_stitch):
    least(pictures, "fourPulls", (272,81,366,139), keeper_gold, 1400)
    for u, shade in zip((265,298,331,364), (keeper_gold,blue_call,red_twine,first_leaf)):
        least(pictures, "fourPulls", (u-15,210,u+16,253), shade, 120)
    for u in (206,434):
        least(pictures, "twoLoops", (u-16,303,u+17,323), keeper_gold, 100)
    # The garden and the compass choices set the order at the far end.
    right = (3,4,2,1) if pictures is late_stitch else (4,2,3,1)
    threads = (keeper_gold, blue_call, red_twine, first_leaf)
    for u, order in ((50,(1,2,3,4)), (588,right)):
        for y, patch in zip((118,170,222,274), order):
            shade = threads[patch-1]
            least(pictures, "lightsOut", (u-20,y-19,u+20,y+20), shade, 450)
    for name in ("atTheRain", "atTheGarden", "atTheSteps", "atTheTrees"):
        least(pictures, name, (127,79,249,185), keeper_gold, 1000)
    for name in ("soupStillHot", "firstBell", "someoneElse"):
        least(pictures, name, (265,79,376,190), keeper_gold, 900)
    head = (267,85,373,194)
    assert ImageStat.Stat(ImageChops.difference(pictures["soupStillHot"].crop(head),
                                               pictures["firstBell"].crop(head))).mean[0] > 18
least(late_stitch, "oneClaw", (141,56,197,84), red_twine, 190)
least(late_stitch, "allSeventyFive", (85,305,250,340), new_metal, 190)
print("PASS Nettle, four pulls, two brass loops, Knot, a hot supper and 75 stories")

# The first supper has a ticking clock and a tray. The returning
# traveler rows at leisure and sets a place. Check the lettering and
# the shape on the table, and both pairs of faces above the candles.
tray = capture(("greenLintel pearLeaf yardGate placeCard gardenPlan pearBells walkingFruit "
                    "littleFerry firstStroke nextLoaf breadAboard ferryPost onTheSail clockStove coldPot "
                    "lidRising threeCooks stillHot theLastPlace ourWatch homeBySupper roundTheTable "
                    "companyForOne afterThePlates onAnotherNight marnsNews").split(),
               route="build/pearleaf.txt", index="build/pearleaf-points.txt", width=480,
               verify=True, metrics=first_supper)
assert len({im.tobytes() for im in tray.values()}) == len(tray)
for pictures in (tray, late_pear):
    for x,y in ((130,185),(255,185),(130,269),(255,269)):
        least(pictures,"gardenPlan",(x-14,y-14,x+14,y+14),keeper_gold,105)
    least(pictures,"littleFerry",(292,273,348,315),keeper_gold,133)
    least(pictures,"stillHot",(80,210,191,259),blue_call,1400)
    for name in ("roundTheTable","companyForOne"):
        for x in (153,482):
            least(pictures,name,(x-42,122,x+42,187),lambda r,g,b:r>150 and r>g+13 and g>b+16,250)
    assert pictures["littleFerry"].crop((15,342,625,385)).tobytes() != pictures["firstStroke"].crop((15,342,625,385)).tobytes()
    assert pictures["theLastPlace"].tobytes() != pictures["ourWatch"].tobytes()
least(tray,"onAnotherNight",(271,151,354,191),lambda r,g,b:r>170 and g>153 and b>82,800)
least(tray,"onAnotherNight",(277,190,347,218),lambda r,g,b:b>104 and g>r+60,900)
least(late_pear,"onAnotherNight",(213,174,366,212),lambda r,g,b:g>88 and b>98 and g>r+48,1600)
least(late_pear,"allSeventySix",(72,302,269,339),new_metal,180)
assert late_pear["allSeventySix"].tobytes() != late_pear["allSeventyFive"].tobytes()
print("PASS four kitchens, a ride home, two suppers and 76 stories")

covered = capture(("ridgeBeyond whiteGutters breadStory townPipes beforeTheBell smokeTurns lastChimney "
                    "palaceLit aWarmBrick redSide ovenCold frozenFlue theKeeper theCut waxSeal "
                    "brassCollar galleryPipes threeTwos wicksAlight fourWarm denWhistle anEarComesUp "
                    "uphillPost threeCorks waxPractice borrowedCoals hotDrain breadRisen larkOnTheDoor "
                    "twoLoaves firstCrust ringBender holdsLonger warmAgain "
                    "redThread inTheBirches postStory greyMap theRunner twoKnots oneKnot keepOneCoal "
                    "fringeOfAsh ashOnTheFlap emptyShelter twoByTheKettle curledTails breathingWood "
                    "makersEar oneBigLung armAndGauge oneOnTheRight threeOnTheLeft theQuietReed "
                    "elevenPricks afterTheCount runnersRibbon byThePrice "
                    "kilnYard floorPlan warmLead thumbMark elevenCharges fourNotes whatCounts fallingUp upThePipe "
                    "weighed atTheBench calledOut settledPage oneOpenPie twoLids knottedRope anObjection redOrgan "
                    "prismWing splitTheWater onHisBoots tenTons sharedWeight").split() + works_views + relay_views + quiet_house + ["stillSealed"],
                  route="build/warmbrick.txt", index="build/warmbrick-points.txt", width=480,
                  verify=True, metrics=gallery_trip)

# At six the light leaves the street before the last pair of windows
# opens. No camera corrections in the recording during that handoff.
def window_gold(r, g, b):
    return r>140 and g>102 and r>b+48

tower = (345,81,398,208)
windows = [pixels_in(covered[name], tower, window_gold)
           for name in ("smokeTurns","lastChimney","palaceLit")]
assert windows[0]<20 and windows[1]>500 and windows[2]>windows[1]+300, windows
for x in (348,373):
    for y in (85,110,135,160,185):
        least(covered,"palaceLit",(x,y,x+17,y+21),window_gold,55)
street = (0,245,62,277)
least(covered,"smokeTurns",street,window_gold,70)
assert pixels_in(covered["palaceLit"],street,window_gold)<10
least(covered,"threeTwos",(36,301,610,329),new_metal,1400)
least(covered,"redSide",(276,233,374,282),lambda r,g,b:b>125 and abs(r-g)<18,1000)
least(covered,"anEarComesUp",(167,83,497,267),lambda r,g,b:r>86 and r>g+28 and g>b+9,3500)
assert covered["brassCollar"].tobytes() != covered["threeCorks"].tobytes()
for view in (covered,high_road):
    assert view["borrowedCoals"].tobytes()!=view["hotDrain"].tobytes()
    assert view["ringBender"].tobytes()!=view["holdsLonger"].tobytes()
    least(view,"larkOnTheDoor",(385,88,559,225),window_gold,3000)
    # Both hands in the flour and the bird above them, clear of the text.
    hand = lambda r,g,b:r>68 and r>g+18 and g>b+5
    least(view,"larkOnTheDoor",(265,238,370,264),hand,250)
    for x in (280,328):
        least(view,"larkOnTheDoor",(x,239,x+34,263),hand,125)
    least(view,"larkOnTheDoor",(303,41,363,90),window_gold,530)
# Line of attack, tail radius and living guard must be legible in motion.
least(high_road,"lateFork",(353,158,437,284),lambda r,g,b:b>136 and b>r+27 and g>r+12,65)
least(high_road,"sweepWarning",(197,143,381,304),window_gold,250)
least(high_road,"bagHedge",(329,243,484,320),lambda r,g,b:g>90 and g>r+18 and g>b+12,160)
least(high_road,"allSeventySeven",(72,302,379,339),new_metal,270)
assert high_road["allSeventySeven"].tobytes()!=late_pear["allSeventySix"].tobytes()
print("PASS Ashbank, all ten windows, the gallery, three charges and 77 stories")

# The date marks must remain visible while choosing who keeps the strip.
# They sit on pale paper between two groups of real punches.
for view in (covered, ridge_post):
    least(view, "elevenPricks", (45, 168, 134, 394), lambda r,g,b: r>190 and g>183 and b>161, 16500)
    for y in (181, 201, 220, 240, 260, 280, 302, 324, 345, 367, 389):
        least(view, "elevenPricks", (24,y-7,71,y+7), lambda r,g,b: r<162 and g<123 and b<128, 26)
    least(view, "theRunner", (265,96,365,191), lambda r,g,b:r>115 and r>g+20 and g>b+9, 1700)
    least(view, "makersEar", (280,191,375,266), lambda r,g,b:b>97 and b>r+10 and b>g+12, 850)
    assert view["byThePrice"].tobytes() != view["afterTheCount"].tobytes()
assert covered["byThePrice"].tobytes() != ridge_post["byThePrice"].tobytes()
least(covered, "oneKnot", (217,127,510,251), lambda r,g,b:g>62 and g>r+28 and b>r+28, 23000)
least(covered, "fringeOfAsh", (338,60,416,92), new_metal, 264)
# Left and right rails, far crosses and the red barrier all clear of
# scenery and text as the wind turns. A fork appears at the high leap.
for shot in ("splitTrack", "oneBelow", "overTheBag", "changeOfWind"):
    for x in (118,452):
        least(ridge_post, shot, (x,109,x+67,346), lambda r,g,b:b>134 and g>126 and r>126, 820)
    least(ridge_post, shot, (151,347,352,376), lambda r,g,b:r>114 and g<78 and r>b+68, 490)
least(ridge_post, "overTheBag", (331,202,406,302), lambda r,g,b:r>175 and g>164 and b>128, 83)
least(ridge_post, "allSeventyEight", (72,302,379,339), new_metal, 270)
assert ridge_post["allSeventyEight"].tobytes() != high_road["allSeventySeven"].tobytes()
print("PASS the red gate, gust, both sisters, all eleven dates and 78 stories")

# The evidence is visible in the world before opening the casebook.
# Six charges and five. Neither hearing leaves a payment outstanding.
def cancellation(r, g, b):
    return r > 110 and g < 75 and r > b + 57


for view in (covered, hearing):
    for x,y,rows in ((151,97,6),(353,97,5)):
        for line in range(rows):
            z = y + line * 18
            least(view, "elevenCharges", (x-8,z-6,x+8,z+7), cancellation, 22)
        if rows == 5:
            assert pixels_in(view["elevenCharges"], (x-8,182,x+8,195), cancellation) == 0
    # The map has three house lights, three nicks, and a lit central fork.
    for y in (109,154,204):
        least(view,"floorPlan",(142,y-9,167,y+12),lambda r,g,b:r>214 and g>215 and r>b+14,36)
    for y in (228,245,262):
        least(view,"floorPlan",(265,y-6,307,y+6),lambda r,g,b:g>188 and b>150,105)
    least(view,"floorPlan",(382,146,441,158),lambda r,g,b:r>214 and g>215 and r>b+14,160)
    least(view,"warmLead",(156,218,478,301),lambda r,g,b:r<75 and g<79 and b<115,1240)
    least(view,"thumbMark",(234,108,391,239),lambda r,g,b:r>131 and g>123 and b>89,628)
    # A rising drop, independently of the direction of the swinging bell.
    for name, y in (("fallingUp",239),("upThePipe",180),("weighed",123)):
        least(view,name,(310,y-11,335,y+12),lambda r,g,b:r>154 and g>152 and b>103,105)
    least(view,"oneOpenPie",(192,117,242,226),lambda r,g,b:r<51 and g<41 and b<61,360)
    assert view["settledPage"].tobytes() != view["elevenCharges"].tobytes()
    assert view["atTheBench"].tobytes() != view["calledOut"].tobytes()
least(covered,"settledPage",(128,82,510,211),cancellation,5430)
least(hearing,"settledPage",(301,115,336,170),cancellation,92)
assert pixels_in(hearing["settledPage"],(128,82,510,211),cancellation) < 3970
least(covered,"onHisBoots",(333,225,419,273),lambda r,g,b:r>126 and r>g+32 and r>b+70,396)
least(hearing,"findTheWing",(286,147,368,193),lambda r,g,b:r>187 and g>182 and b<178,401)
least(hearing,"allSeventyNine",(72,302,379,339),new_metal,255)
assert hearing["allSeventyNine"].tobytes() != ridge_post["allSeventyEight"].tobytes()
print("PASS eleven charges, wax, window, rose, rising drop, both readings and 79 stories")

# Watch the stove lose its lights in order. Both playbacks also
# leave and reload with the float against the same post.
def fire_lit(r, g, b):
    return r > 206 and g > 179 and b < 154


def fire_petal(r, g, b):
    return b > 87 and r > g + 14 and b > g + 36 and r > 87


def cold_root_flowers(view):
    # The wider view over the root now includes the traveler below this run.
    # Require the six ivory flowers along the near pipe individually as well.
    def ivory(r, g, b):
        return r >= g >= b and r > 167 and g > 153 and b > 116

    least(view, "warmFlowers", (36, 178, 451, 224), ivory, 838)
    for x, y in ((60, 215), (146, 200), (204, 214), (280, 194), (352, 214), (411, 195)):
        least(view, "warmFlowers", (x-10, y-6, x+11, y+6), ivory, 70)


for view in (covered, pin_driver):
    least(view, "chiefEngineer", (271, 62, 393, 211), lambda r,g,b:r>186 and g>171 and b>117, 2050)
    least(view, "thePorter", (225, 179, 380, 274), lambda r,g,b:g>84 and g>r+40 and b>r+36, 2140)
    for name, windows in (("everyTap", "111"), ("oneGone", "011"), ("twoGone", "001"),
                          ("threeCold", "000"), ("twoWarm", "110")):
        for x, state in zip((184, 320, 456), windows):
            tint = fire_lit if state == "1" else lambda r,g,b:b>92 and b>r+49 and g>r+25
            least(view, name, (x-15, 215, x+15, 239), tint, 535)
    least(view, "threeCold", (400, 245, 427, 274), cancellation, 67)
    for name, x in (("firstJaw", 192), ("secondJaw", 336)):
        least(view, name, (x, 292, x+114, 334), lambda r,g,b:r>182 and g>155 and b<140, 1190)
    for name, x, y in (("overThePool", 495, 116), ("byThePost", 407, 288)):
        # Separate checks for the four stops, their crosses, brass float,
        # teal hook and its bright rim. No credit for the scenery outside.
        for a, b in ((320, 106), (225, 291), (320, 386), (415, 386)):
            least(view, name, (a-24, b-23, a+24, b+23), cancellation, 930)
            least(view, name, (a-17, b-17, a+17, b+17), lambda r,g,b:r>154 and g>143 and b>110 and max(r,g,b)-min(r,g,b)<79, 160)
        least(view, name, (x-24, y-24, x+24, y+24), new_metal, 321)
        least(view, name, (123, 350, 170, 399), lambda r,g,b:g>93 and b>94 and g>r+40, 1520)
        least(view, name, (113, 340, 182, 410), lambda r,g,b:r>178 and g>188 and b<165, 963)
    least(view, "brassPea", (278, 140, 367, 231), new_metal, 1500)
    least(view, "spareHeat", (240, 173, 355, 275), fire_petal, 560)
    cold_root_flowers(view)
    assert view["oneShift"].tobytes() != view["firstShift"].tobytes()
    assert view["firstShift"].tobytes() != view["shiftAfterShift"].tobytes()

for x in (217, 422):
    least(covered, "tenTons", (x-11, 124, x+11, 187), cancellation, 648)
least(covered, "atTheWash", (153, 149, 284, 275), lambda r,g,b:r<148 and b>157 and g>154, 14100)
least(covered, "atTheWash", (355, 149, 485, 275), lambda r,g,b:r>141 and g>114 and r>b+44, 14100)
for name in ("firstShift", "shiftAfterShift"):
    least(pin_driver, name, (260, 164, 377, 214), fire_petal, 528)
for x in (269, 360):
    least(pin_driver, "atTheWash", (x-22, 47, x+22, 88), fire_petal, 220)
for x in (280, 359):
    least(pin_driver, "aLoosePin", (x-11, 235, x+11, 261), lambda r,g,b:r>175 and g>168 and b>142, 106)
least(pin_driver, "secondFall", (432, 17, 478, 46), new_metal, 665)
least(pin_driver, "coolGrate", (279, 291, 358, 363), lambda r,g,b:g>182 and b>184 and r<130, 1380)
least(pin_driver, "restTheHammers", (304, 150, 337, 250), lambda r,g,b:r>187 and g>161 and b>122, 1680)
least(pin_driver, "allEighty", (72, 302, 379, 339), new_metal, 256)
assert pin_driver["allEighty"].tobytes() != hearing["allSeventyNine"].tobytes()
print("PASS stove, gauges, triphammer, jaws, crane, hot seam, two shifts and 80 stories")


# The key board and tower have to agree with each witness's answer.
def relay_gold(r, g, b):
    return r > 211 and g > 174 and 73 < b < 156 and r > b + 85


def trial_windows(view, name, held):
    for i, x in enumerate((139, 260, 380, 500)):
        box = (x - 24, 164, x + 24, 204)
        if i in held:
            least(view, name, box, relay_gold, 740 if i == 3 else 1340)
        else:
            assert pixels_in(view[name], box, relay_gold) < 165, (name, i)


wax = lambda r,g,b:r>136 and r>g+62 and r>b+53 and b<111
for room, hot in ((covered, 0), (high_walk, 2)):
    # A copy stays on the same wire after the red ribbon has gone.
    least(room,"orderInRed",(287,78,352,209),wax,3650)
    assert pixels_in(room["onlyACopy"],(287,78,352,209),wax)<90
    least(room,"onlyACopy",(383,156,414,190),wax,250)
    least(room,"heldEmber",(358,200,439,233),lambda r,g,b:r>212 and r>g+60 and 91<g<171,1870)
    # Two earlier repairs carry different rooms through the first bell.
    # A brick put away on bell two must still be there after reloading.
    trial_windows(room, "firstShutter", [hot])
    trial_windows(room, "bellTwo", [i for i in range(3) if i != hot])
    trial_windows(room, "bellThree", [hot, 3])
    trial_windows(room, "bellFour", [i for i in range(4) if i != hot])
    trial_windows(room, "stayedWarm", [0, 1, 2])
    least(room, "bellFour", (85, 431, 579, 461), lambda r,g,b:g>183 and b>165 and r<153, 605)
    least(room, "ironAndInk", (170, 64, 269, 278), new_metal, 3620)
    assert room["noFires"].tobytes() != room["adviceAtOne"].tobytes()
    assert room["makerOfKeys"].tobytes() != room["theSecondHand"].tobytes()
    assert room["orderInRed"].tobytes() != room["closeTheLetter"].tobytes()

ice_key = lambda r,g,b:g>186 and b>189 and r+38<b
least(high_walk,"ironAndInk",(372,72,477,278),ice_key,3100)
assert pixels_in(covered["ironAndInk"],(372,72,477,278),ice_key)<70
for y in (115,164):
    least(covered,"ironAndInk",(346,y,508,y+49),lambda r,g,b:r>212 and g>194 and 132<b<200,4000)
# Keep Veska in view, then follow her hand. First a cold square, then a
# flash of fire, then a face at the sill. After speaking it stays lit.
least(high_walk,"keeperOfTheLastFire",(233,60,388,244),lambda r,g,b:min(r,g,b)>144 and b>r,5080)
least(high_walk,"herBareHand",(132,181,196,250),lambda r,g,b:r>130 and r>g+34 and b<123,754)
pane = (217,116,314,211)
for name in ("circleInThePane", "unlitPane"):
    least(high_walk,name,pane,lambda r,g,b:b>r+36 and 48<r<110,5420)
least(high_walk,"lightTheLoft",pane,lambda r,g,b:min(r,g)>176 and b>130,5300)
for name in ("boyAtTheSill", "windowSun"):
    least(high_walk,name,pane,new_metal,4660)
    least(high_walk,name,(220,166,259,214),lambda r,g,b:r<78 and b<82 and g<61,472)
least(high_walk,"allEightyOne",(72,302,379,339),new_metal,189)
assert high_walk["allEightyOne"].tobytes() != pin_driver["allEighty"].tobytes()
print("PASS the unopened order, Veska, the light, three houses, a saved brick, both key boards and 81 stories")

# Same places, different orders. Check the apparatus itself, away from
# the letterbox text. On the choice table the glove gives way to three
# brass keys on the cloth, or two lit lamps high above the cloth.
for room in (covered, red_rail):
    least(room, "insideWinter", (70, 73, 567, 269), new_metal, 1280)
    least(room, "overTheCourt", (70, 73, 567, 269), new_metal, 1780)
    least(room, "flueWithFour", (70, 73, 567, 269), new_metal, 4200)
    least(room, "keyUnderWool", (131, 152, 381, 242), new_metal, 436)
    least(room, "ordinaryMorning", (264, 105, 389, 219), new_metal, 736)
    assert room["reconsider"].tobytes() != room["aFinalChoice"].tobytes()
    assert room["streetTerms"].tobytes() != room["watchTerms"].tobytes()
    assert room["pleaseSit"].tobytes() != room["ordinaryMorning"].tobytes()
# The sign, wide hat, seat and smaller visitor need room above the dialogue.
# Keep the same lantern visible back home on the other side of the clock.
def spring_light(r, g, b):
    return 167 < r and 150 < g and r > b + 56 and g > b + 46

least(covered, "warmSock", (174, 230, 228, 274), lambda r,g,b: r<130 and g>181 and b>183, 135)
least(red_rail, "watchAtRest", (314, 229, 377, 296), spring_light, 490)
least(red_rail, "mantelLamp", (322, 163, 341, 191), spring_light, 48)
least(red_rail, "aLongWick", (321, 144, 354, 181), spring_light, 80)
least(evening, "somebodysRound", (260, 121, 364, 189), lambda r,g,b: r>201 and g>196 and b>172, 2260)
least(red_rail, "afterTheWatch", (246, 69, 399, 181), lambda r,g,b: b>g and g>111 and r<67, 870)
for views, name in ((covered, "lastBrick"), (red_rail, "thirdLamp")):
    least(views, name, (173, 432, 467, 462), lambda r,g,b: r<170 and g>200 and b>187, 420)
print("PASS hot brick, watch lamp, both rides, Pip and Orrin at the fire")

cloth = (145, 160, 342, 254)
least(covered, "afterTheKey", cloth, new_metal, 1372)
assert pixels_in(red_rail["afterTheKey"], cloth, new_metal) < 1260
# Both facets of each lantern, independently. Neither is lit for the
# street settlement. The third key is exclusive to the streets.
lamp_glass = lambda r, g, b: r > 166 and g > 125 and r - b > 100 and g - b > 52
for lamp in ((241, 120, 271, 167), (313, 120, 341, 167)):
    least(red_rail, "afterTheKey", lamp, lamp_glass, 704)
    assert pixels_in(covered["afterTheKey"], lamp, lamp_glass) < 72
least(covered, "afterTheKey", (189, 196, 222, 214), new_metal, 106)
assert pixels_in(red_rail["afterTheKey"], (189, 196, 222, 214), new_metal) < 25
least(covered, "crewBench", (70, 73, 567, 269), new_metal, 1050)
least(covered, "loftRings", (70, 73, 567, 269), crystal, 420)
assert covered["plumbWrong"].tobytes() != covered["plumbTrue"].tobytes()
# The target ring, then a frost-rimmed opening, then a second hand.
white_ring = lambda r, g, b: min(r, g, b) > 194
least(red_rail, "guardTheWheel", (198, 180, 362, 334), white_ring, 750)
least(red_rail, "highGuard", (127, 190, 276, 344), white_ring, 750)
least(red_rail, "brassCatch", (93, 72, 386, 318), crystal, 810)
least(red_rail, "reflectedHand", (330, 67, 537, 160), crystal, 727)
least(red_rail, "upperCatch", (87, 72, 512, 318), crystal, 3600)
for name in ("secondArm", "gloveOff"):
    least(red_rail, name, (180, 130, 477, 232), new_metal, 992)
least(red_rail, "allEightyTwo", (72, 302, 379, 339), new_metal, 189)
assert red_rail["allEightyTwo"].tobytes() != high_walk["allEightyOne"].tobytes()
print("PASS the court, plummet, crew timing, both guards, two settlements, a seat at breakfast and 82 stories")

def check_watchfire(covered, red_rail):
    # The sled keeps both passengers, the wren, the selected road and
    # the cost legible. Stamps must show up against their own row.
    # Keep warm lettering and brass separate from the white strokes.
    def watch_ink(r, g, b):
        return r > 183 and b > 143 and g > 180

    def paper_ink(r, g, b):
        return min(r, g, b) > 205

    thread_ink = lambda r, g, b: g > 175 and b > 135 and g > r * 1.27
    least(covered, "woodenPeople", (49, 330, 595, 358), watch_ink, 1350)
    # A longer instruction also has plenty of ink, even when the last
    # words spill past the edge. Check both ends and the clear margin.
    least(covered, "woodenPeople", (49, 330, 152, 358), paper_ink, 300)
    least(covered, "woodenPeople", (447, 330, 519, 358), paper_ink, 135)
    spill = pixels_in(covered["woodenPeople"], (600, 330, 640, 358), paper_ink)
    assert spill == 0, ("sled instruction outside margin", spill)
    least(covered, "firstStep", (28, 168, 102, 261), new_metal, 913)
    least(covered, "littleHat", (560, 198, 612, 246), new_metal, 180)
    least(covered, "lastDrift", (474, 294, 603, 327), new_metal, 224)
    least(covered, "twoHome", (447, 83, 596, 122), thread_ink, 189)
    for y in (196, 282):
        least(covered, "twoStars", (547, y - 10, 600, y + 38), new_metal, 220)
        assert pixels_in(covered["fourTrials"], (547, y - 10, 600, y + 38), new_metal) < 15
    least(covered, "aCarriedNote", (337, 136, 461, 269), thread_ink, 495)
    least(covered, "bentIron", (195, 307, 560, 363), thread_ink, 431)
    # No conflicting "Back to the post" during a crossing. Check the
    # compass against the transient task in watchwalk.c, and its ink here.
    least(covered, "paperRunner", (206, 17, 427, 48), watch_ink, 627)
    least(covered, "aboveTheAsh", (332, 58, 624, 96), thread_ink, 890)
    least(covered, "receiptDue", (205, 17, 421, 48), watch_ink, 318)
    for a,b in (("noClock","oneSmallHint"), ("needleKit","aSilverLine"),
                ("oneWatcher","whereILeftIt"), ("twoHome","twoStars"), ("threeStops","bentIron")):
        assert covered[a].crop((20, 76, 611, 418)).tobytes() != covered[b].crop((20, 76, 611, 418)).tobytes()
    # The real glove has a solid ring. Two linked outer plates and the
    # lowered middle plate must be distinguishable without sound.
    least(red_rail, "standFast", (277, 252, 364, 337), watch_ink, 1000)
    least(red_rail, "thinBoards", (157, 176, 271, 267), watch_ink, 719)
    for x in (201, 435):
        least(red_rail, "twoBrightHands", (x - 37, 65, x + 44, 180), crystal, 356)
    least(red_rail, "aRingOfLight", (30, 75, 597, 193), thread_ink, 3200)
    least(red_rail, "secondWatch", (442, 81, 585, 125), thread_ink, 185)
    least(red_rail, "allEightyThree", (72, 302, 379, 339), new_metal, 644)
    assert red_rail["allEightyThree"].tobytes() != red_rail["allEightyTwo"].tobytes()
    # The vault left alone until all stories are finished. The clue
    # changes when the warning is read. From outside the normal radius
    # both the crystal and its pool need to become visible.
    far_stones = (373, 151, 423, 238)
    assert pixels_in(red_rail["unlitFromHere"], far_stones, lit_crystal) < 40
    least(red_rail, "lightFromHere", far_stones, lit_crystal, 165)
    metal = lambda r,g,b: r > 200 and g > 112 and g > b + 39
    apple = lambda r,g,b: r > 167 and g < 106 and b < 103
    tray = (48, 112, 252, 302)
    least(covered, "silverEye", tray, lit_crystal, 370)
    least(covered, "foundersCrack", tray, metal, 5900)
    least(red_rail, "fourTurns", tray, metal, 5220)
    least(red_rail, "appleBranches", tray, apple, 1060)
    for views, pairs in ((covered, (("silverEye", "cheaperLine"), ("foundersCrack", "carryANote"))),
                         (red_rail, (("fourTurns", "fasterAnswer"), ("appleBranches", "restInTheShade"),
                                     ("soundTravels", "crystalLesson")))):
        for a, b in pairs:
            words = (307, 188, 594, 347)
            assert views[a].crop(words).tobytes() != views[b].crop(words).tobytes()
            for name in (a, b):
                least(views, name, words, watch_ink, 1480)
                least(views, name, (302, 359, 577, 397), lit_crystal, 340)
    print("PASS four Watchfire tools, notes, and a distant crystal lit on the return")
    print("PASS the two watches, an extra passenger, a paper courier, the empty armor and 83 stories")


def check_delivery(pail, book):
    def mint(r, g, b):
        return r < 155 and g > 195 and b > 170

    def warm(r, g, b):
        return r > 208 and g > 191 and b > 142

    def post(r, g, b):
        return r > 160 and g < 119 and b < 94 and r - g > 70

    def blue(r, g, b):
        return b > 74 and g > 65 and b > r + 29 and g > r + 23

    # A stranger's first approach, with no notice. Red yard posts,
    # then a paper portrait and the same face at both ends of the walk.
    least(pail, "downTheTrack", (365, 188, 461, 286), blue, 420)
    least(pail, "downTheTrack", (365, 188, 461, 286), post, 716)
    for x in (148, 305):
        least(pail, "yardWarning", (x, 216, x + 37, 280), post, 321)
    least(pail, "yardWarning", (187, 400, 454, 439), new_metal, 934)
    face = pail["meetJemima"].crop((32, 95, 280, 311)).tobytes()
    least(pail, "meetJemima", (97, 203, 207, 302), blue, 1590)
    for name in ("fitAndFollow", "bucketArrival"):
        assert pail[name].crop((24, 66, 272, 282)).tobytes() == face, name
    least(pail, "meetJemima", (324, 233, 590, 261), new_metal, 620)
    least(pail, "meetJemima", (323, 277, 566, 302), warm, 380)
    least(pail, "fitAndFollow", (266, 430, 439, 467), mint, 210)

    least(pail, "rivetLock", (271, 140, 374, 169), warm, 197)
    least(pail, "offThePost", (441, 211, 528, 270), mint, 260)
    least(pail, "offThePost", (280, 278, 363, 341), new_metal, 739)
    least(pail, "loosePin", (285, 140, 355, 164), mint, 96)
    least(pail, "loosePin", (301, 173, 340, 216), mint, 68)
    # The stall is empty on arrival. The cart appears before payment.
    crates = (325, 191, 375, 260)
    least(pail, "bucketArrival", crates, post, 176)
    assert pixels_in(pail["firstToMarket"], crates, post) < 48
    least(pail, "bucketPay", (397, 373, 530, 410), new_metal, 195)
    for y in (165, 223, 282):
        least(pail, "threePails", (259, y - 18, 301, y + 22), new_metal, 205)
    least(pail, "singingStall", (213, 407, 442, 439), new_metal, 370)
    # From the same approach the shelf should gain three striped
    # bottles. The press behind us must no longer occupy the A prompt.
    def stripe(r, g, b):
        return b > 52 and b > r * 2 and b >= g and g - r > 31

    def label(r, g, b):
        return r > 170 and g > 120 and b < 131

    for x in (259, 296, 332):
        rect = (x, 237, x + 33, 262)
        assert pixels_in(pail["justFruit"], rect, stripe) < 20
        least(pail, "threeBottles", rect, stripe, 126)
    for mark in ("justFruit", "threeBottles"):
        assert pixels_in(pail[mark], (147, 412, 428, 432), new_metal) < 85, mark
    least(pail, "turnToJemima", (204, 409, 447, 441), label, 530)
    least(pail, "turnToVico", (82, 409, 383, 441), label, 650)
    least(pail, "aPailForIvi", (249, 258, 279, 282), stripe, 172)
    for mark in ("theSmallPail", "aLittleLip", "twoCleanHands", "whereItWent"):
        least(pail, mark, (28, 292, 611, 442), cream, 1170)
    least(pail, "ivisBottle", (50, 241, 580, 279), stripe, 11200)
    for mark in ("enoughForOne", "bottled"):
        least(pail, mark, (50, 364, 550, 400), label, 612)
    # Read each gap from the approach as well as from the axle board.
    # The lane faces north from below the post. Its horizontal axis is
    # reversed from world X. Mirroring either view must fail here.
    def dark_pail(r, g, b):
        return b > 47 and b > 2 * r and b > g + 12

    def side(r, g, b):
        return b > 106 and b - g > 13 and g > 2 * r

    for row, gap in enumerate((1, 0, 2)):
        for col in range(3):
            x, y = (195, 220, 246)[col], (162, 214, 263)[row]
            field = pixels_in(pail["postAndPails"], (x-10, y-8, x+10, y+8), dark_pail)
            x, y = 155 + col * 165, 155 + row * 72
            board = pixels_in(pail["aQuietAxle"], (x-58, y-12, x+58, y+16), side)
            if gap == col:
                assert field < 35 and board < 90, (row, col, field, board)
            else:
                assert field > 180 and board > 1100, (row, col, field, board)
    least(pail, "loadLocked", (430, 74, 544, 102), label, 310)

    def spoke(r, g, b):
        return r >= 198 and g >= 118 and b < 145

    least(pail, "crossBounce", (430, 221, 486, 291), spoke, 760)
    least(pail, "turnedAside", (289, 164, 354, 233), spoke, 850)
    least(pail, "tuckedUnder", (34, 297, 593, 356), cream, 2100)
    print("PASS the rack from both sides, a changing lane, a parry and the receipt")
    print("PASS three bottles, both sellers, Ivi's pail and the price before and after")
    least(book, "readTheRut", (30, 290, 595, 376), warm, 1850)
    least(book, "aWheelAhead", (281, 193, 367, 285), new_metal, 1090)
    least(book, "allEightyFour", (72, 302, 379, 339), new_metal, 970)
    assert book["allEightyFour"].tobytes() != book["allEightyThree"].tobytes()
    print("PASS Jemima, the three posts, the delivery, a rain chain and 84 stories")


delivery = capture("threeWheels downTheTrack meetJemima yardWarning coopersRail rivetLock offThePost loosePin "
                   "rivetWon fitAndFollow bucketRoad firstToMarket bucketArrival bucketPay smithsHooks threePails singingStall "
                   "justFruit theSmallPail enoughForOne aPailForIvi aLittleLip twoCleanHands ivisBottle bottled whereItWent "
                   "threeBottles turnToJemima turnToVico postAndPails anotherLoad aQuietAxle theLastGap "
                   "loadLocked crossBounce turnedAside aFairSwap tuckedUnder".split(),
                   route="build/pail.txt", index="build/pail-points.txt", width=480, verify=True)
def check_supper(plates, book, day):
    def felt(r, g, b):
        return r > 186 and b > 127 and r > g + 40 and b > g + 12

    def hot(r, g, b):
        return r > 166 and g < 113 and r > 2 * b

    def ink(r, g, b):
        return r > 196 and g > 183 and b > 143

    # Brass over the red press and the sleeve on the bill. A correct
    # prompt alone didn't catch the awning hiding the whole mechanism.
    for name in ("workbench", "duckClose"):
        least(plates, name, (249, 148, 311, 222), new_metal, 69)
        least(plates, name, (225, 215, 314, 275), hot, 430)
    least(plates, "oneMoreBowl", (260, 172, 310, 242), hot, 60)
    least(plates, "heavySide", (354, 172, 463, 252), new_metal, 970)
    least(plates, "feltCap", (431, 188, 464, 219), felt, 115)
    # The duck and purple umbrella were hidden by a wing with the
    # whole company at supper, despite a correct call on the A button.
    least(book, "underCanvas", (172, 132, 262, 189),
          lambda r, g, b: r > 66 and b > r + 8 and r > g + 10, 600)
    least(book, "billWest", (176, 166, 287, 234), new_metal, 970)
    for name in ("lateBowl", "otherSock"):
        least(plates, name, (26, 304, 605, 385), ink, 990)
        for x in (38, 360):
            least(plates, name, (x, 70, x + 233, 279), ink, 11745)
    least(plates, "lateBowl", (147, 388, 509, 417), new_metal, 309)
    for name in ("pipsCup", "firstHelping", "supperYard"):
        least(plates, name, (105, 405, 390, 439), new_metal, 164)
    least(day, "study", (252, 211, 314, 287), ink, 60)
    assert day["study"].tobytes() != day["vicosRound"].tobytes()
    assert book["oneKnock"].tobytes() != book["placeRemembered"].tobytes()
    least(book, "allEightyFive", (72, 302, 379, 339), new_metal, 644)
    assert book["allEightyFive"].tobytes() != book["allEightyFour"].tobytes()
    print("PASS market and yard, both duck handles, old breakfast, two knocks and 85 stories")


bowls = capture("borrowWood extraLid thirteen pipsPlan workbench duckClose heavySide tooHot ivisRemedy feltCap levelLid "
                "oneMoreBowl twoTaps lateBowl otherSock supperYard pipsCup firstHelping".split(),
                route="build/duckling.txt", index="build/duckling-points.txt", width=480, verify=True)
def quiet_trip(spring, ridge, trip):
    def light(r, g, b):
        return min(r, g, b) > 190 and abs(r-b) < 52

    # Wattle follows the rustle on the right. Hook takes the opposite
    # flank. See the open lane all the way through to the green archer.
    least(ridge, "loudBarley", (166, 428, 475, 456), new_metal, 935)
    least(ridge, "splitWatch", (49, 215, 127, 310), new_metal, 1800)
    least(ridge, "splitWatch", (361, 175, 428, 284), lambda r,g,b:r>143 and g<85 and r>b*2, 690)
    least(ridge, "splitWatch", (260, 126, 333, 209), lambda r,g,b:g>r+40 and b>r+25, 160)
    least(ridge, "dropTheRing", (131, 427, 509, 462), new_metal, 1000)
    # The loose end, Reed on the safe bank, the original warning and
    # both halves of the two symbols. The left leaf keeps its stripes.
    least(spring, "theWatch", (113, 219, 181, 253), lambda r,g,b:g>173 and b>149 and r+55<g, 252)
    least(trip, "longEars", (331, 272, 403, 374), lambda r,g,b:r>209 and g>151 and b<160 and r>b+53, 930)
    least(spring, "redTimber", (129, 154, 167, 231), light, 430)
    for y in (171, 196):
        least(spring, "twoRipples", (117, y, 180, y+21), light, 455)
    least(ridge, "peakSign", (118, 167, 182, 221), light, 450)
    least(ridge, "peakSign", (138, 188, 164, 218), new_metal, 150)
    print("PASS the two rows, open lane, missed catch, Reed and both homeward signs")


def check_flock(spring, ridge, book):
    def fleece(r, g, b):
        return min(r, g, b) > 181 and abs(r - b) < 48

    def wind(r, g, b):
        return g > 195 and b > 163 and r + 44 < g

    # A readable pipe mouth, continuous air and a physical bell. The
    # second elbow isn't lit before turning the first.
    least(spring, "bentPipe", (288, 162, 329, 246), new_metal, 286)
    assert pixels_in(spring["fourBends"], (230, 120, 316, 207), wind) == 0
    least(spring, "airThrough", (230, 120, 316, 207), wind, 830)
    least(spring, "airThrough", (462, 202, 534, 275), new_metal, 3110)
    least(spring, "firstLamb", (184, 115, 454, 143), new_metal, 460)
    least(spring, "firstLamb", (16, 315, 245, 349), wind, 300)
    # Separate the arrow in the lane, the whistle mid-flight, the
    # raised hook and its arc from the banners, text and combat HUD.
    least(ridge, "markedLane", (304, 338, 334, 424), fleece, 102)
    least(ridge, "brassPass", (330, 176, 389, 225), new_metal, 315)
    # The turn through barley now finishes on the other side of the lane.
    least(ridge, "hookGathers", (380, 196, 424, 256),
          lambda r, g, b: b > r + 12 and g > r + 10, 435)
    for arc in ((170, 282, 254, 457), (212, 380, 351, 460)):
        least(ridge, "hookGathers", arc, lambda r, g, b: r > 230 and g < 177 and b < 112, 1210)
    least(ridge, "hookGuard", (182, 434, 451, 459), new_metal, 578)
    least(ridge, "emptySack", (144, 430, 498, 461), new_metal, 692)
    for route, choice, y, confirm, flock, x in (
            (spring, "waterForEleven", 249, "springPath", "atTheSpring", 414),
            (ridge, "aLongView", 198, "ridgePath", "grassAtDusk", 55)):
        least(route, choice, (59, y, 272, y + 24), new_metal, 322)
        assert route[choice].crop((123, 320, 525, 351)).tobytes() != \
            route[confirm].crop((123, 320, 525, 351)).tobytes()
        least(route, flock, (x, 188, x + 137, 289), fleece, 802)
    least(book, "allEightySix", (72, 302, 379, 339), new_metal, 644)
    assert book["allEightySix"].tobytes() != book["allEightyFive"].tobytes()
    print("PASS the pipe, the watch, two pastures and 86 stories")


def check_cart(walk, guard, trip):
    def pennant(r, g, b):
        return r > 213 and 65 < g < 157 and b < 72

    flag = (330, 159, 451, 315)
    assert pixels_in(walk["lastPersonIn"], flag, pennant) < 30
    least(walk, "byTheStove", flag, pennant, 320)
    for name in ("aDryCrossing", "aCutSnare", "aPaperBoat"):
        least(walk, name, (37, 420, 593, 466), new_metal, 1570)

    # A feint and a heavy blow point to different posts. The frozen
    # oar itself changes too, even when the tip is no longer on screen.
    head = (165, 190, 273, 234)
    least(guard, "coldTurn", head, crystal, 540)
    assert pixels_in(guard["catchOar"], head, crystal) < 130
    for marked, other, x in (("coldTurn", "catchOar", 287), ("catchOar", "coldTurn", 194)):
        arrow = (x, 286, x + 65, 318)
        least(guard, marked, arrow, new_metal, 237)
        assert pixels_in(guard[other], arrow, new_metal) < 105
    stars = (78, 210, 356, 250)
    least(guard, "sixStars", stars, new_metal, 119)
    assert pixels_in(guard["twoWaysBack"], stars, new_metal) < 35
    for line in ("steelAndWool", "woolOnWheels"):
        least(guard, line, (11, 413, 612, 473), crystal, 531)
    assert guard["steelAndWool"].crop((36, 335, 608, 416)).tobytes() != \
        guard["woolOnWheels"].crop((36, 335, 608, 416)).tobytes()
    least(trip, "allEightySeven", (72, 302, 379, 339), new_metal, 764)
    assert trip["allEightySeven"].tobytes() != trip["allEightySix"].tobytes()
    print("PASS the driver's bowl, both watches, the ice, Talla and 87 stories")


def garnet(r, g, b):
    return r > 108 and r > 2*g and r > b + 50 and b < 100


def tin_light(r, g, b):
    return r > 244 and 214 <= g <= 245 and 139 < b < 205


def check_letters(west, east, owner, trip):
    def ink(r, g, b):
        return b > 93 and b > r + 43 and g > r + 24

    def blue_box(r, g, b):
        return r < 32 and b > r + 60 and g > r + 20

    def stamp(r, g, b):
        return r > 123 and r > g + 46 and b < g + 18

    def plum(r, g, b):
        return b > 85 and b > g + 42 and g < 100 and r > g + 15

    def cap(r, g, b):
        return r > 219 and g > 202 and b > 170

    def help_text(r, g, b):
        return g > 180 and b > 160 and r < g - 33

    def try_again(r, g, b):
        return r > 225 and g < 173 and b < 142

    # The lamp by the door is not the letter box. Check the tin
    # above the slot, both along the road and beside the sale board.
    least(west, "blueApproach", (324, 156, 358, 199), tin_light, 208)
    least(west, "blueArrival", (221, 55, 288, 148), tin_light, 1840)
    least(west, "redApproach", (310, 87, 376, 166), tin_light, 710)
    least(west, "redArrival", (284, 97, 350, 175), tin_light, 818)
    # Also see the box itself below the hanging sign. A traveler's
    # cloak or Hettie's sale board used to cover it on the walk in.
    least(west, "redApproach", (337, 263, 367, 301), tin_light, 126)
    least(west, "blueArrival", (351, 279, 384, 305), blue_box, 502)
    for name in ("redArrival", "blueArrival"):
        least(west, name, (223, 407, 437, 437), new_metal, 550)
    for route, writer, answer in ((west, stamp, ink), (east, ink, stamp)):
        least(route, "lostMail", (166, 170, 450, 318), ink, 880)
        least(route, "underOneGoose", (52, 148, 315, 195), new_metal, 2190)
        least(route, "wrongAddress", (51, 326, 598, 389), try_again, 1250)
        least(route, "deliverHint", (51, 326, 598, 389), help_text, 1120)
        # The signature and whole letter must survive the sit, reload and reread.
        for first, again, pen in (("menuInvite", "tomorrowAgain", writer), ("acceptance", "withHelp", answer)):
            least(route, first, (398, 258, 514, 305), pen, 349)
            paper = (53, 79, 586, 316)
            assert route[first].crop(paper).tobytes() == route[again].crop(paper).tobytes(), (first, again)
        least(route, "tomorrowAgain", (51, 328, 591, 403), help_text, 2200)
        least(route, "withHelp", (51, 328, 591, 403), help_text, 3320)
        # Hettie's sleeves, Marn's cap, a moving goose between them.
        least(route, "roomForTwo", (145, 70, 245, 217), plum, 1040)
        least(route, "roomForTwo", (394, 65, 494, 129), cap, 920)
        goose = (285, 92, 346, 146)
        assert route["roomForTwo"].crop(goose).tobytes() != route["toTheTop"].crop(goose).tobytes()
        least(route, "placeKept", (196, 385, 298, 413), help_text, 188)
        least(route, "twoMenus", (45, 158, 592, 226), new_metal, 2900)
        least(route, "afterDawn", (51, 320, 535, 385), white_line, 1180)
    # Compare only the stamped design. A different landscape behind
    # transparent paper cannot establish that a different tin was used.
    source = Path("src/render/stencils.h").read_text()
    for view, pair in ((west, ("CRESCENT", "MITT")), (east, ("MITT", "CRESCENT")),
                       (owner, ("CRESCENT", "CUP")), (trip, ("PAIR", "DUCK"))):
        for x, tin in zip((216, 424), pair):
            expected = re.findall(r'"([.#]{11})"', source.split(f"[TIN_{tin}] = {{", 1)[1].split("}", 1)[0])
            printed = ["".join("#" if ink(*view["goodCups"].getpixel((x + i * 3, 225 + j * 3))) else "."
                               for i in range(-5, 6)) for j in range(-5, 6)]
            assert len(expected) == 11 and printed == expected, ("goodCups", tin, printed)
    # Both versions fit on two lines. Only the owner's message about
    # the keys reaches these last words on each line.
    for end, minimum in (((514, 89, 560, 115), 59), ((404, 115, 550, 142), 28)):
        least(owner, "goodCups", end, white_line, minimum)
        for route in (west, east, trip):
            assert not pixels_in(route["goodCups"], end, white_line), "goodCups"
    least(trip, "allNinetyThree", (83, 306, 304, 338), new_metal, 775)
    assert trip["allNinetyThree"].tobytes() != trip["allNinetyTwo"].tobytes()


def check_survey(walk, ride, trip):
    def enamel(r, g, b):
        return r > 225 and g > 220 and b > 166 and r > b + 20

    def shut(r, g, b):
        return r > 220 and 89 < g < 181 and b < 118

    def mint(r, g, b):
        return g > 181 and b > 158 and r < g - 42

    def blue_wheel(r, g, b):
        return b > 78 and g > 63 and b > r + 42 and g > r + 32

    def blue_coat(r, g, b):
        return b > 73 and b > r * 1.6 and b > g + 17

    def hare_red(r, g, b):
        return r > 63 and r > 1.82 * g and b > g + 6

    # Raised ears on both approaches. The barred end of each map
    # must become a usable gate, even with the story pin elsewhere.
    least(walk, "postBySupper", (247, 48, 315, 102), enamel, 820)
    least(ride, "postByWater", (247, 60, 315, 114), enamel, 830)
    least(walk, "westPlan", (337, 272, 348, 303), shut, 118)
    least(ride, "eastPlan", (39, 272, 49, 303), shut, 118)
    least(walk, "westOpened", (332, 266, 352, 306), mint, 146)
    least(ride, "eastOpened", (34, 266, 55, 303), mint, 108)
    # Crank focus, a requested hint, and safe controls before committing.
    least(walk, "mapInACoat", (44, 80, 186, 176), white_line, 900)
    least(walk, "theSkyToday", (46, 174, 217, 265), new_metal, 3100)
    least(walk, "turnItLeft", (170, 358, 476, 394), white_line, 535)
    least(walk, "trueToSky", (426, 174, 596, 266), new_metal, 3600)
    least(walk, "leaveThemAsleep", (150, 210, 577, 268), white_line, 1820)
    least(walk, "readTheTerms", (94, 350, 543, 395), shut, 1200)
    least(ride, "coachTerms", (94, 350, 543, 395), shut, 1200)
    least(ride, "twoRunners", (139, 210, 594, 267), white_line, 2000)
    # Lit anchor, warning, opening and subsequent call to hold again.
    # Both runners stay visible as they change places.
    least(ride, "heldByLight", (421, 156, 574, 353), mint, 1220)
    least(ride, "hareSpring", (251, 12, 392, 38), new_metal, 340)
    least(ride, "oneChance", (155, 426, 480, 455), new_metal, 607)
    least(ride, "changingPlaces", (133, 423, 490, 453), new_metal, 1040)
    least(ride, "changingPlaces", (462, 142, 535, 245), blue_wheel, 312)
    least(ride, "changingPlaces", (286, 148, 341, 242), hare_red, 557)
    # Corin's load moves across the open road. Olwen's sleeve passes
    # the pot in the other direction under the new roof.
    least(ride, "glassOnWheels", (90, 205, 192, 240), blue_wheel, 2860)
    least(ride, "turningSpokes", (163, 206, 259, 242), blue_wheel, 2980)
    least(walk, "coveredWay", (59, 102, 596, 162), blue_wheel, 14600)
    least(walk, "postOnTheMove", (154, 219, 219, 278), blue_coat, 680)
    least(walk, "aLetterAhead", (75, 214, 125, 276), blue_coat, 504)
    # The older traveler gets a different signature and a new last page.
    least(trip, "allNinetyTwo", (83, 306, 304, 338), new_metal, 775)
    least(trip, "olwensDoor", (118, 359, 565, 391), new_metal, 1100)
    assert trip["allNinetyTwo"].tobytes() != trip["allNinetyOne"].tobytes()
    assert trip["olwensDoor"].crop((50, 352, 588, 391)).tobytes() != walk["olwensDoor"].crop((50, 352, 588, 391)).tobytes()
    print("PASS both gates, mirror controls, two mechanical hares, signed traffic and the 92nd story")


def check_lamps(west, east, guests, trip):
    # Both saved signs show up on the actual roadside, with a clear
    # driver, traveler and doorway after stepping off or reloading.
    least(west, "byMarn", (224, 143, 334, 166), rose_floor, 860)
    least(west, "hettiesTurn", (256, 157, 307, 189), garnet, 153)
    least(west, "holdingLight", (251, 78, 374, 208), tin_light, 4400)
    least(west, "holdingLight", (140, 170, 181, 249), new_metal, 430)
    least(west, "glowHome", (181, 262, 330, 397), garnet, 7240)
    least(west, "glowHome", (350, 155, 455, 205), tin_light, 2160)
    least(east, "lateBench", (172, 180, 244, 249), tin_light, 1230)
    least(west, "oneMoon", (279, 148, 365, 239), white_line, 2100)
    least(west, "wrongLamp", (105, 300, 521, 332), new_metal, 1030)
    least(west, "boxSeat", (163, 274, 220, 346), new_metal, 894)
    least(west, "boxSeat", (89, 214, 131, 261), tin_light, 306)
    least(west, "boxSeat", (475, 100, 549, 178), tin_light, 1000)
    least(east, "oldHouse", (182, 333, 435, 368), new_metal, 562)
    least(guests, "aThirdClick", (39, 337, 603, 397), white_line, 2600)
    least(guests, "openHouse", (46, 246, 587, 307), white_line, 2450)
    least(guests, "dinahsSeat", (78, 292, 154, 337), new_metal, 403)
    least(trip, "breakfastTin", (273, 149, 363, 242), white_line, 2420)
    least(trip, "allNinetyOne", (83, 306, 253, 338), new_metal, 548)
    assert trip["allNinetyOne"].tobytes() != trip["allNinety"].tobytes()
    print("PASS both lamps, the night cart, Dinah at the inn and the 91st story")


def check_slate(roof, guard, trip):
    # Use the actual footprints of the hanging lamp, wool and red arch.
    least(roof, "coldSupper", (157, 133, 200, 180), new_metal, 110)
    least(roof, "byTheThumb", (342, 210, 392, 254), rose_floor, 232)
    least(roof, "scarletArch", (157, 62, 415, 348), rose_floor, 5000)
    least(roof, "cutMap", (68, 304, 317, 318), new_metal, 700)
    least(roof, "quietCut", (83, 315, 247, 390), crystal, 300)
    least(roof, "oneHint", (188, 311, 456, 354), new_metal, 840)
    least(roof, "allThreePins", (555, 128, 604, 305), crystal, 240)
    least(roof, "highLight", (297, 258, 425, 349), crystal, 2900)
    least(roof, "threeChairs", (391, 181, 477, 280), white_line, 81)
    least(guard, "brassRing", (369, 135, 561, 274), new_metal, 1540)
    for view in ("brassRing", "twiceRound"):
        least(guard, view, (228, 65, 424, 95), crystal, 680)
    warning_flag(guard, "twiceRound", 611, 1)
    least(guard, "firstSafe", (201, 12, 623, 51), new_metal, 1200)
    # During cover this space used to direct defenders out of the cut.
    least(guard, "guardHere", (214, 15, 455, 54), crystal, 1830)
    for view in ("westLight", "farShield"):
        least(guard, view, (66, 268, 526, 450), crystal, 7100)
    least(trip, "allNinety", (70, 300, 216, 342), new_metal, 485)
    assert trip["allNinety"].tobytes() != trip["allEightyNine"].tobytes()
    print("PASS two patrols, the gold line and a sheltered passage through story 90")


def check_schoolyard(boat, rain, trip, wild):
    # Walking up to the flag, sliding the spool, crossing and seeing
    # how far the red rug reaches. Measure the same strips of water.
    least(boat, "byTheFlag", (401, 117, 463, 172), new_metal, 674)
    near, far = (226, 277, 396, 328), (220, 165, 397, 210)
    least(boat, "readyToGo", near, new_metal, 3110)
    least(boat, "twoOnShore", far, new_metal, 4110)
    assert pixels_in(boat["halfway"], near, new_metal) < 1010
    assert pixels_in(boat["twoOnShore"], near, new_metal) < 420
    for name in ("readyToGo", "littleHelp", "lowSide", "cupAndRug"):
        least(boat, name, (27, 429, 610, 463), new_metal, 765)
    rug = (242, 160, 409, 299)

    def rose(r, g, b):
        return r > 177 and r > g + 66 and g < 125 and b < 139

    assert not pixels_in(boat["tinyChart"], rug, rose)
    for name in ("theLongRug", "fivePlates"):
        least(boat, name, rug, rose, 8450)
    for name in ("fullCup", "rainBoat"):
        # Two packs on the left, no guest. Teacake brought a cup in a shower.
        least(rain, name, (227, 24, 288, 63), new_metal, 511)
        least(rain, name, (342, 20, 618, 70), new_metal, 572)
    # Teacake's extra pack is explained in words as well as pictures.
    least(rain, "fullCup", (309, 370, 550, 394), new_metal, 765)
    cup = (26, 26, 295, 70)
    assert rain["fullCup"].crop(cup).tobytes() != boat["readyToGo"].crop(cup).tobytes()
    # The last striped piglet breaks ranks and runs back to the family.
    end = (450, 223, 570, 380)
    def stripe(r, g, b):
        return r > 1.1*g and g > b*.93 and r > 39 and g > 27

    least(wild, "countingSnouts", end, stripe, 339)
    assert pixels_in(wild["caughtUp"], end, stripe) < 50
    least(trip, "allEightyNine", (70, 300, 312, 342), new_metal, 652)
    least(trip, "fourSmallSignatures", (456, 48, 542, 191), new_metal, 2214)
    assert trip["allEightyNine"].tobytes() != trip["allEightyEight"].tobytes()
    prints = trip["fourSmallSignatures"]
    paws = [prints.getpixel(point) for point in ((479,171), (509,192), (477,212), (506,232))]
    assert len(set(paws)) == 4 and min(max(rgb) for rgb in paws) > 154, paws
    print("PASS the flag, packs, two shores, picnic rug, straggler and four pawprints")


def check_orders(hive, inn, trip):
    # Same walk to the same face of the bench. Sky glass and the
    # little paid docket appear only after the two signed transactions.
    sight = (339, 216, 377, 244)
    clip = (319, 288, 334, 308)
    def ticket(r, g, b):
        return b > 116 and g > 91 and b > r + 58 and b > g + 21

    assert not pixels_in(hive["emptyBench"], sight, crystal)
    assert not pixels_in(hive["emptyBench"], clip, ticket)
    least(hive, "workingBench", sight, crystal, 211)
    least(hive, "workingBench", clip, ticket, 63)

    # Follow the active wheel, the correction, both quotes, the held
    # return and the older traveler's two independent reductions.
    first, last = (36, 144, 42, 200), (36, 274, 42, 330)
    for name, on, off in (("oldAddress", first, last), ("newAddresses", last, first)):
        least(hive, name, on, new_metal, 242)
        assert not pixels_in(hive[name], off, new_metal)
    hint = (45, 371, 595, 405)
    assert hive["wrongCut"].crop(hint).tobytes() != hive["readTheCuts"].crop(hint).tobytes()
    for name in ("firstString", "readTheCuts", "firstOrder", "readThePrice", "buyOneParcel", "bothReceipts"):
        least(hive, name, (26, 431, 610, 459), new_metal, 740)
    least(inn, "keptAside", (104, 369, 560, 402),
          lambda r, g, b: r > 222 and 90 < g < 174 and b < 140, 906)
    least(trip, "returningPartner", (252, 250, 536, 311), crystal, 987)
    least(trip, "allEightyEight", (70, 300, 312, 342), new_metal, 892)
    assert trip["allEightySeven"].tobytes() != trip["allEightyEight"].tobytes()
    print("PASS the three wheels, a held parcel, two discounts, the glass, blue receipt and 88 stories")


def check_styles(new, trip, smith):
    # The compiled table checks the sums. Here we want the actual ink
    # for each amount, cost, action, preparation and timed response.
    gold = lambda r,g,b: (r,g,b) == (255,204,105)
    aqua = lambda r,g,b: (r,g,b) == (129,230,211)
    cream = lambda r,g,b: (r,g,b) == (255,242,214)
    least(new, "beforeTheForge", (268,244,619,328), cream, 938)
    for book, name in ((new,"firstBalance"),(new,"firstBowHit"),(smith,"theMaulNow"),(trip,"lateBalance")):
        least(book, name, (265,115,619,150), aqua, 300)
        least(book, name, (529,294,600,323), gold, 55)
        least(book, name, (270,328,604,390), cream, 420)
        least(book, name, (23,410,242,438), aqua, 170)
    for name in ("braced","onGlass","inThePool","stayInReach"):
        least(new, name, (269,192,620,219), cream, 420)
        least(new, name, (269,220,620,249), cream, 310)
        least(new, name, (269,267,618,391), cream, 1510)
    for book, name in ((smith,"takeTheWeight"),(trip,"lightLesson"),(trip,"rootLesson")):
        least(book, name, (269,192,620,219), aqua, 417)
        least(book, name, (269,221,620,248), aqua, 297)
        least(book, name, (269,267,618,391), cream, 1510)
    least(trip, "lateCraft", (269,192,620,219), cream, 550)
    least(trip, "lateCraft", (269,221,620,248), aqua, 189)
    for name in ("glassPetals","rootsAndGlass"):
        least(trip, name, (13,154,178,184), aqua, 222)
    least(trip, "rootsAndGlass", (163,110,461,146), gold, 552)
    least(smith, "myTurn", (23,104,38,127), gold, 26)
    least(smith, "myTurn", (15,101,144,131), gold, 192)
    assert pixels_in(smith["replySpent"], (15,101,144,131), gold) < 24
    print("PASS first kit, preview, growth, four styles, two spells and the live counter prompt")


def check_sitting(new, trip, friends):
    # Check the rendered characters, not just their names. Pair the
    # empty and fitted plates so the painted scenery cannot pass alone.
    yellow = lambda r,g,b: (r,g,b) == (255,204,105)
    aqua = lambda r,g,b: (r,g,b) == (129,230,211)
    letter = lambda r,g,b: (r,g,b) == (255,242,214)
    blade = lambda r,g,b: r > 216 and g > 245 and b > 244
    glass = lambda r,g,b: r < 96 and g > 94 and b > 123 and g > r+61
    amber = lambda r,g,b: r > 182 and 113 < g < 224 and b < 91
    wool = lambda r,g,b: r > 154 and 126 < g < 245 and b > 88 and 0 < r-b < 95
    russet = lambda r,g,b: r > 162 and r > g+46 and g > b
    snow = lambda r,g,b: r > 222 and g > 180 and b > 127
    face = (55,108,163,198)
    left = (11,65,105,206)
    crystal = (17,62,98,148)
    for name in ("newCoat","twoEmptyHands","oakHandle","bowPlease","keepBoth","staffPlease",
                 "bowInHand","keepPracticing","readEye","aFirstHand","oneMorning","closerPlease",
                 "aProfile","noChanging","myOwnCoat","stillMine"):
        least(new, name, (13,410,625,466), yellow, 250)
    for name, tab in (("newCoat",0),("staffPlease",1),("readEye",2),("aFirstHand",3),("oneMorning",4)):
        x = 17 + tab*122
        least(new, name, (x,47,x+118,50), yellow, 330)
    least(new, "newCoat", face, russet, 99)
    least(new, "oakHandle", left, blade, 344)
    assert pixels_in(new["myOwnCoat"], left, blade) < 40
    least(new, "stillMine", left, blade, 344)
    least(new, "staffPlease", crystal, glass, 313)
    assert pixels_in(new["newCoat"], crystal, glass) < 28
    least(new, "bowPlease", (148,166,222,323), amber, 502)
    least(new, "keepBoth", (266,270,611,299), yellow, 300)
    least(new, "noChanging", (126,409,521,440), yellow, 880)
    least(new, "shieldTurns", (128,411,555,460), yellow, 390)
    # The dog rests on the right. The macaw goes on the shoulder.
    least(friends, "onTheRug", (162,249,234,360), wool, 3500)
    least(friends, "twoFaces", (33,198,78,281), amber, 347)
    assert pixels_in(friends["onMyShoulder"], (162,249,234,360), wool) < 1024
    least(trip, "lateCoat", (138,221,242,361), snow, 3978)
    least(trip, "nextToCinder", (132,219,247,363), glass, 1240)
    for name in ("coldHere","lightHere","lightAndSeed","springHere","sixFingers","lookingBackHome"):
        least(trip, name, (264,72,620,387), aqua, 122)
        least(trip, name, (264,72,620,387), letter, 132)
    for name in ("bowPlease","noChanging"):
        least(new,name,(401,189,492,250),letter,150)
        least(new,name,(503,189,609,250),yellow,150)
    least(trip, "takeALook", (18,409,188,437), yellow, 313)
    least(trip, "takeALook", (402,192,491,255), letter, 185)
    least(trip, "takeALook", (506,192,595,255), yellow, 151)
    print("PASS five portrait tabs, two travelers, four companions, preview, change and blocked change")


spring_views = capture("pastTheLamp redTimber lensWarning theWatch bentPipe windHowls fourBends airThrough "
                       "bellSounds gateHandle waterForEleven springPath firstLamb elevenSails atTheSpring blackKnees twoRipples".split(),
                       route="build/whistle.txt", index="build/whistle-points.txt", width=480, verify=True)
ridge_views = capture("watchRules markedLane stepClear brassPass hookGathers hookGuard pastGold loudBarley leaveTheRow splitWatch dropTheRing downHurdle "
                      "emptySack aLongView ridgePath ridgeFlock grassAtDusk peakSign".split(),
                      route="build/hurdle.txt", index="build/hurdle-points.txt", width=480, verify=True)
new_sitting = capture(("littlestFrame newCoat twoEmptyHands beforeTheForge oakHandle firstBalance "
                       "braced onGlass inThePool stayInReach firstBowHit bowPlease keepBoth staffPlease bowInHand "
                       "keepPracticing readEye aFirstHand oneMorning closerPlease aProfile noChanging tryTheString "
                       "shieldTurns throughWithSteel myOwnCoat stillMine").split(),
                      route="build/portrait.txt", index="build/portrait-points.txt", width=low_width, verify=True)
cart_walk = capture(("oneBowlShort owlThreshold onTwoWheels extraBowl sixSpokes looseThread knifeHint aPaperBoat "
                     "wornOrNot whichJourney quiltLesson aDryCrossing aCutSnare yardBend soupHalfway firstStamp "
                     "threeWheels towardSoup lastPersonIn forWhoeverDrove byTheStove").split(),
                    route="build/pennant.txt", index="build/pennant-points.txt", width=low_width, verify=True)
cart_guard = capture(("soupSpilt oarRest fromTheCoat keepACup firstOar twoWaysBack coldTurn catchOar noTurnYet "
                      "nextEnd cartReply secondCourse sixStars findTheForge atHerSide tallaLesson steelAndWool "
                      "woolOnWheels").split(),
                     route="build/scull.txt", index="build/scull-points.txt", width=low_width, verify=True)
hive = capture(("crateByRoad firstString copiedString otherCrate underTheKnot bothStrings glassForThePress "
                "atThePress emptyBench oldAddress wrongCut readTheCuts newAddresses underTheInk straightHome "
                "newFittings hungUp supperForSix lastFitting firstOrder readThePrice paidInFull returnTrip "
                "buyOneParcel sentHome bothReceipts moneyAndGoods awayFromThePress paidPress workingBench").split(),
               route="build/beeline.txt", index="build/beeline-points.txt", width=low_width, verify=True)
supplies = capture(("crateByRoad firstString atThePress straightHome supperForSix lastFitting firstOrder "
                    "paidInFull returnTrip keptAside moneyAndGoods awayFromThePress").split(),
                   route="build/hinges.txt", index="build/hinges-points.txt", width=low_width, verify=True)
school_boat = capture(("byTheFlag tinyChart lowSide readyToGo halfway twoOnShore littleHelp "
                       "cupAndRug secondCrossing theLongRug fivePlates picnic").split(),
                      route="build/plimsoll.txt", index="build/plimsoll-points.txt", width=low_width, verify=True)
by_the_road = capture("halfARick roofAndBench noMortar seatForTwo".split(),
                      route="build/wayside.txt", index="build/wayside-points.txt", width=low_width, verify=True)
steady_hands = capture(("whichBasket thisBasket sockInATree goodBasket whoWasIt wrongThief nearlySpilled "
                        "aSmallBell thereSheIs walkedHome levelRail leanedOnIt").split(),
                       route="build/goodhands.txt", index="build/goodhands-points.txt", width=low_width, verify=True)
two_dens = capture("anotherSlip captainsSlip secondDen upAPost sitDownCaptain".split(),
                   route="build/captainsround.txt", index="build/captainsround-points.txt", width=low_width, verify=True)
one_lamp = capture("fromThisSide standingThere lampFirst wardensPlate plateBehind twoHandles".split(),
                   route="build/onelamp.txt", index="build/onelamp-points.txt", width=low_width, verify=True)
best_cap = capture("bestCap firstFeather oneBadTurn holdOn sheBows tickOnHerStool saucepanLid tickHoldsOn giltFeather".split(),
                   route="build/oldfriend.txt", index="build/oldfriend-points.txt", width=low_width, verify=True)
in_rain = capture(("bankWide", "bankClose", "riverDrop", "wetFlag", "fullCup", "rainBoat"),
                  route="build/cloudcup.txt", index="build/cloudcup-points.txt", width=low_width, verify=True)
under_roof = capture(("coldSupper byTheThumb scarletArch goldThread cutMap threeNotches byTheWall woodenRack "
                      "oneHint allThreePins highLight quietCut threeChairs hotOne").split(),
                     route="build/shutters.txt", index="build/shutters-points.txt", width=low_width, verify=True)
toll_guard = capture(("brassRing splitPlate firstSafe twiceRound guardHere westLight farShield lampBetween").split(),
                     route="build/gatewatch.txt", index="build/gatewatch-points.txt", width=low_width, verify=True)
west_lamp = capture(("byMarn pleaseDrive oneMoon oneToGo hettiesTurn twoAddresses wrongLamp tellMeAgain "
                     "atSundown boxSeat byTheSleeve glowHome holdingLight aThirdClick").split(),
                    route="build/lampglass.txt", index="build/lampglass-points.txt", width=low_width, verify=True)
east_lamp = capture("canWait keptYourTin workShield oldHouse lateBench changedMind".split(),
                    route="build/nightride.txt", index="build/nightride-points.txt", width=low_width, verify=True)
visiting = capture("aThirdClick openHouse dinahsSeat".split(),
                   route="build/dinah.txt", index="build/dinah-points.txt", width=low_width, verify=True)
walk_post = capture(("postBySupper mapInACoat westApproach thePointer westPlan postOnFoot "
                     "theSkyToday turnItLeft trueToSky gooseLine lastBellPrint twoWaysHome "
                     "readTheTerms olwensDoor coveredWay supplied westOpened weatherproof "
                     "postOnTheMove leaveThemAsleep aLetterAhead").split(),
                    route="build/turnglass.txt", index="build/turnglass-points.txt", width=low_width, verify=True)
ride_post = capture(("postByWater eastApproach theClapper eastPlan coachDriver twoRunners "
                     "heldByLight hareSpring oneChance changingPlaces brassAtRest clapperLine "
                     "lastGoosePrint fastEnough coachTerms corinsLetter newRoad glassPrice "
                     "eastOpened rideWithPost corinByDay windowDelivery glassOnWheels "
                     "turningSpokes").split(),
                    route="build/turnbell.txt", index="build/turnbell-points.txt", width=low_width, verify=True)
last_letters = ("webbedFoot lostMail blueCloth underOneGoose kettleBox wrongAddress deliverHint menuInvite "
                "lastWindow acceptance backWithBoth goodCups roomForTwo importantQuestions toTheTop placeKept "
                "tomorrowAgain withHelp postAtDawn twoMenus hotToast afterDawn").split()
first_west = capture(last_letters + "byHeart redApproach redArrival blueApproach blueArrival".split(),
                     route="build/knocker.txt", index="build/knocker-points.txt", width=low_width, verify=True)
first_east = capture(last_letters + ["twoKnees"],
                     route="build/cushion.txt", index="build/cushion-points.txt", width=low_width, verify=True)
inn_owner = capture("openHouse lastWindow blueArrival rightCushion goodCups roomForTwo".split(),
                    route="build/innkeys.txt", index="build/innkeys-points.txt", width=low_width, verify=True)
check_letters(first_west, first_east, inn_owner, red_rail)
check_survey(walk_post, ride_post, red_rail)
check_lamps(west_lamp, east_lamp, visiting, red_rail)
check_slate(under_roof, toll_guard, red_rail)
check_schoolyard(school_boat, in_rain, red_rail, wild)
check_orders(hive, supplies, red_rail)
check_cart(cart_walk, cart_guard, red_rail)
check_sitting(new_sitting, red_rail, pets)
check_styles(new_sitting, red_rail, forge)
check_flock(spring_views, ridge_views, red_rail)
quiet_trip(spring_views, ridge_views, arches)
check_supper(bowls, red_rail, day)
check_delivery(delivery, red_rail)
check_watchfire(covered, red_rail)
if presentation is not None:
    presentation.finish()
