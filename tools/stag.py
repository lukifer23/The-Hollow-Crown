"""The Windmere sunhart. The branches and hanging bells echo the post route."""
from sculpt import Mesh, barrel


def hart():
    m = Mesh("sunhartModel")
    barrel(m,"BODY",["BELLY","HIDE","HIDE","HIDE","BELLY"],8,
           (-.85,.17,.21,1.051),(-.547,.385,.381,1.077),
           (-.134,.341,.343,1.052),(.266,.368,.342,1.034),
           (.524,.38,.428,1.06),(.749,.197,.271,1.116))
    m.profile("NECK_RUFF",["BELLY","HIDE","HIDE","HIDE"],8,
              (.88,.241,.229,0,.488),(1.199,.328,.349,0,.512),
              (1.401,.243,.26,0,.646),(1.739,.168,.204,0,.811),
              (1.896,.154,.159,0,.844),caps="t")
    # Throat ruff, blue ribbon and the gilded post token.
    m.profile("NECK_RUFF","BELLY",6,(.863,.025,.014,0,.761),(1.19,.199,.119,0,.79),
              (1.474,.157,.128,0,.784),(1.727,.122,.103,0,.905),
              (1.84,.104,.091,0,.924), caps="t")
    barrel(m,"SKULL",["HIDE","HIDE","HIDE","BELLY"],8,
           (.685,.125,.132,1.867),(.89,.248,.289,1.907),
           (1.067,.234,.241,1.879),(1.233,.146,.122,1.782),(1.366,.119,.105,1.762))
    barrel(m,"SKULL","ONYX",7,(1.307,.138,.067,1.804),(1.406,.097,.055,1.793))
    m.poly("SKULL","BELLY",(0,1.845,1.295),(.095,2.008,1.155),(0,2.192,.942),(-.095,2.008,1.155),light=14)
    for i,j in enumerate((-1,1)):
        # Faceted ears with a second inner petal.
        ear=f"EAR{i}"
        m.stem(ear,"HIDE",(.167*j,1.985,.856),(.36*j,2.095,.753),.078,.108,5)
        m.stem(ear,"HIDE",(.36*j,2.095,.753),(.539*j,2.218,.675),.108,0,5)
        m.poly(ear,"BELLY",(.207*j,1.987,.944),(.301*j,2.146,.866),(.513*j,2.215,.701),(.376*j,2.029,.854),light=11)
        for k,(color,r) in enumerate((("ONYX",.081),("AMBER",.062),("ONYX",.048),("GLINT",.019))):
            x=(.182+.016*k)*j
            y=1.945+(.027 if k==3 else 0)
            z=1.126+.019*k
            m.stem("LIDS",color,(x,y,z),(x+.014*j,y,z+.014),r,r,7,"t")
        # White brows, star-shaped cheek and a dark line of lashes.
        m.poly("SKULL","BELLY",(.244*j,2.023,1.064),(.231*j,2.097,.979),
               (.145*j,2.066,1.168),light=15)
        m.poly("SKULL","BELLY",(.23*j,1.944,1.027),(.249*j,1.844,.958),
               (.233*j,1.816,1.039),(.213*j,1.858,1.102),light=13)
        for a in range(3):
            x=(.164-.019*a)*j
            y=1.609+.058*a
            z=.761+.103*a
            m.poly("NECK_RUFF","BELLY",(x,y,z),(.223*j,y-.121,z+.043),
                   (.106*j,y-.087,z+.174),light=9+a)
        # A dark cheek stripe leads into the ear. Three auburn
        # locks grow from the nape, swept back over the collar.
        m.poly("SKULL","MEMBRANE",(.245*j,2.023,1.064),(.249*j,1.991,.951),
               (.233*j,1.997,.851),(.248*j,2.014,.949),light=12)
        for n in range(3):
            h=1.845-.133*n
            z=.657-.109*n
            m.poly("NECK_RUFF","MEMBRANE",(.112*j,h+.099,z+.117),
                   (.151*j,h-.108,z+.008),(.041*j,h-.212,z-.167),
                   (0,h+.088,z-.064),light=10+n)
            m.poly("NECK_RUFF","HIDE",(.107*j,h+.036,z+.067),
                   (.154*j,h-.087,z-.006),(.033*j,h-.18,z-.15),light=12)
        for k in range(2):
            bone = f"LEG{i+k*2}"
            foot = f"FOOT{i+k*2}"
            x=(.227+.021*k)*j
            z=.491-1.05*k
            hoof = f"HOOF{i+k*2}"
            if k:
                # The stifle carries the last part of the haunch. The shank
                # points back toward the pale point of the hock.
                m.profile(f"THIGH{i}", "HIDE", 7,
                          (.734,.068,.074,x,z),(.883,.139,.154,x,z-.026),
                          (1.037,.183,.232,x,z-.059),(1.237,.143,.164,x,z-.023),
                          (1.311,.071,.086,x,z),caps="t")
                m.profile(bone,["HIDE","HIDE","HIDE"],6,
                          (.542,.053,.057,x,z-.011),(.597,.082,.092,x,z-.018),
                          (.737,.106,.115,x,z),(.863,.089,.093,x,z),caps="bt")
            else:
                m.profile(bone,"HIDE",7,
                          (.489,.081,.081,x,z),(.727,.117,.146,x,z),
                          (.972,.166,.214,x,z),(1.315,.139,.162,x,z),caps="t")
            m.profile(foot,["BELLY","HIDE","HIDE"],6,
                      (.111,.078,.084,x,z),(.286,.065,.074,x,z),
                      (.457,.052,.055,x,z),(.636,.083,.086,x,z),caps="t")
            # A short white sock and two halves of a cloven hoof.
            m.profile(hoof,["ONYX","BELLY"],7,
                      (.002,.098,.129,x,z+.033),(.111,.102,.102,x,z+.015),
                      (.218,.066,.071,x,z),caps="bt")
            m.poly(hoof,"MEMBRANE",(x-.016,.002,z+.165),(x,.084,z+.136),
                   (x+.016,.002,z+.165),light=15)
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
    m.profile("NECK_RUFF",["SAFFRON","RIDGE","SAFFRON"],8,
              (1.349,.289,.328,0,.61),(1.385,.285,.327,0,.621),
              (1.469,.255,.299,0,.665),(1.495,.251,.296,0,.674))
    m.stem("NECK_RUFF","AMBER",(0,1.293,.888),(0,1.293,.994),.104,.108,8,"bt")
    m.stem("NECK_RUFF","RIDGE",(0,1.293,.989),(0,1.293,1.001),.066,.066,4,"t")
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
    m.profile("NECK_RUFF",["RIDGE","SAFFRON","RIDGE"],9,(1.32,.297,.347,0,.59),
              (1.36,.29,.337,0,.613),(1.45,.267,.31,0,.66),(1.49,.252,.308,0,.671))
    m.stem("NECK_RUFF","CREST",(0,1.365,.94),(0,1.264,1.019),.062,.115,7,"t")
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

def antlers(yearling):
    """The short left tine has shed. Show the dark bore in its honey rim."""
    m=Mesh("reedAntlers" if yearling else "courtAntlers")
    for j in (-1,1):
        a=(.14*j,2.042,.868)
        b=(.231*j,2.369,.828)
        c=(.441*j,2.467,.736)
        d=(.594*j,2.731,.697)
        if not yearling:
            for start,end,r,s in [(a,b,.062,.052),(b,c,.059,.044),(c,d,.047,0),
                                  (b,(.232*j,2.59,1.022),.044,0),
                                  (c,(.371*j,2.768,.916),.04,0),
                                  (c,(.736*j,2.559,.812),.037,0)]:
                m.stem("SKULL","CREST",start,end,r,s,5)
            continue
        fork=(.209*j,2.304,.834)
        m.stem("SKULL","CREST",a,fork,.078,.059,6)
        m.stem("SKULL","CREST",fork,(.331*j,2.494,.689),.063,.006,6)
        if j<0:
            lip=(.224*j,2.363,.948)
            m.stem("SKULL","SAFFRON",fork,lip,.06,.091,8,"t")
            m.stem("SKULL","ONYX",lip,(.225*j,2.369,.96),.05,.052,8,"t")
        else:
            m.stem("SKULL","SAFFRON",fork,(.199*j,2.564,1.057),.059,0,5)
        # A row of cream dapples up the flanks and a loose forelock.
        for k in range(6):
            z=-.48+.116*k
            y=1.133+.064*(k%2)
            x=(.39-.011*k)*j
            m.poly("BODY","BELLY",(x,y+.049,z),(x,y+.013,z+.069),
                   (x,y-.052,z-.009),(x,y,z-.049),light=14)
        m.poly("SKULL","MEMBRANE",(0,2.176,.867),(.089*j,2.16,.907),
               (.124*j,2.104,1.086),(.035*j,2.05,1.168),light=10)
    return m


def highland():
    """Distant shape. Keep the moving joints, contrasting tail and antlers."""
    m=Mesh("hartFar")
    barrel(m,"BODY","HIDE",6,(-.89,.21,.238,1.08),(-.503,.391,.382,1.072),
           (.42,.4,.423,1.102),(.75,.241,.253,1.17))
    m.stem("NECK_RUFF","HIDE",(0,1.085,.486),(0,1.898,.858),.329,.171,6)
    m.stem("NECK_RUFF","BELLY",(0,.91,.748),(0,1.701,.89),.156,.131,4)
    barrel(m,"SKULL",["HIDE","BELLY"],6,
           (.7,.154,.21,1.86),(.925,.267,.269,1.899),(1.369,.117,.127,1.773))
    for i,s in enumerate((-1,1)):
        m.stem("SKULL","HIDE",(.139*s,1.991,.88),(.547*s,2.22,.683),.134,.014,4)
        m.stem("SKULL","ONYX",(.179*s,1.979,1.107),(.227*s,1.963,1.141),.087,.081,5,"t")
        for k in range(2):
            x=(.227+.021*k)*s
            z=.491-1.05*k
            if k:
                m.stem(f"THIGH{i}","HIDE",(x,1.226,z),(x,.744,z),.194,.133,4)
                m.stem(f"LEG{i+2}","HIDE",(x,.862,z),(x,.548,z),.126,.075,4)
            else:
                m.stem(f"LEG{i}","HIDE",(x,1.226,z),(x,.523,z),.182,.094,4)
            m.stem(f"FOOT{i+k*2}","BELLY",(x,.632,z),(x,.125,z),.094,.073,4)
            m.stem(f"HOOF{i+k*2}","ONYX",(x,.203,z),(x,0,z+.045),.067,.112,4,"t")
    m.stem("TENDRIL0","BELLY",(0,1.204,-.765),(0,.796,-1.215),.164,.041,5,"t")
    return m


def listening():
    # The copper fork carries growing leaves and a pair of pale catkins.
    # Bind every twig to the skull, including the two inset eye stripes.
    m = Mesh("listeningBough")
    for j in (-1, 1):
        a = (0.143 * j, 2.057, 0.883)
        b = (0.251 * j, 2.406, 0.83)
        c = (0.592 * j, 2.563, 0.711)
        d = (0.737 * j, 2.81, 0.575)
        e = (0.729 * j, 2.979, 0.531)
        f = (0.31 * j, 2.818, 0.937)
        g = (0.495 * j, 3.101, 0.853)
        k = (0.92 * j, 2.621, 0.632)
        for start, end, r, s in [
            (a, b, 0.081, 0.066),
            (b, c, 0.072, 0.054),
            (c, d, 0.057, 0.039),
            (d, e, 0.042, 0.012),
            (b, f, 0.054, 0.036),
            (f, g, 0.038, 0.011),
            (c, k, 0.047, 0.027),
            (k, (1.114 * j, 2.89, 0.502), 0.032, 0.003),
            (f, (0.176 * j, 3.036, 0.993), 0.033, 0.002),
            (b, (0.487 * j, 2.695, 1.027), 0.045, 0.003),
            (k, (0.915 * j, 2.816, 0.536), 0.03, 0.002),
        ]:
            m.stem("SKULL", "CREST", start, end, r, s, 5)
        for x, y, z in (g, e, k, d):
            sign = 1 if y > 2.75 else -1
            for i in range(2):
                p = (x, y, z)
                q = (x + j * (0.142 + 0.041 * i), y + (0.071 + 0.137 * i) * sign, z + 0.023)
                v = (x + 0.085 * j, y + 0.119 * i * sign, z + 0.068)
                w = (x + 0.041 * j, y + (0.089 + 0.053 * i) * sign, z - 0.067)
                m.poly("SKULL", "SAFFRON" if i else "RIDGE", p, v, q, w, light=15)
        for i in range(3):
            m.stem(
                "SKULL",
                "GLINT" if i == 2 else "AMBER",
                (0.722 * j, 2.594 - 0.066 * i, 0.69),
                (0.735 * j, 2.528 - 0.066 * i, 0.702),
                0.037,
                0.021,
                5,
            )
        m.poly(
            "SKULL",
            "RIDGE",
            (0.07 * j, 1.968, 1.236),
            (0.206 * j, 1.862, 1.17),
            (0.241 * j, 1.961, 1.067),
            (0.126 * j, 2.026, 1.157),
            light=10,
        )
        m.poly(
            "SKULL",
            "GLINT",
            (0.119 * j, 1.951, 1.22),
            (0.128 * j, 1.948, 1.22),
            (0.126 * j, 1.934, 1.227),
            light=13,
        )
        m.poly(
            "SKULL",
            "CREST",
            (0, 2.17, 0.991),
            (0.078 * j, 2.099, 1.137),
            (0, 2.022, 1.193),
            light=13,
        )
        for n in range(5):
            z = 0.511 + n * 0.08
            y = 1.354 - 0.024 * n
            x = 0.29 - 0.024 * n
            m.poly(
                "NECK_RUFF",
                "BELLY" if n % 2 else "GLINT",
                (j * x, y + 0.094, z),
                (j * (x + 0.061), y + 0.049, z + 0.041),
                (j * (x + 0.076), y - 0.208, z - 0.059),
                (j * (x - 0.04), y - 0.015, z - 0.067),
                light=10 + n,
            )
    return m
