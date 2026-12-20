"""Capture gameplay at simulation events, independent of the speed of the route."""
import argparse
import csv
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw


def markers(path):
    records = {}
    for line in Path(path).read_text().splitlines():
        name, index, x, z, area, page = line.split()
        assert name.isidentifier() and name not in records
        records[name] = int(index)
    return records


def capture(names=(), width=480, binary="build/crown", route="build/adventure.txt",
            index="build/points.txt", verify=False, metrics=None):
    frames = markers(index)
    names = names or list(frames)
    count = max(frames[name] for name in names)+1
    if verify:
        count = len(Path(route).read_text().splitlines())//2
    with tempfile.TemporaryDirectory() as d:
        cmd = [binary, "--hidden", "--bench", f"{d}/run.csv", "--width", str(width),
               "--trace", route, "--frames", str(count)]
        if verify:
            cmd.append("--verify-story" if Path(route).stem=="adventure" else "--verify-"+Path(route).stem)
        for name in names:
            cmd.extend(["--snap", str(frames[name]), f"{d}/{name}.bmp"])
        env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
        subprocess.run(cmd, check=True, env=env)
        if metrics is not None:
            with open(f"{d}/run.csv") as stream:
                metrics(csv.DictReader(stream))
        return {name: Image.open(f"{d}/{name}.bmp").convert("RGB") for name in names}


def gallery(views, output):
    output.mkdir(parents=True, exist_ok=True)
    cols = min(4,len(views))
    sheet = Image.new("RGB",(cols*320, ((len(views)+cols-1)//cols)*260), "#0c1821")
    draw = ImageDraw.Draw(sheet)
    for i,(name,im) in enumerate(views.items()):
        im.save(output / (name+".png"))
        pos = (320*(i%cols), 260*(i//cols))
        sheet.paste(im.resize((320,240)), pos)
        draw.text((pos[0]+4,pos[1]+243),name,fill="#e9c585")
    sheet.save(output/"gallery.png")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--route",choices=["adventure","village","lamp","hunt","score","roads","ride","wild","river","snow","spar","inscribe","parade","foundry","kite","trail","quilt","weave","forest","glide","kestrel","longroad","ridge","crossing","livingday","secondchance","unmarked","mill","school","postmark","homestead","detour","naturalist","odyssey","visitors","lark","wedding"],default="adventure")
    p.add_argument("names",nargs="*")
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--binary", default="build/crown")
    p.add_argument("--out",type=Path,default=Path("build/tour"))
    a=p.parse_args()
    main=a.route=="adventure"
    points="build/points.txt" if main else f"build/{a.route}-points.txt"
    gallery(capture(a.names,a.width,a.binary,route=f"build/{a.route}.txt",index=points,
                    verify=not a.names and (main or a.route in ("roads","river","snow","spar","inscribe","parade","foundry","kite","trail","quilt","weave","forest","glide","kestrel","longroad","ridge","crossing","livingday","secondchance","unmarked","mill","school","postmark","homestead","detour","naturalist","odyssey","visitors","lark","wedding"))),a.out)
