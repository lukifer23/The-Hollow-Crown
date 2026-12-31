#include "DFCloth.h"
#include "DFMetalGL.h"
#include <assert.h>

// Only close garments carry pattern coordinates. All other world meshes
// retain their compact position and paint format.
enum { ThreadCapacity = 8192*3 };
static Vertex garment[ThreadCapacity];
static int16_t pattern[ThreadCapacity][2];
static int count;
void dfClothClear(void) { count = 0; }

int dfClothSubmit(void) {
    _Static_assert(sizeof(Vertex)==16 && sizeof pattern[0]==4,"Metal garment layout");
    dfMetalDrawCloth(garment,pattern,count);
    return count/3;
}

// Work in the clothing pattern, never screen or world coordinates. The
// clasp stays pinned. The low edge is free to twist after the shoulders.
// Plate, hood and wrist geometry continues to follow its rigid joints.
DFDrape dfDrape(const Rig *r,const Pose *p,int quality) {
    if (quality<2 || !p->fineKit) return (DFDrape){0};
    const Joint *cape = r->pose+CAPE;
    float drag = clamp(.55f*p->drape.x+.36f*p->turnSpeed,-1,1);
    float wind = clamp(p->crosswind,-1.6f,1.6f);
    float pace = clamp(p->stride,0,1);
    float load = clamp(.15f+.51f*pace+.18f*p->airborne+.22f*fabsf(drag)+
                       .31f*fabsf(wind)+.21f*fabsf(p->drape.z),.09f,1);
    // Limit the extra travel wherever fabric is resting on a rigid surface.
    if (p->seated || p->riding || p->atTable) load *= .35f;
    return (DFDrape){
        .across=cape->x,.up=cape->y,.forward=cape->z,
        .wave=5.80f*p->elapsed,.ripple=9.36f*p->elapsed,
        .swing=pace*sinf(p->phase-.93f),.load=load,
        .curl=pace*cosf(2*p->phase-.47f),.drag=drag,.gust=wind,
        .lift=clamp(.50f*p->land+.29f*p->airborne,0,1),
        .splits=quality>=3 ? 2 : 1
    };
}

V dfClothPoint(const DFDrape *c,V world,float x,float y) {
    if (!c->splits || y>=1.30f) return world;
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
