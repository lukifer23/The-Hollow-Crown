"""The Grand Rook. An enamel peacock from a forgotten palace clock."""
from math import tau, cos, sin
from sculpt import Mesh, barrel, export


def clock():
    m=Mesh("palaceClock")
    # Breastplate, high neck and pointed cowl
    barrel(m,"HULL",["NIGHT","BRONZE","KING","RIM","TEALPLATE"],10,
        (-.92,.23,.21,1.29),(-.59,.66,.54,1.28),(0,.784,.701,1.35),
        (.365,.673,.616,1.45),(.431,.655,.606,1.465),(.614,.479,.453,1.49))
    barrel(m,"HULL",["NIGHT","RIM","IVORY","NIGHT","OPAL"],12,
        (.53,.518,.518,1.432),(.625,.54,.54,1.432),(.676,.502,.502,1.432),
        (.691,.444,.444,1.432),(.704,.374,.374,1.432),(.718,.352,.352,1.432))
    for i in range(12):
        a=tau*i/12
        m.poly("HULL","RIM",(.3*sin(a-.063),1.432+.3*cos(a-.063),.723),
               (.3*sin(a+.063),1.432+.3*cos(a+.063),.723),
               (.222*sin(a),1.432+.222*cos(a),.73),light=14)
    m.poly("HOUR","NIGHT",(-.045,1.43,.735),(0,1.696,.735),(.045,1.43,.735),(0,1.29,.735))
    m.stem("HULL","PEARL",(0,1.432,.735),(0,1.432,.763),.072,.059,6,"t")
    m.profile("NECK",["KING","PEARL","RIM","INDIGO"],8,(1.61,.413,.339,0,.261),
              (2.03,.252,.233,0,.367),(2.13,.264,.232,0,.408),(2.19,.249,.22,0,.439),
              (2.4,.189,.219,0,.49))
    barrel(m,"MASK",["NIGHT","INDIGO","KING","TEALPLATE"],9,
        (.014,.061,.077,2.617),(.303,.363,.359,2.551),(.594,.472,.443,2.512),
        (.859,.37,.339,2.478),(.975,.248,.205,2.466))
    # Crown of three upright plumes with a sapphire centre
    for i in (-1,0,1):
        x=.222*i
        h=3.335-.115*abs(i)
        m.stem("TUFT","RIM",(x*.5,2.838,.502),(1.28*x,h,.371),.064,.032,5)
        m.profile("TUFT",["RIM","LACQUER"],5,
                  (h-.16,.03,.043,x*.981,.43),(h-.034,.126,.117,x*1.28,.36),
                  (h+.139,.001,.001,x*1.41,.327))
    m.profile("MASK",["BRONZE","RIM"],8,(2.808,.26,.217,0,.516),
              (2.915,.33,.253,0,.516),(2.984,.353,.283,0,.517),caps="t")
    for s in (-1,1):
        x=.298*s
        barrel(m,"MASK",["RIM","IVORY","NIGHT","IRIS","JET"],8,
            (.723,.192,.185,2.538,x),(.882,.197,.188,2.538,x),(.905,.171,.167,2.538,x),
            (.921,.144,.14,2.538,x),(.933,.117,.117,2.538,x),(.943,.067,.081,2.538,x))
        m.stem("MASK","PEARL",(x-.028,2.578,.94),(x-.028,2.578,.956),.034,.034,6,"t")
        m.poly("MASK","RIM",(x-s*.174,2.63,.956),(x+s*.316,2.83,.754),
               (x+s*.124,2.695,.937),light=15)
        # Tear-shaped cheeks turn into the lines of the collar
        m.poly("MASK","IVORY",(x-.085,2.37,.92),(x+.085,2.37,.92),(x,2.227,.766),light=14)
    barrel(m,"MASK",["BRONZE","RIM"],6,(.872,.211,.1,2.401),(1.03,.183,.118,2.403),
           (1.346,.009,.008,2.335))
    barrel(m,"BILL","BRONZE",6,(.865,.168,.095,2.313),(1.249,.01,.001,2.315))
    return m


def vanes():
    m=Mesh("paradeTrain")
    for k in range(9):
        joint=f"VANE{k}"
        # Light folding ribs fan out like a clock dial. Slightly staggered
        # depths keep the nested gilt borders separate at rest.
        z=-.727-.042*abs(k-4)
        top=3.574-.019*(k-4)**2
        m.stem(joint,"BRONZE",(0,1.16,-.637),(0,top-.683,z),.043,.035,4)
        def blade(color,half,a,b,c,d,layer):
            m.poly(joint,color,(0,a,z+layer),(-half*.823,b,z+layer),
                   (-half,c,z+layer),(0,d,z+layer),(half,c,z+layer),
                   (half*.823,b,z+layer),light=10 if k%2 else 12)
        blade("RIM",.412,1.37,top-.978,top-.512,top,0)
        blade("INDIGO" if k%2 else "KING",.369,1.548,top-.953,top-.539,top-.07,.019)
        blade("TEALPLATE",.268,top-1.17,top-.691,top-.486,top-.173,.034)
        blade("RIM",.182,top-.902,top-.663,top-.477,top-.277,.047)
        blade("NIGHT",.133,top-.794,top-.638,top-.501,top-.37,.061)
        blade("IRIS",.083,top-.676,top-.611,top-.534,top-.45,.078)
        m.poly(joint,"RIM",(0,1.49,z+.023),(-.026,top-1.1,z+.071),(0,top-.845,z+.071),
               (.026,top-1.1,z+.071),light=14)
    return m


def limbs():
    m=Mesh("clockwings")
    for j,s in enumerate((-1,1)):
        leg,foot,wing=(f"{bone}{j}" for bone in ("SHAFT","TOES","ARM"))
        x=.386*s
        m.stem(leg,"BRONZE",(x,.2,.07),(x,.97,-.074),.096,.149,6)
        m.profile(leg,["RIM","NIGHT","TEALPLATE","RIM"],7,(.521,.128,.137,x),
                  (.59,.176,.187,x),(.646,.18,.192,x),(.862,.227,.24,x-.023*s),
                  (1.087,.222,.254,x-.053*s),caps="t")
        barrel(m,foot,["NIGHT","BRONZE","RIM"],6,(-.2,.119,.104,.161,x),
               (.047,.208,.151,.16,x),(.128,.226,.147,.157,x),(.282,.217,.114,.14,x))
        for i in (-1,0,1):
            m.stem(foot,"RIM",(x+.121*i,.144,.158),(x+.194*i,.082,.568-abs(i)*.103),
                   .09,.021,5,"t")
        barrel(m,wing,["INDIGO","BRONZE","RIM","KING"],7,
               (-.602,.117,.206,1.421,s*.688),(-.153,.286,.476,1.441,s*.808),
               (.167,.257,.461,1.501,s*.853),(.248,.249,.425,1.517,s*.872),
               (.386,.168,.328,1.543,s*.817))
        for row in range(4):
            x=(.986+.128*row)*s
            h=1.576+.059*row
            tip=.532+row*.091
            z=.33-row*.13
            m.profile(wing,["RIM","TEALPLATE" if row%2 else "LACQUER","INDIGO"],5,
                      (tip,0,0,x,z-.149),(tip+.191,.111,.077,x-.015*s,z-.096),
                      (h-.176,.144,.103,x-.136*s,z),(h,.094,.097,.83*s,z-.085),caps="t")
    return m


if __name__=="__main__":
    export("rook.h",[clock(),vanes(),limbs()])
