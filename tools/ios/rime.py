"""Rime's flying coat, winter feet and long flight feathers.

The shell, rider and head all follow the original courier's breast.
Use a second set of bind-space keys for the ankles, claws and fan.
"""
from math import cos, sin, tau, pi
from organic import Mesh, export, oval, plume, coat, curve, along, unit, sub, cross, barrel


def part(name, near):
    return Mesh("dfRime"+name+("" if near else "Small"))


def blend(a, b, t):
    return tuple(x+t*(y-x) for x,y in zip(a,b))


def breast(near):
    m = part("Mantle",near)
    # The tail is a single surface. Each bend shares a complete ring
    # with the next vertebra so there are no open ends on a bank.
    rows = [("RTip",-5.31,.469,.057,.046),("RTip",-4.95,.504,.145,.123),
            ("RTip",-4.37,.512,.227,.219),("RThird",-3.961,.556,.258,.241),
            ("RThird",-3.432,.61,.348,.301),("RSecond",-2.958,.675,.39,.359),
            ("RSecond",-2.492,.708,.476,.429),("RFirst",-2.074,.753,.62,.529),
            ("RFirst",-1.616,.806,.79,.638),("RChest",-1.301,.824,.91,.697),
            ("RChest",-.979,.844,.991,.746),("RChest",-.503,.898,1.019,.816),
            ("RChest",-.044,.941,1.056,.854),("RChest",.398,.96,1.002,.836),
            ("RChest",.801,.946,.896,.824),("RThroat",1.139,1.084,.752,.724),
            ("RThroat",1.391,1.282,.594,.63),("RThroat",1.698,1.548,.542,.558),
            ("RThroat",2.074,1.705,.526,.534)]
    def shade(k,h):
        if h<-.43:
            return "RButter" if k>8 else "RSky"
        if k<10 and h>.25:
            return "RHoar"
        if k<7 and h<-.02:
            return "RIce"
        return "RPearl" if h>.12 else "RWhite"
    coat(m,rows,18 if near else 11,shade)
    # Broad, downy neck ruff and two ranks of swept shoulder scales.
    for s in (-1,1):
        for i in range(4 if near else 3):
            x,y,z=.534+.046*i,1.285+.125*i,1.103+.201*i
            plume(m,"RThroat","RWhite" if i%2 else "RFrost",
                  (s*x*.62,y-.104,z+.294),(s*x,y+.037,z+.063),
                  (s*(x+.201),y+.156,z-.35),.212,.086,(s,0,0),7)
        if near:
            for i in range(4):
                z=-.633-i*.205
                x=.703-.051*i
                y=1.416-.058*i
                plume(m,"RChest","RIce" if i==2 else "RPearl",
                      (s*x,y,z),(s*(x+.131),y-.09,z-.083),
                      (s*(x+.181),y-.303,z-.322),.127,.059,(s,.24,0),6)
    return m


def vane(m,bone,base,elbow,tip,wide,depth,paint,side=(0,1,0),count=7):
    """Curved quill with a keeled top, slim underside and a stepped band."""
    axis=unit(sub(tip,base))
    out=unit(cross(axis,side))
    up=cross(out,axis)
    loops=[]
    for t,w,h in [(0,.32,.41),(.37,.97,1),(.57,1,.83),(.66,.93,.68),
                  (.84,.62,.54),(.955,.254,.175),(1,0,0)]:
        p=blend(blend(base,elbow,t),blend(elbow,tip,t),t)
        loops.append([along(along(p,out,wide*w*sin(tau*i/count)),up,depth*h*cos(tau*i/count))
                      for i in range(count)])
    m.loft(bone,paint,loops,"b")


def fan(near):
    m=part("Train",near)
    # Split swallow tail and one longer gold courier's quill.
    for i in range(-3,4):
        a=abs(i)
        bone="RFan0" if i<0 else "RFan1" if i>0 else "RTip"
        tip=(i*.492,.472+.06*a,-6.62+.144*a**2)
        # Outer vanes need enough overlap at the yoke when both fans open.
        if a==3:
            tip=(i*.473,.657,-5.703)
        vane(m,bone,(0,.501,-4.438),(i*.206,.669,-5.519+.026*a*a),tip,
             .259 if a else .225,.093,
             ["RBlue","RLapis","RGold","RAzure","RIce","RFrost"] if i else
             ["RButter","RButter","RGold","RGold","RHoney","RButter"],count=8 if near else 5)
    for j,(bone,z,y,r) in enumerate([("RFirst",-1.506,1.448,.72),("RFirst",-2.092,1.24,.579),
            ("RSecond",-2.575,1.136,.465),("RSecond",-3.044,.98,.405),
            ("RThird",-3.49,.882,.311),("RThird",-3.974,.776,.255),
            ("RTip",-4.394,.705,.201)]):
        height=.422-j*.034
        # Lap the light tips over the darker roots, like shingles.
        # A paired crest reads as a sweep even when seen straight on.
        stem=[(0,y-.154,z+.141),(0,y+.063,z-.062),
              (0,y+.6*height,z-.308),(0,y+height,z-.667)]
        limb(m,bone,["RAzure","RIce","RFrost"],stem,
             (.123,.14,.091,.009),(.14,.149,.117,.01),8 if near else 5)
        if near or not j%2:
            for s in (-1,1):
                plume(m,bone,"RHoar" if j%2 else "RIce",
                      (s*r*.223,y-.139,z+.08),(s*r*.487,y+.048,z-.108),
                      (s*r*.935,y+.158,z-.482),height*.322,.072,(s,.7,0),6)
    return m


def limb(m,bone,tones,points,widths,depths,n,side=(1,0,0)):
    """Tapered rings around the curved axis of one upper or lower limb."""
    loops=[]
    for i,p in enumerate(points):
        axis=unit(sub(points[min(i+1,len(points)-1)],points[max(i-1,0)]))
        forward=unit(cross(axis,side))
        side=cross(forward,axis)
        loops.append([along(along(p,side,widths[i]*cos(tau*j/n)),forward,depths[i]*sin(tau*j/n))
                      for j in range(n)])
    m.loft(bone,tones,loops,"bt")


def legs(near,back):
    m=part("Haunch" if back else "Shoulder",near)
    n=11 if near else 7
    for k,s in enumerate((-1,1)):
        num=str(k+2*back)
        upper,lower="RUpper"+num,"RLower"+num
        if back:
            # The round haunch wraps around the side of the rump.
            points=[(.471,1.276,-1.626),(.623,.985,-1.383),(.774,.746,-1.212),
                    (.878,.501,-1.012),(.903,.338,-.929),(.901,.243,-.95)]
            widths=(.193,.427,.423,.335,.261,.161)
            depths=(.293,.565,.51,.373,.279,.187)
            fore=[(.904,.351,-.828),(.95,.292,-1.059),(.993,.227,-1.389),
                  (.991,.173,-1.721),(.977,.19,-1.93),(.968,.196,-2.029)]
        else:
            points=[(.571,1.296,.805),(.751,1.036,.645),(.911,.801,.429),
                    (.987,.571,.266),(1.01,.381,.187),(1.003,.271,.172)]
            widths=(.174,.352,.306,.248,.211,.151)
            depths=(.209,.392,.367,.293,.237,.169)
            fore=[(1.001,.445,.082),(1.034,.322,.272),(1.025,.179,.456),
                  (.972,.049,.723),(.919,-.036,.866),(.889,-.067,.921)]
        def both(rows):
            return [(s*x,y,z) for x,y,z in rows]
        limb(m,upper,["RIce","RPearl","RWhite","RWhite","RSky"],
             both(points),widths,depths,n)
        limb(m,lower,["RWhite","RPearl","RHoar","RIce","RHoar"],both(fore),
             (.164,.243,.242,.185,.184,.131),(.192,.293,.274,.187,.168,.133),n)
        # Tufts turn with the thigh and overlap the shin on compression.
        for i in range(3 if near else 2):
            j=1+i
            x,y,z=points[j]
            x+=widths[j]*.87
            plume(m,upper,("RWhite","RIce","RHoar")[i],
                  (s*(x-.144),y+.091,z+.166),(s*x,y-.021,z-.053),
                  (s*(x+.028),y-.218,z-.393),.169-.019*i,.093,(s,0,0),7 if near else 5)
        x,y,z=fore[-2]
        if not back:
            # The gold cuff belongs to the foreleg, just above the wrist.
            curve(m,lower,"RGold",both([(.991,.082,.661),(.969,.046,.733),
                                       (.936,.013,.779)]),(.211,.217,.197),n)
        if near:
            for i in range(2):
                a,b,c=fore[2+i]
                plume(m,lower,"RFrost" if not i else "RIce",
                      (s*(a+.101),b+.056,c+.119),(s*(a+.217),b,c-.038),
                      (s*(a+.216),b-.034,c-.33),.087,.038,(s,0,0),6)
    return m


def paws(near,back):
    m=part("Hindfeet" if back else "Forefeet",near)
    for k,s in enumerate((-1,1)):
        num=str(k+2*back)
        paw,claw="RPaw"+num,"RClaw"+num
        x,y,z=(.974,.186,-1.911) if back else (.922,-.038,.852)
        def p(dx,dy,dz):
            return (s*(x+dx),y+dy,z+dz)
        # A little bridge of fur, a dark pad, and three pale knuckles.
        tip=p(-.048,-.204,-.436) if back else p(-.032,-.265,.132)
        root=p(-.021,-.136,-.233) if back else p(-.016,-.135,.097)
        limb(m,paw,["RIce","RIce","RWhite","RPearl"],
             [p(.019,.052,.049 if back else -.044),p(0,0,0),root,tip,
              along(tip,(0,-.42,-1) if back else (0,-1,-.15),.129)],
             (.136,.187,.198,.236,.144),(.123,.174,.189,.172,.085),9 if near else 6)
        if near:
            oval(m,paw,"RBlue",along(root,(0,-1,0) if back else (0,0,-1),.132),
                 (.132,.076,.133),8,4,0 if back else 1.42)
        for j in (-1,0,1):
            r=abs(j)
            h=(s*j*.142, .008*r if back else .063*r, .066*r if back else -.021*r)
            base=along(tip,h,1)
            oval(m,claw,"RWhite" if not r else "RIce",base,(.108,.136,.161),
                 8 if near else 6,5 if near else 3,.236 if back else -.671)
            line=[(0,0,0),(.011,-.038,-.099),(.014,-.103,-.169),(.003,-.248,-.275)] if back else [
                  (0,0,0),(.007,-.118,-.016),(.013,-.193,-.077),(.003,-.257,-.208)]
            curve(m,claw,["RHoney","RHoney","RGold"],
                  [along(base,(s*j*a,b,c),1) for a,b,c in line],
                  (.092,.093,.063,0),7 if near else 5)
        # The inner spur sweeps back instead of splaying like a finger.
        if near:
            curve(m,paw,"RHoney",[p(-.126,-.061,-.065),p(-.211,-.13,-.103),
                  p(-.23,-.247,-.221)],(.086,.073,0),6)
    return m

def pinions(near,k):
    m=part("Port" if not k else "Starboard",near)
    s=-1 if not k else 1
    arm,hand,tip,outside=(name+str(k) for name in ("RSail","RWrist","RPinion","RQuills"))
    # Headwind rolls over the cambered upper surface, then breaks into
    # the notched trailing edge. The foremost edge wraps around a spar.
    bars=[("RChest",.731,1.263,.394,.689,.974,-1.18,.229),
          (arm,1.194,1.371,.676,1.097,.839,-1.538,.254),
          (arm,1.982,1.539,.923,1.776,.843,-1.773,.223),
          (arm,2.933,1.673,1.153,2.578,.898,-1.873,.206),
          (hand,3.422,1.662,1.058,3.233,.916,-1.817,.184),
          (hand,3.967,1.54,.88,3.775,.983,-1.716,.169),
          (tip,4.638,1.452,.731,4.543,1.017,-1.491,.147),
          (tip,5.237,1.417,.643,5.168,1.063,-1.141,.121),
          (tip,5.834,1.346,.471,5.885,1.127,-.76,.081)]
    def point(i,ratio,lift=0):
        _,x,y,z,a,b,c,r=bars[i]
        upper=.292*sin(ratio*pi)+r*(1-ratio)**3
        return (s*(x+ratio*(a-x)),y+ratio*(b-y)+upper+lift,z+ratio*(c-z))

    # Each pair of ribs shares vertices through all three main hinges.
    top=[(0,"RPearl"),(.105,"RWhite"),(.264,"RIce"),(.413,"RButter"),
         (.468,"RGold"),(.524,"RAzure"),(.697,"RBlue"),(.851,"RLapis"),(1,None)]
    for i in range(len(bars)-1):
        a,b=bars[i][0],bars[i+1][0]
        for (t,color),(v,_) in zip(top,top[1:]):
            m.poly((a,b,b,a),color,point(i,t),point(i+1,t),point(i+1,v),point(i,v),
                   light=11 if t<.4 else 9)
        # Inlaid darts break up the indigo bar. All three corners
        # move with the ribs, including across the elbow.
        u=point(i,.511,.031)
        v=point(i+1,.511,.031)
        c=point(i,.803,.032)
        d=point(i+1,.803,.032)
        m.poly((a,b,a),"RGold" if i==3 else "RIce",u,v,c,light=10)
        m.poly((b,b,a),"RBlue",v,d,c,light=10)
        n=10 if near else 6
        def edge(j,u):
            _,x,y,z,*others,r=bars[j]
            return (s*x,y+r*cos(u),z+r*1.18*sin(u))
        for j in range(n):
            u,v=tau*j/n,tau*(j+1)/n
            color="RIce" if j<2 else "RBlue" if j<n*.69 else "RPearl"
            if i==3 and j<n//2:
                color="RHoney"
            m.poly((a,b,b,a),color,edge(i,u),edge(i+1,u),edge(i+1,v),edge(i,v),
                   light=int(9+3*cos(u)))
    # One hooked thumb at the forward bend of each wing.
    curve(m,hand,["RHoney","RGold","RButter"],[(s*2.914,1.681,1.132),
          (s*3.168,1.855,1.389),(s*3.458,1.927,1.59),(s*3.724,1.916,1.665)],
          (.194,.16,.091,0),9 if near else 5)
    oval(m,arm,"RHoney",(s*2.952,1.686,1.161),(.207,.234,.261),8,4)
    return m


def flight_feathers(near,k,outer):
    m=part(("Left" if not k else "Right")+("Flight" if outer else "Coverts"),near)
    s=-1 if not k else 1
    arm,hand,tip,ends=(name+str(k) for name in ("RSail","RWrist","RPinion","RQuills"))
    # A broad inner fan bears the load. The outer primaries separate,
    # trail behind the bend and narrow down to a gold-edged point.
    if outer:
        count=14 if near else 11
        for i in range(count):
            t=i/(count-1)
            x=1.044+4.682*t
            bone=arm if x<=2.97 else hand if x<=4.015 else tip if x<4.81 else ends
            reach=.061*t+1.098*t*t-.049
            y=1.14+.322*sin(t*2.42)
            z=-2.301-.721*sin(t*pi)+1.032*t**6
            base=(s*x,y-.027,.25+.43*sin(t*3.23))
            end=(s*(x+reach),.558+.42*t-.187*sin(t*4.26)+.102*t**7,z)
            middle=(s*(x+.141+.164*t),y-.024,-.96+.531*t**6)
            light=i in (2,count-4)
            band="RAzure" if i%2 else "RIce"
            vane(m,bone,base,middle,end,(.265+.103*t)*14/count,.103-.046*t,
                 ["RBlue","RBlue","RLapis",band,"RIce" if not light else "RButter",
                  "RGold" if light else "RFrost"] if i%3!=1 else
                 ["RAzure","RBlue","RLapis",band,"RAzure","RBlue"],count=7 if near else 5)
    else:
        count=16 if near else 10
        for i in range(count):
            t=i/(count-1)
            x=.913+4.666*t
            bone=arm if x<2.936 else hand if x<3.994 else tip
            y=1.438+.46*sin(t*3.166)
            z=.603+.426*sin(t*3.278)
            plume(m,bone,"RHoar" if i%3==0 else "RPearl",
                  (s*x,y-.114,z),(s*(x+.033),y+.042,z-.348),
                  (s*(x+.119+.181*t),y-.151,-.327-.142*(i%2)+.317*t**5),
                  .21*16/count,.066,(0,1,0),7 if near else 5)
            if near:
                plume(m,bone,"RIce" if i%2==0 else "RWhite",
                      (s*x,y-.073,z-.444),(s*(x+.041),y-.013,z-.645),
                      (s*(x+.127),y-.209,-.638+.531*t**5),
                      .154,.048,(0,1,0),5)
    return m

def mailsack(near):
    m=part("Post",near)
    # The wind sanctuary's mail bag always rides to port. Three lamps
    # sit on the other side and stay recognizable against the red wool.
    bone="RChest"
    n=16 if near else 10
    barrel(m,bone,["RGold","RRed","RClaret","RGold"],n,
           (.231,1.081,.883,.951),(.315,1.089,.902,.955),(.628,1.061,.916,.955),
           (.739,1.041,.902,.962),(.802,1.006,.875,.974))
    m.profile(bone,["RLeather","RRed","RClaret","RHoney","RLeather"],n,
              (1.173,.991,.829,0,-.264),(1.49,.841,.923,0,-.266),
              (1.737,.606,.773,0,-.256),(1.841,.499,.633,0,-.242),
              (1.892,.431,.593,0,-.222),(1.941,.322,.521,0,-.217),caps="t")
    for s in (-1,1):
        curve(m,bone,"RGold",[(s*.177,1.846,.174),(s*.243,2.031,.355),
                              (s*.282,2.016,.443)],(.105,.078,.038),7)
    for j in range(3):
        y=1.482-.361*j
        x=.927+.124*sin(j*1.383)
        m.stem(bone,"RHoney",(x-.16,y,.512),(x+.14,y,.512),.221,.198,n,"t")
        m.stem(bone,"RButter",(x+.112,y,.512),(x+.166,y,.512),.167,.163,n,"t")
        oval(m,bone,"RLamp",(x+.159,y,.512),(.062,.126,.126),10 if near else 6,5 if near else 3)
    m.profile(bone,["RLeather","RRed","RHoney","RClaret"],n,
              (1.035,.243,.509,-1.083,-.306),(1.176,.343,.659,-1.095,-.323),
              (1.412,.35,.661,-1.112,-.311),(1.479,.352,.673,-1.132,-.304),
              (1.557,.309,.617,-1.147,-.298),caps="bt")
    for i in (-1,0,1):
        z=i*.331-.268
        a=(-1.148,1.422,z)
        b=(-1.194+i*.087,1.777+.076*i,z-.095)
        m.stem(bone,"RButter",a,b,.119,.11,8,"t")
        m.stem(bone,"RRed",blend(a,b,.52),blend(a,b,.74),.123,.122,8)
    if near:
        oval(m,bone,"RGold",(-1.441,1.352,-.328),(.061,.102,.107),8,5)
        oval(m,bone,"RGold",(0,1.655,-1.072),(.119,.119,.042),9,5)
        for s in (-1,1):
            plume(m,bone,"RHoney",(0,1.644,-1.066),(s*.217,1.716,-1.013),
                  (s*.472,1.738,-.847),.053,.024,(0,0,-1),5)
    return m


if __name__=="__main__":
    pieces=[]
    for close in (False,True):
        parts=[breast(close),fan(close),mailsack(close),legs(close,False),legs(close,True),
               paws(close,False),paws(close,True)]
        for k in (0,1):
            parts.extend([pinions(close,k),flight_feathers(close,k,True),
                          flight_feathers(close,k,False)])
        pieces.extend(parts)
        print("Rime", "close" if close else "distance",sum(len(m.faces) for m in parts),"faces")
    export("DFRime.inc",pieces)
