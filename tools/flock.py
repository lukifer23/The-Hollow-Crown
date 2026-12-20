"""Original valley grazers and river kites. The feet point in +Z."""
from math import cos, sin, tau
from sculpt import Mesh, barrel


def lamb():
    m=Mesh("cloudLamb")
    barrel(m,"BODY",["BELLY","HIDE","HIDE","BELLY"],8,
           (-.516,.132,.164,.514),(-.347,.301,.288,.542),
           (.013,.348,.321,.554),(.292,.311,.314,.553),(.417,.162,.183,.57))
    # Tousled rows of wool scallops.
    for n in range(8):
        u=tau*n/8
        x,z=.235*cos(u),.304*sin(u)
        m.profile("BODY","HIDE",5,(.398,.084,.114,x,z),
                  (.645,.141,.153,x,z),(.783,.111,.139,x*.94,z*.95),
                  (.85,.053,.077,x*.79,z*.82),caps="bt")
    m.stem("TENDRIL0","HIDE",(0,.553,-.44),(0,.465,-.636),.11,.071,6,"t")
    m.profile("BODY","RIDGE",7,(.489,.245,.211,0,.304),(.667,.246,.209,0,.318),caps="bt")
    m.stem("BODY","CREST",(0,.471,.481),(0,.399,.555),.068,.079,6,"bt")
    barrel(m,"SKULL","MEMBRANE",8,(.296,.135,.166,.76),(.516,.255,.24,.78),
           (.684,.205,.19,.726),(.753,.153,.116,.657))
    barrel(m,"SKULL","BELLY",6,(.692,.157,.131,.653),(.81,.144,.083,.624))
    m.poly("SKULL","ONYX",(-.061,.672,.815),(.061,.672,.815),(0,.606,.815),light=9)
    for i,j in enumerate((-1,1)):
        m.stem(f"EAR{i}","MEMBRANE",(j*.171,.845,.511),(j*.427,.726,.446),.109,.038,6,"t")
        m.poly(f"EAR{i}","SAFFRON",(.213*j,.87,.62),(.4*j,.733,.502),(.25*j,.742,.571))
        for x,y,z,r,s,color in [(.144,.752,.697,.048,.055,"ONYX"),
                              (.147,.786,.718,.023,.019,"GLINT")]:
            m.stem("LIDS",color,(j*x,y,z),(j*x,y,z+.025),r,s,7,"t")
        for k in range(2):
            x,z=.154*j,.229-.473*k
            m.profile(f"LEG{i+2*k}","BELLY",6,
                      (.146,.064,.067,x,z),(.409,.115,.112,x,z),caps="t")
            m.profile(f"FOOT{i+2*k}","MEMBRANE",6,
                      (.046,.066,.072,x,z),(.256,.067,.069,x,z))
            m.profile(f"HOOF{i+2*k}","ONYX",6,
                      (.003,.076,.107,x,z+.015),(.101,.073,.088,x,z),caps="bt")
        for k in range(2):
            x,z=.101*j,.452+.159*k
            m.profile("SKULL","HIDE",6,(.858,.109,.122,x,z),(.967,.139,.138,x,z),
                      (1.064,.066,.074,x,z),caps="bt")
    return m


def kite():
    m=Mesh("riverKite")
    barrel(m,"BODY",["RIDGE","HIDE","BELLY"],7,
           (-.423,.063,.068,.022),(-.201,.149,.142,.012),
           (.133,.211,.197,0),(.347,.122,.107,.036))
    barrel(m,"SKULL","HIDE",8,(.056,.094,.105,.148),(.205,.174,.183,.158),
           (.391,.139,.12,.143),(.439,.082,.063,.129))
    barrel(m,"SKULL","SAFFRON",5,(.357,.113,.071,.125),(.464,.088,.055,.131),(.735,0,0,.104))
    for i,j in enumerate((-1,1)):
        m.stem("SKULL","CREST",(.078*j,.269,.184),(.111*j,.317,-.103),.063,0,5)
        m.poly("SKULL","BELLY",(.164*j,.153,.149),(.18*j,.105,.199),(.131*j,.091,.369),(.115*j,.156,.342),light=12)
        for k,color in enumerate(("ONYX","GLINT")):
            y=.201+.019*k
            r=.046 if k==0 else .016
            m.stem("SKULL",color,(.131*j,y,.329+.022*k),(.147*j,y,.362+.014*k),r,r,6,"t")
        # Five splayed feathers span the articulated wing and its tip.
        m.poly(f"SAIL{i}","HIDE",(.11*j,.103,.212),(.596*j,.103,.165),
               (.626*j,.103,-.297),(.121*j,.103,-.197))
        m.poly(f"SAIL{i}","RIDGE",(.122*j,.111,-.063),(.591*j,.111,-.096),
               (.586*j,.111,-.239),(.123*j,.111,-.198))
        for k in range(5):
            z=.19-.09*k
            x=1.027-.091*k
            m.poly(f"TIP{i}","RIDGE" if k else "CREST",
                   (.518*j,.103,z),(.517*j,.098,z-.137),
                   (x*j,.14,z-.206),((x+.022)*j,.121,z-.112))
            m.poly(f"TIP{i}","BELLY",(.665*j,.142,z-.054),(.633*j,.14,z-.128),
                   ((x-.01)*j,.157,z-.157),light=14)
        m.poly("TENDRIL0","RIDGE",(.094*j,0,-.19),(.248*j,.079,-.628),(0,.065,-.531),(0,0,-.263))
        m.stem("BODY","AMBER",(.077*j,-.081,.052),(.089*j,-.219,-.073),.021,.019,4)
    return m


def curls():
    """Swept horns and a ribbon broad enough to read from the saddle."""
    m = Mesh("hillHorns")
    for j in (-1, 1):
        # A curling barley awn, pale at the tip.
        points = ((.17,.86,.59),(.268,1.028,.566),(.333,1.057,.408),
                  (.386,.96,.348),(.41,.845,.417),(.395,.846,.523))
        widths = (.095,.081,.074,.054,.043,.006)
        for k, (x,y,z) in enumerate(points[1:]):
            a,b,c=points[k]
            m.stem("SKULL", ("CREST","BELLY","CREST","BELLY","CREST")[k],
                   (j*a,b,c), (j*x,y,z), widths[k], widths[k+1], 5, "bt")
        # A plait across the rump. Short tails flick out behind.
        m.stem("BODY","RIDGE",(.217*j,.764,-.312),(.18*j,.568,-.507),.067,.046,5,"bt")
        m.poly("BODY","RIDGE",(.13*j,.625,-.52),(.159*j,.364,-.624),(.257*j,.556,-.517))
    return m
