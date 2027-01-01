"""Close companion meshes. Coordinates match the walking and flight rigs."""
from math import pi, tau, sin, cos
from organic import Mesh, barrel, bright_eye, curve, export, oval, plume, sub, unit, cross, along


def reed_coat():
    m = Mesh("dfReedCoat")
    # A rounded haunch and a lower, narrow chest. The creamy patch follows
    # the curvature of the flank instead of sitting on a flat decal.
    sections = [(-.371,.05,.051,.248), (-.333,.156,.145,.257),
                (-.233,.225,.213,.268), (-.118,.226,.226,.257),
                (.016,.206,.202,.247), (.128,.178,.172,.251),
                (.208,.145,.139,.266), (.257,.084,.109,.261)]
    n = 16
    rings = [[(w*cos(tau*i/n), y+h*sin(tau*i/n), z) for i in range(n)]
             for z,w,h,y in sections]
    for k, (a, b) in enumerate(zip(rings,rings[1:])):
        for i in range(n):
            y = sin(tau*(i+.5)/n)
            col = "BELLY" if y < -.55 else "TAWNY" if y > .57 and k < 4 else "HIDE"
            m.poly("BODY", col, a[i],a[(i+1)%n],b[(i+1)%n],b[i])
    m.poly("BODY","TAWNY",*reversed(rings[0]))
    m.poly("BODY","BELLY",*rings[-1])
    for s in (-1,1):
        for i in range(3):
            x, y, z = (.154-.049*i)*s, .358+.037*i, -.046
            plume(m,"BODY","HIDE",(x*.9,y,z+.052),(x,y+.016,z),
                  (x*1.12,y+.023,z-.116),.043,.033,(0,1,0))
    # Round overlapping lobes turn into a single, fluffy cotton tail.
    oval(m,"TENDRIL0","BELLY",(0,.335,-.411),(.114,.107,.116),11,6,-.22)
    for i in range(5):
        c, s = cos(tau*i/5+.27), sin(tau*i/5+.27)
        oval(m,"TENDRIL0","BELLY",(.067*c,.35+.064*s,-.452),(.059,.059,.059),7,4)
    return m


def reed_head():
    m = Mesh("dfReedHead")
    m.profile("SKULL",["BELLY","BELLY","HIDE","HIDE","HIDE","HIDE","HIDE","HIDE"],16,
              (.213,.102,.121,0,.275),(.246,.163,.155,0,.287),
              (.304,.198,.18,0,.286),(.36,.205,.179,0,.285),
              (.409,.199,.176,0,.273),(.47,.19,.156,0,.253),
              (.527,.152,.134,0,.246),(.567,.092,.085,0,.224),
              (.582,0,0,0,.22),caps="b",phase=0)
    for s in (-1,1):
        bright_eye(m,"LIDS",s,(.106,.405,.427),(.049,.058),.50,"RIDGE","DFSeaGlass")
        # A soft dark arch catches the expression even with shut eyes.
        curve(m,"SKULL","CREST",[(.061*s,.492,.39),(.084*s,.501,.375),
                                  (.105*s,.502,.363),(.127*s,.497,.35),(.155*s,.479,.333)],
              [.002,.007,.009,.006,0])
        for i in range(3):
            y = .348-i*.032
            plume(m,"SKULL","HIDE" if i==0 else "BELLY",
                  (.137*s,y,.372),(.18*s,y-.002,.349),
                  (s*(.235-.01*i),y-.022-.012*i,.31),
                  .031,.033)
        oval(m,"JAW","BELLY",(.057*s,.314,.45),(.076,.059,.067),10,6)
        for i in range(3):
            # Whisker roots move with the lip. The ends follow the
            # lighter whisker joint when Reed sniffs or turns his head.
            y = .344-.019*i
            z = .498+.004*i
            m.stem("NECK_RUFF", "DFWhisker", (.089*s,y,z),
                   ((.233+.021*i)*s, y+.047-.027*i, z-.021-.014*i),.0026,0,5)
            oval(m,"JAW","TAWNY",((.068+.011*i)*s,y-.005,z+.01),
                 (.0046,.0046,.004),5,3)
        curve(m,"JAW","CREST",[(0,.305,.507),(.019*s,.293,.511),
                                 (.048*s,.293,.51),(.066*s,.302,.514)],
              [.0045,.0044,.0037,0])
    # A blaze runs over the forehead and tapers just above the nose.
    m.profile("SKULL","BELLY",6,(.356,.012,.01,0,.46),(.398,.017,.013,0,.449),
              (.467,.033,.012,0,.412),(.528,.028,.012,0,.382),
              (.556,0,0,0,.337))
    for i in (-1,0,1):
        plume(m,"SKULL","HIDE" if i else "DFHoney",(.02*i,.54,.268),
              (.044*i,.57,.242),(.075*i-.02,.612-.018*abs(i),.217),
              .031,.031)
    return m


def reed_nose():
    m = Mesh("dfReedNose")
    # Rose pink leather and a narrow highlight on the top plane.
    m.profile("JAW",["CREST","DFRose","MEMBRANE","DFRose"],10,
              (.313,.006,.004,0,.524),(.325,.022,.013,0,.528),
              (.345,.04,.019,0,.52),(.356,.031,.014,0,.511),
              (.357,.008,.006,0,.504),caps="bt")
    m.stem("JAW","CREST",(0,.302,.509),(0,.318,.525),.004,.004,6)
    oval(m,"JAW","DFBlush",(-.009,.349,.536),(.011,.004,.004),7,4)
    return m


def reed_ears():
    m = Mesh("dfReedEars")
    # A cupped ear. Each cross-section travels along the pink hollow,
    # around the raised ivory edges and over the convex outside.
    section = [(-.99,0),(-.89,.69),(-.69,.96),(-.54,.72),(-.31,.44),
               (0,.38),(.31,.44),(.54,.72),(.69,.96),(.89,.69),(.99,0),
               (.84,-.46),(.43,-.77),(0,-.85),(-.43,-.77),(-.84,-.46)]
    levels = [(.448,.048,.051,.096,.217),(.531,.06,.057,.11,.197),
              (.615,.077,.061,.129,.171),(.73,.092,.059,.151,.134),
              (.826,.087,.054,.168,.106),(.891,.065,.043,.177,.079),
              (.932,.045,.032,.18,.059),(.96,.024,.019,.18,.046),
              (.977,0,0,.174,.034)]
    for i, s in enumerate((-1,1)):
        ear, tip = f"FAN{i}", f"EAR{i}"
        rings = [[(s*x+u*w,y,z+v*d) for u,v in section] for y,w,d,x,z in levels]
        for k, (a,b) in enumerate(zip(rings,rings[1:])):
            lower, upper = ear if k<4 else tip, ear if k<3 else tip
            for j in range(len(a)):
                mat = "HIDE"
                if 3 <= j <= 7 and 1 <= k <= 5:
                    mat = "DFBlush" if j in (3,7) or k==1 else "MEMBRANE"
                elif 2 <= j <= 9 and k < 6:
                    mat = "BELLY"
                if k >= 6:
                    mat = "CREST" if k==6 else "ONYX"
                # The hollow faces +Z. Adjacent strips share both
                # quantized points where the ear yields to a bound.
                m.poly((lower,lower,upper,upper),mat,a[j-1],a[j],b[j],b[j-1])
        for k in range(3):
            x = s*(.1+.033*k)
            plume(m,ear,"BELLY",(x,.496,.219),(x,.556,.228),
                  (x+.02*s,.633-.021*k,.206),.019,.016)
    return m


def reed_paws():
    m = Mesh("dfReedPaws")
    for i in range(4):
        s = 1 if i%2 else -1
        hind = i//2
        leg, toe = f"LEG{i}", f"FOOT{i}"
        x, z = s*(.1+.084*hind), .08-.271*hind
        if hind:
            m.profile(leg,["BELLY","TAWNY","TAWNY","HIDE","HIDE"],11,
                      (.059,.074,.111,s*.177,-.128),(.107,.098,.146,s*.18,-.142),
                      (.19,.117,.158,s*.177,-.156),(.265,.11,.131,s*.171,-.172),
                      (.318,.083,.094,s*.171,-.184),(.353,.04,.059,s*.153,-.197),caps="t")
        else:
            m.profile(leg,["BELLY","BELLY","HIDE","HIDE"],9,
                      (.065,.046,.051,x,z),(.116,.05,.052,x,z+.014),
                      (.161,.064,.062,x,z+.016),(.208,.074,.075,x,z+.029),
                      (.259,.066,.07,x,z+.026),caps="t")
        center = .144-.203*hind
        m.profile(toe,"BELLY",10,(.015,.066,.105,x,center),(.037,.081,.116,x,center),
                  (.075,.078,.105,x,center),(.116,.056,.072,x,center-.016),
                  (.131,.035,.046,x,center-.028),caps="bt")
        for j in (-1,0,1):
            oval(m,toe,"BELLY",(x+j*.042,.05,center+.09-.009*abs(j)),
                 (.034,.032,.035),7,4)
    return m


def reed_collar():
    m = Mesh("dfReedBand")
    m.profile("BODY",["DFTrim","DFRibbon","DFRibbon","DFTrim"],18,
              (.192,.176,.176,0,.16),(.202,.185,.185,0,.16),
              (.226,.203,.204,0,.156),(.252,.212,.21,0,.154),
              (.263,.213,.214,0,.152))
    # A brass leaf and its bail, on a separate pivot below the chin.
    oval(m,"BODY","DFTrim",(0,.21,.356),(.03,.029,.024),9,5)
    m.profile("SAIL0",["DFTrim","DFTrim","DFTrim"],8,(.098,0,0,0,.373),
              (.146,.052,.024,0,.382),(.172,.055,.022,0,.38),
              (.206,.009,.009,0,.362),caps="t")
    curve(m,"SAIL0","CREST",[(0,.111,.382),(.009,.148,.404),
                             (.005,.176,.402),(0,.198,.375)],[0,.005,.004,0])
    return m




def cinder_head():
    m = Mesh("dfCinderHead")
    # The eyelid line, ears and jaw hinge are also used by grown couriers.
    m.profile("SKULL",["BELLY","HIDE","HIDE","HIDE","HIDE","HIDE","RIDGE","RIDGE"],16,
              (1.062,.209,.233,0,.53), (1.116,.339,.327,0,.517),
              (1.217,.398,.362,0,.501), (1.334,.423,.387,0,.48),
              (1.456,.408,.373,0,.461), (1.562,.363,.322,0,.445),
              (1.629,.293,.247,0,.433), (1.681,.17,.154,0,.424),
              (1.691,0,0,0,.412),caps="b",phase=0)
    barrel(m,"SKULL",["HIDE","HIDE","BELLY","BELLY","BELLY"],12,
           (.682,.235,.152,1.192),(.785,.253,.154,1.195),
           (.875,.227,.137,1.21),(.979,.207,.128,1.226),
           (1.039,.155,.102,1.221),(1.057,.114,.06,1.221))
    for i, s in enumerate((-1,1)):
        # Amber eyes with a warm lower crescent, set just above the muzzle.
        bright_eye(m,"LIDS",s,(.218,1.383,.802),(.119,.148),.51,"AMBER","DFTopaz",16)
        curve(m,"SKULL","RIDGE",[(.099*s,1.548,.764),(.158*s,1.583,.716),
                                  (.249*s,1.587,.656),(.338*s,1.542,.582),
                                  (.448*s,1.499,.413)],
              [.012,.043,.053,.052,0],7)
        # A rolled edge softens the nostril.
        oval(m,"SKULL","DFHoney",(.087*s,1.294,1.018),(.039,.032,.034),8,4)
        oval(m,"SKULL","ONYX",(.087*s,1.303,1.038),(.019,.019,.02),7,4)
        for j in range(3):
            oval(m,"SKULL","CREST",((.293+.04*j)*s,1.25+.014*j,.729-.071*j),
                 (.021,.023,.024),6,3)
        for j in range(2):
            plume(m,"SKULL","RIDGE" if j==0 else "DFJade",
                  (.306*s,1.357-.074*j,.554),(.39*s,1.348-.068*j,.405),
                  ((.541-.041*j)*s,1.384-.138*j,.228),
                  .093-.022*j,.064,(s,.12,.21),7)
        # A tiny pair of teeth show when she calls.
        m.stem("SKULL","CREST",(.145*s,1.15,.931),(.133*s,1.056,.94),.027,0,7)
    barrel(m,"JAW",["BELLY","BELLY","BELLY","CREST"],11,
           (.615,.099,.065,1.114),(.705,.192,.095,1.113),
           (.851,.201,.079,1.105),(.976,.149,.064,1.114),(1.028,.103,.045,1.116))
    oval(m,"JAW","DFGum",(0,1.149,.869),(.182,.054,.165),12,5)
    oval(m,"JAW","DFRose",(0,1.155,.933),(.126,.048,.088),10,5)
    curve(m,"JAW","DFGum",[(-.21,1.179,.831),(-.15,1.145,.99),(0,1.146,1.033),
                           (.15,1.145,.99),(.21,1.179,.831)],[0,.013,.012,.013,0])
    return m


def cinder_crown():
    m = Mesh("dfCinderCrown")
    for i,s in enumerate((-1,1)):
        # Honey-gold horns have a pale core, annular ridges and a dark base.
        points = [(.22*s,1.539,.366),(.276*s,1.637,.263),(.357*s,1.763,.144),
                  (.402*s,1.864,.03),(.405*s,1.944,-.058)]
        curve(m,"SKULL",["RIDGE","CREST","CREST","DFTopaz"],points,[.121,.105,.078,.046,0],10)
        for a,b,r in zip(points[1:3],points[2:4],[.107,.08]):
            mid = along(a,unit(sub(b,a)),.026)
            m.stem("SKULL","DFTrim",a,mid,r+.007,r-.006,10)
        ear = f"FAN{i}"
        root, tip = (.347*s,1.382,.469),(.727*s,1.786,.089)
        plume(m,ear,"RIDGE",root,(.492*s,1.496,.312),tip,.143,.063,(s*.57,0,1),8)
        plume(m,ear,"MEMBRANE",(.364*s,1.407,.482),(.529*s,1.511,.348),
              (.672*s,1.698,.184),.094,.031,(s*.57,0,1),8)
        curve(m,ear,"CREST",[(.366*s,1.517,.46),(.51*s,1.634,.316),tip],[.034,.027,0],7)
    for i in range(4):
        z = .445-i*.099
        plume(m,"SKULL","AMBER" if i<2 else "SAFFRON",(0,1.616-.033*i,z),
              (0,1.718-.045*i,z-.02),(.003,1.829-.055*i,z-.125),
              .063,.056,(0,0,1),7)
    # A small gold scale on her brow.
    m.profile("SKULL",["CREST","SAFFRON"],6,(1.48,0,0,0,.838),
              (1.564,.042,.021,0,.777),(1.638,0,0,0,.685))
    return m


def cinder_sail(side):
    m = Mesh("dfCinderLeft" if side==0 else "dfCinderRight")
    s = 1 if side==1 else -1
    arm, wing = f"SAIL{side}", f"TIP{side}"
    # Use the actual quantized hinge from bellwingFold. Every vertex
    # along that edge belongs to the arm, including the edges of the
    # two adjacent membrane panels. A bank cannot split this seam.
    root = (.211*s,.896,.149)
    elbow = (869*s/1024,1503/1024,126/1024)
    first = (734*s/1024,887/1024,-591/1024)
    rim = [first,(1.191*s,.72,-.867),(1.319*s,.974,-.654),
           (1.62*s,.901,-.74),(1.636*s,1.217,-.415),(1.927*s,1.366,-.327),
           (1.634*s,1.58,-.123),(1.134*s,1.628,.051)]
    steps = [0,.27,.56,.702,.751,.855,1]
    def radial(pt, v):
        return tuple(a+v*(b-a) for a,b in zip(elbow,pt))
    def sheet(k, j, v):
        u = j/4
        a,b = rim[k:k+2]
        p = tuple(x+(y-x)*u for x,y in zip(a,b))
        # A little fullness between the ribs. The trailing edge is
        # scalloped, with a narrow, curved bar of gold on alternate bays.
        bow = sin(pi*u)
        t = v*(1-(.069 if k<5 else .012)*bow*v*v)
        x,y,z = radial(p,t)
        return (x,y,z+(.042*bow+.023)*sin(pi*v) if k or j else z)
    for k in range(len(rim)-1):
        for i,(v,w) in enumerate(zip(steps,steps[1:])):
            for j in range(4):
                mat = "MEMBRANE" if k%2 else "SAFFRON"
                if i==0: mat = "DFApricot"
                if i==3 and k<5 and k%2==0: mat = "CREST"
                if i==5: mat = "DFApricot"
                poly = (sheet(k,j,v),sheet(k,j,w),sheet(k,j+1,w),sheet(k,j+1,v))
                near = arm if k==0 and j==0 else wing
                # All the bays converge at the same elbow. Give both
                # coincident corners to the arm before reversing winding.
                bones = (arm if i==0 else near,near,wing,arm if i==0 else wing)
                if s<0: poly,bones = poly[::-1],bones[::-1]
                m.poly(bones,mat,*poly,light=11 if i==3 else 9)
    lower = (.181*s,.804,-.396)
    for i,(v,w) in enumerate(zip(steps,steps[1:])):
        def inner(t):
            return tuple(x+(y-x)*t for x,y in zip(root,lower))
        poly = (inner(v),inner(w),radial(first,w),radial(first,v))
        m.poly(arm,"CREST" if i==3 else "SAFFRON",*(poly if s==1 else poly[::-1]),light=10)
    middle = (.492*s,1.232,.164)
    curve(m,arm,"RIDGE",[root,middle,elbow],[.105,.084,.072],9)
    curve(m,arm,"DFJade",[(x,y+.044,z+.039) for x,y,z in [root,middle,elbow]],
          [.051,.045,.025],7)
    curve(m,arm,"CREST",[elbow,(.846*s,1.58,.134),(.897*s,1.705,.118)],
          [.072,.047,0],8)
    curve(m,arm,"RIDGE",[elbow,first],[.046,.018],7)
    curve(m,wing,"RIDGE",[elbow,*rim[-1:-4:-1]],[.074,.061,.052,.024],9)
    for k in [1,3,5]:
        # Raised spars give each sail a readable profile in silhouette.
        midpoint = sheet(k,0,.56)
        curve(m,wing,"CREST",[elbow,midpoint,rim[k]],[.039,.022,.009],6)
        curve(m,wing,"DFTopaz",[radial(rim[k],.966),rim[k],radial(rim[k],1.047)],
              [.013,.024,0],6)
    return m


def cinder_body():
    m = Mesh("dfCinderMantle")
    barrel(m,"BODY","HIDE",14,(-.587,.141,.122,.665),(-.434,.28,.232,.673),
           (-.296,.335,.319,.677),(-.092,.361,.351,.677),(.101,.343,.347,.708),
           (.289,.323,.329,.75),(.441,.238,.245,.822),(.489,.177,.157,.849))
    m.profile("BODY",["HIDE","HIDE","HIDE","RIDGE","HIDE"],14,
              (.732,.332,.272,0,.239),(.855,.303,.274,0,.304),
              (.988,.266,.23,0,.366),(1.098,.222,.202,0,.395),
              (1.186,.201,.162,0,.411),(1.252,.229,.192,0,.438),caps="t")
    # Overlapping throat plates roll around the breast. The keels catch
    # the light in flight, even when the front paws are drawn up.
    for k in range(5):
        y = .617+.111*k
        w = [.155,.201,.198,.184,.155][k]
        z = [.429,.497,.571,.592,.602][k]
        for j in (-1,1):
            ring = [(0,y+.119,z+.038),(.81*w*j,y+.095,z-.036),
                    (w*j,y+.021,z-.091),(.59*w*j,y-.051,z-.011),
                    (0,y-.122,z+.033)]
            m.poly("BODY","BELLY" if k%2 else "CREST",*(ring if j<0 else ring[::-1]))
    for i in range(5):
        z = .092-.126*i
        y = .996-.017*i-.011*i*i
        plume(m,"BODY","AMBER",(0,y,z),(0,y+.089,z-.044),
              (0,y+.194-.018*i,z-.157),.064,.048,n=7)
    for s in (-1,1):
        for i in range(4):
            x = [.312,.341,.343,.294][i]*s
            for k in range(2):
                y = .701+.129*k
                z = .206-.137*i+.046*k
                plume(m,"BODY","DFJade" if k==0 else "RIDGE",
                      (.87*x,y,z+.067),(x,y,z),(1.01*x,y-.064,z-.083),
                      .072,.029,(s,0,0))
    return m


def cinder_feet():
    m = Mesh("dfCinderFeet")
    for i in range(4):
        s = -1 if i%2==0 else 1
        x = s*(.219+.02*(i//2))
        z = .243-.572*(i//2)
        ankle = 1.164*x
        leg,foot = f"LEG{i}",f"FOOT{i}"
        m.profile(leg,["RIDGE","HIDE","HIDE","HIDE"],9,
                  (.332,.074,.081,ankle,z-.072),(.402,.094,.101,ankle,z-.055),
                  (.482,.114,.128,x*1.1,z),(.603,.133,.131,x,z),
                  (.692,.102,.104,.95*x,z),caps="bt")
        barrel(m,foot,"RIDGE",9,(z-.184,.062,.072,.325,ankle),
               (z-.104,.084,.091,.316,ankle),(z-.018,.118,.098,.301,ankle),
               (z+.081,.108,.083,.304,ankle),(z+.114,.082,.051,.306,ankle))
        for j in (-1,0,1):
            tip = z + .206 - .02*abs(j)
            curve(m,foot,["BELLY","CREST"],
                  [(ankle+.064*j,.312,z+.079),(ankle+.069*j,.319,z+.124),
                   (ankle+.083*j,.272,tip)],[.039,.036,0],7)
    return m


def cinder_tail():
    m = Mesh("dfCinderTail")
    spine = [(0,.67,-.443),(0,.644,-.881),(0,.75,-1.237),(0,.845,-1.56)]
    # The cross sections at adjacent pivots share exactly the same
    # vertices, so bending the tapered tail leaves a continuous skin.
    rings = []
    for k, ((_,y,z),r) in enumerate(zip(spine,[.162,.121,.083,.047])):
        rings.append([(r*cos(tau*i/10), y+r*sin(tau*i/10), z) for i in range(10)])
        if k==0: continue
        a,b = rings[-2:]
        base, tip = f"TENDRIL{k-1}", f"TENDRIL{min(2,k)}"
        for i in range(10):
            mat = "BELLY" if sin(tau*(i-.5)/10)<-.67 else "HIDE"
            m.poly((base,base,tip,tip),mat,a[i],a[i-1],b[i-1],b[i])
        plume(m,base,"AMBER",(0,y+r-.022,z+.121),(0,y+r+.046,z+.099),
              (0,y+r+.083,z-.025),.041,.036,n=6)
    # A teardrop of hot amber. Gilded ribs meet in the point.
    bone = "TENDRIL2"
    barrel(m,bone,["DFTopaz","DFLantern","DFLantern","SAFFRON","RIDGE"],10,
           (-1.921,0,0,.961),(-1.818,.07,.081,.915),
           (-1.712,.103,.128,.878),(-1.622,.092,.117,.851),
           (-1.553,.071,.082,.844),(-1.498,.051,.041,.829))
    for i in range(4):
        c,s = cos(tau*i/4), sin(tau*i/4)
        curve(m,bone,"DFTrim",[(.056*c,.835+.066*s,-1.531),(.096*c,.849+.124*s,-1.631),
                               (.106*c,.878+.131*s,-1.711),(.073*c,.92+.085*s,-1.818),
                               (0,.961,-1.921)],[.015,.012,.012,.009,0],6)
    return m


if __name__ == "__main__":
    export("DFCompanions.inc",[reed_coat(),reed_head(),reed_nose(),reed_ears(),reed_paws(),reed_collar(),
                               cinder_head(),cinder_crown(),cinder_body(),cinder_feet(),cinder_tail(),
                               cinder_sail(0),cinder_sail(1)])
