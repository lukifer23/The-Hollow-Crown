"""Bake conservative habitat lists, including the far side of each cell seam."""
import json
from math import hypot, isfinite
from pathlib import Path
import sys
from routines import unique

CAPACITY = 14
SIDE = 16
STEP = 32
# 38m of simulation, 7.1m roam radius, a small guard band.
RANGE = 48
SPECIES = ("MEADOW_HARE", "FOLD_LAMB", "WIND_FAWN", "SKIMMER",
           "BARLEY_GOOSE", "LOCKET_OWL", "FLINT_IBEX")
PRIMARY = ("FIELD", "FIELD", "WINDMERE", "BELLWATER", "FIELD", "FIELD", "FIELD")
AREAS = ("FIELD", "WINDMERE", "BELLWATER", "SPINE", "BLACKROOT")


def compile_habitats(raw):
    if set(raw) != {"version", "dens"} or raw["version"] != 1:
        raise ValueError("unknown habitat format")
    dens = {}
    for row in raw["dens"]:
        key, area, kind, x, z, size = row
        if type(key) is not int or key in dens or not 0 <= key < 65536:
            raise ValueError(f"bad den ID {key}")
        if kind not in SPECIES or area not in AREAS:
            raise ValueError(f"bad habitat {kind} in {area}")
        if not all(type(i) in (float,int) and isfinite(i) for i in (x,z,size)):
            raise ValueError(f"non-numeric habitat {key}")
        radius,center = (252,24) if area=="FIELD" else (59,25)
        if not .4 <= size <= 1.25 or hypot(x,z-center)>radius-1:
            raise ValueError(f"off map or oversized den {key}")
        if any(area==a and hypot(x-u,z-v)<.8 for a,k,u,v,s in dens.values()):
            raise ValueError(f"overlapping den {key}")
        dens[key] = (area,kind,x,z,size)
    if not set(zip(PRIMARY,SPECIES)) <= {(a,k) for a,k,*_ in dens.values()}:
        raise ValueError("missing species")
    ordered = sorted(dens.items())
    ids = []
    spans = []
    lookups = []
    candidates = {}
    peak = 0

    def span(items):
        nonlocal peak
        if len(items)>CAPACITY:
            raise ValueError(f"{len(items)} dens in one active set")
        peak=max(peak,len(items))
        entry=(len(ids),len(items))
        ids.extend(items)
        if len(ids)>65535:
            raise ValueError("habitat index too large")
        return "{%d,%d}" % entry

    def nearby(u,v):
        # Only dens that can be nearest somewhere on this page. The furthest
        # corner from any one den bounds the search at every point on the page.
        row = []
        for kind in SPECIES:
            bounds = [(n,abs(x-u),abs(z-v)) for n,(_, (a,k,x,z,s)) in enumerate(ordered)
                      if a=="FIELD" and k==kind]
            limit = min((hypot(dx+STEP/2,dz+STEP/2) for n,dx,dz in bounds),default=0)
            selected = tuple(n for n,dx,dz in bounds
                             if hypot(max(0,dx-STEP/2),max(0,dz-STEP/2))<=limit+.001)
            if selected not in candidates:
                candidates[selected]=(len(candidates),span(selected))
            row.append(str(candidates[selected][0]))
        return "{"+",".join(row)+"}"

    for j in range(-SIDE//2,SIDE//2):
        for i in range(-SIDE//2,SIDE//2):
            u,v=i*STEP+STEP/2,24+j*STEP+STEP/2
            lookups.append(nearby(u,v))
            spans.append(span([n for n,(_, (a,k,x,z,s)) in enumerate(ordered)
                               if a=="FIELD" and hypot(max(0,abs(x-u)-STEP/2),
                                                       max(0,abs(z-v)-STEP/2))<=RANGE]))
    other = [f"    [{a}]="+span([n for n,(_,v) in enumerate(ordered) if v[0]==a])+","
             for a in AREAS if a!="FIELD"]
    lines = ["// Compiled by tools/habitats.py.",
             f'_Static_assert(FLOCK_SIZE>={peak} && FIELD_CELL=={STEP} && HEART_Z==24 && COUNTRY_SIDE*2=={SIDE}, "rebake habitats");',
             "const Habitat habitat[] = {"]
    for key,(a,k,x,z,s) in ordered:
        lines.append(f"    {{{k},{a},{{{x:.5f}f,{z:.5f}f}},{s:.5f}f,{key}}},")
    lines += ["};", "const int denCount = COUNT(habitat);",
              "static const unsigned short denIndex[] = {"+",".join(map(str,ids))+"};",
              "static const Census pasture[] = {"]
    lines += ["    "+",".join(spans[n:n+8])+"," for n in range(0,len(spans),8)]
    width = "unsigned char" if len(candidates)<=256 else "unsigned short"
    lines += ["};", "static const Census remote[AREAS] = {", *other, "};",
              "static const Census shortlist[] = {"+",".join(s for index,s in candidates.values())+"};",
              f"static const {width} leads[][KINDS] = {{"]
    lines += ["    "+",".join(lookups[n:n+4])+"," for n in range(0,len(lookups),4)]
    lines += ["};",""]
    return "\n".join(lines)


if __name__ == "__main__":
    data = json.loads(Path("content/habitats.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_habitats(data))
