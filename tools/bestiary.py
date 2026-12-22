"""Original bind-space creatures of Hearthvale. +Z is the nose."""
from math import cos, sin, tau
from sculpt import Mesh, export, barrel
from tern import tern
from flock import lamb, kite, curls
from stag import hart, saddle, wedding, throw, antlers, highland, listening
from guardians import keeper, hound, imp, moth


def eyes(m, x, y, z, sx, sy, pupil="ONYX", rim="AMBER"):
    # Layered gemstone iris with a very dark rim and a point of skylight.
    for j in (-1,1):
        for k,(width,color) in enumerate(((1.25,"ONYX"),(1.07,rim),(.814,pupil),(.291,"GLINT"))):
            def point(a):
                u=width*sx*cos(a)
                h=width*sy*sin(a)
                return (j*x+u-(.029 if k==3 else 0),
                        y+h+(.035 if k==3 else 0),
                        z+.012*k+(.026 if k==3 else 0)-j*u*.53)
            m.poly("LIDS",color,*(point(a*tau/9) for a in range(9)),light=12 if k==3 else 9)


def cinder():
    """A bellwing. Petal-shaped ears, two-tone gilded pinions and a tail lantern."""
    m=Mesh("bellwing")
    barrel(m,"BODY","HIDE",8,(-.59,.141,.116,.665),(-.321,.339,.314,.676),
           (.064,.333,.339,.694),(.309,.311,.324,.759),(.469,.223,.212,.843))
    m.profile("BODY",["HIDE","RIDGE","HIDE"],8,
              (.716,.324,.269,0,.249),(.977,.266,.223,0,.353),
              (1.139,.198,.18,0,.4),(1.259,.229,.192,0,.447),caps="t")
    # Throat and belly scales
    for y,x,z,r in [(.754,0,.46,.183),(.943,0,.534,.194),(1.119,0,.549,.144)]:
        m.poly("BODY","CREST",(x-r,y+.104,z+.035),(x,y+.141,z+.103),(x+r,y+.104,z+.035),
               (x+r*.74,y-.068,z-.02),(x,y-.154,z+.11),(x-r*.74,y-.068,z-.02),light=10)
    m.profile("SKULL",["BELLY","HIDE","HIDE","RIDGE"],10,
              (1.065,.218,.248,0,.527),(1.151,.382,.357,0,.512),
              (1.428,.421,.383,0,.464),(1.592,.337,.286,0,.438),
              (1.679,.211,.176,0,.42),caps="bt")
    barrel(m,"SKULL",["HIDE","BELLY"],8,
           (.714,.248,.151,1.204),(.962,.193,.123,1.223),(1.043,.122,.084,1.235))
    m.profile("JAW","BELLY",7,(1.044,.138,.17,0,.816),(1.106,.205,.221,0,.801),
              (1.145,.184,.259,0,.78),caps="bt")
    m.stem("JAW","ONYX",(-.157,1.145,.971),(.157,1.145,.971),.014,.014,4)
    eyes(m,.208,1.383,.801,.098,.121,rim="AMBER")
    for index,j in enumerate((-1,1)):
        m.stem("SKULL","ONYX",(.078*j,1.275,1.022),(.084*j,1.291,1.049),.016,.021,5,caps="t")
        # A high soft cheek, then a second pair of short swept spines.
        m.poly("SKULL","RIDGE",(.312*j,1.306,.57),(.428*j,1.444,.428),
               (.53*j,1.288,.301),(.414*j,1.235,.369),light=8)
        m.poly("SKULL","SAFFRON",(.324*j,1.274,.57),(.468*j,1.31,.386),
               (.495*j,1.221,.347),light=12)
        m.stem("SKULL","CREST",(.237*j,1.528,.329),(.409*j,1.873,.023),.112,.04,6)
        m.stem("SKULL","AMBER",(.409*j,1.873,.023),(.404*j,1.941,-.039),.046,0,6)
        ear=f"FAN{index}"
        m.poly(ear,"RIDGE",(j*.338,1.47,.516),(j*.682,1.693,.17),
               (j*.497,1.369,.202),(j*.389,1.319,.441))
        m.poly(ear,"MEMBRANE",(j*.374,1.441,.496),(j*.646,1.654,.212),
               (j*.468,1.398,.282))
        m.stem(ear,"CREST",(j*.422,1.527,.349),(j*.721,1.779,.092),.043,.005,4)
        m.stem("SKULL","RIDGE",(j*.172,1.531,.799),(j*.334,1.562,.657),.047,.021)
        for k in range(3):
            m.stem("SKULL","CREST",(j*(.292+k*.033),1.28-k*.021,.683-k*.087),
                   (j*(.31+k*.039),1.305-k*.021,.709-k*.087),.025,.024,4,caps='t')
        for back in (0,1):
            bone=f"LEG{back*2+index}"
            x=j*(.219+back*.02)
            z=.243-back*.572
            m.stem(bone,"HIDE",(x,.641,z),(x*1.164,.341,z-.072),.121,.073,6,caps="b")
            bone=f"FOOT{back*2+index}"
            barrel(m,bone,"RIDGE",6,(z-.194,.068,.071,.32,x*1.164),
                   (z-.014,.115,.096,.293,x*1.164),(z+.118,.086,.058,.32,x*1.164))
            for k in (-1,1):
                m.stem(bone,"CREST",(x*1.164+k*.042,.32,z+.078),
                       (x*1.164+k*.061,.297,z+.201),.042,0,4)
        upper,lower=f"SAIL{index}",f"TIP{index}"
        root=(.211*j,.896,.149)
        elbow=(.849*j,1.468,.123)
        first=(.717*j,.866,-.577)
        m.stem(upper,"RIDGE",root,elbow,.1,.064,6,caps="bt")
        m.poly(upper,"SAFFRON",root,elbow,first,(.181*j,.804,-.396),light=10)
        m.stem(upper,"CREST",elbow,(.869*j,1.697,.139),.063,0,5)
        # The moving wingtip meets a rigid spar. Its trailing edge is scalloped.
        tips=[first,(1.191*j,.72,-.867),(1.319*j,.974,-.654),
              (1.62*j,.901,-.74),(1.636*j,1.217,-.415),(1.927*j,1.366,-.327),
              (1.634*j,1.58,-.123),(1.134*j,1.628,.051)]
        for i,(a,b) in enumerate(zip(tips,tips[1:])):
            m.poly(lower,"MEMBRANE" if i%2 else "SAFFRON",elbow,a,b,light=6+i)
            if i%2==0:
                m.stem(lower,"CREST",elbow,b,.033,.009,4)
        for i in (0,2,4):
            # A pale pair of bars like the two hammer marks on a hand bell.
            a,b=tips[i],tips[i+1]
            def band(pt,k):
                return tuple(x+(y-x)*k + (.009 if n==2 else 0)
                             for n,(x,y) in enumerate(zip(elbow,pt)))
            m.poly(lower,"CREST",band(a,.691),band(b,.719),band(b,.787),band(a,.729),light=13)
        m.stem(lower,"RIDGE",elbow,tips[-1],.069,.047,5)
        m.stem(lower,"RIDGE",tips[-1],tips[-2],.049,.031,5)
        m.stem(lower,"RIDGE",tips[-2],tips[-3],.033,0,5)
    for i in range(3):
        z=.36-.131*i
        m.stem("SKULL","AMBER",(0,1.567-i*.04,z),(.005,1.816-i*.058,z-.143),.097,0,5)
    for i in range(4):
        z=.05-i*.13
        m.stem("BODY","AMBER",(0,.961-i*.028,z),(0,1.153-i*.039,z-.132),.071,0,5)
    tail=[(0,.67,-.443),(0,.644,-.881),(0,.75,-1.237),(0,.845,-1.56)]
    for i,(a,b) in enumerate(zip(tail,tail[1:])):
        m.stem(f"TENDRIL{i}","HIDE",a,b,.159-.044*i,.119-.044*i,7)
    barrel(m,"TENDRIL2",["AMBER","SAFFRON","CREST"],6,
           (-1.891,0,0,.941),(-1.733,.098,.131,.881),
           (-1.554,.074,.111,.847),(-1.513,.038,.041,.84))
    return m


def reed():
    m=Mesh("riverHare")
    barrel(m,"BODY",["TAWNY","HIDE","HIDE"],8,
           (-.342,.089,.126,.243),(-.219,.226,.235,.269),
           (.005,.206,.211,.248),(.199,.143,.147,.263))
    m.profile("SKULL",["BELLY","HIDE","HIDE"],9,(.215,.123,.123,0,.278),
              (.308,.198,.186,0,.279),(.482,.184,.158,0,.259),
              (.572,.118,.098,0,.228),caps="bt")
    eyes(m,.103,.406,.416,.039,.047,rim="RIDGE")
    for n,j in enumerate((-1,1)):
        # Wind-swept saddle flecks and a pair of tufts at the nape.
        m.poly("BODY","TAWNY",(j*.125,.461,-.223),(j*.153,.428,-.213),
               (j*.116,.44,-.061),(j*.062,.47,-.135),light=9)
        m.poly("BODY","CREST",(j*.061,.447,-.265),(j*.085,.433,-.271),
               (j*.091,.469,-.187),light=12)
        m.poly("BODY","BELLY",(j*.239,.263,-.145),(j*.241,.295,-.195),
               (j*.239,.299,-.24),(j*.247,.275,-.218),light=10)
        m.profile("BODY","HIDE",5,(.277,.072,.052,j*.168,.096),
                  (.376,.066,.065,j*.153,.068),(.438,0,0,j*.184,.008),caps="b")
        ear=f"FAN{n}"
        m.profile(ear,["HIDE","HIDE","CREST","ONYX"],7,
                  (.44,.048,.045,.096*j,.217),(.724,.093,.052,.149*j,.132),
                  (.867,.078,.039,.178*j,.091),(.945,.036,.032,.18*j,.057),
                  (.977,0,0,.174*j,.034),caps="b")
        m.poly(ear,"MEMBRANE",(.098*j,.543,.241),(.212*j,.75,.177),
               (.179*j,.916,.111),(.108*j,.834,.141),(.091*j,.746,.193),light=10)
        m.poly(ear,"BELLY",(.092*j,.56,.237),(.13*j,.646,.232),
               (.136*j,.713,.214),(.113*j,.687,.216),light=11)
        m.poly("SKULL","BELLY",(j*.145,.354,.42),(j*.212,.343,.335),
               (j*.179,.29,.353),(j*.144,.303,.397),light=11)
        m.poly("SKULL","CREST",(.084*j,.504,.416),(.131*j,.507,.386),
               (.18*j,.461,.315),(.126*j,.49,.4),light=9)
        for i in (0,1):
            m.stem("JAW","CREST",(j*.063,.329-i*.015,.491),
                   (j*(.224+i*.015),.354-i*.045,.469),.006,.001,4)
        barrel(m,"JAW","BELLY",6,(.401,.061,.058,.317,j*.047),
               (.484,.058,.047,.313,j*.043),(.507,.027,.026,.316,j*.041))
        m.profile(f"LEG{n+2}",["BELLY","TAWNY","HIDE"],7,(.059,.081,.127,j*.173,-.131),
                  (.19,.117,.158,j*.177,-.156),(.314,.082,.091,j*.171,-.184),
                  (.345,.046,.062,j*.153,-.197),caps="t")
        for k in (0,1):
            x=j*(.1+.084*k)
            z=.106-.271*k
            m.stem(f"LEG{n+k*2}","HIDE",(x,.239+.037*k,z),
                   (x,.075,z-.026),.067+.022*k,.048+.023*k,6)
            toe=f"FOOT{n+k*2}"
            m.profile(toe,"BELLY",6,(.015,.071,.115,j*(.1+.084*k),.153-.203*k),
                     (.061,.079,.119,j*(.1+.084*k),.151-.204*k),
                     (.132,.054,.076,j*(.1+.084*k),.119-.233*k),caps="bt")
            for sign in (-1,1):
                v=x+sign*.023
                m.poly(toe,"TAWNY",(v-.006,.023,.256-.204*k),(v+.006,.023,.256-.204*k),
                       (v,.066,.258-.204*k),light=10)
    # The white blaze splits into two cheeks just above a twitching nose.
    m.poly("SKULL","BELLY",(-.026,.528,.373),(0,.545,.368),(.026,.528,.373),
           (.019,.478,.413),(0,.398,.448),(-.022,.477,.411),light=13)
    m.poly("JAW","CREST",(-.044,.349,.513),(-.017,.356,.515),
           (.032,.352,.513),(.046,.338,.513),(0,.313,.521),light=10)
    m.poly("JAW","MEMBRANE",(-.031,.349,.516),(.031,.349,.516),(0,.318,.524),light=12)
    m.stem("JAW","ONYX",(0,.317,.518),(0,.294,.506),.008,.005,4)
    barrel(m,"TENDRIL0",["GLINT","BELLY","BELLY"],7,
           (-.506,0,0,.384),(-.46,.079,.076,.358),
           (-.392,.118,.107,.325),(-.292,.064,.08,.298))
    m.poly("TENDRIL0","GLINT",(-.052,.41,-.44),(.022,.491,-.442),
           (.048,.402,-.453),light=11)
    return m


def collar():
    m=Mesh("hareCollar")
    # A turquoise collar and the brass leaf from Len's burrow ribbon.
    m.profile("BODY",["RIDGE","RIDGE","RIDGE"],8,(.195,.18,.173,0,.151),
              (.222,.202,.194,0,.154),(.242,.21,.205,0,.154),
              (.274,.21,.207,0,.159))
    m.stem("BODY","AMBER",(0,.211,.338),(0,.188,.367),.023,.024,6,caps="bt")
    m.poly("BODY","SAFFRON",(0,.224,.374),(.056,.163,.385),
           (0,.106,.371),(-.052,.154,.383),light=14)
    m.poly("BODY","CREST",(-.007,.208,.381),(.012,.16,.394),(0,.121,.38),light=11)
    return m


if __name__=="__main__":
    export("bestiary.h",[cinder(),reed(),collar(),hound(),hound(True),*keeper(),imp(),moth(),hart(),antlers(True),antlers(False),listening(),highland(),saddle(),wedding(),throw(),lamb(),curls(),kite(),tern()])
