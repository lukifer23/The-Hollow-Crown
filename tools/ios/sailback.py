"""Avarra's Shadow Shepherd. Model units are meters and +Z is forward."""
from math import cos, sin, tau
from organic import Mesh, bright_eye, coat, curve, export, oval, plume


def piece(name, close):
    return Mesh("dfSail" + name + ("" if close else "Small"))


def mantle(close):
    m = piece("Mantle", close)

    def scales(k, h):
        if h < -.59 or h < -.31 and k >= 10:
            return "SBiscuit" if k % 3 == 1 else "SCream"
        if h < -.25:
            return "SHoney" if k >= 7 else "SCopper"
        if h > .86 and k not in (5, 6, 7):
            return "SClaret"
        if k >= 10:
            return "SFlame" if h < .54 else "SCoral"
        return "SCoral" if h > .1 else "SRusset"

    # One uninterrupted contour, from the base of the tail to the ears.
    coat(m, [("SRump",-1.48,-.022,.337,.332), ("SRump",-1.26,-.018,.51,.492),
             ("SRump",-.95,-.008,.598,.584), ("SRump",-.69,.014,.576,.573),
             ("SRump",-.43,.025,.566,.572), ("SChest",-.08,.041,.62,.62),
             ("SChest",.20,.044,.691,.686), ("SChest",.46,.05,.717,.716),
             ("SChest",.64,.09,.679,.70), ("SThroat",.84,.161,.60,.631),
             ("SThroat",1.028,.292,.489,.564), ("SThroat",1.25,.458,.407,.467),
             ("SNape",1.48,.62,.368,.433), ("SNape",1.74,.756,.339,.367),
             ("SNape",1.966,.823,.305,.304)], 20 if close else 12, scales)
    # The passenger sits between the low ridge behind the shoulders and the hips.
    for j,(bone,y,z,w) in enumerate((("SRump",.521,-.72,.175), ("SRump",.545,-1.01,.205),
                                  ("SRump",.43,-1.30,.148), ("SChest",.734,.598,.132),
                                  ("SThroat",.896,.86,.18), ("SThroat",1.012,1.065,.21),
                                  ("SThroat",1.086,1.271,.192), ("SNape",1.172,1.475,.164))):
        plume(m,bone,"SHoney" if j%2 else "SButter",(0,y-.107,z),(0,y+.024,z-.095),
              (0,y+w,z-.256),w*.74,.078,(1,0,0),8 if close else 5)
    for s in (-1,1):
        # A line of vanes overlaps the skin at the wing root.
        for j in range(5 if close else 3):
            z=.779-j*.196
            x=s*(.482+j*.029)
            plume(m,"SChest",("SButter","SHoney","SFlame","SCopper","SCoral")[j],
                  (x*.66,.141,z+.15),(x*1.26,.17,z),(x*1.36,.16-j*.078,z-.406),
                  .194,.107,(s,0,0),8 if close else 5)
        for j in range(4 if close else 2):
            z=1.005+j*.184
            y=.293+j*.164
            x=s*(.447-j*.042)
            plume(m,"SThroat" if j<3 else "SNape","SHoney" if j%2 else "SFlame",
                  (x*.51,y,z+.227),(x*1.027,y,z),(x*1.17,y+.082,z-.253),
                  .214,.094,(s,0,0),7 if close else 5)
    return m


def skull(close):
    m = piece("Skull", close)

    def marking(k,h):
        if k >= 9:
            return "SClaret" if h < .36 else "SDusk"
        if h < -.51:
            return "SBiscuit"
        if h < .13:
            return "SHoney" if k>6 else "SFlame"
        return "SButter" if k in (7,8) else "SHoney"

    coat(m,[("SSkull",z,y,w,h) for z,y,w,h in [
        (-.237,.044,.15,.166),(-.116,.052,.37,.36),(.073,.062,.488,.464),
        (.287,.056,.541,.51),(.47,.04,.499,.456),(.616,.006,.411,.354),
        (.727,-.035,.333,.241),(.867,-.042,.302,.202),(.974,-.039,.27,.183),
        (1.029,-.037,.237,.152),(1.084,-.052,.166,.102),(1.106,-.06,.086,.046)]],
        22 if close else 12, marking)
    # The jaw hinges below the ears. Keep a dark seam visible at rest.
    oval(m,"SJaw","SMouth",(0,-.223,.642),(.31,.087,.444),14 if close else 9)
    coat(m,[("SJaw",z,y,w,h) for z,y,w,h in [
        (.041,-.195,.194,.145),(.283,-.235,.376,.173),(.52,-.257,.361,.154),
        (.763,-.268,.285,.125),(.947,-.26,.202,.099),(1.028,-.245,.115,.062)]],
        14 if close else 8,lambda k,h: "SCream" if h<.24 else "SBiscuit")
    for s in (-1,1):
        oval(m,"SSkull","SFlame",(.383*s,-.076,.384),(.164,.22,.23),10 if close else 6,5)
        oval(m,"SSkull","SInk",(.134*s,.079,1.01),(.052,.042,.061),8 if close else 5,4,-.37)
        if not close:
            continue
        curve(m,"SSkull","SButter",[(.064*s,.119,.957),(.115*s,.131,.985),
                                    (.163*s,.107,.988),(.20*s,.062,.985)],
              [.006,.019,.017,.004],6)
        curve(m,"SSkull","STusk",[(.286*s,-.148,.776),(.284*s,-.22,.781),
                                   (.263*s,-.278,.811)],[.041,.033,0],7)
        curve(m,"SJaw","SMouth",[(.402*s,-.128,.441),(.369*s,-.188,.57),
                                  (.314*s,-.204,.704),(.276*s,-.197,.842),
                                  (.217*s,-.185,.951),(.113*s,-.162,1.046)],
              [.015,.032,.025,.022,.02,.008],6)
    return m

def crest(close):
    m = piece("Crest",close)
    for i,s in enumerate((-1,1)):
        # Ringed root and pale worn point. The sweep clears the rider's face.
        knots=[(.232,.294,.266),(.30,.414,.187),(.383,.551,.052),(.447,.657,-.126),
               (.49,.745,-.333),(.472,.811,-.556),(.421,.889,-.784),(.362,.992,-.996)]
        radius=[.174,.185,.161,.14,.119,.086,.045,0]
        skin=["SClaret","SDusk","SPlum","SClaret","SBiscuit","SCream","STusk"]
        # The growth rings share the horn's cross sections, even on the
        # inside of a curve. Separate sleeves flicker through the surface.
        points,widths,dyes=[knots[0]],[radius[0]],[]
        for k in range(1,len(knots)):
            dyes.append(skin[k-1])
            if close and k in (1,3,4):
                for side in (-1,1):
                    points.append(tuple(.866*a+.134*b for a,b in zip(knots[k],knots[k+side])))
                    widths.append(radius[k]+.007-.004*side)
                dyes.append("SCopper" if k==1 else "SHoney")
            else:
                points.append(knots[k])
                widths.append(radius[k])
        curve(m,"SSkull",dyes,[(s*x,y,z) for x,y,z in points],widths,10 if close else 7)
        # A fan of overlapping cheek quills flexes when the animal listens.
        for j in range(5 if close else 3):
            plume(m,"SFin"+str(i),["SClaret","SFlame","SButter","SFlame","SCoral"][j],
                  (s*.32,.15-.058*j,.43),(s*(.615-.023*j),.242-.106*j,.101),
                  (s*(.851+.105*sin(j*1.1)),.617-.242*j,-.673+.093*j),
                  .17,.081,(s,0,0),9 if close else 5)
            if close:
                plume(m,"SFin"+str(i),"SCream" if j==2 else "SHoney",
                      (s*.539,.175-.098*j,.353),(s*(.695-.019*j),.252-.115*j,.105),
                      (s*(.833+.082*sin(j*1.1)),.439-.191*j,-.352+.068*j),
                      .052,.023,(s,0,0),6)
        if close:
            oval(m,"SSkull","SDusk",(s*.49,-.013,.211),(.062,.126,.131),8,5,-.34)
            oval(m,"SSkull","SHoney",(s*.537,-.018,.22),(.026,.081,.094),7,4,-.34)
    for j in range(3):
        plume(m,"SSkull","SFlame" if j!=1 else "SButter",
              (0,.306,.557-.134*j),(0,.474+.046*j,.392-.168*j),
              (0,.555+.087*j,.206-.235*j),.137,.082,(0,1,0),7)
    return m


def gaze(close):
    m=piece("Eyes",close)
    for i,s in enumerate((-1,1)):
        joint="SLid"+str(i)
        bright_eye(m,joint,s,(.417,.126,.568),(.193,.146),.93,"SBlue","SOpal",
                   20 if close else 11,"SInk","SGleam")
        curve(m,"SSkull","SClaret",[(s*.302,.179,.737),(s*.352,.265,.638),
                                    (s*.43,.289,.499),(s*.51,.241,.348),(s*.528,.207,.302)],
              [.019,.042,.046,.031,0],8 if close else 5)
        curve(m,"SSkull","SCream",[(s*.253,.235,.734),(s*.333,.301,.618),
                                   (s*.414,.344,.498),(s*.531,.311,.259),(s*.59,.376,.035)],
              [.005,.047,.058,.047,0],8 if close else 5)
        curve(m,"SSkull","SHoney",[(s*.321,.092,.687),(s*.386,.004,.616),
                                   (s*.455,-.03,.516),(s*.509,.021,.353)],
              [.015,.033,.029,.005],6)
        if close:
            for x,y,z,r in [(.426,-.073,.601,.028),(.486,-.112,.552,.023),
                            (.493,-.062,.537,.032),(.28,.025,.826,.018),
                            (.255,.055,.872,.011),(.262,.076,.822,.014)]:
                oval(m,"SSkull","SCream" if x>.32 else "SCopper",(s*x,y,z),(r,r,r),6,3)
    return m


def tail(close):
    m=piece("Train",close)
    sections=[]
    for k in range(18):
        d=4.08*k/17
        r=.432*(1-k/19)**1.34+.039
        sections.append(("STrain"+str(min(5,k//3)),-1.019-d,0,r,.921*r))
    coat(m,sections[::-1],12 if close else 8,
         lambda k,h:"SBiscuit" if h<-.67 else "SClaret" if k%3==1 else "SCoral")
    for i in range(6):
        bone="STrain"+str(i)
        for j in (range(2) if close else range(1)):
            z=-1.294-i*.72-j*.323
            r=.374*(1-(2*i+j)/13)**1.22+.047
            plume(m,bone,"SHoney" if j else "SFlame",(0,r*.49,z),
                  (0,r*.947,z-.044),(0,r*1.43+.136,z-.39),r*.73,.098,(1,0,0),7)
    for k in range(-2,3):
        side=.344*k
        plume(m,"STrain5",["SCopper","SHoney","SCream","SHoney","SCopper"][k+2],
              (0,0,-4.815),(side*.564,.036,-5.526+.075*abs(k)),
              (side,.123-.05*abs(k),-6.723+.35*abs(k)),.211,.086,(0,1,0),9 if close else 6)
        if close:
            plume(m,"STrain5","SFlame" if k else "SButter",
                  (0,.059,-4.86),(side*.53,.114,-5.554+.095*abs(k)),
                  (side*.82,.143-.039*abs(k),-6.384+.281*abs(k)),.064,.023,(0,1,0),6)
    return m

def limbs(close,fore):
    m=piece("Fore" if fore else "Haunch",close)
    n = 12 if close else 8
    for i in range(0 if fore else 2,2 if fore else 4):
        s=1 if i%2 else -1
        w=.253 if fore else .345
        # These bones each span one unit along Y. Rounded caps keep
        # the hinges covered even when the feet trail behind in flight.
        m.profile("SUpper"+str(i),["SDusk","SClaret","SRusset","SCoral","SCoral","SFlame"],
                  n,(-.21,.09,.088),(-.07,.177,.17),(.235,w*.78,w*.83),
                  (.529,w,w*1.072),(.811,w,w),(.986,w*.902,w*.89),
                  (1.17,w*.546,w*.54),caps="bt")
        m.profile("SLower"+str(i),["SPlum","SClaret","SCopper","SPlum","SDusk","SDusk"],
                  n,(-.164,.06,.055),(-.059,.124,.12),(.24,.134,.144),(.34,.142,.149),
                  (.657,.176,.179),(.925,.182,.188),(1.229,.103,.108),caps="bt")
        m.profile("SAnkle"+str(i),["SFlame","SCopper","SHoney","SFlame","SDusk"],
                  n,(-.11,.098,.092),(.14,.133,.133),(.326,.123,.117),
                  (.477,.114,.109),(.762,.128,.119),(1.153,.117,.115),caps="bt")
        for j in range(3 if close else 1):
            plume(m,"SUpper"+str(i),"SHoney" if j==1 else "SFlame",
                  (s*w*.74,.89-.151*j,.087),(s*w,.747-.172*j,-.023),
                  (s*w*.8,.341-.197*j,-.152),.091,.037,(s,0,0),6)
            if close:
                plume(m,"SLower"+str(i),"SCopper",(.106*s,.855-.158*j,.014),
                      (.169*s,.779-.177*j,.057),(.125*s,.537-.174*j,.159),
                      .062,.017,(s,0,0),5)
    return m


def claws(close,fore):
    m=piece("FrontFeet" if fore else "BackFeet",close)
    for i in range(0 if fore else 2,2 if fore else 4):
        bone="SPaw"+str(i)
        s=1 if i%2 else -1
        oval(m,bone,"SCopper",(0,-.029,.038),(.211,.142,.229),11 if close else 7,5)
        for j in (-1,0,1):
            z=.316-.061*abs(j)
            oval(m,bone,"SFlame" if j else "SHoney",(j*.134,-.073,z-.115),
                 (.089,.108,.157),9 if close else 6,5 if close else 3)
            curve(m,bone,["SBiscuit","SCream","STusk"],
                  [(j*.127,-.061,z-.019),(j*.15,-.075,z+.058),
                   (j*.161,-.113,z+.123),(j*.17,-.171,z+.161)],
                  [.062,.057,.039,0],8 if close else 5)
        if close:
            curve(m,bone,"SBiscuit",[(-s*.126,.066,-.031),(-s*.178,.023,-.11),
                                      (-s*.206,-.09,-.166)],[.064,.041,0],6)
    return m


if __name__ == "__main__":
    pieces=[]
    for close in [False,True]:
        parts=[mantle(close),skull(close),crest(close),gaze(close),tail(close),
               limbs(close,True),limbs(close,False),claws(close,True),claws(close,False)]
        pieces.extend(parts)
        print("Shadow Shepherd", "close" if close else "distance",
              sum(len(m.faces) for m in parts), "faces")
    export("DFShepherd.inc",pieces)
