"""Bake conservative habitat lists, including the far side of each cell seam."""
import json
from math import hypot, isfinite
from pathlib import Path
import sys
from routines import unique
from bellcut import boundary, pages, SIZE as STEP

CAPACITY = 14
# 38m of simulation, 7.1m roam radius, a small guard band.
RANGE = 48
SPECIES = ("MEADOW_HARE", "FOLD_LAMB", "WIND_FAWN", "SKIMMER",
           "BARLEY_GOOSE", "LOCKET_OWL", "FLINT_IBEX", "KETTLE_CRAB")
PRIMARY = ("FIELD", "FIELD", "WINDMERE", "BELLWATER", "FIELD", "FIELD", "FIELD", "FIELD")
AREAS = ("FIELD", "WINDMERE", "BELLWATER", "SPINE", "BLACKROOT")

DISTRICTS = {
    "FIELD": {"BRINDLEWICK_LANES", "GOLDEN_DISTRICT", "WILLOWS_DISTRICT",
              "RIDGE_TRAIL", "DEEP_CUT", "TIDAL", "LAUREL_DISTRICT",
              "OX_ROAD", "GREEN_LEAS", "SALT_BANK", "GREYWATER",
              "UPPER_FIELDS", "STONE_WAY", "GREAT_WOOD"},
    "WINDMERE": {"WEST_MILL_DISTRICT"},
    "BELLWATER": {"BELL_STREAM"},
    "BLACKROOT": {"ROOT_EDGE"},
    "SPINE": {"WHITE_SPINE"},
}


def may_lead(n, ids, ordered, u, v):
    """Clip a survey square to the den's nearest-point region.

    Distance differences squared are linear. Keep the whole bisector
    plus one square metre of numerical slack for engine float ties. A
    hillside occupied by a dozen kids need not keep all of them in a
    distant shore page's trail table.
    """
    r = STEP/2
    poly = [(u-r,v-r), (u+r,v-r), (u+r,v+r), (u-r,v+r)]
    _, _, x, z, _ = ordered[n][1]
    for m in ids:
        if n == m:
            continue
        _, _, a, b, _ = ordered[m][1]
        dx,dz = a-x,b-z
        bound = (a+x)*dx+(b+z)*dz+1.
        out=[]
        old=poly[-1]
        lo=2*(dx*old[0]+dz*old[1])-bound
        for pt in poly:
            hi=2*(dx*pt[0]+dz*pt[1])-bound
            if (lo>0)!=(hi>0):
                t=lo/(lo-hi)
                out.append((old[0]+t*(pt[0]-old[0]), old[1]+t*(pt[1]-old[1])))
            if hi<=0:
                out.append(pt)
            old,lo=pt,hi
        if not out:
            return False
        poly=out
    return True


def flower_index(rows):
    """A group lives at one flower stand. Index by the same pages as dens."""
    flowers = {}
    kinds = {"MEADOW": "FAN_FLOWER", "REEDS": "SILVER_REED", "ECHO": "HUMMING_FERN"}
    for key, area, host, x, z, district in rows:
        if type(key) is not int or not 0 < key < 65536 or key in flowers:
            raise ValueError(f"bad flower stand ID {key}")
        if host not in kinds or district not in DISTRICTS.get(area, ()):
            raise ValueError(f"unknown nectar source or district at {key}")
        if (area == "BLACKROOT") != (host == "ECHO"):
            raise ValueError("the humming fern belongs in Blackroot")
        if host == "REEDS" and district not in {"BELL_STREAM", "WEST_MILL_DISTRICT", "GREYWATER"}:
            raise ValueError("silver reeds belong on the river or pool bank")
        if not all(type(i) in (float, int) and isfinite(i) for i in (x, z)):
            raise ValueError(f"bad flowers at {key}")
        if (boundary(x,z) if area == "FIELD" else hypot(x,z-25)-59) > -1:
            raise ValueError(f"flowers off map at {key}")
        if any(a == area and hypot(x-u, z-v)<4 for a,_,u,v,_ in flowers.values()):
            raise ValueError(f"overlapping nectar sources near {key}")
        flowers[key]=(area,host,x,z,district)
    ordered = sorted(flowers.items())
    if {h for _,(_,h,*_) in ordered} != set(kinds):
        raise ValueError("missing insect habitat")
    ids=[]
    def group(area, u=0, v=0):
        start=len(ids)
        for i,(_, (a,host,x,z,district)) in enumerate(ordered):
            if a == area and (area != "FIELD" or
                    hypot(max(0,abs(x-u)-STEP/2), max(0,abs(z-v)-STEP/2))<=24):
                ids.append(i)
        if len(ids)-start > 14 or len(ids)>65535:
            raise ValueError(f"too many flower stands on page {area} {u} {v}")
        return f"{{{start},{len(ids)-start}}}"
    field=[group("FIELD",i*STEP+STEP/2,24+j*STEP+STEP/2) for i,j in pages()]
    remote=[f"    [{a}]={group(a)}," for a in AREAS if a!="FIELD"]
    result=["const Bloom nectarBeds[] = {"]
    for key,(a,h,x,z,d) in ordered:
        result.append(f"    {{{key},{a},{kinds[h]},{d},{{{x:.5f}f,{z:.5f}f}}}},")
    result += ["};", "const int flowerCount = COUNT(nectarBeds);",
               "static const unsigned short sprays[] = {"+",".join(map(str,ids))+"};",
               "static const Census borders[] = {"]
    result += ["    "+",".join(field[n:n+8])+"," for n in range(0,len(field),8)]
    result += ["};", "static const Census gardens[AREAS] = {", *remote, "};", ""]
    return result

def compile_habitats(raw):
    if set(raw) != {"version", "dens", "flowers"} or raw["version"] != 3:
        raise ValueError("unknown habitat format")
    dens = {}
    districts = {}
    for row in raw["dens"]:
        key, area, kind, x, z, size, place = row
        if type(key) is not int or key in dens or not 0 <= key < 65536:
            raise ValueError(f"bad den ID {key}")
        if kind not in SPECIES or area not in AREAS:
            raise ValueError(f"bad habitat {kind} in {area}")
        if not all(type(i) in (float,int) and isfinite(i) for i in (x,z,size)):
            raise ValueError(f"non-numeric habitat {key}")
        if place not in DISTRICTS.get(area, ()):
            raise ValueError(f"unrecognized district {place} in {area}")
        districts[key] = place
        rim = boundary(x,z) if area=="FIELD" else hypot(x,z-25)-59
        if not .4 <= size <= 1.25 or rim > -1:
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

    def span(items,active=True):
        nonlocal peak
        if active and len(items)>CAPACITY:
            raise ValueError(f"{len(items)} dens in one active set")
        if active:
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
            if len(selected)>1:
                selected=tuple(n for n in selected if may_lead(n,selected,ordered,u,v))
            if selected not in candidates:
                candidates[selected]=(len(candidates),span(selected,active=False))
            row.append(str(candidates[selected][0]))
        return "{"+",".join(row)+"}"

    for i,j in pages():
        u,v=i*STEP+STEP/2,24+j*STEP+STEP/2
        lookups.append(nearby(u,v))
        spans.append(span([n for n,(_, (a,k,x,z,s)) in enumerate(ordered)
                               if a=="FIELD" and hypot(max(0,abs(x-u)-STEP/2),
                                                       max(0,abs(z-v)-STEP/2))<=RANGE]))
    other = [f"    [{a}]="+span([n for n,(_,v) in enumerate(ordered) if v[0]==a])+","
             for a in AREAS if a!="FIELD"]
    lines = ["// Compiled by tools/habitats.py.",
             f'_Static_assert(FLOCK_SIZE>={peak} && FIELD_CELL=={STEP} && HEART_Z==24 && PAGE_COUNT=={len(spans)}, "rebake habitats");',
             "const Habitat habitat[] = {"]
    for key,(a,k,x,z,s) in ordered:
        lines.append(f"    {{{k},{a},{{{x:.5f}f,{z:.5f}f}},{s:.5f}f,{key},{districts[key]}}},")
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
    return "\n".join(lines + flower_index(raw["flowers"]))


if __name__ == "__main__":
    data = json.loads(Path("content/habitats.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_habitats(data))
