"""Compile small, cyclic Brindlewick itineraries. No runtime JSON dependency."""
import json
import math
from pathlib import Path
import re
import sys

from bellcut import boundary

DAY = 51840
MINUTE = 36
KINDS = {"KEEPER", "SMITH", "INNKEEPER", "TRADER", "SHEPHERD", "PIP", "SAGE", "GUARD", "HEALER", "STRANGER", "EDA", "JORY", "BESS", "KIT", "TANSY", "JOSS", "MAUD"}


# A label can change without changing what the resident is doing.
WORK = {("TANSY","pot"):"SERVE_TEA", ("KIT","tea"):"SERVE_TEA", ("BESS","tea"):"SERVE_TEA",
        ("KIT","fish"):"TURN_KITE", ("KIT","salt"):"RAKE_SALT",
        ("KIT","pan"):"SIFT_SALT", ("BESS","loft"):"TRIM_WICK",
        ("TRADER","round"):"BRING_ONIONS", ("INNKEEPER","onions"):"BRING_ONIONS",
        ("PIP","books"):"OPEN_BOOK", ("PIP","yard"):"KETTLE_BREAK",
        ("PIP","porch"):"KETTLE_BREAK", ("INNKEEPER","yard"):"KETTLE_BREAK",
        ("INNKEEPER","porch"):"KETTLE_BREAK"}
CARRY = {("TRADER","round","market"):"BRING_ONIONS", ("INNKEEPER","inn","onions"):"BRING_ONIONS"}


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate key " + key)
        result[key] = value
    return result


def check(valid, message):
    if not valid:
        raise ValueError(message)


def timecode(value):
    check(re.fullmatch(r"([01][0-9]|2[0-3]):[0-5][0-9]", value), "Use HH:MM")
    return ((int(value[:2])-6)*60 + int(value[3:])) * MINUTE % DAY


def location(position):
    check(len(position) == 2, "Expected a pair of coordinates")
    check(all(type(c) in (float, int) and math.isfinite(c) for c in position)
          and boundary(*position) < -.5, f"Outside Hearthvale {position}")
    return position


def compile_routines(data):
    check(data.keys() == {"schema", "days"} and data["schema"] == 1, "Unknown itinerary schema")
    rows = []
    tables = {}
    # Share the working day. Replace only the outing and the walk home
    # when an evening front passes over the Kettle. Check both entire paths.
    queue = []
    for who in data["days"]:
        check(who.keys() - {"shelter"} == {"site", "speed", "stations", "departures"}, "Unknown itinerary field")
        site = who["site"]
        check(site in KINDS, f"Unknown resident {site}")
        trips = who["departures"]
        normal = {trip[1] for trip in trips}
        other = set()
        if "shelter" in who:
            wet = who["shelter"]
            check(site in {"PIP", "INNKEEPER"} and len(wet) == 2 and
                  [d[0] for d in wet] == [d[0] for d in trips[-2:]] and wet[-1][1] == trips[0][1] and
                  wet[0][1] != trips[-2][1] and timecode(wet[0][0]) >= timecode("18:00"),
                  "Rain changes only the evening stop")
            alternate = trips[:-2] + wet
            other = {trip[1] for trip in alternate}
            queue.append((who, alternate, normal - other, True))
        queue.append((who, trips, other - normal, False))
    rain = {}
    for who, departures, skip, wet in queue:
        site = who["site"]
        register = rain if wet else tables
        check(site not in register, f"Duplicate resident {site}")
        speed = who["speed"]
        check(1 <= speed <= 2.4, f"{site} speed")
        stations = who["stations"]
        check(2 <= len(departures) <= 48, f"{site} number of departures")
        check(departures[0][1] == departures[-1][1] and departures[0][0] == "06:00",
              f"{site} must be home at dawn")
        unused = set(stations) - skip
        for station, (x, z, yaw, caption) in stations.items():
            location([x, z])
            check(abs(yaw) <= math.pi, "Bad facing for " + station)
            check(re.fullmatch("[a-zA-Z' .-]{2,24}", caption), "Bad activity for " + station)
        start = len(rows)
        prior = stations[departures[0][1]][:2]
        arrival = -1
        for i, trip in enumerate(departures):
            check(len(trip) in (2, 3), "A departure has a time, station and optional path")
            t, name = trip[:2]
            check(name in stations, f"Unknown stop {name}")
            unused.discard(name)
            when = timecode(t)
            check(when > arrival, f"{site} overlapping trips at {t}")
            x, z, angle, caption = stations[name]
            if i:
                stops = (trip[2] if len(trip) == 3 else []) + [[x, z]]
                for point in stops:
                    u,v=location(point)
                    distance=math.dist(prior,point)
                    check(.15 < distance <= 24, f"{site} add a waypoint before {point} or remove duplicates")
                    yaw=math.atan2(u-prior[0],v-prior[1])
                    task = CARRY.get((site, name, departures[i-1][1]), "NORMAL_WORK")
                    rows.append((when, *prior, yaw, caption, True, False, task))
                    when+=math.ceil(60*distance/speed)
                    prior=point
            elif len(trip)>2:
                raise ValueError("First station cannot have a path")
            arrival=when
            rows.append((when,x,z,angle,caption,False, name==departures[0][1],
                         WORK.get((site,name), "NORMAL_WORK")))
        check(arrival < DAY and not unused, f"{site} unused stations or late return")
        register[site]=(start,len(rows)-start)
    check(0<len(rows)<512, "Outside itinerary budget")
    for who in ("BESS", "KIT"):
        if who in tables:
            begin, count = tables[who]
            tea = [r for r in rows[begin:begin+count] if r[0] <= timecode("12:40")]
            check(tea and tea[-1][-1] == "SERVE_TEA", f"{who} late for tea at the loft")
    out = ["// Generated by tools/routines.py", "static const Stop stops[] = {"]
    for t,x,z,a,caption,moving,home,job in rows:
        out.append('    {%d, {%.5ff,%.5ff}, %.7ff, "%s", %d,%d,%s},' %
                   (t,x,z,a,caption,moving,home,job))
    out.append("};\nstatic const Plan plans[SITES] = {")
    for site,(index,size) in tables.items():
        out.append(f"    [{site}] = {{{index},{size}}},")
    out.append("};")
    check(rain.keys() == {"PIP", "INNKEEPER"}, "Both diners need a dry seat")
    out.append("static const Plan porch[PIP + 1] = {")
    for site,(index,size) in rain.items():
        out.append(f"    [{site}] = {{{index},{size}}},")
    out.append("};")
    return "\n".join(out) + "\n"


if __name__ == "__main__":
    text=Path("content/brindlewick.json").read_text()
    result=compile_routines(json.loads(text,object_pairs_hook=unique))
    Path(sys.argv[1]).write_text(result)
