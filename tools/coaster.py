"""Cut a continuous, measured descent from the roads that paint the terrain."""
import json
import math
from pathlib import Path
import sys


def along(a, b, d):
    f = d / math.dist(a, b)
    return tuple(x + (y - x) * f for x, y in zip(a, b))


def route(roads):
    ox, oats = roads["ox_cart"], roads["oat_road"]
    assert ox[-2:] == [[448, -80], [448, -48]] and oats[5] == [80, -68]
    assert roads["charcoal"][:2] == [oats[8], ox[0]]
    path = [[448, -66], *ox[-2::-1], *oats[8:4:-1]]
    corners = [[402,-92], [362,-112], [372,-87], [263,-56], [163,-62], [147,-40]]
    posts, turns, distances = [path[0]], [], [0.]
    middle = 0

    def put(pt):
        size = math.dist(pt, posts[-1])
        assert .03 < size < 40
        posts.append(pt)
        distances.append(distances[-1]+size)

    # Fillets stay within the existing packed-earth surface. Keep a knot
    # exactly at the centre of every scored bend for both the ear and eye.
    for a,b,c in zip(path,path[1:],path[2:]):
        assert min(math.dist(a,b),math.dist(b,c)) > 8
        u, v = along(b,a,3.5), along(b,c,3.5)
        for j in range(9):
            t = j / 8
            pt = tuple((1-t)**2*x + 2*(1-t)*t*y + t*t*z for x,y,z in zip(u,b,v))
            put(pt)
            if j != 4:
                continue
            if b == [336,-104]:
                middle = distances[-1]
            if b in corners:
                assert b == corners[len(turns)]
                cross = (b[1]-a[1])*(c[0]-b[0]) - (b[0]-a[0])*(c[1]-b[1])
                assert cross != 0
                turns.append((distances[-1], "L" if cross < 0 else "R"))
    put(path[-1])
    assert len(posts) < 256 and "".join(d for _,d in turns) == "LRLLRL"
    assert turns[2][0]+25 < middle < turns[3][0]-40
    assert min(r[0]-l[0] for l,r in zip(turns,turns[1:])) > 21
    return list(zip(distances,posts)), turns, middle


def generate():
    roads = {name:path for name,_,path in json.loads(Path("content/hearthvale.json").read_text())["roads"]}
    rail, turns, stop = route(roads)
    data = ["static const RailKnot carriageway[] = {"]
    data += [f"    {{{d:.5f}f, {{{x:.5f}f, {z:.5f}f}}}}," for d,(x,z) in rail]
    data += ["};", "static const Bend bends[] = {"]
    data += [f"    {{{d:.5f}f, {side}}}," for d,side in turns]
    data += ["};", f"static const float birches = {stop:.5f}f;"]
    return "\n".join(data)+"\n"


if __name__ == "__main__":
    Path(sys.argv[1]).write_text(generate())
