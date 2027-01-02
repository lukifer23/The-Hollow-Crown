"""Saltwake's kettle crabs. Body and pots have separate bind frames so
the spare, the one on the back and the one on the hook are the same piece."""
from math import sin, cos, tau
from organic import Mesh, barrel, bright_eye, curve, export, oval


def shell(fine):
    m = Mesh("dfTeaHouse" if fine else "dfTeaHouseSmall")
    # The bottom is open. A clay foot bears on the crab's back or on
    # the planks. Wavy slip runs between two narrow bands below the lid.
    n = 24 if fine else 12
    def band(y, r, wave=0):
        return [(r*sin(u), y + wave*cos(8*u), r*cos(u)) for u in (tau*i/n for i in range(n))]
    m.loft("KPot", ["KClay", "KBrass", "KBlue", "KEnamel", "KEnamel",
                    "KGold", "KCream", "KGlaze", "KGlaze", "KEnamel",
                    "KBlue", "KGold", "KBlue", "KInk"],
           [band(.082,.234), band(0,.245), band(.008,.293), band(.047,.306),
            band(.091,.364), band(.183,.406), band(.198,.410),
            band(.245,.413,.023), band(.321,.404), band(.395,.367),
            band(.471,.299), band(.492,.254), band(.517,.268),
            band(.54,.265), band(.539,.225)], "t")
    m.loft("KLid", ["KBrass", "KGold", "KEnamel", "KGlaze", "KBlue",
                    "KBrass", "KGold", "KSun"],
           [band(.523,.238), band(.541,.29), band(.561,.287), band(.605,.227),
            band(.638,.124), band(.647,.066), band(.699,.055),
            band(.726,.092), band(.763,.055)], "bt")
    # Overhead bail. The tackle can pick up a whole house by the two
    # brass ears on the shoulder, never by the loose lid.
    for s in (-1, 1):
        m.stem("KPot", "KBrass", (s*.225,.46,0),(s*.302,.473,0),.042,.047,7,"t")
        curve(m, "KPot", "KGold",
              [(s*.29,.47,0),(s*.304,.656,0),(s*.263,.769,0),
               (s*.16,.833,0),(0,.85,0)], [.022,.019,.017,.018,.018], 5)
    m.stem("KPot", "KBlue",(-.093,.844,0),(.093,.844,0),.031,.031,8,"bt")
    # Handle, gooseneck with rolled rim and deep throat.
    curve(m, "KPot", "KBrass",
          [(-.284,.161,0),(-.461,.144,0),(-.559,.206,0),(-.615,.33,0),
           (-.609,.445,0),(-.533,.518,0),(-.426,.501,0),(-.314,.411,0)],
          [.068,.046,.044,.049,.052,.049,.044,.061], 8 if fine else 5)
    curve(m,"KPot","KEnamel",
          [(.257,.168,0),(.413,.182,0),(.519,.281,0),
           (.557,.403,0),(.588,.48,0),(.658,.55,0)],
          [.137,.134,.106,.087,.081,.105], 10 if fine else 6)
    a,b=(.643,.535,0),(.692,.584,0)
    m.stem("KPot","KGold",a,b,.107,.125,12 if fine else 7,"b")
    m.stem("KPot","KInk",(.692,.584,0),(.695,.587,0),.087,.089,12 if fine else 7,"t")
    if fine:
        for i in range(8):
            u=tau*i/8
            def mark(v,y,r):
                return r*sin(v), y, r*cos(v)
            m.poly("KPot","KSky",mark(u,.285,.415),mark(u+.096,.332,.402),
                   mark(u,.377,.386),mark(u-.096,.332,.402),light=13)
    return m


def face(fine):
    m = Mesh("dfTeaCrab" if fine else "dfTeaCrabSmall")
    n = 12 if fine else 8
    barrel(m,"KBody",["KShadow","KRust","KRed","KRed","KCream"],n,
           (-.386,.096,.074,.241),(-.318,.206,.13,.233),
           (-.127,.311,.169,.238),(.087,.337,.17,.253),
           (.242,.288,.132,.252),(.325,.176,.088,.238))
    barrel(m,"KFace",["KRed","KOrange","KOrange","KPeach","KMilk"],n,
           (.117,.189,.106,.322),(.254,.254,.154,.321),(.326,.252,.144,.321),
           (.384,.207,.114,.306),(.435,.116,.076,.282),(.448,.068,.041,.279))
    for i,s in enumerate((-1,1)):
        # Cream pollen on either cheek, a small upturned smile.
        if fine:
            for k in range(3):
                oval(m,"KFace","KCream",(s*(.106+.035*k),.35-.019*(k%2),.421-.014*k),
                     (.015,.014,.012),6,3)
        curve(m,"KFace","KShadow",[(0,.271,.453),(.045*s,.275,.45),
              (.081*s,.294,.443),(.093*s,.31,.437)],[.01,.012,.011,.004],5)
    # Each stalk swivels at its base. The lens blinks in the socket.
    for i,s in enumerate((-1,1)):
        joint,lens="KSocket"+str(i),"KLens"+str(i)
        oval(m,joint,"KMilk",(s*.162,.625,.384),(.108,.119,.106),
             12 if fine else 7,6 if fine else 4)
        bright_eye(m,lens,s,(.169,.63,.466),(.091,.103),.087,
                   "KSea","KSky",13 if fine else 7,"KInk","KWhite")
    return m


def pincers(fine):
    m = Mesh("dfTeaPincers" if fine else "dfTeaPincersSmall")
    for i,s in enumerate((-1,1)):
        arm,hand,tip="KArm"+str(i),"KHand"+str(i),"KTip"+str(i)
        curve(m,arm,"KRust",[(.2*s,.244,.124),(.329*s,.209,.205),
              (.39*s,.226,.302),(.409*s,.287,.395)], [.067,.063,.081,.074],7 if fine else 5)
        barrel(m,hand,["KRust","KRed","KRed","KOrange"],10 if fine else 7,
               (.332,.047,.057,.266,.396*s),(.393,.104,.1,.321,.406*s),
               (.478,.13,.136,.344,.415*s),(.542,.117,.115,.338,.414*s),
               (.596,.077,.063,.318,.404*s))
        curve(m,hand,"KOrange",[(.411*s,.335,.535),(.404*s,.309,.602),
              (.396*s,.316,.674),(.358*s,.353,.723)],
              [.076,.068,.041,.004],8 if fine else 5)
        curve(m,tip,"KPeach",[(.406*s,.411,.489),(.393*s,.483,.535),
              (.384*s,.5,.611),(.354*s,.472,.683),(.34*s,.425,.719)],
              [.075,.075,.059,.037,.005],8 if fine else 5)
        if fine:
            for k in range(3):
                oval(m,hand,"KPeach",((.469+k*.021)*s,.338+.026*k,.586-.026*k),
                     (.014,.015,.015),6,3)
    return m


def legs(fine):
    # Along local Z. The pose sets the hip, knee, ankle and pointed
    # contact tip in one solve, retaining the round cross sections.
    m = Mesh("dfTeaLegs" if fine else "dfTeaLegsSmall")
    for i in range(6):
        n=7 if fine else 5
        barrel(m,"KThigh"+str(i),["KRust","KRed","KOrange"],n,
               (-.03,.056,.051,0),(.37,.069,.064,0),(.88,.047,.052,0),(1.06,.044,.04,0))
        barrel(m,"KShin"+str(i),["KPeach","KOrange","KRust"],n,
               (-.07,.042,.043,0),(.13,.054,.048,0),(.68,.034,.038,0),(1.1,.031,.028,0))
        barrel(m,"KToe"+str(i),["KRust","KShadow","KInk"],n,
               (-.07,.03,.029,0),(.26,.033,.036,.006),(.71,.018,.022,.007),(1,0,0,0))
    return m


if __name__=="__main__":
    export("DFKettles.inc",(make(fine) for fine in (False,True)
                            for make in (shell,face,pincers,legs)))
