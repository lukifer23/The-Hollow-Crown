"""Travelling clothes in metres. Joint centres match the cuts in humanoid.h."""
from math import cos, sin, pi
from sculpt import Mesh


def badge(m, bone, x, y, z, radius, gem):
    for i in range(4):
        s = 1 if i in (0,1) else -1
        t = 1 if i in (0,3) else -1
        a = (x+radius*s,y,z)
        b = (x,y+radius*t*1.32,z)
        inner = (x+radius*.55*s,y,z+.016)
        apex = (x,y+radius*t*.735,z+.016)
        m.poly(bone,"BRASS" if t<0 else "TRIM",a,b,apex,inner,light=8+i)
        m.poly(bone,gem,inner,apex,(x,y,z+.028),light=13-i*2)


def collar(m, fine):
    # A folded linen hood over the shoulder cape. The pin goes through
    # both folds. Its dark inner enamel stays legible above a pale scarf.
    rings = []
    for y,w,d in ((1.226,.279,.215),(1.256,.295,.233),(1.289,.302,.226),
                  (1.319,.245,.213),(1.345,.258,.218),(1.38,.185,.161)):
        ring = []
        for j in range(10):
            a=pi*j/5
            dip=.039*sin(a)-.093*max(cos(a),0)**5
            ring.append((sin(a)*w,y+dip*(1.393-y)/.147,cos(a)*d))
        rings.append(ring)
    m.loft("RIBS",["DEEP","COLLAR","COLLAR","BRASS","COLLAR"],rings,"t")
    # Deep return in the lower fold. A smaller contrasting fold casts a
    # shadow under the chin and draws the eye to the pin.
    m.poly("RIBS","BRASS",(-.208,1.244,.189),(-.116,1.298,.225),
           (.165,1.337,.191),(.002,1.238,.245),light=10)
    m.poly("RIBS","TRIM",(-.204,1.268,.193),(-.083,1.303,.226),
           (.124,1.337,.211),(-.004,1.256,.244),light=11)
    m.poly("RIBS","DEEP",(-.094,1.105,.206),(-.117,1.243,.229),
           (-.185,1.206,.217),light=8)
    if fine:
        m.poly("RIBS","WOOL",(-.127,1.085,.215),(-.166,1.231,.232),
               (-.215,1.2,.202),(-.177,1.162,.223),light=10)
        m.poly("RIBS","TRIM",(-.127,1.085,.219),(-.178,1.161,.228),
               (-.147,1.134,.231),light=10)
        badge(m,"RIBS",-.144,1.246,.223,.085,"INK")
        badge(m,"RIBS",-.144,1.246,.249,.063,"GEM")
    else:
        badge(m,"RIBS",-.144,1.246,.225,.075,"GEM")


def walking_coat():
    m = Mesh("wayfarer")
    uniform(m, True)
    return m


def uniform(m, fine):
    # Quilted front, contrasting placket, worked brass clasps.
    def seam(material, *pts, level):
        m.poly("RIBS",material,*pts,light=level)
    seam("DEEP",(.184,1.237,.129),(.091,1.195,.199),(.037,.902,.181),
         (.144,.959,.131),level=10)
    seam("WOOL",(.155,1.242,.17),(.097,1.212,.195),(.044,.914,.179),
         (.139,.944,.142),level=8)
    for i in range(3 if fine else 2):
        y=1.156-.073*i
        x=.079-.012*i
        z=.204-.005*i
        seam("LEATHER",(x-.048,y-.014,z),(x+.027,y-.014,z),
             (x+.061,y+.011,z-.022),(x-.026,y+.009,z),level=9)
        seam("TRIM",(x-.014,y,z+.003),(x,y+.016,z+.007),
             (x+.014,y,z+.004),(x,y-.014,z+.007),level=12)
    # Saddle-brown strap following the curve of the rib cage. Attach
    # the belt and pouch to the pelvis so they move with the walk.
    def edge(k,j):
        x=-.19+.061*k+.058*j
        return (x,1.239-.072*k-.022*j,.223-.006*k-.031*abs(1.9-k)/3)
    for i in range(5):
        seam("LEATHER",edge(i,0),edge(i+1,0),edge(i+1,1),edge(i,1),level=9+i%2)
        seam("POUCH",edge(i,-.18),edge(i+1,-.18),edge(i+1,0),edge(i,0),level=12)
    seam("BRASS",(-.107,1.127,.221),(-.052,1.157,.228),
         (-.011,1.104,.229),(-.074,1.076,.224),level=11)
    if fine:
        seam("LEATHER",(-.089,1.122,.227),(-.051,1.145,.232),
             (-.026,1.108,.233),(-.07,1.089,.231),level=8)
        seam("TRIM",(-.084,1.123,.241),(-.032,1.106,.237),(-.06,1.105,.237),level=13)
        # Star on one knee of the surcoat, with narrow ochre piping.
        for s in (-1,1):
            m.poly("WAIST","DEEP",(s*.028,.682,.201),(s*.185,.698,.135),
                   (s*.072,.792,.189),light=10)
            m.poly("WAIST","TRIM",(s*.022,.682,.206),(s*.151,.693,.166),
                   (s*.076,.703,.2),light=12)
    badge(m,"WAIST",0,.87,.198,.063,"LEATHER")
    m.profile("WAIST","POUCH",6,(.659,.081,.067,-.226,.125),
              (.705,.105,.082,-.22,.13),(.829,.106,.079,-.21,.115),caps="b")
    m.profile("WAIST","LEATHER",6,(.764,.114,.093,-.216,.124),
              (.827,.113,.096,-.205,.117),(.867,.087,.072,-.2,.116),caps="t")
    m.stem("WAIST","BRASS",(-.209,.761,.204),(-.209,.761,.223),.022,.019,5,"t")
    if fine:
        m.profile("WAIST",["POUCH","LEATHER","POUCH"],10,(.818,.237,.186),
                  (.836,.249,.188),(.895,.249,.188),(.91,.238,.18))
        m.poly("WAIST","POUCH",(-.253,.79,.212),(-.22,.823,.22),
               (-.177,.787,.219),(-.205,.712,.208),light=9)
        m.stem("WAIST","BRASS",(-.214,.76,.219),(-.214,.76,.228),.018,.014,6,"t")
    collar(m, fine)


def leg(m, s, side, low, field):
    hip,calf,boot="THIGH_"+side,"SHIN_"+side,"BOOT_"+side
    x=.12*s
    if low:
        m.profile(hip,"TROUSERS",5,(.401,.084,.086,x),(.813,.133,.133,x))
        m.profile(calf,"LEATHER",5,(.093,.072,.072,x),(.474,.103,.102,x))
        m.profile(boot,"LEATHER",5,(.016,.097,.161,x,.064),(.147,.084,.119,x,.045),caps="bt")
        return
    def shoe(close):
        # Broad across the toes. A shallow heel and a steeper instep let the
        # toe stay on the path as the leading edge of the boot rolls over.
        toe = ((-.91,.74),(-.64,1),(.59,1),(.94,.74),(1,.21),(.71,-1),
               (-.69,-1),(-1,.21)) if close else (
               (-.64,1),(.6,1),(1,.56),(.72,-1),(-.7,-1),(-1,.56))
        def sole(y,w,length,heel,tilt):
            return [(x+s*w*u,y+tilt*max(0,v),.033+(length if v>0 else heel)*v)
                    for u,v in toe]
        rings=[sole(.016,.093,.198,.129,.012),sole(.056,.096,.199,.129,.004)]
        if close:
            rings.append(sole(.115,.091,.176,.116,-.016))
        rings.append(sole(.189,.076,.077,.104,-.026))
        for k,(lo,hi) in enumerate(zip(rings,rings[1:])):
            for i in range(len(toe)):
                paint = "INK" if not k else "LEATHER"
                value = 6 if not k else 6+round((1+toe[i][1])*(1+k))
                m.poly(boot,paint,lo[i-1],lo[i],hi[i],hi[i-1],light=value)
        m.poly(boot,"INK",*rings[0],light=3)
        m.poly(boot,"LEATHER",*rings[-1],light=9)
        if close:
            for sign in (-1,1):
                m.poly(boot,"POUCH",(x+sign*.085,.1,.104),(x+sign*.07,.138,.072),
                       (x,.15,.141),(x,.115,.199),light=8-sign)
                m.poly(boot,"BRASS",(x,.104,.196),(x+sign*.044,.128,.18),
                       (x,.118,.194),light=9+sign)
            m.stem(boot,"BRASS",(x+s*.078,.14,.077),(x+s*.094,.14,.077),
                   .019,.017,5,"t")
    if field:
        # Keep toe, heel, cuff and bright stripe readable from the follow camera.
        m.profile(hip,"TROUSERS",6,(.399,.084,.087,x,.01),(.616,.119,.131,x),(.815,.122,.124,x),caps="b")
        m.profile(calf,["LEATHER","BRASS","POUCH","TROUSERS"],6,
                  (.092,.071,.072,x,-.012),(.274,.105,.108,x,-.013),(.299,.111,.113,x,-.008),
                  (.36,.119,.118,x),(.486,.086,.09,x,.011),caps="t")
        m.poly(calf,"LEATHER",(x-.085,.36,.073),(x+.085,.36,.073),
               (x+.066,.304,.12),(x,.236,.104),(x-.066,.304,.12),light=11)
        m.poly(calf,"TRIM",(x-.054,.335,.108),(x+.055,.335,.108),(x,.272,.125),light=10)
        shoe(False)
        return
    m.profile(hip,["TROUSERS","TROUSERS","TROUSERS"],7,(.393,.081,.075,x),
              (.487,.092,.095,x),(.682,.112,.136,x),(.822,.12,.12,x),caps="b")
    # Quilted shins, cuff and strap. The toe reaches forward beyond the sole.
    m.profile(calf,["LEATHER","LEATHER","TROUSERS"],7,(.091,.077,.074,x,-.008),
              (.276,.092,.098,x,-.007),(.391,.094,.093,x),(.482,.089,.083,x),caps="t")
    m.profile(calf,["POUCH","BRASS","POUCH"],6,(.298,.101,.106,x,-.007),
              (.324,.108,.116,x),( .339,.108,.114,x),(.391,.113,.113,x),caps="t")
    shoe(True)
    m.profile(boot,"LEATHER",7,(.137,.089,.113,x,.02),(.171,.092,.106,x,.018))
    # Scalloped gaiter, front tongue and a turned-over side buckle.
    for sign in (-1,1):
        m.poly(calf,"LEATHER",(x,.245,.118),(x,.397,.122),(x+sign*.09,.38,.08),
               (x+sign*.066,.315,.109),light=9-sign)
        m.poly(calf,"POUCH",(x,.385,.128),(x+sign*.085,.375,.086),
               (x+sign*.063,.331,.12),(x,.312,.134),light=12-sign)
        m.poly(calf,"TRIM",(x,.3,.14),(x+sign*.05,.361,.125),(x,.344,.141),light=12)
    m.stem(calf,"BRASS",(x+.095*s,.314,.036),(x+.112*s,.314,.036),.027,.022,5,"t")
    for j in (-1,1):
        m.poly(calf,"BRASS",(x,.18,.089),(x+j*.044,.266,.082),(x,.236,.103),light=9)


def arm(m, s, side, low, field, hands):
    upper,lower,palm="ARM_"+side,"ELBOW_"+side,"PALM_"+side
    x=.285*s
    if low:
        m.profile(upper,"WOOL",5,(.924,.078,.085,x), (1.216,.115,.118,x),
                  (1.27,.084,.083,x-.017*s),caps="t")
        m.profile(lower,"LEATHER",5,(.724,.067,.068,x,.061),(.997,.09,.086,x),caps="t")
        m.profile(palm,"SKIN",5,(.626,.063,.065,x,.106),(.753,.073,.063,x,.061),caps="bt")
        return
    if field:
        m.profile(upper,["DEEP","BRASS","WOOL","WOOL"],6,(.913,.074,.079,x),
                  (1.062,.094,.093,x),(1.087,.108,.101,x),
                  (1.191,.12,.121,x-.016*s),(1.286,.078,.079,x-.051*s),caps="t")
        m.poly(upper,"DEEP",(x+.094*s,1.103,.031),(x+.091*s,1.2,-.052),
               (x+.096*s,1.157,.056),(x+.076*s,1.079,.058),light=8)
        m.profile(lower,["LEATHER","BRASS","LEATHER"],5,
                  (.701,.058,.062,x,.076),(.754,.071,.074,x,.064),(.783,.076,.081,x,.052),
                  (1.008,.086,.079,x,-.007),caps="t")
        if not hands:
            return
        # Knuckles curl around the vertical grip. Each pair of strokes
        # catches a rim of reflected light, then tucks into the palm.
        m = hands[int(s>0)]
        m.profile(palm,["BLUSH","SKIN"],5,(.609,.044,.063,x,.102),
                  (.672,.067,.071,x,.089),(.748,.058,.057,x,.065),caps="b")
        m.stem(palm,"SKIN",(x-.038*s,.71,.105),(x-.063*s,.675,.159),.035,.022,4,"t")
        for i in range(4):
            y=.628+i*.028
            z=.145+(.015 if i in (1,2) else .007)
            a=(x+.051*s,y+.006,.103)
            b=(x+.014*s,y+.005,z+.009)
            end=(x-.038*s,y,z-.009)
            m.poly(palm,"SKIN",a,b,end,(x-.02*s,y+.021,.151),
                   (x+.047*s,y+.026,.122),light=11-i%2)
            m.poly(palm,"BLUSH",a,(x+.009*s,y,z),b,light=7)
        return
    # Layered flared sleeve and soft elbow shadow under the hem.
    m.profile(upper,["DEEP","WOOL","WOOL","WOOL"],8,(.908,.076,.081,x),
              (1.034,.091,.089,x),(1.121,.104,.108,x),(1.204,.119,.127,x-.021*s),
              (1.283,.079,.081,x-.05*s),caps="t")
    m.profile(upper,["BRASS","DEEP"],8,(1.022,.091,.09,x),(1.039,.097,.096,x),(1.071,.105,.103,x))
    # A short padded shoulder cape, cut into three scallops.
    padded=[]
    for level,(y,w,d) in enumerate(((1.138,.137,.139),(1.161,.142,.144),
                                    (1.24,.123,.125),(1.303,.065,.078))):
        ring=[]
        for k in range(10):
            a=k*pi*.2
            trim=(1-level/3)*(.028*cos(a*3)-.022*s*sin(a))
            ring.append((x-.024*s-level*.009*s+w*sin(a),y+trim,d*cos(a)))
        padded.append(ring)
    m.loft(upper,["TRIM","DEEP","WOOL"],padded,"t")
    m.stem(upper,"BRASS",(x+.071*s,1.19,.078),(x+.094*s,1.19,.093),.022,.016,5,"t")
    m.poly(upper,"WOOL",(x,1.152,.138),(x-.071,1.206,.106),
           (x-.051,1.254,.12),(x+.053,1.206,.099),light=13)
    m.profile(lower,["LEATHER","POUCH","LEATHER"],6,(.711,.058,.064,x,.072),
              (.797,.071,.075,x,.049),(.925,.09,.089,x,.012),(.999,.08,.078,x),caps="t")
    m.profile(lower,"BRASS",6,(.753,.073,.077,x,.058),(.772,.076,.079,x,.053))
    for j in (-1,1):
        m.poly(lower,"LEATHER",(x+j*.026,.77,.129),(x+j*.054,.927,.079),
               (x,.914,.108),(x,.825,.121),light=10)
    # The dressing room chooses a hand after it knows what is equipped.


def close_hands():
    """Separate fingers for the equipment camera. A relaxed hand hangs
    with the nails facing out, a gripping one folds around the hilt.
    Both share the heel under the cuff, the thumb and four knuckles."""
    for hand, s in (("Left",-1),("Right",1)):
        bone="PALM_"+hand[0]
        for closed in (False,True):
            m=Mesh(("clasp" if closed else "rest")+hand)
            def at(x,y,z):
                return s*(.285+x),y,z
            m.profile(bone,["BLUSH","SKIN","SKIN"],8,
                      (.636,.033,.052,.302*s,.088),
                      (.668,.048,.071,.298*s,.085),
                      (.719,.049,.063,.288*s,.076),
                      (.754,.048,.058,.285*s,.06),caps="bt")
            for i,(z,dy,w) in enumerate(((.141,.071,.019),(.107,.096,.02),
                                         (.074,.088,.018),(.042,.066,.015))):
                if closed:
                    # Knuckles progress in a spiral up and round the handle.
                    y=.626+.027*i
                    root=at(.041,y+.022,.077)
                    mid=at(.043,y+.004,.138)
                    distal=at(-.009,y,.161)
                    tip=at(-.046,y+.005,.131)
                else:
                    root=at(.025,.671,z)
                    mid=at(.021,.65-dy*.29,z+.004)
                    distal=at(-.001,.652-dy*.76,z+.007)
                    tip=at(-.023,.655-dy,z+.008)
                m.stem(bone,"SKIN",root,mid,w*1.14,w*1.13,5)
                m.stem(bone,"SKIN",mid,distal,w*1.12,w*.94,5)
                m.stem(bone,"SKIN",distal,tip,w*.98,w*.746,5,"t")
                if closed:
                    m.poly(bone,"BLUSH",at(.014,y-.014,.158),
                           at(-.034,y-.009,.148),at(.016,y-.006,.161),light=6)
                else:
                    m.poly(bone,"SKIN",at(.012,distal[1],tip[2]+.009),at(.013,distal[1],tip[2]-.008),
                           at(-.006,tip[1],tip[2]),light=15)
            bend=at(-.049,.701,.141)
            tip=at(-.051,.688,.186) if closed else at(-.068,.653,.156)
            m.stem(bone,"SKIN",at(-.016,.713,.1),bend,.036,.029,6)
            m.stem(bone,"SKIN",bend,tip,.029,.018,6,"t")
            yield m


def hands_and_body():
    # Share the field torso between residents and the traveler's special
    # outfits. Only the gesturing hand changes during a conversation.
    hands=(Mesh("fistLeft"), Mesh("fistRight"))
    yield clothes(field=True,folk=True,hands=hands)
    yield from hands


def clothes(low=False, field=False, folk=False, hands=None):
    m=Mesh(("residentsNear" if field else "liveryBase") if folk else "townDistant" if low else "townField" if field else "townNear")
    n=5 if low else 6 if field else 8
    m.profile("WAIST","TROUSERS",n,(.712,.221,.143),(.906,.206,.15))
    m.profile("RIBS",["WOOL","WOOL","WOOL"],n,(.828,.232,.18),(.961,.192,.154),
              (1.191,.266,.196),(1.303,.156,.142),caps="t")
    m.profile("WAIST",["DEEP","WOOL","LEATHER"],n,(.677,.261,.192),(.71,.264,.194),
              (.822,.235,.182),(.915,.23,.178))
    m.profile("NECK","SKIN",6,(1.206,.106,.103),(1.478,.086,.089))
    if low:
        m.profile("RIBS","COLLAR",6,(1.24,.238,.192),(1.38,.214,.166),caps="t")
    elif folk:
        m.profile("RIBS","DEEP",8,(1.266,.198,.148),(1.33,.131,.122))
        m.stem("WAIST","BRASS",(0,.871,.169),(0,.871,.193),.049,.044,6,"t")
    elif field:
        uniform(m, False)
    for j,side in ((1,"R"),(-1,"L")):
        leg(m,j,side,low,field)
        arm(m,j,side,low,field,hands)
    return m


def mantle():
    m=Mesh("sunMantle")
    # Independent left and right tails below the embroidered shield.
    for s,bone in ((1,"HEM_R"),(-1,"HEM_L")):
        bands=[]
        for k,(y,w,z,fold) in enumerate(((1.32,.202,-.219,0),(1.148,.311,-.273,0),
                                         (.748,.303,-.364,0),(.58,.33,-.41,1),
                                         (.548,.344,-.416,1),(.518,.352,-.421,1))):
            row=[]
            for i,(ratio,ridge) in enumerate(((0,.05),(.54,0),(.75,-.042),(.86,-.021),(1,.029))):
                row.append((s*(ratio*w+fold*(1-ratio)*.039),y+fold*ridge,
                            z+(.006,.013,.038,.027,.069)[i]))
            bands.append(row)
        for j in range(5):
            for k in range(4):
                joint="CAPE" if j<2 else ("CAPE",bone,bone,"CAPE") if j==2 else bone
                paint="BRASS" if j==3 else "DEEP" if k==3 or j==4 else "WOOL"
                m.poly(joint,paint,bands[j][k],bands[j+1][k],bands[j+1][k+1],
                       bands[j][k+1],light=[10,8,12,8][k]+(s-1)//2)
    # A border in two shades of thread. The central rays and paired
    # studs are large enough to read from the shoulder at 320 wide.
    for s in (-1,1):
        def seam(x,y,depth=.011):
            return (s*x,y,-.363+(y-.748)*.225-depth)
        m.poly("CAPE","DEEP",seam(.238,1.19),seam(.19,.87),seam(.119,.75),
               seam(.172,1.136),light=11)
        m.poly("CAPE","TRIM",seam(.233,1.142,.017),seam(.205,.992,.017),
               seam(.161,.959,.018),seam(.191,1.141,.019),light=8)
        m.poly("CAPE","TRIM",seam(.178,.842,.016),seam(.132,.761,.019),
               seam(.098,.755,.018),seam(.164,.874,.018),light=10)
        m.poly("CAPE","SUNSTONE" if s>0 else "MOONSTONE",seam(.193,.969,.025),
               seam(.215,.895,.026),seam(.185,.856,.027),seam(.153,.901,.025),light=12)
    # Short folded hood. Bias the velvet hem to catch the rim light.
    m.profile("RIBS",["DEEP","WOOL","DEEP"],9,(1.051,.043,.027,0,-.326),
              (1.214,.286,.136,0,-.217),(1.32,.315,.151,0,-.185),
              (1.393,.218,.093,0,-.126),caps="t")
    m.profile("RIBS","TRIM",9,(1.251,.312,.156,0,-.197),
              (1.278,.315,.163,0,-.191))
    def pt(x,y):
        return (x,y,-.369+(y-.748)*.226)
    for s in (-1,1):
        for i in range(2):
            x=s*(.157+.061*i)
            y=.725-i*.035
            m.poly("HEM_L" if s<0 else "HEM_R","TRIM",
                   pt(x-.02,y-.039),pt(x,y+.018),pt(x+.02,y-.039),pt(x,y-.072),light=10)
    return m


def cloak_signs():
    # About 24 pixels across in play. Place the small pieces on top like
    # applique. Each layer sits a few millimetres above the previous one.
    m=Mesh("dawnSign")
    def pt(x,y):
        return (x,y,-.369+(y-.748)*.226)
    for i in range(8):
        a=i*pi/4
        length=.155 if i%4==0 else .126 if i%2==0 else .103
        def ray(t,r):
            return pt(sin(t)*r,.913+cos(t)*r)
        m.poly("CAPE","TRIM",ray(a-.439,.069),ray(a,length),
               ray(a+.439,.069),light=14 if i%2==0 else 10)
    m.poly("CAPE","BRASS",*[pt(sin(i*pi/4)*.055,.913+cos(i*pi/4)*.055)
                              for i in range(8)],light=14)
    yield m

    def sew(ink, level, *points):
        def stitch(x,y):
            u,v,w=pt(.0094*x,.921+.0094*y)
            return u,v,w-.0045*(level+1)
        m.poly("CAPE",ink,*(stitch(*p) for p in points), light=13 if ink!="DEEP" else 7)

    m=Mesh("firSign")
    sew("BRASS",0,(-2,-15),(2,-15),(2,0),(-2,0))
    for i,(w,y) in enumerate(((13,-10),(10,-3),(7,4))):
        sew("TRIM",i,(0,y+12),(-w,y),(0,y+2))
        sew("IVORY",i,(0,y+12),(0,y+2),(w,y))
    yield m

    m=Mesh("swiftSign")
    for s in (-1,1):
        sew("TRIM",0,(0,2),(17*s,14),(12*s,4),(5*s,-3))
        sew("BRASS",1,(4*s,1),(14*s,6),(7*s,-3))
        sew("IVORY",1,(0,-1),(9*s,-14),(0,-7))
    sew("IVORY",2,(0,9),(-5,1),(0,-9),(5,1))
    sew("BRASS",3,(-2,8),(7,6),(2,4))
    yield m

    m=Mesh("reedSign")
    for s in (-1,1):
        sew("IVORY",0,(s,0),(5*s,16),(9*s,14),(6*s,0))
        sew("TRIM",1,(3*s,1),(6*s,12),(6*s,2))
        sew("IVORY",2,(0,4),(8*s,2),(11*s,-7),(0,-13))
        sew("INK",3,(3*s,-3),(5*s,-1),(7*s,-4),(5*s,-6))
    sew("BRASS",3,(-3,-7),(3,-7),(0,-10))
    yield m

    m=Mesh("hatchSign")
    for s in (-1,1):
        sew("TRIM",0,(s,-5),(9*s,11),(17*s,8),(9*s,6))
        sew("BRASS",1,(9*s,6),(16*s,-4),(10*s,-2))
        sew("TRIM",1,(s,-5),(9*s,6),(10*s,-2))
        sew("TRIM",1,(s,-5),(10*s,-2),(6*s,-8))
        sew("IVORY",2,(0,8),(6*s,15),(3*s,3))
    sew("IVORY",3,(0,9),(-4,1),(0,-16),(4,1))
    yield m

    m=Mesh("kettleSign")
    for s in (-1,1):
        for i in range(2):
            y=-5-i*4
            sew("BRASS",0,(6*s,y+3),((15-i*3)*s,y),((14-i*3)*s,y-4))
        sew("TRIM",1,(6*s,-2),(15*s,6),(16*s,1),(12*s,-2))
        sew("IVORY",2,(2*s,6),(3*s,10),(8*s,10),(8*s,6))
        sew("INK",6,(3*s,5),(5*s,9),(8*s,6),(6*s,4))
    sew("TRIM",4,(-10,6),(10,6),(8,-5),(-8,-5))
    sew("IVORY",5,(-11,7),(11,7),(11,4),(-11,4))
    sew("INK",5,(-5,-1),(5,-1),(0,-4))
    yield m


def cuffs(fine):
    """Two folding bracelets. The right holds the sun, the left the moon."""
    m=Mesh("wristFine" if fine else "wristField")
    for side,s in (("L",-1),("R",1)):
        joint="ELBOW_"+side
        x=s*.285
        gem="SUNSTONE" if s>0 else "MOONSTONE"
        if not fine:
            m.profile(joint,["BRASS",gem],6,(.716,.093,.094,x,.068),
                      (.736,.104,.101,x,.06),(.766,.099,.097,x,.055))
            continue
        m.profile(joint,["BRASS","INK","TRIM"],8,
                  (.70,.084,.088,x,.074),(.722,.096,.093,x,.068),
                  (.782,.103,.101,x,.055),(.794,.091,.089,x,.051),caps="bt")
        for i in range(6):
            a=pi*i/3
            def stud(w,y,r):
                return (x+r*sin(w),.75+y,.061-y*.28+r*cos(w))
            v=[stud(a-.39,0,.113),stud(a,.052,.113),
               stud(a+.39,0,.113),stud(a,-.052,.113)]
            m.poly(joint,"BRASS",*v,light=9)
            m.poly(joint,gem,stud(a-.298,0,.118),stud(a,.034,.114),
                   stud(a+.298,0,.118),stud(a,-.034,.114),light=12)
            m.poly(joint,"IVORY",stud(a-.16,.009,.122),stud(a,.029,.12),
                       stud(a+.14,.007,.122),light=14)
    return m
