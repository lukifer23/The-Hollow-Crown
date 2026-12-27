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
        if not name.isidentifier() or name in records:
            raise ValueError(f"{path} has a duplicate or invalid picture name {name!r}")
        records[name] = int(index)
    return records


def capture(names=(), width=480, binary="build/crown", route="build/adventure.txt",
            index="build/points.txt", verify=False, metrics=None, save_times=None):
    points = markers(index)
    return replay(names or list(points), points, width, binary, route, verify, metrics, save_times)


def replay(names, points, width, binary, route, verify, metrics=None, save_times=None, inspect=None, report=None):
    """Run one fresh application. An empty shot list is valid for a complete replay."""
    if verify:
        recording = Path(route).read_bytes()
        ticks = recording.count(b"\n")
        if not ticks or ticks % 2 or not recording.endswith(b"\n"):
            raise ValueError(f"Incomplete trace {route}")
        count = ticks // 2
    else:
        count = max(points[name] for name in names) + 1
    with tempfile.TemporaryDirectory() as d:
        cmd = [binary, "--hidden", "--bench", f"{d}/run.csv", "--width", str(width),
               "--trace", route, "--frames", str(count)]
        if save_times is not None:
            cmd.extend(["--save-times", f"{d}/requests.csv"])
        if verify:
            name = Path(route).stem
            cmd.append("--verify-" + {"adventure": "story", "visor": "inscribe"}.get(name, name))
        for name in names:
            cmd.extend(["--snap", str(points[name]), f"{d}/{name}.bmp"])
        env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
        if report is None:
            subprocess.run(cmd, check=True, env=env)
        else:
            run = subprocess.run(cmd, check=True, env=env, text=True, stdout=subprocess.PIPE)
            report(run.stdout, count)
        if inspect is not None:
            inspect(Path(d) / "run.csv", count)
        if metrics is not None:
            with open(f"{d}/run.csv") as stream:
                metrics(csv.DictReader(stream))
        if save_times is not None:
            save_times(Path(d) / "run.csv", Path(d) / "requests.csv")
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
    routes = (Path(__file__).resolve().parents[1] / "tests/routes.txt").read_text().splitlines()
    p.add_argument("--route", choices=["adventure", *routes], default="adventure")
    p.add_argument("names",nargs="*")
    p.add_argument("--width",type=int,default=480)
    p.add_argument("--binary", default="build/crown")
    p.add_argument("--out",type=Path,default=Path("build/tour"))
    a=p.parse_args()
    main=a.route=="adventure"
    points="build/points.txt" if main else f"build/{a.route}-points.txt"
    gallery(capture(a.names,a.width,a.binary,route=f"build/{a.route}.txt",index=points,
                    verify=not a.names),a.out)
