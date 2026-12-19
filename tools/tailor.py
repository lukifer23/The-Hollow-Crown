"""Hearthvale's travelers and craftspeople. Hand-shaped sections in bind space."""
from sculpt import Mesh, export
from math import pi, sin, cos


def clothes(low):
    m=Mesh("townDistant" if low else "townNear")
    n=5 if low else 8
    m.profile("WAIST","TROUSERS",n,(.65,.25,.164),(.9,.23,.157))
    m.profile("RIBS",["WOOL","WOOL","COLLAR"],n,(.715,.28,.21),(.92,.224,.16),
              (1.26,.296,.185),(1.355,.16,.126),caps="t")
    m.profile("RIBS","LEATHER",n,(.828,.273,.202),(.921,.25,.185))
    m.profile("RIBS","COLLAR",n,(1.25,.292,.203),(1.39,.233,.18,0,-.025),caps="t")
    m.profile("NECK","SKIN",5,(1.29,.11,.118),(1.5,.13,.123))
    if not low:
        # A folded neckcloth, a crossing strap and brass belt clasp.
        m.profile("RIBS",["TRIM","COLLAR"],9,(1.276,.3,.218),
                  (1.296,.306,.224),(1.374,.277,.208),caps="t")
        m.poly("RIBS","TRIM",(-.12,1.312,.21),(.12,1.312,.21),(.005,1.185,.194))
        for k in range(6):
            def strap(x,j):
                return (-.222+.063*j+.061*x, 1.291-.073*x,
                        .197+.011*cos((x-2)*.72)-.027*(x>5))
            m.poly("RIBS","LEATHER",strap(k,0),strap(k+1,0),
                   strap(k+1,1),strap(k,1),light=9+k%2)
        m.poly("RIBS","BRASS",(-.065,.833,.196),(.065,.833,.196),(.065,.917,.189),(-.065,.917,.189),light=12)
        m.poly("RIBS","INK",(-.038,.85,.2),(.038,.85,.2),(.038,.901,.199),(-.038,.901,.199))
        m.profile("RIBS","POUCH",6,(.697,.091,.074,-.237,.107),(.863,.127,.09,-.228,.112),caps="bt")
        m.profile("RIBS","LEATHER",6,(.81,.131,.094,-.228,.112),(.884,.11,.082,-.228,.112),caps="t")
        m.stem("RIBS","BRASS",(-.226,.798,.208),(-.226,.8,.216),.025,.026,6,"t")

    for j,side in ((1,"R"),(-1,"L")):
        hip,calf,upper,lower=("THIGH_"+side,"SHIN_"+side,"ARM_"+side,"ELBOW_"+side)
        x=.128*j
        m.profile(hip,"TROUSERS",n,(.32,.082,.088,x,.024),(.72,.121,.136,x,0),(.8,.107,.101,x,0))
        m.profile(calf,"LEATHER",n,(.078,.08,.073,x,-.004),(.378,.096,.103,x,.028),caps="t")
        m.profile("BOOT_"+side,["INK","LEATHER"],n,(.01,.094,.152,x,.06),
                  (.058,.098,.169,x,.062),(.153,.084,.126,x,.053),caps="bt")
        if not low:
            m.profile(calf,"POUCH",6,(.27,.1,.109,x,.018),(.343,.112,.12,x,.026),caps="t")
            m.profile(calf,"BRASS",6,(.275,.103,.113,x,.018),(.296,.106,.116,x,.022))
        x=.302*j
        m.profile(upper,"WOOL",n,(.951,.093,.095,x,.012),
                  (1.206,.121,.131,x,0),(1.27,.081,.084,x-.032*j,0),caps="t")
        m.profile(lower,"LEATHER",n,(.741,.069,.076,x,.129),(.999,.093,.098,x,.01),caps="t")
        m.profile(lower,"SKIN",n,(.629,.058,.069,x,.181),(.707,.082,.093,x,.159),
                  (.789,.067,.058,x,.125),caps="bt")
        if not low:
            m.profile(upper,"TRIM",6,(.993,.105,.108,x,.012),(1.048,.111,.114,x,.008))
            m.profile(lower,"POUCH",6,(.763,.08,.084,x,.12),(.888,.094,.096,x,.055))
            m.profile(lower,"BRASS",6,(.773,.086,.087,x,.112),(.791,.087,.091,x,.108))
            m.stem(lower,"SKIN",(x-.041*j,.757,.175),(x-.083*j,.698,.213),.042,.043,5,"t")
    return m


def face(low):
    m=Mesh("farFace" if low else "portrait")
    # A broad brow, narrow chin, slightly forward cheek plane and inset ears.
    sections=[(1.385,.117,.134,.055),(1.48,.21,.192,.04),
              (1.643,.249,.213,.029),(1.79,.243,.206,.018),(1.88,.133,.152,0)]
    profile=[]
    for y,w,d,z in sections:
        profile.append([(w*x,y,z+d*k) for x,k in (
            (.455,1),(.86,.64),(1,.02),(.77,-.66),(.35,-1),(-.35,-1),
            (-.77,-.66),(-1,.02),(-.86,.64),(-.455,1))])
    if low:
        m.profile("NECK","SKIN",6,(1.365,.132,.147,0,.04),(1.55,.261,.265,0,.02),
                  (1.83,.224,.203,0,.018))
    else:
        m.loft("NECK","SKIN",profile,"bt")
    for j in (-1,1):
        def point(x,y,z):
            return (j*x,y,z)
        if not low:
            m.profile("NECK","SKIN",6,(1.478,.022,.032,.223*j,.007),
                      (1.568,.07,.064,.232*j,.023),(1.649,.03,.021,.254*j,.011),caps="t")
            m.stem("NECK","BRASS",point(.25,1.53,.039),point(.251,1.479,.061),.023,.017,5,"t")
            m.poly("NECK","BLUSH",point(.114,1.535,.231), point(.184,1.517,.177),point(.137,1.494,.214),light=10)
            m.poly("NECK","BROW",point(.045,1.679,.247),point(.124,1.692,.241),
                   point(.164,1.677,.219),point(.12,1.71,.244),point(.055,1.707,.251),light=9)
        # Painted almond-shaped eyes, deep iris and catchlight.
        m.poly("NECK","EYES",point(.045,1.577,.247),point(.083,1.547,.247),
               point(.129,1.558,.229),point(.14,1.619,.228),
               point(.116,1.647,.243),point(.061,1.638,.249),light=10)
        if not low:
            m.poly("NECK","IRIS",point(.073,1.561,.249),point(.116,1.564,.241),
                   point(.115,1.588,.244),point(.068,1.589,.251),light=13)
            m.poly("NECK","IVORY",point(.065,1.609,.254),point(.087,1.61,.253),
                   point(.087,1.631,.253),point(.066,1.63,.254),light=15)
    if not low:
        m.poly("NECK","LIP",(-.047,1.482,.237),(0,1.462,.235),(.052,1.484,.237),
               (0,1.474,.24),light=7)
        m.poly("NECK","SKIN",(-.028,1.528,.242),(.026,1.528,.242),(.003,1.551,.272),light=7)
        m.poly("NECK","SKIN",(.026,1.528,.242),(.001,1.59,.242),(.003,1.551,.272),light=12)
        m.poly("NECK","SKIN",(.001,1.59,.242),(-.028,1.528,.242),(.003,1.551,.272),light=10)
    return m


def locks(low):
    m=Mesh("farHair" if low else "haircut")
    n=6 if low else 10
    m.profile("NECK","HAIR",n,(1.47,.216,.164,0,-.102),(1.692,.275,.197,0,-.087),
              (1.822,.279,.25,0,-.026),(1.942,.163,.177,0,-.03),caps="bt")
    m.profile("NECK","HAIR",n,(1.761,.276,.259,0,0),(1.866,.266,.264,0,.015),
              (1.958,.113,.135,0,0),caps="t")
    if not low:
        for j in (-1,1):
            m.stem("NECK","HAIR",(j*.201,1.831,.076),(j*.196,1.517,.146),.113,.015,5)
            m.stem("NECK","HAIRLIGHT",(j*.215,1.841,.073),(j*.245,1.654,.11),.092,0,4)
            m.stem("NECK","HAIR",(j*.19,1.63,-.117),(j*.223,1.388,-.139),.128,.02,5)
        for i in range(5):
            x=(i-2)*.086
            z=.229-1.42*x*x
            m.stem("NECK","HAIR" if i%2 else "HAIRLIGHT",(x,1.85,z-.05),
                   (x-.082,1.687+.041*(i%3),z+.02),.095,0,5)
        for i in range(5):
            x=(i-2)*.075
            z=-.209+1.6*x*x
            m.stem("NECK","HAIRLIGHT" if i%2 else "HAIR",(x+.032,1.79,z),
                   (x,1.415+.04*(i%2),z-.031),.089,0,5)
    return m


def mantle():
    m=Mesh("sunMantle")
    # The cape bends from its top seam. Two gold points at the hem repeat
    # the sunrise motif of the bell and the tall roofs of Brindlewick.
    rows=[
        (1.32,.249,-.204,.104,0),
        (1.18,.327,-.247,.071,0),
        (.827,.337,-.336,.062,-.017),
        (.598,.361,-.394,.058,-.091),
        (.555,.366,-.407,.054,-.091),
        (.514,.373,-.415,.054,-.091)]
    loops=[]
    for y,w,z,f,k in rows:
        loops.append([(q*w,y+abs(q)*k,z+q*q*f+.013*(i%2)) for i,q in enumerate((-1,-.8,-.46,0,.46,.8,1))])
    for j in range(5):
        for i in range(6):
            mat="BRASS" if j==3 else "DEEP" if i in (0,5) or j==4 else "WOOL"
            m.poly("CAPE",mat,loops[j][i],loops[j+1][i],loops[j+1][i+1],loops[j][i+1],
                   light=[7,10,8,12,9,7][i]-(2 if j==0 else 0))
    # Folded hood, in shadow behind the neck.
    m.profile("RIBS",["DEEP","WOOL","DEEP"],8,(.989,.043,.025,0,-.32),
              (1.202,.32,.136,0,-.224),(1.34,.347,.164,0,-.195),
              (1.427,.228,.112,0,-.133),caps="t")
    m.profile("RIBS","TRIM",8,(1.263,.354,.147,0,-.209),
              (1.302,.356,.154,0,-.207))
    def pt(x,y):
        return (x,y,-.375+(y-.76)*.238)
    for i in range(8):
        a=i*pi/4
        z=.125 if i%2==0 else .086
        def ray(t,r):
            return pt(sin(t)*r,.797+cos(t)*r)
        m.poly("CAPE","TRIM",ray(a-.47,.068),ray(a,z),ray(a+.47,.068),light=12)
    m.poly("CAPE","BRASS",*[pt(sin(i*pi/4)*.051,.797+cos(i*pi/4)*.051) for i in range(8)],light=14)
    return m


def tail():
    m=Mesh("ponytail")
    # Cord and knotted tail nested into the hair.
    m.stem("NECK","HAIR",(-.03,1.83,-.162),(.033,1.894,-.329),.122,.099,7)
    m.stem("NECK","TRIM",(.022,1.88,-.29),(.042,1.902,-.353),.119,.105,7)
    m.stem("NECK","HAIR",(.042,1.902,-.353),(.089,1.778,-.467),.102,.138,6)
    m.stem("NECK","HAIR",(.089,1.778,-.467),(.083,1.489,-.437),.138,.02,6)
    m.stem("NECK","HAIRLIGHT",(.09,1.75,-.523),(.131,1.525,-.487),.072,0,5)
    return m


def hood():
    m=Mesh("hillHood")
    m.profile("NECK",["DEEP","WOOL","WOOL"],9,(1.303,.281,.21,0,-.14),
              (1.612,.318,.319,0,-.107),(1.845,.331,.333,0,-.053),
              (2.036,.163,.221,0,-.049),caps="t")
    for j in (-1,1):
        m.stem("NECK","WOOL",(j*.204,1.854,.142),(j*.236,1.402,.112),.134,.081,6)
        m.stem("NECK","DEEP",(j*.225,1.833,.224),(j*.226,1.38,.152),.057,.045,5)
    m.profile("NECK",["TRIM","WOOL"],9,(1.771,.336,.357),(1.81,.342,.361),
              (1.967,.285,.27,0,-.022),caps="b")
    return m


def outfits():
    # Bellkeeper, smith, innkeeper, itinerant, shepherd, apprentice,
    # scholar, road watch, healer and the stranger from the capital.
    for i in range(13):
        m=Mesh("dress"+str(i))
        if i in (0,4,6):
            m.profile("NECK","WOOL",9,(1.766,.39,.362),(1.824,.415,.398),
                      (1.885,.284,.283),caps="b")
            if i==0:
                m.profile("NECK",["TRIM","WOOL","DEEP"],8,(1.875,.284,.28),
                          (1.928,.264,.26),(2.167,.167,.162,-.04,-.131),
                          (2.062,.011,.019,-.061,-.409))
                m.stem("NECK","BRASS",(-.062,2.088,-.414),(-.062,1.986,-.414),.045,.035,6,"t")
                m.profile("NECK","HAIR",7,(1.096,.027,.032,0,.294),(1.293,.14,.103,0,.221),
                          (1.464,.211,.136,0,.13),(1.512,.187,.094,0,.146),caps="t")
                for j in (-1,1):
                    m.stem("NECK","HAIRLIGHT",(0,1.508,.249),(j*.154,1.434,.238),.033,.049,5,"t")
            else:
                m.profile("NECK",["TRIM","WOOL"],8,(1.838,.296,.298),
                          (1.935,.278,.276),(2.072,.182,.187,.026,-.03),caps="t")
        if i in (1,2,5,11):
            shade="LEATHER" if i==1 else "IVORY" if i==2 else "DEEP"
            # Broad apron with brass fasteners and pockets.
            front=[(-.256,.551,.205),(.256,.551,.205),(.23,.878,.195),(.14,1.228,.178),(-.14,1.228,.178),(-.23,.878,.195)]
            m.poly("RIBS",shade,*front,light=9)
            for j in (-1,1):
                m.stem("RIBS","POUCH",(j*.112,1.148,.19),(j*.206,1.278,.079),.029,.032,4)
                m.stem("RIBS","BRASS",(j*.108,1.182,.194),(j*.108,1.179,.218),.029,.022,5,"t")
            m.poly("RIBS","POUCH",(-.124,.66,.212),(.124,.66,.212),(.114,.808,.213),(-.114,.808,.213),light=12)
            m.profile("NECK","TRIM",9,(1.738,.285,.276),(1.815,.296,.278))
            if i==2:
                m.profile("NECK","IVORY",8,(1.802,.296,.28),(1.924,.311,.342,0,-.054),(2.024,.201,.2,0,-.08),caps="t")
            elif i==5:
                m.profile("NECK","WOOL",8,(1.804,.306,.296),(1.932,.317,.305,.055,0),(1.992,.142,.151,.137,.015),caps="t")
            else:
                m.profile("NECK","HAIR",7,(1.874,.105,.126,0,-.054),(2.025,.19,.175,0,-.116),(2.126,.092,.089,0,-.133),caps="t")
        if i==3:
            m.profile("NECK",["TRIM","WOOL","TRIM"],10,(1.732,.323,.311),
                      (1.821,.337,.332),(1.974,.304,.289),(2.024,.168,.16),caps="t")
            m.profile("NECK","GEM",5,(1.751,.01,.022,0,.311),(1.86,.073,.024,0,.328),(1.956,.01,.022,0,.289))
            m.profile("RIBS","POUCH",6,(.86,.334,.143,0,-.23),(1.452,.345,.16,0,-.234),caps="bt")
            m.stem("RIBS","COLLAR",(-.44,1.431,-.348),(.44,1.431,-.348),.124,.124,7,"bt")
        if i==4:
            m.stem("ELBOW_R","LEATHER",(.31,-.01,.26),(.31,1.9,.079),.031,.043,5)
            m.profile("ELBOW_R","TRIM",6,(1.853,.081,.081,.31,.081),(2.015,.012,.013,.31,.081))
        if i in (6,11):
            for j in (-1,1):
                for k in range(7):
                    ring=lambda i:(j*.101+.081*sin(i*2*pi/7),1.595+.081*cos(i*2*pi/7),.27)
                    m.stem("NECK","BRASS",ring(k),ring(k+1),.012,.012,3)
        if i==7:
            m.profile("NECK",["BRASS","MAIL_PLATE","INK"],9,(1.714,.315,.312),
                      (1.798,.319,.316),(1.958,.212,.219),(2,.11,.123),caps="t")
            m.stem("NECK","COLLAR",(0,1.968,.028),(0,2.182,-.291),.11,.042,5)
            for j in (-1,1):
                m.profile("NECK","MAIL_PLATE",6,(1.451,.042,.062,j*.216,.08),(1.782,.095,.143,j*.207,.018),caps="b")
                m.profile("RIBS","MAIL_PLATE",7,(1.118,.157,.178,.311*j,0),(1.312,.113,.129,.293*j,0),caps="t")
        if i in (6,8,9,12):
            m.profile("WAIST",["DEEP","TRIM","WOOL"],9,(.12,.403,.32),
                      (.186,.399,.314),(.218,.389,.318),(.863,.264,.186))
        if i==8:
            for j in (-1,1):
                m.stem("NECK","HAIR",(j*.21,1.732,-.065),(j*.18,1.043,-.2),.126,.04,6)
            for k in range(11):
                a=k*2*pi/11
                x,z=.285*sin(a),.272*cos(a)
                m.stem("NECK","IVORY" if k%2 else "TRIM",(x,1.764,z),(x*1.17,1.833,z*1.17),.05,.046,5,"t")
        if i==9:
            m.profile("NECK",["DEEP","WOOL"],8,(1.202,.351,.261,0,-.177),
                      (1.76,.342,.321,0,-.113),(2.056,.158,.18,0,.018),caps="t")
            m.profile("NECK","WOOL",7,(1.742,.345,.365,0,.008),(1.973,.264,.259,0,.019),(2.084,.125,.113,0,-.077),caps="t")
            for j in (-1,1):
                m.stem("NECK","WOOL",(j*.268,1.815,.161),(j*.201,1.252,.188),.117,.08,6)
            m.profile("RIBS","DEEP",8,(1.28,.298,.28),(1.543,.23,.31),caps="t")
        if i==10:
            # Ama pins two red harvest ribbons into the straw braid of her hat.
            m.profile("NECK",["BRASS","TRIM","TRIM","COLLAR","TRIM"],11,
                      (1.792,.538,.507),(1.839,.556,.537),(1.906,.305,.303),
                      (1.933,.301,.298),(2.009,.293,.29),(2.071,.228,.234), caps="bt")
            for j in (-1,1):
                for k in range(4):
                    y=1.583-.137*k
                    a=(j*(.269+(k%2)*.025),y,.072)
                    b=(j*(.288-(k%2)*.024),y-.146,.109)
                    m.stem("NECK","HAIRLIGHT" if k%2 else "HAIR",a,b,.092,.077,5,"bt")
                m.stem("NECK","COLLAR",b,(b[0],b[1]-.071,.136),.075,.046,5,"bt")
            m.profile("WAIST",["COLLAR","WOOL"],9,(.387,.38,.317),
                      (.442,.371,.303),(.86,.269,.202))
            m.stem("RIBS","LEATHER",(-.206,.795,.202),(.182,1.283,.148),.037,.037,5)
        if i==11:
            m.profile("NECK",["DEEP","WOOL","COLLAR"],9,
                      (1.751,.31,.297),(1.816,.314,.31),(1.993,.263,.276),
                      (2.041,.161,.174),caps="t")
            m.stem("NECK","COLLAR",(.061,1.918,-.22),(.3,1.585,-.386),.085,.038,6,"t")
            for j in (-1,1):
                m.stem("RIBS","BRASS",(j*.074,.681,.231),(j*.129,.814,.237),.012,.033,6,"t")
            m.stem("RIBS","MAIL_PLATE",(-.162,.694,.215),(.02,1.047,.201),.029,.041,4,"bt")
        if i==12:
            m.profile("NECK",["BRASS","WOOL","TRIM","DEEP"],8,(1.771,.314,.313),(1.843,.323,.324),
                      (1.992,.315,.318),(2.023,.314,.317),(2.115,.187,.19),caps="t")
            m.stem("NECK","GEM",(0,1.922,.281),(0,1.922,.351),.122,.093,8,"t")
            for j in (-1,1):
                m.stem("NECK","HAIR",(.237*j,1.624,-.032),(.321*j,1.032,-.033),.092,.044,6)
                m.stem("RIBS","TRIM",(.212*j,1.326,.045),(0,.966,.181),.016,.019,4)
            m.stem("RIBS","BRASS",(0,.913,.181),(0,.913,.219),.078,.078,8,"t")
        yield m


if __name__=="__main__":
    export("people.h", [clothes(False),clothes(True),face(False),face(True),
                        locks(False),locks(True),mantle(),tail(),hood(),*outfits()])
