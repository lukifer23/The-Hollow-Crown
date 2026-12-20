"""Southern sheet of Hearthvale. Shared by relief, habitat and map compilers."""
from math import hypot, sin, cos

HEART_Z = 24
HEARTH_RADIUS = 252
SIZE = 32
# Left, bottom (in cells), width. Keep this order in pageIndex.
SHEETS = ((-8, -8, 16), (-4, -16, 8), (-4, -24, 8))
CUT = -232
REACH = -488


def pages():
    for left, bottom, width in SHEETS:
        for j in range(bottom, bottom + width):
            for i in range(left, left + width):
                yield i, j


def boundary(x, z):
    """Negative on the playable side. See also inCountry in hearth.h."""
    return min(hypot(x, z-HEART_Z)-HEARTH_RADIUS,
               hypot(x, z-max(-335, min(-178,z)))-72,
               hypot(x, (z+352)*.944)-118,
               hypot(x, z-max(-574, min(-462,z)))-41,
               hypot(x, (z+611)*.968)-119)


def bend(z):
    return 2 + 8*sin((z+245)*-.079-1.34) + 2.7*sin((z+275)*.034)


def smooth(x):
    q = max(0, min(x, 1))
    return q*q*(3-2*q)


def terrace(x,z):
    """An empty tidal cut. Inclined west shelves and wooded eastern lip."""
    u = x - bend(z)
    end = smooth((-z-385)/75)
    climb = smooth((-z-225)/91)
    floor = 4.45 + .38*sin(z*.154) + .58*sin(x*.11+.063*z)
    floor += 22*(1-smooth((-z-225)/82))
    # A lip of white marl, a great cliff to the west, and a much lower
    # hollow at the heads of the pipes beyond it.
    rim = smooth((abs(u) - 8 - 2.5*sin(z*.135))/10)
    west = smooth((-x-12+4*sin(.13*z)+4*cos(z*.066))/57)
    face = smooth((-x-27+4*sin(.094*z)+2*cos(z*.28))/9)
    folded = 3.1*cos(x*.163+.093*z) + 1.2*sin(x*.084-z*.179)
    n = cos(x*.357+.2*z)*.59 + sin(z*.392-x*.147)*.45
    crest = (1-.73*end) * (.18+.82*climb)
    hill = (39*west+20*face)*crest
    hill += 7*face*cos(z*.101+x*.044) + 9*smooth((-x-81)/18)
    hill += (24+19*climb-17*end)*smooth((x-4+5*sin(.114*z))/71)
    hill += 10*smooth((x-79)/23)+4*cos(.082*z)*smooth((x-12)/15)
    return floor + hill + rim*(4.3+folded+n) + n*.14


# Heights of successive road knots, in the same order as hearthvale.json.
# Project to a short section of the graded bed on each bank. At hairpins
# blend both grades to keep the shoulder smooth between the two cuts.
SALT_GRADES = {
    "lamp_steps": (5, 5, 5, 6, 9, 12, 15, 12, 8, 5, 4, 4, 4, 4, 5, 4, 6, 9, 14, 15),
    "gulls_back": (9, 15, 17, 27, 35, 44, 52, 58, 59, 55, 45, 35, 26, 15, 8, 5, 6),
    "salt_stitch": (35, 27, 17, 7, 3, 3, 3, 3.6, 4),
    "kite_sands": (5, 7, 12, 11, 9, 6, 7, 5, 5),
    "dry_gut": (7, 5, 4, 3, 4, 5),
    "swing_lane": (4, 4, 4, 5),
}

LEVELS = {
    **SALT_GRADES,
    "salt_run":   (27,26,23,20,14,8,5,5,4,4,4,5,5,5),
    "winch_path": (23,30,40,48,57,63,64,58,51,42,33,28,27),
    "pipe_road":  (28,20,12,6,5),
    "wick_lane":  (4,9,16,26,34,40,42,41,39,34,30,26,24,24),
}


def grades(roads):
    graded = {}
    for key, _, path in roads:
        if key not in LEVELS:
            continue
        levels = LEVELS[key]
        if len(path) != len(levels):
            raise ValueError(f"wrong number of grades on {key}")
        for (x,z),(u,v),h,y in zip(path,path[1:],levels,levels[1:]):
            length = hypot(u-x,v-z)
            if abs(y-h) > length*.74:
                raise ValueError(f"steep road at {key} {x} {z}")
            for j in range((min(z,v)-18)//SIZE,(max(z,v)+18)//SIZE+1):
                for i in range((min(x,u)-18)//SIZE,(max(x,u)+18)//SIZE+1):
                    graded.setdefault((i,j),[]).append((x,z,u-x,v-z,1/(length*length),h,y-h))
    return graded


def elevation(x,z,north,graded):
    h = terrace(x,z)
    if z < -456:
        h += (tidelands(x,z) - h) * smooth((-z-456)/41)
    total = weight = blend = 0
    for u,v,dx,dz,scale,base,rise in graded.get((x//SIZE,z//SIZE),()):
        t = min(1, max(0, ((x-u)*dx+(z-v)*dz)*scale))
        d = hypot(x-u-dx*t,z-v-dz*t)
        if d >= 16:
            continue
        q = smooth((16-d)/12)
        w = q/(1+d*d)
        total += w*(base+t*rise)
        weight += w
        blend = max(blend, q)
    if weight:
        h += (total/weight-h)*blend
    # A wind-scoured launch shelf above the old runner track. Its long
    # flat lip gives a shoulder camera somewhere to stand behind a rider.
    if -379 < z < -337 and -76 < x < -27:
        edge = max(-x-64, x+38, abs(z+353-.13*(x+53))-5)
        top = 68.8 - .11*(x+53) + .31*sin(.34*x+.17*z)
        h += (top-h)*smooth(1-edge/9)
    return north+(h-north)*smooth((-z-206)/45)

def tidelands(x, z):
    """Wind-cut western headland, twin evaporation pools and the lamp spit."""
    ripple = .28*sin(.37*x+.22*z) + .28*cos(.21*x-.31*z)
    dune = 1.9*sin(x*.126+z*.054)+1.45*cos(x*.061-z*.135)
    lane = x + 60 + 5*sin(.073*z)
    flank = smooth((-x-31+5*cos(z*.063))/15)
    summit = smooth((99-abs(z+559))/64)
    folded = flank*(summit*(48+9*cos(.055*lane+.035*z))+11+4*cos(.131*x)+2*dune)
    bank = smooth((x-64+.33*dune)/22)*smooth((95-abs(z+564))/48)
    high = smooth((z+553)/40)
    end = smooth((-z-654)/53)
    bed = 3.9 + .61*dune + .41*ripple + high*(10+2.1*dune) + bank*(7+1.16*dune)
    bed += folded + end*(9+2.1*dune)
    # Two arms of one inlet. Leave a natural causeway to the north of the
    # village and a gap for the tide keepers between the salt pans.
    lagoon = hypot((x-1)*1.36, (z+594)*.887) + dune*.99
    bed += (max(-5,(lagoon-44)*.42) - bed)*smooth((57-lagoon)/13)
    return bed+ripple
