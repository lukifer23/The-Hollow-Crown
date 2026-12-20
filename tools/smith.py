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


def inlay(detail=True):
    """Bind both limbs in dark leather with gold eyes looking back at the archer."""
    m=Mesh("inlay" if detail else "roadInlay")
    for s in (-1,1):
        # A tapering wrap. Its edges follow the bend out of the grip.
        rows = (
                  (s*.154,.048,.061,0,.004),(s*.164,.054,.065,0,.009),
                  (s*.183,.054,.063,0,.016),(s*.271,.047,.069,0,.068),
                  (s*.282,.048,.067,0,.069),(s*.296,.045,.058,0,.069))
        if detail:
            m.profile("GRIP",["HIDE","GILT","ENAMEL","GILT","HIDE"],6,*rows)
        else:
            m.profile("GRIP",["GILT","ENAMEL","GILT"],5,*rows[1:-1])
        for side in (-1,1):
            # Feather eye, raised from the enamel in a fine stepped bezel.
            def face(x,y,z):
                return (x*side,y*s,z)
            for material,width,y0,y1,z,depth in (
                    ("SHINE",.046,.184,.283,-.028,-.055),
                    ("GEMSTONE",.03,.197,.261,-.049,-.064)):
                m.poly("GRIP",material,face(0,y0,z-.008),face(width,.225,z),
                       face(0,y1,z+.024),face(0,.227,depth),light=13 if side>0 else 9)
            if not detail:
                continue
            # Two facets on the narrow grain between handle and string loop.
            m.poly("GRIP","AMBER",face(0,.28,.013),face(.025,.326,.018),
                   face(.012,.382,.014),face(0,.344,.009),light=13)
            m.poly("GRIP","IVORY",face(.005,.286,.006),face(.016,.321,.009),
                   face(.004,.348,.006),light=15)
        if not detail:
            continue
        # Braid where the string hooks into the movable tip.
        joint="TIP_UP" if s>0 else "TIP_DOWN"
        m.profile(joint,["HIDE","SHINE","HIDE"],5,
                  (s*.644,.027,.039,0,-.169),(s*.652,.033,.042,0,-.174),
                  (s*.671,.033,.042,0,-.183),(s*.682,.025,.037,0,-.19))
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


def crest():
    # A flight of three kingfisher feathers pinned to the back of the case.
    m=Mesh("crest")
    for side in (-1,0,1):
        x=side*.119
        z=-.127+abs(side)*.018
        wing(m,"CASE","IVORY" if not side else "FLETCH","AMBER",
             [(0,-.187,-.111),(x*.72-.036,-.011,z),
              (x,.179-.097*abs(side),z),(x*.72+.036,-.011,z)],
             (x*.6,-.028,z),.037,2)
    return m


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


def river_knot():
    """Two streams meet at a golden eye. Only show the fine work close up."""
    m=Mesh("riverKnot")
    def at(angle,h,offset):
        u=(h-.15)/.345
        return (.023*u+(.038+.01*u+offset)*sin(angle),h,(.038-.001*u+offset)*cos(angle))
    for d, color in ((1,"GILT"),(-1,"ENAMEL")):
        for j in range(12):
            h=.169+.018*j
            a=tau*(j/12)*d
            b=tau*((j+1)/12)*d
            v=.003 if d>0 else .006
            m.poly("GRIP",color,at(a,h,v),at(a,h+.011,v),
                   at(b,h+.029,v),at(b,h+.018,v),light=13-(j%4))
    # Gadrooned ferrules and alternating rays beneath the glass prongs.
    for h,x,w in ((.155,.001,.044),(.405,.017,.051),(.493,.023,.052)):
        m.profile("GRIP",["SUN_INK","GILT"],8,(h-.013,w,w,x),
                  (h,w+.005,w+.004,x),(h+.008,w,w,x))
    for j in range(6):
        a=tau*j/6
        m.poly("GRIP","GEMSTONE" if j%2 else "SHINE",at(a,.418,.012),at(a-.44,.446,.009),
               at(a,.484,.012),at(a+.44,.446,.009),light=13)
    for j in range(7):
        a=tau*j/7
        def blade(da,h,r):
            return (.014+r*sin(a+da),h,r*.84*cos(a+da))
        m.poly("GRIP","GILT",blade(0,.51,.053),blade(-.37,.612,.072),
               blade(0,.671,.104),blade(.37,.612,.072),light=12)
        m.poly("GRIP","ENAMEL",blade(0,.557,.062),blade(-.233,.611,.079),
               blade(0,.643,.091),blade(.233,.611,.079),light=11)
    # A blue thread at the counterweight helps sell the arc in side view.
    m.profile("GRIP",["HIDE","GILT","ENAMEL","GILT"],7,
              (-.597,.043,.043),(-.568,.044,.044),(-.556,.043,.043),
              (-.511,.041,.041),(-.499,.041,.041))
    return m


def halo():
    """The upgraded staff carries an inclined sundial around the crystal."""
    m=Mesh("tidalRing")
    def point(a,r,side):
        t=cos(a)*r
        return (sin(a)*r,.571*t+side,.819*t)
    for i in range(12):
        a=tau*i/12
        b=tau*(i+1)/12
        for side in (-1,1):
            m.poly("STONE","GILT" if side==1 else "AMBER",
                   point(a,.133,0),point(a,.166,side*.017),
                   point(b,.166,side*.017),point(b,.133,0),light=12 if i%3 else 14)
            if i%3==0:
                m.poly("STONE","GLINT",point(a-.168,.161,0),point(a,.231,0),
                       point(a+.168,.161,0),point(a,.153,.02*side),light=15)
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


def maul():
    """An eight-sided bell with a hollow heart of blue sky glass.

    +Z runs up the shaft, from the rear palm through the front hand.
    The flared striking skirt lies on -Y. Facets on both flanks keep
    the bell motif visible from either side of an overhead swing.
    """
    m=Mesh("bellMaul")
    barrel(m,"GRIP",["GILT","HIDE","WRAP","GILT","ASH_GRAIN","GILT","ENAMEL"],6,
           (-.492,.095,.094,0),(-.421,.057,.057,0),(-.22,.06,.06,0),
           (.132,.063,.063,0),(.191,.078,.078,0),
           (.583,.068,.068,0),(.661,.118,.118,0),(.84,.155,.144,0))
    # The two bands taper into the bell. A bright steel shoe carries the impact.
    handle=len(m.verts)
    m.profile("GRIP",["FACE","BLUED","GILT","AMBER","ENAMEL","SUN_INK","ENAMEL","GILT","BLUED"],8,
        (-.311,.217,.246,0,.963),(-.264,.242,.277,0,.963),
        (-.204,.242,.274,0,.963),(-.163,.226,.24,0,.963),
        (-.082,.173,.219,0,.963),(.052,.181,.221,0,.963),
        (.16,.154,.174,0,.963),(.176,.207,.196,0,.963),
        (.223,.211,.198,0,.963),(.293,.144,.133,0,.963))
    # A sunk copper striking face and a little eight-pointed rose
    # on the crown. Keep the glass below the lip at the working end.
    m.profile("GRIP",["AMBER","ENAMEL"],8,(-.311,.217,.246,0,.963),
              (-.287,.147,.16,0,.963),(-.287,0,0,0,.963))
    m.profile("GRIP",["SHINE","SUN_INK"],8,
              (.293,.144,.133,0,.963),(.305,.118,.109,0,.963),(.305,0,0,0,.963))
    for i in range(8):
        a=tau*i/8
        def lobe(t,r):
            return (sin(t)*r,.308,.963+cos(t)*r)
        tip=lobe(a,.105 if i%2==0 else .081)
        bead=(0,.321,.963)
        m.poly("GRIP","GILT",lobe(a-tau/16,.049),tip,bead,light=12)
        m.poly("GRIP","SHINE",bead,tip,lobe(a+tau/16,.049),light=14)
    m.profile("GRIP","GEMSTONE",6,(.315,.049,.049,0,.963),(.336,0,0,0,.963))
    for s in (-1,1):
        def star(t,wide,high,paint):
            m.poly("GRIP",paint,(s*t,high,.964),(s*t,0,.964+wide),
                   (s*t,-high,.964),(s*t,0,.964-wide),light=14)
        star(.184,.146,.161,"GILT")
        star(.187,.101,.114,"GEMSTONE")
        star(.189,.042,.075,"WHITE")
        # A little crown of amber teeth at the lip.
        for i in (-1,0,1):
            z=.963+i*.105
            m.poly("GRIP","SHINE",(s*.211,-.167,z-.04),
                   (s*.231,-.224,z),(s*.211,-.167,z+.04),light=14)
    # Angle the head on its socket so the sole meets the floor flat
    # when the hands come down with the haft tilted forward.
    def seat(point,k):
        if k<handle:
            return point
        x,y,z,joint=point
        a=.284
        v=y+319
        u=z-986
        return x,round(v*cos(a)+u*sin(a))-319,round(u*cos(a)-v*sin(a))+986,joint
    m.verts={seat(point,k):k for point,k in m.verts.items()}
    assert(len(m.verts)==1+max(m.verts.values()))
    return m


if __name__=="__main__":
    export("arsenal.h",[f(level) for f in (sword,bow,staff) for level in (False,True)]
           +[river_knot(),halo(),inlay(),inlay(False),quiver(),crest(),shield(),backplate(),backplate(True),maul()])
