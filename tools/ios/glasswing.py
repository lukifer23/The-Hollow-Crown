"""Hinged stained glass, tin and silk for the two kinds of patrol flyer.

The local origin is the flare, where the simulation creates a bolt. Every
wing shares a row of vertices over its hinge. Angles are set by DFGlasswing.
"""
from math import cos, sin, pi, tau
from organic import Mesh, barrel, curve, export, oval, plume


def body(kite):
    m=Mesh("dfTinLamps" if kite else "dfGlassLamps")
    # The kites have turned shells and crimped bands. The moth has a ruff,
    # a segmented abdomen and a pair of dark eye masks above the lantern.
    b="FChest"
    barrel(m,b,["FShade","FDown","FDark","FSun","FCopper","FShade"],10,
           (-.372,.079,.104,.047),(-.28,.209,.245,.076),(-.185,.238,.27,.08),
           (-.088,.221,.211,.044),(-.061,.191,.196,.033),(-.047,.154,.16,.013),
           (-.032,.101,.093,.008),caps="bt")
    barrel(m,b,["FBrass","FHoney","FSun","FCharge"],10,
           (-.085,.158,.143,0),(-.036,.153,.134,0),(-.021,.108,.106,0),
           (.003,.09,.088,0),(.032,.051,.047,0),caps="t")
    head="FHead"
    barrel(m,head,["FShade","FDark","FRuff","FDark","FMidnight","FDark"],12,
           (-.306,.139,.13,.292),(-.228,.243,.228,.298),(-.159,.265,.237,.301),
           (-.105,.271,.239,.31),(.05,.282,.236,.302),(.159,.229,.194,.298),
           (.221,.085,.089,.252),caps="bt")
    for i,s in enumerate((-1,1)):
        lens=f"FEye{i}"
        if kite:
            barrel(m,lens,["FBrass","FSun","FCopper","FEyeGlass","FShine"],9,
                   (.102,.109,.117,.305,.141*s),(.164,.112,.126,.305,.151*s),
                   (.183,.104,.114,.305,.151*s),(.191,.086,.096,.305,.151*s),
                   (.217,.063,.073,.306,.157*s),(.221,.023,.028,.319,.148*s),caps="t")
            barrel(m,head,["FBrass","FSun","FCopper"],7,
                   (-.142,.066,.059,.482,.133*s),(-.072,.095,.085,.507,.16*s),
                   (-.021,.102,.096,.517,.179*s),(.014,.013,.021,.531,.182*s),caps="b")
        else:
            oval(m,lens,"FShade",(.15*s,.31,.135),(.114,.133,.091),9,5)
            oval(m,lens,"FEyeGlass",(.162*s,.324,.181),(.085,.109,.081),9,5)
            oval(m,lens,"FMidnight",(.153*s,.323,.247),(.047,.072,.024),7,4)
            oval(m,lens,"FShine",(.132*s,.368,.261),(.027,.024,.019),6,3)
            oval(m,lens,"FAqua",(.181*s,.284,.254),(.018,.018,.018),5,3)
            for k in range(3):
                y=.16-.086*k
                plume(m,b,["FRuff","FDown","FShale"][k],(.087*s,y,-.12),(.198*s,y-.007,-.136),
                      ((.347-.024*k)*s,y-.088,-.205),.061,.049,n=5)
        shaft=f"FFeel{i}"
        curve(m,shaft,"FBrass" if kite else "FVelvet",
              [(.109*s,.458,-.073),(.146*s,.593,-.094),(.248*s,.726,-.127),
               (.369*s,.807,-.192)], [.037,.031,.023,.018],5)
        oval(m,shaft,"FHoney",(.371*s,.806,-.196),(.048,.059,.051),7,4)
    plume(m,head,"FSun" if kite else "FDown",(-.038,.211,.195),(0,.178,.23),(.038,.211,.195),
          .024,.021,n=5)
    return m


def abdomen(kite):
    m=Mesh("dfTinWeights" if kite else "dfGlassLegs")
    for i,(y,w,z) in enumerate(((-.124,.161,-.204),(-.262,.152,-.224),
                                  (-.396,.127,-.257),(-.502,.091,-.289))):
        b="FPod" if i<2 else "FFan"
        mid="FCopper" if kite else ("FBlush" if i%2 else "FVelvet")
        m.profile(b,["FDark",mid,"FBrass" if kite else "FDown","FShade"],10,
                  (y-w*.84,w*.52,w*.51,0,z-.021),(y-w*.52,w*.88,w*.96,0,z),
                  (y+.033,w,w,0,z),(y+.065,w*.97,w*.98,0,z),(y+w*.84,w*.56,w*.6,0,z+.016),
                  caps="bt")
    if kite:
        # A bell under the case and a brass key visible from behind.
        m.profile("FFan",["FCopper","FSun","FBrass","FShade"],9,
                  (-.685,.119,.113,0,-.314),(-.646,.118,.114,0,-.31),
                  (-.592,.074,.072,0,-.305),(-.537,.068,.064,0,-.299),(-.486,.028,.027,0,-.279),
                  caps="t")
        oval(m,"FFan","FBrass",(0,-.674,-.315),(.045,.05,.042),6,3)
        barrel(m,"FChest",["FSun","FCopper"],8,
               (-.512,.042,.042,.127),(-.446,.044,.044,.127),(-.245,.051,.051,.127))
        for i,s in enumerate((-1,1)):
            pts=[(s*(.085+.082*cos(j*tau/10)),.127+.094*sin(j*tau/10),-.49) for j in range(11)]
            curve(m,"FKey","FBrass",pts,[.021]*11,5)
            oval(m,"FChest","FCopper",(s*.206,.128,-.222),(.079,.089,.084),7,4)
    else:
        # Three tucked pairs, each with a separate moving hook.
        oval(m,"FFan","FAqua",(0,-.565,-.318),(.046,.076,.051),7,4)
        for i,s in enumerate((-1,1)):
            for j in range(3):
                n=j*2+i
                y=.091-.063*j
                z=-.054-.101*j
                knee=(s*(.269+.024*j), y-.114, z+.179)
                curve(m,f"FLeg{n}","FShade",[(s*.14,y,z),(s*.247,y-.021,z+.048),knee],
                      [.04,.039,.026],5)
                curve(m,f"FHook{n}","FVelvet",[knee,(knee[0],y-.164,z+.229),(s*.193,y-.261,z+.237),
                       (s*.162,y-.282,z+.201)],[.029,.022,.013,.003],5)
    markings(m,kite)
    return m


# Span, lower and upper contours, and the sweep behind the chest.
# The wrist stations, .708 and .55, are also the pivots in the rig.
MOTH = (
    ((.109,.031,.187,-.184),(.246,.005,.41,-.138),(.413,-.062,.584,-.083),
     (.573,-.117,.682,-.038),(.708,-.146,.728,0),(.854,-.168,.768,.024),
     (1.001,-.096,.808,.034),(1.098,-.027,.817,.025),(1.196,.116,.818,-.008),
     (1.249,.169,.796,-.018),(1.334,.382,.77,-.054),
     (1.394,.565,.732,-.091),(1.404,.661,.689,-.111)),
    ((.088,-.031,.113,-.201),(.242,-.227,.138,-.227),(.37,-.309,.116,-.239),
     (.464,-.418,.056,-.256),(.55,-.468,.013,-.282),(.626,-.615,-.014,-.31),
     (.725,-.83,-.092,-.336),(.789,-.869,-.137,-.349),(.837,-.734,-.178,-.372),
     (.908,-.572,-.24,-.378),(.961,-.417,-.324,-.392),(.972,-.386,-.36,-.393)))
TIN = (
    ((.109,.031,.187,-.184),(.342,-.038,.391,-.116),(.53,-.085,.584,-.048),
     (.708,-.141,.648,0),(.837,-.182,.704,-.009),(1.111,.136,.752,-.055),
     (1.325,.667,.782,-.091),(1.344,.765,.786,-.098)),
    ((.088,-.031,.113,-.201),(.311,-.267,.111,-.227),(.55,-.454,.037,-.282),
     (.753,-.696,-.126,-.338),(.796,-.786,-.164,-.347),
     (.895,-.447,-.26,-.381),(.935,-.312,-.299,-.407)))


def canopy(kite):
    m=Mesh("dfTinSails" if kite else "dfGlassSails")
    for i,s in enumerate((-1,1)):
        for lower,rows in enumerate(TIN if kite else MOTH):
            near,far=(("FCape","FHeel") if lower else ("FWing","FWrist"))
            cut=.55 if lower else .708
            colors=("FBorder","FFringe","FSilk","FAqua","FSilk","FVelvet","FBorder")
            levels=(0,.054,.123,.276,.563,.776,.937,1)
            def knot(row,v):
                x,b,t,z=row
                bone=(near if x<=cut else far)+str(i)
                dome=.031*sin(pi*v)*min(1,8*abs(x-cut))
                return bone,(s*x,b+(t-b)*v,z+dome)
            for k,(a,b) in enumerate(zip(rows,rows[1:])):
                for j,(v,w) in enumerate(zip(levels,levels[1:])):
                    bones,points=zip(knot(a,v),knot(b,v),knot(b,w),knot(a,w))
                    if s<0:
                        bones,points=bones[::-1],points[::-1]
                    color=colors[j]
                    if j==1 and k%3==1:
                        color="FSun"
                    if j in (2,3,4,5):
                        if kite:
                            color=("FCrest" if j>=4 else "FSilk") if b[0]>.708 else (
                                "FBlush" if j==3 else "FCopper" if j==2 else "FVelvet")
                            if lower and j==3:
                                color="FSun"
                        else:
                            if j==5:
                                color="FCrest" if k>1 else "FBlush"
                            if j==3 and k<4:
                                color="FBlush"
                            if j==4 and k in (2,3,4):
                                color="FVelvet"
                            if lower and j in (3,4):
                                color=("FAqua","FSilk")[j-3]
                            if k>=len(rows)-3 and j in (3,4):
                                color="FShale"
                    m.poly(bones,color,*points,light=10+(k+j)%3)
            # Spar running around the glass. The two parts meet directly
            # above the folding joint. The lower wing folds independently.
            split=next(q for q,r in enumerate(rows) if r[0]==cut)
            for v in (0,1):
                for which,span in [(near,rows[:split+1]),(far,rows[split:])]:
                    pts=[knot(row,v)[1] for row in span]
                    paint="FBrass" if kite else "FBorder"
                    curve(m,which+str(i),paint,pts,[.019 if v else .014]*len(pts),3)
            # The hinge and the fan of panes remain readable from behind.
            for k in ([2,4] if kite else [2,4,6,9]):
                if k>=len(rows)-1:
                    continue
                row=rows[k]
                bone,pivot=knot(row,0)
                stem=[knot(row,h)[1] for h in (0,.27,.57,1)]
                curve(m,bone,"FBorder",stem,[.011,.009,.008,.012],3)
    return m


def markings(m,kite):
    # Put the identifying marks in the base mesh, including the back.
    # Keep them on one side of the joint and follow the bowed pane.
    for i,s in enumerate((-1,1)):
        b=f"FWrist{i}"
        for d in (-1,1):
            def at(u,v,lift):
                x=.986+u
                y=.389+v
                rows=(TIN if kite else MOTH)[0]
                for a,c in zip(rows,rows[1:]):
                    if a[0]<=x<=c[0]:
                        t=(x-a[0])/(c[0]-a[0])
                        lo,hi,z=[a[j]+t*(c[j]-a[j]) for j in range(1,4)]
                        assert lo<y<hi and x>.708
                        z+=.031*sin(pi*(y-lo)/(hi-lo))
                        return s*x,y,z+d*lift
                raise AssertionError(x)
            if kite:
                # A brass star with a lit centre in a dark enamel diamond.
                def lozenge(r,h):
                    return [at(r*.155*cos(tau*j/4),r*.207*sin(tau*j/4),h) for j in range(4)]
                m.loft(b,["FBorder","FSun","FDark"],
                       [lozenge(1.1,.012),lozenge(.98,.016),lozenge(.87,.020),
                        lozenge(.75,.023)],"t")
                for j in range(4):
                    a=tau*j/4
                    x=.108*cos(a)
                    y=.144*sin(a)
                    m.poly(b,"FHoney",at(x,y,.031),at(-.23*y,.32*x,.031),at(0,0,.034),
                           at(.23*y,-.32*x,.031),light=12)
                m.poly(b,"FShine",*lozenge(.244,.037),light=14)
            else:
                # A peacock marking with a swept tip. The dark pupil is
                # offset, leaving a crescent of blue on the trailing side.
                def drop(r,h,dx=0,dy=0):
                    pts=[]
                    for j in range(11):
                        a=tau*j/11
                        x,y=cos(a),sin(a)
                        pts.append(at(dx+r*(.151*x*(1-.32*y)+.067*y),dy+.194*r*y,h))
                    return pts
                m.loft(b,["FBorder","FHoney","FAqua","FMidnight"],
                       [drop(1.13,.016),drop(.946,.021),drop(.819,.026),
                        drop(.603,.032,.014,.028),drop(.416,.038,.017,.024)],"t")
                def fleck(x,y,r,paint):
                    pts=[at(x+r*cos(tau*j/6),y+1.28*r*sin(tau*j/6),.046) for j in range(6)]
                    m.poly(b,paint,*pts,light=12)
                fleck(.056,.094,.034,"FShine")
                fleck(-.022,-.023,.018,"FBlush")
                # A second small marking on the lower fan.
                def scale(r,z):
                    return [((.744+.092*r*cos(tau*j/8))*s,-.359+.176*r*sin(tau*j/8),
                             -.328-.034*r*cos(tau*j/8)+d*z) for j in range(8)]
                m.loft(f"FHeel{i}",["FBorder","FBlush","FVelvet"],
                       [scale(1,.025),scale(.8,.029),scale(.57,.034),scale(.21,.038)],"t")


def brocade(kite):
    m=Mesh("dfTinRosettes" if kite else "dfGlassScales")
    for i,s in enumerate((-1,1)):
        if not kite:
            for d in (-1,1):
                for j in range(5):
                    x=1.207-.085*j
                    y=.618+.08*sin(pi*j/5)
                    z=.02-.19*(x-1.05)+d*.044
                    m.poly(f"FWrist{i}","FShine",((x-.021)*s,y,z),(x*s,y+.027,z),
                           ((x+.024)*s,y,z),(x*s,y-.027,z),light=12)
        # Fanned cheek scales or rivets above the face.
        for j in range(4):
            if kite:
                x=s*(.162+.012*j)
                oval(m,"FHead","FSun",(x,.42-.064*j,.089),(.032,.027,.021),6,3)
            else:
                x=s*(.162+.012*j)
                plume(m,"FHead","FVelvet" if j%2 else "FRuff",
                      (x,.46-.043*j,-.107),(x*1.3,.522-.052*j,-.139),
                      (x*1.74,.578-.06*j,-.206),.038,.024)
                # Curved tufts that wrap around the cheeks.
                plume(m,"FHead","FShale" if j%2 else "FDown",
                      (.177*s,.409-.05*j,.048),(.241*s,.371-.052*j,.083),
                      ((.354-.023*j)*s,.338-.06*j,.049),.038,.026)
        if not kite:
            for j in range(6):
                # Set the barbs into the shaft at its two outer spans.
                u=(j%3+.6)/3
                x,y,z=[(.146+.102*u,.593+.133*u,-.094-.033*u),
                       (.248+.121*u,.726+.081*u,-.127-.065*u)][j//3]
                plume(m,f"FFeel{i}","FHoney" if j%2 else "FDown",(x*s,y,z),
                      ((x-.012)*s,y+.058,z-.006),((x-.058+.01*j)*s,y+.102-.004*j,z-.022),
                      .018,.015,n=4)
            # The back, visible when the moth wheels away.
            for j in range(3):
                y=.187-.062*j
                plume(m,"FChest",["FDown","FVelvet","FShale"][j],
                      (.088*s,y,-.247),(.112*s,y-.04,-.307),
                      (.047*s,y-.142,-.39),.058,.03)
            plume(m,"FHead","FShale",(.011*s,.478,-.18),(.068*s,.436,-.231),
                  (.043*s,.345,-.298),.032,.031)
    return m


def pennants():
    m=Mesh("dfTinPennants")
    for i,s in enumerate((-1,1)):
        left=right=None
        for j in range(6):
            x=.769*s
            y=-.641-.109*j
            z=-.347-.083*j
            w=.047+.017*j/5
            b=f"FRibbon{i*6+j}"
            a,c=(x-w,y,z),(x+w,y,z)
            if j:
                knots=(previous,previous,b,b)
                m.poly(knots,"FSilk" if j%2 else "FSun",left,right,c,a,light=11)
            previous,left,right=b,a,c
        m.poly((b,b,f"FFlag{i}"),"FBrass",a,c,(x,y-.136,z-.075),light=13)
    return m

if __name__=="__main__":
    parts=[make(kite) for kite in (False,True) for make in (body,abdomen,canopy,brocade)]
    parts.append(pennants())
    for m in parts:
        assert len(m.verts)<=1024 and len(m.faces)<=4096, m.name
    export("DFGlasswing.inc",parts)
