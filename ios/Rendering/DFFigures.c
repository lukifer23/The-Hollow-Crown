#include "DFFigures.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

// Both triangles at a crease must agree on its position. Round only
// those edges with exactly two incident faces.
// Open seams, silhouettes built from cards and hard corners stay sharp.
enum { PointLimit=1024, FaceLimit=4096, ModelLimit=512, RigLimit=64, BlockLimit=1536 };
_Static_assert(sizeof(Joint)==48 && offsetof(Joint,z)==36,"joint layout");
_Static_assert(MAX_PAINTS==DFFigureDyes && MAX_JOINTS==DFFigureBones,"rig limits");
_Static_assert(sizeof(DFFigurePoint)==16 && sizeof(DFFigurePose)==1680 &&
               sizeof(DFFigureBlock)==8,"figure buffers");

typedef struct {
    const JointPoint *points;
    const Facet *faces;
    int vertices,triangles,offset;
} Cached;
static Cached cache[ModelLimit];
static int cached;

// Scratch is reused only when a mesh is first seen. All positions are
// in bind space. Rounding a posed shoulder separately on every frame
// would stretch its outline and change the silhouette at a fixed pose.
static struct {
    V positions[PointLimit], normals[FaceLimit];
    int head[PointLimit], next[FaceLimit*3], vertex[FaceLimit*3];
    DFFigurePoint points[FaceLimit*3];
} scratch;

static inline V minus(V a,V b) { return (V){a.x-b.x,a.y-b.y,a.z-b.z}; }
static inline float inner(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static inline V normalized(V v) {
    float n=inner(v,v);
    return n>1e-16f ? scaleV(v,1.f/sqrtf(n)) : (V){0};
}
static inline int8_t quant(float x) {
    return (int8_t)lrintf(fmaxf(-127,fminf(127,x)));
}
static void pack(int8_t dst[3],V v,float scale) {
    dst[0]=quant(v.x*scale);
    dst[1]=quant(v.y*scale);
    dst[2]=quant(v.z*scale);
}
static V smooth(int point,V face) {
    V sum={0};
    for (int j=scratch.head[point];j>=0;j=scratch.next[j]) {
        V n=scratch.normals[j/3];
        float alignment=inner(face,n);
        if (alignment>.48f) sum=addV(sum,scaleV(n,fminf(1,(alignment-.48f)*5)));
    }
    return normalized(sum);
}
static V edge(int a,int b,int face) {
    int neighbor=-1;
    for (int j=scratch.head[a];j>=0;j=scratch.next[j]) {
        int f=j/3;
        if (f==face) continue;
        if (scratch.vertex[3*f+(j+1)%3]!=b && scratch.vertex[3*f+(j+2)%3]!=b) continue;
        if (neighbor>=0) return (V){0};
        neighbor=f;
    }
    if (neighbor<0) return (V){0};
    V p=scratch.normals[face], q=scratch.normals[neighbor];
    float same=inner(p,q);
    if (same<.5f) return (V){0};
    // Project the edge onto both tangent planes. Their cubic Hermite
    // midpoint has the same offset regardless of the winding.
    V axis=normalized(addV(p,q)), ab=minus(scratch.positions[b],scratch.positions[a]);
    V na=smooth(a,axis), nb=smooth(b,axis);
    V delta=scaleV(minus(scaleV(nb,inner(ab,nb)),scaleV(na,inner(ab,na))),.125f);
    float strength=fminf(1,(same-.50f)*6);
    float limit=inner(ab,ab)*.0081f, square=inner(delta,delta);
    if (square>limit) strength*=sqrtf(limit/square);
    return scaleV(delta,strength);
}
static int prepare(const Model *m) {
    for (int i=0;i<cached;++i) {
        const Cached *c=cache+i;
        if (c->points==m->points && c->faces==m->faces && c->vertices==m->count &&
            c->triangles==m->triangles) return c->offset;
    }
    if (cached>=ModelLimit || m->count>PointLimit || m->triangles>FaceLimit) return -1;
    for (int i=0;i<m->count;++i) {
        const JointPoint *p=m->points+i;
        scratch.positions[i]=(V){p->x/1024.f,p->y/1024.f,p->z/1024.f};
        scratch.head[i]=-1;
    }
    for (int i=0;i<m->triangles;++i) {
        const Facet *f=m->faces+i;
        assert(f->a<m->count && f->b<m->count && f->c<m->count && f->paint<MAX_PAINTS);
        V p=scratch.positions[f->a];
        V a=minus(scratch.positions[f->b],p), b=minus(scratch.positions[f->c],p);
        scratch.normals[i]=normalized((V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x});
        for (int k=0;k<3;++k) {
            int j=i*3+k, point=k==0 ? f->a : k==1 ? f->b : f->c;
            scratch.vertex[j]=point;
            scratch.next[j]=scratch.head[point];
            scratch.head[point]=j;
        }
    }
    for (int i=0;i<m->triangles;++i) for (int k=0;k<3;++k) {
        int j=i*3+k, point=scratch.vertex[j];
        const Facet *f=m->faces+i;
        const JointPoint *p=m->points+point;
        assert(p->joint<MAX_JOINTS);
        DFFigurePoint *out=scratch.points+j;
        *out=(DFFigurePoint){{p->x,p->y,p->z},p->joint,f->paint,{0},f->light&15,{0},0};
        pack(out->normal,smooth(point,scratch.normals[i]),127);
        pack(out->bend,edge(point,scratch.vertex[i*3+(k+1)%3],i),4096);
    }
    int offset=dfMetalStoreFigure(scratch.points,m->triangles*3);
    if (offset>=0) cache[cached++]=(Cached){m->points,m->faces,m->count,m->triangles,offset};
    return offset;
}

static DFFigureBlock blocks[BlockLimit];
static DFFigurePose poses[RigLimit];
static int quality,rigs,used,triangles;
static const Rig *active;
static unsigned shape;

void dfFigureClear(int q) {
    active=NULL;
    used=rigs=triangles=0;
    quality=q;
}
void dfFigureReset(void) {
    cached=0;
    dfFigureClear(0);
}
void dfFigureBegin(const Rig *r,V at,unsigned kind) {
    dfFigureBeginScaled(r,at,kind,1);
}

void dfFigureBeginScaled(const Rig *r,V at,unsigned kind,float scale) {
    assert(!active);
    if (quality<2 || rigs>=RigLimit) return;
    V d=minus(at,eye);
    float reach=(quality>=3 ? 12.f : 8.5f)*fmaxf(1,lensScale)*scale;
    float distance2=inner(d,d);
    if (distance2>=reach*reach) return;
    active=r;
    shape=kind;
    DFFigurePose *p=poses+rigs++;
    memcpy(p->bones,r->pose,sizeof p->bones);
    for (int i=0;i<MAX_PAINTS;++i) {
        if (!(r->paints&(UINT32_C(1)<<i))) continue;
        Color c=r->palette[i][8];
        p->colors[i][0]=c>>16;
        p->colors[i][1]=c>>8;
        p->colors[i][2]=c;
        p->colors[i][3]=r->finish && r->finish[i] ? r->finish[i] : 255;
    }
    p->coverage=16;
    p->kind=kind;
    p->clearance=0;
    p->detail=clamp((reach-sqrtf(distance2))/(reach*.32f),0,1);
}
void dfFigureShape(unsigned kind) { shape=kind; }
void dfFigureEnd(void) { active=NULL; }

bool dfFigureModel(const Rig *r,const Model *m) {
    if (active!=r || shape==DFUnbatched || m->triangles<=0) return false;
    int size=(m->triangles+DFBlockSize-1)/DFBlockSize;
    if (used+size>BlockLimit) return false;
    int base=prepare(m);
    if (base<0) return false;
    for (int i=0;i<m->triangles;i+=DFBlockSize) {
        int n=m->triangles-i;
        blocks[used++]=(DFFigureBlock){base+3*i,rigs-1,n<DFBlockSize?n:DFBlockSize,shape};
    }
    triangles+=m->triangles*4;
    return true;
}
int dfFigureCheckpoint(void) { return rigs; }
void dfFigureCoverage(int first,int level) {
    for (int i=first;i<rigs;++i) poses[i].coverage=level;
}
void dfFigureClearance(int first,float depth) {
    for (int i=first;i<rigs;++i) poses[i].clearance=depth;
}
int dfFigureSubmit(void) {
    if (!used) return 0;
    int fading=0;
    for (int i=0;i<used;++i)
        if (poses[blocks[i].rig].coverage<16) fading+=4*blocks[i].count;
    dfMetalDrawFigures(blocks,used,poses,rigs,triangles,fading);
    return triangles;
}
