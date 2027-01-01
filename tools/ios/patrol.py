"""The two missing patrol signals. Bind coordinates are local to each moving piece."""
from math import cos, sin, pi, tau
from organic import Mesh, barrel, curve, export, oval, plume


def mill():
    m=Mesh("dfMillstone")
    b="PWheel"
    # A bevel on either edge of the wheel catches the low forest light.
    barrel(m,b,["PChalk","PFlint","PEdge","PShale","PFlint","PShale","PEdge","PChalk","PFlint"],
           24,(-.345,.461,.456,0),(-.327,.536,.525,0),(-.287,.581,.574,0),
           (-.232,.612,.612,0),(-.17,.621,.617,0),(.137,.626,.619,0),(.209,.62,.613,0),
           (.274,.594,.588,0),(.313,.547,.545,0),(.338,.505,.5,0))
    # Two inset grinding faces. The rear axle has not quite rusted through.
    barrel(m,b,["PIron","PGold","PCopper","PFlint","PLine","PGold"],12,
           (-.449,.104,.104,0),(-.442,.147,.147,0),(-.418,.166,.166,0),
           (-.389,.181,.181,0),(-.367,.241,.241,0),(-.359,.259,.259,0),(-.34,.271,.271,0))
    barrel(m,b,["PEdge","PLine"],6,(-.473,.071,.071,0),(-.457,.092,.092,0),(-.441,.092,.092,0))
    # The eye recess is an oval bore through a weathered brass collar.
    barrel(m,b,["PLine","PCopper","PGold","PIron","PLine","PDeep"],18,
           (.325,.405,.308,.024),(.349,.398,.303,.024),(.371,.379,.29,.024),
           (.392,.364,.278,.024),(.401,.332,.248,.024),(.396,.315,.221,.024),
           (.376,.282,.208,.024))
    for i,s in enumerate((-1,1)):
        # A pivot with a keyhole on either side, above the hanging fist.
        m.stem(b,"PLine",(s*.517,.025,.007),(s*.62,.025,.007),.232,.186,10,caps="t")
        m.stem(b,"PIron",(s*.598,.025,.007),(s*.66,.025,.007),.179,.154,10,caps="t")
        oval(m,f"PLamp{i}","PCopper",(0,0,0),(.069,.122,.028),9,4)
        oval(m,f"PLamp{i}","PGlow",(0,.002,.018),(.05,.099,.021),9,5)
        oval(m,f"PLamp{i}","PLight",(-.01,.036,.034),(.019,.038,.009),6,3)
        # The two shoots are not the same age. Each nods on its own hinge.
        h=.378-i*.088
        plume(m,f"PSprout{i}","PLeaf",(0,-.04,0),(.083*s,h*.51,.023),(.227*s,h,-.014),
              .063,.019,n=6)
        curve(m,f"PSprout{i}","PVein",[(0,-.02,.013),(.073*s,h*.5,.041),(.192*s,h*.921,.001)],
              [.012,.011,.004],4)
    return m


def cutting():
    m=Mesh("dfMillFurrows")
    # Hand-cut dress on the wheel. A long furrow and shorter feather edge
    # in each sector, mirrored on the back where the axle is still visible.
    def mark(r,a,z):
        return (r*cos(a),r*sin(a),z)
    for front in (False,True):
        z=.342 if front else -.349
        for i in range(12):
            a=i*tau/12+.105
            r=.389 if front else .283
            end=.484+.012*sin(i*5.22)
            m.poly("PWheel","PShale",mark(r,a,z),mark(r,a+.054,z),
                   mark(end,a+.24,z),mark(end,a+.16,z),light=7)
            m.poly("PWheel","PChalk",mark(r,a+.054,z),mark(end,a+.24,z),
                   mark(end,a+.28,z),light=10)
            m.poly("PWheel","PLine",mark(r+.034,a+.28,z),mark(end-.017,a+.373,z),
                   mark(end-.013,a+.433,z),light=8)
    for j in range(6):
        a=j*tau/6+pi*.5
        x,y=.37*cos(a),.024+.282*sin(a)
        barrel(m,"PWheel","PGold",6,(.359,.024,.024,y,x),(.402,.016,.016,y,x),caps="t")
    # Patches of wet moss follow the old splash line around the shoulders.
    for i in range(9):
        a=.54+.253*i
        x,y=.582*cos(a),.577*sin(a)
        oval(m,"PWheel","PMoss" if i%3 else "PLichen",(x,y,-.038+.062*sin(4*i)),
             (.077+.025*(i%3),.068+.024*(i%2),.231+.044*sin(i)),7,4)
        if i%3!=1:
            oval(m,"PWheel","PLichen",(x*.93,y*.966,.247),(.071,.061,.076),7,3)
    for j in range(3):
        s=j-1
        root=(.32+.079*j,.462-.05*j,-.128)
        mid=(.376+.096*j,.54-.044*j,-.16+.051*s)
        tip=(.43+.121*j,.64-.058*j,-.18+.068*s)
        plume(m,"PWheel","PLeaf" if j==1 else "PMoss",root,mid,tip,.05,.024,n=5)
    return m

def stepping_stones():
    m=Mesh("dfMillBoots")
    for i,s in enumerate((-1,1)):
        thigh,shin,boot=(f"P{joint}{i}" for joint in ("Thigh","Shin","Boot"))
        # Smaller cobbles, each separated from its neighbour by a brass pin.
        m.profile(thigh,["PShale","PFlint","PShale","PLine"],9,
                  (-.11,.1,.1),(.13,.137,.127),(.63,.15,.147),
                  (.91,.112,.11),(1.147,.077,.071),caps="bt")
        m.profile(shin,["PShale","PFlint","PCopper","PEdge","PShale"],9,
                  (-.085,.086,.093),(.23,.109,.101),(.63,.122,.112),
                  (.722,.131,.128),(.978,.131,.136),(1.124,.09,.105),caps="bt")
        barrel(m,shin,["PShale","PChalk"],8,(.059,.115,.277,.936),(.116,.122,.31,.954),
               (.164,.068,.199,.969),caps="t")
        m.stem(shin,"PGold",(s*.081,.967,0),(s*.147,.967,0),.145,.122,8,caps="t")
        m.profile(boot,["PLine","PShale","PFlint","PEdge","PShale"],11,
                  (.002,.144,.175,0,.044),(.037,.17,.201,0,.042),
                  (.076,.176,.206,0,.043),(.141,.163,.18,0,.035),
                  (.188,.122,.132,0,-.023),(.216,.074,.083,0,-.028),caps="bt")
        for j in range(3):
            x=(j-1)*.093
            z=.203-.019*abs(j-1)
            barrel(m,boot,["PShale","PEdge"],6,(z-.077,.061,.062,.09,x),
                   (z+.014,.062,.057,.094,x),(z+.05,.043,.037,.083,x),caps="t")
    return m


def pestles():
    m=Mesh("dfMillHammers")
    for i,s in enumerate((-1,1)):
        upper,lower,fist=(f"P{joint}{i}" for joint in ("Arm","Fore","Hand"))
        m.profile(upper,["PLine","PIron","PCopper","PFlint","PShale","PEdge"],9,
                  (-.186,.098,.095),(.063,.119,.12),(.201,.146,.146),
                  (.337,.149,.15),(.715,.174,.175),(1.026,.161,.158),(1.237,.107,.108),caps="bt")
        m.profile(lower,["PShale","PCopper","PGold","PMark","PFlint","PShale","PIron"],10,
                  (-.167,.109,.11),(.086,.157,.162),(.133,.19,.19),(.247,.179,.18),
                  (.342,.162,.16),(.68,.148,.156),(.984,.132,.125),(1.151,.079,.084),caps="bt")
        # A broad hammer hand. Turn the knuckles and thumb with the blow.
        m.profile(fist,["PShale","PFlint","PChalk","PEdge","PShale"],10,
                  (-.172,.115,.116),(-.143,.177,.182),(-.036,.206,.203),
                  (.084,.186,.189),(.146,.147,.141),(.177,.107,.111),caps="bt")
        for j in range(3):
            x=.103*(j-1)
            m.profile(fist,["PShale","PEdge","PFlint"],6,
                      (-.154,.048,.037,x,.098),(-.086,.065,.056,x,.136-.016*abs(j-1)),
                      (.034,.061,.068,x,.146-.016*abs(j-1)),(.097,.049,.053,x,.109),
                      caps="bt")
        oval(m,fist,"PShale",(-.168*s,-.013,.089),(.083,.093,.121),8,4,.37)
        oval(m,fist,"PCopper",(.19*s,-.023,0),(.017,.092,.083),8,3)
    return m


if __name__=="__main__":
    export("DFPatrol.inc",[mill(),cutting(),stepping_stones(),pestles()])
