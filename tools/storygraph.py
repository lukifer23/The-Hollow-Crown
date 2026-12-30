"""Story transitions seen in synthetic saves. No run-time dependency.

An edge is a witnessed change, possibly skipping several authored objectives.
A common predecessor is evidence about our routes, never a new quest gate.
The keys of this graph are the shipped story ID and (condition, site, goal).
Local integer indices are only for links within this particular export.
"""
from collections import defaultdict

# Shared with the driver assertion. -1 through SPY_TARGET are reserved
# for contextual directions. Saved job and map pins are a different namespace.
FIRST_DIRECTION = -28


def check(ok, *why):
    if not ok:
        raise ValueError(" ".join(map(str, why)))


def reachable(start, graph):
    result, todo = {start}, [start]
    while todo:
        for q in graph.get(todo.pop(), ()):
            if q not in result:
                result.add(q)
                todo.append(q)
    return result


def measures(stages, edges):
    """A loop may be a legitimate retry. Show the exact edges for review."""
    paths = defaultdict(set)
    for a, b in edges:
        paths[a].add(b)
    ends = {i for i, (gate, *_) in enumerate(stages) if not gate}
    walks = [reachable(i, paths) for i in range(len(stages))]
    return dict(ends=sorted(ends),
                forks=sorted(i for i, v in paths.items() if len(v) > 1),
                returns=sorted([a, b] for a, b in edges if a in walks[b]),
                no_witnessed_exit=[i for i, v in enumerate(walks) if not v & ends])


class Stories:
    def __init__(self, book):
        self.n = len(book["stories"])
        self.sites = len(book["sites"])
        self.at = {}
        self.nodes = [{} for _ in range(self.n)]
        self.links = [{} for _ in range(self.n)]
        self.redirects = [{} for _ in range(self.n)]
        self.indirect = [{} for _ in range(self.n)]
        self.retired = [{} for _ in range(self.n)]
        self.tales = [defaultdict(list) for _ in range(self.n)]
        self.ends = [set() for _ in range(self.n)]
        self.targets = defaultdict(set)
        self.starts = set()
        self.route = None
        self.checkpoints = 0

    def visit(self, route, tick, a, b, xp, coins, used, speaker, load, note):
        if route != self.route:
            self.route = route
            self.at.clear()
        if not note:
            check(not load and not (a < 0 <= b), "Missing story snapshot", route, tick)
            return
        self.checkpoints += 1
        head, *words = note.split("\x1f")
        new = head.startswith("+")
        check(head[:1] in ("=", "+") and b >= 0 and new == (a < 0 and not load),
              "Unexpected story start", route, tick)
        check(not load or not words, "Changed story on Continue", route, tick)
        tracked = int(head[1:])
        check(0 <= tracked < self.n, "Unknown tracked story", route, tick)
        if new:
            self.at.clear()
            self.starts.add(route)
        else:
            check(len(self.at) == self.n, "Incomplete starting book", route, tick)
        seen = set()
        finished = []
        here = [route, tick, b]
        changes = []
        for word in words:
            q, flags, condition, site, first, line = word.split("/", 5)
            q, flags, condition, site, first = map(int, (q, flags, condition, site, first))
            check(q not in seen and 0 <= q < self.n and flags in (0, 1, 2, 3, 5, 7) and
                  0 <= first < self.n and
                  FIRST_DIRECTION <= site < self.sites and line.strip(), "Invalid story entry", route, tick, q)
            seen.add(q)
            key = (condition, site, line)
            index = self.nodes[q].setdefault(key, len(self.nodes[q]))
            if site >= 0:
                self.targets[site].add(q)
            record = self.tales[q]
            previous = self.at.get(q)
            if new:
                if index not in record["starts"]:
                    record["starts"].append(index)
            else:
                was, prior, complete, before = previous
                check((was, prior, before) != (flags, index, first), "Stale story delta", route, tick, q)
                check(not complete or condition == 0, "Story undone", route, tick, q)
                if prior != index:
                    changes.append((q, prior, index))
                    edge = self.links[q].setdefault((prior, index), [0, *here, tracked, used, speaker, xp, coins])
                    edge[0] += 1
                if not was & 1 and flags & 1:
                    record.setdefault("discovered", here)
                if not complete and not condition:
                    finished.append(q)
                    self.ends[q].add(route)
                    record.setdefault("first_finish", here)
            for bit, key in ((1, "visible"), (2, "posted"), (4, "copied")):
                if flags & bit:
                    record.setdefault(key, here)
            self.at[q] = flags, index, not condition, first
        check(len(self.at) == self.n, "Partial story snapshot", route, tick)
        # leadFirst is the actual resolver, even on a page the traveler
        # hasn't seen. Sample after *all* deltas, including prerequisites.
        for q, (flags, _, done, first) in self.at.items():
            if done or q == first:
                continue
            self.redirects[q].setdefault(first, [*here, flags])
            if self.at[first][2]:
                self.retired[q].setdefault(first, [*here, flags])
            if self.at[first][3] != first:
                self.indirect[q].setdefault(first, [*here, flags])
        # Group simultaneous changes. None of those can be called earlier
        # than another by the observation at this boundary alone.
        if finished:
            already = {q for q, (_, _, done, _) in self.at.items() if done} - set(finished)
            for q in finished:
                record = self.tales[q]
                record.setdefault("always_earlier", already.copy()).intersection_update(already)
                record.setdefault("sometimes_earlier", set()).update(already)
                record.setdefault("same_step", set()).update(set(finished) - {q})
        self.tales[tracked].setdefault("tracked", here)
        return changes

    def report(self, routes):
        check(self.starts == set(routes), "Journey without a story start")
        rows = []
        for q, record in enumerate(self.tales):
            check(self.ends[q], "No witnessed conclusion", q)
            for column in ("always_earlier", "sometimes_earlier", "same_step"):
                record[column] = sorted(record[column])
            record["sometimes_earlier"] = sorted(set(record["sometimes_earlier"]) - set(record["always_earlier"]))
            record["starts"].sort()
            record["finished_on"] = sorted(self.ends[q])
            for field in ("redirects", "retired", "indirect"):
                record[field] = [[i, *row] for i, row in sorted(getattr(self, field)[q].items())]
            stages, edges = self.nodes[q], self.links[q]
            rows.append(dict(record, stages=list(stages),
                             changes=[[a, b, *details] for (a, b), details in sorted(edges.items())],
                             **measures(stages, edges)))
        return dict(records=rows, checkpoints=self.checkpoints,
                    story_sites={str(k): sorted(v) for k, v in self.targets.items()})
