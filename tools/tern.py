"""Brass, a fire-tern of the inland salt sea. Perched feet at Y zero."""
from math import cos, sin, tau
from sculpt import Mesh, barrel


def tern():
    m = Mesh("brassTern")
    barrel(m, "BODY", ["RIDGE", "HIDE", "HIDE", "BELLY"], 8,
           (-.45, .04, .05, .32), (-.27, .137, .123, .282),
           (.008, .194, .184, .247), (.19, .15, .14, .266), (.24, .083, .09, .307))
    m.profile("SKULL", ["BELLY", "CREST", "HIDE", "RIDGE"], 9,
              (.255, .08, .09, 0, .142), (.34, .177, .167, 0, .172),
              (.474, .198, .188, 0, .176), (.56, .148, .136, 0, .143),
              (.603, .067, .074, 0, .091), caps="bt")
    # Two long coral flags and a tiny curled plume between them.
    for s in (-1, 1):
        m.stem("SKULL", "SAFFRON", (.058*s, .538, .164), (.076*s, .652, -.084), .061, .004, 5)
    m.stem("SKULL", "CREST", (0, .55, .156), (0, .697, .013), .044, .003, 5)
    barrel(m, "SKULL", ["SAFFRON", "AMBER"], 6,
           (.28, .069, .049, .398), (.361, .064, .046, .403), (.545, .005, .005, .369))
    barrel(m, "JAW", "RIDGE", 5, (.299, .055, .027, .359), (.509, .005, .005, .361))
    for i, s in enumerate((-1, 1)):
        # An upswept band of ink, and a drop of pale sky in each eye.
        for paint, r, d, cy in (("RIDGE", .071, 0, .448), ("BELLY", .062, .004, .449),
                                ("AMBER", .055, .007, .452), ("ONYX", .046, .01, .454),
                                ("GLINT", .014, .014, .475)):
            m.poly("SKULL", paint, *[
                (s*(.124+r*.77*cos(j*tau/8)), cy+r*sin(j*tau/8), .303+d-r*.68*cos(j*tau/8))
                for j in range(8)], light=13 if d > .01 else 10)
        m.poly("SKULL", "ONYX", (s*.147,.488,.307),(s*.168,.456,.275),
               (s*.205,.532,.078),(s*.182,.515,.235))
        leg = "LEG"+str(i)
        m.stem(leg, "AMBER", (s*.073,.148,.051), (s*.069,.012,.04), .023,.015,4)
        for j in (-1,1):
            m.stem(leg, "SAFFRON", (s*.069,.012,.04), (s*.069+j*.042,.01,.113), .019,.004,4)
        wing, hand = "SAIL"+str(i), "TIP"+str(i)
        m.poly(wing, "HIDE", (.11*s,.346,.135), (.396*s,.383,.196),
               (.463*s,.375,.026), (.41*s,.31,-.189), (.124*s,.24,-.24))
        m.poly(wing, "CREST", (.133*s,.369,.111), (.4*s,.401,.135),
               (.39*s,.371,.085),(.149*s,.348,.047))
        # Weld the elbow. Outer quills follow about a sixth of a beat later.
        m.poly((wing,hand,hand,wing),"RIDGE",(.367*s,.39,.191),(.548*s,.338,.16),
               (.46*s,.298,-.205),(.374*s,.309,-.21))
        for j in range(5):
            root = (.423*s, .382-j*.016, .167-j*.069)
            tip = ((.934-.102*j)*s, .336-.036*j, -.19-.06*j)
            edge = ((.731-.064*j)*s, .36-.033*j, -.195-.063*j)
            m.poly(hand, "RIDGE" if j%2 else "HIDE", root, tip, edge,
                   (root[0],root[1]-.018,root[2]-.085))
            m.poly(hand, "SAFFRON" if j%2 else "CREST", tip, edge,
                   (tip[0]*.85,tip[1]+.016,tip[2]+.113))
        tail="TENDRIL"+str(i)
        m.poly(tail, "RIDGE", (0,.39,-.261),(.129*s,.361,-.264),
               (.241*s,.293,-.814),(.074*s,.332,-.531))
        m.poly(tail, "SAFFRON", (.132*s,.341,-.525),(.225*s,.305,-.672),(.241*s,.294,-.814))
    return m
