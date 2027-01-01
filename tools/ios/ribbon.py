"""The traveler's Knot. One combed crown, three waves and a split silk tie."""
from math import cos, sin, tau
from organic import Mesh, cross, export, sub, unit
from plaits import CROWN, FieldCut, fringe, forelock, nape, sweep, stroke


def wave(m, joint, sections, sides, color="HAIR"):
    # Transport a common axis around the bend over the knot. A fresh
    # cross product with a fixed up vector would flip halfway down.
    side = (1, 0, 0)
    rows = []
    for i, (x,y,z,w,d) in enumerate(sections):
        tangent = unit(sub(sections[min(i+1,len(sections)-1)][:3], sections[max(i-1,0)][:3]))
        normal = unit(cross(tangent, side))
        side = cross(normal, tangent)
        row = [tuple(a + w*s*cos(k*tau/sides) + d*n*sin(k*tau/sides)
                     for a,s,n in zip((x,y,z),side,normal)) for k in range(sides)]
        rows.append(row)
    for i,(a,b) in enumerate(zip(rows,rows[1:])):
        for k in range(sides):
            paint = color
            if color == "HAIR" and i in (2,3) and k == sides*3//4:
                paint = "HAIRLIGHT"
            # Fall into shade under the arch and narrow the band of
            # reflected light as it turns down past the collar.
            light = 8-round(3*sin((k-.5)*tau/sides)) - 2*(i>=len(rows)-3)
            m.poly(joint,paint,a[k-1],a[k],b[k],b[k-1],light=light)
    if color=="TRIM":
        m.poly(joint,"BRASS",*rows[-1],light=10)


def knot(build):
    m = build("dfKnot")
    fringe(m)
    forelock(m)
    nape(m)
    sweep(m,True)
    near = build is Mesh
    m.stem(CROWN,"HAIR",(-.022,1.81,-.117),(.042,1.87,-.289),.162,.089,10)
    m.stem(CROWN,"BRASS",(.026,1.854,-.241),(.043,1.884,-.318),.123,.108,10,"t")
    m.stem(CROWN,"TRIM",(.032,1.866,-.267),(.039,1.879,-.296),.126,.119,10)
    # The central wave falls longest. The smaller waves cross toward
    # the spine, turn out and finish at unequal heights on either side.
    wave(m,"PLUME",[
        (.043,1.884,-.292,.080,.080),
        (.058,1.937,-.374,.105,.098),
        (.075,1.958,-.459,.118,.096),
        (.054,1.912,-.536,.112,.091),
        (.014,1.825,-.554,.104,.088),
        (.010,1.707,-.522,.087,.075),
        (.048,1.580,-.489,.063,.061),
        (.031,1.451,-.491,.041,.036),
        (-.032,1.347,-.539,0,0)
    ],10 if near else 6)
    wave(m,"DFLockLeft",[
        (.043,1.884,-.292,.077,.071),
        (-.019,1.910,-.370,.091,.072),
        (-.067,1.875,-.466,.078,.081),
        (-.096,1.793,-.481,.073,.073),
        (-.083,1.700,-.451,.070,.062),
        (-.055,1.588,-.436,.052,.043),
        (-.083,1.495,-.444,.028,.025),
        (-.145,1.441,-.470,0,0)
    ],8 if near else 5)
    wave(m,"DFLockRight",[
        (.043,1.884,-.292,.077,.071),
        (.128,1.908,-.380,.085,.085),
        (.160,1.859,-.471,.082,.079),
        (.142,1.771,-.494,.081,.074),
        (.106,1.695,-.482,.062,.053),
        (.122,1.585,-.455,.039,.039),
        (.180,1.479,-.467,0,0)
    ],8 if near else 5)
    if near:
        # A finer lock turning over the crown, and a curl on the underside.
        wave(m,"PLUME",[(.078,1.912,-.34,.060,.047),(.054,1.993,-.413,.069,.068),
                         (-.026,1.974,-.504,.057,.055),(-.054,1.905,-.572,.032,.036),
                         (-.018,1.768,-.650,0,0)],6)
        wave(m,"DFLockRight",[(.149,1.814,-.471,.055,.051),(.202,1.744,-.462,.041,.039),
                              (.185,1.663,-.419,.029,.031),(.153,1.565,-.395,0,0)],6)
    # Shadow along the part and reflected light on each outer curve.
    # The Metal groomer lays these brush strokes into the hair itself.
    for joint,x,y,z,s in (("PLUME",.032,1.823,-.642,-1),
                          ("DFLockLeft",-.138,1.796,-.541,-1),
                          ("DFLockRight",.187,1.822,-.548,1)):
        stroke(m,"HAIRLIGHT",(x+.02*s,y+.086,z+.051,0),(x,y,z,.019),
               (x-.024*s,y-.093,z+.035,0),joint=joint)
        stroke(m,"BROW",(x-.056*s,y+.04,z+.022,0),(x-.074*s,y-.100,z+.047,.012),
               (x-.032*s,y-.190,z+.102,.008),(x-.049*s,y-.267,z+.162,0),joint=joint)
    # A pair of folded, pointed tails. Keep their roots under the gold
    # binding. The trim takes the traveler's own thread colour.
    for s,joint in ((-1,"DFRibbonLeft"),(1,"DFRibbonRight")):
        x = .038
        wave(m,joint,[(x+.089*s,1.870,-.290,.026,.019),
                      (x+.164*s,1.837,-.305,.047,.022),
                      (x+.219*s,1.785,-.36,.047,.018),
                      (x+.232*s,1.724,-.406,.04,.013),
                      (x+.215*s,1.655,-.390,.036,.012),
                      (x+.246*s,1.586+.020*s,-.410,.026,.01)],6 if near else 4,"TRIM")
    assert len(m.verts) <= 1024 and len(m.faces) <= 4096
    return m


if __name__ == "__main__":
    export("DFRibbon.inc",[knot(Mesh),knot(FieldCut)])
