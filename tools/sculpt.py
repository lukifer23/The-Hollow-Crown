"""Dawnforge's small offline mesh cooker. Units are metres, +Y up and +Z forward.

Sculpt in bind space, paint by material and give each vertex a joint. Emit
quantized indexed meshes and a baked directional value per flat-shaded facet.
Only C data is shipped. The compiler handles target alignment and endianness.
"""
from math import cos, sin, sqrt, tau
from pathlib import Path
from tempfile import NamedTemporaryFile


def sub(a, b):
    return tuple(x-y for x, y in zip(a,b))


def cross(a, b):
    x,y,z=a
    i,j,k=b
    return (y*k-z*j,z*i-x*k,x*j-y*i)


def length(a):
    return sqrt(sum(v*v for v in a))


def unit(v):
    d=length(v)
    assert d>1e-7
    return tuple(a/d for a in v)


def tint(a,b,c):
    # Skylight and the warm key light, restricted to 16 palette steps.
    nx,ny,nz=unit(cross(sub(b,a),sub(c,a)))
    value=.83+.16*ny+.26*max(0,-.6*nx+.7*ny+.39*nz)+.05*nz
    return max(0,min(15,round((value-.63)*22)))


class Mesh:
    def __init__(self, name):
        self.name=name
        self.verts={}
        self.faces=[]

    def vertex(self, point, bone):
        coords=tuple(round(v*1024) for v in point)
        assert all(-32768 <= v < 32768 for v in coords)
        return self.verts.setdefault((*coords,bone),len(self.verts))

    def poly(self, bone, material, *verts, light=None):
        assert len(verts)>=3
        for i in range(1,len(verts)-1):
            points=(verts[0],verts[i],verts[i+1])
            if length(cross(sub(points[1],points[0]),sub(points[2],points[0])))<.000001:
                continue
            if isinstance(bone, tuple):
                assert len(bone)==len(verts)
                idx=tuple(self.vertex(verts[k], bone[k]) for k in (0,i,i+1))
            else:
                idx=tuple(self.vertex(point,bone) for point in points)
            assert len(set(idx))==3, (self.name, points)
            level=tint(*points) if light is None else light
            assert 0<=level<16
            self.faces.append((*idx,material,level))

    def loft(self, bone, color, rings, caps=""):
        """Match ordered profile loops. Use a repeated point for a sharp end."""
        for k,(a,b) in enumerate(zip(rings,rings[1:])):
            assert len(a)==len(b)
            for i in range(len(a)):
                mat=color if isinstance(color,str) else color[k]
                self.poly(bone,mat,a[i-1],a[i],b[i],b[i-1])
        if "b" in caps:
            self.poly(bone,color if isinstance(color,str) else color[0],*reversed(rings[0]))
        if "t" in caps:
            self.poly(bone,color if isinstance(color,str) else color[-1],*rings[-1])

    def profile(self,bone,color,n,*levels,caps="",phase=.5):
        """Horizontal sections (height, width radius, depth radius, x, z)."""
        rings=[]
        for row in levels:
            y,w,d,x,z=(*row,0,0)[:5]
            rings.append([(x+w*sin(tau*(j+phase)/n),y,z+d*cos(tau*(j+phase)/n)) for j in range(n)])
        self.loft(bone,color,rings,caps)

    def stem(self,bone,color,a,b,r0,r1,n=5,caps=""):
        f=unit(sub(b,a))
        right=unit(cross(f,(0,0,1) if abs(f[2])<.91 else (1,0,0)))
        normal=cross(right,f)
        loops=[]
        for pt,r in ((a,r0),(b,r1)):
            ring=[]
            for j in range(n):
                angle=tau*(j+.5)/n
                ring.append(tuple(t+r*(u*sin(angle)+v*cos(angle)) for t,u,v in zip(pt,right,normal)))
            loops.append(ring)
        self.loft(bone,color,loops,caps)

    def write(self,f):
        assert self.name.isidentifier() and self.faces
        assert len(self.faces)<=4096 and len(self.verts)<=1024, (self.name, len(self.faces), len(self.verts))
        def array(kind,suffix,rows):
            f.write(f"static const {kind} {self.name}_{suffix}[]={{\n")
            for row in rows:
                f.write("    {"+",".join(map(str,row))+"},\n")
            f.write("};\n")
        array("JointPoint","points",self.verts.keys())
        array("Facet","faces",self.faces)
        f.write(f"static const Model {self.name} = MODEL({self.name});\n\n")


def export(file, meshes):
    meshes=list(meshes)
    assert len(set(m.name for m in meshes))==len(meshes)
    out=Path("build")/file
    out.parent.mkdir(parents=True, exist_ok=True)
    # A half-written header gets a fresh timestamp. Keep the last complete
    # mesh usable and let Make retry on the next build after a failed export.
    stream = NamedTemporaryFile(mode="w", dir=out.parent, delete=False)
    tmp = Path(stream.name)
    try:
        with stream as f:
            f.write("// Generated for Dawnforge. Edit the authoring scripts under tools/.\n")
            for m in meshes:
                m.write(f)
        tmp.replace(out)
    finally:
        tmp.unlink(missing_ok=True)
    print(file,sum(len(m.verts) for m in meshes),"points",sum(len(m.faces) for m in meshes),"facets")


def barrel(m, bone, paint, n, *rows, caps="bt"):
    """Sections running from tail to nose (z, width, height, center y, center x)."""
    loops=[]
    for row in rows:
        z,w,h,y,x=(*row,0)[:5]
        loops.append([(x+w*cos(tau*j/n),y+h*sin(tau*j/n),z) for j in range(n)])
    m.loft(bone,paint,loops,caps)
