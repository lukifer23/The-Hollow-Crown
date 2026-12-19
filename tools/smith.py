"""Sunsteel, ash, river glass and Fen's folding shield. All grips are at the origin."""
from math import sin, cos, tau
from sculpt import Mesh, barrel, export


def wing(m, bone, mark, edge, points, tip, width, axis=1):
    """A folded edge along a painted wing, ridge line raised off the plane."""
    for side in (-1, 1):
        front = list(tip)
        front[axis] += width*side
        for i,b in enumerate(points):
            m.poly(bone,mark if i%2 else edge,points[i-1],b,front,
                   light=13 if i%2 else 8)


def sword(awakened):
    m = Mesh("noonEdge" if awakened else "morningEdge")
    # Leather lacing and the little sun at the heel.
    barrel(m,"GRIP",["GILT","AMBER","SUN_INK","HIDE","AMBER","GILT"],6,
           (-.246,.018,.018,0),(-.204,.068,.068,0),(-.163,.039,.039,0),
           (-.128,.035,.035,0),(.096,.035,.035,0),(.12,.074,.055,0),(.188,.086,.046,0))
    for z in (-.116,-.072,.062):
        m.stem("GRIP","WRAP",(0,0,z),(0,0,z+.016),.038,.038,6)
    # Blade flares into a leaf, a dark line under the catching edge.
    sections=[(.16,.08,.036),(.276,.093,.033),(.408,.067,.031),
              (.95,.082,.027),(1.073,.068,.022),(1.293,0,0)]
    rings=[]
    for z,x,y in sections:
        rings.append([(0,y,z),(.786*x,.41*y,z),(x,0,z),(.786*x,-.41*y,z),
                      (0,-y,z),(-.786*x,-.41*y,z),(-x,0,z),(-.786*x,.41*y,z)])
    metals = ("FACE","WHITE","SHINE","BLUED","FACE","WHITE","SHINE","BLUED")
    for a,b in zip(rings,rings[1:]):
        for j,tint in enumerate(metals):
            k=(j+1)%8
            m.poly("GRIP",tint,a[j],a[k],b[k],b[j],light=11)
    for s in (-1,1):
        # One wing of the crossguard, swept away from the wrist.
        wing(m,"GRIP","GILT","AMBER",
             [(s*x,0,z) for x,z in ((.018,.101),(.21,.126),(.302,.251),(.179,.196),
                                    (.113,.22),(.036,.29))],
             (.135*s,0,.16),.058)
        wing(m,"GRIP","GEMSTONE","GLINT",
             [(0,s*.056,.08),(.092,s*.056,.173),(0,s*.049,.311),(-.092,s*.056,.173)],
             (0,s*.069,.164),.025)
        if awakened:
            wing(m,"GRIP","GLINT","GILT",
                 [(s*x,0,z) for x,z in ((.14,.173),(.215,.313),(.128,.265),(.065,.426),(.058,.202))],
                 (.112*s,0,.241),.03)
            for k in range(3):
                z=.391+.135*k
                y=(.039-.002*k)*s
                m.poly("GRIP","GLINT",(0,y,z-.065),(.039,y*.818,z),
                       (0,y,z+.065),(-.039,y*.818,z),light=13)
    return m


def bow(proud):
    m=Mesh("rowanBow" if proud else "ashBow")
    m.profile("GRIP",["GILT","HIDE","GILT"],6,
              (-.151,.046,.056),(-.087,.042,.041),(.087,.042,.041),(.151,.046,.056))
    for s in (-1,1):
        arm = "TIP_UP" if s>0 else "TIP_DOWN"
        # The belly curves away from the hand, tips hook towards the sky.
        loops = [(.142,.045,.055,0),(.269,.041,.056,.068),(.391,.034,.05,.063),
                 (.515,.03,.039,-.04),(.633,.023,.034,-.165),(.682,.022,.032,-.19),
                 (.741,.016,.017,-.137),(.785,0,0,-.122)]
        for i,(a,b) in enumerate(zip(loops,loops[1:])):
            def corners(row):
                y,w,d,z=row
                return [(w*cos(tau*j/5),y*s,z+d*sin(tau*j/5)) for j in range(5)]
            x,y=corners(a),corners(b)
            base = "GRIP" if i<3 else arm
            tip = "GRIP" if i<2 else arm
            for j in range(5):
                paint = ("AMBER","ASH_GRAIN","ASH_GRAIN","HIDE","GILT","GILT","SHINE")[i]
                if j==0 and i<4:
                    paint = "GEMSTONE" if proud else "AMBER"
                m.poly((base,base,tip,tip),paint,x[j-1],x[j],y[j],y[j-1],light=(14,9,7,5,11)[j])
        wing(m,"GRIP","GILT","AMBER",
             [(0,s*y,z) for y,z in ((.125,.015),(.17,.119),(.331,.14),(.227,.047))],
             (0,s*.216,.089),.069,0)
        if proud:
            wing(m,"GRIP","GEMSTONE","GLINT",
                 [(0,s*y,z) for y,z in ((.15,.078),(.26,.184),(.469,.136),(.273,.077))],
                 (0,s*.294,.133),.05,0)
    return m


def feather(m,bone,x,y,z,tint):
    for axis in (2,):
        for s in (-1,1):
            points=[]
            for d,h in ((0,0),(.043,.086),(.05,.166),(.017,.134),(0,.147)):
                point=[x,y+h,z]
                point[axis]+=d*s
                points.append(point)
            m.poly(bone,tint,*points,light=12)


def quiver():
    m=Mesh("quiver")
    m.profile("CASE",["AMBER","HIDE","GILT","SUN_INK"],6,
              (-.386,.077,.074),(-.316,.103,.083),
              (.202,.117,.104),(.261,.128,.107),(.25,0,0),caps="b")
    for k in range(3):
        x,z,h=(.053 if k>1 else -.053),(.048 if k%2 else -.048),.33+.053*k
        m.stem("CASE","ASH_GRAIN",(x,.246,z),(x,h+.163,z),.016,.013,3)
        feather(m,"CASE",x,h,z,"FLETCH" if k%2 else "IVORY")
    return m


def staff(wake):
    m=Mesh("floodStaff" if wake else "rillStaff")
    m.profile("GRIP",["GILT","AMBER","ASH_GRAIN","AMBER","WRAP","AMBER","ASH_GRAIN","HIDE",
                       "AMBER","GILT","SUN_INK"],7,
              (-.762,.003,.003),(-.673,.057,.057),(-.59,.038,.038),
              (-.167,.037,.037),(-.122,.047,.047),(.102,.041,.041),(.15,.038,.038),
              (.495,.048,.037,.023),(.626,.068,.057,.015),(.684,.106,.073),
              (.741,.082,.062),(.794,.04,.04))
    for s in (-1,1):
        wing(m,"GRIP","GILT","AMBER",
             [(s*x,y,0) for x,y in ((.01,.603),(.131,.739),(.241,.987),(.176,1.137),
                                    (.155,.971),(.087,.807),(.043,.785))],
             (s*.139,.834,0),.067,2)
        if wake:
            wing(m,"GRIP","GEMSTONE","GLINT",
                 [(s*x,y,0) for x,y in ((.085,.73),(.214,.785),(.34,1.045),(.217,.952),(.132,.81))],
                 (s*.221,.864,0),.055,2)
    m.profile("STONE",["GEMSTONE","WATER","GLINT"],6,
              (-.165,0,0),(-.01,.109,.109),(.061,.093,.093),(.258,0,0))
    return m


def shield():
    m=Mesh("sunGuard")
    barrel(m,"BUCKLER",["HIDE","GILT","ENAMEL"],10,
           (.048,.341,.341,0),(.106,.454,.454,0),(.145,.383,.383,0),
           (.199,.142,.142,0),caps="b")
    for i in range(8):
        a=i*tau/8
        def ray(v,r,z):
            return r*cos(a+v),r*sin(a+v),z
        m.poly("BUCKLER","GILT",ray(-.316,.116,.21),ray(0,.33 if i%2==0 else .248,.17),
               ray(.316,.116,.21),light=13)
    barrel(m,"BUCKLER",["GILT","GEMSTONE","GLINT"],6,
           (.191,.166,.166,0),(.226,.106,.106,0),
           (.282,.068,.068,0),(.314,0,0,0),caps="")
    return m


def backplate(low=False):
    m=Mesh("sunDiskRoad" if low else "sunDiskBack")
    if low:
        for k in range(10):
            a=tau*k/10
            def v(da,r):
                return (r*cos(a+da),r*sin(a+da),.036)
            m.poly("BUCKLER","GILT",v(0,.31),v(.628,.31),v(.628,.276),v(0,.276),light=11)
            m.poly("BUCKLER","ENAMEL",v(-.276,.211),v(0,.294),v(.276,.211),
                   v(0,.123),light=11)
        return m
    # Matching inlaid hoops inside the ten-sided sun shield.
    for r in (.303,.141):
        barrel(m,"BUCKLER","GILT",10,(.047,r+.015,r+.015,0),
               (.034,r,r,0),(.047,r-.016,r-.016,0),caps='')
    for k in range(10):
        a=tau*k/10
        x,y=cos(a)*.302,sin(a)*.302
        barrel(m,"BUCKLER","GILT",5,(.024,.01,.01,y,x),
               (.041,.026,.026,y,x),caps="b")
        def v(da,r):
            return (r*cos(a+da),r*sin(a+da),.045)
        m.poly("BUCKLER","ENAMEL",v(-.269,.23),v(0,.29),v(.269,.23),v(0,.162),light=10-k%4)
        m.poly("BUCKLER","IVORY",v(-.074,.244),v(0,.286),v(.074,.244),v(0,.189),light=12)
    m.stem("BUCKLER","HIDE",(0,-.123,0),(0,.123,0),.036,.036,8,"bt")
    for s in (-1,1):
        m.stem("BUCKLER","WRAP",(0,.109*s,.004),(0,.122*s,.063),.033,.043,6,"b")
    return m


if __name__=="__main__":
    export("arsenal.h",[f(level) for f in (sword,bow,staff) for level in (False,True)]
           +[quiver(),shield(),backplate(),backplate(True)])
