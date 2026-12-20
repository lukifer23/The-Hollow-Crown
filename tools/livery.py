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


def liveries():
    for designer in (guard,post,glass,snow,quilt):
        for near in (False,True):
            m=Mesh(designer.__name__+("Fine" if near else "Travel"))
            designer(m,near)
            yield m
