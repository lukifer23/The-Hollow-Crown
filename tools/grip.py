"""Close view of the traveler's grip, sleeves and engraved cuffs."""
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


def tab():
    """The string is pinched between the index and middle fingers.

    A thin russet tab covers the first two fingertips. Each pair of
    joints can open independently on release. +Z runs along the arrow.
    """
    m=Mesh("archer")
    barrel(m,"FIST",["CORD","SKIN","SKIN","SHADE"],8,
           (-.117,.054,.055,-.01,.037),(-.078,.065,.066,-.012,.057),
           (-.031,.052,.075,-.006,.072),(.017,.045,.076,-.009,.066),
           (.046,.031,.064,-.007,.056),caps="bt")
    # Thumb tucked behind the nock. The nail sits on the camera side.
    m.stem("FIST","SKIN",(.08,-.012,-.062),(.038,.037,-.048),.035,.03,7,"b")
    m.stem("FIST","SKIN",(.038,.037,-.048),(.008,.064,-.025),.031,.02,7,"t")
    m.poly("FIST","NAIL",(.026,.043,-.071),(.007,.056,-.053),(.013,.069,-.048),
           (.038,.059,-.063),light=14)
    for i in range(4):
        y=(.046,-.009,-.044,-.074)[i]
        h=(.02,.02,.017,.014)[i]
        a,b=f"FINGER + {i}",f"CURL + {i}"
        x=(0,0,.013,.027)[i]
        joint=(-.019+x,y,.037)
        m.stem(a,"SKIN",(.057,y,.025),(.021+x,y,.047),h*1.35,h*1.08,6,"b")
        m.stem(a,"SHADE",(.034+x,y,.043),joint,h*1.04,h*1.01,6)
        m.stem(b,"WRIST" if i<2 else "SKIN",(-.009+x,y,.044),(-.033+x,y,.014),
               h*1.06,h*1.155,7,"b")
        m.stem(b,"TRIM" if i<2 else "SKIN",(-.032+x,y,.02),(-.036+x,y,.008),
               h*1.225,h*1.125,7)
        m.stem(b,"CORD" if i<2 else "SKIN",(-.036+x,y,.011),(-.026+x,y,-.023),
               h*1.12,h*.81,7,"t")
        if i>=2:
            m.poly(b,"NAIL",(-.046+x,y+.005,-.016),(-.046+x,y-.005,-.014),
                   (-.053+x,y-.005,-.002),(-.053+x,y+.006,-.003),light=11)
    return m


def caster():
    """Bare left hand above the cuff. Four separate knuckles, two joints
    per finger. The back of the hand faces the viewer at full extension."""
    m=Mesh("casterPalm")
    m.profile("FIST",["CORD","SHADE","SKIN","SKIN"],8,
              (-.044,.067,.052),(-.021,.074,.056),(.008,.068,.046),
              (.057,.083,.044),(.103,.081,.038),caps="bt")
    m.stem("FIST","SKIN",(.043,.035,.003),(.085,.066,.022),.036,.026,6)
    m.stem("FIST","SKIN",(.085,.066,.022),(.125,.092,.041),.026,.017,6,"t")
    m.poly("FIST","NAIL",(.098,.09,.012),(.114,.104,.025),(.129,.087,.035),
           (.114,.076,.022),light=10)
    for i,(x,l,r) in enumerate(((.055,.104,.021),(.017,.119,.02),(-.022,.108,.019),(-.057,.085,.016))):
        a,b=f"FINGER + {i}",f"CURL + {i}"
        half=.092+l*.54
        tip=.092+l
        m.profile(a,["SKIN","SKIN"],6,(.082,r*1.08,r*1.27,x),(.113,r,r,x),
                  (half+.006,r*.904,r*.921,x,.002))
        m.profile(b,["SKIN","SKIN"],6,(half-.004,r*.958,r,x,.003),
                  (tip-.014,r*.902,r*.853,x,.006),(tip,r*.627,r*.57,x,.011),caps="t")
        m.poly(b,"NAIL",(x-.009,tip-.022,-.012),(x+.009,tip-.022,-.012),
               (x+.008,tip-.006,-.003),(x-.008,tip-.006,-.003),light=10)
        if i==2:
            m.profile(a,"TRIM",6,(.104,r*1.12,r*1.11,x),(.117,r*1.12,r*1.13,x))
            m.poly(a,"EMBER",(x-.012,.11,-.025),(x,.096,-.026),(x+.012,.11,-.025),
                   (x,.123,-.025),light=14)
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


if __name__=="__main__":
    export("gloves.h",[hand(),tab(),caster(),sleeve()])
