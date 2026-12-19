"""Captain Clack, a teaching automaton made by the Brindlewick post guild.

The head is a mantle clock, the sparring gloves are old feather bolsters.
"""
from math import sin,cos,tau
from sculpt import Mesh,barrel,export


def chest():
    m=Mesh("captain")
    m.profile("POST",["NAVY","COPPER","OAK","GOLD_RIM","SHADE"],10,
              (.007,.707,.707),(.083,.684,.684),(.136,.385,.385),
              (.717,.205,.205),(.765,.245,.245),(.802,.24,.24),caps="t")
    # Brass spring between the foot and the swinging body.
    for i in range(3):
        y=.20+.118*i
        m.profile("POST",["COPPER","GOLD_RIM"],8,(y,.302,.302),(y+.038,.34,.34),
                  (y+.079,.283,.283))
    m.profile("BREAST",["OAK","WALNUT","GOLD_RIM","NAVY"],10,
              (.514,.292,.294),(.696,.54,.396), (1.318,.579,.388),
              (1.41,.51,.38),(1.57,.496,.356),caps="bt")
    barrel(m,"BREAST",["GOLD_RIM","NAVY","PEARL","SCARLET","PEARL","SCARLET"],14,
           (.245,.381,.385,1.027),(.371,.453,.453,1.027),(.424,.398,.398,1.027),
           (.441,.31,.31,1.027),(.466,.237,.237,1.027),(.491,.134,.134,1.027),
           (.508,.073,.073,1.027),caps="t")
    # Heart-shaped facial disk above the target.
    m.profile("FACE_PLATE",["INK_FEATHER","COPPER","OAK","NAVY"],10,
              (1.431,.317,.341),(1.546,.562,.439),(1.9,.714,.463),
              (2.189,.642,.377),(2.32,.502,.296,0,-.036),caps="bt")
    for s in (-1,1):
        x=s*.298
        m.profile("FACE_PLATE",["NAVY","OAK","COPPER"],5,
                  (1.862,.193,.168,.531*s,.06),(2.116,.23,.164,.569*s,.051),
                  (2.329,.106,.096,.737*s,.034),(2.452,0,0,.874*s,.092))
        barrel(m,"FACE_PLATE",["COPPER","PEARL","GOLD_RIM","SHADE"],10,
               (.262,.254,.254,1.909,x),(.387,.338,.327,1.909,x),
               (.466,.286,.287,1.909,x),(.489,.245,.245,1.909,x),
               (.502,.218,.218,1.909,x),caps="t")
        eye="EYE_A" if s<0 else "EYE_B"
        barrel(m,eye,["SUN_EYE","PUPIL"],10,
               (.512,.209,.217,1.909,x),(.55,.137,.151,1.909,.276*s),
               (.562,.11,.127,1.91,.27*s),caps="t")
        barrel(m,eye,"LUMEN",6,(.564,.051,.053,1.968,.274*s-.048),
               (.571,.047,.048,1.976,.274*s-.048),caps="t")
        # Long carved brows branch into forked feather tips.
        m.poly("FACE_PLATE","PEARL",(s*.037,2.013,.527),(s*.309,2.115,.489),
               (s*.721,2.262,.318),(s*.294,2.209,.452),(s*.008,2.109,.518),light=13)
        m.poly("FACE_PLATE","GOLD_RIM",(s*.039,2.123,.527),(s*.632,2.271,.341),
               (s*.515,2.145,.39),light=10)
        for i in range(3):
            m.poly("FACE_PLATE","COPPER",(.664*s,1.862-i*.083,.201),
                   (.492*s,1.752-i*.086,.281),(.737*s,1.572-i*.064,.102),light=10-i)
    barrel(m,"BEAK",["GOLD_RIM","HONEY"],4,
           (.42,.133,.15,1.762),(.537,.146,.127,1.726),(.77,0,0,1.644))
    # Officer's shako, two brass bands, enamel badge and the sky feather.
    m.profile("FACE_PLATE",["SHADE","NAVY","GOLD_RIM","NAVY","GOLD_RIM"],9,
              (2.173,.49,.437),(2.223,.586,.579),(2.258,.44,.387),
              (2.31,.446,.39),(2.478,.521,.455,0,-.041),(2.548,.471,.42,0,-.036),caps="t")
    barrel(m,"FACE_PLATE",["GOLD_RIM","JADE"],4,
           (.342,.14,.15,2.379),(.438,.11,.119,2.379),(.481,0,0,2.379))
    m.profile("CREST",["PLUME_RED","SCARLET","PLUME_RED","HONEY"],6,
              (2.399,.04,.04,-.106,-.198),(2.657,.138,.147,-.195,-.17),
              (2.749,.209,.142,-.381,-.152),(2.684,.12,.104,-.587,-.172),
              (2.569,0,0,-.763,-.24))
    return m


def wings():
    m=Mesh("captainWings")
    for s,suffix in ((-1,"A"),(1,"B")):
        wing="WING_"+suffix
        glove="MITT_"+suffix
        x=.87*s
        m.stem(wing,"WALNUT",(.372*s,1.297,0),(.876*s,1.325,0),.159,.173,7)
        for i in range(3):
            u=.671+.234*i
            m.profile(wing,["GOLD_RIM","NAVY","INK_FEATHER"],5,
                      (.61+i*.073,.02,.01,s*(u+.164),-.15),
                      (.712+i*.049,.142,.092,s*(u+.134),-.118),
                      (1.2,.197,.116,s*u,-.083),(1.416,.079,.079,s*(u-.148),.016),caps="t")
        for a in (0,.209):
            barrel(m,wing,["GOLD_RIM","NAVY"],7,
                   (.01+a,.149,.149,1.335,x),(.094+a,.168,.168,1.335,x),
                   (.25+a,.156,.156,1.335,x))
        barrel(m,glove,["PEARL","PLUME_RED","SCARLET","PLUME_RED"],8,
               (.339,.196,.179,1.335,x),(.408,.228,.232,1.335,x),
               (.543,.263,.266,1.335,x),(.711,.262,.24,1.335,x),(.825,.156,.136,1.335,x),caps="bt")
        for i in range(4):
            y=1.227+i*.069
            m.stem(glove,"PEARL",(x-.041,y,.828),(x+.045,y+.024,.829),.013,.013,3)
    return m


if __name__=="__main__":
    export("captain.h",[chest(),wings()])
