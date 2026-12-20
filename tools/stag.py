"""The Windmere sunhart. The branches and hanging bells echo the post route."""
from sculpt import Mesh, barrel


def hart():
    m = Mesh("sunhartModel")
    barrel(m,"BODY",["BELLY","HIDE","HIDE","HIDE","BELLY"],8,
           (-.85,.17,.21,1.051),(-.547,.385,.381,1.077),
           (-.134,.341,.343,1.052),(.266,.368,.342,1.034),
           (.524,.38,.428,1.06),(.749,.197,.271,1.116))
    m.profile("BODY",["BELLY","HIDE","HIDE","HIDE"],8,
              (.88,.241,.229,0,.488),(1.199,.328,.349,0,.512),
              (1.401,.243,.26,0,.646),(1.739,.168,.204,0,.811),
              (1.896,.154,.159,0,.844),caps="t")
    # Throat ruff, blue ribbon and the gilded post token.
    m.profile("BODY","BELLY",6,(.863,.025,.014,0,.761),(1.19,.199,.119,0,.79),
              (1.474,.157,.128,0,.784),(1.727,.122,.103,0,.905),
              (1.84,.104,.091,0,.924), caps="t")
    barrel(m,"SKULL",["HIDE","HIDE","HIDE","BELLY"],8,
           (.685,.125,.132,1.867),(.89,.248,.289,1.907),
           (1.067,.234,.241,1.879),(1.233,.146,.122,1.782),(1.366,.119,.105,1.762))
    barrel(m,"SKULL","ONYX",7,(1.307,.138,.067,1.804),(1.406,.097,.055,1.793))
    m.poly("SKULL","BELLY",(0,1.845,1.295),(.095,2.008,1.155),(0,2.192,.942),(-.095,2.008,1.155),light=14)
    for i,j in enumerate((-1,1)):
        # Faceted ears with a second inner petal.
        m.stem("SKULL","HIDE",(.167*j,1.985,.856),(.36*j,2.095,.753),.078,.108,5)
        m.stem("SKULL","HIDE",(.36*j,2.095,.753),(.539*j,2.218,.675),.108,0,5)
        m.poly("SKULL","BELLY",(.207*j,1.987,.944),(.301*j,2.146,.866),(.513*j,2.215,.701),(.376*j,2.029,.854),light=11)
        for k,(color,r) in enumerate((("ONYX",.081),("AMBER",.062),("ONYX",.048),("GLINT",.019))):
            x=(.182+.016*k)*j
            y=1.945+(.027 if k==3 else 0)
            z=1.126+.019*k
            m.stem("SKULL",color,(x,y,z),(x+.014*j,y,z+.014),r,r,7,"t")
        # Double forks with tapering tips and one brass bell per antler.
        a=(.14*j,2.042,.868)
        b=(.231*j,2.369,.828)
        c=(.441*j,2.467,.736)
        d=(.594*j,2.731,.697)
        for start,end,r,s in [(a,b,.062,.052),(b,c,.059,.044),(c,d,.047,0),
                              (b,(.232*j,2.59,1.022),.044,0),
                              (c,(.371*j,2.768,.916),.04,0),
                              (c,(.736*j,2.559,.812),.037,0)]:
            m.stem("SKULL","CREST",start,end,r,s,5)
        for k in range(2):
            bone = f"LEG{i+k*2}"
            foot = f"FOOT{i+k*2}"
            x=(.227+.021*k)*j
            z=.491-1.05*k
            knee=z-.056+.184*k
            m.profile(bone,["HIDE","HIDE","HIDE"],6,
                      (.431,.087,.089,x,knee),(.684,.128,.161,x,z+.066*k),
                      (.944,.17,.242,x,z),(1.29,.068,.125,x,z),caps="t")
            m.profile(foot,["ONYX","BELLY","HIDE"],6,
                      (.001,.104,.141,x,z+.039),(.124,.093,.105,x,z+.019),
                      (.227,.063,.063,x,z),(.512,.093,.092,x,knee),caps="bt")
        # Bright flecks across the haunch.
        for k in range(3):
            x=(.391-k*.018)*j
            z=-.521-k*.069
            y=1.088+.087*(k%2)
            m.poly("BODY","BELLY",(x,y+.041,z),(x,y,z+.04),(x,y-.041,z),(x,y,z-.04),light=13)
    m.stem("TENDRIL0","HIDE",(0,1.195,-.761),(0,1.051,-1.073),.089,.142,6)
    m.stem("TENDRIL0","BELLY",(0,1.051,-1.073),(0,.733,-1.221),.144,.033,6,"t")
    return m


def saddle():
    m = Mesh("postBags")
    m.profile("BODY",["SAFFRON","RIDGE","SAFFRON"],8,
              (1.349,.289,.328,0,.61),(1.385,.285,.327,0,.621),
              (1.469,.255,.299,0,.665),(1.495,.251,.296,0,.674))
    m.stem("BODY","AMBER",(0,1.293,.888),(0,1.293,.994),.104,.108,8,"bt")
    m.stem("BODY","RIDGE",(0,1.293,.989),(0,1.293,1.001),.066,.066,4,"t")
    for i,j in enumerate((-1,1)):
        c=(.441*j,2.467,.736)
        m.stem("SKULL","RIDGE",c,(.447*j,2.375,.732),.019,.019,4)
        m.profile(f"FAN{i}","SAFFRON",6,(2.253,.075,.075,.447*j,.732),
                  (2.33,.05,.05,.447*j,.732),(2.381,.019,.019,.447*j,.732),caps="bt")
    # Teal woven blanket. Mirror the brass diamond used in Brindlewick.
    barrel(m,"BODY",["SAFFRON","RIDGE","SAFFRON"],8,
           (-.402,.397,.344,1.114),(-.364,.418,.367,1.114),
           (.217,.4,.359,1.123),(.253,.396,.351,1.123))
    barrel(m,"BODY","MEMBRANE",7,(-.302,.274,.154,1.402),(.146,.243,.125,1.421))
    for j in (-1,1):
        barrel(m,"BODY","MEMBRANE",6,(-.609,.114,.185,1.123,j*.37),
               (-.348,.127,.171,1.103,j*.373))
        m.stem("BODY","SAFFRON",(.467*j,1.11,-.481),(.501*j,1.11,-.481),.052,.048,5,"t")
        m.stem("BODY","RIDGE",(.399*j,1.27,-.481),(.457*j,.967,-.481),.023,.026,4)
    return m


def wedding():
    """Mallow's plaited panniers, ribbons and sprays of bee flowers."""
    m=Mesh("bridalBells")
    m.profile("BODY",["RIDGE","SAFFRON","RIDGE"],9,(1.32,.297,.347,0,.59),
              (1.36,.29,.337,0,.613),(1.45,.267,.31,0,.66),(1.49,.252,.308,0,.671))
    m.stem("BODY","CREST",(0,1.365,.94),(0,1.264,1.019),.062,.115,7,"t")
    barrel(m,"BODY",["RIDGE","SAFFRON","RIDGE"],8,
           (-.596,.421,.41,1.103),(-.512,.442,.429,1.103),
           (.026,.429,.421,1.101),(.106,.392,.389,1.09))
    for i,j in enumerate((-1,1)):
        x=.472*j
        m.profile("BODY",["MEMBRANE","CREST","MEMBRANE","SAFFRON","CREST"],7,
                  (.89,.135,.231,x,-.263),(.945,.151,.25,x,-.267),
                  (.989,.166,.259,x,-.271),(1.212,.198,.302,x,-.283),
                  (1.269,.218,.327,x,-.291),(1.306,.218,.327,x,-.29),caps="bt")
        for k in range(3):
            z=-.1-k*.195
            y=1.54-.075*(k%2)
            tip=(x*1.17,y,z)
            m.stem("BODY","RIDGE",(x,1.21,z),tip,.018,.016,4)
            m.stem("BODY",["SAFFRON","CREST","GLINT"][k],tip,
                   (tip[0]+.034*j,y+.096,z),.093,.117,5,"t")
        c=(.441*j,2.467,.736)
        m.stem("SKULL","RIDGE",c,(.447*j,2.375,.732),.02,.02,4)
        m.profile(f"FAN{i}",["CREST","SAFFRON"],6,(2.196,.086,.086,.447*j,.732),
                  (2.319,.052,.052,.447*j,.732),(2.382,.034,.034,.447*j,.732),caps="bt")
        for k in range(3):
            # A flash of blue when seen head on, silhouettes from the rear.
            u=(.22+.137*k)*j
            h=2.42+.063*k
            m.poly("SKULL","RIDGE",(u,h,.822),(u+.05*j,h+.09,.92),
                   (u+.15*j,h+.14,.989),(u+.139*j,h-.02,.90),light=13)
        m.poly("TENDRIL0","SAFFRON",(.21*j,1.36,-.636),(.078*j,1.102,-.996),
               (.235*j,1.17,-1.487),(.247*j,1.306,-1.02),light=13)
    return m


def throw():
    """Rose wool above the post bags with a split for the tail."""
    m=Mesh("roseWool")
    for j in (-1,1):
        inside=(.112*j,1.288,-.819)
        middle=(.296*j,1.264,-.779)
        outside=(.472*j,1.217,-.708)
        seam=(.474*j,1.158,-.445)
        hem=((.111*j,.863,-.891),(.331*j,.774,-.857),(.505*j,.919,-.76))
        # Let both panels overhang the hip and the moving thigh.
        for a,b,c,d in ((inside,middle,hem[1],hem[0]),(middle,outside,hem[2],hem[1])):
            m.poly("BODY","RIDGE",a,b,c,d,light=12)
            m.stem("BODY","SAFFRON",c,d,.028,.028,5)
            m.poly("BODY","RIDGE",a,b,(b[0]*.72,1.461,-.425),
                   (a[0]*.72,1.461,-.425),light=13)
        m.poly("BODY","RIDGE",outside,seam,(.506*j,.957,-.428),hem[2])
        m.poly("BODY","SAFFRON",(.22*j,1.067,-.901),(.294*j,1.17,-.884),
               (.37*j,1.067,-.868),(.294*j,.96,-.884),light=14)
        for k,(x,y,z) in enumerate(hem):
            end=(x,y-.104,z-.032)
            m.stem("BODY","SAFFRON",(x,y,z),end,.017,.013,4)
            m.stem("BODY",["CREST","SAFFRON","CREST"][k],
                   end,(x,y-.182,z-.044),.036,.062,6,"bt")
        m.stem("BODY","SAFFRON",outside,hem[2],.018,.019,4)
    return m
