"""Hillside and salt-pool animals. +Y is up, +Z faces forward. Dimensions in metres."""
from sculpt import Mesh, barrel, export


def goose():
    m = Mesh("barleyGoose")
    # A deep cream keel, long S neck, copper head and two low folded wings.
    barrel(m, "BODY", ["RIDGE", "HIDE", "HIDE", "HIDE", "BELLY"], 10,
           (-.616,.044,.036,.611),(-.397,.208,.136,.482),
           (-.214,.259,.191,.412),(.131,.282,.232,.43),
           (.286,.206,.198,.49),(.383,.098,.118,.554))
    m.profile("TENDRIL0", ["HIDE","BELLY","HIDE","RIDGE","CREST"], 8,
              (.381,.137,.131,0,.217),(.547,.151,.128,0,.263),
              (.672,.102,.111,0,.298),(.812,.075,.087,0,.273),
              (.919,.071,.078,0,.254),(1.024,.091,.093,0,.283),caps="bt")
    barrel(m, "SKULL", ["RIDGE","CREST","CREST","HIDE"], 9,
           (.124,.077,.068,1.067),(.235,.149,.139,1.073),
           (.316,.155,.145,1.068),(.439,.133,.109,1.053),
           (.485,.075,.061,1.039))
    barrel(m,"SKULL",["SAFFRON","AMBER","ONYX"],8,
           (.42,.093,.071,1.043),(.509,.079,.053,1.015),
           (.633,.084,.028,1.001),(.662,.057,.023,.994))
    m.profile("SKULL","SAFFRON",6,(1.151,.036,.062,0,.191),
              (1.244,.051,.08,0,.166),(1.284,0,0,0,.116))
    for i,j in enumerate((-1,1)):
        # Eye patch, glint and cheek stripe.
        m.poly("SKULL","HIDE",(.14*j,1.13,.418),(.166*j,1.108,.326),
               (.142*j,1.001,.209),(.15*j,1.005,.373),light=13)
        m.stem("SKULL","ONYX",(.139*j,1.091,.386),(.167*j,1.09,.395),.041,.038,8,"t")
        m.stem("SKULL","GLINT",(.165*j,1.107,.407),(.172*j,1.108,.41),.014,.014,6,"t")
        wing=f"SAIL{i}"
        barrel(m, wing, ["MEMBRANE","RIDGE","BELLY","HIDE"], 6,
               (-.524,.014,.031,.59,.124*j),(-.33,.087,.114,.516,.189*j),
               (-.132,.097,.172,.481,.23*j),(.073,.074,.176,.473,.225*j),
               (.171,.033,.089,.478,.219*j))
        for p in range(3):
            y=.426+p*.075
            m.poly(wing,"AMBER" if p==2 else "HIDE",(.31*j,y,-.165),
                   (.337*j,y+.036,-.112),(.29*j,y+.023,-.271),
                   (.223*j,y+.023,-.362),light=13)
        leg=f"LEG{i}"
        x=.13*j
        m.stem(leg,"SAFFRON",(x,.337,-.022),(x,.069,-.061),.047,.032,6)
        m.profile(leg,"AMBER",6,(.014,.101,.144,x,.033),(.062,.056,.079,x,-.022),caps="bt")
        for k in (-1,0,1):
            m.stem(leg,"AMBER",(x,.034,-.024),(x+.079*k,.016,.189-.04*abs(k)),
                   .025,.012,4,"t")
    return m


def owl():
    m = Mesh("locketOwl")
    # Forward-facing heart-shaped mask with a dusk-blue hood.
    m.profile("BODY", ["RIDGE","HIDE","HIDE","RIDGE"], 9,
              (.088,.13,.157,0,-.068),(.195,.226,.192,0,-.043),
              (.346,.244,.241),(.527,.238,.219),(.623,.176,.175),caps="bt")
    m.profile("SKULL", ["RIDGE","HIDE","HIDE","RIDGE"], 10,
              (.448,.201,.189,0,.029),(.576,.304,.259,0,.041),
              (.783,.327,.282,0,.04),(.891,.286,.239,0,.048),
              (.96,.166,.157,0,.017),caps="bt")
    m.poly("SKULL","BELLY",(-.16,.696,.345),(.16,.696,.345),(0,.462,.316),light=13)
    barrel(m,"SKULL","AMBER",5,(.317,.054,.074,.622),
           (.394,.052,.042,.631),(.416,0,0,.563))
    for i,j in enumerate((-1,1)):
        m.stem("SKULL","RIDGE",(.201*j,.818,.042),(.361*j,1.059,.03),.109,0,6)
        m.poly("SKULL","CREST",(.197*j,.861,.157),(.341*j,1.028,.057),
               (.268*j,.793,.191))
        # Fine separation between layers keeps both eyes visible at a distance.
        for colour,z,w,h in [("BELLY",.263,.157,.172),("CREST",.307,.128,.136),
                             ("RIDGE",.338,.108,.116),("AMBER",.352,.083,.094),
                             ("ONYX",.37,.056,.071)]:
            barrel(m,"SKULL",colour,9,(z-.054,w*.864,h*.86,.716,j*.135),
                   (z,w,h,.716,j*.135),(z+.013,w*.79,h*.78,.716,j*.135))
        barrel(m,"SKULL","GLINT",6,(.374,.023,.026,.745,.155*j),(.393,.019,.02,.745,.155*j))
        m.poly("SKULL","HIDE",(.007*j,.839,.361),(.311*j,.893,.231),
               (.165*j,.848,.357),(.014*j,.794,.378),light=14)
        for n in range(3):
            y=.246+.085*n
            x=.087*j
            m.poly("BODY","BELLY",(x-.072,y+.053,.227),(x+.063,y+.051,.23),
                   (x,y-.019,.251),light=11)
        for n in (-1,0,1):
            x=.116*j+n*.048
            m.stem(f"LEG{i}","SAFFRON",(x,.166,.018),(x,.025,.124-.033*abs(n)),.039,.023,5,"t")
        # Rotate the long edge out from a closed wing alongside the breast.
        wing=f"SAIL{i}"
        m.profile(wing,["MEMBRANE","RIDGE","HIDE"],6,
                  (.059,.022,.042,j*.161,-.178),(.235,.076,.172,j*.205,-.079),
                  (.42,.079,.183,j*.238,-.005),(.568,.046,.117,j*.195,.02),caps="bt")
        for n in range(4):
            z=.112-.1*n
            m.poly(wing,"CREST" if n==1 else "RIDGE",(.286*j,.377,z),
                   (.293*j,.318,z+.067),(.202*j,.062-.01*n,z-.1),(.196*j,.076,z-.136))
    m.poly("BODY","RIDGE",(-.114,.281,-.105),(.114,.282,-.105),
           (.152,.069,-.387),(-.157,.072,-.387))
    return m


def ibex():
    m=Mesh("flintIbex")
    # A cliff grazer. Its forelegs are darker and the long horns trail behind.
    barrel(m,"BODY",["RIDGE","HIDE","HIDE","HIDE","BELLY"],9,
           (-.672,.13,.143,.847),(-.457,.255,.31,.797),
           (-.151,.287,.325,.76),(.241,.28,.297,.804),
           (.449,.231,.274,.862),(.564,.116,.185,.924))
    m.stem("NECK_RUFF","BELLY",(0,.88,.292),(0,1.309,.49),.241,.173,8,"bt")
    m.stem("TENDRIL0","HIDE",(0,.956,-.544),(0,1.167,-.801),.104,.038,6,"t")
    barrel(m,"SKULL",["RIDGE","HIDE","BELLY","RIDGE","ONYX"],8,
           (.304,.123,.118,1.319),(.422,.203,.194,1.36),
           (.583,.186,.181,1.352),(.711,.13,.114,1.261),
           (.826,.129,.097,1.217),(.86,.091,.078,1.22))
    m.stem("SKULL","BELLY",(0,1.248,.726),(0,.955,.712),.094,.014,5)
    for i,j in enumerate((-1,1)):
        for k in range(2):
            x=.163*j
            hip=.342-.754*k
            m.profile(f"LEG{i+2*k}",["RIDGE","HIDE","HIDE"],6,
                      (.363,.07,.08,x,hip),(.521,.084,.115,x,hip),
                      (.719,.135,.166,x,hip),(.912,.117,.129,x,hip),caps="t")
            m.profile(f"FOOT{i+2*k}",["MEMBRANE","RIDGE"],6,
                      (.092,.073,.074,x,hip),(.234,.041,.056,x,hip),
                      (.459,.073,.087,x,hip),caps="t")
            m.profile(f"HOOF{i+2*k}",["ONYX","MEMBRANE"],6,
                      (.004,.083,.105,x,hip+.023),(.114,.067,.078,x,hip+.012),
                      (.165,.061,.069,x,hip),caps="bt")
        m.stem(f"EAR{i}","HIDE",(.133*j,1.389,.471),(.428*j,1.54,.335),.086,.018,5,"t")
        m.stem("SKULL","RIDGE",(.142*j,1.39,.591),(.224*j,1.399,.582),.088,.064,6,"t")
        m.stem("SKULL","ONYX",(.182*j,1.379,.59),(.218*j,1.362,.629),.051,.049,7,"t")
        m.stem("SKULL","GLINT",(.213*j,1.381,.63),(.224*j,1.39,.648),.017,.017,5,"t")
        # Uneven brass ribs catch the light against the mountain.
        points=[(.104,1.461,.464,.094),(.138,1.652,.456,.092),(.195,1.793,.34,.071),
                (.249,1.896,.151,.066),(.271,1.913,-.028,.057),(.291,1.852,-.191,.042),
                (.253,1.704,-.299,.015)]
        for n,(x,y,z,r) in enumerate(points[1:]):
            a,b,c,d=points[n]
            m.stem("SKULL","CREST" if n%2==0 else "AMBER",(a*j,b,c),(x*j,y,z),d*1.03,r,7,"bt")
    return m


def crab():
    """A pottery hermit. The handle and spout identify it in silhouette."""
    m = Mesh("kettleCrab")
    barrel(m, "BODY", ["RIDGE","HIDE","HIDE","BELLY"], 10,
           (-.338,.147,.108,.294),(-.224,.269,.173,.276),
           (.058,.337,.204,.298),(.229,.292,.156,.285),(.314,.153,.076,.26))
    # A crack at the foot makes room to slip inside. Little feet of
    # unglazed clay and a band of cream slip around the blue belly.
    m.profile("TENDRIL0", ["MEMBRANE","AMBER","CREST","BELLY","CREST","MEMBRANE","AMBER"],
              12,(.303,.249,.249,0,-.098),(.342,.361,.351,0,-.118),
              (.377,.377,.371,0,-.121),(.55,.409,.407,0,-.139),
              (.598,.407,.403,0,-.14),(.771,.293,.317,0,-.16),
              (.801,.222,.237,0,-.158),(.838,.241,.24,0,-.154),caps="bt")
    m.profile("TENDRIL1", ["MEMBRANE","CREST","AMBER","SAFFRON"],10,
              (.837,.264,.268,0,-.154),(.877,.268,.271,0,-.154),
              (.953,.072,.069,0,-.156),(.996,.105,.103,0,-.156),
              (1.046,.064,.064,0,-.156),caps="bt")
    # Bright diamond tile on the far side. The head covers the other.
    m.poly("TENDRIL0","AMBER",(0,.429,-.53),(-.112,.59,-.54),(0,.701,-.503),
           (.112,.59,-.54),light=14)
    m.poly("TENDRIL0","GLINT",(0,.498,-.543),(-.044,.585,-.549),(0,.635,-.533),
           (.044,.585,-.549), light=14)
    handle=[(-.283,.403),(-.491,.353),(-.589,.439),(-.622,.645),
            (-.517,.797),(-.28,.697)]
    for (x,y),(u,v) in zip(handle,handle[1:]):
        m.stem("TENDRIL0","AMBER",(x,y,-.151),(u,v,-.154),.049,.047,5,"bt")
    spout=[(.28,.47,.155),(.447,.496,.117),(.514,.641,.088),
           (.591,.729,.083),(.667,.741,.094)]
    for (x,y,r),(u,v,s) in zip(spout,spout[1:]):
        m.stem("TENDRIL0","CREST",(x,y,-.16),(u,v,-.16),r,s,7,"bt")
    m.stem("TENDRIL0","AMBER",(.633,.74,-.16),(.69,.75,-.16),.098,.109,7,"t")
    m.stem("TENDRIL0","ONYX",(.69,.75,-.16),(.692,.75,-.16),.068,.071,7,"t")
    # Two glassy eyes peer over the pincers.
    barrel(m,"SKULL",["HIDE","SAFFRON","BELLY"],9,(.127,.187,.091,.377),
           (.262,.26,.149,.374),(.384,.196,.102,.361),(.405,.108,.06,.351))
    for i,s in enumerate((-1,1)):
        m.stem("SKULL","SAFFRON",(.117*s,.409,.292),(.147*s,.637,.364),.058,.041,6)
        x=.158*s
        barrel(m,"SKULL",["HIDE","SAFFRON","BELLY"],9,(.29,.049,.061,.617,x),
               (.351,.102,.113,.612,x),(.431,.098,.107,.612,x),(.463,.063,.078,.604,x))
        barrel(m,"LIDS",["ONYX","ONYX"],9,(.419,.074,.083,.613,x),
               (.458,.077,.087,.613,x),(.485,.053,.063,.611,x))
        m.stem("LIDS","GLINT",(x-.024,.648,.477),(x-.024,.648,.491),.024,.024,6,"t")
        m.stem("SKULL","RIDGE",(0,.311,.412),(.071*s,.334,.406),.011,.009,5)
        # Big left claw, little right claw. The free fingers open in reply.
        arm, tip = f"SAIL{i}", f"TIP{i}"
        m.stem(arm,"RIDGE",(.214*s,.25,.163),(.381*s,.231,.337),.074,.065,6,"bt")
        m.stem(arm,"HIDE",(.356*s,.221,.313),(.396*s,.342,.49),.084,.102,7)
        size=.124-.023*i
        barrel(m,arm,["SAFFRON","HIDE","HIDE"],8,
               (.392,.074,.052,.324,.399*s),(.481,size,size,.362,.405*s),
               (.579,.097,.071,.346,.401*s),(.693,.026,.018,.341,.363*s))
        m.stem(tip,"SAFFRON",(.411*s,.388,.493),(.392*s,.48,.581),.071,.06,6,"bt")
        m.stem(tip,"BELLY",(.392*s,.477,.568),(.369*s,.411,.71),.057,.012,6,"t")
        # Six scuttling legs in two alternating tripods.
        for pair,z in enumerate((.103,-.077,-.24)):
            bone = (f"LEG{i+2*pair}" if pair<2 else f"FAN{i}")
            y = .343 if pair == 1 else .288
            d = z + .103*(1-pair)
            x = (.45 if pair == 1 else .392)*s
            m.stem(bone,"HIDE",(.173*s,.212,z),(x,y,d),.071,.043,5,"t")
            m.stem(bone,"SAFFRON",(x-.013*s,y,d),(x+.108*s,.131,d),.053,.036,5,"b")
            m.stem(bone,"RIDGE",(x+.108*s,.144,d),(x+.162*s,.002,d+.022),.041,.004,5,"b")
    return m


if __name__=="__main__":
    export("naturalist.h", [goose(), owl(), ibex(), crab()])
