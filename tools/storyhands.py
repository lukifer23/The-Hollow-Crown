"""An open hand for conversation at portrait range.

The palm grows along +Y. The heel of the hand is at the origin and the
thumb sits on the inside. Mirror the bone for a left hand. Each finger
has a proximal section, a bent fingertip and a small patch of reflected light.
"""
from sculpt import Mesh


def greeting(point):
    m=Mesh("pointFinger" if point else "openPalm")
    joint="SIGNING"
    # Leather bracelet, palm, knuckle line.
    m.profile(joint,["LEATHER","BRASS","SKIN","SKIN"],7,
              (-.036,.058,.049),(-.012,.062,.049),(.007,.061,.048),
              (.065,.071,.042),(.109,.061,.031),caps="bt")
    # Thumb web and pad.
    m.stem(joint,"SKIN",(-.039,.034,.009),(-.077,.071,.024),.027,.021,5)
    m.stem(joint,"SKIN",(-.077,.071,.024),(-.103,.112,.026),.021,.014,5,"t")
    m.poly(joint,"BLUSH",(-.04,.03,.039),(-.024,.052,.045),
           (-.021,.078,.041),(-.03,.064,.044),light=10)
    for i,(x,r,length,spread) in enumerate((
        (-.048,.017,.096,-.018),(-.016,.018,.107,-.004),
        (.016,.017,.096,.007),(.046,.014,.073,.019))):
        base=(x,.094,.004)
        if point and i:
            mid=(x+spread*.14,.123,.036)
            end=(x-.009,.087,.057)
        else:
            mid=(x+spread*.53,.094+length*.58,.009)
            end=(x+spread,.094+length, .013 if point else .017+.004*i)
        m.stem(joint,"SKIN",base,mid,r,r*.9,4)
        m.stem(joint,"SKIN",mid,end,r*.92,r*.68,5,"t")
        if i==2:
            m.stem(joint,"TRIM",base,tuple(.56*a+.44*b for a,b in zip(base,mid)),r*1.1,r*1.03,5)
    return m
