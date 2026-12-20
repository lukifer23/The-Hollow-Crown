"""Cut short review reels from a real, recorded route with its own audio.

Use named simulation moments and whole frames at 30 fps. Each cut starts
a chosen number of frames before a marker and ends just after it.
"""
import argparse
from pathlib import Path
import subprocess
from tour import markers


def reel(movie, index, ranges, dest):
    frames=markers(index)
    options=[]
    edits=[]
    for i,cut in enumerate(ranges):
        marker,before,after=cut.split(",")
        start=frames[marker]-int(before)
        stop=frames[marker]+int(after)+1
        if start<0 or stop<=start:
            raise ValueError(cut)
        seconds=(stop-start)/30
        fade=min(seconds/3,.154)
        options.extend(["-ss",f"{start/30:.8f}", "-t",f"{seconds:.8f}", "-i",str(movie)])
        edits.extend([f"[{i}:v]setpts=PTS-STARTPTS[v{i}]",
                      f"[{i}:a]asetpts=PTS-STARTPTS,afade=t=in:d={fade},"
                      f"afade=t=out:st={seconds-fade}:d={fade}[a{i}]"])
    pair="".join(f"[v{i}][a{i}]" for i in range(len(ranges)))
    edits.append(f"{pair}concat=n={len(ranges)}:v=1:a=1[v][a]")
    subprocess.run(["ffmpeg","-n","-loglevel","error",*options,
                    "-filter_complex",";".join(edits),"-map","[v]","-map","[a]",
                    "-c:v","libx264","-crf","24","-threads","3","-pix_fmt","yuv420p",
                    "-c:a","aac","-b:a","80k","-movflags","+faststart",str(dest)],check=True)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("route")
    p.add_argument("output",type=Path)
    p.add_argument("cuts",nargs="+",help="marker,frames-before,frames-after")
    args=p.parse_args()
    base=Path("build")
    movie="First-Light" if args.route=="adventure" else args.route
    index="points.txt" if args.route=="adventure" else args.route+"-points.txt"
    reel(base/(movie+".mp4"),base/index,args.cuts,args.output)
