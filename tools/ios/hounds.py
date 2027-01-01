"""The Glass ford sentry and Copper Bolt, a wind-up pup. +Z is the muzzle."""
from math import cos, sin, pi, tau
from organic import Mesh, along, barrel, curve, export, oval, plume


def boss(m, bone, c, normal, radius, pin, small=False):
    """Beveled rivet head inset in a circular bronze boss."""
    a,b,d = (along(c,normal,radius*u) for u in (-.29,.037,.184))
    n=7 if small else 12
    m.stem(bone,"HRusset",a,b,radius,radius,n)
    m.stem(bone,"HRim",b,d,radius,radius*.79,n)
    m.stem(bone,"HBrass",d,along(d,normal,radius*.11),radius*.8,radius*.76,n,caps="t")
    m.stem(bone,pin,d,along(d,normal,radius*.235),radius*.51,radius*.39,6,caps="t")


def pinwheel(m, bone, s, x, y, r, length, close):
    """A round bearing on a link whose local Y axis is a whole bone."""
    def ring(h,scale):
        n=12 if close else 7
        return [(s*(x+h*r),y+scale*r*cos(tau*k/n)/length,scale*r*sin(tau*k/n))
                for k in range(n)]
    m.loft(bone,["HRusset","HRim","HBrass","HCore"],
           [ring(-.34,1),ring(.02,1),ring(.174,.83),ring(.193,.691),ring(.241,.652)],"t")
    if close:
        m.loft(bone,"HRim",[ring(.24,.246),ring(.312,.196)],"t")


def shard(m, joint, x,y,z, r, length, trail):
    """A smoky hexagonal root, a blue seam, then an exposed sloping cut."""
    m.profile(joint,["HMantle","HPlate","HInlay","HFlag"],6,
              (y,r,r*1.23,x,z), (y+.41*length,.81*r,r*.89,x,z-trail*.41),
              (y+.72*length,r*.616,r*.69,x,z-trail*.7),
              (y+.8*length,r*.586,r*.61,x,z-trail*.796),
              (y+length,r*.105,r*.137,x,z-trail),caps="bt")


def body(m, toy, close):
    n=14 if close else 8
    if toy:
        # Two enamel shells, separated by the exposed return spring.
        barrel(m,"WHip",["HShade","HBody","HMantle","HBrass","HDeep"],n,
               (-.751,.127,.137,.841),(-.665,.246,.251,.833),
               (-.508,.314,.299,.851),(-.293,.295,.301,.874),
               (-.241,.289,.289,.873),(-.219,.208,.235,.879))
        barrel(m,"WChest",["HDeep","HBrass","HShade","HBody","HPlate","HRusset"],n,
               (.074,.213,.23,.84),(.088,.313,.309,.849),(.127,.332,.332,.847),
               (.19,.361,.367,.842),(.413,.367,.385,.861),
               (.562,.288,.307,.915),(.685,.201,.206,.974))
        barrel(m,"WWaist","HCoal",n,(-.421,.182,.193,.871),(.274,.203,.2,.84))
        # WWaist scales along the axle as the shoulders rock back.
        nsteps=52 if close else 29
        rings=[]
        for j in range(nsteps+1):
            u=j/nsteps
            a=u*3.46*tau
            r=.215
            rings.append([((r+.038*cos(k*pi/2))*cos(a),.859+(r+.038*cos(k*pi/2))*sin(a),
                           -.303+.473*u+.038*sin(k*pi/2)) for k in range(4)])
        m.loft("WWaist","HBrass",rings)
        return

    # Facets change size along the slab. The ribcage has a slightly
    # hollow waist, higher crown and a deep breast over the forefeet.
    rows=[("WHip",-.762,.835,.118,.146),("WHip",-.666,.838,.24,.273),
          ("WHip",-.49,.86,.31,.304),("WHip",-.33,.872,.308,.289),
          ("WWaist",-.167,.891,.267,.27),("WWaist",.026,.87,.301,.327),
          ("WChest",.21,.827,.361,.376),("WChest",.406,.849,.376,.408),
          ("WChest",.535,.882,.362,.372),("WChest",.687,.936,.252,.241)]
    skin=[]
    for bone,z,y,w,h in rows:
        skin.append([(w*cos(tau*k/n),y+h*sin(tau*k/n),z) for k in range(n)])
    for i in range(len(rows)-1):
        a,b=skin[i:i+2]
        u,v=rows[i][0],rows[i+1][0]
        for k in range(n):
            up=sin(tau*(k-.5)/n)
            color="HPlate" if up>.76 else "HBody" if up>.04 else "HMantle" if up>-.5 else "HDeep"
            m.poly((u,u,v,v),color,a[k-1],a[k],b[k],b[k-1])
    m.poly("WHip","HShade",*reversed(skin[0]))
    m.poly("WChest","HShade",*skin[-1])
    for i,(bone,y,z) in enumerate([("WChest",1.19,.294),("WChest",1.136,.076),
                                   ("WWaist",1.068,-.119),("WHip",1.04,-.305),
                                   ("WHip",1.024,-.484)]):
        shard(m,bone,0,y,z,.156-.012*i,.438-.02*i,.289-.014*i)
    for s in (-1,1):
        for i,bone in enumerate(("WChest","WWaist","WHip")):
            z=.205-i*.218
            x=.3-.025*i
            plume(m,bone,"HPlate",(s*x,1.094,z),(s*(x+.013),.96,z-.062),
                  (s*(x+.063),.795,z-.234),.132,.051,(s,0,0),6)
            if close:
                m.stem(bone,"HBevel",(s*x,1.082,z),(s*(x+.053),.843,z-.174),.019,.006,4)


def collar(m, toy, close):
    n=14 if close else 8
    m.profile("WNeck",["HShade","HMantle","HBody","HPlate","HBody"],n,
              (.615,.21,.245,0,.441),(.812,.351,.297,0,.417),
              (1.049,.362,.34,0,.43),(1.21,.327,.26,0,.526),
              (1.304,.257,.221,0,.59),(1.375,.178,.16,0,.662),caps="bt")
    m.profile("WNeck",["HRim","HInlay" if toy else "HDeep","HBrass"],n,
              (1.044,.376,.368,0,.439),(1.068,.389,.366,0,.456),
              (1.171,.359,.32,0,.502),(1.194,.352,.312,0,.509),caps="bt")
    if toy:
        boss(m,"WNeck",(0,.944,.774),(0,0,1),.142,"HGlass",not close)
        if close:
            for s in (-1,1):
                for j in range(3):
                    x=s*(.126-.017*j)
                    m.stem("WNeck","HCore",(x,.918-j*.046,.734),(x*1.48,.936-j*.046,.695),
                           .018,.016,5,caps="bt")
    else:
        for s in (-1,1):
            # The edge of a broken flagstone curls out toward the shoulder.
            for i in range(3):
                tip=(s*(.503-i*.049),.773+.133*i,.146-.102*i)
                half=(s*(.377-i*.007),.977+.108*i,.414-.114*i)
                plume(m,"WNeck","HBody" if i==1 else "HPlate",
                      (s*.184,1.127+.096*i,.518-.063*i),half,tip,.156,.096,(s,.4,0),7 if close else 5)
                if close:
                    m.stem("WNeck","HBevel",(s*(.449-i*.01),1.038+.107*i,.385-.101*i),
                           tip,.026,.007,4)
            m.stem("WNeck","HBrass",(s*.011,1.169,.832),(s*.202,1.13,.754),.031,.027,6)
            m.stem("WNeck","HBrass",(s*.202,1.13,.754),(0,.822,.803),.035,.025,6)
        m.poly("WNeck","HCoal",(-.177,1.082,.791),(0,.829,.815),(.177,1.082,.791),(0,1.181,.84))
        ring=[(-.129,1.049,.832),(0,.869,.837),(.129,1.049,.832),(0,1.166,.851)]
        for j in range(4):
            m.poly("WNeck","HGlass" if j in (0,3) else "HIris",
                   ring[j-1],ring[j],(0,1.047,.908),light=14 if j in (0,3) else 9)
    if close:
        for s in (-1,1):
            for angle in (.33,.88,1.47):
                axis=(s*sin(angle),0,cos(angle))
                c=(.374*axis[0],1.12,.351*axis[2]+.48)
                m.stem("WNeck","HRim",along(c,axis,-.019),along(c,axis,.012),.023,.019,6,caps="t")


def face(m, toy, close):
    n=16 if close else 10
    # Ogee brow and a sloping stop at the bridge of the nose. The
    # planes of the shorter snout are softer on the wind-up dog.
    if toy:
        barrel(m,"WSkull",["HShade","HBody","HPlate","HBody","HMantle","HBody"],n,
               (-.278,.103,.128,.013),(-.19,.267,.242,.027),
               (-.035,.356,.318,.032),(.063,.37,.324,.031),
               (.191,.353,.28,.036),(.284,.272,.219,.036),(.325,.157,.148,.03))
    else:
        barrel(m,"WSkull",["HShade","HBody","HPlate","HBody","HShade","HBody"],n,
               (-.304,.143,.136,.017),(-.211,.276,.256,.016),
               (-.044,.354,.309,.039),(.101,.36,.283,.043),
               (.208,.322,.239,.032),(.27,.247,.198,.04),(.315,.137,.123,.048))
    z=.52 if toy else .616
    barrel(m,"WSkull",["HMantle","HChalk" if toy else "HBody","HChalk" if toy else "HShade",
                       "HRim" if toy else "HBody"],12 if close else 8,
           (.159,.249,.183,-.019),(.282,.221,.166,-.036),
           (z-.173,.203,.121,-.057),(z-.065,.169,.103,-.063),(z-.035,.124,.079,-.052))
    # A chiseled ridge behind the nose and a dark nose pad.
    barrel(m,"WSkull","HPlate" if not toy else "HBrass",8,
           (.151,.107,.044,.179),(.266,.108,.04,.139),(z-.112,.062,.029,.043))
    barrel(m,"WSkull",["HCoal","HDeep","HCoal"],10 if close else 7,
           (z-.112,.087,.072,-.018),(z-.047,.139,.083,-.019),
           (z+.017,.107,.069,-.039),(z+.035,.055,.041,-.049))
    for s in (-1,1):
        if close:
            oval(m,"WSkull","HCoal",(s*.073,-.043,z+.017),(.027,.019,.016),7,4)
            m.stem("WSkull","HBevel",(s*.031,.055,z-.023),(s*.083,.041,z-.041),.009,.005,5)
            for i in range(3):
                x,y=s*(.197-.012*i),-.044-.031*i
                oval(m,"WSkull","HRusset" if toy else "HShade",(x,y,z-.168+.021*i),
                     (.012,.012,.014),5,3)
        if toy:
            boss(m,"WSkull",(s*.313,-.016,.04),(s,0,0),.145,"HInlay",not close)
        else:
            for j in range(2):
                plume(m,"WSkull","HPlate" if j else "HBody",
                      (s*.207,.044+.093*j,.235),(s*.341,-.01+.112*j,.108),
                      (s*(.391+.024*j),-.201+.107*j,-.149-.081*j),
                      .113,.064,(s,.25,.11),6)


def teeth(m, toy, close):
    n=10 if close else 6
    z=.448 if toy else .551
    barrel(m,"WJaw",["HDeep","HChalk" if toy else "HBody","HBrass" if toy else "HShade"],n,
           (.034,.167,.089,-.13),(.196,.216,.103,-.176),
           (z-.093,.153,.068,-.199),(z,.107,.032,-.189))
    barrel(m,"WJaw","HVoice",n,(.103,.163,.062,-.118),(.257,.18,.038,-.133),
           (z-.029,.089,.024,-.162))
    if close:
        oval(m,"WJaw","HTongue",(0,-.15,z-.117),(.083,.022,.107),8,4)
    for s in (-1,1):
        tip=z-.126
        if toy:
            boss(m,"WJaw",(s*.196,-.14,.139),(s,0,0),.067,"HCoal",True)
        else:
            m.stem("WSkull","HTooth",(s*.157,-.113,tip),(s*.154,-.251,tip-.026),
                   .044,.009,n,caps="b")
            m.stem("WJaw","HTooth",(s*.143,-.198,tip-.081),(s*.134,-.092,tip-.092),
                   .037,.003,n,caps="b")
            if close:
                for j in range(3):
                    m.stem("WSkull","HTooth",(s*(.021+.033*j),-.121,z+.008),
                           (s*(.021+.033*j),-.171,z+.012),.023,.004,5)
        m.stem("WJaw","HVoice",(s*.128,-.167,z-.011),(s*.202,-.13,.192),.017,.036,6)


def lens(m, toy, close, s):
    angle=.57
    n=16 if close else 8
    x,y,z=(.193,.091,.311) if toy else (.17,.093,.297)
    def spot(a,b,depth):
        return (s*(x+a*cos(angle)+depth*sin(angle)),y+b,z-a*sin(angle)+depth*cos(angle))
    def ring(w,h,depth,rise=0,shift=0):
        return [spot(w*cos(tau*k/n),h*sin(tau*k/n)+rise*cos(tau*k/n)+shift,depth)
                for k in range(n)]
    if toy:
        shape=[ring(.143,.146,-.059),ring(.148,.144,.008),
               ring(.132,.127,.033),ring(.106,.106,.045)]
        m.loft("WSkull",["HRusset","HBrass","HRim"],shape)
        m.loft("WEye0",["HCore","HIris","HGlass"],
               [shape[-1],ring(.099,.102,.049),ring(.082,.088,.056),ring(.069,.072,.059)])
        m.poly("WEye0","HCore",*ring(.071,.074,.061),light=5)
        center=spot(-.02*s,.032,.066)
        oval(m,"WEye0","HLight",center,(.025,.027,.023),7,3)
    else:
        edge=[spot(-.146,.018,-.006),spot(.031,-.092,.002),
              spot(.163,.025,.003),spot(.145,.093,.001)]
        inner=[spot(-.108,.007,.021),spot(.024,-.065,.03),
               spot(.117,.02,.026),spot(.126,.065,.019)]
        m.loft("WEye0","HCoal",[edge,inner])
        m.poly("WEye0","HGlass",*inner,light=15)
        m.poly("WEye0","HCore",spot(-.022,.032,.036),spot(.012,-.051,.043),
               spot(.049,.044,.037),light=4)
        m.poly("WEye0","HLight",spot(.044,.038,.041),spot(.105,.036,.041),
               spot(.105,.051,.041),light=15)


def crown(m, toy, close):
    for i,s in enumerate((-1,1)):
        brow,ear="WBrow"+str(i),"WEar"+str(i)
        lens(m,toy,close,s)
        curve(m,brow,"HRim" if toy else "HBrass",
              [(s*.046,.176,.326),(s*.118,.215,.341),(s*.23,.222,.308),
               (s*.313,.191,.222),(s*.357,.168,.107)],
              [.014,.036,.039,.029,.009],7 if close else 4)
        if toy:
            # A rounded red enamel ear and the screw at its hinge.
            m.profile(ear,["HRusset","HBrass","HBody","HRim"],9 if close else 6,
                      (-.109,.077,.083),(0,.131,.079),(.173,.143,.067,.029*s,-.029),
                      (.339,.084,.048,.086*s,-.073),(.364,.033,.025,.101*s,-.082),caps="bt")
            m.poly(ear,"HShade",(-.081,.093,.075),(.081,.093,.075),
                   (.086*s+.05,.297,-.011),(.088*s,.325,-.014),(.086*s-.05,.297,-.011))
            if close:
                boss(m,ear,(s*.108,.027,0),(s,0,0),.066,"HCoal",True)
        else:
            m.profile(ear,["HShade","HBody","HPlate","HBrass"],8 if close else 5,
                      (-.121,.104,.106),(.039,.151,.11),(.205,.098,.078,s*.029,-.055),
                      (.357,.035,.034,s*.059,-.104),(.424,.007,.009,s*.081,-.139),caps="bt")
            m.poly(ear,"HDeep",(-.12,.043,.106),(.111,.043,.106),
                   (.051*s,.321,-.023),light=6)
            m.poly(ear,"HInlay",(-.051,.079,.116),(.051,.079,.116),
                   (.045*s,.257,.012),light=11)
    if not toy:
        for s in (-1,1):
            m.poly("WSkull","HBevel",(0,.32,.066),(s*.13,.263,.12),
                   (s*.066,.206,.275),(0,.141,.335))
        m.poly("WSkull","HInlay",(-.058,.203,.288),(0,.123,.364),
               (.058,.203,.288),(0,.302,.16),light=13)
    else:
        # The figure eight is fixed to the key, away from the two shells.
        m.profile("WHip",["HRusset","HBrass","HCore"],10 if close else 7,
                  (1.054,.147,.142,0,-.307),(1.154,.129,.113,0,-.307),
                  (1.213,.118,.113,0,-.307),(1.24,.083,.084,0,-.307),caps="t")
        m.stem("WEye1","HBrass",(0,1.193,-.307),(0,1.673,-.307),.056,.044,8)
        n=18 if close else 11
        for s in (-1,1):
            path=[(s*.157*(1-cos(tau*i/n)),1.657+.153*sin(tau*i/n),-.307)
                  for i in range(n+1)]
            curve(m,"WEye1","HRim",path,[.035]*(n+1),6 if close else 4)
        boss(m,"WEye1",(0,1.632,-.326),(0,0,-1),.082,"HGlass",not close)


def tail(m, toy, close):
    points=[(0,.858,-.558),(0,.934,-.823),(0,.994,-1.06),
            (0,1.07,-1.286),(0,1.19,-1.579)]
    for i in range(4):
        b="WTail"+str(i)
        c,d=points[i:i+2]
        r=(.105 if toy else .161)-.01*i
        m.stem(b,"HShade",c,d,r*.784,r*.654,8,caps="bt")
        if toy:
            m.stem(b,"HBody",c,along(c,(0,.254,-1),.145),r*1.14,r*.87,9 if close else 6,caps="bt")
            m.stem(b,"HBrass",c,along(c,(0,.254,-1),.054),r*1.16,r*1.12,9 if close else 6,caps="bt")
            if i==3:
                oval(m,b,"HBrass",d,(.108,.108,.108),9 if close else 6,5)
                m.stem(b,"HFlag",d,(0,1.235,-1.761),.092,.002,6)
        else:
            m.profile(b,["HBody","HPlate","HBevel"],7 if close else 5,
                      (c[1]-.113,r*.72,.147,0,c[2]-.04),
                      (c[1]+.043,r*1.13,.201,0,c[2]-.096),
                      (d[1]+.125,r*.74,.121,0,d[2]+.022),
                      (d[1]+.189,r*.121,.011,0,d[2]-.05),caps="bt")
            if i==3:
                m.stem(b,"HFlag",d,(0,1.336,-1.798),.099,.006,6,caps="bt")


def legs(m, toy, close, rear):
    # Local +Y runs from the lower hinge to the upper one. The solver
    # supplies the real length. Keep the bevels close to the hinge.
    n=11 if close else 7
    for i in ((2,3) if rear else (0,1)):
        s=1 if i%2 else -1
        upper,lower,cuff=(k+str(i) for k in ("WUpper","WLower","WCuff"))
        if toy:
            m.profile(upper,["HCoal","HShade","HPlate","HBody","HBody","HMantle"],n,
                      (-.203,.079,.074),(.05,.109,.106),(.308,.123,.141),
                      (.475,.152,.167),(.864,.17,.2),(1.211,.156,.183),
                      (1.431,.072,.104),caps="bt")
            m.profile(lower,["HCore","HBrass","HBody","HBrass","HCore"],n,
                      (-.185,.065,.072),(.146,.075,.076),(.222,.093,.102),
                      (.709,.12,.11),(.765,.117,.111),(1.189,.078,.077),caps="bt")
            m.profile(cuff,["HDeep","HBrass","HShade","HRim"],n,
                      (-.149,.062,.075),(.221,.089,.086),(.352,.091,.093),
                      (.95,.082,.084),(1.178,.077,.07),caps="bt")
            # Pin at the outside of each real axis.
            pinwheel(m,upper,s,.164,.921,.104,.394 if rear else .355,close)
            if close:
                pinwheel(m,lower,s,.076,.118,.063,.407 if rear else .393,False)
        else:
            m.profile(upper,["HDeep","HMantle","HShade","HBody","HPlate","HBody"],n,
                      (-.18,.061,.073),(.04,.127,.126),(.333,.157,.172),
                      (.619,.178,.22,.016*s,-.016),(.913,.197,.235,.008*s,-.019),
                      (1.291,.139,.164),(1.452,.061,.065),caps="bt")
            m.profile(lower,["HShade","HBody","HBrass","HRim","HShade","HMantle"],n,
                      (-.171,.064,.064),(.16,.094,.116),(.389,.11,.111),
                      (.546,.119,.123),(.6,.119,.117),(.932,.132,.14),
                      (1.212,.062,.066),caps="bt")
            m.profile(cuff,["HShade","HMantle","HBody","HDeep"],n,
                      (-.179,.066,.093),(.144,.077,.092),(.61,.087,.085),
                      (.986,.086,.087),(1.264,.05,.068),caps="bt")
            if close:
                m.stem(upper,"HInlay",(s*.205,.885,0),(s*.148,.237,-.041),.032,.006,5)
                m.stem(upper,"HBevel",(s*.199,.867,.061),(s*.178,.462,.095),.016,.006,4)


def fore(m, toy, close):
    legs(m,toy,close,False)


def rear(m, toy, close):
    legs(m,toy,close,True)


def pads(m, toy, close):
    for i in range(4):
        b="WPad"+str(i)
        barrel(m,b,["HShade","HBody","HMantle","HDeep"],10 if close else 6,
               (-.131,.071,.053,.065),(-.046,.11,.103,.107),(.025,.119,.091,.094),
               (.114,.131,.068,.071),(.166,.093,.044,.053))
        for j in (-1,0,1):
            z=.132-.023*abs(j)
            if close:
                oval(m,b,"HPlate" if toy else "HBody",(j*.074,.058,z),(.054,.057,.077),7,4)
            m.stem(b,"HClaw",(j*.074,.049,z+.026),(j*.086,.012,z+.112),.037,.004,6 if close else 4,caps="b")


if __name__=="__main__":
    pieces=[]
    for toy in (False,True):
        for close in (True,False):
            for make in (body,collar,face,teeth,crown,tail,fore,rear,pads):
                part=Mesh(("dfCopper" if toy else "dfQuarry")+make.__name__.title()+
                          ("" if close else "Small"))
                make(part,toy,close)
                pieces.append(part)
    export("DFHounds.inc",pieces)
