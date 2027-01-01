"""The post livery. The swallowtail is cloth. The satchel, letter, seal,
buckles and map roll travel as one load strapped to the shoulders.
"""
from organic import Mesh, export, curve, oval
from livery import post


def letterbag(close):
    m = Mesh("dfMailFine" if close else "dfMailRoad")
    post(m,close)
    cloth = {k for *corners,paint,_ in m.faces if paint in ("FABRIC","PIPING")
             for k in corners}
    # Keep the original livery and its two hem joints. Rebind just
    # the contents that the original artist packed against the cape.
    bound = {}
    for (x,y,z,joint),idx in m.verts.items():
        if joint=="CAPE" and idx not in cloth:
            joint = "DFMail"
        bound[x,y,z,joint] = idx
    assert len(bound)==len(m.verts)
    m.verts=bound
    assert {joint for *_,joint in bound} >= {"DFMail","CAPE","HEM_L","HEM_R"}
    for s in (-1,1):
        # A pair of keeper straps wraps over the shoulders. Follow the
        # chest around the neckline and tuck under the fixed scarf.
        curve(m,"RIBS","LEATHER",[(s*.184,1.23,.202),(s*.202,1.278,.154),
              (s*.21,1.298,.033),(s*.21,1.293,-.115),(s*.19,1.236,-.239)],
              [.018,.027,.031,.027,.025],6)
        loop=[(.172*s,1.272,-.196),(.191*s,1.217,-.304),(.191*s,1.148,-.381),
              (.198*s,1.063,-.413),(.218*s,.951,-.428),(.224*s,.816,-.458),
              (.189*s,.756,-.449)]
        curve(m,"DFMail","LEATHER",loop,[.027]*len(loop),7 if close else 5)
        oval(m,"DFMail","GILT",(.203*s,1.043,-.44),(.027,.029,.013),8,4)
        # Stitch the corner tabs to the bottom of the letter pocket.
        m.stem("DFMail","GILT",(.221*s,.87,-.424),(.221*s,.87,-.476),.021,.022,6,"t")
    return m


if __name__=="__main__":
    export("DFPost.inc",[letterbag(True),letterbag(False)])
