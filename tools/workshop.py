"""Small props carried by the craftspeople of Hearthvale. Origin at the grip."""
from math import sin,cos,tau
from sculpt import Mesh,barrel,export


def tray():
    m=Mesh("teaTray")
    m.profile("TOOL",["OAK","GOLD","OAK"],10,(.026,.297,.17),(.053,.37,.207),
              (.081,.371,.207),(.092,.33,.184),caps="bt")
    # Two cups of sun tea, a covered pie and a folded napkin
    for s in (-1,1):
        x=.228*s
        m.profile("TOOL",["PORCELAIN","CELADON","PORCELAIN","HONEY"],7,
                  (.091,.046,.048,x),(.144,.066,.069,x),(.178,.068,.071,x),
                  (.197,.071,.074,x),(.196,.056,.059,x),caps="t")
        m.stem("TOOL","PORCELAIN",(x+s*.052,.16,0),(x+s*.097,.138,.032),.017,.016,4)
        m.stem("TOOL","PORCELAIN",(x+s*.097,.138,.032),(x+s*.054,.12,.015),.016,.013,4)
    m.profile("TOOL",["CREST","HONEY","WHEAT"],9,(.092,.14,.128),(.136,.154,.148),
              (.171,.143,.136),(.202,.08,.09),caps="t")
    for x in (-.041,.041):m.stem("TOOL","OAK",(x,.206,-.044),(x,.206,.04),.009,.009,3)
    return m


def ledger():
    m=Mesh("almanac")
    def panel(s,dx,dy,dz):
        return (dx*s,dy+.18*dx,dz)
    for s in (-1,1):
        def sheet(x,w,y,d):
            return [panel(s,b,y,c) for b,c in ((x,-d),(w,-d),(w,d),(x,d))]
        m.loft("TOOL",["RUBY","CREST","PAPER"],[sheet(0,.302,.02,.211),sheet(0,.302,.047,.211),
               sheet(.01,.287,.051,.204),sheet(.014,.28,.097,.197)],"bt")
        for i in range(5):
            z=.134-.053*i
            u=.107 if i==4 else .202
            m.poly("TOOL","OAK",panel(s,.047,.099,z),panel(s,u,.099,z),
                   panel(s,u,.099,z+.016),panel(s,.047,.099,z+.016))
        m.poly("TOOL","GOLD",panel(s,.107,.014,.069),panel(s,.165,.014,.146),
               panel(s,.223,.014,.069),panel(s,.165,.014,-.008),light=14)
        m.poly("TOOL","GOLD",panel(s,.26,.014,.211),panel(s,.302,.014,.211),
               panel(s,.302,.014,.17),light=12)
    m.stem("TOOL","GOLD",(0,.051,-.215),(0,.051,.215),.033,.033,6,"bt")
    m.poly("TOOL","CELADON",(-.017,.096,.163),(.031,.096,.163),(.032,-.13,.253),
           (.004,-.105,.26),(-.024,-.13,.254))
    return m


def spyglass():
    m=Mesh("spyglass")
    barrel(m,"TOOL",["GOLD","OAK","GOLD","BRONZE","TEAL","GOLD","INK","GLASS"],8,
        (-.171,.073,.073,0),(-.138,.084,.084,0),(.077,.086,.086,0),
        (.131,.103,.103,0),(.167,.101,.101,0),(.428,.149,.149,0),
        (.488,.154,.154,0),(.491,.123,.123,0),(.504,.116,.116,0))
    m.poly("TOOL","PORCELAIN",(-.077,.011,.51),(-.061,.073,.51),(.048,.09,.51),
           (-.044,.029,.51),light=15)
    return m


def lamp():
    m=Mesh("bellLamp")
    m.profile("TOOL",["HONEY","BRONZE","GLASS","GOLD","TEAL"],7,(-.51,.071,.071),
              (-.459,.148,.148),(-.413,.161,.161),(-.213,.134,.134),
              (-.17,.162,.162),(-.103,.053,.053),caps="bt")
    for s in (-1,1):
        m.stem("TOOL","GOLD",(s*.094,-.145,0),(0,.024,0),.019,.018,5)
        for j in (-1,1):
            m.stem("TOOL","OAK",(s*.108,-.432,j*.107),
                   (s*.092,-.19,j*.095),.021,.014,4)
    return m


def fan():
    m=Mesh("toyBird")
    m.stem("TOOL","OAK",(0,-.125,0),(0,.358,0),.019,.016,5)
    barrel(m,"TOOL",["RUBY","GOLD"],7,(-.069,.083,.083,.316),
           (.127,.114,.114,.316),(.251,.024,.018,.316))
    for s in (-1,1):
        bone="PINION_A" if s<0 else "PINION_B"
        m.poly(bone,"CELADON",(s*.033,.319,.076),(s*.331,.299,.036),
               (s*.279,.272,-.148),(s*.05,.298,-.078),light=14)
        m.poly(bone,"GOLD",(s*.187,.313,.047),(s*.331,.316,.036),
               (s*.266,.313,-.093),light=14)
        m.stem("TOOL","INK",(s*.072,.361,.1),(s*.103,.365,.131),.024,.021,5,"t")
        m.poly("TOOL","RUBY",(0,.329,-.035),(.166*s,.374,-.286),(0,.314,-.204))
    return m


def gather():
    m=Mesh("bloomSpray")
    for s in (-1,0,1):
        x=.137*s
        y=.414-abs(s)*.123
        z=.049*(s!=1)
        m.stem("TOOL","LEAF",(-x*.37,-.116,0),(x,y,z),.015,.014,4)
        m.poly("TOOL","LEAF",(x*.29,.119,0),(x+.062,.215,z),(x+.11,.234,z),
               (x+.055,.157,z),light=12)
        for j in range(6):
            def edge(angle,d):
                a=tau*angle/6
                return (x+d*cos(a),y+d*sin(a),z-.017+d*.21)
            m.poly("TOOL","PORCELAIN" if s else "GOLD",(x,y,z),edge(j-.47,.058),
                   edge(j,.115),edge(j+.47,.058),light=14-j%2)
        m.stem("TOOL","HONEY",(x,y,z-.022),(x,y,z+.029),.042,.039,6,"t")
    m.stem("TOOL","RUBY",(0,.048,0),(0,.096,0),.056,.059,6)
    return m


def fruit():
    m=Mesh("rosyApple")
    m.profile("TOOL",["CREST","RUBY","RUBY","CREST"],8,
              (.041,.066,.058),(.122,.126,.115),(.204,.141,.135),
              (.266,.103,.104),(.251,.021,.021),caps="bt")
    m.stem("TOOL","OAK",(0,.23,0),(-.043,.332,.031),.023,.017,5,"t")
    m.poly("TOOL","LEAF",(-.033,.316,.02),(-.112,.286,.008),
           (-.208,.352,.04),(-.092,.36,.012),light=12)
    m.poly("TOOL","PORCELAIN",(.023,.235,.119),(.079,.213,.106),
           (.058,.194,.124),(.033,.207,.132),light=15)
    return m


def token():
    m=Mesh("roadCoin")
    m.stem("TOOL","HONEY",(0,0,-.022),(0,0,.022),.119,.119,9)
    for s in (-1,1):
        m.stem("TOOL","GOLD",(0,0,s*.021),(0,0,s*.031),.119,.093,9,"t")
        m.poly("TOOL","BRONZE",(0,.083,.034*s),(.046,0,.034*s),
               (0,-.083,.034*s),(-.046,0,.034*s),light=10)
    return m


def key():
    m=Mesh("wheelKey")
    m.stem("TOOL","OAK",(0,-.214,0),(0,.341,0),.041,.036,6,"bt")
    m.stem("TOOL","GOLD",(0,-.227,0),(0,-.182,0),.055,.058,6,"bt")
    m.stem("TOOL","BRONZE",(0,.107,0),(0,.291,0),.056,.046,5,"b")
    # A crescent spanner cut for the mill's enormous hexagonal bolts.
    for s in (-1,1):
        jaws=[[(s*x,y,z) for x,z in ((x0,-.043),(x1,-.043),(x1,.043),(x0,.043))]
              for y,x0,x1 in ((.263,0,.061),(.333,0,.149),(.384,.088,.165),
                               (.476,.092,.126))]
        m.loft("TOOL",["BRONZE","WHEAT","GOLD"],jaws,"t")
    m.stem("TOOL","TEAL",(0,.308,-.054),(0,.308,.054),.034,.034,6,"bt")
    return m


def rope():
    m=Mesh("guideLine")
    # Two-colour coiled climbing rope with a plated ferrule.
    n=14
    for offset,color,radius in ((.06,"HONEY",.227),(.115,"PORCELAIN",.181)):
        rings=[]
        for i in range(n+1):
            a=tau*i/n
            ring=[]
            for j in range(4):
                d=radius+.058*cos(j*tau/4)
                ring.append((d*sin(a),d*cos(a)-.184,.049*sin(j*tau/4)+offset))
            rings.append(ring)
        m.loft("TOOL",[color if j%3 else "RUBY" for j in range(n)],rings)
    m.stem("TOOL","TEAL",(0,.054,0),(0,-.099,.101),.06,.059,5,"bt")
    m.stem("TOOL","HONEY",(-.105,-.291,0),(-.087,-.565,.016),.028,.027,4)
    m.stem("TOOL","TEAL",(-.086,-.552,.017),(-.079,-.623,.016),.037,.024,5,"bt")
    return m


if __name__=="__main__":
    export("workshop.h",[tray(),ledger(),spyglass(),lamp(),fan(),gather(),fruit(),token(),key(),rope()])
