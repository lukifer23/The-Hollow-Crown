"""Hair design for the people of Avarra. All locks follow authored curves.

Each cross section is a centre, half-width and depth. An outward normal
keeps the ribbon of reflected light on the outside of the curl.
"""
from math import cos, sin, tau
from sculpt import Mesh, cross, unit, sub

CROWN = "NECK"


class FieldCut(Mesh):
    """Keep the outer profile, reduce the sides of a lock at game scale."""
    def __init__(self,name):
        super().__init__(name+"Field")

    def profile(self,bone,color,n,*levels,**options):
        return super().profile(bone,color,4 if n<=7 else 7,*levels,**options)

    def stem(self,bone,color,a,b,r0,r1,n=5,caps=""):
        return super().stem(bone,color,a,b,r0,r1,4,caps)



def lock(m, levels, normal=(0,0,1), joint=CROWN, bright=True):
    sides=4 if isinstance(m,FieldCut) else 5
    rings=[]
    for i,(x,y,z,w,d) in enumerate(levels):
        t=unit(sub(levels[min(i+1,len(levels)-1)][:3],levels[max(0,i-1)][:3]))
        s=unit(cross(normal,t))
        n=cross(t,s)
        rings.append([tuple(a + w*r*cos(tau*k/sides) + d*v*sin(tau*k/sides)
                           for a,r,v in zip((x,y,z),s,n)) for k in range(sides)])
    for h,(low,high) in enumerate(zip(rings,rings[1:])):
        for k in range(sides):
            shade="HAIRLIGHT" if bright and k==2 and h==1 else "HAIR"
            light=(4,9,10,7,5)[k]-(h==len(rings)-2)*2
            m.poly(joint,shade,low[k-1],low[k],high[k],high[k-1],light=light)


def crown():
    # One cap from the hairline to the crown. Lower the back ring into the
    # nape instead of putting two overlapping solid caps under every style.
    m = Mesh("crown")
    rings = []
    for h, w, d, z, tuck in (
            (1.748, .225, .176, -.043, .259),
            (1.786, .264, .242, -.013, .163),
            (1.877, .232, .236, -.002, .063),
            (1.951, .115, .142, -.006, .006)):
        row = []
        for i in range(10):
            a = i * tau/10
            t = (1-cos(a))*.5
            row.append((w*sin(a), h-tuck*t*t, z+d*cos(a)))
        rings.append(row)
    m.loft(CROWN, ["BROW","HAIR","HAIR"], rings,"t")
    return m


def foundation(low=False):
    m=Mesh("farHair" if low else "haircut")
    n=6 if low else 10
    # Side part, sloping nape. Keep the ears clear.
    m.profile(CROWN,"HAIR",n,(1.474,.166,.106,0,-.126),
              (1.67,.257,.187,0,-.075),(1.84,.238,.214,0,-.028),
              (1.934,.142,.154,0,-.02),caps="bt")
    m.profile(CROWN,"HAIR",n,(1.758,.254,.242,0,.004),
              (1.864,.241,.238,.014,.009),(1.956,.103,.131,.021,-.009),caps="t")
    return m


def fringe(m, trim=False):
    # A centre part falling diagonally over the near brow.
    lock(m,[(.116,1.903,.085,.075,.046),(.086,1.863,.19,.098,.066),
            (.004,1.784,.231,.081,.046),(-.088,1.722,.233,0,0)])
    lock(m,[(.051,1.906,.154,.071,.041),(-.062,1.86,.212,.072,.054),
            (-.159,1.789,.185,.058,.048),(-.206,1.699,.153,0,0)],(-.4,0,1))
    lock(m,[(.074,1.906,.153,.07,.055),(.158,1.825,.187,.079,.058),
            (.192,1.751,.168,.044,.038),(.202,1.692,.141,0,0)],(.4,0,1))
    if trim:
        return
    lock(m,[(.086,1.87,.155,.063,.05),(.067,1.808,.219,.06,.042),
            (.055,1.762,.235,.033,.024),(.062,1.718,.249,0,0)],bright=False)
    for s in (-1,1):
        lock(m,[(s*.188,1.8,.11,.086,.063),(s*.203,1.693,.124,.067,.048),
                (s*.207,1.585,.116,.043,.032),(s*.182,1.512,.131,0,0)],
                (s,.1,.6), bright=s<0)


def forelock(m, cropped=False):
    # A lock turning back on itself at the part. Two bright strokes lead
    # into a dark tip, with a loose strand over the farther temple.
    fine=not isinstance(m, FieldCut)
    if cropped:
        stroke(m,"BROW",(-.138,1.822,.243,.002),(-.031,1.889,.258,.012),
               (.096,1.913,.249,.012),(.215,1.943,.198,0),light=14)
        stroke(m,"HAIRLIGHT",(-.083,1.839,.266,0),(.04,1.884,.259,.016),
               (.156,1.91,.222,.002),light=12)
        if fine:
            lock(m,[(-.084,1.879,.155,.055,.031),(-.111,1.792,.236,.037,.028),
                    (-.064,1.759,.262,.026,.014),(-.033,1.687,.245,0,0)])
            lock(m,[(.036,1.845,.182,.053,.028),(.132,1.904,.194,.052,.044),
                    (.216,1.959,.196,.047,.048),(.284,1.972,.094,0,0)],(0,1,.5))
        return
    stroke(m,"BROW",(.097,1.899,.224,0),(.088,1.834,.282,.009),
           (.022,1.768,.278,.008),(-.044,1.739,.249,0),light=13)
    stroke(m,"HAIRLIGHT",(.05,1.883,.254,0),(.021,1.837,.294,.012),
           (-.017,1.809,.281,0),light=13)
    if fine:
        lock(m,[(.129,1.915,.065,.059,.029),(.077,1.908,.204,.051,.037),
                (.097,1.812,.268,.031,.028),(.029,1.713,.259,0,0)],bright=False)
        lock(m,[(-.095,1.836,.142,.057,.031),(-.157,1.741,.184,.041,.023),
                (-.16,1.632,.163,.026,.016),(-.129,1.57,.173,0,0)],(-.28,.14,1))
        stroke(m,"BROW",(-.023,1.89,.24,0),(-.132,1.824,.246,.01),
               (-.173,1.762,.207,.008),(-.192,1.713,.157,0),light=12)
        stroke(m,"HAIRLIGHT",(.12,1.902,.208,.001),(.155,1.836,.251,.013),
               (.185,1.804,.221,.001),light=12)


def nape(m):
    steps=5 if isinstance(m,FieldCut) else 7
    for k in range(steps):
        a=(k/(steps-1)-.5)*2.574
        s,c=sin(a),cos(a)
        lock(m,[(s*.218,1.749,-c*.177-.031,.087,.061),
                (s*.225,1.622,-c*.215-.028,.097,.052),
                (s*.204,1.533,-c*.194-.041,.063,.04),
                (s*.208+.024,1.406+.053*(k%2),-c*.173-.062,0,0)],
             (s,0,-c),bright=k in (2,5))


def stroke(m, paint, *points, joint=CROWN, light=12):
    """Tapered patches on the back of a lock. Widths follow the local tangent."""
    def edge(k,side):
        x,y,z,w=points[k]
        dx,dy,_,_=sub(points[min(k+1,len(points)-1)],points[max(0,k-1)])
        d=(dx*dx+dy*dy)**.5
        return (x-side*w*dy/d,y+side*w*dx/d,z)
    for k in range(len(points)-1):
        m.poly(joint,paint,edge(k,-1),edge(k,1),edge(k+1,1),edge(k+1,-1),light=light)


def glint(m,x,y,z,w,h,paint="TRIM",joint=CROWN):
    m.poly(joint,paint,(x-w,y,z),(x,y+h,z),(x+w,y,z),(x,y-h,z),light=15)


def sweep(m, under=False):
    # Side locks follow the comb down and away from the part.
    for s in (-1,1):
        for j in range(1 if under and isinstance(m,FieldCut) else 2):
            y=1.794+.071*j
            lock(m,[(s*.039,y,-.198,.062,.039),
                    (s*.129,y-.063,-.229,.06,.051),
                    (s*.207,y-.107,-.168,.052,.045),
                    (s*.268,y-.156,-.13,0,0)],(s*.45,0,-1),bright=j==1)


def pony(build=Mesh):
    m=build("ribbonKnot")
    fringe(m)
    forelock(m)
    nape(m)
    sweep(m,True)
    # Tied into a loose spray, with its own swinging joint.
    m.stem(CROWN,"HAIR",(-.022,1.81,-.117),(.042,1.87,-.289),.162,.089,7)
    m.stem(CROWN,"BRASS",(.026,1.854,-.241),(.042,1.884,-.315),.123,.108,7,"t")
    m.stem(CROWN,"TRIM",(.031,1.877,-.276),(.044,1.891,-.313),.124,.113,7)
    for i in (-1,0,1):
        x=.048+.064*i
        lock(m,[(.043,1.884,-.281,.076,.078),(x,1.945-abs(i)*.045,-.414,.115,.107),
                (x+.037*i,1.798,-.494+abs(i)*.044,.086,.089),
                (x+.067*i,1.643,-.451+abs(i)*.021,.065,.067),
                (x+.051*i,1.44+.07*i,-.433,0,0)],(i,.73,-1),"PLUME")
    lock(m,[(.042,1.89,-.282,.076,.075),(.089,1.959,-.419,.111,.092),
            (.138,1.889,-.516,.067,.053),(.127,1.783,-.565,0,0)], (1,.9,-1),"PLUME")
    for s in (-1,1):
        m.stem("PLUME","TRIM",(.044,1.881,-.317),(.054+.198*s,1.798,-.342),.029,.047,4,"t")
    for i in (-1,0,1):
        x=.044+.106*i
        stroke(m,"BROW",(x-.025,1.953-.04*abs(i),-.509+.049*abs(i),0),
               (x+.014*i,1.813,-.598+.057*abs(i),.017),
               (x+.029*i,1.652,-.524+.017*abs(i),.014),
               (x+.051*i,1.532+.067*i,-.465,0),joint="PLUME",light=10)
        stroke(m,"HAIRLIGHT",(x,1.893,-.571+.047*abs(i),0),
               (x-.028,1.788,-.595+.04*abs(i),.021),
               (x,1.722,-.577+.036*abs(i),0),joint="PLUME",light=11)
    return m


def crop(build=Mesh):
    m=build("windcut")
    forelock(m,True)
    nape(m)
    sweep(m)
    for i in range(3):
        x=.097*i-.033
        lock(m,[(x-.154,1.893,-.124,.057,.033),(x-.039,1.864,-.224,.081,.056),
                (x+.021,1.769,-.24,.074,.034),(x+.127,1.713,-.267+.053*i,0,0)],
             (0,.31,-1),bright=i==0)
    # Short, windswept crown. Fan the front locks from a low part.
    for i in range(4):
        z=.184-.086*i
        lock(m,[(-.179,1.752,z-.063,.087,.031),(-.074,1.855,z,.106,.072),
                (.107,1.928-.016*i,z-.004,.129,.076),(.263,1.974-.022*i,z-.044,0,0)],
             (0,1,.5-i*.18),bright=i in (0,2))
    lock(m,[(-.164,1.767,.15,.057,.038),(-.026,1.824,.221,.084,.052),
            (.126,1.809,.211,.071,.037),(.247,1.874,.164,0,0)])
    lock(m,[(-.171,1.854,.107,.083,.054),(-.064,1.81,.232,.075,.055),
            (-.057,1.773,.249,.036,.03),(.027,1.704,.242,0,0)])
    for s in (-1,1):
        lock(m,[(s*.18,1.834,.091,.106,.067),(s*.217,1.734,.092,.092,.043),
                (s*.208,1.645,.097,.048,.026),(s*.213,1.553,.091,0,0)],(s,0,.4))
        lock(m,[(s*.161,1.882,0,.113,.054),(s*.218,1.79,-.072,.098,.058),
                (s*.262,1.698,-.121,.075,.056),(s*.313,1.657,-.171,0,0)],(s,.1,-.4))
    return m


def wave(build=Mesh):
    m=build("longWave")
    fringe(m)
    forelock(m)
    # A wave over the shoulder, moving with the roots of the hair.
    if not isinstance(m,FieldCut):
        lock(m,[(.19,1.811,.062,.076,.081),(.231,1.682,.119,.074,.06),
                (.209,1.548,.132,.044,.054),(.248,1.418,.183,.076,.052),
                (.262,1.272,.2,.066,.054),(.217,1.144,.235,0,0)],(.7,.06,1),joint="MANE")
        stroke(m,"HAIRLIGHT",(.215,1.545,.186,0),(.23,1.416,.241,.014),
               (.271,1.32,.265,.009),(.218,1.217,.249,0),joint="MANE",light=12)
    steps=7 if isinstance(m,FieldCut) else 9
    for i in range(steps):
        a=(i/(steps-1)-.5)*2.776
        s,c=sin(a),cos(a)
        curl=.043*sin(i*2.62)
        lock(m,[(s*.203,1.813,-c*.171,.094,.061),
                (s*.251+curl*.45,1.702,-c*.224-.04,.105,.071),
                (s*.237+curl,1.53,-c*.266-.046,.095,.085),
                (s*.283-curl*.68,1.362,-c*.335-.087,.125,.079),
                (s*.312+.018-curl,1.236,-c*.322-.091,.11,.093),
                (s*.373+.063,1.074+.074*(i%3),-c*.397-.039,0,0)],
             (s,0,-c),joint="MANE",bright=False)
        if abs(s)<.94:
            stroke(m,"BROW",(s*.255+.021,1.68,-c*.26-.076,0),
                   (s*.244+curl+.048,1.49,-c*.294-.135,.015),
                   (s*.3-curl+.051,1.311,-c*.318-.19,.018),
                   (s*.321+.039,1.169,-c*.34-.112,0),joint="MANE",light=12)
            stroke(m,"HAIRLIGHT",(s*.243,1.671,-c*.237-.116,0),
                   (s*.235+curl-.014,1.521,-c*.27-.137,.024),
                   (s*.276-.012,1.421,-c*.31-.152,0),joint="MANE",light=9+i%4)
    return m


def plait(build=Mesh):
    m=build("doublePlait")
    fringe(m,True)
    forelock(m)
    # Wrap the hair under the braid, so its clasp is seated in the knot.
    m.profile(CROWN,"HAIR",9,(1.495,.073,.069,0,-.159),(1.613,.169,.117,0,-.197),
              (1.724,.183,.124,0,-.196),(1.859,.118,.101,0,-.127))
    # Two woven bands cross the nape and meet the coat clasp.
    for s in (-1,1):
        for i in range(3):
            x=s*(i*.077+.032)
            h=1.689+.064*i
            z=-.297+.033*i*i
            m.poly(CROWN,"HAIR",(x-.074*s,h+.061,z+.014),(x-.038*s,h-.041,z+.012),
                   (x+.066*s,h+.033,z+.063),(x+.017*s,h+.098,z-.011),light=6+i)
            m.poly(CROWN,"HAIRLIGHT",(x-.047*s,h+.026,z-.008),(x-.008*s,h-.034,z-.01),
                   (x+.065*s,h+.019,z+.032),(x+.03*s,h+.049,z-.022),light=12-i)
        lock(m,[(.111*s,1.593,-.206,.048,.037),
                (.151*s,1.523,-.254,.057,.049),(.193*s,1.448,-.218,.046,.046),
                (.256*s,1.35,-.066,0,0)],(.27*s,.054,-1),bright=False)
    m.stem(CROWN,"BRASS",(0,1.656,-.295),(0,1.656,-.34),.086,.07,6,"t")
    glint(m,0,1.656,-.342,.088,.094,"WOOL")
    glint(m,0,1.656,-.346,.056,.065)
    glint(m,0,1.656,-.353,.028,.039,"GEM")
    for j,s in enumerate((-1,1)):
        bone="BRAID_L" if s<0 else "BRAID_R"
        for i in range(6):
            t=i/5
            a=.221+.071*sin(t*3.2)
            z=-.093+.223*t
            x=s*(a+.014*(i%2))
            y=1.782-i*.109
            w=.126-.011*i
            m.profile(bone,["HAIR","HAIRLIGHT" if (i+j)%2 else "HAIR"],6,
                      (y-.201,w*.64,w*.58,x,z+.06),(y-.116,w,w*.917,x,z+.028),
                      (y-.013,w*.673,w*.75,x-.032*s,z))
        m.stem(bone,"TRIM",(x,y-.182,z+.062),(x,y-.236,z+.079),.066,.064,6,"bt")
        m.stem(bone,"HAIR",(x,y-.225,z+.078),(x+.054*s,y-.378,z+.089),.052,.076,6,"t")
        m.stem(CROWN,"TRIM",(s*.172,1.803,.169),(s*.265,1.695,.033),.028,.031,6,"bt")
    return m


def rosette(m, a, r, height, w, seed, field):
    """Sculpt the locks from the scalp out. Gold reflected on the curved
    upper edge, with a darker core turned inward like a curled fern."""
    n=4 if field else 7
    rings=[]
    for z,k,turn in ((-.42,.72,-.6),(.54,1,0),(.996,.699,.32),(1.06,.233,.73)):
        points=[]
        for i in range(n):
            b=i*tau/n+turn+seed*.233
            x=w*k*sin(b)
            y=height+w*k*cos(b)+.024*sin(3.3*seed)
            d=r+w*z
            points.append((d*sin(a)+x*cos(a),y,d*cos(a)-x*sin(a)))
        rings.append(points)
    for j,(lo,hi) in enumerate(zip(rings,rings[1:])):
        for i in range(n):
            sun=cos((i-.5)*tau/n+.32+seed*.233)
            light=round(8+sun*4)-j
            paint="HAIRLIGHT" if sun>.792 and j==1 else "HAIR"
            m.poly(CROWN,paint,lo[i-1],lo[i],hi[i],hi[i-1],light=light)
    m.poly(CROWN,"BROW",*rings[-1],light=10)


def coils(build=Mesh):
    m=build("cloudCurls")
    field=isinstance(m,FieldCut)
    for i in range(7):
        a=i*tau/7+.247
        rosette(m,a,.194,1.842+.032*max(0,cos(a)),.143,i,field)
    if not field:
        for i in range(3):
            a=(i-1)*.63+.24
            rosette(m,a,.226,1.765+.053*abs(i-1),.078,i+2,False)
        for s in (-1,1):
            lock(m,[(.215*s,1.853,.089,.066,.041),(.217*s,1.739,.152,.06,.041),
                    (.181*s,1.684,.193,.029,.024),(.208*s,1.579,.164,0,0)],(s,.1,1))
    for i in range(5):
        rosette(m,tau/2+(i-2)*.748,.191,1.648,.112,i+1,field)
    for i in range(3):
        a=i*tau/3+.59
        x,z=.084*sin(a),.084*cos(a)
        m.profile(CROWN,["HAIR","HAIR","HAIRLIGHT" if i==1 else "HAIR"],6,
                  (1.822,.105,.11,x,z),(1.955,.144,.144,x,z),
                  (2.028,.114,.114,x,z),(2.066,.057,.053,x,z),caps="t")
    for s in (-1,1):
        m.stem(CROWN,"BRASS",(s*.17,1.8,.204),(s*.25,1.77,.186),.02,.019,5,"bt")
    return m


def crest(build=Mesh):
    m=build("stormCrest")
    for i in range(3):
        x=(i-1)*.084
        stroke(m,"BROW",(x+.043,2.012,.157,0),(x,1.934,.274,.013),
               (x-.007,1.846,.251,.021),(x-.026,1.777,.236,0),light=12)
        if not isinstance(m,FieldCut):
            lock(m,[(x,1.787,.158,.041,.028),(x,1.871,.206,.061,.047),
                    (x+.027,1.984,.173,.04,.032),(x+.041,2.06,.036,0,0)],bright=i==1)
    for s in (-1,1):
        for j in range(3):
            y=1.873-j*.073
            z=-.24-.043*sin(j)
            lock(m,[(0,y-.018,z,.041,.044),(.084*s,y,z-.036,.057,.039),
                    (.15*s,y+.014,z+.024,.043,.032),(.238*s,y+.097,z+.091,0,0)],
                 (s*.31,.073,-1),bright=j<1)
        for j in range(2):
            y=1.501+.057*j
            stroke(m,"BROW",(.037*s,y,-.248,0),(.132*s,y+.041,-.215,.017),
                   (.196*s,y+.074,-.162,.016),(.221*s,y+.111,-.103,0),light=8)
    # The shaved sides are a darker undercut, with the crown combed back in ridges.
    m.profile(CROWN,"BROW",10,(1.46,.176,.106,0,-.097),
              (1.658,.237,.156,0,-.053),(1.791,.263,.242,0,.008),
              (1.862,.183,.129,0,-.012))
    for i in range(5):
        z=.152-.087*i
        lock(m,[(0,1.798,z,.172,.062),(.012,1.932-.013*i,z+.046,.14,.09),
                (.016,2.015-.026*i,z-.057,.126,.059),(.036,2.025-.061*i,z-.204,0,0)],
             (0,.66,1),bright=i in (0,3))
    for s in (-1,1):
        m.stem(CROWN,"TRIM",(s*.211,1.743,.141),(s*.246,1.711,-.06),.017,.021,4)
    return m


def headcover(build=Mesh):
    m=build("hillHood")
    m.profile(CROWN,["DEEP","WOOL","WOOL","WOOL"],10,(1.311,.238,.204,0,-.132),
              (1.59,.291,.226,0,-.111),(1.826,.302,.272,0,-.063),
              (2.008,.184,.221,0,-.051),(2.018,.124,.101,0,-.113),caps="t")
    for s in (-1,1):
        m.profile(CROWN,["DEEP","WOOL","WOOL"],7,
                  (1.32,.063,.07,s*.224,.074),(1.451,.073,.168,s*.225,.047),
                  (1.659,.094,.171,s*.244,.08),(1.844,.1,.173,s*.194,.078))
        for dy in (0,.032):
            m.stem(CROWN,"TRIM" if not dy else "DEEP",(s*.217,1.758+dy,.238),
                   (0,1.844+dy,.329),.023,.024,4)
        m.stem(CROWN,"DEEP",(s*.227,1.786,.22),(s*.222,1.404,.17),.042,.063,5,"bt")
        m.stem(CROWN,"TRIM",(s*.225,1.752,.244),(s*.201,1.476,.211),.014,.017,4)
    m.profile(CROWN,["WOOL","WOOL","DEEP"],10,(1.81,.313,.319),
              (1.88,.306,.301),(2.033,.16,.18,0,-.044),(2.106,.028,.024,-.01,-.303),caps="bt")
    # Gold edging along the rear seam and an eight-ray sun clasp.
    for s in (-1,1):
        stroke(m,"DEEP",(.285*s,1.601,-.199,.019),(.19*s,1.699,-.289,.03),
               (0,1.54,-.345,.03),light=11)
        stroke(m,"TRIM",(.268*s,1.69,-.186,.016),(.168*s,1.615,-.296,.014),
               (0,1.531,-.35,.014),light=11)
        stroke(m,"DEEP",(.072*s,2.058,-.247,.021),(.196*s,1.958,-.235,.036),
               (.273*s,1.811,-.175,.031),(.31*s,1.719,-.12,0),light=14)
        glint(m,.126*s,1.731,-.327,.018,.05)
    stroke(m,"DEEP",(0,2.055,-.266,.031),(0,1.826,-.365,.047),
           (0,1.544,-.345,.008),light=10)
    m.stem(CROWN,"DEEP",(0,1.826,-.291),(0,1.826,-.381),.165,.124,8,"t")
    for i in range(8):
        a=i*tau/8
        x,y=.118*sin(a),1.826+.131*cos(a)
        stroke(m,"TRIM",(0,1.826,-.401,0),(x*.63,1.826+(y-1.826)*.62,-.392,.017),
               (x,y,-.377,0),light=14)
    glint(m,0,1.826,-.415,.067,.071,"BRASS")
    glint(m,0,1.826,-.427,.041,.051,"GEM")
    m.stem(CROWN,"BRASS",(0,1.864,.314),(0,1.864,.344),.053,.043,6,"t")
    m.stem(CROWN,"GEM",(0,1.863,.344),(0,1.863,.353),.032,.021,5,"t")
    fringe(m,True)
    return m


def haircuts():
    styles=(pony,crop,headcover,wave,plait,coils,crest)
    return [crown(),foundation(),foundation(True),*(f() for f in styles),*(f(FieldCut) for f in styles)]
