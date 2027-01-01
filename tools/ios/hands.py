"""Close-view hands. Dimensions in mm, independent of the tool's world pose.

A single row can follow the joint halfway around a knuckle. Indexing
the row once on both sides keeps a closed outline through the bend.
"""
from math import cos, sin, tau, dist
from pathlib import Path
from tempfile import NamedTemporaryFile
from organic import along, cross, sub, unit


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)


class Hand:
    def __init__(self, name):
        self.name, self.points, self.faces = name, [], []

    def point(self, v, normal, bone, paint, tone=1):
        xyz = tuple(round(a*8.192) for a in v)
        n = tuple(round(a*127) for a in unit(normal))
        self.points.append((*xyz, *n, bone, paint, round(tone*128)))
        return len(self.points)-1

    def tri(self, a, b, c):
        p, q, r = [self.points[i][:3] for i in (a, b, c)]
        if not any(cross(sub(q, p), sub(r, p))):
            raise ValueError(f"Collapsed {self.name} face at {p}")
        self.faces.append((a, b, c))

    def loft(self, rows, caps=True):
        """Rings of positions with a common material, joint and soft shadow.
        Split the paint across seams but retain the same position and normal.
        """
        sides = len(rows[0][0])
        ends = []
        before = []
        for j, (loop, bone, paint, tone) in enumerate(rows):
            prev = rows[max(j-1, 0)][0]
            after = rows[min(j+1, len(rows)-1)][0]
            mid = tuple(sum(x)/sides for x in zip(*loop))
            here = []
            for i, v in enumerate(loop):
                tangent = sub(loop[(i+1) % sides], loop[i-1])
                normal = cross(tangent, sub(after[i], prev[i]))
                if dot(normal, sub(v, mid)) < 0:
                    normal = sub((0, 0, 0), normal)
                here.append(self.point(v, normal, bone, paint, tone))
            if before:
                if paint != rows[j-1][2]:
                    # Give the new band a crisp edge on the previous ring.
                    start = len(self.points)
                    self.points.extend((*self.points[k][:-2], paint, self.points[k][-1])
                                       for k in before)
                    before = range(start, start+sides)
                for i in range(sides):
                    self.tri(before[i-1], before[i], here[i])
                    self.tri(before[i-1], here[i], here[i-1])
            if caps and j in (0, len(rows)-1):
                ends.append(here)
            before = here
        for end in ends:
            for i in range(2, sides):
                self.tri(end[0], end[i-1], end[i])

    def tube(self, axis, path, n=8):
        """Sweep a rounded digit, keeping the transverse axis across the nail."""
        rows = []
        for j, (v, width, depth, joint, paint, tone) in enumerate(path):
            advance = sub(path[min(j+1, len(path)-1)][0], path[max(j-1, 0)][0])
            out = unit(cross(axis, advance))
            side = unit(cross(advance, out))
            rows.append(oval(v, side, out, width, depth, joint, paint, tone, n))
        self.loft(rows)

    def nail(self, v, out, across, width, length, joint, paint="NAIL"):
        # A low domed oval sunk into the pad at the sides.
        normal = unit(out)
        up = unit(cross(normal, across))
        across = cross(up, normal)
        top = self.point(along(v, normal, 1.5), normal, joint, paint)
        edge = []
        for i in range(8):
            a = i*tau/8
            d = along(tuple(t*cos(a) for t in across), up, sin(a))
            pt = along(along(v, across, width*cos(a)), up, length*sin(a))
            edge.append(self.point(along(pt, normal, -1.3), along(normal, d, .24),
                                   joint, paint, .96))
        for i in range(8):
            self.tri(edge[i-1], edge[i], top)

    def thenar(self, center):
        # Blend the base of the thumb into the broad heel, preserving
        # the harder crease where the first knuckle crosses the grip.
        for i, point in enumerate(self.points):
            if point[6] != "FIST" or point[7] != "SKIN":
                continue
            x, y, z = sub(tuple(a/8.192 for a in point[:3]), center)
            amt = min(1, max(0, (39-z)/25), max(0, (x+38)/24))
            if not amt or abs(x)+abs(y)+abs(z)<1:
                continue
            direction = unit((x, .88*y, z*.83))
            merged = unit(tuple((1-amt)*v+amt*d*127 for v, d in zip(point[3:6], direction)))
            self.points[i] = (*point[:3], *(round(127*a) for a in merged), *point[6:])

    def contact(self, probes):
        # Fixed hands can keep soft contact shade on the pads. A sample
        # is a center and radius along a neighbouring knuckle. Limit its
        # reach to one finger and fade it away on the far side.
        for i, point in enumerate(self.points):
            if point[-2] != "SKIN":
                continue
            v = tuple(a/8.192 for a in point[:3])
            n = tuple(a/127 for a in point[3:6])
            if v[0] > 0 and v[2] < -24:  # no knuckle shadow across the heel
                continue
            shade = 0
            for center, r in probes:
                d = dist(v, center)
                if 0 < d < r+20:
                    facing = max(0, dot(n, sub(center, v))/d)
                    shade = max(shade, facing*min(1, (r+20-d)/21))
            self.points[i] = (*point[:-1], round(point[-1]*(1-.28*shade)))

    def write(self, out):
        if len(self.points) > 1024 or len(self.faces) > 1800:
            raise ValueError(f"Excessive detail on {self.name}")
        print(f"static const HandPoint {self.name}Points[] = {{", file=out)
        for p in self.points:
            print("    {" + ",".join(map(str, p)) + "},", file=out)
        print(f"}};\nstatic const uint16_t {self.name}Faces[] = {{", file=out)
        for i in range(0, len(self.faces), 6):
            print("    " + ",".join(str(k) for f in self.faces[i:i+6] for k in f) + ",", file=out)
        print(f"}};\nstatic const HandMesh {self.name} = HAND_MESH({self.name});", file=out)
        print(f"{self.name}: {len(self.points)} points, {len(self.faces)} triangles")


def oval(center, u, v, width, depth, joint="FIST", paint="SKIN", tone=1., n=12):
    return ([along(along(center, u, width*cos(i*tau/n)), v, depth*sin(i*tau/n))
             for i in range(n)], joint, paint, tone)


def fist(name, radius, front):
    """Grip in a local Y frame. The large bell needs a wider, less closed fist."""
    m = Hand(name)
    r, d = radius, front
    probes = []
    m.loft([oval((x, y, z), X, Y, width, height, tone=shade)
            for x, y, z, width, height, shade in (
                (r*.64+18, -12, -d-68, 36, 36, .84),
                (r*.70+19, -12, -d-43, 47, 51, .97),
                (r*.93+22, -9, -d-20, 43, 65, .98),
                (r+32, -7, -d+4, 38, 73, .98),
                (r+31, -5, 8, 33, 75, 1),
                (r*.9+24, -2, d*.8, 30, 74, 1.015),
                (r*.64+16, 0, d+14, 21, 64, .94),
                (r*.52+12, 3, d+22, 14, 52, .89))])
    # Stagger the knuckles. Let the little finger settle closer to the
    # palm, and tuck the pads of the larger fingers under the thumb.
    for i, (y, h) in enumerate(((53, 18), (16, 18.5), (-20, 17.7), (-52, 15))):
        path = []
        for angle, width, pad, shade in (
                (.42, 1, 1.24, .90), (.85, 1.08, 1.19, 1),
                (1.22, 1.02, 1.04, 1.02), (1.63, .99, .99, 1.02),
                (2.0, .97, .94, .94), (2.28, 1.035, 1.03, 1.01),
                (2.60, .95, .90, 1.02), (2.95, .90, .82, .89),
                (3.27, .93, .91, 1.03), (3.58, .88, .83, .94),
                (3.8, .74, .72, .89), (3.93, .39, .4, .83)):
            a = angle - max(0, angle-1.45)*(.009*(d-35)+.021*i*i)
            pt = ((r+h*.86)*cos(a), y+(.48-i*.35)*3*sin(a)-2*cos(a),
                  (d+h*.86)*sin(a))
            probes.append((pt, h*pad))
            path.append((pt, h*width, h*pad, "FIST", "SKIN", shade))
        m.tube(Y, path)
    # The thumb starts at the fleshy heel of the palm and crosses the
    # ends of the curled digits, rather than running into the spindle.
    thumb = [(v, w, h, "FIST", "SKIN", tone) for v, w, h, tone in (
        ((r+21, -20, -d-21), 23, 21, .96),
        ((r+14, -6, -d-29), 32, 29, .97),
        ((r*.61, 17, -d-25), 32, 26, 1.01),
        ((1, 39, -d-22), 26, 23, 1.04),
        ((-r*.58, 46, -d-16), 22, 21, .97),
        ((-r, 43, -d-9), 21, 21, .91),
        ((-r-15, 38, -d+1), 22, 21, 1.04),
        ((-r-29, 32, -d+14), 21, 20, .99),
        ((-r-37, 28, -d+28), 18, 17, .96),
        ((-r-39, 26, -d+35), 10, 10, .89))]
    m.tube(Y, thumb, 10)
    m.thenar((r+10, -10, -d-10))
    m.nail((-r-47.5, 32, -d+10), (-.79, .13, -.61), Y, 11.7, 15.8, "FIST")
    probes.extend((v, w) for v, w, *_ in thumb)
    probes.extend(((0, y, 0), d) for y in range(-72, 80, 16))
    m.contact(probes)
    return m

def cuff():
    m = Hand("turnedCuff")
    rows = []
    for z, r, paint, value in (
            (-480, 120, "CLOTH", .79), (-409, 124, "CLOTH", 1),
            (-370, 114, "CLOTH", .85), (-358, 116, "CLOTH", 1.02),
            (-337, 103, "CLOTH", .77), (-334, 109, "CORD", .9),
            (-327, 111, "LINING", 1), (-316, 110, "TRIM", 1.06),
            (-308, 105, "METAL", .84), (-288, 104, "LINING", 1.02),
            (-167, 81, "LINING", 1), (-146, 76, "LINING", .92),
            (-142, 80, "METAL", .87), (-137, 81, "PIPING", 1.12),
            (-125, 79, "PIPING", 1.05), (-121, 75, "TRIM", .94),
            (-116, 73, "CORD", .72), (-88, 65, "CORD", 1),
            (-83, 66, "LINING", .95), (-74, 63, "CORD", 1),
            (-62, 60, "CORD", .86), (-46, 58, "CORD", 1),
            (-43, 59, "LINING", 1), (-28, 57, "LINING", .94),
            (-25, 58, "WRIST", .79), (-16, 56, "LINING", .95),
            (-13, 58, "CORD", 1), (-8, 58, "TRIM", 1.025),
            (-4, 56, "CORD", .96), (1, 48, "CORD", .75),
            (9, 34, "SKIN", .82), (27, 19, "SKIN", .87)):
        ring, *info = oval((0, 0, z), X, Y, r, .91*r, "SLEEVE", paint, value, 16)
        if z < -336:  # gathered cloth above the elbow
            for k, (x, y, depth) in enumerate(ring):
                fold = sin(5*k*tau/16 + z*.014)
                ring[k] = x*(1+.045*fold), y*(1+.06*fold), depth+4*fold
        rows.append((ring, *info))
    m.loft(rows)

    # Keep the rising sun of the original cuff. The enamel stones sit
    # in the valleys between tooled petals, on the taper of the bracer.
    for j in range(5):
        a = tau*(j+.25)/9

        def stud(angle, z, height, paint, tone=1):
            r = 81-(z+167)*23/121+height
            at = a+angle
            return m.point((r*cos(at), .91*r*sin(at), z), (cos(at), sin(at), .19),
                           "SLEEVE", paint, tone)

        def kite(z, w, h, raise_by, paint):
            middle = stud(0, z, raise_by+3, paint, 1.15)
            rim = [stud(off, z+dz, raise_by, paint, tone)
                   for off, dz, tone in ((0, -h, .92), (w, 0, .8),
                                         (0, h*1.27, 1.03), (-w, 0, 1.05))]
            for k in range(4):
                m.tri(rim[k-1], rim[k], middle)
        kite(-235, .321, 67, 3, "METAL")
        kite(-235, .186, 58, 6, "PIPING")
        kite(-235, .137, 42, 9, "TRIM")
        kite(-242, .090, 16, 12, "EMBER")
    return m

def tab():
    """Split-finger draw. The leather pads close on opposite sides of the nock."""
    m = Hand("stringTab")
    m.loft([oval((x, y, z), X, Y, w, h, tone=t)
            for x, y, z, w, h, t in (
                (42, -13, -111, 43, 40, .78), (50, -15, -83, 54, 56, .97),
                (67, -17, -49, 49, 70, 1), (74, -14, -12, 40, 78, .99),
                (71, -12, 19, 35, 78, 1.03), (61, -13, 38, 26, 71, .99),
                (57, -1, 47, 18, 52, .93))])
    m.tube(Y, [(p, w, d, "FIST", "SKIN", t) for p, w, d, t in (
        ((81, -13, -49), 32, 29, .93), ((65, 1, -58), 35, 28, 1),
        ((44, 26, -52), 28, 26, 1.03), ((29, 40, -45), 25, 22, .95),
        ((14, 54, -31), 23, 22, 1), ((9, 61, -23), 20, 18, .98),
        ((6, 64, -16), 12, 10, .91))])
    m.thenar((63, -5, -36))
    m.nail((4, 52, -48), (-.63, .25, -.73), (.4, .9, 0), 10, 13, "FIST")
    for i, (x, y, r) in enumerate(((0, 46, 21), (0, -9, 20), (13, -44, 17), (27, -74, 14))):
        root, half, end = (f"{k}+{i}" for k in ("FINGER", "CURL", "PAD"))
        a, b, c = (f"{k}+{i}" for k in ("KNUCKLE", "MIDDLE", "CREASE"))
        cover = i < 2
        path = [
            ((74, y, 8), r*1.23, r*1.11, "FIST", "SKIN", .96),
            ((62, y, 27), r*1.19, r*1.19, a, "SKIN", 1.04),
            ((48+x*.32, y, 38), r*1.04, r*1.08, root, "SKIN", 1.02),
            ((24+x*.66, y, 45), r*.95, r, root, "SKIN", .99),
            ((x-2, y, 45), r*.94, r*.95, root, "SKIN", .93),
            ((x-17, y, 39), r*1.02, r*1.01, b, "SKIN", 1.02),
            ((x-25, y, 30), r, r, half, "SKIN", .94),
            ((x-29, y, 23), r*1.05, r*1.07, half, "WRIST" if cover else "SKIN", 1),
            ((x-33, y, 15), r*1.05, r, half, "WRIST" if cover else "SKIN", 1.02),
            ((x-34, y, 10), r*1.08, r*1.05, c, "TRIM" if cover else "SKIN", .98),
            ((x-34, y, 6), r*.98, r*.98, end, "CORD" if cover else "SKIN", .95),
            ((x-31, y, -9), r*.94, r*.94, end, "CORD" if cover else "SKIN", 1),
            ((x-26, y, -18), r*.75, r*.76, end, "WRIST" if cover else "SKIN", .94),
            ((x-22, y, -23), r*.38, r*.4, end, "WRIST" if cover else "SKIN", .95)]
        m.tube(Y, path)
        if not cover:
            m.nail((x-32-r*.85, y, -10), (-.945, 0, -.33), Y, .52*r, .65*r, end)
    return m


def caster():
    """Spread from the metacarpals, with a ring on the fourth digit."""
    m = Hand("spellHand")
    m.loft([oval((x, y, z), X, Z, w, h, tone=t)
            for x, y, z, w, h, t in (
                (-4, -36, 2, 48, 40, .77), (-4, -12, 1, 56, 43, .92),
                (-2, 14, 2, 64, 43, 1), (3, 47, 2, 77, 40, 1.01),
                (2, 65, 1, 79, 33, .99), (1, 86, 0, 76, 26, .97),
                (6, 101, 1, 60, 17, .91))])
    m.tube(Z, [(v, w, d, j, "SKIN", t) for v, w, d, j, t in (
        ((39, 14, 11), 19, 25, "FIST", .86),
        ((56, 33, 14), 30, 31, "FIST", 1), ((78, 57, 19), 24, 25, "THENAR", 1.02),
        ((95, 70, 25), 22, 22, "THUMB", .94),
        ((107, 78, 29), 21, 22, "THUMB", 1.02),
        ((121, 86, 35), 20, 19, "THUMB", 1),
        ((129, 91, 41), 15, 14, "THUMB", .98),
        ((133, 93, 44), 8, 9, "THUMB", .92))])
    m.nail((125, 90, 18), (.38, .28, -.88), (-.47, .88, 0), 10, 13, "THUMB")
    for i, (x, length, r) in enumerate(((55, 104, 19), (17, 119, 19), (-22, 108, 18), (-57, 85, 15.8))):
        root, half, end = (f"{k}+{i}" for k in ("FINGER", "CURL", "PAD"))
        a, b, c = (f"{k}+{i}" for k in ("KNUCKLE", "MIDDLE", "CREASE"))
        m.tube(X, [((x, 92+length*u, z), r*w, r*d, joint, "SKIN", shade)
                   for u, z, w, d, joint, shade in (
            (-.20, 1, 1.06, 1.22, "FIST", .94),
            (0, 0, 1.085, 1.16, a, 1.015), (.14, 0, .99, 1, root, .985),
            (.37, 1, .91, .90, root, .985), (.48, 2, .91, .92, root, .95),
            (.54, 3, .96, .96, b, 1.025), (.62, 4, .865, .87, half, .98),
            (.727, 5, .82, .81, half, .98), (.79, 6, .85, .85, c, 1),
            (.88, 8, .81, .775, end, 1), (.95, 10, .696, .63, end, .97),
            (1, 11, .37, .32, end, .89))])
        m.nail((x, 92+.883*length, 8-r*.764), (0, .18, -.98), X, .54*r, .59*r, end)
        if i == 2:
            m.loft([oval((x, y, 0), X, Z, r*w, r*w, root, paint, tone, 10)
                    for y, w, paint, tone in ((103, .98, "TRIM", .83), (105, 1.12, "TRIM", 1.05),
                                               (115, 1.09, "PIPING", 1), (117, .96, "TRIM", .84))])
            m.nail((x, 110, -20), (0, 0, -1), X, 8, 8, root, "EMBER")
    return m

if __name__ == "__main__":
    target = Path("build/DFHands.inc")
    target.parent.mkdir(exist_ok=True)
    with NamedTemporaryFile("w", dir=target.parent, delete=False) as out:
        print("// Generated by tools/ios/hands.py", file=out)
        for model in (fist("hiltHand", 35, 35), fist("uprightGrip", 42, 41),
                      fist("panGrip", 50, 42), fist("bellGrip", 61, 61),
                      tab(), caster(), cuff()):
            model.write(out)
    Path(out.name).replace(target)
