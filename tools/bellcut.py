"""Southern sheet of Hearthvale. Shared by relief, habitat and map compilers."""
from math import hypot, sin, cos

HEART_Z = 24
HEARTH_RADIUS = 252
SIZE = 32
# Left, bottom (in cells), width. Keep this order in pageIndex.
SHEETS = ((-8, -8, 16), (-4, -16, 8), (-4, -24, 8), (8, -6, 8))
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
               hypot(x, (z+611)*.968)-119,
               hypot(x-max(207,min(314,x)), z-27)-32,
               hypot(x-max(209,min(314,x)), z+55)-38,
               hypot(x-380, (z+45)*1.15)-125)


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

WATCH_GRADES = {
    "laurel_stair": (28.7,30,31,32,33,36,41,45,54,58,62,68,72,72),
    "ox_cart": (10.2,8.5,11,12,14,17,16,13,11,10,14,18,28,36,43,50,54,62,68,72),
    "drovers_notch": (32,29,25,23,17),
    "heron_crook": (11,14,21,29,36,44,49,58),
}
LEVELS = {
    **SALT_GRADES,
    **WATCH_GRADES,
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
    h = roadbed(x,z,h,graded)
    # A wind-scoured launch shelf above the old runner track. Its long
    # flat lip gives a shoulder camera somewhere to stand behind a rider.
    if -379 < z < -337 and -76 < x < -27:
        edge = max(-x-64, x+38, abs(z+353-.13*(x+53))-5)
        top = 68.8 - .11*(x+53) + .31*sin(.34*x+.17*z)
        h += (top-h)*smooth(1-edge/9)
    return north+(h-north)*smooth((-z-206)/45)


def roadbed(x,z,h,graded):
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
    return h


def highlands(x,z,west,graded):
    """Twin spurs, a low hunting basin and a defensible saddle. Keep a
    long line of sight from the uphill switchbacks into the upper ward."""
    fold = 2.5*sin(x*.12+z*.027) + 1.7*cos(z*.13-x*.077) + .48*sin(.41*x+.18*z)
    rise = smooth((x-237)/160)
    crag = z + 9.4*cos(.064*x)+2.1*sin(.16*x)
    # A rib of limestone breaks the flank between the watch road and the fold.
    crest = 9 + 18*smooth((crag+42)/48) + 12*smooth((crag+27)/9)
    crest += rise * (10 + 17*smooth((crag+82)/62))
    crest += 31*smooth((crag-17)/36)*(.58+.39*sin(.157*x))
    # Layers of harder rock on the south wall. An ancient slide left a
    # ramp of scree where the ox road makes the first turn back uphill.
    bluff = -z+3.8*sin(.19*x)+7.6*cos(.069*x)
    crest += 21*smooth((bluff-107)/20)+24*smooth((bluff-131)/9)
    crest -= 8*smooth((68-hypot(x-319,z+94))/38)
    crest += 11*smooth((22-hypot(x-295,(z+105)*.63))/15)
    crest += 13*smooth((16-hypot(x-358,(z+46)*.69))/6)
    # Steep approach cliffs. Downhill wings can cross all three turf levels.
    scarp = x + 7*sin(z*.12) + 3*cos(z*.21)
    h = crest + fold
    h += (67+fold-h)*smooth((scarp-369)/39)
    h += (11+6*sin(x*.21))*smooth((abs(z+36)-44)/24)*smooth((x-397)/54)
    h += (14+5*sin(z*.21+x*.15))*smooth((x-459)/24)
    h = west + (h-west)*smooth((x-225)/69)
    h = roadbed(x,z,h,graded)
    # The old drill yard runs level all the way to both gates.
    wall = max(abs(x-441)-34, abs(z+34)-33)
    h += (72-h)*smooth((17-wall)/14)
    return h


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
