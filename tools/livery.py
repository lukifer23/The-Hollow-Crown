"""The road orders of Hearthvale. Garment patterns for the shared skeleton.

A second cut for the follow camera leaves out rivets, individual stitches,
and the inner layers at the cuff. Keep silhouettes and the heraldry.
"""
from math import pi, cos, sin
from sculpt import Mesh
from wardrobe import badge


def diamond(m, joint, at, w, h, color, light=12):
    x,y,z=at
    m.poly(joint,color,(x-w,y,z),(x,y-h,z),(x+w,y,z),(x,y+h,z),light=light)


def crest(m, joint, at, r, front=False, stone="FIRE"):
    x,y,z=at
    dz=1 if front else -1
    v=[(x-r,y,z),(x,y-1.42*r,z),(x+r,y,z),(x,y+1.42*r,z)]
    for i in range(4):
        m.poly(joint,stone,v[i-1],v[i],(x,y,z+r*.71*dz),light=(5,8,14,10)[i])


def plume(m, joint, a, b, w, color, edge):
    x,y,z=a
    dx=b[0]-x
    dy=b[1]-y
    k=w/(dx*dx+dy*dy)**.5
    u=(x+dx*.46,y+dy*.46,z+(b[2]-z)*.46)
    left=(u[0]+dy*k,u[1]-dx*k,u[2])
    right=(u[0]-dy*k,u[1]+dx*k,u[2])
    mid=(*u[:2],u[2]+(.035 if z>0 else -.035))
    m.poly(joint,color,a,left,b,mid,light=8)
    m.poly(joint,edge,mid,b,right,a,light=13)


def cloak(m, end, width, tip, trim, split=0):
    # Two curved panels hinged at the waist, sharing a centre line down to
    # the embroidered crest. The last rows fan out with every footfall.
    for s,hem in ((1,"HEM_R"),(-1,"HEM_L")):
        rows=[]
        for y,w,z,h in ((1.307,.221,-.217,0),(1.152,.334,-.274,0),
                        (.747,.312,-.371,0),(end+.058,width,-.485,1),
                        (end,width+.001,-.495,1)):
            row=[]
            for u,d in ((0,.002),(.57,.014),(.88,.057),(1,.073)):
                row.append((s*(u*w+(1-u)*h*split),y+tip(u)*h,z+d))
            rows.append(row)
        for i in range(len(rows)-1):
            for j in range(3):
                bone=("CAPE",hem,hem,"CAPE") if i==2 else hem if i==3 else "CAPE"
                mat=trim if i==3 else "PIPING" if j==2 else "FABRIC"
                m.poly(bone,mat,rows[i][j],rows[i+1][j],rows[i+1][j+1],rows[i][j+1],
                       light=(10,8,12)[j]+(s-1)//2)


def sash(m, a, b, w, color):
    x,y,z=a
    u,v,t=b
    m.poly("RIBS",color,(x-w,y,z),(x+w,y,z),(u+w,v,t),(u-w,v,t),light=10)


def guard(m, near):
    # Beaten enamel and brass. The owl on the back keeps watch behind you.
    cloak(m,.398,.331,lambda u:u*.192,"GILT")
    for s in (-1,1):
        plume(m,"CAPE",(s*.026,.929,-.351),(s*.254,1.132,-.324),.096,"GILT","PIPING")
        diamond(m,"CAPE",(s*.09,.929,-.378),.088,.093,"GILT")
        diamond(m,"CAPE",(s*.09,.929,-.389),.056,.058,"INK")
        diamond(m,"CAPE",(s*.085,.934,-.397),.027,.031,"FIRE")
        plume(m,"CAPE",(s*.033,.751,-.415),(s*.235,.932,-.39),.031,"GILT","PIPING")
    crest(m,"CAPE",(0,.843,-.403),.046,stone="GILT")
    m.profile("RIBS",["METAL","POLISH","METAL"],8 if near else 6,
              (.919,.227,.189),(1.072,.276,.214),(1.204,.291,.213),
              (1.289,.191,.166))
    m.profile("RIBS",["GILT","SCARLET","GILT"],10 if near else 7,
              (1.216,.307,.248),(1.245,.319,.257),
              (1.344,.276,.22),(1.377,.214,.184),caps="t")
    badge(m,"RIBS",0,1.197,.244,.096,"FIRE")
    for s,arm in ((1,"R"),(-1,"L")):
        upper="ARM_"+arm
        m.profile(upper,["GILT","METAL","POLISH","GILT"],8 if near else 5,
                  (1.075,.156,.145,s*.304),(1.103,.175,.155,s*.313),
                  (1.219,.153,.172,s*.313),(1.292,.141,.161,s*.31),
                  (1.343,.083,.107,s*.281),caps="t")
        # Winged shoulder fans should remain legible from the rear.
        for j in range(3 if near else 2):
            plume(m,upper,(s*.341,1.148-j*.028,-.146),
                  (s*(.536+j*.012),1.409-j*.094,-.19),.058,"GILT","PIPING")
        m.profile("ELBOW_"+arm,["GILT","METAL"],7 if near else 4,
                  (.744,.093,.096,s*.285,.059),(.783,.109,.11,s*.285,.055),
                  (.948,.101,.108,s*.285,.01))
        m.profile("SHIN_"+arm,["POLISH","GILT"],7 if near else 5,
                  (.13,.103,.092,s*.12),(.372,.131,.139,s*.12),(.411,.136,.134,s*.12))
        crest(m,"SHIN_"+arm,(s*.12,.359,.13),.055,True,"METAL")
        plume(m,"RIBS",(s*.01,1.038,.218),(s*.224,1.184,.204),.034,"PIPING","GILT")
        if near:
            for j in range(3):
                m.stem(upper,"GILT",(s*(.249+j*.06),1.151,.112),
                       (s*(.249+j*.06),1.151,.163),.019,.015,5,"t")
                sash(m,(s*.014,1.045-.049*j,.229),(s*.188,1.134-.047*j,.173),.016,"GILT")
            m.profile("THIGH_"+arm,["METAL","GILT","METAL"],6,
                      (.511,.152,.164,s*.136),(.557,.148,.162,s*.136),
                      (.577,.146,.162,s*.136),(.741,.144,.154,s*.136))
            m.stem("WAIST","GILT",(s*.126,.865,.141),(s*.126,.865,.188),
                   .036,.038,5,"t")
    if near:
        badge(m,"WAIST",0,.871,.198,.076,"METAL")


def post(m, near):
    # Swallowtails under a leather mailbag. The letter's wax seal is the
    # same colour as the scarf. A scroll peeks out beside the brass buckle.
    cloak(m,.586,.375,lambda u:.041-.197*(1-abs(.59-u)*2),"GILT",.115)
    m.profile("CAPE",["LEATHER","POUCH","LEATHER"],8 if near else 6,
              (.74,.209,.086,0,-.386),(.792,.259,.093,0,-.38),
              (1.008,.241,.104,0,-.324),(1.064,.236,.089,0,-.312),caps="bt")
    m.poly("CAPE","IVORY",(-.19,.836,-.493),(.19,.836,-.493),
           (.19,1.05,-.442),(-.19,1.05,-.442),light=12)
    m.poly("CAPE","GILT",(-.193,1.05,-.458),(0,.89,-.495),(.193,1.05,-.458),light=9)
    m.poly("CAPE","IVORY",(-.17,1.06,-.47),(0,.922,-.51),(.17,1.06,-.47),light=12)
    crest(m,"CAPE",(0,.924,-.521),.043,stone="SCARLET")
    m.stem("CAPE","IVORY",(-.313,1.107,-.327),(.315,1.164,-.317),.073,.073,7 if near else 5,"bt")
    m.profile("RIBS",["SCARLET","GILT","SCARLET"],9 if near else 6,
              (1.179,.214,.2),(1.255,.304,.239),(1.28,.297,.23),
              (1.382,.222,.187),caps="t")
    sash(m,(-.187,1.293,.205),(.137,.957,.213),.042,"POUCH")
    sash(m,(-.161,1.201,.221),(.166,.874,.221),.026,"LEATHER")
    badge(m,"RIBS",-.048,1.113,.224,.056,"IVORY")
    for s,k in ((1,"R"),(-1,"L")):
        m.profile("ARM_"+k,["GILT","FABRIC","POLISH"],8 if near else 5,
                  (1.036,.106,.111,s*.285),(1.061,.127,.129,s*.285),
                  (1.177,.144,.136,s*.284),(1.267,.111,.124,s*.265))
        m.stem("CAPE","LEATHER",(s*.18,1.148,-.325),(s*.233,1.153,-.322),.083,.085,6)
        m.stem("SHIN_"+k,"GILT",(s*.12,.231,0),(s*.12,.275,0),.124,.126,6)
        for j in range(2):
            plume(m,"SHIN_"+k,(s*.185,.191,-.058),
                  (s*(.289-j*.022),.339-j*.067,-.194),.041,"GILT","IVORY")
        if near:
            m.stem("ARM_"+k,"SCARLET",(s*.285,1.175,.127),(s*.285,1.175,.152),.065,.056,8,"t")
            crest(m,"ARM_"+k,(s*.285,1.176,.16),.033,True,"IVORY")
            for j in range(3):
                m.stem("CAPE","POUCH",(s*.313,1.108+s*.028,-.321),
                       (s*(.317+j*.001),1.108+s*.028,-.324),.069-.018*j,.063-.018*j,7,"t")
            m.profile("ELBOW_"+k,["SCARLET","GILT","POUCH"],6,(.711,.084,.084,s*.285,.068),
                      (.782,.096,.095,s*.285,.052),(.802,.097,.097,s*.285,.048),(.92,.096,.098,s*.285,.021))
    m.profile("WAIST","POUCH",6,(.644,.098,.088,-.216,.121),(.844,.124,.105,-.198,.128),caps="bt")
    if near:
        badge(m,"WAIST",-.198,.768,.23,.055,"SCARLET")

def glass(m, near):
    # Stained-glass tail panels, a triple prism in a hanging brass frame,
    # and asymmetric crystal sleeves that follow the wrists.
    cloak(m,.329,.43,lambda u:.218*abs(.66-u),"GILT",.047)
    for s in (-1,1):
        for i in range(2):
            m.poly("CAPE","GILT",(0,1.121-i*.071,-.315),
                   (s*.288,.959-i*.07,-.323),(s*.283,.929-i*.07,-.321),
                   (0,1.098-i*.071,-.336),light=10+i*2)
            m.poly("CAPE","GILT",(s*.282,.942-i*.069,-.325),
                   (0,.768-i*.039,-.42),(0,.796-i*.039,-.411),
                   (s*.286,.969-i*.069,-.33),light=10+i*2)
        crest(m,"CAPE",(s*.182,.939,-.382),.046)
        joint="HEM_L" if s<0 else "HEM_R"
        diamond(m,joint,(s*.277,.531,-.432),.076,.141,"PIPING")
        diamond(m,joint,(s*.277,.538,-.448),.048,.102,"GILT")
    crest(m,"CAPE",(0,.939,-.414),.093)
    # High collar and tapered bodice with a long, forked tabard.
    m.profile("RIBS",["GILT","FABRIC","POLISH"],10 if near else 6,
              (1.162,.265,.188),(1.19,.269,.197),(1.293,.327,.232),(1.377,.277,.196),caps="t")
    badge(m,"RIBS",0,1.192,.241,.094,"FIRE")
    for s,k in ((1,"R"),(-1,"L")):
        m.poly("THIGH_"+k,"LINING",(s*.01,.858,.216),(s*.211,.831,.185),
               (s*.236,.401,.178),(s*.153,.339,.196),(s*.049,.417,.187),light=9)
        plume(m,"THIGH_"+k,(s*.093,.755,.226),(s*.155,.396,.221),.034,"GILT","PIPING")
        shoulder="ARM_"+k
        m.profile(shoulder,["METAL","PIPING"],7 if near else 5,
                  (1.091,.143,.153,s*.294),(1.263,.147,.155,s*.306),
                  (1.313,.065,.092,s*.289),caps="t")
        for j in range(3 if near else 2):
            x=s*(.344+j*.062)
            m.stem(shoulder,"FIRE" if j==0 else "POLISH",
                   (x,1.19-j*.058,-.03),(x+s*.08,1.415-j*.086,-.152),.072,.006,5)
        m.profile("ELBOW_"+k,["GILT","FABRIC","LINING"],7 if near else 4,
                  (.684,.13,.121,s*.285,.075),(.724,.137,.13,s*.285,.062),
                  (.824,.106,.114,s*.285,.05),(.959,.103,.105,s*.285,.014))
        sash(m,(s*.162,1.21,.191),(s*.038,.902,.193),.012,"GILT")
        if near:
            for i in range(4):
                diamond(m,"ELBOW_"+k,(s*.285+(i-1.5)*.04,.759,.197-abs(i-1.5)*.012),.019,.039,"PIPING")
            crest(m,"ELBOW_"+k,(s*.285,.829,.175),.048,True)
            m.profile("SHIN_"+k,["GILT","LINING","POLISH"],7,
                      (.134,.093,.096,s*.12),(.162,.103,.105,s*.12),
                      (.365,.124,.137,s*.12),(.409,.135,.143,s*.12))
            for j in range(4):
                crest(m,"RIBS",(s*(.062+j*.029),.936+.056*j,.21),.019,True)
    if near:
        badge(m,"WAIST",0,.843,.217,.073,"FIRE")


def snow(m,near):
    # A white winter ruff, glacier scales and the six narrow rays of
    # Yara's compass in place of the eight-ray sun.
    cloak(m,.403,.414,lambda u:.131*u*u,"IVORY")
    for i in range(6):
        a=i*pi/3
        def mark(r,t=0):
            return (r*sin(a+t),.89+r*cos(a+t),-.41+r*cos(a+t)*.25)
        m.poly("CAPE","IVORY",mark(.046,-.336),mark(.187),
               mark(.046,.336),light=14)
        for s in (-1,1):
            m.poly("CAPE","PIPING",mark(.074),mark(.125,.328*s),mark(.121),light=12)
    crest(m,"CAPE",(0,.893,-.43),.056,stone="FIRE")
    m.profile("RIBS",["SCARLET","IVORY","FROST"],10 if near else 8,
              (1.183,.333,.264,0,-.049),(1.214,.35,.301,0,-.061),
              (1.313,.396,.325,0,-.073),(1.395,.271,.259,0,-.049),caps="t")
    n=19 if near else 12
    for i in range(n):
        a=2*pi*i/n
        x,z=.347*sin(a),.283*cos(a)-.073
        p=(x-.086*cos(a),1.277,z+.083*sin(a))
        q=(x+.086*cos(a),1.277,z-.083*sin(a))
        b=(x*1.076,1.122+i%3*.035,z*1.131)
        mid=(x*1.146,1.251,z*1.195)
        m.poly("RIBS","IVORY",p,mid,b,light=13-i%2)
        m.poly("RIBS","FROST",b,mid,q,light=8+i%3)
    for s,k in ((1,"R"),(-1,"L")):
        # Buckled sleeves under the ruff. Soft boot welts.
        m.profile("ARM_"+k,["SCARLET","LINING","FABRIC"],7 if near else 5,
                  (.987,.119,.121,s*.285),(1.024,.142,.136,s*.285),
                  (1.169,.164,.151,s*.282),(1.263,.126,.137,s*.282))
        m.profile("ELBOW_"+k,["IVORY","METAL"],7 if near else 4,
                  (.699,.114,.111,s*.285,.069),(.782,.123,.126,s*.285,.064),
                  (.969,.096,.099,s*.285,.019))
        m.profile("SHIN_"+k,["FABRIC","IVORY"],7 if near else 5,
                  (.168,.103,.113,s*.12),(.336,.123,.129,s*.12),(.42,.149,.151,s*.12))
        for j in range(3 if near else 2):
            y=1.087-.064*j
            plume(m,"RIBS",(0,y-.066,.232),(s*.213,y+.047,.157),.024,"POLISH","METAL")
        if near:
            for i in range(3):
                m.stem("ELBOW_"+k,"FIRE",(s*.383,.818+.036*i,.043),
                       (s*.428,.882+.034*i,-.032),.035,.012,4)
            m.stem("WAIST","SCARLET",(s*.111,.887,.181),(s*.231,.741,.153),.04,.055,6,"t")
            for i in range(4):
                x=s*(.129+.086*cos(i*pi/4))
                z=.13*sin(i*pi/4)
                plume(m,"SHIN_"+k,(x,.415,z),(x+.016*s,.295,z+.036),.04,"IVORY","FROST")
    badge(m,"RIBS",-.078,1.219,.301,.072,"SCARLET")


def quilt(m, near):
    # Marn's copper thread and Pip's blue flannel. Fourteen separate
    # diamonds on the middle panel change with the player's storybook.
    cloak(m,.419,.36,lambda u:.068*u*u, "BRASS")
    for sign,k in ((-1,"L"),(1,"R")):
        hem="HEM_"+k
        for i in range(3):
            x=sign*(.05+.111*i)
            y=.438+.012*i
            z=-.497+.011*i
            plume(m,hem,(x-.048,y+.134,z+.027),(x,y-.032,z-.021),.032,"POLISH","IVORY")
            if near:
                plume(m,hem,(x+.036,y+.134,z+.026),(x,y-.032,z-.023),.032,"GILT","PIPING")
                m.stem(hem,"BRASS",(x,y,z),(x+.011*sign,y-.087,z),.013,.024,4,"b")
            else:
                m.poly(hem,"BRASS",(x-.03,y,z),(x+.011*sign,y-.093,z),(x+.044,y+.09,z))
        m.profile("ARM_"+k,["METAL","PIPING","POLISH","PIPING"],8 if near else 5,
                  (.977,.103,.104,sign*.283),(1.012,.123,.129,sign*.285),
                  (1.061,.145,.143,sign*.286),(1.204,.164,.159,sign*.286),
                  (1.295,.109,.126,sign*.264),caps="t")
        m.profile("ELBOW_"+k,["BRASS","FABRIC"],6 if near else 4,
                  (.716,.119,.115,sign*.285,.061),(.763,.12,.119,sign*.285,.058),
                  (.932,.096,.099,sign*.284,.026))
        if near:
            m.profile("SHIN_"+k,["LEATHER","POLISH"],7,
                      (.167,.109,.122,sign*.12),(.339,.121,.121,sign*.12),(.409,.14,.141,sign*.12))
        else:
            m.profile("SHIN_"+k,"POLISH",4,(.338,.143,.152,sign*.12),(.407,.14,.144,sign*.12))
        diamond(m,"SHIN_"+k,(sign*.122,.355,.131),.05,.051,"GILT")
        if near:
            for y in (1.13,1.211):
                diamond(m,"ARM_"+k,(sign*.292,y,.167),.058,.047,"GILT")
            for i in range(5):
                x=sign*(.05+i*.056)
                y=1.205-.15*abs(x)
                diamond(m,"CAPE",(x,y,-.288),.019,.022,"IVORY")
    m.profile("RIBS",["LINING","FABRIC","PIPING","IVORY"],10 if near else 7,
              (.893,.245,.19),(.94,.25,.197),(1.186,.286,.222),
              (1.291,.274,.219),(1.332,.211,.178))
    # Overlapping broad pennants wrap the shoulders. One long scarf
    # crosses the chest, fixed by the little star from the bucket story.
    for sign in (-1,1):
        for k in range(3):
            x=sign*.117*k
            v=1.03+.062*k
            z=.26-.018*k*k
            plume(m,"RIBS",(x,v,z),(sign*(.112+.103*k),1.295,z-.01),
                  .101,"PIPING" if k%2 else "METAL","POLISH")
            diamond(m,"RIBS",(x,v+.066,z+.047),.027,.039,"GILT")
    m.profile("RIBS",["BRASS","POLISH","PIPING","IVORY"],11 if near else 5,
              (1.227,.263,.235),(1.254,.314,.269),(1.306,.31,.276),
              (1.349,.252,.233),(1.388,.204,.197),caps="t")
    badge(m,"RIBS",.134,1.245,.304,.079,"FIRE")


def heron(m, near):
    # The clock face closes over the sternum. Overlapping plates on
    # each cape shoulder open around a little night sky. Preserve coat dyes.
    cloak(m,.303,.413,lambda u:.17*u*u,"GILT",split=.041)
    for j in range(0,12,1 if near else 2):
        a=j*pi/6
        x=.192*sin(a)
        y=.917+.192*cos(a)
        z=-.423+(y-.917)*.261
        diamond(m,"CAPE",(x,y,z),.014,.021,"GILT")
    crest(m,"CAPE",(0,.918,-.431),.088,stone="GILT")
    crest(m,"CAPE",(0,.916,-.489),.037,stone="FIRE")
    for s,k in ((-1,"L"),(1,"R")):
        count = 6 if near else 4
        for j in range(count):
            t=j/(count-1)
            a=(s*(.032+.208*t),1.113+.115*t,-.317+.039*t)
            b=(s*(.225+.233*t),.969+.253*t,-.419+.124*t)
            plume(m,"CAPE",a,b,.061 if not near else .047 if j<4 else .04,"IVORY","BRASS" if j%2 else "PIPING")
        count = 5 if near else 3
        for j in range(count):
            u=j/(count-1)
            a=(s*(.055+.089*u),.788+.158*u,-.476+.042*u)
            b=(s*(.032+.309*u),.423+.203*u*u,-.539+.096*u*u)
            plume(m,"HEM_"+k,a,b,.047 if near else .062,"METAL" if j%2 else "PIPING","GILT")
        m.profile("ARM_"+k,["PIPING","METAL","POLISH"],8 if near else 5,
                  (.996,.114,.119,s*.284),(1.044,.139,.143,s*.285),
                  (1.206,.161,.148,s*.286),(1.292,.073,.102,s*.287),caps="t")
        m.profile("ELBOW_"+k,["BRASS","METAL","GILT"],7 if near else 5,
                  (.704,.116,.118,s*.285,.067),(.744,.109,.112,s*.285,.067),
                  (.849,.119,.121,s*.285,.046),(.884,.124,.124,s*.285,.039))
        m.profile("SHIN_"+k,["LINING","POLISH","GILT"],7 if near else 4,
                  (.16,.11,.12,s*.12),(.275,.121,.137,s*.12),
                  (.368,.134,.141,s*.12),(.4,.141,.153,s*.12))
        for j in range(3 if near else 2):
            a=(.137*s,1.223-j*.037,.215)
            b=((.369+j*.022)*s,1.387-j*.071,.134)
            plume(m,"RIBS",a,b,.041,"IVORY","BRASS" if j==0 else "PIPING")
        if near:
            for j in range(3):
                diamond(m,"ELBOW_"+k,(s*.284,.766+.039*j,.185),.022,.021,"IVORY")
            sash(m,(s*.074,1.016,.248),(s*.214,1.18,.188),.022,"BRASS")
    m.profile("RIBS",["PIPING","LINING","GILT","METAL","IVORY"],10 if near else 7,
              (.97,.235,.19),(1.17,.29,.222),(1.222,.313,.24),
              (1.253,.358,.274),(1.321,.31,.274),(1.369,.212,.196),caps="t")
    badge(m,"RIBS",0,1.166,.27,.109,"FIRE")
    crest(m,"RIBS",(0,1.165,.301),.047,front=True,stone="POLISH")


def moss(m, near):
    # Split, rounded hems. The wrist wraps echo the bands around the pipe.
    cloak(m, 0.36, 0.41, lambda u: 0.19 * u**3, "LINING", split=0.023)
    crest(m, "RIBS", (0, 1.224, 0.237), 0.075, True, "FIRE")
    for s, k in ((-1, "L"), (1, "R")):
        m.profile(
            "ARM_" + k,
            ["FABRIC", "PIPING", "FABRIC"],
            8 if near else 5,
            (1.05, 0.14, 0.129, s * 0.284),
            (1.22, 0.156, 0.142, s * 0.286),
            (1.302, 0.087, 0.083, s * 0.263),
            caps="t",
        )
        m.profile(
            "ELBOW_" + k,
            ["LINING", "BRASS", "PIPING"],
            7 if near else 5,
            (0.7, 0.122, 0.12, s * 0.285, 0.066),
            (0.758, 0.12, 0.124, s * 0.285, 0.063),
            (0.843, 0.126, 0.128, s * 0.285, 0.049),
        )
        for j in range(5 if near else 3):
            t = j / (4 if near else 2)
            plume(
                m,
                "ARM_" + k,
                (s * (0.199 + 0.155 * t), 1.275, 0.138),
                (s * (0.282 + 0.169 * t), 1.008 + 0.119 * t, 0.093),
                0.068,
                "PIPING" if j % 2 else "METAL",
                "LINING",
            )
        for j in range(6 if near else 4):
            u = j / (5 if near else 3)
            plume(
                m,
                "CAPE",
                (s * (0.034 + 0.175 * u), 1.219 + 0.095 * u, -0.304),
                (s * (0.075 + 0.352 * u), 1.007 + 0.158 * u, -0.389 + 0.117 * u),
                0.056 if near else 0.071,
                "PIPING" if j % 2 else "METAL",
                "LINING",
            )
        for j in range(4 if near else 3):
            u = j / (3 if near else 2)
            plume(
                m,
                "HEM_" + k,
                (s * (0.052 + 0.143 * u), 0.741 + 0.054 * u, -0.436 + 0.062 * u),
                (s * (0.054 + 0.317 * u), 0.353 + 0.142 * u * u, -0.52 + 0.047 * u * u),
                0.069,
                "METAL" if j % 2 else "PIPING",
                "LINING",
            )
        # The listening tree embroidered on the back.
        a = (0, 0.788, -0.426)
        b = (0.089 * s, 0.936, -0.401)
        c = (0.188 * s, 0.955, -0.387)
        d = (0.249 * s, 1.075, -0.361)
        for u, v in (
            (a, b),
            (b, c),
            (c, d),
            (b, (s * 0.087, 1.14, -0.369)),
            (c, (s * 0.179, 1.043, -0.39)),
        ):
            m.stem("CAPE", "GILT", u, v, 0.012, 0.009, 4)
        diamond(m, "CAPE", (0.081 * s, 0.838, -0.451), 0.023, 0.037, "IVORY")
    crest(m, "CAPE", (0, 1.01, -0.431), 0.049, stone="FIRE")



def warden(m, near):
    # A night-blue half cape with one road lamp on the back, lit. The broad
    # gold sash goes over everything else, so nobody can miss it.
    cloak(m, .438, .352, lambda u: .058 * (1 - abs(1 - 2 * u)), "GILT")
    for a, b, w, c in (((0, 1.196, -.338), (0, 1.118, -.352), .02, "GILT"),
                       ((0, .79, -.424), (0, .748, -.436), .092, "GILT")):
        m.poly("CAPE", c, (a[0]-w, a[1], a[2]), (a[0]+w, a[1], a[2]),
               (b[0]+w, b[1], b[2]), (b[0]-w, b[1], b[2]), light=12)
    m.poly("CAPE", "GILT", (-.116, 1.035, -.386), (0, 1.13, -.369), (.116, 1.035, -.386), light=13)
    m.poly("CAPE", "FIRE", (-.088, 1.032, -.389), (.088, 1.032, -.389),
           (.07, .79, -.43), (-.07, .79, -.43), light=15)
    diamond(m, "CAPE", (0, .905, -.427), .038, .07, "IVORY", 15)
    for s in (-1, 1):
        m.stem("CAPE", "GILT", (s*.092, 1.034, -.392), (s*.074, .788, -.434), .011, .011, 4)
        for j in range(3 if near else 2):  # Light, or an owl's wings. Dot says both.
            plume(m, "CAPE", (s*.129, .965-.071*j, -.4+.004*j), (s*(.268-.022*j), 1.07-.108*j, -.352-.022*j),
                  .029, "GILT", "PIPING")
    # One sash, shoulder to hip, front and back.
    lo, hi = (.176, .908, .232), (-.19, 1.305, .222)
    sash(m, hi, lo, .062, "FIRE")
    sash(m, (hi[0]-.071, hi[1], hi[2]+.004), (lo[0]-.071, lo[1], lo[2]+.004), .011, "SCARLET")
    sash(m, (hi[0]+.071, hi[1], hi[2]+.004), (lo[0]+.071, lo[1], lo[2]+.004), .011, "SCARLET")
    m.profile("WAIST", ["LEATHER", "GILT"], 9 if near else 6,
              (.842, .236, .186), (.872, .247, .196), (.902, .243, .191))
    for s in (-1, 1):  # The tails of the knot, at the hip.
        plume(m, "WAIST", (.196, .885, .186), (.196+.052*s, .635, .192), .037, "FIRE", "SCARLET")
    crest(m, "WAIST", (.196, .886, .205), .042, True, "GILT")
    # A wool collar in two bands, and an owl that is mostly eyes.
    m.profile("RIBS", ["IVORY", "PIPING", "IVORY"], 10 if near else 7,
              (1.258, .284, .226), (1.296, .302, .243), (1.342, .276, .224), (1.386, .212, .184), caps="t")
    diamond(m, "RIBS", (0, 1.203, .262), .076, .088, "METAL")
    for s, k in ((-1, "L"), (1, "R")):
        diamond(m, "RIBS", (s*.031, 1.216, .272), .029, .029, "IVORY", 15)
        diamond(m, "RIBS", (s*.029, 1.216, .279), .012, .014, "INK")
        m.profile("ARM_"+k, ["GILT", "FABRIC", "PIPING"], 8 if near else 5,
                  (1.052, .131, .128, s*.285), (1.08, .144, .138, s*.286),
                  (1.219, .15, .143, s*.286), (1.301, .082, .096, s*.268), caps="t")
        m.profile("ELBOW_"+k, ["PIPING", "GILT", "FABRIC"], 7 if near else 4,
                  (.71, .112, .113, s*.285, .066), (.772, .117, .118, s*.285, .06),
                  (.798, .114, .115, s*.285, .056), (.93, .1, .102, s*.285, .021))
        m.profile("SHIN_"+k, ["LEATHER", "GILT"], 7 if near else 4,
                  (.17, .106, .117, s*.12), (.366, .129, .137, s*.12), (.408, .139, .144, s*.12))
        if near:
            for y in (1.117, 1.176):
                diamond(m, "ARM_"+k, (s*.288, y, .153), .032, .025, "GILT")
            for j in range(4):  # Four pup prints around each hem.
                x = s*(.06+.078*j)
                m.stem("HEM_"+k, "IVORY", (x, .54, -.462+.012*j), (x, .54, -.474+.012*j), .018, .018, 5, "bt")


def ferry(m, near):
    # An oilskin the color of a good lamp, with waves round the hem and a paper
    # boat on the back. The collar is the biggest in the valley. It rains a lot.
    cloak(m, .33, .372, lambda u: .034 * (1 + cos(u * pi * 3)), "WOOL")
    hull = ((-.17, .93, -.408), (.17, .93, -.408), (.105, .838, -.428), (-.105, .838, -.428))
    m.poly("CAPE", "IVORY", *hull, light=14)
    m.poly("CAPE", "IVORY", (-.004, .945, -.406), (-.004, 1.13, -.376), (-.118, .945, -.406), light=15)
    m.poly("CAPE", "GILT", (.012, .945, -.406), (.118, .945, -.406), (.012, 1.13, -.376), light=12)
    m.stem("CAPE", "FIRE", (0, 1.13, -.38), (0, 1.176, -.372), .012, .01, 4)
    m.poly("CAPE", "FIRE", (0, 1.176, -.374), (.062, 1.157, -.376), (0, 1.138, -.38), light=13)
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        for j in range(4 if near else 3):  # Two rows of waves under the boat.
            x = s * (.034 + .083 * j)
            m.stem("CAPE", "WOOL", (x - .036, .79 - .02 * (j % 2), -.424 + .012 * j), (x + .036, .795, -.424 + .012 * j), .015, .012, 4)
            m.stem("HEM_" + k, "IVORY", (x - .03, .52, -.468 + .014 * j), (x + .034, .535, -.466 + .014 * j), .014, .011, 4)
        # Broad turned collar, front and back.
        m.poly("RIBS", "FABRIC", (s * .06, 1.33, .206), (s * .255, 1.31, .12), (s * .27, 1.18, .16), (s * .075, 1.165, .252), light=11)
        m.profile("ARM_" + k, ["WOOL", "FABRIC", "WOOL"], 8 if near else 5,
                  (1.05, .134, .131, s * .285), (1.082, .149, .143, s * .286),
                  (1.222, .154, .147, s * .286), (1.302, .084, .097, s * .268), caps="t")
        m.profile("ELBOW_" + k, ["IVORY", "FABRIC", "FABRIC"], 7 if near else 4,
                  (.7, .121, .121, s * .285, .066), (.752, .127, .127, s * .285, .061),
                  (.772, .114, .115, s * .285, .058), (.93, .101, .103, s * .285, .021))
        # Tall red boots with a cream turn over.
        m.profile("SHIN_" + k, ["FIRE", "FIRE", "IVORY"], 7 if near else 4,
                  (.12, .11, .121, s * .12), (.35, .126, .134, s * .12), (.36, .145, .15, s * .12), (.418, .148, .153, s * .12))
        if near:
            for j in range(3):  # Wooden toggles on loops of rope.
                y = .94 + .096 * j
                m.stem("RIBS", "IVORY", (s * .07, y, .247), (0, y + .012, .254), .009, .009, 4)
                m.stem("RIBS", "LEATHER", (s * .07, y - .02, .252), (s * .07, y + .02, .252), .014, .014, 5, "bt")
    m.profile("RIBS", ["IVORY", "WOOL", "WOOL"], 10 if near else 7,
              (1.252, .298, .238), (1.286, .315, .254), (1.36, .283, .232), (1.398, .214, .186), caps="t")
    m.profile("WAIST", ["LEATHER", "GILT"], 9 if near else 6,
              (.846, .24, .19), (.874, .252, .2), (.906, .247, .195))
    crest(m, "WAIST", (0, .875, .208), .036, True, "FIRE")


def apron(m, near):
    # A leather apron that reaches the shins, with a hammer in the back of the belt.
    # Four burn marks and one jam mark. Ondra can tell you which is which.
    front = ((-.17, 1.24, .236), (.17, 1.24, .236), (.215, .9, .27), (-.215, .9, .27))
    m.poly("RIBS", "LEATHER", *front, light=11)
    m.poly("WAIST", "LEATHER", (-.215, .9, .272), (.215, .9, .272), (.235, .5, .315), (-.235, .5, .315), light=10)
    m.poly("WAIST", "GILT", (-.235, .52, .318), (.235, .52, .318), (.236, .485, .32), (-.236, .485, .32), light=12)
    m.poly("WAIST", "LINING", (-.13, .82, .287), (.13, .82, .287), (.12, .68, .303), (-.12, .68, .303), light=9)
    m.stem("WAIST", "GILT", (-.13, .826, .289), (.13, .826, .289), .011, .011, 4)
    m.stem("WAIST", "IVORY", (.06, .7, .3), (.075, .9, .295), .016, .014, 5, "bt")  # A pencil
    for x, y, z in ((-.09, 1.02, .266), (.1, .97, .271), (-.15, .6, .312), (.13, .57, .315)):
        diamond(m, "RIBS" if y > .9 else "WAIST", (x, y, z), .021, .021, "INK")
    diamond(m, "WAIST", (.02, .6, .314), .026, .02, "FIRE")
    # Straps that cross at the back, and the hammer where a cape would be.
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        m.stem("RIBS", "LEATHER", (s*.15, 1.24, .23), (s*.17, 1.33, .02), .03, .03, 5)
        m.stem("RIBS", "LEATHER", (s*.17, 1.33, 0), (-s*.13, .93, -.21), .03, .03, 5)
        # Rolled sleeves, and gloves as long as the forearm.
        m.profile("ARM_"+k, ["WOOL", "FABRIC", "FABRIC"], 8 if near else 5,
                  (1.07, .142, .138, s*.285), (1.12, .15, .144, s*.286),
                  (1.222, .148, .142, s*.286), (1.302, .084, .097, s*.268), caps="t")
        m.profile("ELBOW_"+k, ["LEATHER", "LEATHER", "GILT"], 7 if near else 4,
                  (.69, .116, .117, s*.285, .068), (.86, .127, .128, s*.285, .04),
                  (.885, .137, .138, s*.285, .034), (.92, .118, .12, s*.285, .024))
        m.profile("SHIN_"+k, ["METAL", "LEATHER"], 7 if near else 4,
                  (.12, .116, .13, s*.12), (.2, .124, .136, s*.12), (.4, .134, .14, s*.12))
    m.stem("WAIST", "WOOL", (-.17, .68, -.235), (.12, 1.04, -.255), .022, .018, 6, "bt")
    m.stem("WAIST", "METAL", (.04, 1.1, -.258), (.2, .98, -.258), .052, .052, 6 if near else 4, "bt")
    # A neckerchief the color of a good fire.
    m.profile("RIBS", ["FIRE", "FIRE"], 10 if near else 7,
              (1.3, .266, .21), (1.352, .25, .2), (1.394, .206, .178), caps="t")
    m.poly("RIBS", "FIRE", (-.11, 1.32, .206), (.11, 1.32, .206), (0, 1.16, .252), light=13)
    m.profile("WAIST", ["LEATHER", "GILT"], 9 if near else 6,
              (.846, .238, .188), (.874, .25, .198), (.904, .245, .193))
    crest(m, "WAIST", (0, .875, .285), .034, True, "GILT")


def night(m, near):
    # A quilted nightcoat to the ankles. Every diamond is off somebody's old
    # blanket, and there's a moon on the back so you know which way is up.
    cloak(m, .3, .35, lambda u: .02 * (1 + cos(u * pi * 6)), "WOOL")
    for i in range(3):  # Diamonds in rows, a different patch each time
        for j in range(-2, 3):
            x, y = .098 * j + (.049 if i % 2 else 0), 1.0 - .115 * i
            if abs(x) < .25 and not (abs(x) < .12 and i == 0):
                diamond(m, "CAPE", (x, y, -.355 - .032 * i + .05 * abs(x)), .044, .052, ("LEATHER", "IVORY", "LINING", "GILT")[(i * 2 + j) % 4])
    m.poly("CAPE", "GILT", (-.075, 1.13, -.324), (.0, 1.19, -.316), (.05, 1.165, -.32), (-.012, 1.12, -.33), light=14)
    m.poly("CAPE", "GILT", (-.075, 1.13, -.324), (-.012, 1.12, -.33), (.05, 1.035, -.346), (-.01, 1.02, -.346), light=13)
    # The front laps over, left on right, and ties with a dressing-gown cord.
    m.poly("RIBS", "FABRIC", (-.19, 1.27, .232), (.2, 1.29, .224), (.225, .9, .262), (-.215, .9, .262), light=11)
    m.poly("WAIST", "FABRIC", (-.215, .9, .264), (.225, .9, .264), (.24, .46, .312), (-.24, .46, .312), light=10)
    m.poly("WAIST", "WOOL", (-.24, .5, .315), (.24, .5, .315), (.242, .455, .318), (-.242, .455, .318), light=13)
    for i in range(4):
        x, y = (-.12, .11, -.07, .14)[i], (.78, .75, .6, .58)[i]
        diamond(m, "WAIST", (x, y, .296 + .014 * (i > 1)), .05, .064, ("LEATHER", "GILT", "IVORY", "LINING")[i])
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        # A thick shawl collar, turned right back.
        m.poly("RIBS", "WOOL", (s * .05, 1.35, .235), (s * .23, 1.33, .15), (s * .19, 1.14, .272), (s * .02, .97, .292), light=13)
        m.profile("ARM_" + k, ["LEATHER", "FABRIC", "FABRIC"], 8 if near else 5,
                  (1.05, .142, .138, s * .285), (1.1, .158, .151, s * .286),
                  (1.222, .16, .152, s * .286), (1.302, .084, .097, s * .268), caps="t")
        m.profile("ELBOW_" + k, ["WOOL", "WOOL", "FABRIC"], 7 if near else 4,
                  (.7, .136, .136, s * .285, .066), (.762, .14, .139, s * .285, .061),
                  (.776, .118, .119, s * .285, .058), (.93, .106, .108, s * .285, .021))
        # Slippers as big as loaves. They come up over the ankle.
        m.profile("SHIN_" + k, ["LEATHER", "LEATHER", "WOOL"], 7 if near else 4,
                  (.12, .13, .143, s * .12), (.2, .134, .146, s * .12), (.21, .15, .16, s * .12), (.268, .152, .162, s * .12))
        if near:
            diamond(m, "ARM_" + k, (s * .292, 1.16, .162), .05, .05, "GILT")
            m.stem("WAIST", "GILT", (s * .02, .87, .286), (s * .07, .66, .312), .014, .01, 5, "b")
            m.stem("WAIST", "IVORY", (s * .07, .67, .312), (s * .076, .615, .316), .024, .03, 5, "b")
    m.profile("RIBS", ["WOOL", "WOOL", "WOOL"], 10 if near else 7,
              (1.26, .292, .232), (1.3, .31, .252), (1.36, .28, .232), (1.4, .22, .192), caps="t")
    m.profile("WAIST", ["GILT", "GILT"], 9 if near else 6,
              (.856, .242, .194), (.874, .254, .204), (.894, .248, .198))


def shore(m, near):
    # Sea-green wool, short in front and long behind, with five glass buttons.
    # One is wonky. The hem has been in the water more often than out of it.
    cloak(m, .44, .32, lambda u: .05 * cos(u * pi * 4), "WOOL")
    for i in range(3):  # Waves stitched across the back, a loose stitch or two
        y = 1.02 - .15 * i
        for j in range(4):
            x = -.21 + .14 * j
            m.poly("CAPE", "GILT", (x - .07, y, -.345 - .036 * i), (x, y + .045, -.35 - .036 * i), (x + .07, y, -.345 - .036 * i), (x, y + .02, -.352 - .036 * i), light=13)
    # A big shell between the shoulders.
    for i in range(5):
        a, b = pi * i / 5, pi * (i + 1) / 5
        m.poly("CAPE", "IVORY" if i % 2 else "LINING", (0, 1.13, -.33), (.105 * cos(a), 1.13 + .105 * sin(a), -.318), (.105 * cos(b), 1.13 + .105 * sin(b), -.318), light=12)
    m.poly("RIBS", "FABRIC", (-.2, 1.27, .232), (.21, 1.29, .224), (.23, .9, .262), (-.22, .9, .262), light=11)
    m.poly("WAIST", "FABRIC", (-.22, .9, .264), (.23, .9, .264), (.245, .62, .3), (-.245, .62, .3), light=10)
    m.poly("WAIST", "WOOL", (-.245, .655, .302), (.245, .655, .302), (.248, .61, .306), (-.248, .61, .306), light=13)
    for i in range(5):  # Blue, white, green, yellow, red. Near enough.
        y = 1.2 - .115 * i
        x = .05 + (.02 if i == 2 else 0)
        diamond(m, "RIBS" if i < 3 else "WAIST", (x, y, .262 + .012 * i), .026 + (.008 if i == 2 else 0), .028, ("GILT", "IVORY", "GILT", "IVORY", "LINING")[i], light=14)
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        # Lapels, and a pocket with something in it.
        m.poly("RIBS", "LINING", (s * .04, 1.36, .236), (s * .22, 1.34, .15), (s * .19, 1.16, .272), (s * .05, 1.04, .286), light=12)
        m.poly("WAIST", "WOOL", (s * .09, .82, .288), (s * .21, .82, .268), (s * .215, .72, .28), (s * .092, .72, .3), light=12)
        m.profile("ARM_" + k, ["FABRIC", "FABRIC", "FABRIC"], 8 if near else 5,
                  (1.05, .13, .128, s * .285), (1.1, .146, .141, s * .286),
                  (1.222, .152, .146, s * .286), (1.302, .084, .097, s * .268), caps="t")
        m.profile("ELBOW_" + k, ["LINING", "WOOL", "FABRIC"], 7 if near else 4,
                  (.72, .118, .118, s * .285, .066), (.775, .124, .123, s * .285, .061),
                  (.79, .108, .109, s * .285, .058), (.93, .1, .102, s * .285, .021))
        # Rolled trousers, for paddling.
        m.profile("SHIN_" + k, ["IVORY", "IVORY"], 7 if near else 4,
                  (.33, .128, .134, s * .12), (.38, .138, .144, s * .12), (.42, .126, .132, s * .12))
        if near:
            diamond(m, "WAIST", (s * .15, .835, .29), .022, .03, "GILT" if s > 0 else "IVORY", light=14)
    m.profile("RIBS", ["WOOL", "WOOL"], 10 if near else 7,
              (1.27, .286, .226), (1.33, .282, .23), (1.39, .214, .186), caps="t")
    m.profile("WAIST", ["LEATHER", "LEATHER"], 9 if near else 6,
              (.862, .24, .192), (.878, .248, .2), (.892, .244, .196))


def lamp(m, near):
    # A midnight cape down to the calves, with a street of little lit windows
    # round the hem. One of them has its shutters open.
    cloak(m, .3, .36, lambda u: .03 * cos(u * pi * 5), "FABRIC")
    for i in range(5):
        x, y = -.24 + .12 * i, .66 + (.035 if i % 2 else 0)
        z = -.452 + .06 * abs(x)
        m.poly("CAPE", "WOOL", (x - .05, y - .06, z), (x + .05, y - .06, z), (x + .05, y + .09, z + .015), (x - .05, y + .09, z + .015), light=8)
        m.poly("CAPE", "WOOL", (x - .062, y + .09, z + .013), (x + .062, y + .09, z + .013), (x, y + .155, z + .026), light=9)
        m.poly("CAPE", "GILT", (x - .022, y - .015, z - .004), (x + .022, y - .015, z - .004), (x + .022, y + .055, z + .004), (x - .022, y + .055, z + .004), light=15)
    # A lantern between the shoulders.
    m.poly("CAPE", "GILT", (-.05, 1.0, -.352), (.05, 1.0, -.352), (.06, 1.1, -.334), (-.06, 1.1, -.334), light=15)
    m.poly("CAPE", "LEATHER", (-.075, 1.1, -.333), (.075, 1.1, -.333), (0, 1.165, -.32), light=11)
    m.poly("CAPE", "LEATHER", (-.06, .975, -.357), (.06, .975, -.357), (.055, 1.0, -.352), (-.055, 1.0, -.352), light=11)
    m.poly("RIBS", "FABRIC", (-.2, 1.27, .232), (.2, 1.27, .232), (.225, .9, .262), (-.225, .9, .262), light=11)
    m.poly("WAIST", "FABRIC", (-.225, .9, .264), (.225, .9, .264), (.235, .64, .298), (-.235, .64, .298), light=10)
    m.poly("WAIST", "GILT", (-.235, .67, .3), (.235, .67, .3), (.237, .64, .303), (-.237, .64, .303), light=13)
    for i in range(3):
        diamond(m, "RIBS", (0, 1.2 - .1 * i, .256 + .012 * i), .024, .03, "GILT", light=14)
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        # The cape turns back over the shoulders and shows its rosy side.
        m.poly("RIBS", "LINING", (s * .05, 1.35, .236), (s * .24, 1.33, .15), (s * .22, 1.1, .27), (s * .09, 1.18, .276), light=12)
        m.profile("ARM_" + k, ["FABRIC", "FABRIC", "FABRIC"], 8 if near else 5,
                  (1.05, .132, .13, s * .285), (1.1, .15, .145, s * .286),
                  (1.222, .158, .15, s * .286), (1.302, .084, .097, s * .268), caps="t")
        m.profile("ELBOW_" + k, ["GILT", "WOOL", "FABRIC"], 7 if near else 4,
                  (.72, .12, .12, s * .285, .066), (.745, .122, .122, s * .285, .061),
                  (.8, .112, .113, s * .285, .058), (.93, .102, .104, s * .285, .021))
        m.profile("SHIN_" + k, ["LEATHER", "LEATHER"], 7 if near else 4,
                  (.2, .126, .136, s * .12), (.36, .132, .14, s * .12), (.4, .124, .13, s * .12))
        if near:
            diamond(m, "ARM_" + k, (s * .292, 1.16, .16), .034, .044, "GILT")
    m.profile("RIBS", ["WOOL", "WOOL", "WOOL"], 10 if near else 7,
              (1.27, .29, .23), (1.32, .3, .244), (1.38, .25, .212), (1.42, .19, .172), caps="t")
    m.profile("WAIST", ["LEATHER", "LEATHER"], 9 if near else 6,
              (.862, .242, .194), (.88, .25, .202), (.896, .246, .198))


def tales(m, near):
    # Somebody else's best coat, let down twice. Eight little lamps go up the
    # back in two rows, and there's a page sticking out of the pocket.
    cloak(m, .44, .34, lambda u: .028 * sin(u * pi * 4), "WOOL")
    for i in range(8):
        y, s = .62 + .15 * (i // 2), -1 if i % 2 else 1
        z = -.432 + .0245 * (i // 2)
        diamond(m, "CAPE", (s * (.15 - .012 * (i // 2)), y, z), .036, .05, "GILT", light=15)
        diamond(m, "CAPE", (s * (.15 - .012 * (i // 2)), y + .058, z + .008), .026, .016, "LEATHER", light=9)
    m.poly("CAPE", "LINING", (-.02, .5, -.448), (.02, .5, -.448), (.016, 1.2, -.33), (-.016, 1.2, -.33), light=12)
    m.poly("RIBS", "FABRIC", (-.2, 1.29, .232), (.2, 1.29, .232), (.225, .9, .262), (-.225, .9, .262), light=12)
    m.poly("WAIST", "FABRIC", (-.225, .9, .264), (.225, .9, .264), (.25, .54, .31), (-.25, .54, .31), light=11)
    m.poly("WAIST", "LINING", (-.25, .59, .306), (.25, .59, .306), (.252, .54, .314), (-.252, .54, .314), light=13)
    m.poly("WAIST", "GILT", (.1, .79, .285), (.18, .78, .282), (.19, .7, .294), (.11, .69, .297), light=15)
    m.poly("WAIST", "WOOL", (.08, .74, .292), (.205, .74, .289), (.205, .63, .303), (.08, .63, .306), light=10)
    for i in range(4):
        diamond(m, "RIBS", (-.04, 1.2 - .08 * i, .254 + .009 * i), .018, .022, "GILT", light=14)
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        m.poly("RIBS", "LINING", (s * .03, 1.36, .236), (s * .25, 1.34, .14), (s * .23, 1.02, .268), (s * .05, 1.08, .276), light=13)
        m.profile("ARM_" + k, ["FABRIC", "FABRIC", "FABRIC"], 8 if near else 5,
                  (1.05, .132, .13, s * .285), (1.1, .146, .142, s * .286),
                  (1.222, .154, .148, s * .286), (1.302, .084, .097, s * .268), caps="t")
        m.profile("ELBOW_" + k, ["LINING", "LINING", "FABRIC"], 7 if near else 4,
                  (.7, .13, .13, s * .285, .067), (.76, .128, .128, s * .285, .061),
                  (.82, .11, .111, s * .285, .054), (.93, .102, .104, s * .285, .021))
        m.profile("SHIN_" + k, ["LEATHER", "LEATHER"], 7 if near else 4,
                  (.2, .126, .136, s * .12), (.36, .132, .14, s * .12), (.4, .124, .13, s * .12))
    m.profile("RIBS", ["WOOL", "LINING", "LINING"], 10 if near else 7,
              (1.29, .28, .226), (1.34, .292, .24), (1.4, .24, .205), (1.44, .18, .165), caps="t")
    m.profile("WAIST", ["GILT", "LEATHER"], 9 if near else 6,
              (.862, .242, .194), (.88, .25, .202), (.896, .246, .198))


def dawn(m, near):
    # A long traveling coat, dyed like the sky from the hem up. The badge on
    # the back is a round table with six little places.
    cloak(m, .4, .3, lambda u: .02 * sin(u * pi * 3), "WOOL")
    for i in range(3):
        y, z = .58 + .13 * i, -.437 + .021 * i
        c = ("LINING", "FABRIC", "GILT")[i]
        m.poly("CAPE", c, (-.27 + .02 * i, y, z), (.27 - .02 * i, y, z), (.26 - .02 * i, y + .1, z + .016), (-.26 + .02 * i, y + .1, z + .016), light=11 + i)
    for i in range(6):
        a = i * pi / 3
        diamond(m, "CAPE", (.1 * cos(a), 1.08 + .1 * sin(a), -.36 + .02 * sin(a)), .024, .03, "GILT", light=15)
    m.poly("RIBS", "FABRIC", (-.2, 1.29, .232), (.2, 1.29, .232), (.225, .9, .262), (-.225, .9, .262), light=12)
    m.poly("WAIST", "FABRIC", (-.225, .9, .264), (.225, .9, .264), (.24, .6, .3), (-.24, .6, .3), light=11)
    m.poly("WAIST", "LINING", (-.24, .68, .294), (.24, .68, .294), (.242, .6, .303), (-.242, .6, .303), light=13)
    for i in range(4):
        diamond(m, "RIBS", (.05, 1.2 - .08 * i, .254 + .009 * i), .02, .024, "GILT", light=14)
    for s in (-1, 1):
        k = "R" if s > 0 else "L"
        m.poly("RIBS", "LINING", (s * .04, 1.36, .236), (s * .23, 1.34, .15), (s * .2, 1.12, .268), (s * .07, 1.12, .276), light=13)
        m.profile("ARM_" + k, ["FABRIC", "FABRIC", "FABRIC"], 8 if near else 5,
                  (1.05, .132, .13, s * .285), (1.1, .146, .142, s * .286),
                  (1.222, .152, .146, s * .286), (1.302, .084, .097, s * .268), caps="t")
        # One sleeve is longer. Two of them were measuring.
        low = .68 if s > 0 else .74
        m.profile("ELBOW_" + k, ["LINING", "FABRIC", "FABRIC"], 7 if near else 4,
                  (low, .124, .124, s * .285, .067), (low + .035, .122, .122, s * .285, .061),
                  (.82, .11, .111, s * .285, .054), (.93, .102, .104, s * .285, .021))
        m.profile("SHIN_" + k, ["LEATHER", "LEATHER"], 7 if near else 4,
                  (.2, .126, .136, s * .12), (.34, .132, .14, s * .12), (.38, .124, .13, s * .12))
    m.profile("RIBS", ["GILT", "LINING", "LINING"], 10 if near else 7,
              (1.29, .28, .226), (1.33, .286, .234), (1.39, .235, .2), (1.43, .18, .165), caps="t")
    m.profile("WAIST", ["LEATHER", "LEATHER"], 9 if near else 6,
              (.862, .242, .194), (.88, .25, .202), (.896, .246, .198))


def liveries():
    for designer in (guard,post,glass,snow,quilt,heron,moss,warden,ferry,apron,night,shore,lamp,dawn,tales):
        for near in (False,True):
            m=Mesh(designer.__name__+("Fine" if near else "Travel"))
            designer(m,near)
            yield m
