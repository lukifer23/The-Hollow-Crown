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


def sword(awakened, field=False):
    m = Mesh(("noonEdge" if awakened else "morningEdge")+("Field" if field else ""))
    # Leather lacing and the little sun at the heel.
    barrel(m,"GRIP",["GILT","AMBER","SUN_INK","HIDE","AMBER","GILT"],5,
           (-.246,.018,.018,0),(-.204,.068,.068,0),(-.163,.039,.039,0),
           (-.128,.035,.035,0),(.096,.035,.035,0),(.12,.074,.055,0),(.188,.086,.046,0))
    # Exposed heel wrap. The rest is inside the closed fingers.
    barrel(m,"GRIP","WRAP",5,(-.126,.037,.037,0),(-.101,.037,.037,0),caps="")
    # A dark fuller running down both faces, ending in the point of
    # a brass sunrise. Cut the facets into the cross section itself.
    sections=[(.16,.079,.038),(.327,.101,.036),(.474,.073,.03),
              (.964,.086,.026),(1.074,.068,.021),(1.293,0,0)]
    metals=("ENAMEL" if awakened else "BLUED","SHINE","FACE","WHITE",
            "SHINE","BLUED","WHITE","ENAMEL")
    half=((0,.654),(.171,.823),(.254,.981),(.757,.462),(1,0),
          (.757,-.462),(.254,-.981),(.171,-.823))
    if field:
        # At an arm's length on screen the groove and its highlights
        # share one pixel. Preserve both edge colours and the silhouette.
        half=((0,.81),(.74,.46),(1,0),(.74,-.46))
        metals=("ENAMEL" if awakened else "BLUED","WHITE","SHINE","FACE")
    rings=[[(s*u*w,s*v*h,z) for s in (-1,1) for u,v in half] for z,w,h in sections]
    for a,b in zip(rings,rings[1:]):
        for j,tint in enumerate(metals*2):
            k=(j+1)%len(a)
            m.poly("GRIP",tint,a[j],a[k],b[k],b[j],light=11)

    def facet(s,ink,y,coords,bright=11):
        m.poly("GRIP",ink,*[(u,s*y,z) for u,z in coords],light=bright)

    for s in (-1,1):
        # Swept brass quillons, blue inlay on the bevel and a pair of
        # ivory swallow tips behind the sun. The noon blade spreads out.
        width=.314 if awakened else .276
        wing(m,"GRIP","GILT","AMBER",
             [(s*x,0,z) for x,z in ((.017,.076),(.177,.118),(width,.286),(.181,.218),
                                    (.112,.249),(.034,.31))], (.145*s,0,.162),.069)
        wing(m,"GRIP","WHITE" if awakened else "SHINE","GILT",
             [(s*x,0,z) for x,z in ((.047,.143),(.135,.25),(.234,.326 if awakened else .242),
                                    (.151,.171))],(.113*s,0,.204),.051)
        for face in (() if field else (-1,1)):
            wing(m,"GRIP","WATER" if awakened else "ENAMEL","BLUED",
                 [(s*x,.052*face,z) for x,z in ((.094,.124),(.183,.16),(.227,.216),(.141,.18))],
                 (s*.17,.055*face,.16),.018)
        # The center stone has a gold seat and its own four-point glint.
        facet(s,"SUN_INK",.079,[(0,.067),(.13,.168),(0,.355),(-.13,.168)])
        facet(s,"GILT",.082,[(0,.077),(.121,.171),(0,.339),(-.121,.171)])
        # Subdivide each facet around the four rays. The enamel and
        # star share vertices, including in grazing views of the grip.
        pole=(0,s*.117,.176)
        corners=[(0,s*.085,.094),(.095,s*.085,.176),
                 (0,s*.085,.302),(-.095,s*.085,.176)]
        def between(a,b,u):
            return tuple(x+(y-x)*u for x,y in zip(a,b))
        for i,b in enumerate(corners):
            a=corners[i-1]
            if field:
                m.poly("GRIP","GEMSTONE" if i%2 else "GLINT",a,b,pole,light=12)
                continue
            pa=between(pole,a,.62)
            pb=between(pole,b,.62)
            notch=between(pole,between(a,b,.5),.271)
            m.poly("GRIP","GLINT",pole,pa,notch,pb,light=14)
            colour="GEMSTONE" if i%2 else "ENAMEL"
            m.poly("GRIP",colour,pa,a,notch,light=13)
            m.poly("GRIP",colour,a,b,notch,light=11 if i<2 else 14)
            m.poly("GRIP",colour,notch,b,pb,light=13)
        # A longitudinal kite set in the fuller. Keep it bold enough to
        # survive the 320-wide internal render.
        h=.041
        facet(s,"GILT",h,[(0,.306),(.043,.398),(0,.527),(-.043,.398)])
        facet(s,"ENAMEL",h+.004,[(0,.334),(.027,.401),(0,.476),(-.027,.401)])
        if awakened:
            wing(m,"GRIP","GLINT","GILT",
                 [(s*x,0,z) for x,z in ((.14,.185),(.209,.357),(.138,.291),(.073,.467),(.058,.202))],
                 (.112*s,0,.241),.042)
            for k in range(3):
                z=.579+.129*k
                h=.035-.002*k
                facet(s,"GILT",h,[(-.04,z+.058),(0,z-.043),(.04,z+.058),(0,z+.019)],13)
                facet(s,"WATER",h+.004,[(-.017,z+.041),(0,z-.008),(.017,z+.041),(0,z+.068)],14)
    return m


def bow(proud,hop=False):
    m=Mesh("hopBow" if hop else "rowanBow" if proud else "ashBow")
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
                if hop: # Chalk squares, one after another, all the way to the end
                    paint = ("IVORY","FLETCH","IVORY","GEMSTONE","IVORY","AMBER","IVORY")[i]
                if j==0 and i<4 and not hop:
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
                # Fan from the rim to the raised peak. Starting on the
                # centerline puts one triangle of each half inside the other.
                m.poly("GRIP",material,face(width,.225,z),face(0,y1,z+.024),
                       face(0,.227,depth),face(0,y0,z-.008),light=13 if side>0 else 9)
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
        # A low pyramidal stud has the same screen footprint as the
        # previous capped barrel. Its open face sits inside the shield.
        barrel(m,"BUCKLER","GILT",4,(.021,0,0,y,x),
               (.045,.028,.028,y,x),caps="")
        def v(da,r):
            return (r*cos(a+da),r*sin(a+da),.045)
        m.poly("BUCKLER","ENAMEL",v(-.269,.23),v(0,.29),v(.269,.23),v(0,.162),light=10-k%4)
        m.poly("BUCKLER","IVORY",v(-.074,.244),v(0,.286),v(.074,.244),v(0,.189),light=12)
    m.stem("BUCKLER","HIDE",(0,-.123,0),(0,.123,0),.036,.036,5)
    for s in (-1,1):
        m.stem("BUCKLER","WRAP",(0,.109*s,.004),(0,.122*s,.063),.033,.043,4)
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


def bodkin():
    """Dame Pipkin's sword. A long thin point, and a cup to hide a small fist in."""
    m=Mesh("bodkin")
    barrel(m,"GRIP",["GILT","SUN_INK","GILT"],6,
           (-.262,.012,.012,0),(-.226,.05,.05,0),(-.182,.034,.034,0),(-.16,.03,.03,0))
    barrel(m,"GRIP","WRAP",6,(-.16,.031,.031,0),(-.03,.036,.036,0),(.1,.03,.03,0),caps="")
    # A round cup with eight petals, open towards the hand
    barrel(m,"GRIP",["GILT","SHINE","GILT","AMBER"],10,
           (.085,.152,.152,0),(.118,.14,.14,0),(.158,.1,.1,0),(.186,.05,.05,0),(.21,.03,.03,0),caps="")
    barrel(m,"GRIP","AMBER",10,(.186,.05,.05,0),(.15,.092,.092,0),(.085,.146,.146,0),caps="")
    for j in range(8):
        a=tau*j/8
        def petal(t,r,z):
            return (r*cos(a+t),r*sin(a+t),z)
        m.poly("GRIP","GEMSTONE" if j%2 else "IVORY",petal(-.2,.137,.128),petal(0,.158,.112),petal(.2,.137,.128),petal(0,.092,.171),light=14)
    # The bow over the knuckles, and two crossed quillons
    loop=[(0,.13,.1),(0,.158,.03),(0,.15,-.08),(0,.1,-.17),(0,.035,-.205)]
    for a,b in zip(loop,loop[1:]):
        m.stem("GRIP","GILT",a,b,.013,.013,4)
    for s in (-1,1):
        m.stem("GRIP","GILT",(0,0,.15),(s*.2,0,.165),.017,.012,5)
        m.stem("GRIP","GEMSTONE",(s*.2,0,.165),(s*.232,0,.168),.026,.004,5)
    # Three faces to the blade, so there's always one catching the light
    rings=[]
    for z,r in ((.2,.031),(.42,.027),(.95,.02),(1.36,.013),(1.55,0)):
        rings.append([(r*cos(tau*(j+.25)/3),r*1.25*sin(tau*(j+.25)/3),z) for j in range(3)])
    for a,b in zip(rings,rings[1:]):
        for j,ink in enumerate(("WHITE","SHINE","FACE")):
            m.poly("GRIP",ink,a[j-1],a[j],b[j],b[j-1],light=(15,12,9)[j])
    # A ribbon on the pommel. She won it.
    for s in (-1,1):
        m.poly("GRIP","FLETCH",(0,-.02,-.235),(s*.05,-.13,-.262),(s*.085,-.2,-.24),(s*.022,-.12,-.225),light=12)
    return m


def longwatch():
    """Longwatch. As tall as whoever carries it, and it stood by itself for a very long time."""
    m=Mesh("longwatch")
    # Room for two hands. The pommel is a small closed lantern.
    barrel(m,"GRIP",["BLUED","GILT","BLUED"],6,
           (-.39,.016,.016,0),(-.365,.05,.05,0),(-.32,.05,.05,0),(-.295,.03,.03,0))
    for j in range(3):
        a=tau*j/3
        m.stem("GRIP","GILT",(.056*cos(a),.056*sin(a),-.375),(.056*cos(a),.056*sin(a),-.31),.009,.009,4)
    barrel(m,"GRIP","HIDE",6,(-.295,.031,.031,0),(-.09,.037,.037,0),(.1,.033,.033,0),caps="")
    for z in (-.2,-.08,.04):
        barrel(m,"GRIP","GILT",6,(z-.008,.039,.039,0),(z+.008,.039,.039,0),caps="")
    # A straight guard, wide enough to stand behind, with its ends turned up
    for s in (-1,1):
        m.stem("GRIP","BLUED",(0,0,.13),(s*.27,0,.13),.036,.026,5)
        m.stem("GRIP","GILT",(s*.27,0,.13),(s*.31,0,.2),.03,.014,5)
    barrel(m,"GRIP",["GILT","BLUED"],6,(.09,.06,.05,0),(.13,.075,.055,0),(.18,.085,.04,0))
    # The blade. Broad and dark, nicked twice on one side and never on the other
    left=[(.17,.082),(.42,.094),(.46,.08),(.5,.093),(.93,.086),(.97,.074),(1.01,.085),(1.42,.07),(1.62,0)]
    right=[(.17,.082),(.42,.094),(.46,.0935),(.5,.093),(.93,.086),(.97,.0855),(1.01,.085),(1.42,.07),(1.62,0)]
    for (z,a),(w,b),(_,c),(_,d) in zip(left,left[1:],right,right[1:]):
        t,u=(.026 if q<1.5 else 0 for q in (z,w))
        for face in (-1,1):
            f=lambda *p: m.poly("GRIP",*p) if face>0 else m.poly("GRIP",p[0],*reversed(p[1:]))
            f("SHINE",(a,0,z),(b,0,w),(b*.55,face*u,w),(a*.55,face*t,z))
            f("BLUED",(a*.55,face*t,z),(b*.55,face*u,w),(-d*.55,face*u,w),(-c*.55,face*t,z))
            f("FACE",(-c*.55,face*t,z),(-d*.55,face*u,w),(-d,0,w),(-c,0,z))
    return m


def wendle_staff():
    """Come-Back. The head is the shape of the way home."""
    m=Mesh("wendleStaff")
    m.profile("GRIP",["GILT","AMBER","ASH_GRAIN","GEMSTONE","WRAP","GEMSTONE","ASH_GRAIN","GILT","SUN_INK"],7,
              (-.762,.003,.003),(-.69,.052,.052),(-.6,.036,.036),(-.2,.034,.034),(-.165,.045,.045),
              (.12,.04,.04),(.155,.034,.034),(.6,.03,.03),(.655,.062,.062),(.72,.036,.036))
    # A small climbing thread, wound round once for each time that it came back
    for j in range(14):
        def at(t):
            a=tau*t/5
            return (.042*sin(a),.17+.03*t,.042*cos(a))
        m.stem("GRIP","GILT",at(j),at(j+1),.011,.011,3)
    # Two arms, one longer than the other, with painted ends
    for s,long in ((-1,1.0),(1,.8)):
        arm=[(0,.72,.052),(s*.1*long,.735,.064),(s*.2*long,.8,.062),(s*.285*long,.92,.052),(s*.31*long,1.06,.036),(s*.27*long,1.16,.004)]
        for i,(a,b) in enumerate(zip(arm,arm[1:])):
            def ring(p):
                x,y,w=p
                return [(x,y+w,0),(x,y,.55*w),(x,y-w*.8,0),(x,y,-.55*w)] if i<2 else [(x+s*w,y,0),(x,y,.55*w),(x-s*w,y,0),(x,y,-.55*w)]
            x,y=ring(a),ring(b)
            for j in range(4):
                m.poly("GRIP",("IVORY","GEMSTONE","IVORY","GILT","GEMSTONE")[i],x[j-1],x[j],y[j],y[j-1],light=(14,12,8,10)[j])
    m.profile("STONE",["GEMSTONE","WATER","GLINT"],6,
              (-.12,0,0),(-.01,.085,.085),(.05,.075,.075),(.19,0,0))
    return m


def number_nine():
    """A giant's best frying pan. The bottom of it rings, and has a nine on it."""
    m=Mesh("numberNine")
    barrel(m,"GRIP",["GILT","HIDE","WRAP","HIDE","BLUED","FACE"],7,
           (-.5,.05,.05,0),(-.455,.066,.05,0),(-.3,.05,.042,0),(.1,.05,.042,0),(.18,.06,.048,0),(.62,.046,.036,0),(.7,.075,.03,-.015))
    m.stem("GRIP","GILT",(0,0,-.5),(0,0,-.56),.034,.03,6)
    z=.98
    # Outside, over the lip, and down into it
    m.profile("GRIP",["BLUED","FACE","SHINE","FACE","SUN_INK"],14,
              (-.095,.255,.255,0,z),(-.06,.29,.29,0,z),(.07,.345,.345,0,z),
              (.082,.33,.33,0,z),(-.03,.272,.272,0,z),(-.045,.2,.2,0,z))
    floor=[(.2*sin(tau*(j+.5)/14),-.045,z+.2*cos(tau*(j+.5)/14)) for j in range(14)]
    base=[(.255*sin(tau*(j+.5)/14),-.095,z+.255*cos(tau*(j+.5)/14)) for j in range(14)]
    for j in range(14):
        m.poly("GRIP","SUN_INK",(0,-.045,z),floor[j-1],floor[j],light=9)
        m.poly("GRIP","ENAMEL",(0,-.1,z),base[j],base[j-1],light=12 if j%2 else 10)
    for s in (-1,1): # Three rivets, and one of them is only there for company
        m.profile("GRIP","GILT",5,(.052,.02,.02,s*.034,.72),(.07,0,0,s*.034,.72))
    # Read the stamp from underneath, looking along local +Y.
    pts=[(.055,.05),(.03,.1),(-.03,.1),(-.06,.05),(-.03,0),(.03,0),(.055,.05),(.05,-.05),(.02,-.12),(-.04,-.12)]
    for a,b in zip(pts,pts[1:]):
        m.stem("GRIP","GILT",(-a[0],-.105,z+a[1]),(-b[0],-.105,z+b[1]),.017,.017,4)
    return m


if __name__=="__main__":
    export("arsenal.h",[f(level) for f in (sword,bow,staff) for level in (False,True)]
           +[sword(False,True),sword(True,True),river_knot(),halo(),inlay(),inlay(False),quiver(),crest(),shield(),backplate(),backplate(True),maul(),
            bodkin(),longwatch(),bow(False,True),wendle_staff(),number_nine()])
