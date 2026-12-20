"""Vico's clockwork shop. Folded brass fan wings and a slung wicker trunk."""
from sculpt import Mesh, barrel, export


def tippet():
    m=Mesh("clockworkWren")
    barrel(m,"HULL",["JADE","INK","PEACOCK","RIM","BRASS","RIM"],9,
           (-.87,.108,.106,.36),(-.56,.231,.228,.32),(-.52,.267,.24,.316),
           (-.22,.386,.315,.285),(-.18,.389,.32,.283),(.29,.312,.28,.261),(.421,.13,.188,.233))
    barrel(m,"COWL",["PEACOCK","JADE","RIM","MARMALADE","HONEY"],9,
           (-.1,.145,.09,.44),(.147,.334,.26,.442),(.36,.372,.316,.426),
           (.49,.329,.273,.388),(.592,.274,.228,.372),(.704,.143,.126,.346))
    barrel(m,"COWL",["BRASS","HONEY","INK"],6,
           (.584,.145,.093,.317),(.76,.12,.106,.342),(.875,.045,.049,.349),
           (.96,.008,.008,.3))
    # One overlong feather, a tiny red cap and two split tail ribbons.
    m.profile("COWL",["INK","RIM","POM","CRIMSON"],8,
              (.624,.237,.227,0,.232),(.652,.301,.292,0,.238),
              (.709,.264,.24,0,.238),(.798,.154,.14,0,.155),(.825,.035,.03,0,.109),caps="bt")
    m.stem("COWL","HONEY",(0,.75,.18),(.084,1.013,-.16),.049,.073,5,"t")
    for s,wing in ((-1,"PORT"),(1,"STARBOARD")):
        for material,x,z,y,r in [("RIM",.207,.489,.422,.147),("INK",.245,.534,.432,.107),
                                  ("SHINE",.275,.58,.469,.035)]:
            m.stem("COWL",material,(x*s,y,z),((x+.044)*s,y,z+.061),r,r*.861,8,"t")
        m.stem("TAIL","RIM",(.053*s,.361,-.665),(.302*s,.56,-1.13),.105,.096,5)
        m.stem("TAIL","PEACOCK",(.302*s,.56,-1.13),(.425*s,.71,-1.42),.097,.031,5,"t")
        m.stem(wing,"BRASS",(.26*s,.322,.14),(.86*s,.41,.119),.077,.047,5,"t")
        for i in range(5):
            x=.42+.017*i
            z=.185-i*.107
            tip=1.42-i*.108
            h=.358+.074*i
            front=(s*tip,h,z-.146)
            back=(s*(tip-.213),h+.039,z-.34)
            mid=(s*.71,.456,z-.062)
            root=(s*x,.324,z)
            m.poly(wing,"INK",root,mid,(s*.71,.421,z-.148),(s*x,.304,z-.121))
            m.poly(wing,"HONEY" if i%2==0 else "BRASS",root,mid,front)
            m.poly(wing,"PEACOCK" if i%2==0 else "JADE",root,front,back,(s*x,.304,z-.121))
            m.poly(wing,"RIM",mid,(s*(tip-.2),h+.01,z-.113),front)
        for a in (-1,1):
            m.stem("SLING","INK",(.29*s,.165,.198*a-.06),(.433*s,-.276,.315*a-.067),.028,.025,4)
    m.profile("SLING",["INK","BRASS","WICKER","RIM","WICKER","INK","POM","CRIMSON","RIM"],4,
              (-.775,.44,.326,0,-.08),(-.719,.527,.406,0,-.08),(-.681,.538,.423,0,-.08),
              (-.542,.567,.437,0,-.08),(-.509,.567,.438,0,-.08),(-.312,.592,.478,0,-.08),
              (-.287,.61,.489,0,-.08),(-.246,.64,.512,0,-.08),(-.161,.42,.327,0,-.08),
              (-.143,.4,.31,0,-.08),caps="bt")
    for s in (-1,1):
        m.stem("SLING","TEAL",(.21*s,-.72,.218),(.24*s,-.29,.266),.053,.058,4,"t")
        m.stem("SLING","TEAL",(.21*s,-.72,-.38),(.24*s,-.29,-.429),.053,.058,4,"t")
        m.stem("SLING","HONEY",(0,-.399,-.08+.288*s),(0,-.399,-.08+.372*s),.084,.083,6,"t")
    return m


if __name__=="__main__":
    export("tippet.h",[tippet()])
