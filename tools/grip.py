"""Close view of the traveler's grip, sleeves and the back of the sun disk."""
from math import sin, cos, tau
from sculpt import Mesh, barrel, export


def hand():
    m = Mesh("knuckles")
    # Radius around the tool is left clear for a wrapped grip.
    barrel(m, "FIST", ["CORD", "SKIN", "SKIN", "SHADE"], 8,
           (-.125,.051,.05,-.008,.035),(-.079,.063,.066,.002,.037),
           (-.028,.059,.081,.003,.056),(.033,.054,.077,.004,.053),
           (.058,.029,.051,.006,.043),caps="bt")
    for k in range(4):
        y=.058-k*.036
        h=.0185 if k<3 else .016
        m.profile("FIST",["SHADE","SKIN","SKIN"],6,
                  (y-h,.039,.017,.009,.045),(y-.01,.055,.027,.011,.047),
                  (y+.008,.055,.027,.009,.048),(y+h,.043,.021,.005,.045),caps="bt")
        # Fold each digit around the handle.
        barrel(m, "FIST", ["SHADE","SKIN","SHADE"], 6,
               (-.026,.011,h*.7,y-.004,-.049),(-.009,.019,h,y,-.052),
               (.034,.019,h,y,-.052),(.061,.016,h*.83,y+.002,-.029),caps="b")
    # Knuckle of the thumb over the second finger and a small thumbnail.
    m.stem("FIST","SKIN",(.028,.005,-.064),(-.02,.05,-.056),.048,.03,7,"bt")
    m.stem("FIST","SKIN",(-.02,.05,-.056),(-.067,.038,-.002),.031,.021,7,"t")
    m.poly("FIST","NAIL",(-.076,.048,-.022),(-.08,.051,-.011),(-.089,.039,-.012),
           (-.085,.029,-.022),light=11)
    return m


def sleeve():
    m=Mesh("bracer")
    # Wide base below the bottom edge, narrowing to the wrist.
    barrel(m,"SLEEVE", ["TRIM","CLOTH","CORD","METAL","LINING","PIPING","CORD"],10,
           (-.48,.154,.138,0),(-.415,.156,.139,0),(-.304,.121,.111,0),
           (-.271,.123,.11,0),(-.22,.117,.105,0),(-.124,.089,.085,0),
           (-.088,.093,.085,0),(.007,.064,.062,0),caps="bt")
    # Fluted guard, trimmed in the colors of the outfit.
    for k in range(5):
        a=(k+1.5)*tau/10
        def v(angle,r,z):
            return (r*cos(a+angle),.93*r*sin(a+angle),z)
        m.poly("SLEEVE","METAL",v(-.292,.12,-.222),v(0,.127,-.265),
               v(.292,.12,-.222),v(0,.096,-.142),light=14-k)
        m.poly("SLEEVE","TRIM",v(-.053,.116,-.198),v(0,.123,-.235),
               v(.053,.116,-.198),v(0,.106,-.161),light=14)
        m.poly("SLEEVE","EMBER",v(-.132,.119,-.203),v(0,.125,-.221),
               v(.132,.119,-.203),v(0,.112,-.184),light=11)
    return m


def shield():
    m=Mesh("sunDiskBack")
    # Matching inlaid hoops inside the ten-sided sun shield.
    for r in (.303,.141):
        barrel(m,"RIM","TRIM",10,(.047,r+.015,r+.015,0),
               (.034,r,r,0),(.047,r-.016,r-.016,0),caps='')
    for k in range(10):
        a=tau*k/10
        x,y=cos(a)*.302,sin(a)*.302
        barrel(m,"RIM",["RIVET","TRIM"],5,(.03,.006,.006,y,x),
               (.034,.021,.021,y,x),(.049,.026,.026,y,x),caps="b")
        def v(da,r):
            return (r*cos(a+da),r*sin(a+da),.045)
        m.poly("RIM","METAL",v(-.269,.23),v(0,.29),v(.269,.23),v(0,.162),light=10-k%4)
        m.poly("RIM","PIPING",v(-.074,.244),v(0,.286),v(.074,.244),v(0,.189),light=12)
    m.stem("RIM","CORD",(0,-.123,0),(0,.123,0),.036,.036,8,"bt")
    for s in (-1,1):
        m.stem("RIM","RIVET",(0,.109*s,.004),(0,.122*s,.063),.033,.043,6,"b")
    return m


if __name__=="__main__":
    export("gloves.h",[hand(),sleeve(),shield()])
