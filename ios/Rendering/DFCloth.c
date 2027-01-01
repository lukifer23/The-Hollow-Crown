#include "DFCloth.h"
#include "DFSight.h"
#include "DFGroom.h"
#include "DFFigures.h"
#include "DFWorldTap.h"
#include "expression.h"
#include "gl.h"
#include "DFMetalGL.h"
#include <assert.h>

// Only close garments carry pattern coordinates. All other world meshes
// retain their compact position and paint format.
enum { ThreadCapacity = 8192*3 };
static Vertex garment[ThreadCapacity];
static int16_t pattern[ThreadCapacity][2];
static int count;
// Screen coverage only changes when an object crosses the sightline from
// the moving lens to the traveler. Keep all of its triangles for the sun.
// Both ordinary vertices and sewn panels use the same pixel test, so
// back faces and a coat under a cloak never fill one another's gaps.
static Vertex crossing[3*(12288+8192)];
typedef struct { int first, last, level; } ScreenFace;
static ScreenFace faces[COUNT(prints)/FIELD_FACE_POINTS];
static int screenVertices, faceRanges;
#ifdef DF_REPLAY_AUDIT
static int visibility[PETS+ALL_PETS];
int dfFriendVisibility(int pet) { return visibility[pet]; }
#endif
void dfClothClear(void) {
    count = screenVertices = faceRanges = 0;
#ifdef DF_REPLAY_AUDIT
    for (int i=0;i<COUNT(visibility);++i) visibility[i]=-1;
#endif
}

int dfSightLevel(const Game *g,V top,float halfWidth) {
    return dfSightVolume(g,top,halfWidth,0);
}

// Broad scenery can sweep through the lens much faster than a coat.
// Spread the same screen-door ramp over a wider interval in metres.
int dfSightVolume(const Game *g,V top,float halfWidth,float feather) {
    float x=top.x-eye.x, z=top.z-eye.z;
    if (x*x+z*z>49) return 16;
    float dx=g->p.x-eye.x, dz=g->p.z-eye.z;
    float reach=dist(dx,dz);
    if (reach<.34f) return 16;
    float along=(dx*x+dz*z)/reach;
    float end=.5f*feather;
    if (along>reach || along<-.65f-end) return 16;
    float side=fabsf(dx*z-dz*x)/reach;
    if (side>halfWidth+.77f+feather) return 16;
    float t=clamp(along/reach,0,1);
    float chest=renderedFloor(g->p.area,g->p.x,g->p.z)+g->y+(g->p.riding ? 1.91f : 1.12f);
    float line=eye.y+(chest-eye.y)*t;
    float near=clamp((along+.65f+end)/(.6f+end),0,1)*clamp((reach-along)/.5f,0,1);
    float high=clamp((top.y+.42f+.3f*feather-line)/(.39f+.3f*feather),0,1);
    // A coat near the traveler should remain solid until its edge
    // overlaps the shoulders. Allow more room beside the lens.
    float center=clamp((halfWidth+.67f+.66f*feather-.46f*t-side)/(.38f+feather),0,1);
    float cover=near*high*center;
    return (int)(16.5f-16*cover*cover*(3-2*cover));
}

DFSight dfSightGroup(void) { return (DFSight){nv,count,printCount,16,dfFigureCheckpoint(),dfGroomCheckpoint()}; }

DFSight dfSightBegin(const Game *g,V top,float halfWidth) {
    DFSight s=dfSightGroup();
    if (dfSightEnabled(g)) s.level=dfSightLevel(g,top,halfWidth);
    return s;
}

static void petEnd(DFSight s,const Game *g,V center,float radius,float wing,int pet) {
    if (g->page!=PLAY) return;
    V high={center.x,center.y+radius,center.z};
    bool walkingDog=pet==PETS+SASHA_PET;
    s.level=dfSightBegin(g,high,walkingDog ? .35f : radius).level;
    float dx=center.x-eye.x, dy=center.y-eye.y, dz=center.z-eye.z;
    float range=sqrtf(dx*dx+dy*dy+dz*dz);
    // A small companion can pass underneath the camera. Use the actual
    // height of its body instead of cutting a cylinder out of the floor.
    float opacity=clamp((range-radius-.23f)/(.32f+radius*.6f),0,1);
    if (walkingDog) {
        // A tall sphere includes most of the space above a resting dog.
        // Use a capsule along her spine. The head can get closer to
        // the eye than the tail when she looks up at her traveler.
        float x=sinf(g->pets.dog.yaw),z=cosf(g->pets.dog.yaw);
        float t=clamp(-dx*x-dz*z,-.51f,.68f);
        float y=dy+.31f*clamp(t/.68f,0,1);
        float d=dist(dist(dx+t*x,dz+t*z),y);
        opacity=easy(.47f,.94f,d);
    }
    // First-person hands share this volume. A low wing can reach the
    // bow before the body reaches the center of the view.
    if (g->opt.firstPerson && wing>0)
        opacity*=clamp((range-.77f-wing)/(.28f+wing*.39f),0,1);
    float focus=g->opt.firstPerson ? 1 : g->view.aim;
    if (walkingDog && !drawing(g)) focus=g->view.aim;
    if (focus>0) {
        float along=dx*sinf(yaw)+dz*cosf(yaw);
        float across=dx*cosf(yaw)-dz*sinf(yaw);
        float above=along*sinf(pitch)+dy*cosf(pitch);
        float front=along*cosf(pitch)-dy*sinf(pitch);
        // Keep free aim clear as the pet crosses the line of fire.
        float overlap=clamp((radius+.27f-dist(across,above))/.45f,0,1);
        float near=clamp((6-front)*.66f,0,1)*clamp((front+radius)/.42f,0,1);
        opacity*=1-focus*near*overlap;
    }
    int visible=(int)(16*opacity*opacity*(3-2*opacity)+.5f);
    if (s.level>visible) s.level=visible;
    // Don't select a door or an enemy through an opaque companion.
    // Leave space by the moving wings, paws and ears. A faded companion
    // must not leave an invisible barrier in front of the traveler.
    if (s.level>=12) {
        float body=radius*(wing>0 ? .54f : walkingDog ? .61f : .81f);
        dfWorldBody((V){center.x,center.y-body,center.z},2*body,body);
    }
#ifdef DF_REPLAY_AUDIT
    visibility[pet]=s.level;
#else
    (void)pet;
#endif
    // The tips of a beating wing can pass through the near plane even
    // when their owner is fully visible. Only fade those fragments.
    if (wing>0 && range<2+wing*3.8f) dfFigureClearance(s.figure,.85f+wing*.72f);
    dfSightEnd(s);
}
void dfFriendEnd(DFSight s,const Game *g,V center,float radius,float wing) {
    petEnd(s,g,center,radius,wing,wing>0 ? BELLWING : HARE);
}
void dfHouseholdEnd(DFSight s,const Game *g,V center,float radius,int pet) {
    petEnd(s,g,center,radius,0,PETS+pet);
}
static void screen(const Vertex *source,int n,int level) {
    for (int i=0;i<n;++i) {
        Vertex v=source[i];
        unsigned fabric=v.a>=DFCloth && v.a<=DFJewel ? v.a-DFCloth+1 : 0;
        // Four bits of ordered coverage and three bits of surface.
        v.a=(unsigned char)((level<<3)|fabric);
        crossing[screenVertices++]=v;
    }
}
void dfSightEnd(DFSight s) {
    if (s.level>=16) return;
    int rigid=nv-s.first, cloth=count-s.panel;
    assert(rigid>=0 && cloth>=0 && !(rigid%3) && !(cloth%3));
    int groom=dfGroomCheckpoint()-s.groom;
    if (screenVertices+rigid+cloth+groom<=COUNT(crossing)) {
        screen(verts+s.first,rigid,s.level);
        screen(garment+s.panel,cloth,s.level);
        if (groom) screen(dfGroomRewind(s.groom),groom,s.level);
    } else if (s.level>=8) return;
    else if (groom) dfGroomRewind(s.groom);
    dfFigureCoverage(s.figure,s.level);
    nv=s.first;
    count=s.panel;
    if (s.face<printCount) {
        assert(faceRanges<COUNT(faces));
        faces[faceRanges++]=(ScreenFace){s.face,printCount,s.level};
    }
}
// Face ink has its own vertex format and atlas. Keep adjacent full
// faces in one draw, including the common case of no crossings.
void dfSightPrints(void) {
    int start=0;
    for (int i=0;i<faceRanges;i++) {
        ScreenFace f=faces[i];
        batch(start,f.first-start);
        if (f.level) {
            dfMetalPrintCoverage(f.level);
            batch(f.first,f.last-f.first);
            dfMetalPrintCoverage(16);
        }
        start=f.last;
    }
    batch(start,printCount-start);
}
int dfSightSubmit(void) {
    if (screenVertices) dfMetalDrawCrossing(crossing,screenVertices);
    return screenVertices/3;
}

int dfClothSubmit(void) {
    _Static_assert(sizeof(Vertex)==16 && sizeof pattern[0]==4,"Metal garment layout");
    dfMetalDrawCloth(garment,pattern,count);
    return count/3;
}

// Work in the clothing pattern, never screen or world coordinates. The
// clasp stays pinned. The low edge is free to twist after the shoulders.
// Plate, hood and wrist geometry continues to follow its rigid joints.
DFDrape dfDrape(const Rig *r,const Pose *p,int quality) {
    bool fine=p->fineKit;
#ifdef DF_IOS_PORT
    // The crossing camera stays outside portrait range. Keep the
    // moving garment attached without requesting a close-up face.
    fine|=p->sailback || p->rime || p->riding;
#endif
    if (quality<2 || !fine) return (DFDrape){0};
    const Joint *cape = r->pose+CAPE;
    float drag = clamp(.55f*p->drape.x+.36f*p->turnSpeed,-1,1);
    float wind = clamp(p->crosswind,-1.6f,1.6f);
    float pace = clamp(p->stride,0,1);
    float load = clamp(.15f+.51f*pace+.18f*p->airborne+.22f*fabsf(drag)+
                       .31f*fabsf(wind)+.21f*fabsf(p->drape.z),.09f,1);
    // Limit the extra travel wherever fabric is resting on a rigid surface.
    if (p->seated || p->riding || p->atTable) load *= .35f;
    DFDrape cloth={
        .across=cape->x,.up=cape->y,.forward=cape->z,
        .wave=5.80f*p->elapsed,.ripple=9.36f*p->elapsed,
        .swing=pace*sinf(p->phase-.93f),.load=load,
        .curl=pace*cosf(2*p->phase-.47f),.drag=drag,.gust=wind,
        .lift=clamp(.50f*p->land+.29f*p->airborne,0,1),
        .splits=quality>=3 ? 2 : 1
    };
#ifdef DF_IOS_PORT
    if (p->riding) {
        float flow=clamp(p->speed,0,1);
        cloth.rig=r;
        cloth.fullness=(p->postBag ? .117f : .335f)+.298f*flow;
        cloth.twist=.37f*wind+.159f*flow*sinf(p->phase-.77f);
        cloth.swing=flow*sinf(p->phase-.92f);
        cloth.curl=flow*cosf(p->phase-1.22f);
        cloth.load=.212f+.469f*flow+.115f*p->spring;
        cloth.lift=.21f*p->land+.24f*p->spring;
    } else if (p->sailback || p->rime) {
        float flow=clamp(p->drape.z,0,1);
        cloth.rig=r;
        cloth.fullness=.346f+.49f*flow;
        cloth.twist=.28f*wind+.17f*flow*sinf(p->phase-1.25f);
        cloth.curl=flow*cosf(p->phase-.819f);
        cloth.lift=.51f*flow;
        cloth.load=.20f+.67f*flow;
    }
    if (p->walk) {
        const DFTravelCloth *c=&p->walk->cloth;
        float running=p->walk->effort;
        cloth.rig=r;
        cloth.fullness=clamp(.18f+1.23f*c->cape.z+.25f*fabsf(wind),0,1);
        cloth.twist=clamp(3.4f*(c->hem.x-c->cape.x),-.56f,.56f);
        cloth.drag=clamp(.75f*p->drape.x+.35f*p->walk->turn,-1,1);
        cloth.lift=p->walk->flight;
        cloth.swing=running*sinf(p->phase-.93f);
        cloth.curl=running*cosf(2*p->phase-.47f);
        cloth.load=clamp(.13f+.64f*cloth.fullness+.22f*fabsf(cloth.drag),.09f,1);
    }
#endif
    return cloth;
}

V dfClothPoint(const DFDrape *c,V world,float x,float y) {
    if (!c->splits) return world;
    if (c->fullness && y>1.17f) {
        // The curved neckline wraps around the shoulders. Carry its
        // whole depth with the chest, then fade into the moving panel.
        const Joint *cape=c->rig->pose+CAPE;
        V local=localVector(cape,addV(world,scaleV(cape->pos,-1)));
        V collar=transform(c->rig->pose+RIBS,local);
        float weight=easy(1.17f,1.31f,y);
        world=addV(scaleV(world,1-weight),scaleV(collar,weight));
    }
    if (y>=1.30f) return world;
    float t = clamp((1.30f-y)*1.16f,0,1);
    float edge = clamp(fabsf(x)*3.f,0,1);
    float freeEnd = t*t;
    float u = t*c->load;
    // Wind crosses the warp in two waves. A narrow vertical fold runs
    // down each side of the crest. Keep its relief below the raised trim.
    float sweep = sinf(c->wave-4.1f*t+2.6f*x);
    float flutter = sinf(c->ripple-7.2f*t-6.3f*x);
    float fold = sinf(21.4f*x+.49f*sweep);
    float lateral = freeEnd*(.019f*c->gust+.021f*c->drag-.013f*c->swing+
                              .013f*c->load*sweep);
    float lift = freeEnd*(.022f*c->lift+.012f*edge*c->curl+
                           .009f*c->load*(1+flutter));
    float depth = t*(.0055f+.0035f*edge)*fold - u*(.019f+.018f*sweep) +
                  freeEnd*(.012f*c->load*flutter+.016f*c->swing*x-.014f*c->lift);
    if (c->fullness) {
        // A curve down the back breaks up the straight line from
        // collar to hem. The split corners have more freedom than
        // the embroidered panel. Apply the same curve to the trim.
        float corner=freeEnd*edge;
        float arc=c->fullness*t*(1-t);
        depth+=.185f*arc+.038f*corner*(c->twist*3*x+c->load*flutter);
        depth+=.021f*c->fullness*edge*t*fold;
        lateral+=.16f*arc*x+.039f*freeEnd*(c->twist+sweep*c->load);
        lift+=.073f*arc+.026f*corner*(c->load*flutter+c->twist*3*x);
    }
    V bend = addV(scaleV(c->across,lateral),scaleV(c->up,lift));
    return addV(world,addV(bend,scaleV(c->forward,depth)));
}

typedef struct { V anchor, posed; float x,y; } PointOnCape;

static inline PointOnCape corner(const DFDrape *c,const JointPoint *p,V world) {
    float x = p->x*(1.f/1024), y = p->y*(1.f/1024);
    return (PointOnCape){world,dfClothPoint(c,world,x,y),x,y};
}

static inline PointOnCape midpoint(const DFDrape *c,PointOnCape a,PointOnCape b) {
    V anchor = scaleV(addV(a.anchor,b.anchor),.5f);
    float x = .5f*(a.x+b.x), y = .5f*(a.y+b.y);
    return (PointOnCape){anchor,dfClothPoint(c,anchor,x,y),x,y};
}

static inline void writePoint(PointOnCape p,Vertex dye) {
    assert(count<ThreadCapacity);
    dye.x = p.posed.x;
    dye.y = p.posed.y;
    dye.z = p.posed.z;
    pattern[count][0] = (int16_t)(p.x*8192);
    pattern[count][1] = (int16_t)(p.y*8192);
    garment[count++] = dye;
}

// Every incident face splits its shared edge identically, even at the
// hinge between two bones. The depth pass consumes these same vertices.
static void panelFace(const DFDrape *c,PointOnCape a,PointOnCape b,PointOnCape d,
                      Vertex dye,int splits) {
    if (splits==0) {
        writePoint(a,dye);
        writePoint(b,dye);
        writePoint(d,dye);
        return;
    }
    PointOnCape ab = midpoint(c,a,b), ad = midpoint(c,a,d), bd = midpoint(c,b,d);
    panelFace(c,a,ab,ad,dye,splits-1);
    panelFace(c,ab,b,bd,dye,splits-1);
    panelFace(c,ad,bd,d,dye,splits-1);
    panelFace(c,ab,bd,ad,dye,splits-1);
}

static inline bool fabric(int joint) {
    return joint==CAPE || joint==HEM_L || joint==HEM_R;
}

static V anchored(const Rig *rig,const JointPoint *p) {
    V at = {p->x*(1.f/1024),p->y*(1.f/1024),p->z*(1.f/1024)};
    return transform(rig->pose+p->joint,at);
}

// Locate a stitch on its actual triangle in the flat pattern. Project
// through the same joint weights as the panel so tips on an articulated
// hem remain attached, even while looking at the coat from the side.
static V dfStitch(const DFDrape *c,float x,float y,V fallback) {
    const Model *m = c->panel;
    if (!m) return fallback;
    for (int i=0; i<m->triangles; ++i) {
        const Facet *f = m->faces+i;
        if (f->paint!=c->fabric && f->paint!=c->piping) continue;
        const JointPoint *a=m->points+f->a, *b=m->points+f->b, *d=m->points+f->c;
        if (!fabric(a->joint) || !fabric(b->joint) || !fabric(d->joint)) continue;
        float u = 1024*x-a->x, v = 1024*y-a->y;
        float bx = b->x-a->x, by = b->y-a->y, dx = d->x-a->x, dy = d->y-a->y;
        float area = bx*dy-by*dx;
        if (fabsf(area)<.5f) continue;
        float j = (u*dy-v*dx)/area, k = (v*bx-u*by)/area;
        if (j<-.0001f || k<-.0001f || j+k>1.0001f) continue;
        V base = addV(scaleV(anchored(c->rig,a),1-j-k),
                     addV(scaleV(anchored(c->rig,b),j),scaleV(anchored(c->rig,d),k)));
        return addV(base,scaleV(c->rig->pose[CAPE].z,-.006f));
    }
    return fallback;
}

typedef struct {
    float u,v;  // displacement in units of a diamond half-width and height
    V anchor;
} Stitch;

static float edge(Stitch p,int k) {
    return k==0 ? p.v : k==1 ? 1-p.u-p.v : 1+p.u-p.v;
}

static int trimEdge(const Stitch *src,int n,int k,Stitch *out) {
    int count = 0;
    Stitch a = src[n-1];
    float s = edge(a,k);
    for (int i=0; i<n; ++i) {
        Stitch b = src[i];
        float t = edge(b,k);
        if ((s<0 && t>0) || (s>0 && t<0)) {
            float w = s/(s-t);
            out[count++] = (Stitch){a.u+(b.u-a.u)*w,a.v+(b.v-a.v)*w,
                                    addV(scaleV(a.anchor,1-w),scaleV(b.anchor,w))};
        }
        if (t>=0) out[count++] = b;
        a=b;
        s=t;
    }
    return count;
}

// The intersection of two triangles has at most six corners.
static int trimHalf(const Stitch base[3],int side,Stitch out[6]) {
    Stitch a[6];
    for (int j=0; j<3; ++j) {
        a[j] = base[j];
        a[j].v *= side;
    }
    int n = trimEdge(a,3,0,out);
    if (n<3) return 0;
    n = trimEdge(out,n,1,a);
    return n<3 ? 0 : trimEdge(a,n,2,out);
}

// Cut each half of a story patch at every crease and bone boundary.
// A single flat diamond can intersect the middle of a folded panel even
// when all four corners are on its surface.
void dfSewDiamond(const DFDrape *c,float x,float y,float half,Color top,Color bottom) {
    const Model *m = c->panel;
    const V padding = scaleV(c->rig->pose[CAPE].z,-.005f);
    float area = 0;
    for (int i=0; i<m->triangles; ++i) {
        const Facet *f = m->faces+i;
        if (f->paint!=c->fabric && f->paint!=c->piping) continue;
        const JointPoint *point[3] = {m->points+f->a,m->points+f->b,m->points+f->c};
        if (!fabric(point[0]->joint) || !fabric(point[1]->joint) || !fabric(point[2]->joint)) continue;
        Stitch base[3];
        for (int j=0; j<3; ++j) {
            const JointPoint *p = point[j];
            base[j] = (Stitch){(p->x*(1.f/1024)-x)/half,(p->y*(1.f/1024)-y)*20,
                               anchored(c->rig,p)};
        }
        for (int side=1; side>=-1; side-=2) {
            Stitch b[6];
            int n = trimHalf(base,side,b);
            if (n<3) continue;
            V at[6];
            for (int j=0; j<n; ++j)
                at[j] = dfClothPoint(c,addV(b[j].anchor,padding),
                                     x+half*b[j].u,y+.05f*side*b[j].v);
            for (int j=2; j<n; ++j) {
                float span = fabsf((b[j].u-b[0].u)*(b[j-1].v-b[0].v)-
                                   (b[j].v-b[0].v)*(b[j-1].u-b[0].u));
                if (span<=1.e-6f) continue;
                area += .5f*span;
                tri(at[0],at[j-1],at[j],side==1 ? top : bottom);
            }
        }
    }
    assert(fabsf(area-2)<.001f);
    (void)area;
}

void dfDrawCloth(const Rig *r,const Model *m,DFDrape *c) {
    // Attachments drawn after the coat follow its actual subdivision
    // budget, including when the whole coat uses the original rig.
    enum { MaxFacets=2048, MaxCorners=1024 };
    if (!c->splits || m->triangles>MaxFacets || m->count>MaxCorners) {
        c->splits = 0;
        drawModel(r,m);
        return;
    }
    int flexible = 0;
    Facet rigid[MaxFacets];
    uint16_t soft[MaxFacets];
    for (int i=0; i<m->triangles; ++i) {
        const Facet *f = m->faces+i;
        if (fabric(m->points[f->a].joint) && fabric(m->points[f->b].joint) &&
            fabric(m->points[f->c].joint))
            soft[flexible++] = (uint16_t)i;
        else rigid[i-flexible] = *f;
    }
    int faces = m->triangles-flexible;
    int splits = c->splits;
    while (splits && count+3*flexible*(1<<(2*splits))>ThreadCapacity) --splits;
    c->splits = splits;
    if (!flexible || !splits) {
        drawModel(r,m);
        return;
    }
    if (faces) {
        Model shell = {m->points,rigid,m->count,faces};
        drawModel(r,&shell);
    }
    PointOnCape corners[MaxCorners];
    for (int i=0; i<m->count; ++i) {
        const JointPoint *p = m->points+i;
        if (!fabric(p->joint)) continue;
        corners[i] = corner(c,p,anchored(r,p));
    }
    for (int i=0; i<flexible; ++i) {
        const Facet *f = m->faces+soft[i];
        Color ink = r->palette[f->paint][f->light&15];
        unsigned char tag = r->finish && r->finish[f->paint] ? r->finish[f->paint] : 255;
        Vertex dye = {.r=ink>>16,.g=ink>>8,.b=ink,.a=tag};
        if (c->panel && f->paint==c->stitch && m->points[f->a].joint==CAPE) {
            const int keys[] = {f->a,f->b,f->c};
            for (int j=0; j<3; ++j) {
                PointOnCape *p = corners+keys[j];
                p->anchor = dfStitch(c,p->x,p->y,p->anchor);
                p->posed = dfClothPoint(c,p->anchor,p->x,p->y);
            }
        }
        panelFace(c,corners[f->a],corners[f->b],corners[f->c],dye,splits);
    }
}

// A fitted leather cover over the existing six-sided arrow case. Its
// dimensions are in CASE space, including the shortening as gear folds.
static PointOnCape casePoint(const Joint *q,float theta,float y,float offset) {
    float t = (y+.316f)/.518f;
    float a = .108f+.014f*t+offset;
    float b = .088f+.021f*t+offset;
    return (PointOnCape){.posed=transform(q,(V){a*sinf(theta),y,-b*cosf(theta)}),
                         .x=.115f*theta,.y=y};
}

static void fitting(PointOnCape a,PointOnCape b,PointOnCape c,PointOnCape d,Color col,int tag) {
    Vertex ink = {.r=col>>16,.g=col>>8,.b=col,.a=tag};
    writePoint(a,ink); writePoint(b,ink); writePoint(c,ink);
    writePoint(c,ink); writePoint(d,ink); writePoint(a,ink);
}

void dfArrowCase(const Joint *q,const Pose *p,bool forged) {
    enum { Sides=12, Stitches=13 };
    static const struct { float y,raised; Color shade; int metal; } rings[] = {
        {-.328f,-.004f,0x9e4e28,1}, {-.313f,.007f,0xedaa50,1},
        {-.298f,.006f,0x542333,0}, {-.284f,.000f,0x8c4433,0},
        {-.254f,.000f,0x492335,0}, {-.248f,.006f,0xb86436,0},
        {-.217f,.006f,0x693443,0}, {-.211f,.000f,0x733336,0},
        {.094f,.000f,0x452132,0}, {.101f,.008f,0xad5933,0},
        {.134f,.008f,0x5c2630,0}, {.140f,.000f,0x803e31,0},
        {.186f,.000f,0xab5730,1}, {.195f,.008f,0xf3c664,1},
        {.214f,.009f,0x8a3b26,1}, {.228f,-.005f,0,0}
    };
    enum { Panels = (COUNT(rings)-1)*Sides + 2*Stitches + 2 + 6 };
    if (count+Panels*6>ThreadCapacity || p->fold>=.999f) return;
    PointOnCape row[Sides+1] = {0};
    for (int j=0; j<COUNT(rings); ++j) {
        PointOnCape last = {0}, previous = {0};
        for (int i=0; i<=Sides; ++i) {
            float theta = (i-Sides/2)*(2*PI/(float)Sides);
            PointOnCape pt = casePoint(q,theta,rings[j].y,rings[j].raised);
            if (i && j) {
                Color dye = rings[j-1].shade;
                bool band = j==6 || j==10;
                if (band && forged) dye = 0x26747a;
                float value = 1+.16f*sinf(theta+.7f)+.078f*cosf(2*theta);
                fitting(previous,row[i],pt,last,shade(dye,value),rings[j-1].metal ? DFBrass : DFHide);
            }
            previous = row[i];
            row[i] = last = pt;
        }
    }
    for (int s=-1; s<=1; s+=2) {
        for (int i=0; i<Stitches; ++i) {
            float a=s*1.02f, y=-.196f+i*.022f;
            fitting(casePoint(q,a-.049f,y,.002f),casePoint(q,a-.017f,y-.002f,.002f),
                    casePoint(q,a+.049f,y+.012f,.002f),casePoint(q,a+.015f,y+.014f,.002f),
                    0xf1bd7b,DFCloth);
        }
    }
    if (!p->fisher) {
        // The kingfisher's original feather crest takes this spot when earned.
        for (int i=0; i<2; ++i) {
            float w = i ? .31f : .51f, h = i ? .058f : .093f;
            float z = i ? .024f : .016f;
            fitting(casePoint(q,-w,-.048f,z),casePoint(q,0,-.048f-h,z),
                    casePoint(q,w,-.048f,z),casePoint(q,0,-.048f+h,z),
                    i ? (forged ? 0x25d7df : 0x2b5265) : 0xf4b855,i ? DFJewel : DFBrass);
        }
    }
    // Add the perpendicular vanes hidden by the original edge-on feathers.
    for (int k=0; k<3; ++k) {
        float x = k==2 ? .053f : -.053f, z = k%2 ? .048f : -.048f;
        float y = .33f+.053f*k;
        for (int s=-1; s<=1; s+=2) {
            float flutter = (.003f+.005f*p->stride)*sinf(12*p->elapsed+1.71f*k);
            PointOnCape a={.posed=transform(q,(V){x,y+.014f,z}),.x=x,.y=y};
            PointOnCape b={.posed=transform(q,(V){x+s*.039f,y+.095f,z+flutter}),.x=x+s*.039f,.y=y+.095f};
            PointOnCape c={.posed=transform(q,(V){x+s*.044f,y+.147f,z+flutter}),.x=x+s*.044f,.y=y+.147f};
            PointOnCape d={.posed=transform(q,(V){x,y+.134f,z}),.x=x,.y=y+.134f};
            fitting(a,b,c,d,p->fisher ? 0x278bbf : k%2 ? 0xda5141 : 0xffe4ae,DFCloth);
        }
    }
}

static void pennantMark(PointOnCape a,PointOnCape b,PointOnCape c,float light) {
    const PointOnCape pts[] = {a,b,c};
    Stitch mark[3];
    for (int i=0; i<3; ++i) {
        V v = pts[i].posed;
        v.z -= .005f;
        mark[i] = (Stitch){pts[i].x/.257f,(.96f-pts[i].y)/.41f,v};
    }
    for (int s=-1; s<=1; s+=2) {
        Stitch edge[6];
        int n = trimHalf(mark,s,edge);
        Color shadeAtFold = shade(s>0 ? 0xffed9e : 0xf6bb55,.42f+.58f*light);
        for (int j=2; j<n; ++j)
            tri(edge[0].anchor,edge[j-1].anchor,edge[j].anchor,shadeAtFold);
    }
}

static PointOnCape pennant(float x,float z,int side,float along,float down,float time) {
    // The two brass loops stay on the crossbar. Draw the pointed tip
    // as a continuation of the same warp, with no gap along the hem.
    float cut = clamp((down-1.88f)/.51f,0,1);
    float u = (along-.5f)*(1.f-cut);
    float d = down/2.39f;
    float wave = sinf(.51f*x-2.07f*time+4.17f*down+1.11f*u);
    float crease = sinf(9.7f*u+.67f*wave);
    float height = 3.28f-down+d*d*(.064f+.054f*wave);
    float drift = d*(.105f*side*sinf(1.82f*time-2.38f*down)-.08f);
    float fold = z+d*(.26f*wave+.069f*crease+.16f*side);
    return (PointOnCape){.x=.86f*u,.y=down,
        .posed={x+side*(.57f+.86f*u)+drift,height,fold}};
}
bool dfPracticeBanner(float x,float z,int side,float seconds) {
    enum { Wide=10, Long=24 };
    if (appleDisplay.quality<2 || count+Wide*Long*6>ThreadCapacity) return false;
    int first = nv;
    taper(x,-.15f,z,.129f,.065f,3.88f,10,0x533844);
    appleMaterial(first,DFPost);
    first = nv;
    for (int i=0; i<3; ++i)
        taper(x,i ? 3.20f+i*.14f : .66f,z,i ? .108f : .16f,i ? .116f : .15f,.061f,12,0xcf8941);
    taper(x,3.59f,z,.111f,.181f,.157f,10,0xf9c460);
    taper(x,3.747f,z,.181f,.007f,.294f,10,0xffdb7e);
    limb((V){x-side*.09f,3.33f,z},(V){x+side*1.09f,3.33f,z},.046f,.042f,8,0xe1a14f);
    for (int i=0; i<3; ++i)
        taper(x+side*(.18f+i*.39f),3.203f,z,.061f,.061f,.168f,8,0xb76a3c);
    appleMaterial(first,DFBrass);
    PointOnCape last[Wide+1];
    for (int j=0; j<=Long; ++j) {
        float down = j<=20 ? 1.88f*j/20.f : 1.88f+.51f*(j-20)/4.f;
        PointOnCape a = {0}, b = {0};
        for (int i=0; i<=Wide; ++i) {
            float u = i/(float)Wide;
            PointOnCape here = pennant(x,z,side,u,down,seconds);
            if (i && j) {
                bool edge = i==1 || i==Wide || j==2 || j==4 || j==18 || j>=20;
                Color dye = edge ? 0xf2ac51 : j<4 ? 0x91253b : 0xc33746;
                float slope = (here.posed.z-b.posed.z)/.086f;
                float facing = (.916f-.33f*slope*side)/sqrtf(1.f+slope*slope);
                fitting(a,last[i],here,b,shade(dye,.36f+.68f*facing),DFCloth);
                if (j>=6 && j<=15 && i>=3 && i<=8) {
                    pennantMark(a,last[i],here,facing);
                    pennantMark(here,b,a,facing);
                }
            }
            if (j) a = last[i];
            last[i] = b = here;
        }
    }
    return true;
}

// Dress each covered hat with continuous rings fitted to the same neck
// joint as the hair. A strip carries the cloth grain around the back,
// with a narrow rolled edge wherever the underside is exposed.
typedef struct { float rise, radius; Color dye; int surface; } HatBand;
static const HatBand strawBands[] = {
    {1.881f,.313f,0xab7242,DFHide},{1.87f,.556f,0xc58b43,DFCloth},
    {1.88f,.587f,0x925035,DFCloth},{1.893f,.602f,0xdf9b48,DFCloth},
    {1.911f,.598f,0xffdd8c,DFCloth},{1.921f,.582f,0xf7c769,DFCloth},
    {1.941f,.483f,0xe0a349,DFCloth},{1.947f,.473f,0xf7cd78,DFCloth},
    {1.97f,.389f,0xa43238,DFCloth},{1.99f,.389f,0xe45355,DFCloth},
    {2.035f,.378f,0xff7766,DFCloth},{2.041f,.369f,0xf7c268,DFCloth},
    {2.151f,.324f,0xffd480,DFCloth},{2.189f,.262f,0xeab059,DFCloth},
    {2.202f,.196f,0xf9cf7b,DFCloth},{2.207f,.001f,0,0}
};
static const HatBand forestBands[] = {
    {1.895f,.33f,0x194941,DFCloth},{1.896f,.390f,0x217051,DFCloth},
    {1.915f,.399f,0x165847,DFCloth},{1.967f,.393f,0xe59b45,DFCloth},
    {1.979f,.390f,0x185444,DFCloth},{1.997f,.384f,0x27825e,DFCloth},
    {2.08f,.350f,0x32996a,DFCloth},{2.16f,.268f,0x43a476,DFCloth},
    {2.206f,.17f,0x4ab37e,DFCloth},{2.225f,.001f,0,0}
};
static const HatBand mushroomBands[] = {
    {1.836f,.299f,0xddbb8b,DFCloth},{1.86f,.364f,0xfef1dd,DFCloth},
    {1.896f,.385f,0xe6bb92,DFCloth},{1.907f,.536f,0xf6dfbd,DFCloth},
    {1.93f,.588f,0xeeccb1,DFCloth},{1.96f,.6f,0xb22c36,DFHide},
    {2.01f,.555f,0xe23b3a,DFHide},{2.1f,.47f,0xe23b3a,DFHide},
    {2.22f,.25f,0xf04c46,DFHide},{2.25f,.14f,0xfc5843,DFHide},
    {2.26f,.001f,0,0}
};
static const HatBand knitBands[] = {
    {1.845f,.344f,0xa03c48,DFCloth},{1.856f,.4f,0xbf463f,DFCloth},
    {1.876f,.404f,0xe86153,DFCloth},{1.926f,.404f,0xb64842,DFCloth},
    {1.95f,.40f,0xffebc7,DFCloth},{2.04f,.37f,0x4f8fc4,DFCloth},
    {2.13f,.29f,0xf4c04a,DFCloth},{2.22f,.185f,0xdb5246,DFCloth},
    {2.278f,.092f,0xaf383d,DFCloth},{2.307f,.001f,0,0}
};
static const HatBand windmillBands[] = {
    {1.875f,.32f,0x88313d,DFCloth},{1.883f,.395f,0xc52d3f,DFCloth},
    {1.90f,.4f,0xec4739,DFCloth},{1.967f,.399f,0x982e32,DFCloth},
    {1.978f,.390f,0xf9c747,DFCloth},{2.061f,.374f,0xf4b72b,DFCloth},
    {2.077f,.361f,0x3f78c8,DFCloth},{2.147f,.289f,0x4a8ade,DFCloth},
    {2.168f,.234f,0x4f9f62,DFCloth},{2.21f,.085f,0xffb72e,DFBrass},
    {2.237f,.064f,0xffd542,DFBrass},{2.244f,.001f,0,0}
};
static const HatBand umbrellaBands[] = {
    {2.20f,.62f,0xffbf30,DFCloth},{2.28f,.562f,0xffd23f,DFCloth},
    {2.34f,.5f,0xffd846,DFCloth},{2.40f,.41f,0xffda4c,DFCloth},
    {2.452f,.3f,0xffe05b,DFCloth},{2.491f,.173f,0xfedb5d,DFCloth},
    {2.511f,.043f,0xea8a2e,DFBrass},{2.536f,.017f,0,0}
};

// A bent, flattened bill. Join the underside and upper panel along
// the leading edge with a rolled lip. The rim is clear of the eyes.
static void capPeak(const Joint *j,int sides) {
    PointOnCape prev[5];
    for (int i=0; i<=sides; ++i) {
        float arc = (2.f*i/sides-1)*1.014f, s = sinf(arc), c = cosf(arc);
        float edge = 1-s*s*1.29f, high = 1.924f-.018f*s*s;
        PointOnCape last = {0}, below = {0};
        for (int k=0; k<5; ++k) {
            static const float reach[] = {.0f,.231f,.249f,.232f,.0f};
            static const float lift[] = {-.018f,-.044f,-.034f,-.023f,.019f};
            static const Color shade[] = {0xbb5f19,0xd98322,0xffc733,0xffdb52};
            V local = {.376f*s*(1+.38f*reach[k]),high+lift[k],-.02f+.374f*c+edge*reach[k]};
            PointOnCape pt = {.posed=transform(j,local),.x=local.x,.y=local.z};
            if (i && k) fitting(below,prev[k],pt,last,shade[k-1],DFCloth);
            if (i) below = prev[k];
            prev[k] = last = pt;
        }
    }
}

bool dfHatShell(const Joint *j,int id) {
    const HatBand *bands;
    int rows;
    switch (id) {
    case STRAW_HAT: bands = strawBands; rows = COUNT(strawBands); break;
    case FEATHER_CAP: bands = forestBands; rows = COUNT(forestBands); break;
    case TOADSTOOL_HAT: bands = mushroomBands; rows = COUNT(mushroomBands); break;
    case COZY_HAT: bands = knitBands; rows = COUNT(knitBands); break;
    case PROPELLER_CAP: bands = windmillBands; rows = COUNT(windmillBands); break;
    case BROLLY_HAT: bands = umbrellaBands; rows = COUNT(umbrellaBands); break;
    default: return false;
    }
    V head = transform(j,(V){0,1.92f,0});
    int quality = dist(eye.x-head.x,eye.z-head.z)<7.5f ? appleDisplay.quality : 0;
    if (quality<2 && id!=PROPELLER_CAP) return false;
    bool canopy = id==BROLLY_HAT;
    int sides = canopy ? (quality>=2 ? 42 : 21) : quality>=3 ? 36 : quality>=2 ? 24 : 12;
    int panels = (rows-1)*sides + (id==PROPELLER_CAP ? 2*sides : 0);
    if (count+panels*6>ThreadCapacity) return false;
    PointOnCape previous[42+1];
    for (int k=0; k<rows; ++k) {
        PointOnCape last = {0}, below = {0};
        for (int i=0; i<=sides; ++i) {
            float arc = i*(2*PI/sides);
            float x = sinf(arc), z = cosf(arc);
            float r = bands[k].radius, h = bands[k].rise;
            float fold = 0;
            if (canopy) {
                float seam = arc*7;
                fold = .5f-.5f*cosf(seam);
                h += .067f*fold*r;
                r *= 1-.052f*fold;
            }
            V pos = {r*x,h,-.02f+r*z};
            PointOnCape pt = {.posed=transform(j,pos),.x=.331f*arc,.y=h-.27f*r};
            if (k && i) {
                float light = .892f+.093f*z-.143f*x+.086f*k/(rows-1);
                if (canopy) light -= .115f*fold;
                if (id==TOADSTOOL_HAT && k==3 && i%2) light *= .85f;
                fitting(below,previous[i],pt,last,shade(bands[k-1].dye,light),bands[k-1].surface);
            }
            if (k) below = previous[i];
            previous[i] = last = pt;
        }
    }
    if (id==PROPELLER_CAP) capPeak(j,sides/2);
    return true;
}
