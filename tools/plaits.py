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


def pony(build=Mesh):
    m=build("ribbonKnot")
    fringe(m)
    nape(m)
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
    return m


def crop(build=Mesh):
    m=build("windcut")
    nape(m)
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
    steps=7 if isinstance(m,FieldCut) else 9
    for i in range(steps):
        a=(i/(steps-1)-.5)*2.776
        s,c=sin(a),cos(a)
        lock(m,[(s*.203,1.813,-c*.171,.094,.061),
                (s*.251,1.702,-c*.224-.04,.105,.071),
                (s*.237,1.53,-c*.266-.046,.088,.085),
                (s*.283,1.362,-c*.335-.087,.125,.079),
                (s*.312+.018,1.236,-c*.322-.091,.11,.093),
                (s*.373+.063,1.074+.074*(i%3),-c*.397-.039,0,0)],
             (s,0,-c),joint="MANE",bright=i%3!=0)
    return m


def plait(build=Mesh):
    m=build("doublePlait")
    fringe(m,True)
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


def curls(m, count, top, radius, size, start=0):
    for i in range(count):
        a=i*tau/count+.24
        h=top+sin(i*2.17+start)*.024+.054*max(0,cos(a))
        x,z=radius*sin(a),radius*cos(a)
        w=size*(.97+.08*sin(i*2.03))
        m.profile(CROWN,["HAIR","HAIR","HAIRLIGHT" if i%3==0 else "HAIR"],5,
                  (h-w*.97,.46*w,.48*w,x,z),(h-.13*w,w,w,x,z),
                  (h+.667*w,.78*w,.81*w,x,z),(h+w,.317*w,.351*w,x+.011,z),caps="t")


def coils(build=Mesh):
    m=build("cloudCurls")
    field=isinstance(m,FieldCut)
    curls(m,7 if field else 8,1.829,.201,.14)
    curls(m,3 if field else 4,1.942,.098,.126,1)
    for s in (-1,1):
        for k in range(3):
            x,z=s*(.219-.061*k),.026-.114*k
            m.profile(CROWN,"HAIR",5,(1.529,.061,.074,x,z),(1.66,.106,.131,x,z),
                      (1.755,.071,.088,x,z))
        m.stem(CROWN,"BRASS",(s*.17,1.8,.204),(s*.25,1.77,.186),.02,.019,5,"bt")
    return m


def crest(build=Mesh):
    m=build("stormCrest")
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
    m.stem(CROWN,"BRASS",(0,1.864,.314),(0,1.864,.344),.053,.043,6,"t")
    m.stem(CROWN,"GEM",(0,1.863,.344),(0,1.863,.353),.032,.021,5,"t")
    fringe(m,True)
    return m


def haircuts():
    styles=(pony,crop,headcover,wave,plait,coils,crest)
    return [foundation(),foundation(True),*(f() for f in styles),*(f(FieldCut) for f in styles)]
