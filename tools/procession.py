"""Build Mallow's signed arc table from the same road nodes as terrain paint."""
import json
import math
from pathlib import Path
import sys

from routines import check, unique


def compile_walk(data, region):
    check(data.keys() == {"schema", "legs"} and data["schema"] == 1, "Unknown procession")
    roads = {name: nodes for name, width, nodes in region["roads"]}
    check(len(roads) == len(region["roads"]), "Duplicate lane")
    places = {p[1]: p for p in region["places"]}
    check(len(places) == len(region["places"]), "Duplicate landmark")
    stops = ["BEELINE", "RELAY", "LONELY_BEECH"]
    check(len(data["legs"]) == len(stops) - 1, "Missing road")
    out = ["// Produced by tools/procession.py"]
    legs, last = [], None
    for index, leg in enumerate(data["legs"]):
        check(leg.keys() == {"from", "to", "path"}, "Specify path and both stops")
        check([leg["from"], leg["to"]] == stops[index:index+2], "Incorrect stops")
        path = []
        for point in leg["path"]:
            check(type(point) is list, "Expected a point or lane")
            if len(point) == 3:
                lane, a, b = point
                check(lane in roads, "Unknown lane")
                n = len(roads[lane])
                check(all(type(k) is int and 0 <= k < n for k in (a,b)) and a != b, "Invalid node")
                d = 1 if a < b else -1
                path.extend(roads[lane][k] for k in range(a, b + d, d))
            else:
                check(len(point) == 2 and all(type(k) in (int,float) for k in point), "Invalid point")
                path.append(point)
        check(2 <= len(path) <= 24, "Bad length")
        check(last is None or path[0] == last, "Gap at stop")
        for key, point in (("from",path[0]),("to",path[-1])):
            name = leg[key]
            check(name in places, "Missing landmark")
            obj = places[name]
            clearance = math.dist(point,obj[3:5]) - obj[5]
            # The mare waits clear of the full 6.6 m walking circle.
            if name == "LONELY_BEECH":
                check(7.6 <= clearance+obj[5] <= 9, "Inside the ring or too far from the tree")
            else:
                check(1.15 <= clearance <= 3.25, "Outside stop at " + name)
        last = path[-1]
        for point in path:
            check(math.dist(point,(0,24)) < region["radius"] - 3, "Out of bounds")
        distances = [0.]
        for a,b in zip(path, path[1:]):
            d = math.dist(a,b)
            check(1 < d < 60, "Broken stride")
            distances.append(distances[-1]+d)
        length = distances[-1]
        check(15 < length <= 255, "Unsupported leg")
        # A hairpin can stall the escort while she turns to face the
        # next node. The deliberate reversal is between legs, at rest.
        for a,b,c in zip(path,path[1:],path[2:]):
            dot = (b[0]-a[0])*(c[0]-b[0]) + (b[1]-a[1])*(c[1]-b[1])
            check(dot / (math.dist(a,b)*math.dist(b,c)) > -.82, "Hairpin bend")
        out.append(f"static const Hoofprint leg{index}[] = {{")
        for (x,z),d in zip(path, distances):
            out.append("    {{%.4ff, %.4ff}, %d}," % (x,z, round(16384*d/length)))
        out.append("};")
        legs.append("    {leg%d, COUNT(leg%d), %.5ff}," % (index,index,length))
    out.append("static const Bridleway legs[] = {")
    return "\n".join(out + legs + ["};",""])


if __name__ == "__main__":
    def source(name):
        return json.loads(Path(f"content/{name}.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_walk(source("procession"),source("hearthvale")))
