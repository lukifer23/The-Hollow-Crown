"""The drowned watch. All moving fittings share their owner's pose."""
from math import cos, pi, sin, tau
from organic import Mesh, barrel, curve, export, oval, plume


def stud(m, bone, x, y, z, r=.022, color="UBrass"):
    barrel(m, bone, color, 6, (z-.009, r, r, y, x), (z+.014, r*.68, r*.68, y, x), caps="t")


def helmet():
    m = Mesh("dfDrownedHelm")
    b = "UHead"
    m.profile(b, ["USeam", "UEdge", "USteel", "USteel", "UDark", "URim", "USteel", "USteel", "UEdge"], 16,
              (-.24,.15,.14), (-.213,.214,.212), (-.194,.227,.227), (-.084,.255,.27),
              (-.052,.251,.261), (.038,.267,.286), (.062,.285,.308), (.17,.249,.255),
              (.261,.153,.163), (.286,.074,.079), caps="bt")
    # A raised arched brow and a slotted face plate projecting from the shell.
    for s in (-1, 1):
        brow = [(0,.042,.35), (.14*s,.071,.315), (.24*s,.09,.193), (.271*s,.067,.074)]
        curve(m,b,"URim",brow,[.024,.031,.029,.017],7)
        m.stem(b,"UDark",(.222*s,-.055,.018),(.283*s,-.055,.018),.092,.085,10,caps="t")
        m.stem(b,"UBrass",(.277*s,-.055,.018),(.296*s,-.055,.018),.047,.041,7,caps="t")
        # A dark recess around the visible flame, with a tapered lower eyelid.
        m.poly(b,"USeam",(.01*s,.04,.349),(.176*s,.071,.298),(.221*s,-.048,.239),(.01*s,-.061,.337))
        m.poly(b,"USeam",(.152*s,.049,.305),(.221*s,.08,.196),(.24*s,-.04,.16),(.185*s,-.058,.276))
        curve(m,b,"UEdge",[(0,-.058,.334),(.147*s,-.043,.307),(.243*s,-.037,.165)],
              [.026,.017,.014],6)
        for j in range(3):
            x=(.036+.057*j)*s
            z=.321-.014*j*j
            m.stem(b,"USeam",(x,-.079,z),(x*.87,-.169+.009*j,z-.036),.011,.007,5)
        stud(m,b,.15*s,.129,.203,.017)
        # Two cold slits behind the brow. Their pigment follows the warning.
        oval(m,b,"UFire",(.094*s,-.003,.332),(.021,.039,.013),8,4)
    m.profile(b,["URim","USteel","USteel"],12,
              (-.211,.127,.138,0,.121),(-.186,.169,.154,0,.13),
              (-.082,.197,.171,0,.151),(-.061,.201,.146,0,.164),caps="t")
    barrel(m,b,["UDark","URim"],4,(.258,.058,.13,-.026),(.34,.029,.122,-.017),
           (.366,.013,.061,.015))
    for j in range(8):
        a=(j+.5)*tau/8
        y=.072+.19*sin(a)
        x=.232*cos(a)
        if y>.114:
            stud(m,b,x,y,.19-.47*x*x,.018,"UBrass")
    return m


def cuirass():
    m=Mesh("dfDrownedCoat")
    b="UChest"
    m.profile(b,["UDark","USteel","UEdge","UDark","USteel","USteel","UEdge","URim","USeam"],16,
              (.847,.304,.26),(.987,.352,.286),(1.045,.369,.3),(1.076,.378,.309),
              (1.11,.368,.305),(1.344,.461,.373),(1.531,.443,.339),
              (1.646,.34,.262),(1.681,.262,.243),(1.778,.201,.184),caps="bt")
    m.profile(b,["URim","UDark","UVerdigris","URim"],16,
              (1.147,.404,.343),(1.163,.422,.359),(1.197,.427,.363),
              (1.213,.436,.37),(1.225,.426,.357))
    m.profile("UHip",["ULeather","UBrass","ULeather","UBrass"],14,
              (.829,.369,.321),(.867,.381,.339),(.881,.389,.351),(.954,.386,.341),(.974,.381,.325))
    barrel(m,"UHip",["UBrass","UDark","UBrass"],8,(.306,.122,.09,.91),(.367,.121,.091,.91),
           (.371,.078,.06,.91),(.395,.053,.047,.91))
    for k in (-1,1):
        # Rolled shoulder rims and layered breast plates.
        curve(m,b,"URim",[(.14*k,1.631,.246),(.267*k,1.53,.296),(.357*k,1.357,.242),
                          (.313*k,1.217,.238)],[.031,.028,.026,.016],6)
        for i in range(3):
            stud(m,b,k*(.23+.052*i),1.515-i*.112,.3-.023*i,.018)
        for i in range(2):
            x=(.118+i*.198)*k
            m.poly("UHip","USteel" if i else "UDark",
                   (x-.102,.845,.288-i*.073),(x+.102,.845,.288-i*.073),
                   (x*1.22+.122,.561+i*.033,.33-i*.119),(x*1.22,.51+i*.033,.35-i*.119),
                   (x*1.22-.122,.561+i*.033,.33-i*.119))
            stud(m,"UHip",x,.809,.313-i*.079,.02)
    return m


def drowned_sun():
    m=Mesh("dfDrownedSun")
    b="UChest"
    for j in range(8):
        a=tau*j/8
        def point(angle,r,z):
            return (r*sin(angle),1.422+r*cos(angle),z-.08*r)
        m.poly(b,"URim",point(a-.24,.103,.406),point(a,.176,.393),point(a,.13,.432))
        m.poly(b,"UBrass",point(a,.13,.432),point(a,.176,.393),point(a+.24,.103,.406))
    barrel(m,b,["UDark","UBrass","URim","USeam","USea"],12,
           (.344,.109,.109,1.422),(.396,.124,.124,1.422),(.422,.118,.118,1.422),
           (.424,.098,.098,1.422),(.423,.081,.081,1.422),(.451,.054,.054,1.422))
    # A shell growth climbing one side.
    for k in range(7):
        x=.223+.113*cos(2.43*k)
        y=1.506+.113*sin(2.43*k)
        z=.357-.84*x*x-.27*(y-1.41)
        r=.057-.004*k
        barrel(m,b,["UShell","UPearl","USeam"],6,(z-.026,r,r,y,x),(z+.039,r*.71,r*.71,y,x),
               (z+.041,r*.41,r*.41,y,x),(z+.036,r*.25,r*.25,y,x),caps="t")
    # Riveted brass comb. The captain grows a separate coral crown.
    curve(m,"UHead","URim",[(0,.04,-.282),(0,.199,-.188),(0,.297,-.08),(0,.31,.05),
                             (0,.24,.184),(0,.145,.276),(0,.064,.317)],
          [.028,.039,.048,.052,.052,.042,.032],8)
    return m


def chausses():
    m=Mesh("dfDrownedBoots")
    for i,s in enumerate((-1,1)):
        leg, shin, foot=f"UThigh{i}", f"UShin{i}", f"UBoot{i}"
        m.profile(leg,["UDark","USteel","URim","USeam"],10,(-.04,.111,.114),
                  (.42,.158,.156),(.82,.174,.163),(.87,.173,.167),(1.06,.15,.14),caps="b")
        m.profile(shin,["USeam","UDark","UEdge","USteel","URim","UDark"],10,
                  (-.02,.113,.108),(.132,.13,.129),(.18,.135,.134),(.634,.147,.143),
                  (.81,.16,.166),(.872,.164,.17),(1.094,.136,.143))
        # Fluted greave and overlapping pointed knee cap.
        m.poly(shin,"UEdge",(0,.212,.144),(-.068,.78,.143),(0,.912,.191),(.068,.78,.143))
        barrel(m,shin,["UDark","URim","UVerdigris","USteel"],7,(.078,.126,.246,.982),
               (.13,.154,.24,.98),(.164,.141,.208,.99),(.178,.093,.172,.985),(.214,.056,.067,1.01))
        m.profile(foot,["USeam","UDark","USteel","UDark","URim"],11,
                  (0,.122,.247,0,.094),(.038,.139,.272,0,.094),(.081,.138,.26,0,.09),
                  (.126,.129,.221,0,.067),(.174,.118,.166,0,.031),(.195,.112,.121,0,0),caps="bt")
        for k in range(2):
            z=.191+.073*k
            curve(m,foot,"UEdge",[(-.109,.071,z),(-.075,.128-.022*k,z),(0,.15-.024*k,z),
                                   (.075,.128-.022*k,z),(.109,.071,z)],[.011]*5,5)
    return m


def arms():
    m=Mesh("dfDrownedArms")
    for i in range(2):
        arm,fore,grip=f"UArm{i}",f"UFore{i}",f"UGrip{i}"
        m.profile(arm,["USeam","USteel","UDark","UEdge","UDark"],9,
                  (-.09,.1,.1),(.17,.14,.14),(.34,.152,.153),
                  (.53,.159,.159),(.58,.168,.167),(1.12,.127,.133),caps="b")
        m.profile(fore,["USeam","UBrass","UDark","USteel","UDark","URim","UDark"],9,
                  (0,.102,.105),(.122,.128,.13),(.167,.125,.129),(.237,.112,.119),
                  (.627,.145,.15),(.73,.161,.159),(.762,.166,.161),(.988,.142,.146),caps="t")
        oval(m,grip,"ULeather",(0,0,0),(.127,.13,.135),8,4)
        for k in range(4):
            x=(k-1.5)*.054
            m.stem(grip,"UEdge",(x,.062,.09),(x,-.08,.104),.033,.024,5,caps="bt")
    return m


def spaulders():
    m=Mesh("dfDrownedShoulders")
    for i,s in enumerate((-1,1)):
        bone=f"UShoulder{i}"
        for k in range(3):
            y=.148-k*.11
            x=(.016+k*.048)*s
            w=.247-.019*k
            m.profile(bone,["UDark","URim","USteel","UEdge"],11,(y-.125,w,w,x,0),
                      (y-.105,w+.016,w+.009,x,0),(y-.077,w+.009,w+.005,x,0),
                      (y+.024,w*.82,w*.86,x-.04*s,0),(y+.076,w*.46,w*.47,x-.061*s,0),caps="t")
            for j in range(-1,2):
                stud(m,bone,x+j*w*.55,y-.094,w*(1-.145*j*j),.021)
        m.stem(bone,"UBrass",(0,.181,0),(.024*s,.243,0),.076,.03,7,caps="t")
    return m


def sword():
    m=Mesh("dfWakeBlade")
    b="UBlade"
    # Faceted fuller, cutting edges and a socket in brass.
    barrel(m,b,["UBrass","ULeather","UBrass","UDark"],9,(-.23,.018,.018,0),
           (-.168,.068,.071,0),(.102,.044,.043,0),(.162,.062,.072,0),(.184,.057,.049,0))
    for sign in (-1,1):
        curve(m,b,"UBrass",[(0,0,.156),(.118*sign,0,.158),(.194*sign,0,.125),
                              (.219*sign,0,.082)],[.045,.036,.029,.016],7)
        for j in range(4):
            z=.22+j*.203
            k=(1,.82,.69,.61,0)
            def point(which,x,y):
                return (x*k[which],y*sign*k[which],z+.203*(which-j))
            for side in (-1,1):
                for a,d,c in ((0,.038,"USea"),(.038,.083,"USilver"),(.083,.106,"UPearl")):
                    m.poly(b,c,point(j,a*side,.043-a*.38),point(j,d*side,.043-d*.38),
                           point(j+1,d*side,.043-d*.38),point(j+1,a*side,.043-a*.38))
    return m


def door():
    m=Mesh("dfChapelDoor")
    b="UShield"
    for j in range(7):
        x=(j-3)*.122
        def plank(side, back, high):
            u=x+side*.059
            return (u, 1.538-abs(u)*.914 if high else .03, .045*back)
        for k in (-1,1):
            m.poly(b,"UOak" if j%2 else "UWood",plank(-1,k,0),plank(1,k,0),plank(1,k,1),plank(-1,k,1))
            m.poly(b,"UGrain",plank(k,-1,0),plank(k,1,0),plank(k,1,1),plank(k,-1,1))
        m.poly(b,"UOak",plank(-1,-1,1),plank(-1,1,1),plank(1,1,1),plank(1,-1,1))
    for sign in (-1,1):
        m.stem(b,"UVerdigris",(.419*sign,.027,.018),(.419*sign,1.15,.018),.046,.042,6,caps="bt")
        m.stem(b,"UBrass",(.431*sign,1.14,.023),(0,1.548,.023),.048,.039,6,caps="bt")
        m.stem(b,"URim",(.346*sign,1.138,.054),(0,1.44,.054),.018,.013,5)
        for j in range(3):
            y=.173+.435*j
            m.stem(b,"UBrass" if j==1 else "UVerdigris",(0,y,.054),(.42*sign,y,.054),.047,.036,6)
            for x in (.22,.368):
                stud(m,b,x*sign,y,.096,.028,"USilver")
    barrel(m,b,["UDark","UBrass","USeam","URim"],8,(.038,.155,.17,.906),(.068,.179,.19,.906),
           (.086,.152,.17,.906),(.093,.115,.136,.906),(.11,.067,.081,.906))
    for j in range(12):
        def pt(k):
            return (.119*sin(tau*k/12),.799+.119*cos(tau*k/12),.141)
        m.stem("UKnocker","UBrass",pt(j),pt(j+1),.021,.021,5)
    return m


def kelp():
    m=Mesh("dfTideWrack")
    # The weed cloak hangs in three independent swathes from the gorget.
    for i in range(9):
        x=.091*(i-4)
        side=i%2*2-1
        b=f"UWeed{i//3}"
        y=.337+.09*(i%3)
        curve(m,b,"UKelp" if side>0 else "UKelpTip",[(x,1.61,-.202),(x*1.25,1.455,-.308),
              (x*1.36,.915,-.428),(x*1.5+.043*side,y+.19,-.54),(x*1.55,y,-.59)],
              [.075,.084,.069,.043,.009],5)
        plume(m,b,"UKelpTip",(x*1.36,.915,-.428),(x*1.55+.081*side,.805,-.48),
              (x*1.74+.109*side,.686,-.532),.04,.009)
    return m


def crest():
    m=Mesh("dfCoralCrown")
    for i in range(5):
        z=(i-2)*.101
        y=.705-.068*abs(i-2)
        x=.055*sin(2.38*i)
        b="UHead"
        curve(m,b,["UCoral","UCoral","USalmon","USalmon"],
              [(0,.19,z),(x,.334,z*1.12),(x*.49,.45,z*1.38),(x*1.14,y-.047,z*1.61),
               (x*.93,y,z*1.62)],[.061,.053,.038,.031,.011],7)
        for s in (-1,1):
            curve(m,b,"UCoral" if s<0 else "USalmon",
                  [(x*.76,.372,z*1.23),(x+s*.104,.422,z*1.23),
                   (x+s*.116,y-.065,z*1.31)],[.034,.03,.009],6)
    for i in range(7):
        x=(i-3)*.047
        y=-.51+.047*abs(i-3)
        curve(m,"UBeard","UKelp" if i%2 else "UKelpTip",
              [(x,-.139,.218),(x*1.33,-.236,.26),(x*1.41+.022,y+.07,.334),(x*1.57,y,.318)],
              [.043,.054,.036,.01],5)
    return m


def wheel():
    m=Mesh("dfCaptainsWheel")
    b="UChest"
    def p(a,r):
        return (r*sin(a),1.4+r*cos(a),-.433)
    for i in range(24):
        m.stem(b,"UOak" if i%3 else "UBrass",p(tau*i/24,.355),p(tau*(i+1)/24,.355),.036,.036,6)
    for i in range(8):
        a=tau*i/8
        curve(m,b,["UWood","UBrass","UOak","UBrass"],
              [p(a,r) for r in (.073,.32,.424,.514,.535)],[.031,.022,.043,.036,.019],6)
    barrel(m,b,["UBrass","UGrain","UOak","UBrass"],9,(-.538,.066,.066,1.4),(-.511,.11,.11,1.4),
           (-.45,.115,.115,1.4),(-.351,.112,.112,1.4),(-.285,.093,.093,1.4))
    return m


def shells():
    m=Mesh("dfCaptainsShells")
    for i,s in enumerate((-1,1)):
        b=f"UShoulder{i}"
        hinge=(-.094*s,.065,.019)
        oval(m,b,"UVerdigris",(.013,-.017,0),(.296,.194,.279),10,4)
        for j in range(8):
            a=pi*(j-3.5)/7
            dx=s*(.096+.284*cos(a))
            rim=(dx,.12-.038*abs(j-3.5),.291*sin(a))
            curve(m,b,["UShell","UShell" if j%2 else "UPearl","USalmon"],
                  [hinge,(dx*.45,.22-.012*abs(j-3.5),rim[2]*.6),rim,
                   (rim[0]+.018*s,rim[1]-.035,rim[2]*1.08)],[.033,.065,.079,.034],6)
        for j in range(4):
            stud(m,b,(.06+j*.037)*s,-.102+j*.063,.255-j*.009,.038,"UPearl")
    return m


def stowaway():
    m=Mesh("dfLittleCrab")
    b="UCrab"
    oval(m,b,"UCoral",(0,0,0),(.121,.066,.093),10,5)
    for i,s in enumerate((-1,1)):
        for j in range(3):
            a=(.075*s,-.01,-.061+.046*j)
            bend=((.161-.009*j)*s,-.001,.061*(j-1))
            end=(.143*s,-.08,.076*(j-1))
            curve(m,b,"USalmon",[a,bend,end],[.019,.016,.005])
        m.stem(b,"UCoral",(.058*s,.027,.068),(.061*s,.074,.078),.013,.012)
        oval(m,b,"USeam",(.062*s,.073,.082),(.018,.019,.017),6,3)
        b2=f"UClaw{i}"
        curve(m,b2,"UCoral",[(.076*s,0,.053),(.146*s,.049,.102),(.153*s,.129,.111)],[.023,.047,.019])
        curve(m,b2,"USalmon",[(.133*s,.051,.112),(.102*s,.087,.117),(.116*s,.113,.123)],[.023,.022,.004])
    return m


def anchor():
    m=Mesh("dfCaptainsAnchor")
    b="UBlade"
    barrel(m,b,["UBrass","UOak","UBrass","UDark","USilver","UDark","UEdge"],9,
           (-.265,.029,.029,0),(-.196,.07,.07,0),(.162,.047,.047,0),(.223,.061,.061,0),
           (.754,.049,.049,0),(.811,.06,.06,0),(.985,.082,.082,0),(1.113,.022,.022,0))
    for s in (-1,1):
        curve(m,b,["UDark","USteel","UEdge","USilver"],
              [(0,0,.967),(.143*s,0,.944),(.268*s,0,.87),(.384*s,0,.738),(.418*s,0,.669)],
              [.079,.062,.054,.043,.024],7)
        m.stem(b,"UBrass",(0,0,.369),(.231*s,0,.369),.031,.037,6,caps="t")
        for h in (-1,1):
            m.poly(b,"USilver" if h>0 else "USteel",(.452*s,0,.565),(.53*s,0,.808),
                   (.393*s,.056*h,.743),(.256*s,0,.688))
    return m


def bell():
    m=Mesh("dfTideBell")
    b="UBell"
    m.profile(b,["UBrass","UVerdigris","URim","UVerdigris","UDark","USea","UVerdigris","UBrass","UDark"],16,
              (-.519,.237,.237),(-.508,.253,.253),(-.479,.245,.245),(-.468,.23,.23),
              (-.42,.182,.182),(-.39,.17,.17),(-.373,.167,.167),(-.211,.154,.154),
              (-.146,.106,.106),(-.119,.044,.044),caps="t")
    m.stem(b,"UBrass",(0,-.158,0),(0,.086,0),.034,.025,7,caps="t")
    m.stem("UClapper","USeam",(0,-.19,0),(0,-.578,0),.027,.019,6)
    oval(m,"UClapper","USea",(0,-.557,0),(.082,.091,.082),10,5)
    for j in range(12):
        a=tau*j/12
        m.stem(b,"UBrass",(.155*sin(a),-.314,.155*cos(a)),(.185*sin(a),-.31,.185*cos(a)),
               .026,.019,5,caps="t")
    return m


def lantern():
    m=Mesh("dfBentLantern")
    b="ULamp"
    m.profile(b,["UGrain","UBrass","UDark","URim","UBrass"],12,
              (-.372,.053,.053),(-.337,.164,.164),(-.31,.231,.231),
              (-.283,.256,.256),(-.254,.247,.247),(-.231,.214,.214),caps="bt")
    m.profile(b,["UBrass","UGrain","UVerdigris","UBrass","URim","UOak","UBrass"],12,
              (.227,.225,.225),(.255,.271,.271),(.297,.269,.269),(.32,.21,.21),
              (.413,.124,.124),(.44,.103,.103),(.476,.097,.097),(.502,.054,.054),caps="bt")
    for i in range(6):
        a=tau*i/6
        def at(y,r,angle):
            return (r*sin(a+angle),y,r*cos(a+angle))
        curve(m,b,["URim","UBrass","UVerdigris","URim"],
              [at(-.258,.218,0),at(-.18,.241,.084),at(.097,.247+.024*cos(a),.031),
               at(.205,.227,-.04),at(.271,.219,-.102)],[.031,.023,.018,.026,.039],6)
        m.stem(b,"UBrass",at(.224,.223,-.093),at(.22,.297,-.06),.041,.017,5,caps="t")
    curve(m,"UHandle","UBrass",[(.094*cos(tau*k/12),.599+.114*sin(tau*k/12),0)
          for k in range(13)],[.015]*13,5)
    return m


def cold_fire():
    m=Mesh("dfLostLight")
    m.profile("UFlame",["USea","UFire","UFire","USea"],10,(-.245,.041,.041),
              (-.137,.123,.123),(-.046,.155,.155),(.083,.091,.098,-.034,0),(.243,.005,.005,.057,0))
    for i in range(5):
        oval(m,f"USpark{i}","UFire",(0,0,0),(.024,.053,.024),6,3)
    return m


# For the light profiles and distant figures, keep the same bone names,
# boot soles, weapon points and door outline. Paint broad metal bands where
# a separate lip, rivet or barnacle would be smaller than a pixel.
def distant_watch():
    m=Mesh("dfWatchMail")
    m.profile("UChest",["UDark","USteel","URim","USteel","UEdge","UDark"],9,
              (.84,.28,.24),(1.02,.37,.29),(1.145,.401,.344),(1.22,.42,.352),
              (1.5,.463,.35),(1.64,.372,.281),(1.78,.202,.176),caps="t")
    m.profile("UHip",["USteel","ULeather","UBrass"],9,
              (.557,.437,.371),(.836,.38,.316),(.919,.38,.327),(.946,.361,.304),caps="b")
    for i,s in enumerate((-1,1)):
        leg, shin, foot=f"UThigh{i}", f"UShin{i}", f"UBoot{i}"
        m.profile(leg,"UDark",6,(-.04,.12,.13),(1,.167,.161))
        m.profile(shin,["UDark","USteel","URim","UEdge"],7,
                  (-.02,.113,.108),(.18,.131,.13),(.78,.163,.161),(.87,.161,.162),
                  (1.09,.142,.158,0,.034),caps="t")
        m.profile(foot,["USeam","UEdge","USteel"],6,(0,.125,.247,0,.094),
                  (.05,.14,.27,0,.094),(.094,.138,.25,0,.083),(.19,.117,.122),caps="bt")
        m.profile(f"UArm{i}","UDark",6,(-.085,.108,.106),(1.04,.155,.158),caps="b")
        m.profile(f"UFore{i}",["URim","USteel","UDark"],6,
                  (0,.11,.107),(.184,.127,.129),(.718,.153,.164),(1.07,.115,.121),caps="t")
        m.profile(f"UGrip{i}","ULeather",6,(-.12,.083,.09,0,.03),(0,.145,.142),
                  (.113,.099,.101),caps="bt")
        m.profile(f"UShoulder{i}",["UDark","URim","USteel","UEdge"],7,
                  (-.267,.219,.219,.086*s),(-.194,.225,.24,.087*s),
                  (-.157,.244,.241,.081*s),(.062,.199,.216,.027*s),(.136,.106,.13),caps="bt")
    for i in range(6):
        x=(i-2.5)*.134
        m.stem(f"UWeed{i//2}","UKelp" if i%2 else "UKelpTip",(x,1.61,-.232),
               (x*1.29,.31+(i%3)*.11,-.523),.103,.033,5)
    return m


def distant_helm():
    m=Mesh("dfWatchHelm")
    m.profile("UHead",["URim","USteel","USeam","URim","USteel","UEdge"],10,
              (-.223,.128,.187,0,.085),(-.194,.178,.204,0,.087),
              (-.068,.249,.303,0,.026),(.061,.271,.321,0,.025),
              (.094,.282,.322,0,.02),(.207,.189,.199),(.251,.091,.099),caps="bt")
    curve(m,"UHead","URim",[(0,.03,-.27),(0,.27,-.106),(0,.295,.094),(0,.082,.342)],
          [.027,.04,.048,.047],5)
    for i in (-1,1):
        m.poly("UHead","UFire",(.057*i,-.043,.35),(.092*i,.041,.351),(.126*i,.045,.35),
               (.107*i,-.043,.35),light=13)
    return m


def distant_sentinel():
    m=Mesh("dfWatchShield")
    barrel(m,"UChest",["URim","USea"],7,(.321,.14,.14,1.413),
           (.401,.121,.121,1.413),(.436,.055,.055,1.413))
    for i in range(5):
        x=(i-2)*.17
        def edge(side,back,roof):
            u=x+.085*side
            return (u,1.538-abs(u)*.914 if roof else .03,.05*back)
        for k in (-1,1):
            m.poly("UShield","UOak" if i%2 else "UWood",edge(-1,k,0),edge(1,k,0),
                   edge(1,k,1),edge(-1,k,1))
    for s in (-1,1):
        m.stem("UShield","UVerdigris",(.418*s,.028,0),(.418*s,1.15,0),.054,.05,5)
        m.stem("UShield","UBrass",(.429*s,1.14,.019),(0,1.55,.019),.054,.04,5)
    for i in range(3):
        y=.173+.435*i
        m.stem("UShield","UBrass" if i==1 else "UVerdigris",(-.423,y,.055),(.423,y,.055),
               .047,.047,5)
    barrel(m,"UShield","URim",7,(.053,.142,.142,.9),(.118,.078,.078,.9),caps="t")
    curve(m,"UKnocker","UBrass",[(.119*cos(tau*i/8),.799+.119*sin(tau*i/8),.146)
          for i in range(9)],[.021]*9,4)
    return m


def distant_crest():
    m=Mesh("dfWatchCrown")
    for i in range(5):
        z=(i-2)*.101
        y=.705-.069*abs(i-2)
        x=.055*sin(2.38*i)
        m.stem("UHead","USalmon" if i%2 else "UCoral",(0,.188,z),(x,y,z*1.62),.07,.021,5)
        side=i%2*2-1
        m.stem("UHead","UCoral",(x,.36,z*1.2),(x+.13*side,y-.09,z*1.3),.045,.024,4)
        m.stem("UBeard","UKelp" if i%2 else "UKelpTip",(z,-.14,.219),
               (z*1.4,-.56+.05*abs(i-2),.336),.058,.019,5)
    return m


def distant_captain():
    m=Mesh("dfWatchBell")
    for side,s in enumerate((-1,1)):
        for i in range(5):
            angle=(i-2)*.585
            m.stem(f"UShoulder{side}","UShell" if i%2 else "UPearl",(.05*s,.108,0),
                   ((.155+.24*cos(angle))*s,.163-.029*abs(i-2),.328*sin(angle)),.066,.116,5,caps="t")
    m.profile("UBell",["UBrass","UVerdigris","USea","USteel","URim"],9,
              (-.516,.237,.237),(-.473,.242,.242),(-.419,.18,.18),(-.384,.17,.17),
              (-.19,.152,.152),(-.121,.048,.048),caps="t")
    m.stem("UBell","UBrass",(0,-.16,0),(0,.085,0),.035,.027,6)
    m.stem("UClapper","USeam",(0,-.19,0),(0,-.578,0),.026,.024,5)
    oval(m,"UClapper","USea",(0,-.557,0),(.085,.092,.085),6,3)
    barrel(m,"UChest","UBrass",8,(.35,.113,.113,1.33),(.394,.078,.078,1.33),caps="t")
    oval(m,"UCrab","UCoral",(0,0,0),(.097,.057,.083),6,4)
    for i,s in enumerate((-1,1)):
        m.stem(f"UClaw{i}","USalmon",(.048*s,.012,0),(.144*s,.088,.051),.022,.04,5,caps="t")
    return m


if __name__=="__main__":
    export("DFUndertow.inc",[helmet(),cuirass(),drowned_sun(),chausses(),arms(),spaulders(),sword(),door(),kelp(),
                              crest(),wheel(),shells(),stowaway(),anchor(),bell(),lantern(),cold_fire(),
                              distant_watch(),distant_helm(),distant_sentinel(),distant_crest(),distant_captain()])
