"""Rime, a mountain post runner with frost-feather ears and a bell.

Stand at her shoulder looking along +Z. The long coiled tail keeps
the entire resting pose inside the windbreak on Mirror Lake.
"""
from math import cos, sin, tau
from sculpt import Mesh, barrel, export


def pelt(m):
    barrel(m,"DRAGON_CHEST",["AZURE","IVORY","IVORY","SNOW","SNOW"],10,
           (-1.987,.357,.361,.74),(-1.472,.841,.633,.742),(-.453,1.006,.818,.894),
           (.318,.986,.826,.951),(.941,.762,.778,.912),(1.319,.489,.428,.866))
    barrel(m,"THROAT",["DUSK","ICE","IVORY","SNOW"],9,
           (.456,.545,.614,1.103),(1.01,.638,.747,1.153),(1.387,.546,.604,1.328),
           (1.834,.473,.516,1.656),(2.051,.452,.426,1.693))
    for i in range(3):
        x,y,z=.432-i*.039,1.365+.199*i,1.102+.251*i
        for s in (-1,1):
            m.poly("THROAT","IVORY",(s*x,y-.26,z+.434),(s*(x+.174),y,z+.127),
                   (s*(x+.068),y+.272,z-.156),(s*(x+.255),y+.079,z-.383),light=8+i)
    # A sweeping tail, capped by a fan of soft azure feathers.
    last=(0,.744,-1.638)
    for k,(pt,r,t) in enumerate([((.419,.661,-2.123),.514,.462),
                               ((1.25,.443,-2.453),.485,.371),
                               ((2.086,.381,-2.254),.397,.277),
                               ((2.518,.313,-1.61),.304,.228),
                               ((2.471,.363,-.844),.239,.159),
                               ((2.179,.424,-.226),.178,.078)]):
        m.stem("RUDDER" if k>=4 else "HAUNCH","AZURE" if k%2 else "ICE",last,pt,r,t,7,"t")
        last=pt
    for i in range(-2,3):
        end=(1.91-.096*i,.517+.073*i,.693-.039*i*i)
        mid=(2.066-.16*i,.573+.073*i,.133)
        m.stem("RUDDER","LAPIS",last,mid,.077,.148,5)
        m.stem("RUDDER","GLAZE",mid,end,.157,0,5)
    for i in range(6):
        z=1.163-i*.632
        y=1.663-.633*(z/2.4)**2
        m.stem("DRAGON_CHEST","LAPIS",(0,y-.206,z),(0,y+.264,z-.084),.21,.17,6)
        m.stem("DRAGON_CHEST","GLAZE",(0,y+.231,z-.083),(0,y+.561,z-.434),.17,.009,6)
    for s in (-1,1):
        for k,z in enumerate((1.223,-1.116)):
            x=(.878+k*.117)*s
            joint = ("FORE" if not k else "HIND")+("_L" if s<0 else "_R")
            m.stem(joint,"IVORY",(x*.61,1.067,z-.503),(x,.377,z-.083),.401,.354,8)
            barrel(m,joint,["DUSK","ICE","SNOW"],7,
                   (z-.562,.269,.284,.346,x),(z-.14,.382,.335,.346,x),
                   (z+.373,.346,.253,.285,x*.941),(z+.536,.234,.167,.254,x*.879))
            for j in (-1,0,1):
                m.stem(joint,"ANTLER",(x*.892+j*.184,.233,z+.4),
                       (x*.805+j*.249,.096,z+.731-.064*abs(j)),.113,.007,5)


def sail(m, s):
    side = "_L" if s<0 else "_R"
    joint="SAIL"+side
    # Folded wing above the elbow. Each trailing quill has a light edge.
    top=(s*.762,2.013,.402)
    root=(s*.583,1.192,.318)
    wing=(s*1.283,1.856,-.763)
    tip=(s*1.61,1.752,-2.952)
    m.stem(joint,"AZURE",root,top,.201,.137,7,"t")
    m.stem(joint,"IVORY",top,wing,.145,.141,7,"t")
    m.stem(joint,"IVORY",wing,tip,.142,.026,7)
    m.stem(joint,"ANTLER",top,(s*.993,2.472,-.045),.136,.011,6)
    for i in range(7):
        dx=i*.126
        a=(s*(.617+dx),1.632+.023*i,.426-.236*i)
        b=(s*(1.193+.041*i),.691+.143*i,-1.084-.257*i)
        c=(s*(1.333+.021*i),.793+.128*i,-1.834-.177*i)
        v=(s*(1.144+.048*i),1.184+.121*i,-.721-.196*i)
        m.poly(joint,"LAPIS" if i<2 else "AZURE",a,b,c,v,light=6+i)
        m.poly(joint,"ICE",a,b,(s*(1.138+.047*i),.622+.156*i,-.821-.239*i),light=10)
        m.poly(joint,"SNOW",v,c,b,light=7+i)
    for j in range(4):
        v=(s*(.716+.124*j),1.921,.171-.342*j)
        m.stem(joint,"DUSK",v,(s*(.919+.095*j),1.477+.079*j,-.397-.473*j),.178,.111,5)
        m.stem(joint,"GLAZE",(s*(.898+.092*j),1.523+.079*j,-.354-.476*j),
               (s*(1.064+.123*j),1.247+.066*j,-.904-.428*j),.126,0,5)


def crown(m):
    barrel(m,"SKULL",["ICE","IVORY","SNOW","SNOW","IVORY","SKY"],10,
           (1.49,.291,.298,1.873),(1.853,.68,.676,1.839),
           (2.18,.819,.748,1.796),(2.517,.694,.606,1.751),
           (2.733,.467,.337,1.643),(3.085,.492,.261,1.565),
           (3.221,.356,.155,1.581))
    barrel(m,"LIP",["INKY","DUSK"],8,(2.318,.394,.201,1.382),
           (2.809,.471,.141,1.369),(3.153,.392,.11,1.402))
    barrel(m,"CHIN",["IVORY","SNOW"],9,(2.111,.482,.256,1.313),
           (2.75,.472,.155,1.248),(3.16,.362,.111,1.271))
    for i in range(3):
        y,z,w=2.179+i*.141,2.626-i*.142,.156+i*.028
        m.poly("SKULL","LAPIS",(-w,y,z),(0,y-.221,z+.019),(w,y,z),
               (0,y+.17,z-.131),light=9)
        m.poly("SKULL","GLAZE",(-w*.58,y,z+.027),(0,y-.13,z+.066),
               (w*.58,y,z+.027),(0,y+.106,z-.042),light=14)
    for s in (-1,1):
        # Nose, brow ridge, cheek tufts and two ringed swept-back horns.
        m.stem("SKULL","INKY",(s*.242,1.703,3.079),(s*.257,1.713,3.201),.086,.062,6,"t")
        m.stem("SKULL","IVORY",(s*.179,2.067,2.598),(s*.619,2.19,2.393),.1,.178,6)
        m.stem("SKULL","SNOW",(s*.614,2.179,2.388),(s*.911,2.362,2.05),.186,.007,6)
        for i in range(3):
            a=(s*(.619-.056*i),1.464+.109*i,2.244-.167*i)
            b=(s*(1.018+.085*i),1.321+.128*i,1.912-.196*i)
            c=(s*(1.313+.022*i),1.421+.241*i,1.721-.238*i)
            m.stem("SKULL","ICE",a,b,.22,.163,5)
            m.stem("SKULL","IVORY",b,c,.166,.018,5)
        last=(s*.468,2.182,2.054)
        for joint,pt,r,t in (("GILT",(s*.662,2.423,1.829),.224,.178),
                             ("ANTLER",(s*.723,2.571,1.476),.186,.136),
                             ("GILT",(s*.824,2.679,1.229),.148,.102),
                             ("ANTLER",(s*.954,3.116,.972),.107,.004)):
            m.stem("SKULL",joint,last,pt,r,t,7,"t")
            last=pt
        ear="EAR_L" if s<0 else "EAR_R"
        m.stem(ear,"AZURE",(s*.556,1.923,1.999),(s*1.251,2.249,1.711),.228,.176,6)
        m.stem(ear,"ICE",(s*1.22,2.236,1.73),(s*1.568,2.553,1.172),.189,.013,6)
        m.poly(ear,"CORAL",(s*.863,2.161,2.104),(s*1.326,2.324,1.781),
               (s*1.066,2.026,2.013),light=10)
    m.stem("BELL_L","GILT",(1.139,2.178,1.809),(1.226,1.94,1.869),.041,.039)
    m.profile("BELL_L",["GILT","ANTLER","GILT"],8,(1.686,.181,.189,1.217,1.865),
              (1.741,.184,.191,1.217,1.865),(1.898,.112,.107,1.22,1.865),
              (1.965,.014,.017,1.226,1.87),caps="b")
    m.stem("BELL_L","GILT",(1.217,1.739,1.87),(1.217,1.613,1.87),.083,.069,6,"t")


def eyes(closed):
    m=Mesh("dreaming" if closed else "brightEyes")
    for s in (-1,1):
        def pt(x,y,z):
            return (s*(.565+x*.769+z*.646),1.879+y,2.659-x*.652+z*.766)
        if closed:
            for i in range(6):
                a,b=(i-3)*.078,(i-2)*.078
                m.stem("SKULL","INKY",pt(a,1.978*a*a-.109,.022),pt(b,1.978*b*b-.109,.022),
                       .033,.029,4)
        else:
            for color,x,y,w,h,z in [("INKY",0,0,.232,.216,0),("GILT",0,-.014,.205,.192,.013),
                                    ("AMBER",0,-.052,.169,.155,.023),("INKY",-.009,.029,.093,.139,.034),
                                    ("SNOW",-.095,.081,.061,.063,.046),("IVORY",.063,-.078,.024,.024,.063)]:
                m.poly("SKULL",color,*[pt(x+w*cos(i*tau/11),y+h*sin(i*tau/11),z)
                                       for i in range(11)],light=11)
        for i in range(3):
            x=.027+i*.097
            m.poly("SKULL","AZURE",pt(x,-.276,-.022),pt(x+.063,-.291,-.031),
                   pt(x+.082,-.362,-.096),light=10)
    return m


def harness(m):
    # Three sun sockets on a red, wool-lined mail harness.
    barrel(m,"DRAGON_CHEST",["GILT","SCARLET","GILT"],11,(.283,1.066,.885,.966),
           (.359,1.085,.898,.967),(.769,1.028,.871,.992),(.819,.954,.866,.977))
    for j in range(3):
        y=1.507-.368*j
        x=.913+.123*sin(j*1.383)
        m.stem("DRAGON_CHEST","GILT",(x-.121,y,.542),(x+.099,y,.542),.224,.209,9,"t")
        m.stem("DRAGON_CHEST","CUP",(x+.092,y,.542),(x+.16,y,.542),.167,.141,9,"t")
    m.profile("DRAGON_CHEST",["LEATHER","SCARLET","GILT"],8,(1.092,.306,.61,-1.077,-.236),
              (1.409,.363,.721,-1.116,-.231),(1.506,.373,.731,-1.124,-.229),
              (1.556,.331,.704,-1.114,-.232),caps="bt")
    for i in (-1,0,1):
        m.stem("DRAGON_CHEST","IVORY",(-1.159,1.386,i*.37-.17),(-1.183,1.722+.079*i,i*.37-.21),
               .131,.128,6,"t")


if __name__=="__main__":
    m=Mesh("rimeBody")
    pelt(m)
    trim=Mesh("rimeSails")
    for side in (-1,1):
        sail(trim,side)
    harness(trim)
    h=Mesh("rimeHead")
    crown(h)
    export("windwyrm.h",[m,trim,h,eyes(True),eyes(False)])
