"""The two small residents of the Unlit Rooms. Lengths in metres."""
from math import sin, cos, tau
from organic import Mesh, barrel, curve, export, oval, plume


def eyes(m, x, y, z, w, h, small):
    # Deep wells of blue-white light. Both little reflections close with the lid.
    for i, k in enumerate((-1, 1)):
        b = f"UEye{i}"
        if small:
            barrel(m, b, ["UBlue", "UIce"], 7,
                   (z-.043,w*1.1,h*1.06,y,k*x), (z+.014,w,h,y,k*x),
                   (z+.032,w*.8,h*.85,y,k*x))
            oval(m,b,"UPupil",(k*(x-.008),y,z+.034),(.45*w,.58*h,.01),5,2)
            continue
        barrel(m, b, ["UNight", "UBlue", "UIce", "UBlue"], 10,
               (z-.066,w*1.09,h*1.1,y,k*x), (z,w*1.17,h*1.14,y,k*x),
               (z+.008,w*.93,h*.92,y,k*x), (z+.033,w*.77,h*.82,y,k*x),
               (z+.037,w*.68,h*.675,y,k*x))
        oval(m, b, "UPupil", (k*(x-.008),y-.002,z+.036), (.45*w,.575*h,.011), 8, 3)
        oval(m, b, "UGlint", (k*(x-.008)-w*.16,y+h*.32,z+.047), (.228*w,.185*h,.005), 6, 3)


def pudding(small=False):
    m = Mesh("dfDimlingSmall" if small else "dfDimling")
    # The hem pools in soft, uneven lobes. A slight backwards lean keeps
    # the eyes above the paws even as the body compresses on landing.
    rows = [(.042,.295,.294,0), (.084,.393,.363,0), (.171,.464,.421,0),
            (.321,.503,.45,0), (.523,.472,.43,-.009), (.68,.40,.372,-.022),
            (.784,.284,.27,-.035), (.843,.162,.144,-.037), (.86,0,0,-.041)]
    rings = []
    for j,(y,w,d,z) in enumerate(rows):
        ring = []
        n = 10 if small else 20
        for i in range(n):
            a = i*tau/n
            r = 1+.11*max(0,1-j/3)*cos(5*a+.4)
            ring.append((w*sin(a)*r,y,z+d*cos(a)*r))
        rings.append(ring)
    m.loft("UBody", ["UNight","UInk","UDusk","UDusk","UDusk","UHaze","UHaze","UPlum"], rings, "b")
    for i,k in enumerate((-1,1)):
        b = f"UEar{i}"
        plume(m,b,"UDusk",(.215*k,.695,-.056),(.298*k,.854,-.063),
              (.316*k,1.051-.032*i,-.142),.115,.094,n=5 if small else 8)
        plume(m,b,"ULining",(.248*k,.773,.018),(.296*k,.854,.031),
              (.311*k,.973,-.067),.066,.018,n=4 if small else 6)
        # A pair of soft paws with flat soles. The wide ends tuck under
        # the hem when the two front toes come down.
        b = f"UPaw{i}"
        m.profile(b,"UPlum",6 if small else 10,(0,.103,.144,k*.181,.32),
                  (.042,.133,.182,k*.181,.327),(.093,.118,.156,k*.178,.307),
                  (.156,.051,.082,k*.16,.25),caps="bt")
    eyes(m,.162,.521,.387,.081,.112,small)
    for i in (-1,1):
        curve(m,"UBody","UNight",[(0,.382,.449),(.037*i,.355,.453),
                                   (.082*i,.37,.439)],[.017,.013,0])
    plume(m,"UTuft","UPlum",(-.03,.817,-.014),(.019,.917,.012),
          (-.037,1.01,.104),.057,.048)
    curve(m,"UCurl",["UDusk","UDusk","UHaze","UHaze","UPlum","ULining","ULining"],
          [(0,.263,-.329),(.027,.215,-.477),(.079,.25,-.634),(.116,.348,-.729),
           (.132,.504,-.749),(.107,.599,-.667),(.091,.575,-.568),(.067,.507,-.568)],
          [.13,.111,.095,.08,.066,.046,.021,0],4 if small else 8)
    return m


def stardust():
    # Only lit shadows have the little constellation and whisker dots.
    m = Mesh("dfDimStars")
    for k in (-1,1):
        for j in range(3):
            x,y,z = ((.293,.412,.348),(.335,.455,.307),(.322,.38,.328))[j]
            oval(m,"UBody","UStar",(k*x,y,z),(.017,.015,.016),5,3)
    for i in range(8):
        a = 1.18+.47*i
        h = .32+.249*(.5+.5*sin(i*2.7))
        x,z = .491*sin(a),.448*cos(a)-.016
        s = .018+.017*(i%3)
        m.profile("UBody","UStar",4,(h-1.6*s,0,0,x,z),(h,.82*s,.82*s,x,z),
                  (h+1.6*s,0,0,x,z),phase=0)
    return m


def brasswork(small=False):
    m = Mesh("dfExtinguisherSmall" if small else "dfExtinguisher")
    # A turned ferrule at either end of the old handle, still polished
    # at the grip. A single broad pad sets down ahead of the shaft.
    m.profile("UPaw0",["UNight","USteel","UGold","UTin","UBronze"],8 if small else 12,
              (0,.166,.202,0,.038),(.032,.203,.235,0,.038),
              (.066,.21,.238,0,.038),(.081,.201,.232,0,.038),
              (.135,.121,.153,0,.015),(.16,.058,.064),caps="bt")
    m.profile("UHandle",["UBronze","UGold","UCopper","UBronze","UGold","UCopper",
                          "UBronze","UCopper","UBronze","UGold","UCopper"],5 if small else 8,
              (.102,.07,.07),(.156,.104,.104),(.193,.097,.097),
              (.218,.052,.052),(.351,.045,.045),(.37,.083,.083),
              (.403,.083,.083),(.442,.059,.059),(.699,.054,.054),
              (.757,.092,.092),(.796,.107,.107),(.885,.063,.063))
    # A rolled rim, silver-grey tin, a narrow chased collar and a little
    # flower at the crown. Snuffer is shaped like a candle extinguisher.
    m.profile("UBody",["UNight","USteel","UCopper","UGold","UBronze","UTin",
                        "UBlueTin","UTin","UBronze","UGold","UTin","USteel","UCopper","UGold"],
              10 if small else 16,(.816,.389,.389),(.831,.461,.461),(.865,.487,.487),
              (.894,.487,.487),(.918,.47,.47),(.931,.434,.434),(.998,.393,.393),
              (1.153,.37,.37),(1.47,.237,.237),(1.478,.245,.245),
              (1.517,.224,.224),(1.59,.159,.159),(1.636,.128,.128),
              (1.66,.115,.115),(1.704,.071,.071),caps="bt")
    for i,k in enumerate((-1,1)):
        b = f"UArm{i}"
        curve(m,b,"USteel",[(k*.334,1.026,0),(k*.474,1.05,-.012),
                              (k*.543,.977,.066),(k*.58,.918,.195)], [.049,.048,.044,.034],5 if small else 7)
        oval(m,b,"UCopper",(k*.581,.918,.195),(.069,.076,.068),5 if small else 7,3 if small else 4)
    return m


def puffer(small=False):
    m = Mesh("dfPufferSmall" if small else "dfPuffer")
    # The breath leaves a dark opening at the shared shot height.
    barrel(m,"UBody",["UBronze","UCopper","UGold","UNight"],7 if small else 12,
           (.248,.058,.064,1.23),(.342,.074,.075,1.23),(.391,.102,.09,1.23),
           (.408,.089,.077,1.23),(.411,.067,.054,1.23))
    eyes(m,.106,1.401,.252,.068,.081,small)
    for i in range(8):
        a = .426+i*.778
        h = .09+.035*((3*i+1)%5)
        x,z = .455*sin(a),.455*cos(a)
        m.profile("UWaxEdge" if i in (1,2) else "UBody","UWax",4 if small else 6,(.837-h,.014,.014,x,z),
                  (.861-h,.037,.036,x,z),(.84,.034,.033,x,z),(.876,.059,.059,x,z),caps="bt")
    # The hanging loop must survive distance and quality changes.
    n = 10 if small else 16
    ring = [(.103*cos(i*tau/n),1.804+.117*sin(i*tau/n),0) for i in range(n+1)]
    curve(m,"ULoop","UGold",ring,[.026]*(n+1),4 if small else 6)
    return m


def mending():
    m = Mesh("dfPatches")
    # A crooked copper patch at the back, with three proud rivets.
    barrel(m,"UBody","UCopper",8,(-.396,.088,.085,1.033,-.052),
           (-.29,.108,.115,1.038,-.052))
    for x,y in ((-.114,1.033),(-.039,1.082),(.005,.995)):
        oval(m,"UBody","UGold",(x,y,-.396),(.016,.016,.018),6,3)
    for i in range(12):
        a = tau*i/12
        oval(m,"UBody","UStar",(.239*sin(a),1.498,.239*cos(a)),(.016,.019,.016),5,3)
    return m


if __name__ == "__main__":
    models = [pudding(), stardust(), brasswork(), puffer(), mending(),
              pudding(True), brasswork(True), puffer(True)]
    for part in models:
        assert len(part.verts)<=1024 and len(part.faces)<=4096, part.name
    export("DFUnlit.inc",models)
