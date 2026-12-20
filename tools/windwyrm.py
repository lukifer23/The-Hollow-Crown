"""Rime, a mountain post runner with frost-feather ears and a bell.

Stand at her shoulder looking along +Z. The long coiled tail keeps
the entire resting pose inside the windbreak on Mirror Lake.
"""
from math import cos, sin, tau
from sculpt import Mesh, barrel, export


def pelt(m, flying=False):
    barrel(m,"DRAGON_CHEST",["AZURE","IVORY","IVORY","SNOW","SNOW"],10,
           (-1.987,.357,.361,.74),(-1.472,.841,.633,.742),(-.453,1.006,.818,.894),
           (.318,.986,.826,.951),(.941,.762,.778,.912),(1.319,.489,.428,.866))
    barrel(m,"THROAT",["DUSK","ICE","IVORY","SNOW"],9,
           (.456,.545,.614,1.103),(1.01,.638,.747,1.153),(1.387,.546,.604,1.328),
           (1.834,.473,.516,1.656),(2.051,.452,.426,1.693))
    for i in range(3):
        x,y,z=.432-i*.039,1.365+.199*i,1.102+.251*i
        for s in (-1,1):
            m.poly("THROAT","IVORY",(s*x,y-.26,z+.434),(s*(x+.174),y,z+.127),
                   (s*(x+.068),y+.272,z-.156),(s*(x+.255),y+.079,z-.383),light=8+i)
    if flying:
        flight_tail(m)
    else:
        # A sweeping tail, capped by a fan of soft azure feathers.
        last=(0,.744,-1.638)
        for k,(pt,r,t) in enumerate([((.419,.661,-2.123),.514,.462),
                                   ((1.25,.443,-2.453),.485,.371),
                                   ((2.086,.381,-2.254),.397,.277),
                                   ((2.518,.313,-1.61),.304,.228),
                                   ((2.471,.363,-.844),.239,.159),
                                   ((2.179,.424,-.226),.178,.078)]):
            m.stem("RUDDER" if k>=4 else "HAUNCH","AZURE" if k%2 else "ICE",last,pt,r,t,7,"t")
            last=pt
        for i in range(-2,3):
            end=(1.91-.096*i,.517+.073*i,.693-.039*i*i)
            mid=(2.066-.16*i,.573+.073*i,.133)
            m.stem("RUDDER","LAPIS",last,mid,.077,.148,5)
            m.stem("RUDDER","GLAZE",mid,end,.157,0,5)
        for i in range(6):
            z=1.163-i*.632
            y=1.663-.633*(z/2.4)**2
            m.stem("DRAGON_CHEST","LAPIS",(0,y-.206,z),(0,y+.264,z-.084),.21,.17,6)
            m.stem("DRAGON_CHEST","GLAZE",(0,y+.231,z-.083),(0,y+.561,z-.434),.17,.009,6)
    if flying:
        for s in (-1,1):
            tucked(m,s)
        return
    for s in (-1,1):
        for k,z in enumerate((1.223,-1.116)):
            x=(.878+k*.117)*s
            joint = ("FORE" if not k else "HIND")+("_L" if s<0 else "_R")
            m.stem(joint,"IVORY",(x*.61,1.067,z-.503),(x,.377,z-.083),.401,.354,8)
            barrel(m,joint,["DUSK","ICE","SNOW"],7,
                   (z-.562,.269,.284,.346,x),(z-.14,.382,.335,.346,x),
                   (z+.373,.346,.253,.285,x*.941),(z+.536,.234,.167,.254,x*.879))
            for j in (-1,0,1):
                m.stem(joint,"ANTLER",(x*.892+j*.184,.233,z+.4),
                       (x*.805+j*.249,.096,z+.731-.064*abs(j)),.113,.007,5)


def tucked(m,s):
    # On the wing the knee draws in, the hock points aft and the
    # hind talons stream along the fan. Each limb still swings at the hip.
    hind = "HIND_L" if s<0 else "HIND_R"
    hip = (.609*s, 1.067, -1.619)
    knee = (.811*s, .166, -1.113)
    heel = (.826*s, -.037, -2.218)
    m.stem(hind,"ICE",hip,knee,.326,.354,8,"t")
    hind="HOCK_L" if s<0 else "HOCK_R"
    m.stem(hind,"IVORY",knee,heel,.368,.213,7,"b")
    barrel(m,hind,["ICE","IVORY","AZURE","DUSK"],7,
           (-2.928,.184,.117,-.236,.726*s),(-2.51,.319,.218,-.168,.812*s),
           (-2.267,.238,.206,-.092,.82*s),(-2.199,.241,.215,-.08,.825*s),
           (-2.058,.207,.186,-.035,.834*s))
    for i in (-1,0,1):
        m.stem(hind,"GILT",(.739*s+i*.137,-.224,-2.752),
               (.671*s+i*.194,-.403,-3.231+abs(i)*.116),.117,.011,5)
    fore = "FORE_L" if s<0 else "FORE_R"
    shoulder = (.535*s,1.067,.72)
    elbow = (.976*s,.266,.361)
    wrist = (.911*s,-.097,1.063)
    m.stem(fore,"IVORY",shoulder,elbow,.316,.279,7,"t")
    fore="TALON_L" if s<0 else "TALON_R"
    m.stem(fore,"ICE",elbow,wrist,.284,.219,7,"b")
    m.stem(fore,"GILT",(.915*s,-.038,.878),wrist,.247,.268,7,"t")
    m.profile(fore,["ICE","IVORY","IVORY"],7,(-.553,.124,.193,.851*s,1.078),
              (-.406,.291,.263,.901*s,1.167),(-.235,.258,.244,.91*s,1.154),
              (-.073,.191,.21,.912*s,1.047),caps="bt")
    for i in (-1,0,1):
        m.stem(fore,"ANTLER",(.9*s+i*.167,-.412,1.177),
               (.871*s+i*.186,-.764+abs(i)*.1,1.022),.108,0,5)


def flight_tail(m):
    # Four tapered sections overlap at the joint pivots when the tail turns.
    tip=(0,.786,-1.382)
    bones=["HAUNCH","RUDDER","TAIL_MID","TAIL_FIN"]
    last=.673
    for i,j in enumerate(bones):
        end=(0,.75-.103*i,-2.33-i*.967)
        w=[.52,.34,.236,.126][i]
        m.stem(j,"IVORY" if i<2 else "ICE",tip,end,last,w,8,"t")
        z=tip[2]-.26
        m.stem(j,"AZURE",(0,tip[1]+last*.66,z),(0,tip[1]+last+.199,z-.06),.196,.151,6)
        m.stem(j,"GLAZE",(0,tip[1]+last+.17,z-.052),(0,tip[1]+last+.472,z-.431),.169,0,6)
        tip=(0,end[1],end[2]+.06)
        last=w+.035
    # The two halves of the swallow tail close in a dive. A long central
    # gold quill stays on the last vertebra to show the direction of flight.
    for i in range(-3,4):
        vane = "FAN_L" if i<0 else "FAN_R" if i>0 else "TAIL_FIN"
        root=(0,.509,-4.67)
        left=(i*.206-.169,.426,-5.424+.023*i*i)
        right=(i*.206+.169,.426,-5.424+.023*i*i)
        point=(i*.402,.512+.042*abs(i),-6.499+.11*i*i)
        ridge=(i*.215,.58,-5.494+.025*i*i)
        for x in (left,right):
            spot=tuple(.715*a+.285*b for a,b in zip(x,point))
            tip=tuple(.664*a+.336*b for a,b in zip(ridge,point))
            m.poly(vane,"AZURE",root,x,ridge,light=9)
            m.poly(vane,"GILT" if i else "SNOW",x,ridge,tip,spot,light=12)
            m.poly(vane,"LAPIS" if i else "GILT",spot,tip,point,light=10)
            m.poly(vane,"ICE",x,root,point,light=6)


def extended(m,s):
    # Three moving spars share one ribbed sheet. Each seam is a single
    # column of vertices in bind space, including the gold piping.
    side="_L" if s<0 else "_R"
    arm,hand,tipbone="SAIL"+side,"WRIST"+side,"PINION"+side
    shoulder=(s*.769,1.236,.344)
    elbow=(s*2.933,1.673,1.153)
    tip=(s*5.834,1.346,.471)
    m.stem(arm,"AZURE",shoulder,elbow,.277,.203,7,"t")
    pivot=(s*3.967,1.54,.88)
    m.stem(hand,"IVORY",elbow,pivot,.224,.162,7,"t")
    m.stem(tipbone,"IVORY",pivot,tip,.179,.066,7,"bt")
    m.stem(hand,"GILT",elbow,(s*3.338,1.787,1.497),.217,.089,6)
    m.stem(hand,"ANTLER",(s*3.338,1.787,1.497),(s*3.75,1.812,1.609),.09,0,5)
    # Pale wing bars meet the indigo flight feathers.
    bars=[("DRAGON_CHEST",(.757,1.247,.452),(.749,.948,-1.311)),
          (arm,(1.792,1.452,.717),(1.561,.759,-1.618)),
          (arm,(2.933,1.674,1.153),(2.634,.874,-1.836)),
          (hand,(3.967,1.54,.88),(3.572,1.047,-1.644)),
          (tipbone,(4.983,1.431,.68),(4.764,1.089,-1.603)),
          (tipbone,(5.834,1.346,.471),(5.779,1.135,-.926))]
    def at(i,frac):
        _,a,b=bars[i]
        x,y,z=(v+frac*(u-v) for v,u in zip(a,b))
        return (s*x,y+.244*sin(frac*tau/2),z)
    for i in range(5):
        p,q=bars[i][0],bars[i+1][0]
        for lo,hi,tone in [(0,.132,"SKY"),(.132,.453,"IVORY"),(.453,.526,"GILT"),
                           (.526,.84,"AZURE"),(.84,1,"LAPIS")]:
            m.poly((p,q,q,p),tone,at(i,lo),at(i+1,lo),at(i+1,hi),at(i,hi),light=7+(i%3))
    # Pale crests visibly break up the long blue bars during a dive.
    # Both ends of a mark use the two neighbouring bones of its panel.
    for i in (1,3,4):
        p,q=bars[i][0],bars[i+1][0]
        a,b=at(i,.533),at(i+1,.533)
        def crest(x):
            v=at(i,x)
            w=at(i+1,x)
            return tuple((y+z)*.5 for y,z in zip(v,w))
        def lifted(v):
            return v[0],v[1]+.064,v[2]-.038
        tip=lifted(crest(.81))
        notch=lifted(crest(.638))
        m.poly((p,p,q),"GLAZE",lifted(a),notch,tip,light=11)
        m.poly((p,q,q),"SKY",notch,lifted(b),tip,light=10)
    # Each quill sweeps back from a metacarpal. Long outer feathers
    # separate at their ends and catch a narrow band of afternoon sun.
    for i in range(12):
        joint=arm if i<5 else hand if i<8 else tipbone
        f=i/11
        x=1.117+4.709*f
        y=1.182+.345*f
        base=(s*x,y,.118+.29*sin(f*3))
        dx=.49+.334*f
        sweep=.394*f+1.04*f*f-.128
        z=-2.394-.587*sin(f*3.06)+1.87*f**7
        end=(s*(x+sweep),y-.628+.237*f+.096*cos(f*6.24),z)
        low=(s*(x-dx*.63),y-.398,-1.132+.953*f**7)
        high=(s*(x+.611*dx),y-.332,-1.274+1.309*f**7)
        ridge=(s*(x+.258*f),y-.098,-.878+.953*f**7)
        def along(a,p):
            return tuple(v+p*(u-v) for v,u in zip(a,end))
        shaft=along(ridge,.55)
        lowtip=along(low,.36)
        hitip=along(high,.42)
        m.poly(joint,"ICE",base,low,ridge,light=12)
        m.poly(joint,"IVORY",ridge,high,base,light=13)
        m.poly(joint,"AZURE",ridge,low,lowtip,shaft,light=9)
        m.poly(joint,"LAPIS",ridge,shaft,hitip,high,light=10)
        m.poly(joint,"GLAZE" if i%3==1 else "ICE",shaft,lowtip,end,light=12)
        m.poly(joint,"GILT" if i in (1,7,10) else "AZURE",shaft,end,hitip,light=13)
        m.poly(joint,"AZURE" if i%3 else "LAPIS",base,high,low,light=8)
        m.poly(joint,"GILT" if i in (1,7,10) else "SKY",low,high,hitip,lowtip,light=9)
        m.poly(joint,"GLAZE" if i%3==1 else "AZURE",end,lowtip,hitip,light=8)
        # A shorter row of pale quills pinned against the leading bone.
        a=(s*(x-.217),y+.127,.287)
        b=(s*(x+.206),y+.16,.338)
        c=(s*(x+.143),y-.046,-.678+.459*f**6)
        m.poly(joint,"SNOW",a,b,c,light=9+i%4)


def flying():
    body=Mesh("courierBody")
    pelt(body,True)
    tack=Mesh("courierSails")
    harness(tack)
    # Padded traveling seat, horn and stirrup straps.
    tack.profile("DRAGON_CHEST",["LEATHER","SCARLET","GILT","LEATHER"],8,
                 (1.438,.795,.782,0,-.178),(1.771,.626,.723,0,-.211),
                 (1.856,.479,.527,0,-.211),(1.91,.422,.484,0,-.211),
                 (1.933,.37,.428,0,-.211),caps="t")
    for s in (-1,1):
        tack.stem("DRAGON_CHEST","GILT",(s*.194,1.829,.196),(s*.243,1.986,.385),.091,.06,5,"t")
        tack.stem("DRAGON_CHEST","LEATHER",(s*.347,1.867,.001),(s*.913,1.026,-.13),.063,.083,5)
        extended(tack,s)
    return [body,tack]


def sail(m, s):
    side = "_L" if s<0 else "_R"
    joint="SAIL"+side
    # Folded wing above the elbow. Each trailing quill has a light edge.
    top=(s*.762,2.013,.402)
    root=(s*.583,1.192,.318)
    wing=(s*1.283,1.856,-.763)
    tip=(s*1.61,1.752,-2.952)
    m.stem(joint,"AZURE",root,top,.201,.137,7,"t")
    m.stem(joint,"IVORY",top,wing,.145,.141,7,"t")
    m.stem(joint,"IVORY",wing,tip,.142,.026,7)
    m.stem(joint,"ANTLER",top,(s*.993,2.472,-.045),.136,.011,6)
    for i in range(7):
        dx=i*.126
        a=(s*(.617+dx),1.632+.023*i,.426-.236*i)
        b=(s*(1.193+.041*i),.691+.143*i,-1.084-.257*i)
        c=(s*(1.333+.021*i),.793+.128*i,-1.834-.177*i)
        v=(s*(1.144+.048*i),1.184+.121*i,-.721-.196*i)
        m.poly(joint,"LAPIS" if i<2 else "AZURE",a,b,c,v,light=6+i)
        m.poly(joint,"ICE",a,b,(s*(1.138+.047*i),.622+.156*i,-.821-.239*i),light=10)
        m.poly(joint,"SNOW",v,c,b,light=7+i)
    for j in range(4):
        v=(s*(.716+.124*j),1.921,.171-.342*j)
        m.stem(joint,"DUSK",v,(s*(.919+.095*j),1.477+.079*j,-.397-.473*j),.178,.111,5)
        m.stem(joint,"GLAZE",(s*(.898+.092*j),1.523+.079*j,-.354-.476*j),
               (s*(1.064+.123*j),1.247+.066*j,-.904-.428*j),.126,0,5)


def crown(m):
    barrel(m,"RIME_HEAD",["ICE","IVORY","SNOW","SNOW","IVORY","SKY"],10,
           (1.49,.291,.298,1.873),(1.853,.68,.676,1.839),
           (2.18,.819,.748,1.796),(2.517,.694,.606,1.751),
           (2.733,.467,.337,1.643),(3.085,.492,.261,1.565),
           (3.221,.356,.155,1.581))
    barrel(m,"LIP",["INKY","DUSK"],8,(2.318,.394,.201,1.382),
           (2.809,.471,.141,1.369),(3.153,.392,.11,1.402))
    barrel(m,"CHIN",["IVORY","SNOW"],9,(2.111,.482,.256,1.313),
           (2.75,.472,.155,1.248),(3.16,.362,.111,1.271))
    for i in range(3):
        y,z,w=2.179+i*.141,2.626-i*.142,.156+i*.028
        m.poly("RIME_HEAD","LAPIS",(-w,y,z),(0,y-.221,z+.019),(w,y,z),
               (0,y+.17,z-.131),light=9)
        m.poly("RIME_HEAD","GLAZE",(-w*.58,y,z+.027),(0,y-.13,z+.066),
               (w*.58,y,z+.027),(0,y+.106,z-.042),light=14)
    for s in (-1,1):
        # Nose, brow ridge, cheek tufts and two ringed swept-back horns.
        m.stem("RIME_HEAD","INKY",(s*.242,1.703,3.079),(s*.257,1.713,3.201),.086,.062,6,"t")
        brow="RIME_BROW_L" if s<0 else "RIME_BROW_R"
        m.stem(brow,"IVORY",(s*.179,2.067,2.598),(s*.619,2.19,2.393),.1,.178,6)
        m.stem(brow,"SNOW",(s*.614,2.179,2.388),(s*.911,2.362,2.05),.186,.007,6)
        # A swept ribbon of winter blue beneath the brow, a dark lip
        # curving up into the corner of the jaw, and a pale whisker fan.
        m.stem(brow,"AZURE",(s*.284,2.09,2.675),(s*.646,2.165,2.49),.031,.063,5)
        m.stem(brow,"LAPIS",(s*.644,2.165,2.491),(s*.927,2.163,2.111),.061,.009,5)
        m.stem("LIP","INKY",(s*.38,1.389,2.997),(s*.524,1.42,2.57),.028,.029,4)
        m.stem("LIP","INKY",(s*.524,1.42,2.57),(s*.601,1.50,2.483),.031,.006,4)
        for i in range(2):
            a=(s*(.396+i*.027),1.55+.076*i,2.989-.094*i)
            b=(s*(.736+.145*i),1.452+.138*i,2.539-.053*i)
            c=(s*(1.166+.204*i),1.302+.409*i,1.795-.189*i)
            m.stem("RIME_HEAD","GILT" if i else "IVORY",a,b,.034,.029,5)
            m.stem("RIME_HEAD","SNOW",b,c,.029,.003,4)
        for i in range(3):
            a=(s*(.619-.056*i),1.464+.109*i,2.244-.167*i)
            b=(s*(1.018+.085*i),1.321+.128*i,1.912-.196*i)
            c=(s*(1.313+.022*i),1.421+.241*i,1.721-.238*i)
            m.stem("RIME_HEAD","ICE",a,b,.22,.163,5)
            m.stem("RIME_HEAD","IVORY",b,c,.166,.018,5)
        last=(s*.468,2.182,2.054)
        for joint,pt,r,t in (("GILT",(s*.662,2.423,1.829),.224,.178),
                             ("ANTLER",(s*.723,2.571,1.476),.186,.136),
                             ("GILT",(s*.824,2.679,1.229),.148,.102),
                             ("ANTLER",(s*.954,3.116,.972),.107,.004)):
            m.stem("RIME_HEAD",joint,last,pt,r,t,7,"t")
            last=pt
        ear="EAR_L" if s<0 else "EAR_R"
        m.stem(ear,"AZURE",(s*.556,1.923,1.999),(s*1.251,2.249,1.711),.228,.176,6)
        m.stem(ear,"ICE",(s*1.22,2.236,1.73),(s*1.568,2.553,1.172),.189,.013,6)
        m.poly(ear,"CORAL",(s*.863,2.161,2.104),(s*1.326,2.324,1.781),
               (s*1.066,2.026,2.013),light=10)
    m.stem("BELL_L","GILT",(1.139,2.178,1.809),(1.226,1.94,1.869),.041,.039)
    m.profile("BELL_L",["GILT","ANTLER","GILT"],8,(1.686,.181,.189,1.217,1.865),
              (1.741,.184,.191,1.217,1.865),(1.898,.112,.107,1.22,1.865),
              (1.965,.014,.017,1.226,1.87),caps="b")
    m.stem("BELL_L","GILT",(1.217,1.739,1.87),(1.217,1.613,1.87),.083,.069,6,"t")


def across_lake():
    """At the far shore keep the blue mane, swept sails, postbag and two horns."""
    m=Mesh("shoreline")
    barrel(m,"DRAGON_CHEST",["AZURE","IVORY","SNOW"],7,
           (-1.918,.498,.442,.744),(-.937,1.012,.769,.813),
           (.61,.977,.917,.922),(1.27,.525,.478,.823))
    barrel(m,"THROAT",["ICE","IVORY"],6,
           (.499,.534,.692,1.043),(1.109,.689,.754,1.214),(2.099,.527,.504,1.765))
    barrel(m,"RIME_HEAD",["ICE","SNOW","IVORY","DUSK"],8,
           (1.487,.351,.303,1.803),(2.12,.843,.748,1.837),(2.581,.663,.567,1.775),
           (2.842,.51,.277,1.532),(3.226,.345,.193,1.481))
    barrel(m,"CHIN","IVORY",5,(2.121,.512,.266,1.346),(3.191,.377,.116,1.281))
    for s in (-1,1):
        side="_L" if s<0 else "_R"
        j="SAIL"+side
        a,b,c,d=(s*.611,1.924,.37),(s*1.65,1.773,-3),(s*1.386,.982,-1.892),(s*.977,.58,.417)
        m.poly(j,"LAPIS",a,b,c,d,light=7)
        m.poly(j,"AZURE",a,b,(s*1.476,1.637,-1.16),d,light=9)
        m.stem(j,"DUSK",a,b,.267,.046,5)
        m.stem(j,"ANTLER",a,(s*.996,2.468,-.043),.143,0,4)
        for i in range(5):
            m.poly(j,"SNOW",(s*(.727+.166*i),1.86,.266-.402*i),
                   (s*1.349,.628+.18*i,-.879-.421*i),
                   (s*1.618,1.237+.118*i,-1.113-.414*i),light=12)
        m.stem("EAR"+side,"ICE",(s*.575,1.916,2.064),(s*1.56,2.543,1.184),.315,0,5)
        m.stem("RIME_HEAD","GILT",(s*.443,2.186,2.078),(s*.831,2.685,1.21),.214,.119,5)
        m.stem("RIME_HEAD","ANTLER",(s*.831,2.685,1.21),(s*.948,3.097,.987),.12,0,4)
        m.stem("RIME_HEAD","IVORY",(s*.575,1.65,2.141),(s*1.313,1.403,1.774),.287,0,5)
        m.stem("RIME_HEAD","DUSK",(s*.337,1.848,2.765),(s*.74,1.927,2.533),.078,.046,4)
        barrel(m,"FORE"+side,"SNOW",5,(.513,.482,.352,.548,s*.731),(1.831,.347,.209,.256,s*.817))
        barrel(m,"HIND"+side,"ICE",5,(-1.621,.502,.386,.466,s*.797),(-.535,.347,.278,.245,s*.923))
    m.stem("DRAGON_CHEST","SCARLET",(0,.97,.29),(0,.97,.859),1.06,.918,8)
    m.stem("DRAGON_CHEST","GILT",(.809,1.192,.526),(1.149,1.192,.526),.471,.41,6,"t")
    m.stem("HAUNCH","AZURE",(0,.779,-1.708),(1.524,.442,-2.519),.565,.412,6)
    m.stem("HAUNCH","ICE",(1.477,.446,-2.519),(2.518,.313,-1.61),.428,.291,6)
    m.stem("RUDDER","LAPIS",(2.518,.313,-1.61),(2.143,.422,-.206),.307,.272,6)
    m.stem("RUDDER","GLAZE",(2.143,.422,-.206),(1.933,.513,.718),.287,.012,5)
    return m


def orbit(s,x,y,z):
    return (s*(.565+x*.769+z*.646),1.879+y,2.659-x*.652+z*.766)


def eyes(closed):
    m=Mesh("dreaming" if closed else "brightEyes")
    for s in (-1,1):
        def pt(x,y,z):
            return orbit(s,x,y,z)
        if closed:
            for i in range(6):
                a,b=(i-3)*.078,(i-2)*.078
                m.stem("RIME_HEAD","INKY",pt(a,1.978*a*a-.109,.022),pt(b,1.978*b*b-.109,.022),
                       .033,.029,4)
        else:
            for color,x,y,w,h,z in [("INKY",0,0,.245,.211,0),("DUSK",0,-.007,.215,.187,.011),
                                    ("GILT",0,-.024,.203,.172,.021),("AMBER",0,-.062,.179,.134,.032),
                                    ("INKY",-.017,.013,.101,.155,.044),("SNOW",-.101,.091,.057,.062,.055),
                                    ("IVORY",.063,-.078,.026,.027,.066)]:
                m.poly("RIME_HEAD",color,*[pt(x+w*cos(i*tau/12),y+h*sin(i*tau/12),z)
                                       for i in range(12)],light=12)
            m.poly("RIME_HEAD","INKY",pt(.18,.09,.012),pt(.326,.137,.0),
                   pt(.211,-.014,.005),light=9)
        for i in range(3):
            x=.027+i*.097
            m.poly("RIME_HEAD","AZURE",pt(x,-.241,-.003),pt(x+.063,-.259,-.012),
                   pt(x+.083,-.336,-.056),light=11)
    return m


def lids():
    m=Mesh("iceLids")
    for s in (-1,1):
        # One moving upper eyelid. The amber iris stays round underneath.
        def lash(i,level):
            x=i*.062
            bottom=-.231+2.98*x*x
            return orbit(s,x,[.239,bottom+.029,bottom][level],.083)
        for i in range(-4,4):
            for k,c in enumerate(("IVORY","INKY")):
                m.poly("RIME_LID",c,lash(i,k),lash(i+1,k),lash(i+1,k+1),lash(i,k+1),
                       light=10 if k else 15)
    return m


def harness(m):
    # Three sun sockets on a red, wool-lined mail harness.
    barrel(m,"DRAGON_CHEST",["GILT","SCARLET","GILT"],11,(.283,1.066,.885,.966),
           (.359,1.085,.898,.967),(.769,1.028,.871,.992),(.819,.954,.866,.977))
    for j in range(3):
        y=1.507-.368*j
        x=.913+.123*sin(j*1.383)
        m.stem("DRAGON_CHEST","GILT",(x-.121,y,.542),(x+.099,y,.542),.224,.209,9,"t")
        m.stem("DRAGON_CHEST","CUP",(x+.092,y,.542),(x+.16,y,.542),.167,.141,9,"t")
    m.profile("DRAGON_CHEST",["LEATHER","SCARLET","GILT"],8,(1.092,.306,.61,-1.077,-.236),
              (1.409,.363,.721,-1.116,-.231),(1.506,.373,.731,-1.124,-.229),
              (1.556,.331,.704,-1.114,-.232),caps="bt")
    for i in (-1,0,1):
        m.stem("DRAGON_CHEST","IVORY",(-1.159,1.386,i*.37-.17),(-1.183,1.722+.079*i,i*.37-.21),
               .131,.128,6,"t")


if __name__=="__main__":
    m=Mesh("rimeBody")
    pelt(m)
    trim=Mesh("rimeSails")
    for side in (-1,1):
        sail(trim,side)
    harness(trim)
    h=Mesh("rimeHead")
    crown(h)
    export("windwyrm.h",[m,trim,h,eyes(True),eyes(False),lids(),across_lake()]+flying())
