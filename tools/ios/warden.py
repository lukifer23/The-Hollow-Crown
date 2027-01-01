"""Osier's River Warden. Front is +z in the seated figure's own frame."""
from math import cos, pi, sin, tau
from organic import Mesh, barrel, bright_eye, curve, export, oval, plume


def sculpt(name, near):
    return Mesh("dfRiver" + name + ("" if near else "Small"))


def cheeks(near):
    m = sculpt("Cheeks", near)
    n = 22 if near else 12
    b = "RHead"
    # Broad flat snout. The underlip belongs to the jaw, so the smile
    # opens around the corners instead of sliding down the whole face.
    m.profile(b, ["RShade","RMoss","RSkin","RSkin","RSkin","RSkin","RMoss","RMoss","RShade"], n,
              (-.46,.42,.44,0,.074),(-.363,.824,.813,0,.046),(-.24,1.04,.93,0,.045),
              (-.09,1.136,.998,0,.028),(.087,1.061,.953,0,.013),
              (.332,.95,.829,0,-.041),(.569,.819,.717,0,-.095),
              (.721,.59,.553,0,-.122),(.806,.312,.39,0,-.145),(.824,.08,.202,0,-.161),
              phase=0, caps="bt")
    m.profile("RJaw", ["RShade","RCream","RChin","RChin","RDeep"], n,
              (-.569,.315,.34,0,.216),(-.501,.616,.625,0,.22),
              (-.432,.824,.804,0,.162),(-.353,.948,.901,0,.106),
              (-.292,.893,.863,0,.116),(-.233,.63,.61,0,.126),phase=0,caps="bt")
    lip, chin, seam = [], [], []
    half = 8 if near else 5
    for j in range(-half,half+1):
        s = j/half
        y,z = -.238+.125*s*s,1.015-.202*s*s
        lip.append((.663*s, y, z))
        chin.append((.663*s, y-.113+.083*s*s, z+.015))
        seam.append((.663*s, y-.055+.02*s*s, z-.014))
    curve(m,b,"RChin",lip,[.057-.022*abs(j/half) for j in range(-half,half+1)],6 if near else 4)
    curve(m,"RJaw","RCream",chin,[.065-.034*abs(j/half) for j in range(-half,half+1)],6 if near else 4)
    curve(m,b,"RDeep",seam,[.058-.023*abs(j/half) for j in range(-half,half+1)],5)
    for p,q in zip(seam,seam[1:]):
        def lower(v):
            return (v[0],v[1]-.097*(1-(v[0]/.673)**2),v[2]-.05)
        m.poly((b,b,"RJaw","RJaw"),"RDeep",p,q,lower(q),lower(p))
    for s in (-1,1):
        # Raised breathing pores sit in the ridge above the upper lip.
        oval(m,b,"RMoss",(.171*s,.028,.993),(.091,.058,.061),8,4)
        oval(m,b,"RDeep",(.171*s,.039,1.044),(.04,.024,.014),7,3)
        if near:
            for j in range(4):
                x = .652+.079*j
                z = .028+.993*(1-(x/1.118)**2)**.5
                r = .043-.006*j
                oval(m,b,"RChin",(x*s,-.046+.076*(j%2),z),(r,r*.684,r*.54),6,3)
    return m


def eyes(near):
    m = sculpt("Eyes", near)
    for i,s in enumerate((-1,1)):
        turn = .337
        # The lower ridges stay put through blinks. The upper lids,
        # iris, pupils and two reflections close on a common pivot.
        oval(m,"RHead","RShade",(.448*s,.182,.776),(.289,.282,.179),12 if near else 8,6 if near else 4)
        bright_eye(m,"REye"+str(i),s,(.448,.19,.938),(.178,.183),turn,
                   "RAmber","RHoney",16 if near else 9,"RBlack","RGlint")
        curve(m,"RHead","RSkin",[(.159*s,.152,.934),(.244*s,-.014,.935),
              (.468*s,-.044,.895),(.629*s,.019,.828),(.726*s,.119,.703)],
              [.046,.061,.059,.052,.019],7 if near else 4)
        b = "RBrow"+str(i)
        curve(m,b,"RSedge",[(.184*s,.411,.858),(.253*s,.488,.879),
              (.395*s,.513,.845),(.616*s,.454,.734),(.791*s,.411,.598)],
              [.068,.086,.091,.079,.02],7 if near else 4)
        if near:
            for j in range(4):
                x = .236+j*.093
                plume(m,b,"RTip" if j%2 else "RReed",(s*x,.481,.911-.181*j/4),
                      (s*(x+.089),.538,.884-.22*j/4),
                      (s*(x+.197),.59-.049*j,.77-.211*j/4),.038,.019)
    return m


def whiskers(near):
    m = sculpt("Whiskers", near)
    for i,s in enumerate((-1,1)):
        b = f"RWhisker{i}"
        # Long, jointed barbels curl toward the current, below both eyes.
        curve(m,b,"RCream",[(s*.548,-.163,.855),(s*.756,-.106,.968),
              (s*1.013,-.056,.991),(s*1.259,-.022,.952),(s*1.435,-.058,.864),
              (s*1.554,-.214,.766),(s*1.54,-.318,.723),(s*1.488,-.37,.703)],
              [.043,.065,.05,.044,.034,.026,.019,0],8 if near else 4)
        curve(m,b,"RChin",[(s*.663,-.256,.777),(s*.896,-.278,.916),
              (s*1.128,-.36,.924),(s*1.235,-.488,.795),(s*1.211,-.566,.72)],
              [.036,.038,.029,.016,0],6 if near else 4)
        b = f"RFin{i}"
        # A delicate fan behind the cheek with three curved spines.
        for k in range(4):
            h = .54-.175*k
            u = 1.451-.064*k
            plume(m,b,"RMoss" if k%2 else "RSkin",
                  (.859*s,-.067,.037),((u-.269)*s,h*.51-.028,-.106),
                  (s*u,h,-.387),.176-.011*k,.083,n=7 if near else 4)
            if near or not k:
                curve(m,b,"RChin" if k == 0 else "RShade",[(.966*s,-.059,.108),
                      ((u-.31)*s,h*.537,-.005),(s*(u-.132),h*.84,-.188),(s*u,h,-.387)],
                      [.035,.034,.027,0],5)
        if near:
            # A few pale flecks around the gill cover.
            for j in range(4):
                y = .095+j*.095
                oval(m,"RHead","RMoss" if j%2 else "RChin",((.97-.052*j)*s,y,.384),
                     (.045-.005*j,.044-.005*j,.051),7,4)
    return m


def beard(near):
    m = sculpt("Reeds", near)
    # Stagger the arcs and give the lower half its own bend. Both
    # sections share the same ring at the hinge and cannot pull apart.
    shades = ("RReed","RSedge","RWeed","RReed","RSedge")
    for row in range(2 if near else 1):
        n = 13 if not row else 9
        for j in range(n):
            s = (j/(n-1)-.5)*2
            group = str(round(1+s))
            x = .833*s
            z = .827-.455*s*s+.087*row
            h = 1.01-.514*s*s-.226*row+.124*cos(2.533*j+.32)
            bend = .098*sin(1.765*j+.73*row)
            r = .111-.036*row
            rings = []
            for k,(u,size) in enumerate(((0,.62),(.159,.93),(.395,1),(.603,.94),
                                         (.8,.72),(.928,.398),(1,0))):
                px = x*(1+.073*sin(pi*u)-.206*u*u)+bend*sin(u*4.18)
                py = -.347-h*u
                pz = z+.278*sin(u*1.961)+.044*cos(j*3.62+u*3.32)
                ring = []
                for l in range(6 if near else 4):
                    a = tau*l/(6 if near else 4)
                    ring.append((px+size*r*sin(a),py,pz+size*r*.471*cos(a)))
                rings.append(ring)
            for k,(left,right) in enumerate(zip(rings,rings[1:])):
                start = ("RBeard" if k<3 else "RLeaf")+group
                end = ("RBeard" if k<2 else "RLeaf")+group
                tone = shades[(j+2*row)%5]
                if k==0:
                    tone = "RWeed"
                if k>=4 and (row or j%3==0):
                    tone = "RTip"
                for i in range(len(left)):
                    m.poly((start,start,end,end),tone,left[i-1],left[i],right[i],right[i-1],
                           light=7+(i%3==1 or k>=4))
    return m


def boater(near):
    m = sculpt("Boater", near)
    b = "RHat"
    # Straw brim with a curled edge and a red ribbon. It remains
    # comically small even on the broad, very respectable crown.
    n = 20 if near else 10
    m.profile(b,["RBrim","RStraw","RHoney","RBrim","RRed","RRed","RStraw","RBrim","RHoney"],n,
              (-.052,.177,.185),(-.031,.366,.343),(-.003,.389,.365),(.028,.376,.351),
              (.04,.236,.218),(.089,.231,.214),(.108,.22,.206),
              (.223,.198,.181),(.247,.179,.167),(.249,.081,.068),caps="bt")
    for s in (-1,1):
        plume(m,b,"RRed",(-.096,.081,.181),(-.09+.086*s,.09+.028*s,.235),
              (-.095+.134*s,.055,.223),.038,.035)
    oval(m,b,"RHoney",(-.096,.082,.221),(.032,.037,.041),7,4)
    if near:
        for i in range(16):
            a = tau*i/16
            m.stem(b,"RHoney",(.233*cos(a),.037,.222*sin(a)),
                   (.362*cos(a),.023,.34*sin(a)),.009,.005,4)
        plume(m,b,"RReed",(-.144,.093,-.109),(-.277,.229,-.129),(-.347,.304,-.099),.06,.02)
        plume(m,b,"RTip",(-.188,.066,.047),(-.309,.199,.058),(-.369,.231,.084),.03,.014)
    return m


def coat(near):
    m = sculpt("Coat", near)
    n = 20 if near else 10
    m.profile("RSeat",["RInk","RCloth","RRiver","RRiver"],n,
              (.334,1.283,1.237),(.474,1.708,1.534),(.584,1.84,1.579),
              (1.12,1.782,1.457),(1.94,1.666,1.277),caps="bt")
    m.profile("RCoat",["RInk","RRiver","RCloth","RCloth","RRiver","RSlate","RInk"],n,
              (1.21,1.619,1.218),(1.45,1.789,1.462),(1.504,1.805,1.471),
              (1.926,1.77,1.424),(2.494,1.676,1.215),
              (2.821,1.596,.968),(3.06,1.323,.841),(3.291,.729,.717),caps="t",phase=0)
    m.profile("RCoat",["RShade","RCream","RChin","RCream","RSkin"],n,
              (1.56,.643,.64,0,.686),(1.911,.894,.815,0,.679),
              (2.279,.946,.793,0,.672),(2.785,.849,.697,0,.589),
              (3.314,.687,.621,0,.47),(3.908,.558,.53,0,.488),caps="t")
    for s in (-1,1):
        # Upturned lapels with piping carried around the collar.
        xz = [(0,1.666,1.524),(.442,1.946,1.493),(.814,2.428,1.172),
              (.992,2.85,.899),(1.093,3.065,.532),
              (.999,3.159,-.056),(.643,3.217,-.592),(0,3.218,-.713)]
        curve(m,"RCoat","RSlate",[(s*x,y,z) for x,y,z in xz],
              [.115,.112,.128,.167,.172,.182,.162,.104],9 if near else 5)
        curve(m,"RCoat","RTrim",[(s*x,y-.032,z+.105) for x,y,z in xz],
              [.051,.056,.053,.058,.051,.046,.048,.034],6 if near else 4)
        if near:
            for j in range(2):
                y = 2.135+.185*j
                curve(m,"RCoat","RChin",[(.012*s,y,1.476),(.239*s,y+.033,1.479),
                      (.433*s,y+.074,1.402),(.642*s,y+.155,1.222)],
                      [.015,.025,.026,.017],5)
    # A bell pull worn as a brooch.
    barrel(m,"RCoat",["RInk","RBrass","RTrim","RBrass"],n,
           (1.461,.166,.198,1.722),(1.592,.174,.201,1.722),
           (1.641,.164,.179,1.722),(1.675,.126,.133,1.722),(1.712,.069,.083,1.722))
    oval(m,"RCoat","RBlue",(0,1.71,1.697),(.102,.124,.058),10 if near else 6,5)
    return m


def tiles(near):
    m = sculpt("Slates", near)
    # Layer real slate scales over the shoulders and down the back.
    # Vary the cut of each trailing edge as the old cloak spreads out.
    for j in range(3 if near else 2):
        n = (10,11,12)[j] if near else 8
        for i in range(n):
            a = .867+(tau-1.734)*(i+.24+.38*(j%2))/(n-.08)
            layer = j if near else j*2
            h = 3.152-.609*layer+.056*sin(3.33*i)
            d = 1.069+.258*layer
            b = "RCoat" if layer<2 else "RSeat"
            def tile(v,u):
                r = d+.2*u+.061*sin(v*pi/2)
                w = .392-.075*abs(v)
                t = a+w*v
                return ((r+.413)*sin(t), h-.854*u-.074*abs(v), r*cos(t))
            color = ("RSlate","RCloth","RRiver","RMoss")[(i+j*3)%4]
            top = [tile(-1,0),tile(0,.041),tile(1,0)]
            mid = [tile(-1,.605),tile(0,.706),tile(1,.605)]
            end = tile(.081*cos(i*3.697),1)
            for k in range(2):
                m.poly(b,color,top[k],top[k+1],mid[k+1],mid[k])
                m.poly(b,color,mid[k],mid[k+1],end,light=9 if k else 8)
            if near:
                for p in (mid[0],mid[-1]):
                    m.stem(b,"RTrim" if j==0 else "RMoss",p,end,.024,.016,4)
    return m


def legs(near):
    m = sculpt("Trousers", near)
    n = 16 if near else 9
    for i,s in enumerate((-1,1)):
        x = 1.03*s
        # A seated thigh recedes under the coat, folds around the top of
        # the shin and disappears inside the cuff of a fishing boot.
        barrel(m,"RSeat",["RInk","RCloth","RCloth","RInk","RRiver"],n,
               (.381,.381,.417,1.233,.818*s),(1.177,.514,.496,1.18,.918*s),
               (1.726,.448,.437,1.204,x),(1.934,.397,.39,1.159,x),
               (2.013,.337,.287,1.148,x),(2.052,.284,.188,1.131,x))
        m.profile("RSeat",["RInk","RCloth","RInk","RCloth"],n,
                  (.36,.293,.32,x,2.05),(.69,.417,.395,x,1.902),
                  (.758,.383,.399,x,1.88),(1.028,.444,.438,x,1.789),(1.23,.444,.451,x,1.719))
        if near:
            curve(m,"RSeat","RSlate",[(x+.294*s,.76,2.132),(x+.332*s,1.08,2.067),
                  (x+.287*s,1.446,1.907),(x+.208*s,1.605,1.556)],
                  [.036,.041,.042,.028],6)
    return m


def boots(near):
    m = sculpt("Patches", near)
    n = 16 if near else 8
    for i,s in enumerate((-1,1)):
        b = f"RBoot{i}"
        m.profile(b,["RSole","RLeather","RHem","RLeather","RHide","RHide","RHide",
                    "RLeather","RHem","RLeather"],n,
                  (0,.391,.722,0,.163),(.086,.436,.767,0,.191),
                  (.144,.452,.772,0,.195),(.155,.426,.739,0,.207),
                  (.299,.431,.736,0,.205),(.386,.377,.559,0,.066),
                  (.496,.361,.409,0,-.047),(.601,.396,.449,0,-.067),
                  (.619,.441,.458,0,-.098),(.756,.438,.493,0,-.122),
                  (.78,.383,.424,0,-.129),caps="bt",phase=0)
        barrel(m,b,("RTrim" if i else "RStraw"),9 if near else 6,
               (.618,.219,.106,.264,s*.071),(.931,.151,.089,.255,s*.072))
        if near:
            for j in range(4):
                x = .066*s+(j-1.5)*.069
                m.stem(b,"RCream",(x,.316,.937),(x+.029,.352,.911-.254*x*x),.012,.011,4)
            for j in range(5):
                t = (j-2)*.449
                m.stem(b,"RLeather",(.429*sin(t),.664,.489*cos(t)-.109),
                       (.441*sin(t+.233),.728,.496*cos(t+.233)-.132),.016,.014,4)
            for j in range(2):
                for k in (-1,1):
                    m.stem(b,"RHem",(.126*k,.431+j*.098,.449-j*.061),
                           (-.126*k,.5+j*.106,.411-j*.056),.019,.023,5)
        barrel(m,b,["RBrass","RTrim"],n//2,
               (.289,.132,.099,.686),(.384,.126,.096,.686),(.4,.086,.048,.686))
    return m


def sleeves(near):
    m = sculpt("Sleeves", near)
    for i in range(2):
        # Every section runs up the local y axis. Rounded caps nest
        # inside the other section when the elbow closes.
        m.profile(f"RUpper{i}",["RInk","RCloth","RRiver","RTrim","RRiver","RCloth","RSlate","RRiver"],
                  14 if near else 8,
                  (-.211,.038,.045),(-.087,.281,.267),(.096,.349,.371),(.165,.384,.409),
                  (.217,.375,.405),(.327,.438,.445),(.848,.487,.448),
                  (1.098,.431,.401),(1.263,.181,.175),caps="bt")
        m.profile(f"RLower{i}",["RMoss","RSkin","RMoss","RShade","RRiver","RTrim","RRiver","RCloth"],
                  14 if near else 7,(-.093,.153,.136),(.094,.226,.212),(.303,.241,.235),
                  (.612,.332,.327),(.743,.336,.339),(.783,.374,.358),
                  (.828,.369,.379),(.941,.375,.366),(1.168,.196,.185),caps="t")
    return m


def serving(near):
    m = sculpt("Service", near)
    b = "RCup"
    # Three gentle fingers, a thumb under the handle and a lifted
    # little finger. The cup has a foot ring and an actual tea surface.
    oval(m,b,"RSkin",(0,0,0),(.262,.191,.231),12 if near else 7,6 if near else 4)
    for j in range(3):
        y,z = .127-.129*j,.064+.056*j
        curve(m,b,"RChin" if j!=1 else "RSkin",[(.091,y,z),(.241,y+.039,z+.044),
              (.329,y+.03,z+.099),(.386,y+.001,z+.128),(.405,y-.017,z+.101)],
              [.089,.074,.056,.048,.029],7 if near else 4)
    curve(m,b,"RCream",[(.105,.042,-.057),(.286,.099,-.095),
          (.357,.158,-.061),(.411,.162,.016),(.426,.137,.052)],
          [.109,.105,.077,.061,.033],7 if near else 4)
    curve(m,b,"RChin",[(-.084,-.044,.084),(.027,-.141,.199),
          (.134,-.227,.271),(.162,-.31,.332),(.148,-.323,.375)],
          [.094,.076,.066,.05,.024],6 if near else 4)
    x = .492
    m.profile(b,["RBlue","RChina","RBlue","RChina","RBlue","RTrim","RChina","RLeather"],
              16 if near else 8,(-.061,.063,.063,x,.169),(-.046,.081,.081,x,.169),
              (-.017,.071,.071,x,.169),(.02,.096,.096,x,.169),
              (.105,.117,.117,x,.169),(.121,.124,.124,x,.169),
              (.14,.126,.126,x,.169),(.14,.107,.107,x,.169),(.118,.101,.101,x,.169),
              caps="bt")
    curve(m,b,"RChina",[(x-.088,.106,.172),(x-.166,.12,.162),
          (x-.203,.076,.162),(x-.172,.025,.162),(x-.056,.003,.165)],
          [.021,.018,.017,.018,.017],6 if near else 4)
    if near:
        barrel(m,b,"RTrim",7,(.264,.043,.043,.069,x),(.281,.031,.027,.069,x))
    return m


def resting(near):
    m = sculpt("Resting", near)
    b = "RHand"
    oval(m,b,"RSkin",(0,.016,0),(.361,.194,.347),12 if near else 8,6 if near else 4)
    for j in range(4):
        x = (j-1.5)*.155
        h = .284-.067*abs(j-1.24)
        curve(m,b,"RChin",[(x,.032,.111),(x*1.037,.03,.251),(x*1.061,-.027,.396),
              (x*1.027,-.143,.473),(x,-h,.47),(x,-h-.039,.429)],
              [.106,.098,.092,.079,.067,.042],8 if near else 5)
        oval(m,b,"RCream",(x,-h+.033,.523),(.044,.065,.021),7 if near else 5,4)
    curve(m,b,"RSkin",[(-.128,0,-.063),(-.289,.044,.081),
          (-.402,-.006,.149),(-.435,-.131,.222),(-.419,-.167,.221)],
          [.164,.123,.092,.081,.024],8 if near else 5)
    return m


def grasp(near):
    m = sculpt("Clasp", near)
    b = "RHand"
    oval(m,b,"RSkin",(.061,.011,-.104),(.299,.336,.228),12 if near else 8,7 if near else 4)
    for j in range(4):
        y = .213-.143*j
        curve(m,b,"RChin" if j in (0,3) else "RSkin",[(.189,y,-.129),(.238,y-.022,.042),
              (.147,y-.053,.171),(-.018,y-.051,.211),(-.146,y-.06,.153),(-.183,y-.03,.088)],
              [.124,.114,.097,.094,.072,.045],7 if near else 5)
    curve(m,b,"RChin",[(-.088,-.159,-.123),(-.242,-.088,-.041),
          (-.246,.033,.136),(-.192,.121,.234),(-.075,.172,.269),(-.033,.174,.267)],
          [.149,.139,.114,.108,.062,.038],8 if near else 5)
    return m


def cushion(near,guest=False):
    # One rig unit measures the same distance from the hand to the
    # pad on every stroke. The smaller guest paddle uses the same cut.
    b = "RGuest" if guest else "ROar"
    m = sculpt("Spare" if guest else "Oar", near)
    n = 10 if near else 7
    m.profile(b,["RWood","RBrass","RWood","RLeather","RWood","RBrass","RWood"],n,
              (-.81,.061,.061),(-.762,.091,.091),(-.681,.084,.084),
              (-.334,.066,.066),(.39,.079,.079),(1.965,.071,.057),
              (2.049,.102,.066),(2.421,.181,.065),caps="bt")
    m.profile(b,["RChina","RLinen","RChina","RLinen","RChina","RLinen"],n,
              (2.116,.119,.092),(2.152,.243,.174),(2.252,.237,.171),(2.343,.212,.143),
              (2.469,.327,.219),(2.933,.364,.191),(3.047,.293,.079),caps="bt")
    m.profile(b,"RRed",n,(2.233,.261,.199),(2.278,.254,.198),(2.348,.244,.181))
    if near:
        for s in (-1,1):
            for i in range(3):
                v = 1.323+.297*i
                m.stem(b,"RHem",(.071*s,v,.011),(.062*s,v+.261,.028),.012,.004,4)
            curve(m,b,"RStraw",[(.209*s,2.379,.042),(.336*s,2.478,.049),
                  (.362*s,2.816,.063),(.357*s,2.949,.055),(.313*s,3.098,.031)],
                  [.033,.027,.023,.024,.031],5)
            curve(m,b,"RRed",[(0,2.33,.161),(.066*s,2.3,.207),(.142*s,2.376,.213),
                  (.204*s,2.389,.179),(.184*s,2.369,.166)],
                  [.026,.03,.035,.026,.013],5)
        for j in range(5):
            u = .113*(j-2)
            m.stem(b,"RStraw",(u,3.018,.134-.573*u*u),(u+.041,3.061,.046),.016,.015,4)
    return m


if __name__ == "__main__":
    pieces = (cheeks,eyes,whiskers,beard,boater,coat,tiles,legs,boots,sleeves,
              serving,resting,grasp,cushion,lambda near: cushion(near,True))
    export("DFWarden.inc", [build(near) for near in (True,False) for build in pieces])
