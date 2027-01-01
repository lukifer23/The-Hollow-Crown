"""Small curved surfaces shared by the iOS figure sculptors."""
from math import cos, sin, pi, tau
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from sculpt import Mesh, barrel, cross, export, sub, unit


def along(p, direction, distance):
    return tuple(x + d * distance for x, d in zip(p, direction))


def oval(m, bone, color, center, radii, n=9, steps=5, tilt=0):
    """Closed ellipsoid, with the long axis allowed to tilt in the side view."""
    x, y, z = center
    w, h, d = radii
    rings = []
    for row in range(steps + 1):
        a = pi * (row / steps - .5)
        t = h * sin(a)
        ring = []
        for i in range(n):
            u, v = w * cos(a) * sin(tau*i/n), d * cos(a) * cos(tau*i/n)
            ring.append((x + u, y + t*cos(tilt) - v*sin(tilt), z + v*cos(tilt) + t*sin(tilt)))
        rings.append(ring)
    m.loft(bone, color, rings)


def plume(m, bone, color, root, middle, tip, width, depth, face=(0,0,1), n=5):
    """Swept tapered tuft. Pick face along the outside of the coat."""
    forward = unit(sub(tip, root))
    side = unit(cross(forward, face))
    up = cross(side, forward)
    def ring(p, k):
        return [along(along(p, side, width*k*sin(tau*i/n)), up, depth*k*cos(tau*i/n))
                for i in range(n)]
    m.loft(bone, color, [ring(root, .58), ring(middle, 1), [tip]*n], "b")


def bright_eye(m, bone, side, center, size, turn, iris, gleam, n=14, dark="ONYX", shine="GLINT"):
    """A shallow convex cornea. Shade the iris under the top lid and
    keep the reflections on the same side of both eyes. The lid joint
    closes every layer together, including the lashes and catchlights.
    """
    x, y, z = center
    w, h = size
    def point(u, v, d):
        return (side*x+w*(cos(turn)*u+side*sin(turn)*d), y+h*v,
                z+w*(cos(turn)*d-side*sin(turn)*u))

    def ring(u, v, r, d, count=n):
        return [point(u+r*cos(tau*i/count), v+r*sin(tau*i/count), d) for i in range(count)]

    socket = ring(0, 0, 1.07, -.05)
    edge = ring(0, -.015, .93, .19)
    inner = ring(0, -.052, .82, .23)
    pupil = ring(0, .08, .60, .315)
    m.loft(bone, dark, [socket, edge, inner])
    for i in range(n):
        low = sin(tau*(i-.5)/n)
        color = gleam if low < -.65 else iris
        m.poly(bone, color, inner[i-1], inner[i], pupil[i], pupil[i-1],
               light=12 if low < 0 else 6)
    m.poly(bone, dark, *pupil, light=7)
    m.poly(bone, shine, *ring(-.26,.43,.226,.345,9), light=14)
    m.poly(bone, shine, *ring(.294,-.31,.098,.347,6), light=13)


def curve(m, bone, paint, points, widths, n=5):
    """A tube with shared rings. A zero radius at the last knot makes a point."""
    rings = []
    side = (1, 0, 0)
    for i, (p, r) in enumerate(zip(points, widths)):
        forward = unit(sub(points[min(i+1,len(points)-1)], points[max(0,i-1)]))
        if i == 0 and abs(forward[0]) > .85:
            side = (0, 1, 0)
        up = unit(cross(forward, side))
        side = cross(up, forward)
        rings.append([along(along(p, side, r*cos(tau*k/n)), up, r*sin(tau*k/n)) for k in range(n)])
    m.loft(bone, paint, rings)


def coat(m, rows, n, paint):
    """Cross-sections along the spine with a joint on each ring."""
    rings = [[(w*cos(tau*i/n), y+h*sin(tau*i/n), z) for i in range(n)]
             for joint,z,y,w,h in rows]
    for k in range(1,len(rows)):
        a, b = rings[k-1:k+1]
        u, v = rows[k-1][0], rows[k][0]
        for i in range(n):
            t = sin(tau*(i-.5)/n)
            m.poly((u,u,v,v),paint(k,t),a[i-1],a[i],b[i],b[i-1])
    m.poly(rows[0][0],paint(0,0),*reversed(rings[0]))
    m.poly(rows[-1][0],paint(len(rows),0),*rings[-1])
