"""Compile Hearthvale's relief and collision pages. Python standard library only."""
import bellcut
import json
import math
from pathlib import Path
import re
import sys
from functools import lru_cache

SIZE = bellcut.SIZE
CZ = bellcut.HEART_Z
KINDS = ("marker", "windmill", "camp", "drybridge", "checkpoint", "mill", "orrery", "cabin",
         "falls", "ruin", "wagon", "tower", "statue", "beech", "kiln", "arch", "shelter",
         "root", "skiff", "bees", "barn", "capstan", "winch", "runner", "lock", "pipes",
         "bowl", "aerie", "hull", "stitch", "court", "pan", "loft", "kite", "prism",
         "crownstone","sunframe","bench","visor","wheel","molt","saddle")
WATCH_TYPES = {"wall","turret","beacon","arch","sally","hall","belfry","scriptorium","mess",
               "forge","store"}
SOURCE = Path("content/hearthvale.json")


def validate(doc):
    def check(ok, item):
        if not ok:
            raise ValueError(f"bad regional content: {item}")

    check(doc["schema"] == 1 and 0 < doc["seed"] < 2**32, "schema or seed")
    radius = doc["radius"]
    check(radius == bellcut.HEARTH_RADIUS, "radius")
    def legal(x, z):
        return bellcut.boundary(x,z) < -5

    river = doc["river"]
    check(river[0][0] < -radius and river[-1][0] > radius, "river length")
    for a, b in zip(river, river[1:]):
        check(a[0] < b[0] and abs(a[1]-b[1]) <= b[0]-a[0], "river gradient")
    for i, x in enumerate(doc["bridges"]):
        check(abs(x) < radius and all(abs(x-u)>12 for u in doc["bridges"][:i]), "bridge")

    names = set()
    linked, roads = set(), []
    for key, w, pts in doc["roads"]:
        check(key not in names and re.fullmatch(r"[a-z_]+", key), key)
        names.add(key)
        check(.5 <= w <= 3.5 and 2 <= len(pts) <= 48, key)
        for x, z in pts:
            check(legal(x,z), (key,x,z))
        for a,b in zip(pts,pts[1:]):
            check(1 <= math.dist(a,b) <= 55, (key,a,b))
        roads.append({tuple(p) for p in pts})
        linked.update(p for p in roads[-1] if abs(p[0]) < 52 and -34 < p[1] < 70)
    for _ in roads:
        for route in roads:
            if route & linked:
                linked.update(route)
    check(all(route & linked for route in roads), "disconnected road")
    check(bellcut.LEVELS.keys() <= names, "missing graded road")
    bellcut.grades(doc["roads"])
    # A cart or rider must be able to use the full width of every road.
    # The 25 cm walk has an extra half-step of margin between samples.
    fences = doc["rails"]
    check(0 < len(fences) < 65535, "fence count")
    for index, (x,z,dx,dz,count) in enumerate(fences):
        length = math.hypot(dx, dz)
        check(type(count) is int and 1 <= count <= 14 and 1.4 <= length <= 2.7
              and count * length <= 24, ("fence spacing",index))
        steps = math.ceil(length * count * 4)
        for j in range(steps+1):
            u, v = x + j*count*dx/steps, z + j*count*dz/steps
            check(legal(u,v), ("fence outside valley",index))
            for key,w,pts in doc["roads"]:
                check(all(path_distance(u,v,a,b) > w+.776 for a,b in zip(pts,pts[1:])),
                      ("fence on road",index,key))
            for a,b,p,q,n in fences[:index]:
                check(path_distance(u,v,(a,b),(a+p*n,b+q*n)) > 1.67, ("narrow gate",index))
            for _,key,_,a,b,w,d,*_ in doc["places"]:
                if w and (abs(u-a) < w+.67 and abs(v-b) < (d or w)+.67):
                    check(not d and math.hypot(u-a,v-b) >= w+.67, ("fence in building",index,key))
    homes = doc["salt_houses"]
    check(1 <= len(homes) <= 16, "harbor capacity")
    for i,(x,z,w,d,h,roof) in enumerate(homes):
        check(28<x<99 and -636<z<-547 and 1<w<5 and 1<d<5 and 4<h<12
              and roof in (0,1,2), ("tide home",i))
        plots=[p[3:7] for p in doc["places"]]+homes[:i]
        for a,b,u,v,*_ in plots:
            check(abs(a-x)>u+w+1.2 or abs(b-z)>(v or u)+d+1.2, ("tight alleys",i,a,b))
    watch = doc["last_watch"]
    check({w[0] for w in watch} == WATCH_TYPES and len(watch)<=32, "ward works")
    check(len({(x,z) for _,x,z,*_ in watch})==len(watch),"duplicate watch footprint")
    for typ,x,z,w,d,h in watch:
        check(405<=x<=473 and -65<=z<=-3 and .5<=w<=19 and .5<=d<=13 and 3<h<=39 and
              max(abs(x-441)+w-34,abs(z+34)+d-33) <= 4, ("drill yard",typ,x,z))
        check(typ not in ("belfry","beacon","turret") or w==d,("tower base",typ))
    ids = set()
    for i, name, kind, x, z, w, d, title, line in doc["places"]:
        check(type(i) is int and 0 <= i < 56 and i not in ids and name not in names, name)
        ids.add(i)
        names.add(name)
        check(re.fullmatch(r"[A-Z_]+", name) and kind in KINDS, name)
        check(legal(x,z) and 0 <= d < 7 and 0 <= w < 7, name)
        check((z < bellcut.CUT) == (24<=i<40) and (z < bellcut.REACH) == (30<=i<40)
              and (x > 256)==(i>=40),
              ("discovery sheet", name))
        check(0 < len(title) <= 28 and 0 < len(line) <= 174 and
              all(" " <= c <= "~" for c in line+title), name)
        for j, other, _, a, b, u, v, *_ in doc["places"]:
            if i != j:
                check(math.hypot(x-a,z-b) > max(w,d)+max(u,v)+1.8, (name,other))
    check(ids == set(range(len(ids))), "gap in discovery catalog")


def mix(a, b, t):
    return a + (b-a)*max(0,min(t,1))


def smooth(t):
    s = max(0,min(t,1))
    return s*s*(3-2*s)


def river_z(x, knots):
    for (a,b),(u,v) in zip(knots, knots[1:]):
        if x <= u:
            return mix(b,v,(x-a)/(u-a))
    return knots[-1][1]


def path_distance(x,z,start,end):
    u,v = start
    dx,dz = end[0]-u,end[1]-v
    t = max(0,min(1, ((x-u)*dx+(z-v)*dz)/(dx*dx+dz*dz)))
    return math.hypot(x-u-dx*t,z-v-dz*t)


def hash32(n):
    n &= 0xffffffff
    n = (n ^ (n >> 16)) * 0x7feb352d & 0xffffffff
    n = (n ^ (n >> 15)) * 0x846ca68b & 0xffffffff
    return n ^ (n >> 16)


def district(x,z):
    """Indices are paint palettes. Never stored as player progression."""
    if x > 252:
        return 16 if x>388 else 15 if z+33+9*math.cos(.064*x)<0 else 14
    if z < bellcut.REACH:
        return 11 if x < -36 else 12 if x<32 or z < -650 else 13
    if z < -225:
        return 8 if x < -24 else 10 if x > 25 else 9
    if math.hypot(x,z-24) < 58:
        return 0
    if abs(z-27)<17 and x>60 or x>180 and z>30:
        return 3
    if x<-131 and z<62:
        return 6
    if x<-57 and z>50:
        return 7 if x<-159 and z>72 else 2
    if z > 96:
        return 4
    if x>25 and z<-26 and z>-130:
        return 1
    return 5


class Region:
    def __init__(self, doc):
        validate(doc)
        self.doc = doc
        self.radius = doc["radius"]
        self.graded = bellcut.grades(doc['roads'])
        self.places = sorted(doc["places"])
        self.foundations = self.places + [(None,None,"tide",x,z,w,d,None,None)
                                         for x,z,w,d,_,_ in doc["salt_houses"]]
        # Low clearings along the last part of each Toll House sightline.
        # Keep the same roots in the collision and the far/near scenery.
        positions = {p[1]:p[3:5] for p in self.places}
        self.clearings = [((285,14),(405,-34)), ((338,-12),(408,-34)),
                          ((249,27),(405,-37)), ((338,-7),(415,-27)), ((339,-7),(407,-34)),
                          ((381,-34),(409,-34)), ((350,-90),(404,-56))]
        for place in ("DRY_SPAN", "SPLIT_MILL", "GOLDEN_MILL"):
            start, end = positions["LINTEL"], positions[place]
            self.clearings.append(([mix(u,v,.42) for u,v in zip(start,end)],end))
        self.segments = {}
        for key, w, pts in doc["roads"]:
            for a,b in zip(pts,pts[1:]):
                for j in range(int((min(a[1],b[1])-CZ-8)//SIZE),int((max(a[1],b[1])-CZ+8)//SIZE)+1):
                    for i in range(int((min(a[0],b[0])-8)//SIZE),int((max(a[0],b[0])+8)//SIZE)+1):
                        self.segments.setdefault((i,j),[]).append((w,a,b))

    def verge(self,x,z):
        paths = self.segments.get((x//SIZE,(z-CZ)//SIZE),())
        return min((path_distance(x,z,a,b)-w for w,a,b in paths), default=100.)

    def water(self,x,z):
        return min(abs(z-river_z(x,self.doc["river"]))-4,
                   math.hypot(x+166,(z-12)*1.29)-32)

    def elevation(self,x,z):
        if z <= -251:
            return bellcut.elevation(x,z,0,self.graded)
        s,c=math.sin,math.cos
        # The Meridian is a spur of the northern ridge. The approach from
        # the east has three switchbacks. Its south face looks over town.
        waves = s(.063*x+.022*z) + .71*c(.103*z) + .55*s(.11*x-.071*z)
        hill = 5.9 + 2.1*waves + 2*s(.031*x)*c(.02*z) + .35*c(.22*x+.141*z)
        west = smooth((-x-51)/73)
        hill += west * (5.4 + 3.22*s(z*.095) + 2.73*c(x*.052+z*.019))
        hill += 17*smooth((-z-115)/79)*(1+.23*c(x*.062))
        ridge = smooth((z-76)/99)*smooth((144-abs(x-44)+6*s(z*.09))/110)
        hill += (51+4*c(.087*x-.066*z))*ridge
        hill += 18*smooth((z-194)/54) + 7*smooth((z-82)/35)*smooth((x-69)/34)
        hill += 4.5*smooth((x-130)/55)
        # Old bed, running south from the foreign side of the mill.
        cut = smooth((z+78)/18)*smooth((25-z)/17)*smooth((19-abs(x-128))/11)
        hill = mix(hill, .65 + min(5.6,abs(x-128)*.72), cut)
        y = self.water(x,z)
        h = mix(-1.5, 0, (y+3.5)/3.5) + hill*smooth(y/18)
        # Raised shelf behind the veil. The falls mask the lip.
        lip = 4 + 44*smooth((abs(z-56)-6)/22)
        h += 19*smooth(.5+(x-197)/lip)*smooth((70-abs(z-56))/45)
        apron=max(abs(abs(x-128)-10),abs(z+18)-2)
        h=mix(h,6.46,smooth((6-apron)/4))
        # Preserve the low ledges around the village's original bridge.
        r = math.hypot(x,z-25)
        old = max(0,min((abs(x)-15)*.08,1))*(1.5+s(.16*x)+s(.24*z))
        old += max(0,min(1,(z-33)*.09))*(2+.8*s(x*.22)+.6*c(z*.3))
        old = old*max(0,min(1,(abs(z-28)-4)/6)) - 1.2*max(0,min(1,(4-abs(z-28))/2))
        h = mix(old,h,smooth((r-52)/24))
        if x > 175 and -180 <= z <= 100:
            h = bellcut.highlands(x,z,h,self.graded)
        return bellcut.elevation(x,z,h,self.graded) if z < -206 else h

    @lru_cache(maxsize=8192)
    def level(self,x,z):
        y = self.elevation(x,z)
        # Buildings rest on level foundations that meet the surrounding slope.
        for i,key,kind,u,v,w,d,title,line in self.foundations:
            if kind not in ("windmill","barn","mill","tower","cabin","orrery","kiln","shelter","ruin","arch",
                            "capstan","winch","runner","lock","pipes",
                            "bowl","aerie","hull","stitch","court","pan","loft","kite","prism","tide","sunframe","bench","molt","saddle","crownstone","wheel"):
                continue
            distance = max(abs(x-u)-w,abs(z-v)-(d or w))
            if distance < 10:
                blend = smooth((7-distance)/5) if kind in ("hull","tide") else smooth((10-distance)/7)
                if kind == "mill":
                    blend *= smooth((z-37)/5)
                y=mix(y,6 if kind=="hull" else self.elevation(u,v),blend)
        rim = smooth((bellcut.boundary(x,z)+12)/24)
        y += rim*(19+3*math.sin(.17*x+.12*z))
        return round(256*y)

    def plant(self,u,v):
        # Each 4 m square has one independent candidate. Roots stay inside
        # their square. Sides touching the village use a 2 m verge.
        h = hash32(self.doc["seed"] ^ (u*1000003) ^ (v*917513))
        x,z=u+.875+(h%19)/8,v+.875+((h>>5)%19)/8
        region=district(x,z)
        cover = (.27,.087,.66,.2,.16,.24,.17,.55,.21,.115,.47,.226,.106,.184,.234,.36,.133)[region]
        cover *= 1+.37*math.sin(x*.26)*math.cos(z*.19)
        if (h>>24) >= cover*256 or (abs(x)<66 and abs(z-CZ)<66):
            return 0
        if x>250:
            # Avoid starting a canopy halfway up a cut face.
            y = self.elevation(x,z)
            if (abs(y-self.elevation(x+1,z))>1.43 or abs(y-self.elevation(x,z+1))>1.43):
                return 0
        # The old weighhouse and the barge hatch at the western bend.
        if (abs(x+162.85)<6.36 and abs(z+42.17)<4.83 or
                abs(x+204.5)<3.52 and abs(z+18.65)<3.39):
            return 0
        if x>398 and x<483 and -76<z<9:
            return 0
        if z < bellcut.REACH and (self.elevation(x,z)<2.1 or
              36 < x < 75 and -637 < z < -566 or -70 < x < 7 and abs(z+568)<6):
            return 0
        if bellcut.REACH <= z < -223 and (abs(x-bellcut.bend(z)) < 10 or
                         abs(z-(-339+(x+75)*13/150))<4 or
                         (-66 < x < -20 and abs(z+355)<13) or
                         (x < -20 and abs(z+362+.39*x)<12)):
            return 0
        if (129<z<173 and abs(x-.27*z)<12) or (169<x<206 and 49<z<74):
            return 0
        if ((abs(x-128)<9 and -76<z<26) or self.water(x,z)<.7 or
            self.verge(x,z)<1.62 or (50<x<102 and -94<z<-52)):
            return 0
        if any(path_distance(x,z,a,b)<4.45 for a,b in self.clearings):
            return 0
        for i,key,kind,a,b,w,d,*_ in self.foundations:
            if abs(x-a)<w+4.5 and abs(z-b)<(d or w)+4.5:
                return 0
        types = ((0,1,2,3,4),(5,5,6,3,4),(1,6,7,7,4),(6,7,3,4,4),
                 (0,1,4,4,4),(0,2,3,6,4),(2,5,8,4,4),(7,11,12,12,4),
                 (0,4,4,3,4),(4,4,4,4,6),(7,0,7,6,4),
                 (4,4,4,7,0),(4,6,4,3,6),(5,7,4,6,7),
                 (0,0,5,4,4),(5,5,6,7,4),(4,7,4,0,4))
        kind=types[region][(h>>10)%5]
        scale=round(64*(.69+((h>>16)%77)*.01)*(1.16 if region in (2,7) and kind!=4 else 1))
        return round((x-u)*8) | (round((z-v)*8)<<5) | (kind<<10) | (scale<<14)

    def page(self,i,j):
        x,z=i*SIZE,j*SIZE+CZ
        heights=[self.level(x+u,z+v) for v in range(0,SIZE+1,2) for u in range(0,SIZE+1,2)]
        trees=[self.plant(x+u,z+v) for v in range(0,SIZE,4) for u in range(0,SIZE,4)]
        # One bit per two-metre ground square. Keep tufts off the roads
        # and out of deep water. This work never runs in a streaming frame.
        meadow=[]
        for v in range(1,SIZE,2):
            mask=0
            for u in range(1,SIZE,2):
                if (self.verge(x+u,z+v)>.42 and self.water(x+u,z+v)>-.35 and
                        (z+v >= bellcut.REACH or self.elevation(x+u,z+v)>1.9)):
                    mask |= 1 << (u//2)
            meadow.append(mask)
        return heights,trees,meadow

    def catalog(self):
        yield "// Generated from content/hearthvale.json"
        yield f"_Static_assert(HEARTH_RADIUS == {self.radius} && FIELD_CELL == {SIZE} && HEART_Z == {CZ}, \"grid\");"
        yield f"_Static_assert(NMARKS == {len(self.places)}, \"mark count\");"
        for i,key,*_ in self.places:
            yield f'_Static_assert({key} == {i}, "persistent id for {key}");'
        yield "const Waymark waymarks[NMARKS] = {"
        for i,key,kind,x,z,w,d,title,line in self.places:
            yield f" [{key}] = {{ SITE_{kind.upper()}, {x}, {z}, {w}, {d}, {json.dumps(title)}, {json.dumps(line)} }},"
        yield "};"
        # Camera and walking sweeps ask about this page many times per tick.
        # Include every obstacle within two metres, even across a page seam.
        # The extra centimetre covers decimal-to-float rounding at the edge.
        ids, starts = [], [0]
        for i, j in bellcut.pages():
            left, south = i * SIZE, CZ + j * SIZE
            for n, _, _, x, z, w, d, *_ in self.places:
                deep = d or w
                if (w > 0 and left-w-2.01 <= x <= left+SIZE+w+2.01
                        and south-deep-2.01 <= z <= south+SIZE+deep+2.01):
                    ids.append(n)
            starts.append(len(ids))
        if len(ids) >= 65536 or len(self.places) > 256:
            raise ValueError("landmark index outside budget")
        yield "static const uint16_t markStart[] = {" + ",".join(map(str, starts)) + "};"
        yield "static const uint8_t markIds[] = {" + ",".join(map(str, ids)) + "};"
        yield '_Static_assert(COUNT(markStart) == PAGE_COUNT + 1, "landmark index");'
        yield "const WatchWork watchWorks[] = {"
        for kind,x,z,w,d,h in self.doc["last_watch"]:
            yield f" {{WARD_{kind.upper()},{x},{z},{w},{d},{h}}},"
        yield "};"
        yield "const TideHouse tideHouses[] = {"
        for x,z,w,d,h,k in self.doc["salt_houses"]:
            yield f" {{{x},{z},{w},{d},{h},{k}}},"
        yield "};"
        yield "const Point greywater[] = {"+",".join(f"{{{x},{z}}}" for x,z in self.doc["river"])+"};"
        yield "const int crossings[] = {"+",".join(map(str,self.doc["bridges"]))+"};"
        yield "const Track lanes[] = {"
        for key,w,pts in self.doc["roads"]:
            yield f' {{"{key}",{w},{len(pts)},(const Point[]){{'+",".join(f"{{{x},{z}}}" for x,z in pts)+"}},"
        yield "};"
        # Six metres covers a galloping stride of lookahead plus clearance.
        # A halo entry can collide from either side of a cell edge. Only
        # the page containing the middle of the run emits its geometry.
        refs, offsets, cells = [0], {}, {}
        yield "const SplitRail rails[] = {"
        for k,(x,z,dx,dz,n) in enumerate(self.doc["rails"], 1):
            yield f" {{{x},{z},{dx},{dz},{n}}},"
            for j in range(math.floor((min(z,z+dz*n)-CZ-6)/SIZE),
                           math.floor((max(z,z+dz*n)-CZ+6)/SIZE)+1):
                for i in range(math.floor((min(x,x+dx*n)-6)/SIZE),
                               math.floor((max(x,x+dx*n)+6)/SIZE)+1):
                    cells.setdefault((i,j),[]).append(k)
        yield "};"
        for key, values in cells.items():
            if len(values) > 16 or len(refs) > 65535:
                raise ValueError("fence density outside budget")
            offsets[key] = len(refs)
            refs.extend(values + [0])
        yield "const uint16_t railRefs[] = {" + ",".join(map(str,refs)) + "};"
        yield "static const Relief survey[] = {"
        for i,j in bellcut.pages():
            levels,trees,meadow=self.page(i,j)
            if min(levels)<-32768 or max(levels)>32767:
                raise ValueError(f"terrain height outside fixed range on page {i},{j}")
            yield "{{"+",".join(map(str,levels))+"},"+str(offsets.get((i,j),0))+",{"+",".join(map(str,trees))+"},{"+",".join(map(str,meadow))+"}},"
        yield "};"


def load():
    return Region(json.loads(SOURCE.read_text()))


if __name__ == "__main__":
    world=load()
    out=Path(sys.argv[1])
    out.write_text("\n".join(world.catalog())+"\n")
