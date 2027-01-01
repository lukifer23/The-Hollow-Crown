"""Mechanical fittings for the Brass keeper. All coordinates are in its bind pose."""
from math import cos, sin, tau
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from sculpt import Mesh, barrel, export

# The keeper already has an axially symmetric housing. The new gears ride
# outside the fixed studs, leaving room for the moving crystal between them.
Y = 1.859
WHEEL, IRIS = "TENDRIL0", "TENDRIL1"


def polar(angle, radius, z):
    return (radius * cos(angle), Y + radius * sin(angle), z)


def rim(mesh, bone, count, levels, paints):
    loops = [[polar(tau * i / count, r, z) for i in range(count)] for r, z in levels]
    mesh.loft(bone, paints, loops)


def movement():
    m = Mesh("dfEscapement")
    rim(m, WHEEL, 32, [(.421, .493), (.434, .54), (.413, .56), (.361, .56), (.346, .543),
                       (.346, .512)], ["RIDGE", "AMBER", "BELLY", "CREST", "RIDGE"])
    for tooth in range(16):
        a = tau * tooth / 16
        edge = [polar(a + t, r, .517) for t, r in
                ((-.119, .419), (-.071, .482), (.071, .482), (.119, .419))]
        front = [(x, y, .542) for x, y, _ in edge]
        m.loft(WHEEL, "RIDGE", [edge, front], "b")
        m.poly(WHEEL, "AMBER", *front)
        m.poly(WHEEL, "ONYX", polar(a, .362, .562), polar(a - .041, .39, .562),
               polar(a, .413, .562), polar(a + .041, .39, .562))
    # The inset iris turns against the outer wheel. Each segment has two
    # sloping faces. Leave slits of blue visible between the blades.
    rim(m, "BODY", 24, [(.228, .545), (.231, .605), (.214, .62), (.194, .609)],
        ["ONYX", "CREST", "RIDGE"])
    for i in range(8):
        a = tau * i / 8
        tip = polar(a + .54, .093, .644)
        crown = polar(a + .34, .185, .638)
        left, right = polar(a, .212, .62), polar(a + .71, .212, .62)
        m.poly(IRIS, "RIDGE", left, crown, tip)
        m.poly(IRIS, "AMBER", crown, right, tip)
        m.poly(IRIS, "BELLY", left, right, crown)
    barrel(m, IRIS, "GLINT", 12, (.601, .127, .127, Y), (.654, .102, .102, Y),
           (.683, .054, .054, Y), caps="t")
    return m


def mask():
    m = Mesh("dfKeeperMask")
    # A recessed slit, a swept brow and concentric day wheels at the ears.
    barrel(m, "SKULL", ["RIDGE", "AMBER"], 12, (.307, .397, .105, 2.847),
           (.428, .385, .08, 2.841), (.465, .202, .039, 2.824))
    m.poly("SKULL", "CREST", (0, 2.787, .474), (.095, 2.848, .452),
           (0, 3.004, .425), (-.095, 2.848, .452))
    m.poly("SKULL", "ONYX", (0, 2.83, .474), (.037, 2.864, .463),
           (0, 2.942, .449), (-.037, 2.864, .463))
    m.profile("SKULL", ["RIDGE", "AMBER"], 10,
              (3.04, .454, .414), (3.062, .435, .397), (3.104, .416, .368))
    m.profile("BODY", ["ONYX", "AMBER", "RIDGE"], 10,
              (.966, .614, .474), (1.001, .605, .471), (1.048, .59, .45), (1.084, .55, .432))
    for j in (-1, 1):
        m.stem("SKULL", "AMBER", (.495*j, 2.73, .04), (.533*j, 2.734, .04),
               .154, .139, 10, caps="t")
        m.stem("SKULL", "RIDGE", (.529*j, 2.734, .04), (.554*j, 2.734, .04),
               .097, .091, 8, caps="t")
        m.stem("SKULL", "CREST", (.314*j, 2.8, .434), (.186*j, 2.448, .352),
               .048, .079, 5, caps="t")
        m.stem("SKULL", "RIDGE", (.33*j, 2.619, .32), (.151*j, 2.543, .407),
               .042, .049, 5)
        # Shield boss on the side, seven vents on the upper back.
        m.stem("BODY", "BELLY", (.656*j, 2.164, -.211), (.244*j, 1.53, -.415),
               .109, .063, 6)
        m.stem("BODY", "AMBER", (.234*j, 1.541, -.417), (.497*j, 1.736, -.367), .06, .041)
    for i in range(7):
        x = (i-3)*.106
        m.stem("BODY", "ONYX", (x*.81, 1.759, -.455), (x, 2.115, -.518),
               .043, .046, 5, caps="t")
    return m


def pauldrons():
    m = Mesh("dfKeeperGuards")
    for i, j in enumerate((-1, 1)):
        arm, hand, foot = f"SAIL{i}", f"TIP{i}", f"FOOT{i}"
        m.profile(arm, ["RIDGE", "AMBER", "RIDGE"], 8,
                  (1.977, .556, .565, .962*j, 0), (2.004, .631, .613, .965*j, 0),
                  (2.041, .641, .619, .969*j, 0), (2.074, .619, .6, .97*j, 0))
        # An inset diamond and a rivet centered on the curved pauldrons.
        barrel(m, arm, ["RIDGE", "AMBER"], 4, (.426, .243, .202, 2.306, .954*j),
               (.543, .184, .156, 2.286, .954*j), (.558, .121, .11, 2.285, .954*j))
        barrel(m, arm, "ONYX", 4, (.554, .081, .077, 2.285, .954*j),
               (.576, .059, .058, 2.285, .954*j))
        for k in range(-1, 2):
            x = j*.969 + .284*k
            z = .587 - .066*k*k
            barrel(m, arm, "CREST", 6, (z-.049, .041, .041, 2.088, x),
                   (z, .031, .031, 2.088, x), caps="t")
        m.profile(hand, ["BELLY", "RIDGE", "AMBER"], 8,
                  (.722, .432, .445, j*1.231, .418), (.746, .465, .472, j*1.232, .408),
                  (.82, .469, .481, j*1.224, .383), (.84, .458, .467, j*1.22, .37))
        m.profile(hand, ["ONYX", "AMBER"], 8,
                  (1.089, .479, .505, j*1.201, .283), (1.126, .504, .508, j*1.196, .264),
                  (1.165, .495, .506, j*1.194, .249))
        for k in (-1, 0, 1):
            x = j*1.201 + .214*k
            m.stem(hand, "HIDE", (x, .657, .566), (x, .519, .559),
                   .144, .138, 6, caps="t")
            m.stem(hand, "AMBER", (x, .657, .676), (x, .551, .674),
                   .05, .041, 5, caps="t")
        m.profile(foot, ["ONYX","AMBER"], 7,
                  (.201, .337, .363, j*.47, 0), (.237, .346, .367, j*.468, .015),
                  (.262, .331, .354, j*.465, .02))
    return m


if __name__ == "__main__":
    export("DFClockwork.inc", [movement(), mask(), pauldrons()])
