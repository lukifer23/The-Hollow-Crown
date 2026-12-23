"""Portrait-scale tailoring. Keep the job's silhouette in dress*, add detail up close."""
from math import cos, sin, tau
from sculpt import Mesh
from plaits import lock, fringe
from wardrobe import badge

NECK, CHEST = "NECK","RIBS"


def bobbin(m, joint, x,y,z,r,clasp="TRIM"):
    m.stem(joint,"BRASS",(x,y,z-.033),(x,y,z),r*1.1,r,7,"t")
    m.stem(joint,clasp,(x,y,z),(x,y,z+.019),r*.711,r*.585,6,"t")


def flower(m, joint, x, y, z, r, color):
    for i in range(5):
        a=tau*i/5+.31
        def petal(t,d,h):
            return (x+d*r*sin(t),y+d*r*cos(t),z+r*h)
        m.poly(joint,color,(x,y,z),petal(a-.53,.683,.31),petal(a,1,.23),
               petal(a+.53,.684,.31),light=11+i%3)
    bobbin(m,joint,x,y,z+.014,r*.344)


def sideburn(m,s,long=False):
    end=1.365 if long else 1.534
    lock(m,[(s*.173,1.819,.092,.113,.067),(s*.212,1.708,.117,.071,.057),
            (s*.217,1.593,.106,.044,.026),(s*.206,end,.136,0,0)],(s*.77,0,1))


def lapels(m, color, clasp):
    for s in (-1,1):
        m.poly(CHEST,color,(s*.214,1.298,.047),(s*.177,1.331,.098),
               (s*.144,1.247,.178),(0,1.158,.194),(s*.194,1.204,.149),light=10-s)
        m.poly(CHEST,"BRASS",(s*.197,1.286,.128),(s*.151,1.211,.175),
               (0,1.125,.205),(s*.14,1.239,.179),light=10)
    badge(m,CHEST,0,1.132,.201,.054,clasp)


def windblown(m, s, fall, full=False):
    # Root inside the band, curl past it above one eyebrow, taper
    # behind a temple. The short locks stay well clear of glasses.
    bend=s*.016 if full else 0
    lock(m,[(s*.17,1.78,.18,.075,.04),
            (s*.2,1.711,.17,.045,.042),
            (s*.174,1.64,.161,.031,.031),
            (s*.198+bend,fall,.114,0,0)],(s*.58,0,.87))
    if full:
        lock(m,[(s*.213,1.685,.13,.072,.053),
                (s*.26,1.612,.109,.068,.054),
                (s*.251,1.541,.106,.05,.043),
                (s*.325,fall-.04,.092,0,0)],(s*.7,.07,1))

def fringe_tip(m, s, drop=.041):
    lock(m,[(s*.139,1.785,.21,.086,.047),
            (s*.087,1.732,.253,.061,.035),
            (s*.002,1.717,.25,.035,.021),
            (-s*.06,1.746-drop,.244,0,0)])
    lock(m,[(-s*.081,1.758,.22,.052,.04),
            (-s*.123,1.731,.226,.042,.026),
            (-s*.156,1.672,.184,0,0)],(-s*.39,.04,1),bright=False)


def orrin(m):
    # A fur-edged blue cap and a white beard combed into three points.
    for i in range(-2,3):
        x=.071*i
        y=1.101+abs(i)*.068
        lock(m,[(x,1.462,.182,.061,.06),(x*.946,1.372,.264,.077,.039),
                (x*.721,y+.096,.294-.013*abs(i),.046,.043),
                (x*.666,y,.346,0,0)],(i*.4,0,1))
    for s in (-1,1):
        sideburn(m,s,True)
        lock(m,[(0,1.511,.236,.026,.028),(s*.065,1.504,.266,.051,.046),
                (s*.136,1.468,.232,.034,.049),(s*.2,1.535,.195,0,0)])
        lock(m,[(s*.03,1.69,.236,.017,.021),(s*.126,1.718,.208,.028,.026),
                (s*.164,1.704,.185,.018,.017),(s*.222,1.717,.159,0,0)])
        m.stem(CHEST,"TRIM",(s*.216,1.284,.082),(s*.267,.881,.085),.016,.022,5)
    m.profile(NECK,"TRIM",10,(1.788,.413,.39),(1.81,.416,.395))
    # A tiny brass bell on the brim.
    m.profile(NECK,["BRASS","TRIM","BRASS"],7,(1.836,.092,.071,-.1,.32),
              (1.881,.061,.059,-.1,.321),(1.94,.051,.049,-.1,.315),
              (1.968,.003,.001,-.1,.309),caps="b")
    bobbin(m,NECK,-.1,1.827,.371,.024)
    m.profile(CHEST,["DEEP","WOOL"],10,(1.081,.309,.206),
              (1.177,.382,.219),(1.322,.241,.158),caps="t")


def talla(m):
    # A bronze-bound apron, blue steel tongs, soot and tied-up curls.
    fringe(m,True)
    for s in (-1,1):
        sideburn(m,s)
        for i in range(3):
            x,z=s*(.219+.017*i),.074-.156*i
            y=1.68+.059*i
            m.profile(NECK,["HAIR","HAIRLIGHT"],6,(y-.154,.031,.057,x,z),
                      (y,.112,.123,x,z),(y+.087,.05,.041,x,z))
        bobbin(m,NECK,s*.24,1.505,.092,.034)
        m.stem(CHEST,"BRASS",(s*.107,1.134,.216),(s*.127,1.206,.196),.017,.017,5)
        m.profile("ARM_R" if s>0 else "ARM_L",["SKIN","WOOL","DEEP"],7,
                  (.945,.094,.101,s*.285,0),(1.131,.124,.124,s*.285,0),
                  (1.169,.13,.134,s*.282,0),(1.187,.125,.12,s*.274,0))
    for x,y,z in [(-.121,1.548,.217),(-.149,1.525,.187),(-.132,1.521,.2)]:
        m.poly(NECK,"LEATHER",(x-.017,y,z),(x+.014,y-.012,z+.012),
               (x+.009,y+.004,z+.013),light=8)
    m.profile(NECK,"COLLAR",9,(1.736,.292,.272),(1.796,.297,.282))
    bobbin(m,NECK,.169,1.792,.248,.058,"GEM")
    m.stem(CHEST,"MAIL_PLATE",(-.113,.798,.239),(.101,1.013,.181),.025,.032,5)
    m.stem(CHEST,"MAIL_PLATE",(-.054,.761,.226),(.172,.947,.169),.025,.03,5)
    m.poly(CHEST,"POUCH",(-.221,.842,.227),(.223,.842,.227),
           (.219,.934,.222),(-.227,.934,.222),light=10)


def marn(m):
    fringe_tip(m,-1,.054)
    for s in (-1,1):
        windblown(m,s,1.55,True)
        sideburn(m,s,True)
        for k in range(3):
            x=s*(.179+.04*k)
            y=1.681-.029*k
            m.profile(NECK,["HAIR","HAIRLIGHT"],7,(y-.116,.06,.051,x,-.037*k),
                      (y,.101,.097,x,-.025*k),(y+.115,.054,.066,x,-.02*k))
        m.stem(CHEST,"COLLAR",(s*.182,1.314,.078),(0,1.239,.19),.046,.056,6)
    m.profile(NECK,"COLLAR",10,(1.757,.307,.291),(1.826,.309,.305))
    flower(m,NECK,.204,1.805,.243,.11,"IVORY")
    m.poly(CHEST,"COLLAR",(-.182,1.148,.205),(.18,1.148,.205),
           (0,1.268,.211),light=12)
    m.poly(CHEST,"DEEP",(-.091,1.155,.209),(.137,1.224,.213),
           (.099,1.109,.227),light=12)
    flower(m,CHEST,-.101,.97,.216,.057,"WOOL")


def vico(m):
    for s in (-1,1):
        sideburn(m,s,True)
        m.stem(NECK,"TRIM",(s*.266,1.586,.072),(s*.273,1.399,.056),.018,.024,5,"t")
        bobbin(m,NECK,s*.273,1.402,.077,.049,"GEM")
        lock(m,[(s*.068,1.424,.139,.031,.039),(s*.062,1.394,.202,.056,.045),
                (s*.024,1.34,.181,.044,.038),(s*.044,1.276,.221,0,0)])
    lapels(m,"TRIM","GEM")
    for i in range(11):
        a=i*tau/11
        x,z=.329*sin(a),.317*cos(a)
        m.stem(NECK,"COLLAR",(x,1.867,z),(x*.85,1.986,z*.85),.031,.047,4)
    for i in range(5):
        bobbin(m,CHEST,.091*(i-2),.952+.026*abs(i-2),.22-.066*abs(i-2),.043,"BRASS")


def len_flock(m):
    # A stray lock and an unruly curl left by the fleece collar.
    fringe_tip(m,1,.086)
    windblown(m,1,1.547,True)
    windblown(m,-1,1.481,True)
    # A linen cloak with a collar of spring fleece.
    for i in range(12):
        a=tau*i/12
        x,z=.274*sin(a),.205*cos(a)
        y=1.268-.046*cos(a)
        m.profile(CHEST,"IVORY",6,(y-.114,.056,.06,x,z),(y,.127,.106,x,z),
                  (y+.095,.054,.052,x,z),caps="bt")
    for i in range(5):
        m.poly(NECK,"COLLAR",(.144,1.881,.26),(.24+.034*i,1.956+.051*i,.208),
               (.191+.031*i,1.987+.038*i,.176),light=9+i)
    badge(m,CHEST,0,1.163,.313,.071,"WOOL")


def pip(m):
    # Static from the lenses stands the hair up in a fan behind the ears.
    fringe_tip(m,-1,.072)
    for s in (-1,1):
        windblown(m,s,1.515,True)
        lock(m,[(s*.175,1.722,.046,.057,.046),
                (s*.268,1.688,.04,.055,.05),
                (s*.343,1.759,.032,0,0)],(s*.12,.2,1))
    for s in (-1,1):
        # Protective amber glasses pushed up over the forehead.
        # A leather band and a brass hinge carry each rim around the temple.
        m.stem(NECK,"POUCH",(s*.254,1.838,.283),(s*.294,1.78,-.023),.041,.039,5)
        m.stem(NECK,"BRASS",(s*.26,1.84,.243),(s*.267,1.839,.304),.046,.043,5,"t")
        bobbin(m,NECK,s*.139,1.838,.313,.127,"MAIL_PLATE")
        # The turned brass lip catches the sky under the curved lens.
        def rim(k,r):
            t=tau*(k+.5)/10
            return (s*(.139+r*cos(t)),1.838+r*sin(t),.316)
        for k in range(10):
            m.poly(NECK,"BRASS",rim(k,.115),rim(k+1,.115),rim(k+1,.091),
                   rim(k,.091),light=(11,13,12,8,7,11,14,15,13,10)[k])
        m.poly(NECK,"IVORY",(s*.15-.061,1.879,.333),
               (s*.15+.013,1.898,.333),(s*.15-.047,1.836,.335),light=14)
        m.stem("ARM_L" if s<0 else "ARM_R","TRIM",(s*.29,1.066,0),(s*.284,1.194,0),.118,.136,6)
    m.stem(NECK,"POUCH",(-.046,1.839,.309),(.046,1.839,.309),.021,.019,5)
    m.stem(CHEST,"POUCH",(-.122,.763,.195),(.031,.983,.198),.022,.031,5)
    m.stem(CHEST,"MAIL_PLATE",(-.033,1.034,.21),(.101,.938,.208),.053,.049,5,"bt")
    m.profile(CHEST,"COLLAR",9,(1.236,.231,.193),(1.343,.214,.176),caps="t")


def pince_nez(m):
    # Align both rims with the iris instead of the lower cheek.
    m.stem(NECK,"BRASS",(-.025,1.633,.267),(.025,1.633,.267),.01,.01,4)
    for s in (-1,1):
        m.stem(NECK,"BRASS",(s*.179,1.637,.242),(s*.228,1.621,.044),.009,.01,4)
        sideburn(m,s,True)


def una(m):
    pince_nez(m)
    lapels(m,"DEEP","TRIM")
    for s in (-1,1):
        for i in range(3):
            y=1.504-.149*i
            x=s*(.268+.019*(i%2))
            m.stem(NECK,"HAIRLIGHT" if i%2 else "HAIR",
                   (x,y+.106,.062),(x-.026*s,y-.117,.105),.071,.056,6,"bt")
        m.stem(CHEST,"IVORY",(s*.067,.722,.241),(s*.194,1.057,.229),.039,.059,6,"t")
        m.stem(CHEST,"COLLAR",(s*.134,.883,.242),(s*.153,.936,.24),.057,.06,6)
    m.profile(NECK,"DEEP",9,(1.814,.415,.399),(1.837,.409,.394))
    for i in range(5):
        a=(i-2)*.51
        badge(m,NECK,.26*sin(a),1.952,.269*cos(a),.041,"IVORY")


def fen(m):
    m.stem(NECK,"DEEP",(0,2,.036),(0,2.107,-.202),.129,.091,6)
    for k in range(4):
        x=(k-2)*.039
        m.stem(NECK,"COLLAR",(x,1.988,-.109),(x,2.194,-.409),.058,.017,5,"t")
    for s in (-1,1):
        m.stem(NECK,"BRASS",(s*.176,1.733,.262),(s*.212,1.495,.183),.022,.011,5)
        for j in range(3):
            m.poly(NECK,"IVORY",(s*.17,1.815,.256),(s*(.253+.056*j),1.968-.062*j,.197),
                   (s*.254,1.85-.014*j,.252),light=12-j)
        # Segmented steel pauldrons follow the upper arms.
        arm="ARM_L" if s<0 else "ARM_R"
        m.profile(arm,["BRASS","MAIL_PLATE","IVORY","MAIL_PLATE"],7,
                  (1.077,.141,.147,s*.319),(1.115,.143,.151,s*.327),
                  (1.214,.149,.161,s*.315),(1.239,.141,.158,s*.309),
                  (1.321,.109,.117,s*.266),caps="t")
        bobbin(m,arm,s*.382,1.156,.141,.035)
    m.profile(CHEST,["MAIL_PLATE","BRASS","MAIL_PLATE"],9,(.956,.241,.192),
              (1.201,.292,.236),(1.237,.281,.239),(1.283,.231,.185))
    badge(m,CHEST,0,1.133,.226,.112,"WOOL")
    badge(m,NECK,0,1.814,.314,.075,"COLLAR")
    m.profile(CHEST,"COLLAR",9,(1.261,.258,.211),(1.376,.181,.173),caps="t")


def ivi(m):
    fringe_tip(m,1,.045)
    for s in (-1,1):
        windblown(m,s,1.43)
        lock(m,[(s*.236,1.692,.04,.1,.082),
                (s*.299,1.527,.009,.096,.096),
                (s*.27,1.34,.136,.089,.087),
                (s*.33,1.196,.161,0,0)],(s*.51,.01,1))
    for i in range(9):
        a=(i-4)*.427
        flower(m,NECK,.286*sin(a),1.789+.018*(i%2),.303*cos(a),.082 if i==4 else .06,
               "COLLAR" if i%2 else "IVORY")
    for s in (-1,1):
        lock(m,[(s*.231,1.641,-.09,.11,.071),(s*.259,1.494,.038,.096,.056),
                (s*.218,1.281,.192,.09,.07),(s*.148,.947,.197,0,0)],(s*.42,.3,.93))
        m.poly(CHEST,"IVORY",(0,1.066,.22),(s*.21,1.242,.157),(s*.118,1.327,.117),
               (0,1.227,.18),light=10)
        for i in range(2):
            x=s*(.061+.073*i)
            m.poly(CHEST,"COLLAR",(x,.924,.164),(x-.04,1.104,.183),
                   (x-.028,1.028,.189),light=11)
    flower(m,CHEST,.084,1.204,.217,.091,"TRIM")


def veil(m):
    for s in (-1,1):
        sideburn(m,s)
        m.stem(NECK,"GEM",(s*.197,1.752,.301),(s*.23,1.401,.19),.014,.019,4)
        m.stem(NECK,"DEEP",(s*.19,1.77,.281),(s*.239,1.261,.193),.041,.081,6)
        m.stem(NECK,"GEM",(s*.219,1.744,.285),(0,1.809,.361),.014,.016,5)
        for i in range(3):
            m.poly(CHEST,"COLLAR",(.091*s,1.211-i*.079,.191),(0,1.154-i*.079,.223),
                   (.112*s,1.138-i*.079,.169),light=11-i)
    badge(m,NECK,0,1.821,.35,.049,"GEM")


def ama(m):
    fringe(m,True)
    # The apple grower carries ripe fruit wrapped in white linen.
    for s in (-1,1):
        m.stem(CHEST,"IVORY",(s*.135,1.309,.097),(0,1.204,.19),.052,.092,5)
    for i in range(4):
        x=.121*(i-1.5)
        y=.78+.051*(i%2)
        m.profile(CHEST,"COLLAR" if i%3 else "TRIM",7,(y-.081,.03,.02,x,.189),
                  (y,.089,.092,x,.194),(y+.072,.057,.053,x,.195),caps="t")
        m.stem(CHEST,"LEATHER",(x,y+.072,.196),(x+.027,y+.13,.207),.014,.01,4)
    m.profile(CHEST,"IVORY",8,(.55,.16,.094,0,.191),(.751,.26,.112,0,.216))
    flower(m,NECK,.207,1.934,.246,.113,"COLLAR")


def orla(m):
    pince_nez(m)
    fringe(m,True)
    for s in (-1,1):
        m.stem(NECK,"BRASS",(s*.188,1.623,.237),(s*.228,1.456,.21),.009,.013,4)
        bobbin(m,NECK,s*.236,1.456,.222,.03)
        m.stem(CHEST,"LEATHER",(s*.066,.939,.21),(s*.157,1.108,.219),.03,.022,5)
        bobbin(m,CHEST,s*.157,1.109,.249,.056,"MAIL_PLATE")
    badge(m,NECK,.092,1.882,.29,.073,"GEM")


def nim(m):
    for s in (-1,1):
        sideburn(m,s,True)
        m.stem(NECK,"TRIM",(s*.228,1.82,.223),(s*.249,1.388,.129),.014,.011,5)
        badge(m,NECK,s*.245,1.417,.147,.041,"GEM")
        m.stem(CHEST,"POUCH",(s*.201,1.251,.156),(s*.11,.932,.164),.047,.036,5)
    lapels(m,"BRASS","GEM")
    m.stem(CHEST,"TRIM",(-.172,.739,.132),(.254,.961,.211),.108,.088,8,"bt")
    for i in range(7):
        a=i*tau/7
        x,z=.325*sin(a),.323*cos(a)
        m.stem(NECK,"TRIM",(x,1.913,z),(x*.966,1.981,z*.98),.021,.033,5)


def yara(m):
    fringe(m)
    for s in (-1,1):
        sideburn(m,s,True)
        m.profile(NECK,["COLLAR","IVORY","IVORY"],6,
                  (1.207,.093,.097,s*.328,.047),(1.259,.083,.094,s*.327,.033),
                  (1.337,.077,.065,s*.333,.028),(1.421,.018,.021,s*.34,.028),caps="b")
        m.stem(NECK,"IVORY",(s*.303,1.807,.102),(s*.317,1.662,.176),.059,.057,6,"t")
        bobbin(m,NECK,s*.316,1.671,.216,.061,"COLLAR")
    m.profile(CHEST,["IVORY","COLLAR","IVORY"],9,(1.213,.289,.205),
              (1.269,.324,.238),(1.34,.281,.218),(1.411,.214,.194),caps="t")
    badge(m,NECK,0,1.899,.319,.088,"COLLAR")
    for i in range(5):
        x=.133*cos(i*tau/5)
        z=.133*sin(i*tau/5)
        m.stem(NECK,"IVORY",(x*.33,2.076,z*.33),(x*.58,2.161,z*.58),.057,.046,6,"t")


def eda(m):
    for s in (-1,1):
        sideburn(m,s)
        bobbin(m,NECK,s*.243,1.49,.123,.044,"COLLAR")
        m.stem(NECK,"BRASS",(s*.246,1.456,.13),(s*.258,1.376,.14),.01,.01,4)
        badge(m,NECK,s*.258,1.354,.146,.047,"GEM")
    flower(m,NECK,-.252,1.877,.216,.087,"COLLAR")
    m.stem(CHEST,"LEATHER",(-.228,1.283,.13),(.215,.89,.214),.045,.039,5)
    for i in range(3):
        x=.114*i-.147
        m.stem(CHEST,"BRASS",(x,.708,.271),(x+.042,.949,.26),.013,.021,4,"t")
    m.stem(CHEST,"POUCH",(-.224,.763,.23),(.187,.763,.23),.068,.064,4,"bt")
    bobbin(m,CHEST,-.17,.781,.32,.037)


def jory(m):
    for s in (-1,1):
        sideburn(m,s)
        m.stem(NECK,"HAIR",(0,1.531,.259),(s*.207,1.409,.249),.046,.087,7,"t")
        m.stem(CHEST,"COLLAR",(s*.178,1.167,.198),(s*.044,.972,.192),.039,.061,4)
    for i in range(7):
        x=(i-3)*.059
        bobbin(m,NECK,x,1.905,.261-x*x,.023,"GEM" if i==0 else "IVORY")
    badge(m,CHEST,0,.991,.222,.083,"TRIM")


def bess(m):
    for s in (-1,1):
        windblown(m,s,1.485,True)
        lock(m,[(s*.215,1.687,-.043,.082,.103),
                (s*.236,1.604,.012,.076,.072),
                (s*.253,1.518,.054,.055,.062),
                (s*.187,1.487,.126,0,0)],(s*.72,.08,1))
        x=.124*s
        # Paired lenses, copper rims and the reflected furnace.
        m.stem(NECK,"BRASS",(x,1.85,.259),(x,1.85,.34),.122,.112,10,"t")
        m.stem(NECK,"GEM",(x,1.85,.341),(x,1.85,.361),.092,.082,10,"t")
        bobbin(m,NECK,x-.025,1.887,.363,.021,"IVORY")
        bobbin(m,NECK,.235*s,1.43,.127,.047,"TRIM")
        m.stem(NECK,"TRIM",(s*.245,1.417,.125),(s*.264,1.322,.137),.011,.031,5,"t")
    m.stem(NECK,"BRASS",(-.04,1.852,.331),(.04,1.852,.331),.019,.019,4)
    m.stem(NECK,"HAIRLIGHT",(-.258,1.811,.18),(-.126,1.671,.244),.049,.005,6)
    for i in range(3):
        x=-.141+.11*i
        m.stem(CHEST,"BRASS",(x,.719,.246),(x-.05,1.052,.25),.02,.013,5,"t")
        bobbin(m,CHEST,x-.05,1.045,.25,.039,("GEM","IVORY","LIP")[i])
    m.stem(CHEST,"POUCH",(-.229,.83,.262),(.179,.83,.262),.065,.071,6,"bt")


def kit(m):
    fringe_tip(m,-1,.047)
    for s in (-1,1):
        windblown(m,s,1.564,True)
    for i in range(5):
        x=(i-2)*.114
        y=1.88-.315*x*x
        m.profile(NECK,["HAIR","HAIRLIGHT","HAIR"],6,(y-.04,.1,.123,x,.136),
                  (y+.06,.14,.159,x,.133),(y+.155,.108,.124,x+.06,.085),
                  (y+.155,.023,.038,x+.193,-.113),caps="bt")
    m.stem(NECK,"TRIM",(-.26,1.871,.18),(-.328,2.044,.27),.057,.009,4,"t")
    for i in range(5):
        bobbin(m,CHEST,.033*i-.107,1.138-.037*i,.238,.026,"TRIM")
    badge(m,CHEST,-.118,1.18,.243,.089,"GEM")
    m.poly(CHEST,"COLLAR",(.115,1.241,.213),(.311,1.081,.207),(.192,.954,.221),light=12)


def hobb(m):
    for s in (-1,1):
        sideburn(m,s,True)
        # The split beard leaves his mouth and lower lip free to speak.
        lock(m,[(s*.161,1.544,.138,.069,.064),
                (s*.184,1.431,.158,.071,.075),
                (s*.128,1.318,.205,.064,.045),
                (s*.044,1.246,.223,0,0)],(s*.45,0,.93))
        m.stem(NECK,"HAIRLIGHT",(s*.036,1.533,.251),(s*.133,1.508,.234),.024,.031,5,"bt")
        m.stem(NECK,"HAIR",(s*.133,1.508,.234),(s*.202,1.554,.202),.032,.004,6,"t")
        for i in range(3):
            bobbin(m,CHEST,s*.186,.814+i*.058,.246,.014)
    badge(m,NECK,-.195,1.945,.234,.067,"GEM")
    m.stem(NECK,"TRIM",(-.216,1.967,.214),(-.41,2.163,.117),.051,.021,5,"t")
    for k in range(3):
        m.stem(NECK,"TRIM",(-.271-k*.051,2.023+k*.052,.159),
               (-.421-k*.054,2.037+k*.077,.135),.033,.007,4,"t")
    badge(m,CHEST,0,1.105,.264,.053,"BRASS")


def iris(m):
    windblown(m,-1,1.53,True)
    fringe_tip(m,1,.021)
    for s in (-1,1):
        bobbin(m,NECK,s*.226,1.485,.097,.036,"TRIM")
        bobbin(m,NECK,s*.237,1.411,.101,.024,"GEM")
    # Three wraps of line lashed with a blue-green cord.
    def strand(i,k):
        t=tau*i/12
        return (-.174+(.092+.036*k)*cos(t),1.081+(.253+.033*k)*sin(t),.253-.087*sin(t))
    for k in (0,1,2):
        for i in range(12):
            m.stem(CHEST,"BRASS" if k==1 else "TRIM",strand(i,k),strand(i+1,k),.018,.017,5)
    for y in (.942,.974,1.006):
        m.stem(CHEST,"GEM",(-.16,y,.302),(-.025,y,.302),.018,.019,5,"bt")
    flower(m,NECK,-.235,1.81,.174,.079,"IVORY")
    badge(m,CHEST,.147,1.045,.239,.048,"TRIM")


def tansy(m):
    for s in (-1,1):
        sideburn(m,s)
        for h in (1.85,1.9):
            m.stem(NECK,"BRASS",(s*.266,1.662,.025),(s*.215,h,.176),.015,.021,5,"t")
        bobbin(m,NECK,s*.291,1.609,.164,.042,"GEM")
    fringe_tip(m,-1,.031)
    for i in range(4):
        a=i*.085-.124
        m.stem(NECK,"TRIM",(a,1.876,.264),(a+.084,1.895,.214),.018,.018,5)
    flower(m,NECK,.184,1.894,.197,.082,"TRIM")
    badge(m,CHEST,-.103,1.136,.233,.048,"GEM")
    for i in range(4):
        bobbin(m,CHEST,.027+i*.051,.836,.231,.012,"BRASS")


def joss(m):
    for s in (-1,1):
        sideburn(m,s,True)
        for k in (0,1):
            m.stem(NECK,"HAIRLIGHT",(s*.035,1.497,.238),(s*(.147+.037*k),1.456-.026*k,.212),
                   .024,.031,5,"t")
        m.stem(CHEST,"IVORY",(s*.246,1.29,.159),(s*.127,1.224,.227),.052,.033,6,"t")
    # The ladder and two crossbars of the old landing.
    for x in (-.021,.021):
        m.stem(NECK,"TRIM",(x,1.895,.358),(x,1.973,.321),.009,.009,5,"bt")
    for y in (1.911,1.947):
        z=.357-.52*(y-1.895)
        m.stem(NECK,"BRASS",(-.041,y,z),(.041,y,z),.009,.009,5,"bt")
    for y in (.957,1.159):
        bobbin(m,CHEST,0,y,.265,.037,"BRASS")


def brock(m):
    for s in (-1,1):
        sideburn(m,s,True)
        # Two knitted eyes and a beak on the front of the hood.
        bobbin(m,NECK,s*.082,1.905,.326,.047,"IVORY")
        for k in (0,1):
            m.stem(NECK,"HAIRLIGHT",(s*(.05+.05*k),1.418-.05*k,.262),
                   (s*(.062+.034*k),1.286-.035*k,.252),.026,.006,5,"t")
    m.stem(NECK,"BRASS",(0,1.879,.33),(0,1.829,.352),.026,.004,5,"t")
    # A ball of yellow wool in the shawl, with one needle to spare.
    for y,r in ((.93,.052),(.966,.071),(1.004,.049)):
        m.stem(CHEST,"TRIM",(-.166,y-.02,.268),(-.166,y+.02,.268),r,r,8,"bt")
    m.stem(CHEST,"IVORY",(-.226,.89,.275),(-.082,1.1,.31),.011,.006,4,"t")
    badge(m,CHEST,.135,1.182,.281,.052,"GEM")


def sedge(m):
    fringe_tip(m,-1,.03)
    windblown(m,1,1.6)
    # A copper earpiece like her sister's, on a bootlace round her neck.
    m.stem(CHEST,"BRASS",(.02,1.12,.262),(.02,1.12,.292),.055,.045,8,"bt")
    for s in (-1,1):
        m.stem(CHEST,"LEATHER",(.02,1.16,.26),(s*.15,1.31,.2),.012,.012,4)
    for s in (-1,1):
        m.stem(NECK,"BRASS",(s*.235,1.6,.02),(s*.262,1.565,.02),.02,.016,6,"bt")
    badge(m,CHEST,-.16,1.2,.252,.045,"GEM")


def pollard(m):
    for s in (-1,1):
        sideburn(m,s,False)
        lock(m,[(s*.03,1.69,.236,.02,.024),(s*.126,1.716,.21,.032,.028),
                (s*.164,1.702,.187,.02,.018),(s*.222,1.71,.161,0,0)])
        m.stem(NECK,"BLUSH",(s*.13,1.57,.222),(s*.13,1.57,.232),.03,.026,7,"t")
    # Three buttons, one of them lucky.
    for i,c in enumerate(("TRIM","GEM","TRIM")):
        bobbin(m,CHEST,0,1.27-.055*i,.25-.004*i,.02,c)


def dot(m):
    fringe_tip(m,1,.017)
    windblown(m,-1,1.612)
    for s in (-1,1):
        bobbin(m,NECK,s*.092,1.84,.322,.043,"IVORY")
        for x,y in ((.097,1.548),(.121,1.57),(.139,1.543)):
            m.stem(NECK,"BLUSH",(s*x,y,.219-.32*(x-.09)),(s*x,y,.228-.32*(x-.09)),.007,.006,5,"t")
    m.stem(NECK,"BRASS",(0,1.814,.33),(0,1.772,.35),.023,.004,5,"t")
    # Three toggles, the middle one replaced by a shell.
    for i,c in enumerate(("TRIM","IVORY","TRIM")):
        bobbin(m,CHEST,-.032,1.02-.13*i,.236,.031,c)
    badge(m,CHEST,-.146,1.11,.232,.045,"GEM")


def details():
    for i,make in enumerate((orrin,talla,marn,vico,len_flock,pip,una,fen,ivi,veil,ama,orla,nim,yara,eda,jory,bess,kit,hobb,iris,tansy,joss,brock,dot,sedge,pollard)):
        m=Mesh("detail"+str(i))
        make(m)
        yield m
