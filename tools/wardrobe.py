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


def collar(m):
    # An asymmetric folded scarf. Underlit cloth, a crease, and the folded edge.
    rings = []
    for y,w,d in ((1.245,.272,.207),(1.289,.293,.226),(1.315,.246,.215),
                  (1.334,.253,.213),(1.38,.192,.158)):
        ring=[]
        for j in range(10):
            a=pi*j/5
            dip=.038*sin(a)-.107*max(cos(a),0)**5
            ring.append((sin(a)*w,y+dip*(1.393-y)/.147,cos(a)*d))
        rings.append(ring)
    m.loft("RIBS",["COLLAR","COLLAR","BRASS","COLLAR"],rings,"t")
    # A flap of the second fold crosses the chest.
    m.poly("RIBS","COLLAR",(-.233,1.268,.142),(-.117,1.297,.211),
           (.084,1.348,.214),(.15,1.328,.163),(-.035,1.216,.233),light=12)
    badge(m,"RIBS",-.142,1.252,.201,.061,"GEM")


def uniform(m):
    # Narrow panels of folded wool, leather cross strap with piped top edge.
    m.poly("RIBS","DEEP",(-.126,1.231,.179),(.071,1.184,.191),
           (-.018,.944,.163),(-.079,1.047,.171),light=11)
    for i in range(5):
        def edge(k,j):
            x=-.198+.066*k+.072*j
            return (x,1.25-.071*k-.019*j,.197+.009*cos(k*1.19)-.028*abs(2.3-k)/4)
        m.poly("RIBS","LEATHER",edge(i,0),edge(i+1,0),edge(i+1,1),edge(i,1),light=10+i%2)
        m.poly("RIBS","POUCH",edge(i,-.21),edge(i+1,-.21),
               edge(i+1,0),edge(i,0),light=12)
    m.poly("RIBS","BRASS",(-.087,1.128,.197),(-.018,1.15,.203),
           (.017,1.113,.203),(-.064,1.085,.196),light=11)
    # Belt buckle and buttoned leather satchel.
    badge(m,"WAIST",0,.881,.194,.069,"LEATHER")
    m.profile("WAIST","POUCH",6,(.661,.084,.067,-.206,.128),
              (.702,.103,.083,-.204,.129),(.848,.112,.079,-.197,.108),caps="bt")
    m.profile("WAIST","LEATHER",6,(.784,.115,.093,-.204,.122),
              (.861,.115,.096,-.199,.114),(.887,.089,.072,-.192,.113),caps="t")
    m.stem("WAIST","BRASS",(-.199,.769,.204),(-.199,.769,.218),.026,.023,5,"t")
    collar(m)


def leg(m, s, side, low, field):
    hip,calf,boot="THIGH_"+side,"SHIN_"+side,"BOOT_"+side
    x=.12*s
    if low:
        m.profile(hip,"TROUSERS",5,(.401,.084,.086,x),(.813,.133,.133,x))
        m.profile(calf,"LEATHER",5,(.093,.072,.072,x),(.474,.103,.102,x))
        m.profile(boot,"LEATHER",5,(.016,.097,.161,x,.064),(.147,.084,.119,x,.045),caps="bt")
        return
    if field:
        # Keep toe, heel, cuff and bright stripe readable from the follow camera.
        m.profile(hip,"TROUSERS",6,(.394,.084,.092,x),(.67,.118,.136,x),(.815,.123,.119,x),caps="b")
        m.profile(calf,["LEATHER","BRASS","POUCH","TROUSERS"],6,
                  (.088,.077,.08,x),(.311,.108,.11,x),(.339,.11,.11,x),
                  (.387,.112,.113,x),(.479,.088,.087,x),caps="t")
        m.profile(boot,["INK","LEATHER"],6,(.017,.098,.168,x,.068),(.062,.103,.175,x,.065),
                  (.163,.083,.124,x,.049),caps="bt")
        return
    m.profile(hip,["TROUSERS","TROUSERS","TROUSERS"],7,(.393,.081,.075,x),
              (.487,.092,.095,x),(.682,.112,.136,x),(.822,.12,.12,x),caps="b")
    # Quilted shins, cuff and strap. The toe reaches forward beyond the sole.
    m.profile(calf,["LEATHER","LEATHER","TROUSERS"],7,(.091,.077,.074,x,-.008),
              (.276,.092,.098,x,-.007),(.391,.094,.093,x),(.482,.089,.083,x),caps="t")
    m.profile(calf,["POUCH","BRASS","POUCH"],6,(.298,.101,.106,x,-.007),
              (.324,.108,.116,x),( .339,.108,.114,x),(.391,.113,.113,x),caps="t")
    m.profile(boot,["INK","LEATHER","LEATHER"],8,(.017,.089,.158,x,.063),
              (.055,.098,.169,x,.065),(.112,.092,.161,x,.064),(.174,.078,.097,x,.007),caps="bt")
    m.profile(boot,"POUCH",6,(.123,.085,.104,x,.025),(.154,.088,.102,x,.014))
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
        m.profile(upper,["DEEP","BRASS","WOOL","WOOL"],6,(.924,.08,.086,x),
                  (1.012,.091,.091,x),(1.046,.096,.093,x),
                  (1.204,.114,.117,x-.014*s),(1.28,.074,.079,x-.045*s),caps="t")
        m.profile(lower,["LEATHER","BRASS","LEATHER"],5,
                  (.704,.071,.072,x,.07),(.751,.074,.078,x,.058),(.772,.078,.083,x,.051),
                  (.998,.086,.088,x),caps="t")
        if not hands:
            return
        m=hands[int(s>0)]
        m.profile(palm,"SKIN",5,(.609,.055,.074,x,.11),(.676,.078,.086,x,.098),
                  (.748,.071,.064,x,.062),caps="b")
        # A closed grip with a thumb over two curled knuckles.
        m.stem(palm,"SKIN",(x-.037*s,.712,.112),(x-.077*s,.668,.147),.037,.03,4,"t")
        for i in range(2):
            y=.639+.026*i
            m.poly(palm,"BLUSH",(x+.038*s,y,.161),(x-.011*s,y-.007,.188),
                   (x-.028*s,y+.003,.177),light=8)
        return
    # Layered flared sleeve and soft elbow shadow under the hem.
    m.profile(upper,["DEEP","WOOL","WOOL","WOOL"],7,(.931,.079,.081,x),
              (1.012,.087,.084,x),(1.137,.111,.104,x),(1.224,.107,.116,x-.015*s),
              (1.282,.076,.077,x-.047*s),caps="t")
    m.profile(upper,["BRASS","DEEP"],7,(1.004,.091,.09,x),(1.025,.094,.093,x),(1.052,.098,.096,x))
    m.profile(lower,["LEATHER","POUCH","LEATHER"],6,(.717,.064,.069,x,.063),
              (.793,.076,.08,x,.047),(.925,.092,.092,x,.012),(.999,.082,.08,x),caps="t")
    m.profile(lower,"BRASS",6,(.753,.073,.077,x,.058),(.772,.076,.079,x,.053))
    for j in (-1,1):
        m.poly(lower,"LEATHER",(x+j*.026,.77,.129),(x+j*.054,.927,.079),
               (x,.914,.108),(x,.825,.121),light=10)
    m.profile(palm,["SKIN","SKIN","LEATHER"],6,(.609,.047,.057,x,.111),
              (.675,.068,.083,x,.094),(.719,.065,.071,x,.073),
              (.754,.062,.066,x,.061),caps="b")
    # Curved knuckles and a tucked thumb, centred on the grip.
    m.stem(palm,"SKIN",(x-.034*s,.722,.111),(x-.069*s,.669,.145),.036,.032,5,"t")
    for i in range(2):
        y=.634+i*.026
        m.poly(palm,"BLUSH",(x+.042*s,y,.138),(x-.02*s,y-.007,.179),
               (x-.036*s,y+.003,.169),light=9)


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
    m.profile("RIBS",["WOOL","WOOL","WOOL"],n,(.81,.236,.18),(.961,.202,.159),
              (1.207,.263,.183),(1.316,.15,.135),caps="t")
    m.profile("WAIST",["DEEP","WOOL","LEATHER"],n,(.68,.261,.193),(.719,.266,.196),
              (.831,.232,.179),(.919,.233,.172))
    m.profile("NECK","SKIN",6,(1.243,.09,.091),(1.486,.103,.095))
    if low:
        m.profile("RIBS","COLLAR",6,(1.24,.238,.192),(1.38,.214,.166),caps="t")
    elif folk:
        m.profile("RIBS","DEEP",8,(1.266,.198,.148),(1.33,.131,.122))
        m.stem("WAIST","BRASS",(0,.871,.169),(0,.871,.193),.049,.044,6,"t")
    else:
        uniform(m)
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
    for i in range(8):
        a=i*pi/4
        length=.155 if i%4==0 else .126 if i%2==0 else .103
        def ray(t,r):
            return pt(sin(t)*r,.913+cos(t)*r)
        m.poly("CAPE","TRIM",ray(a-.439,.069),ray(a,length),
               ray(a+.439,.069),light=14 if i%2==0 else 10)
    m.poly("CAPE","BRASS",*[pt(sin(i*pi/4)*.055,.913+cos(i*pi/4)*.055)
                              for i in range(8)],light=14)
    for s in (-1,1):
        for i in range(2):
            x=s*(.157+.061*i)
            y=.725-i*.035
            m.poly("HEM_L" if s<0 else "HEM_R","TRIM",
                   pt(x-.02,y-.039),pt(x,y+.018),pt(x+.02,y-.039),pt(x,y-.072),light=10)
    return m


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
