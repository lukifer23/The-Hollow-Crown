"""Hearthvale's travelers and craftspeople. Hand-shaped sections in bind space."""
from sculpt import Mesh, export
from math import pi, sin, cos
from plaits import haircuts
from folk import details
from wardrobe import clothes, mantle, cloak_signs, cuffs, hands_and_body, close_hands, walking_coat
from storyhands import greeting
from livery import liveries


def face(low, field=False):
    m=Mesh("farFace" if low else "roadFace" if field else "portrait")
    if low:
        m.profile("NECK","SKIN",7,(1.392,.129,.159,0,.033),
                  (1.607,.224,.229,0,.02),(1.83,.208,.201))
        for side in (-1, 1):
            m.poly("NECK","EYES",(side*.045,1.576,.258),(side*.141,1.589,.209),
                   (side*.146,1.658,.21),(side*.042,1.65,.258),light=10)
        return m

    # The oval of the face uses painted, curved bands in expression.c.
    # Close the underside of the chin and the crown beneath the hair.
    for y,points in [(1.397,[(0,.163),(.036,.156),(.059,.133),(.077,.112),(.091,.032),(.053,-.048),(0,-.069)]),
                     (1.885,[(0,.092),(.04,.087),(.068,.076),(.094,.054),(.11,.019),(.073,-.069),(0,-.078)])]:
        if field:
            points=[points[k] for k in (0,1,3,4,6)]  # expression.c road bands
        m.poly("NECK","SKIN",*((x,y,z) for x,z in points),
               *((-x,y,z) for x,z in reversed(points[1:-1])),light=5)
    for j in (-1,1):
        def at(x,y,z):
            return j*x,y,z
        m.profile("NECK","SKIN",4 if field else 6,(1.489,.025,.032,.207*j,.014),
                  (1.576,.06,.058,.221*j,.018),(1.652,.037,.025,.243*j,.003),
                  (1.683,.003,.001,.268*j,.009),caps="t")
        m.poly("NECK","BLUSH",at(.214,1.538,.063),at(.246,1.56,.078),
               at(.264,1.632,.041),at(.229,1.611,.055),light=8)
        m.stem("NECK","BRASS",at(.235,1.528,.048),at(.236,1.485,.067),.022,.012,4 if field else 5,"t")
    return m


def noses():
    # Half breadth, height of tip, projection, height of bridge.
    # The bellkeeper and scholar have their own longer, weathered profiles.
    for i,(w,y,z,h) in enumerate((
        (.026,1.554,.257,1.612), (.032,1.552,.262,1.639),
        (.023,1.561,.255,1.611), (.026,1.547,.274,1.646),
        (.022,1.552,.266,1.628), (.03,1.551,.256,1.615),
        (.041,1.539,.289,1.648), (.027,1.543,.281,1.647))):
        m=Mesh("bridge"+str(i))
        brow=(0,h,.219)
        root=(0,y-.019,.214)
        tip=(0,y,z)
        high=(0,y+.009,z-.006)
        low=(0,y-.012,z-.011)
        for s in (-1,1):
            wing=(s*w,y-.006,.241)
            base=(s*w*1.26,y-.011,.213)
            alar=(s*w*.57,y-.002,z-.005)
            ridge=(s*w*.34,y+.018,z-.019)
            m.poly("NECK","SKIN",brow,high,ridge,(s*w*.81,y+.012,.209),light=9-s)
            m.poly("NECK","SKIN",brow,ridge,base,light=8-s)
            m.poly("NECK","SKIN",base,ridge,alar,wing,light=10-s*2)
            m.poly("NECK","SKIN",ridge,high,tip,alar,light=10-s)
            m.poly("NECK","BLUSH",tip,low,wing,alar,light=9)
            m.poly("NECK","BLUSH",wing,low,root,base,light=7)
        yield m


def outfits():
    # Bellkeeper, smith, innkeeper, itinerant, shepherd, apprentice,
    # scholar, road watch, healer and the stranger from the capital.
    for i in range(26):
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
            # The handle's origin is the measured palm. Fit the ferrule to
            # the turf and bend a willow hook around a small carved eye.
            m.profile("CROOK",["BRASS","LEATHER","COLLAR","LEATHER"],6,
                      (-.953,.025,.025),(-.88,.028,.028),(-.112,.031,.031),
                      (.139,.035,.035),(.774,.029,.029),caps="b")
            for k in range(7):
                def bend(j):
                    a = pi*j/6
                    return (.104*(1-cos(a)),.774+.105*sin(a),0)
                m.stem("CROOK","LEATHER" if k<6 else "TRIM",bend(k),bend(k+1),.034,.034,5,"t")
        if i in (6,11):
            for j in (-1,1):
                for k in range(7):
                    ring=lambda i:(j*.096+.083*sin(i*2*pi/7),1.624+.086*cos(i*2*pi/7),.26)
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
        if i==13:
            # A red boiled-wool hat, woollen ear covers and a coil of rescue line.
            m.profile("NECK",["IVORY","WOOL","DEEP","IVORY"],10,
                      (1.762,.321,.31),(1.843,.347,.342),(1.936,.305,.306),
                      (2.091,.11,.102),(2.172,.056,.052),caps="t")
            for sign in (-1,1):
                m.stem("NECK","IVORY",(sign*.287,1.816,.021),
                       (sign*.314,1.592,.035),.109,.084,7,"bt")
                m.stem("NECK","DEEP",(sign*.314,1.592,.035),
                       (sign*.346,1.217,-.008),.041,.032,5,"b")
                m.stem("NECK","COLLAR",(sign*.346,1.217,-.008),
                       (sign*.365,1.098,.018),.031,.076,5,"bt")
            for j in range(3):
                for k in range(10):
                    def ring(i):
                        u=i*pi/5
                        return (.164*cos(u)-.12,1.01+.241*sin(u),.207+j*.036)
                    m.stem("RIBS","BRASS" if j==1 else "POUCH",ring(k),ring(k+1),.023,.022,5)
        if i==14:
            # Indigo head scarf, copper hair stick and a glazier's half-apron.
            m.profile("NECK",["WOOL","COLLAR","WOOL","DEEP"],10,
                      (1.718,.302,.28,0,-.047),(1.816,.351,.34,0,-.044),
                      (1.876,.342,.345),(2.019,.234,.246,.082,-.043),
                      (2.079,.053,.081,.21,-.091),caps="t")
            m.profile("NECK","HAIR",8,(1.48,.17,.168,-.074,-.304),
                      (1.717,.262,.231,-.118,-.312),(1.903,.12,.124,-.139,-.387),caps="bt")
            m.stem("NECK","BRASS",(-.427,1.662,-.299),(.194,1.92,-.353),.035,.016,5,"bt")
            m.profile("RIBS","LEATHER",9,(.596,.312,.244,0,.027),(.827,.3,.244,0,.027),
                      (.946,.256,.219,0,.026))
            m.stem("RIBS","COLLAR",(-.235,.63,.196),(.235,.63,.196),.029,.027,5,"bt")
        if i==15:
            # Rolled sou'wester with a sloping brim, folded reed collar and white beard.
            m.profile("NECK",["DEEP","TRIM","WOOL","WOOL"],11,
                      (1.779,.436,.392,0,-.058),(1.844,.443,.406,0,-.028),
                      (1.895,.322,.316),(2.016,.289,.269,-.041,0),
                      (2.062,.212,.185,-.106,0),caps="bt")
            m.profile("NECK","HAIR",9,(1.122,.084,.065,0,.278),(1.302,.216,.171,0,.192),
                      (1.479,.253,.134,0,.148),(1.551,.202,.113,0,.094),caps="b")
            m.profile("RIBS",["DEEP","COLLAR","DEEP"],10,(1.13,.259,.214),
                      (1.202,.365,.291),(1.304,.316,.249),(1.362,.221,.191))
        if i==16:
            # The lamp maker pins her hair up and lifts a brass guard
            # above her eyes. The heavy front leather catches hot glass.
            m.profile("NECK",["HAIR","HAIRLIGHT","HAIR"],11,
                      (1.65,.278,.226,0,-.106),(1.802,.316,.311,0,-.02),
                      (1.917,.285,.297,-.04,-.044),(2.007,.184,.214,-.102,-.084),caps="t")
            m.profile("NECK",["HAIR","TRIM","HAIR","HAIRLIGHT"],9,
                      (1.876,.124,.128,-.129,-.206),(1.987,.13,.135,-.14,-.223),
                      (2.02,.148,.148,-.148,-.232),(2.107,.202,.204,-.173,-.237),
                      (2.203,.081,.085,-.185,-.21),caps="t")
            m.profile("NECK","LEATHER",11,(1.806,.332,.328),(1.887,.329,.319))
            m.poly("RIBS","LEATHER",(-.26,.62,.224),(.26,.62,.224),(.193,.981,.201),
                   (.023,1.238,.189),(-.19,1.239,.18),light=10)
            m.profile("RIBS",["WOOL","COLLAR"],11,(1.19,.283,.244),
                      (1.281,.338,.227),(1.35,.184,.168))
        if i==17:
            # A salt-crusted hood, soft swept curls and the fin of a
            # red wind fish tied onto the old rope sling.
            m.profile("NECK",["HAIR","DEEP","COLLAR","HAIR"],10,
                      (1.682,.302,.239,0,-.12),(1.738,.32,.304,0,-.042),
                      (1.784,.328,.313),(1.832,.318,.313),(1.894,.277,.299),caps="t")
            for s in (-1,1):
                m.stem("NECK","HAIR",(.23*s,1.846,-.11),(.381*s,1.864,-.237),.118,.019,6,"t")
            m.profile("RIBS",["IVORY","DEEP","WOOL","TRIM"],11,
                      (1.061,.241,.224),(1.198,.391,.239),(1.252,.374,.238),
                      (1.318,.322,.227),(1.367,.241,.222))
            m.stem("RIBS","IVORY",(-.231,1.288,.143),(.24,.758,.227),.037,.066,5)
        if i==18:
            # Hobb wears a low hat that flares at the back to keep the
            # rain out of his collar. One corner has seen harder use.
            m.profile("NECK",["HAIR","HAIRLIGHT"],10,
                      (1.579,.248,.169,0,-.102),(1.733,.312,.325,0,-.062),(1.864,.24,.257))
            m.profile("NECK",["LEATHER","POUCH","DEEP","WOOL","TRIM","WOOL"],12,
                      (1.806,.321,.315),(1.832,.497,.465,0,-.071),
                      (1.864,.523,.485,0,-.069),(1.879,.347,.33),
                      (1.911,.315,.312),(1.973,.298,.309),
                      (2.083,.276,.281,-.053,-.061),caps="t")
            m.profile("RIBS",["TRIM","COLLAR","DEEP"],10,
                      (1.064,.206,.183),(1.213,.343,.252),(1.309,.282,.241),
                      (1.342,.198,.193))
            for sign in (-1,1):
                m.stem("RIBS","LEATHER",(sign*.18,1.264,.207),(sign*.167,.763,.229),.053,.043,5)
                m.stem("RIBS","BRASS",(sign*.175,1.093,.241),(sign*.175,1.093,.266),.033,.031,6,"t")
            m.profile("NECK",["HAIR","HAIRLIGHT","HAIR"],10,
                      (1.238,.049,.046,0,.16),(1.334,.178,.127,0,.123),
                      (1.405,.193,.184,0,.084),(1.487,.18,.123,0,.071),caps="b")
        if i==19:
            # A working braid swept out of the way, and the winding of
            # yellow line that identifies Iris across the canal.
            m.profile("NECK",["HAIRLIGHT","HAIR","HAIRLIGHT","HAIR"],11,
                      (1.472,.226,.212,0,-.127),(1.682,.266,.273,0,-.052),
                      (1.824,.314,.315,.023,-.057),(1.941,.219,.227,.078,-.085),
                      (1.997,.047,.043,.142,-.122),caps="t")
            m.profile("NECK",["WOOL","COLLAR","DEEP"],10,
                      (1.742,.311,.301,0,-.046),(1.788,.327,.342,0,-.052),
                      (1.81,.322,.336,0,-.052),(1.852,.298,.313,0,-.046))
            for i in range(5):
                x=.225+.049*sin(i*2.6)
                m.stem("NECK","TRIM" if i==4 else "HAIR" if i%2 else "HAIRLIGHT",
                       (x,1.919-.147*i,-.251),(x+.05,1.705-.149*i,-.267),.126-.008*i,.089-.008*i,7,"bt")
            m.poly("RIBS","LEATHER",(-.178,.622,.202),(.205,.622,.202),(.18,1.137,.221),
                    (-.125,1.253,.214),light=11)
            for i in range(9):
                def strand(t):
                    return (-.175+.121*cos(t),1.079+.278*sin(t),.217-.074*sin(t))
                m.stem("RIBS","TRIM",strand(i*2*pi/9),strand((i+1)*2*pi/9),.052,.052,5)
        if i==20:
            # Twin coils of hair keep the copper receivers off her skin.
            m.profile("NECK",["HAIR","HAIRLIGHT","HAIR"],11,(1.47,.23,.191,0,-.113),
                      (1.722,.289,.282,0,-.07),(1.903,.323,.317,0,-.032),
                      (2.009,.127,.148,-.061,-.037),caps="t")
            for s in (-1,1):
                m.stem("NECK","HAIRLIGHT",(s*.195,1.805,-.152),(s*.343,1.956,-.195),
                       .173,.135,8,"t")
                m.stem("NECK","BRASS",(s*.215,1.602,.021),(s*.324,1.602,.021),
                       .141,.118,9,"bt")
                m.stem("NECK","TRIM",(s*.329,1.601,.02),(s*.37,1.601,.02),.089,.055,6,"t")
            m.profile("RIBS",["DEEP","TRIM","COLLAR"],10,(1.147,.277,.234),
                      (1.22,.301,.255),(1.287,.29,.216),(1.339,.195,.196))
            m.stem("RIBS","LEATHER",(-.192,1.222,.186),(.183,.83,.196),.064,.055,6,"bt")
            for k in range(3):
                x=.038+k*.067
                m.stem("RIBS","BRASS",(x,.727,.202),(x+.035,.991-.031*k,.221),.028,.028,5,"t")
            m.poly("RIBS","POUCH",(-.02,.671,.219),(.253,.693,.193),
                   (.233,.869,.217),(-.025,.881,.231),light=12)
        if i==21:
            # Soft ferry cap, worn at one side, and a cork jacket.
            m.profile("NECK",["HAIR","HAIRLIGHT"],10,(1.444,.219,.138,0,-.106),
                      (1.688,.287,.291,0,-.052),(1.797,.265,.236))
            m.profile("NECK",["DEEP","TRIM","WOOL","DEEP"],12,
                      (1.804,.311,.293),(1.855,.304,.311),(1.887,.334,.352),
                      (1.981,.386,.347,-.058,-.048),(2.023,.207,.157,-.092,-.112),caps="t")
            m.stem("NECK","LEATHER",(0,1.823,.21),(0,1.791,.416),.071,.037,6,"t")
            m.poly("NECK","DEEP",(-.293,1.835,.16),(-.125,1.775,.427),
                   (.121,1.775,.427),(.285,1.837,.161),light=10)
            for s in (-1,1):
                m.stem("RIBS","COLLAR",(s*.176,1.281,.131),(s*.18,.871,.165),.121,.093,7,"bt")
                for y in (.975,1.177):
                    m.stem("RIBS","LEATHER",(s*.271,y,.186),(s*.035,y-.021,.212),.038,.031,4)
                m.stem("NECK","HAIR",(s*.014,1.489,.235),(s*.192,1.419,.175),.035,.054,6,"t")
        if i==22:
            # Brock's knitted hood has two soft tufts. The shawl is a size too
            # small because he gave the big one away.
            m.profile("NECK",["HAIR","HAIRLIGHT"],10,(1.452,.227,.151,0,-.1),
                      (1.69,.292,.296,0,-.05),(1.8,.27,.24))
            m.profile("NECK",["TRIM","WOOL","TRIM","WOOL"],11,
                      (1.776,.33,.324),(1.842,.338,.333),(1.93,.318,.312),
                      (1.968,.309,.303),(2.094,.166,.163,0,-.03),caps="t")
            m.profile("NECK",["HAIR","HAIRLIGHT","HAIR"],10,
                      (1.196,.046,.047,0,.2),(1.312,.171,.124,0,.146),
                      (1.42,.212,.166,0,.1),(1.5,.196,.115,0,.082),caps="b")
            for s in (-1,1):
                m.stem("NECK","WOOL",(s*.2,1.986,0),(s*.311,2.214,-.018),.092,.012,6,"t")
                m.stem("NECK","HAIRLIGHT",(s*.016,1.5,.241),(s*.17,1.457,.2),.036,.047,6,"t")
            m.profile("RIBS",["DEEP","COLLAR","TRIM","WOOL"],12,(1.052,.292,.248),
                      (1.128,.387,.293),(1.24,.374,.281),(1.31,.297,.243),
                      (1.366,.204,.196))
            for k in range(7):
                a=-.9+.3*k
                m.stem("RIBS","COLLAR",(.383*sin(a),1.12,.29*cos(a)),
                       (.4*sin(a),1.01,.302*cos(a)),.034,.02,4,"b")
        if i==24:
            # Sedge. Tansy's hair, cut short with a boat knife, under a yellow
            # oilskin hat that has been sat on. A coil of line over one shoulder.
            m.profile("NECK",["HAIR","HAIRLIGHT","HAIR"],11,(1.5,.24,.2,0,-.09),
                      (1.7,.3,.29,0,-.06),(1.84,.31,.3,0,-.03))
            m.profile("NECK",["TRIM","TRIM","DEEP","TRIM","TRIM"],12,
                      (1.8,.33,.32),(1.822,.47,.5,0,-.09),(1.85,.45,.48,0,-.09),
                      (1.875,.33,.325),(2.02,.27,.27,-.02,-.02),(2.06,.12,.12,-.03,-.03),caps="t")
            for s in (-1,1):
                m.stem("NECK","HAIRLIGHT",(s*.24,1.72,-.02),(s*.33,1.58,.04),.09,.02,6,"t")
            m.profile("RIBS",["DEEP","COLLAR","TRIM"],11,(1.1,.29,.245),(1.22,.34,.26),
                      (1.31,.3,.24),(1.37,.2,.195))
            for k in range(9):
                def strand(t):
                    return (-.12+.2*cos(t),1.0+.3*sin(t),.245-.06*sin(t))
                m.stem("RIBS","IVORY",strand(k*2*pi/9),strand((k+1)*2*pi/9),.045,.045,5)
        if i==25:
            # Pollard. A cook's flat cap, a great white moustache and an apron
            # with a pocket for the good spoon.
            m.profile("NECK",["HAIR","HAIRLIGHT"],10,(1.47,.22,.15,0,-.1),
                      (1.68,.285,.29,0,-.05),(1.79,.262,.235))
            m.profile("NECK",["IVORY","WOOL","IVORY"],12,(1.8,.31,.305),(1.86,.32,.315),
                      (1.93,.38,.37,.02,-.02),(1.99,.3,.29,.04,-.03),caps="t")
            for s in (-1,1):
                m.stem("NECK","HAIR",(s*.012,1.5,.25),(s*.2,1.44,.19),.045,.05,6,"t")
                m.stem("NECK","HAIR",(s*.2,1.44,.19),(s*.27,1.5,.14),.05,.01,6,"t")
            m.profile("RIBS",["TRIM","WOOL","TRIM"],11,(1.2,.33,.262),(1.29,.33,.258),
                      (1.36,.21,.205))
            m.poly("RIBS","IVORY",(-.24,.64,.235),(.24,.64,.235),(.21,1.12,.25),(-.21,1.12,.25),light=13)
            m.poly("RIBS","COLLAR",(-.12,.74,.25),(.13,.74,.25),(.12,.92,.258),(-.11,.92,.258),light=10)
            m.stem("RIBS","BRASS",(.06,.88,.262),(.09,1.06,.272),.018,.03,5,"t")
        if i==23:
            # Dot's coat has a hood with ears. It will fit her in three years.
            m.profile("NECK",["HAIR","HAIRLIGHT"],10,(1.5,.238,.162,0,-.096),
                      (1.692,.298,.301,0,-.05),(1.79,.271,.24))
            m.profile("NECK",["TRIM","WOOL","WOOL","DEEP"],11,
                      (1.756,.336,.33,0,-.012),(1.82,.351,.348,0,-.02),
                      (1.938,.33,.334,0,-.034),(2.054,.231,.237,0,-.052),
                      (2.103,.096,.1,0,-.06),caps="t")
            for s in (-1,1):
                m.stem("NECK","WOOL",(s*.198,2.004,-.03),(s*.286,2.252,-.03),.107,.014,5,"t")
                m.stem("NECK","TRIM",(s*.203,2.028,.034),(s*.27,2.192,.012),.054,.008,4,"t")
                m.stem("NECK","HAIR",(s*.231,1.669,.06),(s*.338,1.5,.074),.067,.083,7,"bt")
                m.stem("NECK","COLLAR",(s*.234,1.664,.062),(s*.257,1.627,.066),.072,.074,7,"bt")
            m.profile("RIBS",["COLLAR","TRIM","COLLAR"],11,(1.146,.262,.235),
                      (1.222,.33,.27),(1.302,.318,.258),(1.374,.212,.206))
            m.stem("RIBS","COLLAR",(.12,1.2,.25),(.166,.846,.262),.068,.083,6,"bt")
            m.stem("RIBS","TRIM",(.166,.85,.262),(.171,.796,.262),.085,.09,6,"bt")
        yield m


if __name__=="__main__":
    export("people.h", [clothes(False),walking_coat(),clothes(True),clothes(field=True),*hands_and_body(),*close_hands(),greeting(True),greeting(False),face(False),face(True),face(False,True),
                        *noses(),*haircuts(),mantle(),*cloak_signs(),cuffs(True),cuffs(False),*outfits(),*details(),clothes(folk=True),*liveries()])
