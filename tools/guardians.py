"""Bind-space carvings for the hill's machinery and wild stone creatures."""
from math import cos, sin, tau
from sculpt import Mesh
from sculpt import barrel


def hound(tame=False):
    # The tame carving is Dumpling, a real wolf. Same bones, so every gait is
    # shared, but round eyes with lids, a soft brow and fur instead of metal.
    m=Mesh("denMother" if tame else "quarryHound")
    # Tapered rib cage. A buried ceramic collar shows through the slate plates.
    barrel(m,"BODY",["HIDE","RIDGE","HIDE","BELLY"],7,
           (-.741,.172,.188,.785),(-.511,.342,.354,.727),
           (.069,.318,.383,.786),(.394,.432,.495,.861),(.649,.218,.276,.93))
    m.profile("BODY",["HIDE","RIDGE","AMBER"],7,
              (.703,.334,.33,0,.32),(1.068,.419,.441,0,.444),
              (1.297,.285,.273,0,.538),(1.35,.292,.263,0,.569),caps="t")
    barrel(m,"SKULL",["HIDE","RIDGE","HIDE"],8,
           (.389,.164,.162,1.314),(.639,.352,.334,1.345),(.927,.324,.248,1.288),
           (1.138,.195,.158,1.24))
    barrel(m,"SKULL","BELLY",6,
           (1.015,.217,.151,1.207),(1.303,.142,.124,1.16),(1.399,.078,.078,1.193))
    barrel(m,"SKULL","ONYX",6,(1.285,.132,.086,1.195),(1.431,.102,.056,1.204))
    barrel(m,"JAW","RIDGE",6,(.859,.191,.068,1.07),(1.341,.129,.046,1.032))
    for i,j in enumerate((-1,1)):
        # Inlaid glowing eyes set along a sloping chamfer.
        def eye(x,y):
            return (x*j,y,1.198-(x-.12)*.656)
        if tame:
            def ring(r,lift,dx=0,dy=0):
                return [(x,y,z+lift) for x,y,z in
                        (eye(.205+dx+r*cos(a*tau/8),1.39+dy+r*1.12*sin(a*tau/8)) for a in range(8))]
            m.poly("LIDS","ONYX",*ring(.108,.012),light=6)
            m.poly("LIDS","GLINT",*ring(.084,.022),light=15)
            m.poly("LIDS","ONYX",*ring(.05,.032,-.012),light=5)
            m.poly("LIDS","BELLY",*ring(.02,.042,-.034,.034),light=15)
            # A pale fleck of brow, raised at the inner end. It reads as kind.
            m.stem("SKULL","AMBER",(j*.115,1.545,1.02),(j*.215,1.53,.985),.03,.022,4)
        else:
            m.poly("SKULL","ONYX",eye(.078,1.29),eye(.274,1.284),eye(.318,1.456),eye(.14,1.398))
            m.poly("SKULL","GLINT",*( (x,y,z+.009) for x,y,z in (eye(.086,1.36),eye(.299,1.437),eye(.221,1.296))),light=15)
            m.stem("SKULL","AMBER",(j*.116,1.37,1.181),(j*.321,1.451,1.006),.028,.043,4)
        m.stem(f"EAR{i}","RIDGE",(j*.228,1.478,.549),(j*.342,1.889,.363),.152,.023,5)
        m.poly(f"EAR{i}","AMBER",(j*.133,1.595,.593),(j*.311,1.794,.429),(j*.338,1.535,.543))
        for k in range(3):
            m.stem("BODY","HIDE",(j*.271,1.084,.57-k*.21),
                   (j*(.599-.056*k),.858-k*.012,.216-k*.214),.208,.016,5)
        for k in range(2):
            x=j*(.286+.024*k)
            z=.446-k*.969
            y=.902-.058*k
            leg=f"LEG{i+2*k}"
            foot=f"FOOT{i+2*k}"
            paw=f"HOOF{i+2*k}"
            joint=.456-.02*k
            m.stem(leg,"RIDGE",(x,y+.085,z),(x,joint-.036,z),.208,.131,6,caps="bt")
            m.stem(leg,"CREST",(x,joint+.08,z),(x,joint-.035,z),.157,.142,6)
            m.stem(foot,"HIDE",(x,joint+.052,z),(x,.122,z),.134,.089,6,caps="bt")
            barrel(m,paw,"RIDGE",6,(z-.147,.103,.088,.111,x),
                   (z+.024,.155,.113,.116,x),(z+.207,.117,.072,.079,x))
            for n in (-1,1):
                m.stem(paw,"AMBER",(x+n*.062,.092,z+.117),
                       (x+n*.079,.018,z+.314),.057,0,4)
        # Gold under the edge of a movable slate cheek. The eye has a
        # separate pupil so it still reads from behind the player's shoulder.
        m.poly("SKULL","RIDGE",(.195*j,1.535,.761),(.351*j,1.357,.772),
               (.502*j,1.188,.387),(.338*j,1.47,.503),light=12)
        m.poly("SKULL","AMBER",(.286*j,1.291,.921),(.437*j,1.179,.585),
               (.317*j,1.235,.799),light=12)
        if not tame:
            m.stem("JAW","CREST",(.106*j,1.055,1.234),(.14*j,1.166,1.303),.044,0,5)
            m.poly("SKULL","ONYX",*((x,y,z+.025) for x,y,z in
                   (eye(.212,1.389),eye(.173,1.328),eye(.206,1.332))),light=9)
    if tame:
        for k in range(3):
            m.stem("BODY","BELLY",((k-1)*.13,1.13,.72),((k-1)*.17,.83-.05*(k==1),.84),.15,.02,5)
    else:
        m.stem("BODY","RIDGE",(0,1.035,.746),(0,1.035,.929),.176,.153,7,caps="t")
        m.poly("BODY","GLINT",(0,1.17,.944),(.102,1.035,.944),(0,.891,.944),
               (-.102,1.035,.944),light=15)
    for i in range(5):
        z=.37-i*.217
        y=1.18-.05*i
        m.stem("NECK_RUFF","HIDE",(0,y,z),(0,y+.384-i*.033,z-.386),.181-i*.01,.034,5)
        if not tame:
            m.stem("NECK_RUFF","GLINT",(0,y+.313-i*.033,z-.294),(0,y+.431-i*.033,z-.396),.089,0,5,caps="b")
    m.stem("TENDRIL0","HIDE",(0,.852,-.581),(0,1.174,-1.091),.184,.129,6,caps="bt")
    m.stem("TENDRIL1","RIDGE",(0,1.146,-1.076),(0,1.297,-1.683),.222,.06,6,caps="bt")
    m.stem("TENDRIL1","BELLY" if tame else "GLINT",(0,1.288,-1.523),(0,1.304,-1.762),.119,0,5)
    return m


def keeper():
    m=Mesh("brassFrame")
    armor=Mesh("brassHands")
    m.profile("BODY",["RIDGE","HIDE","ONYX","BELLY","HIDE"],10,
              (.79,.647,.465),(.937,.614,.47),(1.253,.443,.351),
              (1.336,.434,.34),(1.525,.721,.443),(2.143,.883,.514),caps="bt")
    m.profile("BODY",["CREST","RIDGE","HIDE"],10,
              (2.098,.962,.539),(2.217,.854,.524),(2.343,.783,.516),
              (2.498,.384,.36),caps="t")
    m.profile("SKULL",["RIDGE","HIDE","CREST","HIDE"],10,
              (2.317,.449,.369),(2.624,.421,.391),
              (2.94,.417,.371),(3.021,.465,.411),(3.277,.214,.212),caps="bt")
    # Tall swept crown and a single light behind a horizontal visor.
    m.stem("SKULL","CREST",(0,3.24,-.018),(0,3.611,-.283),.182,.013,6)
    barrel(m,"SKULL","ONYX",8,(.246,.413,.166,2.71),(.417,.363,.116,2.71))
    barrel(m,"SKULL","GLINT",8,(.424,.267,.067,2.716),(.453,.162,.051,2.716))
    for j in (-1,1):
        m.stem("SKULL","RIDGE",(.35*j,2.724,.038),(.509*j,2.73,.04),.223,.18,8,caps='t')
        m.stem("SKULL","CREST",(.43*j,2.711,.023),(.732*j,3.23,-.239),.11,.012,5)
        m.stem("BODY","AMBER",(.348*j,1.717,.434),(.783*j,2.126,.278),.071,.151,5)
    # The central bell runs on two concentric escapement rings.
    for z,r,c in [(.513,.429,"RIDGE"),(.565,.352,"ONYX"),(.598,.211,"GLINT")]:
        barrel(m,"BODY",c,10,(z-.14,r,r,1.859),(z,r,r,1.859))
    for i in range(8):
        a=i*tau/8
        m.stem("BODY","CREST",(.278*cos(a),1.859+.278*sin(a),.548),
               (.281*cos(a),1.859+.281*sin(a),.592),.038,.038,4,caps="t")
    for i,j in enumerate((-1,1)):
        leg,foot=f"LEG{i}",f"FOOT{i}"
        m.stem(leg,"ONYX",(j*.332,1.035,0),(j*.426,.436,.153),.226,.196,6)
        m.profile(foot,["RIDGE","HIDE","CREST","RIDGE"],7,
                  (.112,.341,.351,j*.472,-.01),(.194,.328,.352,j*.47,0),
                  (.612,.268,.293,j*.442,.108),(.692,.29,.318,j*.428,.114),
                  (.746,.206,.218,j*.418,.117),caps="bt")
        barrel(m,foot,"RIDGE",6,(-.348,.213,.13,.153,j*.461),
               (.231,.369,.151,.16,j*.47),(.596,.269,.082,.101,j*.47))
        barrel(m,foot,"AMBER",6,(.361,.077,.11,.467,j*.437),(.43,.117,.146,.488,j*.431))

        arm,hand=f"SAIL{i}",f"TIP{i}"
        armor.stem(arm,"ONYX",(j*.813,2.143,-.014),(j*1.098,1.623,.053),.24,.183,6)
        armor.profile(arm,["RIDGE","CREST","HIDE","AMBER"],8,
                 (1.926,.479,.51,j*.959,0),(2.039,.619,.59,j*.97,0),
                 (2.152,.589,.582,j*.957,0),(2.48,.384,.41,j*.925,0),
                 (2.55,.211,.235,j*.924,0),caps="bt")
        armor.stem(arm,"CREST",(.963*j,2.45,0),(1.351*j,2.757,-.2),.117,.017,5)
        armor.stem(arm,"CREST",(1.163*j,2.351,-.101),(1.572*j,2.517,-.269),.087,.015,5)
        armor.stem(arm,"RIDGE",(j*.891,1.619,.055),(j*1.334,1.621,.053),.306,.282,8,caps="bt")
        armor.stem(arm,"GLINT",(j*1.328,1.624,.052),(j*1.354,1.622,.054),.154,.146,8,caps="t")
        armor.profile(hand,["RIDGE","HIDE","CREST","HIDE","RIDGE"],8,
                 (.6,.331,.287,j*1.201,.424),(.743,.44,.451,j*1.232,.407),
                 (1.161,.479,.492,j*1.195,.251),(1.254,.488,.491,j*1.183,.243),
                 (1.459,.317,.299,j*1.151,.151),(1.571,.206,.221,j*1.111,.062),caps="bt")
        for k in range(-1,2):
            x=j*1.201+.214*k
            armor.stem(hand,"RIDGE",(x,.803,.565),(x,.419,.56),.139,.124,5,caps="bt")
            armor.stem(hand,"AMBER",(x,.431,.56),(x,.364,.342),.121,.091,5,caps="t")
    return m,armor


def imp():
    m=Mesh("millImp")
    # A waterworn grinding stone lifted on two smaller cobbles.
    barrel(m,"BODY",["RIDGE","HIDE","RIDGE"],10,(-.41,.469,.491,.817),(-.27,.657,.641,.817),
           (.255,.641,.649,.817),(.364,.531,.542,.817))
    barrel(m,"BODY","ONYX",9,(.321,.373,.269,.817),(.409,.345,.218,.817))
    for i,j in enumerate((-1,1)):
        barrel(m,"BODY","GLINT",6,(.408,.053,.11,.831,.132*j),(.434,.052,.086,.832,.134*j))
        m.profile(f"LEG{i}","RIDGE",5,(.014,.18,.201,j*.306,0),
                  (.166,.187,.181,j*.289,0),(.267,.114,.124,j*.253,-.041),caps="bt")
        m.stem(f"SAIL{i}","HIDE",(.61*j,.917,.014),(.827*j,.481,.157),.161,.23,6,caps="bt")
        m.stem(f"SAIL{i}","AMBER",(.769*j,.619,.127),(.806*j,.547,.14),.227,.245,6)
    for i in range(7):
        x=(i-3)*.167
        y=1.503-.224*abs(i-3)*.357
        m.profile("BODY","SAFFRON",5,(y-.207,.168,.251,x,0),(y,.08,.123,x,-.03),caps="t")
    for i,j in enumerate((-1,1)):
        m.stem("BODY","MEMBRANE",(0,1.321,0),(.314*j,1.946-i*.137,.032),.098,.021,4)
    return m


def moth():
    m=Mesh("glassWings")
    m.profile("BODY",["RIDGE","HIDE","RIDGE"],7,(.756,.041,.07),
              (1.124,.153,.137),(1.385,.209,.224),(1.472,.114,.131),caps="bt")
    barrel(m,"SKULL","ONYX",7,(-.086,.165,.166,1.463),
           (.108,.261,.263,1.483),(.277,.136,.144,1.454))
    for i,j in enumerate((-1,1)):
        m.stem("SKULL","GLINT",(j*.131,1.51,.249),(j*.163,1.47,.278),.087,.068,6,caps="t")
        m.stem("SKULL","HIDE",(j*.12,1.576,.054),(j*.301,1.931,-.084),.044,.02,5)
        m.stem("SKULL","AMBER",(j*.298,1.919,-.079),(j*.314,1.973,-.093),.052,.04,5,caps="t")
        for k,shape in enumerate((((.143,1.333,0),(.497,1.845,.14),(1.309,2.04,.093),
                              (1.121,1.397,-.076),(.765,1.103,-.163)),
                              ((.151,1.282,-.059),(.617,1.281,-.153),(.893,.947,-.25),
                              (.827,.37,-.391),(.533,.768,-.322)))):
            pts=[(x*j,y,z) for x,y,z in shape]
            tip=(j*(.764-.271*k),1.474-.412*k,.046-.235*k)
            for b,(a,v) in enumerate(zip(pts,pts[1:]+pts[:1])):
                m.poly(f"SAIL{i}",("MEMBRANE","CREST","SAFFRON","HIDE","MEMBRANE")[b],a,v,tip,light=11)
                m.stem(f"SAIL{i}","RIDGE",a,v,.027,.02,4)
    return m
