"""Windmere sunharts. Bind all coats to the post-road gait and the same
ears, poll, bell pins and toe positions as Rowan's original accessories.
"""
from organic import Mesh, barrel, coat, curve, export, oval, plume
from math import asin, cos, sin, tau


def pelt(name, close):
    return Mesh("dfHart" + name + ("" if close else "Small"))


def ribcage(close):
    m = pelt("Torso", close)
    # Dorsal stripe, warm saddle and the pale turn under the ribs.
    def dye(k, y):
        if y > .94:
            return "HBay"
        if y < -.86 or (k < 3 and y < -.42):
            return "BELLY"
        return "HIDE" if y > -.56 else "TAWNY"

    rows = [("BODY", z, y, w, h) for z, y, w, h in [
        (-.89, 1.07, .079, .129), (-.83, 1.09, .231, .248), (-.685, 1.09, .351, .347),
        (-.53, 1.074, .379, .377), (-.36, 1.058, .356, .353),
        (-.17, 1.061, .334, .326), (.05, 1.04, .349, .345),
        (.26, 1.044, .376, .382), (.469, 1.053, .372, .422),
        (.627, 1.078, .324, .374), (.732, 1.121, .234, .296), (.815, 1.175, .1, .16)]]
    coat(m, rows if close else rows[:1]+rows[2::2]+rows[-1:], 18 if close else 12, dye)

    n = 16 if close else 10
    m.profile("NECK_RUFF", ["TAWNY", "HIDE", "HIDE", "HIDE", "HIDE", "HIDE", "HIDE"], n,
              (.888,.218,.202,0,.491), (1.062,.31,.295,0,.515),
              (1.209,.323,.343,0,.529), (1.356,.28,.293,0,.595),
              (1.485,.232,.248,0,.676), (1.655,.18,.205,0,.783),
              (1.762,.165,.179,0,.813), (1.923,.14,.149,0,.835), caps="bt")
    m.profile("NECK_RUFF", "BELLY", n,
              (.797,0,0,0,.721), (.946,.121,.062,0,.78), (1.155,.19,.142,0,.764),
              (1.363,.187,.13,0,.8), (1.547,.148,.112,0,.867),
              (1.72,.118,.116,0,.91), (1.841,.095,.096,0,.926), caps="t")
    for j in (-1, 1):
        # Split the pale bib into swept tufts above and below the gorget.
        for y, x, z, h in [(1.71,.12,.895,.115), (1.634,.143,.861,.136),
                           (1.295,.144,.827,.189), (1.177,.15,.816,.219)]:
            plume(m, "NECK_RUFF", "BELLY", (x*j*.46,y+.066,z-.034),
                  (x*j,y,z), ((x+.055)*j,y-h,z-.022), .091,.049, (j,0,.86))
        for k in range(4 if close else 3):
            y, z = 1.895-.131*k, .711-.112*k
            plume(m, "NECK_RUFF", "HBay" if k%2 else "HRusset",
                  (j*.065,y+.015,z+.04), (j*.084,y-.056,z-.089),
                  (j*(.11+.016*k),y-.21,z-.15), .092,.061, (j,0,-.9), 7 if close else 4)
    return m


def flag(close):
    m = pelt("Tail", close)
    # A pale underside and a fan of cream tips. Maintain a shared seam
    # across the three pivots, even as the brush curls on landing.
    rows = [
        ("TENDRIL0",-.771,1.191,.07,.072), ("TENDRIL0",-.88,1.153,.107,.098),
        ("TENDRIL0",-.972,1.122,.128,.125), ("TENDRIL1",-1.053,1.062,.145,.143),
        ("TENDRIL1",-1.125,.974,.131,.145), ("TENDRIL2",-1.174,.862,.088,.121),
        ("TENDRIL2",-1.221,.733,.012,.017)]
    coat(m, rows[::-1], 12 if close else 8,
         lambda k, y: "BELLY" if k <= 2 or y < -.31 else "HBay" if y > .82 else "HIDE")
    for j in (-1, 1):
        plume(m, "TENDRIL1", "TAWNY", (.042*j,1.14,-.98), (.101*j,1.01,-1.077),
              (.121*j,.874,-1.153), .076,.047, (j,0,0))
        plume(m, "TENDRIL2", "BELLY", (.051*j,.981,-1.12), (.071*j,.874,-1.17),
              (.093*j,.763,-1.199), .061,.042, (j,0,0))
    return m


def strides(close, hind):
    m = pelt("Hind" if hind else "Fore", close)
    n = 12 if close else 7
    for i, j in enumerate((-1, 1)):
        k = 2*hind+i
        x, z = (.248*j, -.559) if hind else (.227*j, .491)
        upper, lower, bend, toe = f"LEG{k}", f"FOOT{k}", f"SAIL0+{k}", f"HOOF{k}"
        # Rings through the joint centers follow the bisector of the
        # adjacent bones. Use the same vertices down either side.
        rows = [(toe,.093,.065,.08,.016,"BELLY"), (toe,.146,.073,.077,.008,"BELLY"),
                (lower,.19,.072,.072,-.005,"BELLY"), (lower,.237,.061,.069,-.008,"BELLY"),
                (lower,.312,.057,.063,0,"BELLY"), (lower,.384,.052,.058,.001,"TAWNY"),
                (lower,.474,.061,.068,0,"HIDE"), (lower,.518,.071,.073,0,"HIDE"),
                (bend,.57,.08,.091,(-.013 if hind else .007),"HIDE"),
                (upper,.626,.079,.082,0,"HIDE")]
        if hind:
            hip, cap = f"THIGH{i}", f"HStifle{i}"
            rows += [(upper,.711,.093,.105,0,"HIDE"), (upper,.767,.108,.126,.004,"HIDE"),
                     (cap,.807,.119,.134,.01,"HIDE"), (hip,.867,.135,.162,-.009,"HIDE"),
                     (hip,.955,.163,.207,-.04,"HIDE"), (hip,1.068,.185,.239,-.049,"HIDE"),
                     (hip,1.17,.175,.224,-.038,"HIDE"), (hip,1.26,.135,.174,-.015,"HIDE"),
                     (hip,1.319,.092,.116,-.003,"HIDE"), (hip,1.352,.035,.052,0,"HIDE")]
        else:
            rows += [(upper,.726,.087,.118,-.018,"HIDE"), (upper,.814,.123,.166,-.031,"HIDE"),
                     (upper,.93,.156,.207,-.018,"HIDE"), (upper,1.071,.175,.208,.008,"HIDE"),
                     (upper,1.195,.159,.171,.008,"HIDE"), (upper,1.28,.122,.136,.002,"HIDE"),
                     (upper,1.356,.042,.052,0,"HIDE")]
        if not close:
            rows = [r for k, r in enumerate(rows) if k not in (1, 3, 5, 10, 15, 17)]
        def ring(row):
            _, y, w, d, along, _ = row
            return [(x+w*sin(tau*a/n), y, z+along+d*cos(tau*a/n)) for a in range(n)]
        for a, b in zip(rows, rows[1:]):
            ra, rb = ring(a), ring(b)
            for l in range(n):
                m.poly((a[0],a[0],b[0],b[0]), b[-1], ra[l-1], ra[l], rb[l], rb[l-1])
        m.poly(rows[-1][0], "HIDE", *ring(rows[-1]))
        # Clubbed heels, fine cloven toes and a pale line at the coronet.
        m.profile(toe, ["HHoof","HHoof","BELLY"], n,
                  (.002,.084,.101,x,.014+z), (.055,.093,.104,x,.021+z),
                  (.115,.078,.081,x,.013+z), (.132,.066,.068,x,.009+z), caps="bt", phase=0)
        for side in (-1, 1):
            u = x+.044*side
            m.profile(toe, ["ONYX","HHoof","HHoof"], 8 if close else 5,
                      (.002,.044,.084,u,z+.081), (.024,.046,.081,u,z+.079),
                      (.067,.042,.071,u,z+.072), (.105,.033,.057,u,z+.055), caps="bt", phase=0)
    return m


def face(close):
    m = pelt("Face", close)
    # The brow, muzzle bridge and blaze share a surface. Vary the width
    # of the blaze by row rather than floating a mark above the face.
    n = 24 if close else 16
    rows = [( .679,1.874,.091,.116), (.739,1.888,.181,.202),
            ( .827,1.901,.241,.272), (.916,1.901,.262,.288),
            (1.013,1.893,.252,.271), (1.081,1.879,.226,.241),
            (1.148,1.845,.186,.193), (1.205,1.803,.154,.144),
            (1.252,1.774,.143,.119), (1.318,1.76,.139,.113),
            (1.369,1.76,.115,.094), (1.393,1.763,.084,.071)]
    rings = []
    for k,(z,y,w,h) in enumerate(rows):
        angles = [tau*i/n for i in range(n)]
        if 3<=k<=8:
            a = asin((.014,.08,.036,.027,.032,.06)[k-3]/w)
            angles[1], angles[-1] = a, tau-a
        rings.append([(w*sin(a), y+h*cos(a), z) for a in angles])
    for k, (a,b) in enumerate(zip(rings,rings[1:])):
        for i in range(n):
            u = min(i+.5, n-i-.5)
            if (k>=3 and u<1) or u > (.32 if k>6 else .356)*n or k>=8:
                paint = "BELLY"
            elif u > .264*n and k>1:
                paint = "TAWNY"
            else:
                paint = "HIDE"
            m.poly("SKULL", paint, a[(i+1)%n],a[i],b[i],b[(i+1)%n])
    m.poly("SKULL", "HIDE", *rings[0])
    m.poly("SKULL", "BELLY", *reversed(rings[-1]))
    oval(m, "SKULL", "HNose", (0,1.804,1.349),(.119,.061,.068),14 if close else 9,7 if close else 4)
    for j in (-1, 1):
        oval(m, "SKULL", "ONYX", (.07*j,1.808,1.395),(.026,.018,.01),7,4)
        curve(m, "SKULL", "HBridle", [(.117*j,1.732,1.358),(.104*j,1.722,1.372),
                                        (.078*j,1.715,1.383),(.046*j,1.711,1.394),(0,1.712,1.395)],
              [.003,.006,.005,.005,.004],5)
        # Flatten the cheek star into the fur.
        plume(m,"SKULL","BELLY",(.253*j,1.887,.974),(.262*j,1.857,.967),
              (.244*j,1.794,.998), .036,.01,(j,0,.22))
        if close:
            for x,y,z,r in [(.253,1.868,.919,.012),(.25,1.839,.939,.015),(.24,1.835,1.017,.011)]:
                oval(m,"SKULL","BELLY",(x*j,y,z),(.008,r,r),6,3)
    return m


def amber(m, j, close):
    # Trace the lid across the curved cheek. Pull the inside corner
    # toward the muzzle and let the outer one lift under the lash.
    n = 20 if close else 12
    def point(u,v,d):
        r = d-.013*u*u-.008*v*v
        return ((.201+j*.049*u+.78*r)*j,1.945+.059*v+.012*j*u,
                1.108-j*.061*u+.63*r)
    def ring(w,h,d,cy=0):
        return [point(w*cos(a*tau/n),cy+h*sin(a*tau/n),d) for a in range(n)]
    edge = ring(.98,.88,.012)
    iris = ring(.82,.76,.019,-.066)
    pupil = ring(.646,.601,.026,.048)
    m.loft("LIDS","ONYX",[ring(1.12,1.04,-.016),ring(1.07,1.008,.004),edge,iris])
    for k in range(n):
        y = sin((k-.5)*tau/n)
        dye = "HEyeLight" if y<-.65 else "HIris" if y<.32 else "HBay"
        m.poly("LIDS",dye,iris[k-1],iris[k],pupil[k],pupil[k-1],light=10)
    m.poly("LIDS","ONYX",*pupil,light=6)
    for x,y,r,count in [(-.224,.405,.174,9),(.308,-.309,.074,6)]:
        m.poly("LIDS","GLINT",*[point(x+r*cos(tau*i/count),y+r*1.24*sin(tau*i/count),.03)
                                for i in range(count)],light=15)
    plume(m,"LIDS","HBay",point(.46*j,.57,.011),point(.806*j,.43,.013),
          point(1.26*j,.565,-.002),.012,.009,(j,0,1))


def sense(close):
    m = pelt("Gaze", close)
    for i,j in enumerate((-1,1)):
        amber(m,j,close)
        curve(m,"SKULL","HBay",[(.128*j,2.029,1.132),(.154*j,2.041,1.111),
                                  (.182*j,2.043,1.082),(.212*j,2.038,1.043),(.243*j,2.023,.971)],
              [.005,.013,.014,.011,0],6 if close else 4)
        curve(m,"SKULL","BELLY",[(.127*j,2.034,1.126),(.151*j,2.048,1.108),
                                   (.177*j,2.055,1.086),(.211*j,2.047,1.042),(.232*j,2.031,.986)],
              [0,.012,.014,.009,0],5)
        # Fold around the hollow of the ear. A continuous ochre rim
        # frames the inner leaf as it swivels toward a sound.
        ear = f"EAR{i}"
        rim = [(.139,1.995,.847),(.202,2.096,.829),(.336,2.185,.766),
               (.463,2.199,.731),(.539,2.218,.675),(.502,2.135,.702),
               (.397,2.025,.788),(.281,1.973,.856),(.216,1.961,.888)]
        anchor = (.326,2.084,.817)
        def inset(scale,dz):
            return [((anchor[0]+(x-anchor[0])*scale)*j, anchor[1]+(y-anchor[1])*scale,
                     anchor[2]+(z-anchor[2])*scale+dz) for x,y,z in rim]
        m.loft(ear, ["HBay","HIDE","HIDE","BELLY","HEar","HRusset"],
               [inset(0,-.112),inset(.79,-.077),inset(1,0),inset(.93,.023),
                inset(.78,.031),inset(.6,.003),inset(0,-.025)])
        if close:
            plume(m,ear,"BELLY",(.201*j,1.993,.864),(.252*j,2.025,.881),
                  (.317*j,2.117,.829),.032,.018)
            plume(m,ear,"TAWNY",(.194*j,1.996,.853),(.243*j,2.013,.876),
                  (.355*j,2.056,.827),.024,.015)
        # The forelock lies between the antler burrs.
        plume(m,"SKULL","HRusset",(.021*j,2.135,.791),(.042*j,2.172,.914),
              (.073*j,2.093,1.09),.067,.05,(0,1,.6),7)
    plume(m,"SKULL","HBay",(-.056,2.168,.819),(-.035,2.189,.932),
          (.045,2.116,1.081),.042,.041,(0,1,.6),7)
    return m


def crown(close):
    m = pelt("Tines", close)
    for j in (-1,1):
        def branch(rows):
            curve(m,"SKULL",["HRoot" if y<2.22 else "CREST" if r>.023 else "HHoney"
                            for x,y,z,r in rows[1:]],
                  [(x*j,y,z) for x,y,z,r in rows],[r for x,y,z,r in rows],9 if close else 5)
        branch([(.14,2.047,.868,.069),(.158,2.178,.858,.073),(.171,2.209,.849,.059),
                (.232,2.354,.818,.052),(.31,2.405,.779,.051),(.441,2.467,.736,.044),
                (.518,2.529,.694,.034),(.582,2.624,.681,.022),(.594,2.731,.697,0)])
        branch([(.224,2.335,.833,.044),(.222,2.419,.909,.036),
                (.202,2.505,.981,.021),(.232,2.59,1.022,0)])
        branch([(.417,2.449,.751,.04),(.386,2.548,.807,.032),(.36,2.676,.854,.017),
                (.371,2.768,.916,0)])
        branch([(.443,2.467,.732,.032),(.572,2.482,.743,.025),
                (.647,2.503,.761,.019),(.736,2.559,.812,0)])
        if close:
            m.profile("SKULL",["CREST","HRoot","CREST"],12,
                      (2.129,.073,.076,.15*j,.862),(2.158,.09,.088,.156*j,.856),
                      (2.178,.081,.082,.158*j,.854),(2.194,.062,.064,.164*j,.85))
    return m


def yearling(close):
    m = pelt("Reed",close)
    n = 10 if close else 6
    for j in (-1,1):
        fork = (.209*j,2.304,.834)
        curve(m,"SKULL",["HRoot","CREST","CREST","HHoney"],
              [(.14*j,2.042,.868),(.157*j,2.165,.866),fork,(.304*j,2.421,.748),(.331*j,2.494,.689)],
              [.074,.071,.059,.031,0],n)
        if j<0:
            # Hold the shed tine's hollow opening toward the field lens.
            lip = (.224*j,2.363,.948)
            m.stem("SKULL","SAFFRON",fork,lip,.06,.088,n,"t")
            m.stem("SKULL","HRoot",lip,(.225*j,2.367,.955),.066,.06,n,"t")
            m.stem("SKULL","ONYX",(.225*j,2.367,.955),(.226*j,2.369,.96),.05,.049,n,"t")
        else:
            curve(m,"SKULL",["CREST","SAFFRON","HHoney"],
                  [fork,(.241*j,2.379,.939),(.221*j,2.456,1.013),(.199*j,2.564,1.057)],
                  [.06,.046,.028,0],n)
        # Dapples above the hip then just behind the shoulder.
        for x,y,z,h in [(.37,1.135,-.478,.046),(.335,1.215,-.344,.042),
                        (.337,1.123,-.264,.04),(.307,1.229,-.13,.038),
                        (.333,1.126,-.042,.046),(.302,1.211,.074,.034),
                        (.341,1.16,.165,.026)]:
            oval(m,"BODY","BELLY",(j*x,y,z),(.026,h,h*.83),6 if close else 4,3)
    return m


def bough(close):
    m = pelt("Grove",close)
    # Keep all three live perches in nectar.c and the fork the
    # Listener actually places against the tree in Blackroot.
    n = 8 if close else 5
    for j in (-1,1):
        b,c = (.251*j,2.406,.83),(.592*j,2.563,.711)
        d,e = (.737*j,2.81,.575),(.729*j,2.979,.531)
        f,g = (.31*j,2.818,.937),(.495*j,3.101,.853)
        k = (.92*j,2.621,.632)
        curve(m,"SKULL",["HRoot"]+["CREST"]*5+["HHoney"],
              [(.143*j,2.057,.883),(.18*j,2.27,.865),b,(.378*j,2.487,.778),
               c,(.673*j,2.637,.665),d,e],[.081,.075,.066,.059,.054,.043,.039,.012],n)
        curve(m,"SKULL","CREST",[b,(.289*j,2.553,.871),f,(.392*j,2.975,.878),g],
              [.054,.046,.036,.025,.011],n)
        curve(m,"SKULL","CREST",[c,(.765*j,2.597,.685),k,(1.065*j,2.729,.558),(1.114*j,2.89,.502)],
              [.047,.038,.027,.022,0],n)
        for root,mid,tip in [(f,(.25,2.89,.984),(.176,3.036,.993)),
                             (b,(.404,2.538,.972),(.487,2.695,1.027)),
                             (k,(.91,2.728,.58),(.915,2.816,.536))]:
            curve(m,"SKULL",["CREST","HHoney"],[root,(mid[0]*j,*mid[1:]),(tip[0]*j,*tip[1:])],
                  [.038,.027,0],n)
        for x,y,z in (g,e,k,d):
            sign = 1 if y>2.75 else -1
            for i in range(2):
                plume(m,"SKULL","SAFFRON" if i else "RIDGE",(x,y,z),
                      (x+.083*j,y+(.055+.082*i)*sign,z+.04),
                      (x+j*(.142+.041*i),y+(.071+.137*i)*sign,z+.023),.044,.017,n=4)
        for i in range(3):
            plume(m,"SKULL","GLINT" if i==2 else "AMBER",(.722*j,2.594-.066*i,.69),
                  (.733*j,2.565-.066*i,.704),(.744*j,2.499-.066*i,.713),.032,.03)
        for i in range(4):
            x=.256-.032*i
            y=1.355-.022*i
            z=.552+.089*i
            plume(m,"NECK_RUFF","GLINT" if i%2 else "BELLY",
                  (j*(x-.046),y+.063,z),(j*(x+.029),y+.016,z+.023),
                  (j*(x+.083),y-.194,z-.083),.073,.046,(j,0,0))
        # The dark mask now sits behind the opening of the eye.
        plume(m,"SKULL","RIDGE",(.137*j,1.997,1.142),(.184*j,1.942,1.114),
              (.208*j,1.857,1.084),.1,.022,(j,0,.8))
    for j in (-1,1):
        m.poly("SKULL","CREST",(0,2.153,1.045),(.062*j,2.092,1.122),
               (0,2.012,1.191),(0,2.092,1.151),light=12)
    return m


def post(close):
    m = pelt("Harness", close)
    n = 18 if close else 10
    # Follow the changing rake of the throat instead of wrapping a
    # cylinder about the neck. Leave a brass seat for each rein.
    m.profile("NECK_RUFF",["SAFFRON","HRibbon","RIDGE","HRibbon","SAFFRON"],n,
              (1.335,.303,.344,0,.602), (1.359,.305,.349,0,.61),
              (1.372,.3,.343,0,.619), (1.466,.265,.309,0,.661),
              (1.478,.262,.308,0,.666), (1.497,.257,.306,0,.676),phase=0)
    m.stem("NECK_RUFF","HRoot",(0,1.36,.954),(0,1.291,.979),.036,.031,7)
    m.stem("NECK_RUFF","SAFFRON",(0,1.288,.934),(0,1.288,.997),.091,.108,n,"bt")
    m.stem("NECK_RUFF","HRibbon",(0,1.288,.998),(0,1.288,1.004),.079,.078,n,"t")
    for j in (-1, 1):
        m.poly("NECK_RUFF","HHoney",(0,1.36,1.009),(.024*j,1.305,1.009),(.069*j,1.288,1.009),
               (.019*j,1.268,1.009),(0,1.216,1.009),light=13)
    for i,j in enumerate((-1,1)):
        m.stem("NECK_RUFF","SAFFRON",(.264*j,1.423,.641),(.302*j,1.423,.641),.051,.046,9,"t")
        m.stem("NECK_RUFF","HBridle",(.301*j,1.423,.641),(.306*j,1.423,.641),.029,.027,8,"t")
        m.stem("SKULL","RIDGE",(.441*j,2.467,.736),(.447*j,2.377,.732),.018,.014,6)
        bell = f"FAN{i}"
        m.profile(bell,["HRoot","SAFFRON","HHoney","SAFFRON","SAFFRON","HRoot"],10 if close else 6,
                  (2.246,.07,.07,.447*j,.732), (2.257,.083,.083,.447*j,.732),
                  (2.267,.081,.081,.447*j,.732), (2.29,.063,.063,.447*j,.732),
                  (2.34,.052,.052,.447*j,.732), (2.363,.035,.035,.447*j,.732),
                  (2.385,.018,.018,.447*j,.732),caps="bt")
        oval(m,bell,"HRoot",(.447*j,2.241,.732),(.024,.028,.024),7,4)
    return m


def saddlery(close):
    m = pelt("Seat",close)
    n = 18 if close else 10
    barrel(m,"BODY",["SAFFRON","HRibbon","RIDGE","HRibbon","SAFFRON"],n,
           (-.406,.404,.367,1.11),(-.365,.424,.385,1.111),(-.344,.425,.385,1.111),
           (.179,.411,.38,1.114),(.201,.409,.376,1.119),(.243,.402,.367,1.119))
    barrel(m,"BODY",["HBridle","HLeather","MEMBRANE","MEMBRANE","HLeather"],n,
           (-.344,.237,.079,1.421),(-.293,.294,.131,1.435),(-.237,.284,.127,1.433),
           (.068,.254,.114,1.42),(.141,.253,.136,1.426),(.169,.241,.124,1.423))
    for j in (-1,1):
        barrel(m,"BODY",["HBridle","HLeather","HLeather","MEMBRANE"],n,
               (-.668,.064,.135,1.138,.376*j),(-.61,.123,.181,1.119,.384*j),
               (-.58,.131,.189,1.117,.389*j),(-.361,.137,.181,1.109,.396*j),
               (-.309,.091,.139,1.117,.394*j))
        m.profile("BODY",["MEMBRANE","MEMBRANE","HLeather"], n,
                  (1.102,.065,.125,.477*j,-.482),(1.147,.087,.16,.464*j,-.482),
                  (1.234,.08,.157,.448*j,-.482),(1.292,.069,.149,.398*j,-.482),caps="t")
        curve(m,"BODY","HBridle",[(x*j,y,-.482) for x,y in
              [(.374,1.303),(.506,1.26),(.545,1.163),(.529,1.073),(.467,.964),(.386,.942)]],
              [.023]*6,6)
        m.stem("BODY","SAFFRON",(.536*j,1.137,-.482),(.581*j,1.137,-.482),.056,.051,6,"t")
        m.stem("BODY","RIDGE",(.58*j,1.137,-.482),(.586*j,1.137,-.482),.026,.022,5,"t")
        if close:
            for z in [-.25,-.16,-.07,.02,.11]:
                m.poly("BODY","HHoney",(.403*j,1.01,z),(.392*j,.972,z+.034),
                       (.378*j,.937,z),(.392*j,.972,z-.034),light=12)
    return m


def sunhart(close):
    return [ribcage(close), flag(close), strides(close,False), strides(close,True),
            face(close), sense(close), crown(close), post(close), saddlery(close), yearling(close), bough(close)]


if __name__ == "__main__":
    export("DFSunhart.inc", sunhart(True)+sunhart(False))
