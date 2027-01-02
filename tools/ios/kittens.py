"""Tibb's six guests. Fur markings share the animated surface."""
from math import cos, sin, tau

from organic import Mesh, bright_eye, coat, curve, export, oval, plume


def mesh(name, close):
    return Mesh("dfKit" + name + ("" if close else "Small"))


def back(close):
    m = mesh("Coat", close)

    def bands(row, h):
        if h > (.11 if row == 4 else .42) and row in (3, 5, 7):
            return "KStripe"
        if h < -.55 or (h < .24 and row >= 9):
            return "KApron"
        return "KCoat" if h > 0 else "KFlank"

    coat(m, [("KHip", -.695, 0, .119, .135), ("KHip", -.611, .022, .286, .266),
             ("KHip", -.46, .026, .354, .36), ("KHip", -.331, .029, .347, .375),
             ("KBack", -.18, .016, .316, .361), ("KBack", -.074, .018, .301, .353),
             ("KBack", .04, .012, .309, .342), ("KChest", .167, 0, .327, .366),
             ("KChest", .318, .018, .361, .393), ("KChest", .457, .057, .332, .379),
             ("KChest", .571, .083, .283, .288), ("KChest", .628, .118, .153, .201)],
         12 if close else 8, bands)
    # A soft ruff under the jaw follows the shoulders.
    m.profile("KNeck", ["KApron", "KApron", "KCoat"], 10 if close else 7,
              (-.18, .16, .203), (.024, .339, .325), (.66, .305, .28), (1.08, .23, .2))
    if close:
        for i in range(-2, 3):
            plume(m, "KNeck", "KBib" if i % 2 else "KApron",
                  (.114*i, .72, .22-.041*abs(i)), (.135*i, .37, .286-.037*abs(i)),
                  (.155*i, .016+.09*abs(i), .297-.049*abs(i)), .097, .046)
    # Continuous rings on the changing tangent, including the curled tip.
    n = 8 if close else 5
    last = None
    for i, r in enumerate((.103, .116, .112, .108, .097, .092, .072, .031)):
        ring = [(r*sin(tau*j/n), 0, r*cos(tau*j/n)) for j in range(n)]
        joint = f"KTip{i}"
        if i:
            ink = ["KCoat", "KStripe", "KCoat", "KStripe", "KCoat", "KStripe", "KSock"][i-1]
            for j in range(n):
                m.poly((prev, prev, joint, joint), ink, last[j-1], last[j], ring[j], ring[j-1],
                       light=11 if cos(tau*(j-.5)/n) > 0 else 7)
        last, prev = ring, joint
    m.poly(joint, "KSock", *last)
    return m


def face(close):
    m = mesh("Face", close)
    head = "KHead"
    m.profile(head, ["KBib", "KApron", "KFlank", "KCoat", "KCoat", "KCoat", "KCoat"],
              16 if close else 10, (-.39, .143, .146, 0, .119), (-.32, .338, .308, 0, .06),
              (-.205, .482, .411, 0, .015), (-.057, .522, .45), (.123, .486, .424, 0, -.014),
              (.284, .408, .336, 0, -.039), (.383, .269, .24, 0, -.063),
              (.436, .101, .138, 0, -.069), caps="bt")
    for s in (-1, 1):
        ear = "KEarL" if s < 0 else "KEarR"
        m.profile(ear, ["KCoat", "KStripe", "KCoat"], 9 if close else 6,
                  (.141, .224, .183, .282*s, -.046), (.324, .19, .154, .337*s, -.032),
                  (.537, .108, .086, .404*s, -.057), (.72, .018, .029, .463*s, -.112), caps="t")
        m.poly(ear, "KBlush", (.223*s, .316, .127), (.406*s, .248, .176),
               (.482*s, .339, .093), (.45*s, .626, -.009), light=10)
        plume(m, head, "KFlank", (.342*s, -.016, -.095), (.427*s, -.077, -.018),
              (.601*s, -.166, .046), .117, .147)
        if close:
            plume(m, ear, "KBib", (.288*s, .265, .128), (.33*s, .319, .141),
                  (.36*s, .438, .113), .067, .029)
            plume(m, head, "KApron", (.304*s, -.073, -.09), (.419*s, -.169, .042),
                  (.55*s, -.273, .07), .096, .113)
        # The cheek is part of the face, not the eyelid.
        oval(m, head, "KBib", (.099*s, -.179, .393), (.157, .118, .125),
             10 if close else 6, 5 if close else 3)
        curve(m, head, "KInk", [(0, -.166, .517), (.05*s, -.222, .514),
              (.106*s, -.205, .522)], [.012, .012, 0], 4)
        bright_eye(m, "KLids", s, (.212, 0, .395), (.125, .14), .464, "KIris", "KHoney",
                   14 if close else 8, "KInk", "KSpark")
        curve(m, head, "KLash", [(.101*s, -.014, .448), (.193*s, .018, .447),
              (.267*s, .014, .421), (.336*s, -.032, .372)], [.006, .021, .023, .006], 4)
        for j in range(3 if close else 2):
            y = -.141-.044*j
            curve(m, head, "KWhisker", [(.157*s, y, .486), (.41*s, y+.042-.027*j, .461),
                  ((.718-.056*j)*s, y+.018-.077*j, .396)], [.009, .008, .002], 4 if close else 3)
    for j in (-1, 0, 1):
        curve(m, head, "KStripe", [(.209*j, .368-.039*abs(j), .105), (.156*j, .313, .273),
              (.116*j, .207, .355), (.087*j, .102+.07*abs(j), .414)], [.062, .066, .043, 0], 5)
    m.poly(head, "KRose", (-.068, -.11, .526), (0, -.183, .537), (.068, -.11, .526),
           (0, -.095, .493), light=11)
    return m


def legs(close):
    m = mesh("Feet", close)
    n = 8 if close else 5
    for i in range(4):
        front = i < 2
        # Joint origins are the low ends. The moving wrist or hock
        # stays wider than both cuffs throughout flexion.
        r = .155 if front else .21
        m.profile(f"KUpper{i}", ["KFlank", "KCoat", "KCoat"], n,
                  (-.14, .105, .127), (.27, r*.92, r), (.81, r, r*1.09),
                  (1.28, r*.68, r*.72), caps="bt")
        m.profile(f"KLower{i}", ["KSock" if front else "KCoat", "KFlank", "KCoat"], n,
                  (-.067, .081, .082), (.364, .091, .108), (.861, .117, .124),
                  (1.175, .119, .113), caps="bt")
        if not front:
            m.profile(f"KHock{i}", ["KSock", "KFlank"], n, (-.156, .089, .096),
                      (.473, .081, .091), (1.247, .087, .109), caps="bt")
        foot = f"KPad{i}"
        m.profile(foot, ["KInk", "KSock", "KSock"], n,
                  (0, .083, .103, 0, .042), (.039, .117, .165, 0, .049),
                  (.119, .114, .131, 0, .038), (.19, .065, .071), caps="bt")
        if close:
            for j in (-1, 0, 1):
                oval(m, foot, "KSock", (j*.069, .068, .154-.029*abs(j)), (.057, .061, .068), 6, 3)
    return m


if __name__ == "__main__":
    export("DFKittens.inc", [build(close) for close in (True, False) for build in (back, face, legs)])
