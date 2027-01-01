#include "DFFigures.h"
#include "DFMaterials.h"
#ifdef DF_REPLAY_AUDIT
#include "dungeon.h"
#endif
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
    int vertices,triangles,offset,drawn;
    bool hairstyle,cut;
} Cached;
static Cached cache[ModelLimit];
static int cached;

// Scratch is reused only when a mesh is first seen. All positions are
// in bind space. Rounding a posed shoulder separately on every frame
// would stretch its outline and change the silhouette at a fixed pose.
static struct {
    V positions[PointLimit], normals[FaceLimit];
    V strand[PointLimit];
    uint8_t hair[FaceLimit], accent[PointLimit];
    bool stroke[FaceLimit];
    float high[PointLimit], low[PointLimit];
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
// The free-standing strokes in plaits.py are tapered strips of two
// through five triangles, with a single paint and an open boundary.
// The curls have dark centers joined to their rings. The crest has
// a solid dark ridge. Neither belongs in the stroke pass.
static bool paintedStrip(const Model *m,int face) {
    int dye=m->faces[face].paint;
    if (dye!=DFHairHighlight && dye!=DFHairShade) return false;
    int queue[5]={face},count=1;
    for (int i=0;i<count;++i) for (int k=0;k<3;++k) {
        int point=scratch.vertex[queue[i]*3+k];
        for (int j=scratch.head[point];j>=0;j=scratch.next[j]) {
            int adj=j/3;
            if (m->faces[adj].paint!=dye) return false;
            int next=0;
            while (next<count && queue[next]!=adj) ++next;
            if (next==count) {
                if (count==5) return false;
                queue[count++]=adj;
            }
        }
    }
    return count>=2;
}

// Transfer each patch to the nearby locks on its own joint. A smooth
// falloff prevents a disconnected strip from poking through as the new
// surface bends. The cached mesh and both shadow maps use the result.
static void comb(const Model *m) {
    memset(scratch.high,0,m->count*sizeof(float));
    memset(scratch.low,0,m->count*sizeof(float));
    for (int i=0;i<m->triangles;++i) {
        if (!scratch.stroke[i]) continue;
        const Facet *f=m->faces+i;
        int joint=m->points[f->a].joint;
        V a=scratch.positions[f->a],b=scratch.positions[f->b],c=scratch.positions[f->c];
        V center=scaleV(addV(addV(a,b),c),1.f/3.f);
        float *tone=f->paint==DFHairHighlight ? scratch.high : scratch.low;
        for (int j=0;j<m->count;++j) {
            if (m->points[j].joint!=joint) continue;
            V d=minus(center,scratch.positions[j]);
            float r=inner(d,d);
            if (r>=.0121f) continue;
            float weight=1-r/.0121f;
            tone[j]=fmaxf(tone[j],weight*weight);
        }
    }
}

// Most locks are five-sided tapered tubes. The 72-degree join around
// each one is curvature. Average by corner angle so splitting one side
// into triangles introduces no bright diagonal. Keep the artist's pale
// streaks on the strands, including strokes made entirely from one dye.
static void groom(const Model *m) {
    for (int i=0;i<m->count;++i) {
        float weight=0,lit=0;
        V normal={0};
        for (int j=scratch.head[i];j>=0;j=scratch.next[j]) {
            int f=j/3;
            if (!scratch.hair[f]) continue;
            int a=scratch.vertex[3*f+(j+1)%3], b=scratch.vertex[3*f+(j+2)%3];
            V e=normalized(minus(scratch.positions[a],scratch.positions[i]));
            V d=normalized(minus(scratch.positions[b],scratch.positions[i]));
            float angle=acosf(clamp(inner(e,d),-1,1));
            normal=addV(normal,scaleV(scratch.normals[f],angle));
            weight+=angle;
            if (m->faces[f].paint==DFHairHighlight) lit+=angle;
        }
        scratch.strand[i]=normalized(normal);
        if (weight>0) {
            float dye=lit/weight+.60f*scratch.high[i]-.56f*scratch.low[i];
            scratch.accent[i]=65+(int)lrintf(clamp(dye,-1,1)*(dye>0 ? 190 : 64));
        } else scratch.accent[i]=0;
    }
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
    bool soft=scratch.hair[face] && scratch.hair[neighbor];
    if (scratch.hair[face]!=scratch.hair[neighbor] || same<(soft ? -.52f : .5f))
        return (V){0};
    // Project the edge onto both tangent planes. Their cubic Hermite
    // midpoint has the same offset regardless of the winding.
    V axis=normalized(addV(p,q)), ab=minus(scratch.positions[b],scratch.positions[a]);
    V na=soft ? scratch.strand[a] : smooth(a,axis);
    V nb=soft ? scratch.strand[b] : smooth(b,axis);
    V delta=scaleV(minus(scaleV(nb,inner(ab,nb)),scaleV(na,inner(ab,na))),.125f);
    float strength=fminf(1,soft ? (same+.52f)*2.6f : (same-.50f)*6);
    float limit=inner(ab,ab)*(soft ? .026f : .0081f), square=inner(delta,delta);
    if (square>limit) strength*=sqrtf(limit/square);
    return scaleV(delta,strength);
}
_Static_assert((int)PLUME==DFHairRoot && BRAID_R==DFHairRoot+DFHairJoints-1 &&
               (int)HUMAN_JOINTS<=DFHairEnd && DFHairEnd+DFHairJoints==DFLockLeft &&
               DFRibbonRight+1==DFFigureBones,
               "hair joint range");

// Rest pose in tools/plaits.py and tools/ios/ribbon.py. Ribbons and
// metalwork on the plaits need exactly the same weights as the hair.
static unsigned tipWeight(int joint,float height) {
    float t=joint>=DFRibbonLeft ? (1.85f-height)/.185f :
            joint>=DFLockLeft ? (1.85f-height)/.335f :
            joint==PLUME ? (1.81f-height)/.38f :
            joint==MANE ? (1.64f-height)/.52f : (1.63f-height)/.655f;
    t=clamp(t,0,1);
    return (unsigned)lrintf(15*t*t*(3-2*t));
}

static int prepare(const Model *m,bool hairstyle,bool cut,int *drawn) {
    for (int i=0;i<cached;++i) {
        const Cached *c=cache+i;
        if (c->points==m->points && c->faces==m->faces && c->vertices==m->count &&
            c->triangles==m->triangles && c->hairstyle==hairstyle && c->cut==cut) {
            *drawn=c->drawn;
            return c->offset;
        }
    }
    if (cached>=ModelLimit || m->count>PointLimit || m->triangles>FaceLimit) return -1;
    for (int i=0;i<m->count;++i) {
        const JointPoint *p=m->points+i;
        scratch.positions[i]=(V){p->x/1024.f,p->y/1024.f,p->z/1024.f};
        scratch.head[i]=-1;
    }
    bool strands=false;
    for (int i=0;i<m->triangles;++i) {
        const Facet *f=m->faces+i;
        scratch.hair[i]=hairstyle && (f->paint==DFHairUndercoat || f->paint==DFHairHighlight);
        strands|=scratch.hair[i];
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
    if (strands) {
        for (int i=0;i<m->triangles;++i)
            scratch.stroke[i]=cut && paintedStrip(m,i);
        comb(m);
        groom(m);
    }
    int written=0;
    for (int i=0;i<m->triangles;++i) for (int k=0;k<3;++k) {
        if (strands && scratch.stroke[i]) continue;
        int j=i*3+k, point=scratch.vertex[j];
        const Facet *f=m->faces+i;
        const JointPoint *p=m->points+point;
        assert(p->joint<MAX_JOINTS);
        DFFigurePoint *out=scratch.points+written++;
        *out=(DFFigurePoint){{p->x,p->y,p->z},p->joint,f->paint,{0},f->light&15,{0},0};
        if (hairstyle && ((p->joint>=PLUME && p->joint<=BRAID_R) || (cut && p->joint>=DFLockLeft)))
            out->light|=tipWeight(p->joint,scratch.positions[point].y)<<4;
        V n=scratch.normals[i];
        if (scratch.hair[i]) {
            out->strand=scratch.accent[point];
            if (inner(scratch.strand[point],n)>.04f) n=scratch.strand[point];
        } else n=smooth(point,n);
        pack(out->normal,n,127);
        pack(out->bend,edge(point,scratch.vertex[i*3+(k+1)%3],i),4096);
    }
    *drawn=written/3;
    int offset=dfMetalStoreFigure(scratch.points,written);
    if (offset>=0)
        cache[cached++]=(Cached){m->points,m->faces,m->count,m->triangles,offset,*drawn,hairstyle,cut};
    return offset;
}

static DFFigureBlock blocks[BlockLimit];
static DFFigurePose poses[RigLimit];
static int quality,rigs,used,triangles;
static const Rig *active;
static unsigned shape;

#ifdef DF_REPLAY_AUDIT
static int cutRig, cutStart, cutCorners, patches;

// Read the joint palette and actual joint points just submitted to
// Metal. Report displacement relative to the original moving joint so
// that a camera pan or a nod cannot count as secondary motion.
DFHairTrace dfReadHair(void) {
    if (!cutCorners) return (DFHairTrace){0};
    const DFFigurePoint *points=dfStoredFigure(cutStart,cutCorners);
    assert(points);
    DFHairTrace trace={.corners=cutCorners,.painted=patches};
    const DFFigurePose *pose=poses+cutRig;
    float lowest=INFINITY, hem[3]={INFINITY,INFINITY,INFINITY};
    Joint head;
    memcpy(&head,pose->bones[NECK],sizeof head);
    for (int i=0;i<cutCorners;++i) {
        const DFFigurePoint *a=points+i;
        int joint=a->joint;
        bool loose=joint>=DFLockLeft;
        if (!loose && (joint<PLUME || joint>BRAID_R)) continue;
        V point={a->position[0]/1024.f,a->position[1]/1024.f,a->position[2]/1024.f};
        unsigned weight=a->light>>4;
        assert(weight==tipWeight(joint,point.y));
        if (!weight) ++trace.pinned;
        if (weight>=8) ++trace.tips;
        Joint root,end;
        memcpy(&root,pose->bones[loose ? PLUME : joint],sizeof root);
        memcpy(&end,pose->bones[loose ? joint : DFHairEnd+joint-DFHairRoot],sizeof end);
        V delta=scaleV(minus(transform(&end,point),transform(&root,point)),weight*pose->detail/15.f);
        trace.peak=fmaxf(trace.peak,sqrtf(inner(delta,delta)));
        if (joint==PLUME || joint==DFLockLeft || joint==DFLockRight) {
            int k=joint==DFLockLeft ? 0 : joint==DFLockRight ? 2 : 1;
            if (point.y<hem[k]) {
                hem[k]=point.y;
                V at=addV(transform(&root,point),delta);
                trace.ends[k]=at;
                trace.local[k]=localVector(&head,minus(at,head.pos));
            }
        }
        if (point.y<lowest) {
            lowest=point.y;
            trace.excursion=delta;
        }
    }
    return trace;
}
#endif

void dfFigureClear(int q) {
#ifdef DF_REPLAY_AUDIT
    cutCorners=0;
#endif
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

static float figureDetail(V at,float scale) {
    if (quality<2 || rigs>=RigLimit) return 0;
    V d=minus(at,eye);
    float reach=(quality>=3 ? 12.f : 8.5f)*fmaxf(1,lensScale)*scale;
    float distance2=inner(d,d);
    if (distance2>=reach*reach) return 0;
    return clamp((reach-sqrtf(distance2))/(reach*.32f),0,1);
}

bool dfFigureFits(V at,float scale,int blocks) {
    return blocks<=BlockLimit-used && figureDetail(at,scale)>0;
}

static bool begin(const Rig *r,unsigned kind,float detail,float curvature) {
    assert(!active && rigs<RigLimit);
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
    p->coverage=p->shadowCoverage=16;
    p->curvature=curvature;
    p->clearance=0;
    p->detail=detail;
    return true;
}

bool dfFigureBeginScaled(const Rig *r,V at,unsigned kind,float scale) {
    float detail=figureDetail(at,scale);
    return detail>0 && begin(r,kind,detail,1);
}

bool dfFigureBeginLinear(const Rig *r,unsigned kind,int blocks) {
    return rigs<RigLimit && blocks<=BlockLimit-used && begin(r,kind,1,0);
}
// Fade the Hermite offsets down to the original edges before dropping
// the three extra triangles. The color and shadow passes share a pose.
void dfFigureContours(float pixels) {
    if (!active) return;
    float t=clamp((pixels-230.f)/145.f,0,1);
    poses[rigs-1].curvature=t*t*(3-2*t);
}

void dfFigureShape(unsigned kind) { shape=kind; }
void dfFigureEnd(void) { active=NULL; }

void dfFigureHair(Rig *r,const Pose *p,int style) {
    // Lower profiles and saturated batches draw the same authored
    // silhouette with the primary, spring-driven joint on the CPU.
    if (!style)
        for (int k=DFLockLeft;k<=DFRibbonRight;++k) r->pose[k]=r->pose[PLUME];
    if (active!=r) return;
    shape=DFHaircut;
    DFFigurePose *rig=poses+rigs-1;
    // A delayed step and crosswind act on the loose ends. Derive the
    // displacement from the sampled pose so that replays, rotation and
    // the second shadow pass never integrate the motion a second time.
    float follow=clamp(.21f*p->turnSpeed-.093f*p->drape.x,-.245f,.245f);
    float wind=p->crosswind*.063f*sinf(5.4f*p->elapsed-.77f);
    float stride=p->stride;
    float sway=wind+follow-.109f*stride*sinf(p->phase-.89f)+.031f*p->breath;
    float lift=.12f*stride+.065f*stride*sinf(2*p->phase-1.23f)
              +.103f*p->land+.052f*p->drape.z+.039f*sinf(2.96f*p->elapsed-1.08f);
#ifdef DF_IOS_PORT
    if (p->riding) {
        stride=p->speed;
        sway=.32f*p->turnSpeed+.117f*stride*sinf(p->phase-.892f);
        lift=.224f*stride+.087f*stride*sinf(p->phase-1.09f)+.14f*p->spring;
    }
    if (p->rime) {
        stride=p->drape.z;
        float pulse=1-.61f*p->speed;
        sway=.33f*p->crosswind+.111f*pulse*sinf(p->phase-1.131f);
        lift=.151f*stride+.119f*pulse*sinf(p->phase-1.46f);
    }
    if (p->walk) {
        const DFTravelCloth *c=&p->walk->cloth;
        stride=p->walk->effort;
        sway=wind+c->ends.x+.031f*p->breath;
        lift=c->ends.z+.028f*sinf(2.96f*p->elapsed-1.08f);
    }
#endif
    Joint tip[DFHairJoints];
    rotateJoint(tip,r->pose+PLUME,(V){.043f,1.795f,-.414f},lift,.6f*sway,-sway);
    rotateJoint(tip+1,r->pose+MANE,(V){0,1.60f,0},.28f*lift,.32f*sway,-.31f*sway);
    for (int k=0;k<2;++k) {
        float s=k ? 1 : -1;
        float sweep=.098f*s*stride*sinf(p->phase-.95f)+.39f*lift;
        rotateJoint(tip+2+k,r->pose+BRAID_L+k,(V){.26f*s,1.57f,0},
                    sweep,.32f*sway,-.53f*sway+.044f*s*stride);
    }
    memcpy(rig->bones+DFHairEnd,tip,sizeof tip);
    if (!style) {
        Joint ends[4];
        float fan=.036f+.12f*stride+.30f*lift;
        for (int k=0;k<2;++k) {
            float s=k ? 1 : -1;
            float curl=.036f*sinf(4.2f*p->elapsed+s)+.076f*stride*sinf(p->phase-.31f*s);
            float flutter=.073f*sinf(p->elapsed*5.7f+s)+.108f*stride*sinf(2*p->phase+.8f*s);
            rotateJoint(ends+k,r->pose+PLUME,(V){.043f+s*.094f,1.808f,-.475f},
                        .83f*lift+curl,.55f*sway,.65f*curl-.83f*sway+s*fan);
            rotateJoint(ends+2+k,r->pose+PLUME,(V){.038f+s*.13f,1.85f,-.307f},
                        .81f*lift+flutter,.7f*sway,flutter-1.2f*sway+s*.73f*fan);
        }
        memcpy(rig->bones+DFLockLeft,ends,sizeof ends);
    }
}

bool dfFigureModel(const Rig *r,const Model *m) {
    if (active!=r || shape==DFUnbatched || m->triangles<=0) return false;
    bool linear=poses[rigs-1].curvature==0;
    int span=linear ? DFLinearFaces : DFBlockSize;
    int size=(m->triangles+span-1)/span;
    if (used+size>BlockLimit) return false;
    bool hair=(shape==DFPerson || shape==DFHaircut) && r->finish &&
              r->finish[DFHairUndercoat]==DFHair &&
              r->finish[DFHairHighlight]==DFHair;
    int count=0;
    int base=prepare(m,hair,shape==DFHaircut,&count);
    if (base<0) return false;
    for (int i=0;i<count;i+=span) {
        int n=count-i<span ? count-i : span;
        blocks[used++]=(DFFigureBlock){base+3*i,rigs-1,n|(linear ? DFLinearBlock : 0),shape};
    }
#ifdef DF_REPLAY_AUDIT
    // Guest figures can follow the traveler in the same batch.
    if (shape==DFHaircut && !guestManners) {
        cutStart=base;
        cutCorners=count*3;
        cutRig=rigs-1;
        patches=m->triangles-count;
    }
#endif
    triangles+=linear ? count : count*4;
    return true;
}
int dfFigureCheckpoint(void) { return rigs; }
void dfFigureCoverage(int first,int level) {
    for (int i=first;i<rigs;++i) poses[i].coverage=level;
}
void dfFigureDissolve(int first,int level) {
    for (int i=first;i<rigs;++i) poses[i].coverage=poses[i].shadowCoverage=level;
}
void dfFigureClearance(int first,float depth) {
    for (int i=first;i<rigs;++i) poses[i].clearance=depth;
}
#ifdef DF_REPLAY_AUDIT
int dfLinearRigFaces(unsigned index,unsigned *kind) {
    int total=0;
    for (int i=0;i<used;i++) {
        DFFigureBlock b=blocks[i];
        if (b.rig!=index) continue;
        if (!(b.count&DFLinearBlock) || (total && b.shape!=*kind)) return -1;
        *kind=b.shape;
        total+=b.count&(DFLinearBlock-1);
    }
    return total;
}
#endif

int dfFigureSubmit(void) {
    if (!used) return 0;
    int fading=0, kept=0;
    for (int i=0;i<used;++i) {
        DFFigureBlock b=blocks[i];
        int coverage=poses[b.rig].coverage;
        // A companion crossing the bow can have zero screen coverage.
        // Keep its actual pose in the shadow maps, without subdivision.
        if (!coverage && (b.shape==DFPelt || b.shape==DFWing) && !(b.count&DFLinearBlock)) {
            triangles-=3*b.count;
            DFFigureBlock *last=kept ? blocks+kept-1 : NULL;
            if (last && last->rig==b.rig && last->shape==b.shape &&
                (last->count&DFLinearBlock) && last->count+b.count<=DFLinearBlock+DFLinearFaces &&
                last->first+3*(last->count-DFLinearBlock)==b.first) {
                last->count+=b.count;
                fading+=b.count;
                continue;
            }
            b.count|=DFLinearBlock;
        }
        if (coverage<16)
            fading+=(b.count&DFLinearBlock) ? b.count-DFLinearBlock : 4*b.count;
        blocks[kept++]=b;
    }
    used=kept;
    dfMetalDrawFigures(blocks,used,poses,rigs,triangles,fading);
    return triangles;
}
