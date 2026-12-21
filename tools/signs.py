"""Build trail signs from public destinations and the first leg of each road."""
import heapq
import json
import math
from pathlib import Path
import re
import sys

import bellcut
from region import path_distance


def require(condition, problem):
    if not condition:
        raise ValueError(f"signpost: {problem}")


def caption(phrase, limit):
    require(0 < len(phrase) <= limit and phrase.isascii() and phrase.isprintable(), phrase)
    return json.dumps(phrase)


def itinerary(graph, start, second, target, town):
    # Honor the arm, including on bends where an ordinary shortest-path
    # search would turn the traveler around. End on a real lane. The game
    # finds the last few steps to a door, including either road into town.
    root = tuple(start)
    first = tuple(second)
    pending = [(math.dist(start, second), first, [root, first])]
    settled = {root}
    best = math.inf
    chosen = []
    while pending:
        length, node, path = heapq.heappop(pending)
        if node in settled:
            continue
        settled.add(node)
        score = length + 8 * math.dist(node, target)
        if score < best:
            chosen, best = path, score
        for end in graph[node]:
            if end not in settled:
                heapq.heappush(pending, (length + math.dist(node, end), end, path + [end]))
    require(chosen and 2 <= len(chosen) <= 64, (root, target, "itinerary"))
    require(math.dist(chosen[-1], target) <= (55 if town else 16), (root, target, chosen[-1]))
    return chosen


def compile_signs(doc, region):
    require(doc["version"] == 1, "version")
    names = {"BRINDLEWICK": -1}
    names.update({p[1]: p[0] for p in region["places"]})
    roads = {name: points for name, _, points in region["roads"]}
    graph = {}
    for line in roads.values():
        for a, b in zip(line, line[1:]):
            graph.setdefault(tuple(a), []).append(tuple(b))
            graph.setdefault(tuple(b), []).append(tuple(a))
    targets = {p[1]: p[3:5] for p in region["places"]}
    targets["BRINDLEWICK"] = (-3, -2)
    places = doc["destinations"]
    out = ["const Destination destinations[NMARKS + 1] = {"]
    for key, (title, letters, clue) in places.items():
        require(key in names, key)
        require(re.fullmatch("[A-Z]{2,6}", letters), letters)
        out.append(f"  [{names[key]+1}] = {{{caption(title,18)}, {caption(letters,6)}, {caption(clue,60)}}},")
    out.append("};")
    posts = doc["forks"]
    require(0 < len(posts) <= 255, "forks")
    keys = set()
    seen = set()
    used = set()
    out.append("const Sign signs[] = {")
    for i, (key, title, (x, z), start, *fingers) in enumerate(posts):
        require(type(key) is int and 0 < key <= 65535 and key not in keys, key)
        keys.add(key)
        require(bellcut.boundary(x,z) <= -4 and 1.8 < math.dist([x,z],start) < 6, title)
        require(title not in seen and 2 <= len(fingers) <= 3, title)
        require(all(math.dist([x,z],p[2]) > 8 for p in posts[:i]), title)
        nearest = min(path_distance(x,z,a,b) for line in roads.values()
                      for a,b in zip(line,line[1:]))
        require(1.5 < nearest < 3.7, (title,"verge",nearest))
        seen.add(title)
        require(len({f[0] for f in fingers}) == len(fingers), title)
        out.append(f"  {{{key}, {x}, {z}, {caption(title,22)}, {len(fingers)}, {{")
        axes = []
        for code, road, direction in fingers:
            require(code in places, code)
            require(road in roads and direction in (-1,1), road)
            path = roads[road]
            require(start in path, (road,start))
            index = path.index(start) + direction
            require(0 <= index < len(path), (title,road,direction))
            target = path[index]
            speed = math.dist(start,target)
            require(speed > 0, road)
            dx,dz = [(end-here)/speed for here,end in zip(start,target)]
            require(all(dx*u+dz*v < .94 for u,v in axes), (title,code))
            axes.append((dx,dz))
            used.add(code)
            path = itinerary(graph, start, target, targets[code], names[code] == -1)
            steps = ", ".join(f"{{{u}, {v}}}" for u, v in path)
            out.append(f"    {{{names[code]}, {{{dx:.6f}f, {dz:.6f}f}}, {len(path)}, "
                       f"(const Point[]){{{steps}}}}},")
        out.append("  }},")
    require(used == places.keys(), places.keys() - used)
    out.append("};")
    # Include a margin even on the other side of a page boundary. Only
    # collision, camera and interaction queries use this expanded list.
    ids, offsets = [], [0]
    side = bellcut.SIZE
    for i,j in bellcut.pages():
        a,b = i*side, bellcut.HEART_Z+j*side
        ids.extend(k for k,(_, _, (x,z), *_) in enumerate(posts)
                   if a-6 <= x <= a+side+6 and b-6 <= z <= b+side+6)
        offsets.append(len(ids))
    require(len(ids) < 65536, "index")
    for name, kind, data in (("localForks", "uint8_t", ids), ("forksOnPage", "uint16_t", offsets)):
        out.append(f"static const {kind} {name}[] = {{")
        for i in range(0, len(data), 24):
            out.append("  " + ",".join(map(str,data[i:i+24])) + ",")
        out.append("};")
    out.append('_Static_assert(COUNT(forksOnPage) == PAGE_COUNT + 1, "sign index");')
    return "\n".join(out) + "\n"


if __name__ == "__main__":
    Path(sys.argv[1]).write_text(compile_signs(json.loads(Path("content/signs.json").read_text()),
                                              json.loads(Path("content/hearthvale.json").read_text())))
