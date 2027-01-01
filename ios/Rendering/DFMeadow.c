#include "DFMeadow.h"
#include "DFJoinery.h"
#include "standing.h"
#include "DFTracks.h"
#include "DFMaterials.h"
#include "../../src/render/roads.h"
#include "hillside.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

// Reusable three-dimensional silhouettes. Bend values follow the stem,
// so a leaf stays attached and all petals ride the same moving calyx.
static int point(DFPlantMesh *mesh, float x, float y, float z, Color color, float flex) {
    if (mesh->points >= COUNT(mesh->point)) abort();
    int n = mesh->points++;
    mesh->point[n] = (DFPlantPoint){x,y,z,color >> 16,color >> 8,color,roundf(flex*255)};
    return n;
}
static void face(DFPlantMesh *mesh, int a, int b, int c) {
    if (mesh->indices + 3 > COUNT(mesh->index)) abort();
    uint16_t *t = mesh->index + mesh->indices;
    t[0] = a; t[1] = b; t[2] = c;
    mesh->indices += 3;
}

static void blade(DFPlantMesh *m, float angle, float reach, float h, float w, Color green) {
    float u = cosf(angle), v = sinf(angle);
    int a = point(m,.16f*reach*u-w*v,-.047f,.16f*reach*v+w*u,shade(green,.52f),0);
    int b = point(m,.16f*reach*u+w*v,-.047f,.16f*reach*v-w*u,shade(green,.64f),0);
    int c = point(m,.44f*reach*u-.68f*w*v,h*.69f,.44f*reach*v+.68f*w*u,green,.28f);
    int d = point(m,.44f*reach*u+.68f*w*v,h*.69f,.44f*reach*v-.68f*w*u,shade(green,.91f),.28f);
    int e = point(m,reach*u,h,reach*v,shade(green,1.32f),.85f);
    face(m,a,b,c); face(m,c,b,d); face(m,c,d,e);
}

// Three reclining fronds. Each pair of leaflets starts at the rachis
// and folds upward. Root tips on hillsides penetrate the ground slightly.
static void fern(DFPlantMesh *m) {
    for (int i=0; i<3; ++i) {
        float a = i*2.12f, u = cosf(a), v = sinf(a);
        float length = .37f+.059f*i, height = .29f-.035f*i;
        Color paint = i == 2 ? 0x64a03f : i ? 0x438740 : 0x82ab42;
        int lastL = 0, lastR = 0;
        for (int j=0; j<=4; ++j) {
            float t = j*.25f, r = t*length, y = -.048f + height*t*(2.91f-1.72f*t);
            float w = .014f-.008f*t, bend = t*t*.69f;
            Color c = shade(paint,.58f+.6f*t);
            int left = point(m,r*u-w*v,y,r*v+w*u,c,bend);
            int right = point(m,r*u+w*v,y,r*v-w*u,c,bend);
            if (j) {
                face(m,lastL,lastR,left); face(m,left,lastR,right);
                float span = .105f-.077f*t*t;
                for (int side=-1; side<=1; side+=2) {
                    int outer = point(m,(r+.017f)*u-side*span*v,y+.043f,(r+.017f)*v+side*span*u,
                                      shade(paint,1.28f),bend);
                    int mid = point(m,(r-.065f)*u-side*span*.68f*v,y-.006f,(r-.065f)*v+side*span*.68f*u,
                                    shade(c,1.08f),bend*.66f);
                    int from = side < 0 ? lastR : lastL, to = side < 0 ? right : left;
                    face(m,from,to,mid); face(m,mid,to,outer);
                }
            }
            lastL = left; lastR = right;
        }
        int tip = point(m,(length+.08f)*u,height*1.19f-.075f,(length+.08f)*v,shade(paint,1.3f),.81f);
        face(m,lastL,lastR,tip);
    }
}

static void daisy(DFPlantMesh *m) {
    for (int j=0; j<4; ++j)
        blade(m,2.4f*j,.149f+.026f*j,.24f-.032f*j,.051f,j&1 ? 0x659f45 : 0x8bb141);
    int root = point(m,-.014f,-.046f,0,0x3a7035,0);
    int neck = point(m,.012f,.342f,.025f,0x799837,.94f);
    int base = point(m,.014f,-.046f,.013f,0x69963a,0);
    int top = point(m,.031f,.342f,.035f,0xbac04b,.94f);
    face(m,root,base,neck); face(m,base,top,neck);
    // The crossing ribbon keeps the stem visible edge-on.
    root = point(m,.011f,-.046f,-.016f,0x4a7237,0);
    int edge = point(m,.024f,.342f,.018f,0x90a140,.94f);
    face(m,root,base,edge); face(m,base,top,edge);
    int pollen = point(m,.022f,.387f,.03f,0xffd342,.94f);
    int ring[6];
    for (int i=0; i<6; ++i) {
        float a = i*PI/3, u = cosf(a), v = sinf(a);
        float lift = .381f+.029f*u;
        ring[i] = point(m,.022f+.035f*u,.35f+.01f*u,.03f+.035f*v,0xe68b2a,.94f);
        int l = point(m,.022f+.084f*u-.041f*v,lift-.017f,.03f+.084f*v+.041f*u,0xffefcb,.94f);
        int r = point(m,.022f+.084f*u+.041f*v,lift-.017f,.03f+.084f*v-.041f*u,0xfffbe2,.94f);
        int end = point(m,.022f+.121f*u,lift,.03f+.121f*v,0xfffce6,.94f);
        int fold = point(m,.022f+.077f*u,lift-.034f,.03f+.077f*v,0xe3c377,.94f);
        face(m,neck,l,fold); face(m,neck,fold,r);
        face(m,fold,l,end); face(m,fold,end,r);
    }
    for (int i=0; i<6; ++i) {
        face(m,neck,ring[i],ring[(i+1)%6]);
        face(m,ring[i],pollen,ring[(i+1)%6]);
    }
}
// One hanging spray. The central crease stays high and catches snow.
// Offset the two edges and fan the younger shoots out from that crease
// so they keep their silhouette from below and from the side.
static void needles(DFPlantMesh *m, V start, V end, float width, float light) {
    V v={end.x-start.x,end.y-start.y,end.z-start.z};
    float inv=width/hypotf(v.x,v.z);
    float dx=-v.z*inv, dz=v.x*inv;
    float x=start.x+.52f*v.x, y=start.y+.52f*v.y, z=start.z+.52f*v.z;
    int a=point(m,start.x,start.y,start.z,shade(0x747474,light),.3f);
    int left=point(m,x+dx,y-width*.41f,z+dz,shade(0x959595,light),.36f);
    int right=point(m,x-dx,y-width*.61f,z-dz,shade(0x727272,light),.18f);
    int ridge=point(m,x,y+width*.34f,z,shade(0xbebebe,light),.88f);
    int tip=point(m,end.x,end.y,end.z,shade(0xcecece,light),.54f);
    face(m,a,left,ridge); face(m,ridge,left,tip);
    face(m,a,ridge,right); face(m,ridge,tip,right);
}

static void firBough(DFPlantMesh *m) {
    // Local x runs toward the outer point of a five-lobed tier.
    // Inward ends overlap the opaque cone along the full growth range.
    needles(m,(V){-.27f,.71f,0},(V){.56f,-1.45f,0},.184f,1.f);
    for (int i=0;i<4;i++) for (int side=-1;side<=1;side+=2) {
        float step=i+.16f*side;
        float x=-.214f+step*.156f, y=.47f-step*.445f;
        float span=.338f-step*.055f;
        V from={x,y,0}, to={x+.38f,y-.927f+.04f*side,side*span};
        needles(m,from,to,.116f-.0135f*i,.93f+.035f*i+.052f*side);
    }
}

// The broad leaves have full shoulders around a raised vein and a
// narrow tip. Twist the two sides in opposite directions as the vein
// descends, with the brightest color along the new growth.
static void leaf(DFPlantMesh *m, V a, V b, float width, float light) {
    V v={b.x-a.x,b.y-a.y,b.z-a.z};
    float inv=width/hypotf(v.x,v.z);
    float dx=-v.z*inv, dz=v.x*inv;
    int vein=point(m,a.x,a.y,a.z,shade(0x858585,light),.31f);
    int left=vein,right=vein;
    for (int i=0;i<2;i++) {
        float t=i ? .701f : .328f, w=i ? .91f : 1;
        float x=a.x+t*v.x, y=a.y+t*v.y, z=a.z+t*v.z;
        int l=point(m,x+dx*w,y-width*(.32f-.21f*i),z+dz*w,shade(0x999999,light),.36f);
        int r=point(m,x-dx*w,y-width*(.11f+.33f*i),z-dz*w,shade(0x808080,light),.21f);
        int mid=point(m,x,y+width*.34f,z,shade(0xc6c6c6,light),.89f);
        if (i) {
            face(m,vein,left,l);
            face(m,vein,r,right);
        }
        face(m,vein,l,mid);
        face(m,vein,mid,r);
        left=l; right=r; vein=mid;
    }
    int tip=point(m,b.x,b.y,b.z,shade(0xbfbfbf,light),.46f);
    face(m,vein,left,tip);
    face(m,vein,tip,right);
}

static void leafSpray(DFPlantMesh *m) {
    leaf(m,(V){-.26f,.13f,0},(V){.515f,-.21f,0},.168f,1.f);
    for (int i=0;i<3;i++) for (int side=-1;side<=1;side+=2) {
        float step=i+.21f*side;
        float x=-.17f+.172f*step, y=.098f-.078f*step;
        float span=.357f-.053f*step;
        V from={x,y,0}, to={x+.188f+step*.046f,y-.194f+.088f*side,side*span};
        leaf(m,from,to,.126f-.0115f*i,.96f+.046f*i+.046f*side);
    }
}

void dfMeadowMesh(unsigned form, DFPlantMesh *mesh) {
    memset(mesh,0,sizeof *mesh);
    if (form == DFFirSpray) firBough(mesh);
    else if (form == DFLeafSpray) leafSpray(mesh);
    else if (form == DFFern) fern(mesh);
    else if (form == DFDaisy) daisy(mesh);
    else {
        for (int j=0; j<8; ++j) {
            float t = j/7.f;
            blade(mesh,2.4f*j,.063f+.205f*t,.323f-.187f*t+.048f*sinf(17*t),.026f+.011f*t,
                  j % 3 == 0 ? 0xa6bf55 : j&1 ? 0x699a43 : 0x81b04c);
        }
    }
}

// A crown's mesh keeps its own tips. Capture them once, while building
// the resident village or a terrain page. The same selection then follows
// the parent through page eviction, frustum culling and camera cutaways.
static DFTreeTips village[CANOPY];
static struct {
    DFTreeTips *out;
    Tree tree;
} recording;
#if defined(DF_REPLAY_AUDIT)
static int firstCorner;
static bool verifyTrees;
static unsigned checked;
unsigned dfCheckTreeTips(bool checking) {
    verifyTrees=checking;
    if (checking) checked=0;
    return checked;
}
#endif

void dfTreeBegin(DFTreeTips *tips, Tree tree, float y) {
#if defined(DF_REPLAY_AUDIT)
    assert(!recording.out);
    firstCorner=nv;
#endif
    recording.out=tips;
    recording.tree=tree;
    tips->ground=y;
    tips->count=0;
}
void dfVillageBegin(int id, Tree t, float y) {
    dfTreeBegin(&village[id],t,y);
}
void dfTreeEnd(void) {
#if defined(DF_REPLAY_AUDIT)
    if (verifyTrees && recording.out) {
        const DFTreeTips *set=recording.out;
        Tree t=recording.tree;
        if (t.kind<=TREE_PLUM && t.kind!=TREE_BOULDER) assert(set->count);
        for (unsigned i=0;i<set->count;i++) {
            DFTreeTip tip=set->tip[i];
            int j=firstCorner;
            for (;j<nv;j++) {
                Vertex v=verts[j];
                if (fabsf(v.x-t.x-tip.x/1024.f)<.0005f &&
                    fabsf(v.y-set->ground-tip.y/1024.f)<.0005f &&
                    fabsf(v.z-t.z-tip.z/1024.f)<.0005f) break;
            }
            assert(j<nv);
            ++checked;
        }
    }
#endif
    recording.out=NULL;
}

void dfTreeTip(V p, Color c) {
    DFTreeTips *tips=recording.out;
    if (!tips) return;
    Tree t=recording.tree;
    float dx=p.x-t.x, dz=p.z-t.z;
    float r=dx*dx+dz*dz;
    // Skip branches that turn back into the trunk. Offsets from the
    // trunk keep even the outermost page accurate to a millimetre.
    if (r<.25f*t.size*t.size) return;
    if (tips->count>=COUNT(tips->tip)) abort();
    tips->tip[tips->count++]=(DFTreeTip){
        .x=roundf(dx*1024),.y=roundf((p.y-tips->ground)*1024),.z=roundf(dz*1024),
        .r=c>>16,.g=c>>8,.b=c
    };
}

enum { CrownKinds=DFPlantForms-DFMeadowForms };
static struct {
    const Frustum *lens;
    float reach;
    unsigned count[CrownKinds];
    DFGroundPlant sprays[CrownKinds][DFPlantBatch];
} crowns;

void dfCanopyBegin(const Frustum *lens, int quality) {
    crowns.lens=quality>=2 ? lens : NULL;
    // The farthest corner is 22.63 m from the page center. Finish
    // shrinking before the field switches to its 40 m middle tier.
    crowns.reach=quality>=3 ? 17.f : 13.5f;
    memset(crowns.count,0,sizeof crowns.count);
}

void dfCanopyTree(Tree t, const DFTreeTips *tips) {
    const Frustum *lens=crowns.lens;
    if (!lens || !tips->count) return;
    float dx=t.x-lens->eye.x, dz=t.z-lens->eye.z;
    float d2=dx*dx+dz*dz;
    if (d2>=crowns.reach*crowns.reach) return;
    float fade=fminf(dfTreeClearance(),clamp((crowns.reach-sqrtf(d2))*.22f,0,1));
    fade=fade*fade*(3-2*fade);
    if (fade<.01f) return;
    bool pine=t.kind<2 || t.kind==TREE_CEDAR;
    int form=(pine ? DFFirSpray : DFLeafSpray)-DFMeadowForms;
    float h=t.size;
    for (unsigned i=0;i<tips->count && crowns.count[form]<DFPlantBatch;i++) {
        DFTreeTip p=tips->tip[i];
        float u=p.x/1024.f, v=p.z/1024.f, y=tips->ground+p.y/1024.f;
        // Place the taper well within the branch at the smallest scale.
        // The fir template follows the side of the cone to its hem.
        float x=t.x+u*(pine ? .55f : .935f), z=t.z+v*(pine ? .55f : .935f);
        if (pine) y+=1.24f*h;
        // A fringe keeps nearby casters just outside the camera.
        int j=0;
        float margin=(pine ? 2.33f : 1.07f)*h+1.15f;
        for (;j<6;j++) {
            Halfspace p=lens->side[j];
            if (p.normal.x*x+p.normal.y*y+p.normal.z*z+p.offset < -margin) break;
        }
        if (j!=6) continue;
        float vary=.987f+.066f*sinf(i*2.38f+t.x*.31f+t.z*.69f);
        float scale=fade*vary*(pine ? 1.f : h/sqrtf(u*u+v*v));
        float value=1.f/(pine ? 158.f : 166.f);
        crowns.sprays[form][crowns.count[form]++]=(DFGroundPlant){
            .root={x,y,z,h*fade},
            .pose={scale*u,scale*v,0,0},
            .tint={p.r*value,p.g*value,p.b*value,pine ? -DFFir : -DFLeaves}
        };
    }
}
void dfCanopyVillage(int id, Tree tree) { dfCanopyTree(tree,&village[id]); }

void dfCanopyFinish(void) {
    crowns.lens=NULL;
    for (int k=0;k<CrownKinds;k++) {
        if (!crowns.count[k]) continue;
        unsigned triangles=dfMetalDrawMeadow(DFMeadowForms+k,crowns.sprays[k],crowns.count[k]);
        stats.tris+=(int)triangles;
        stats.closeTris+=(int)triangles;
        if (triangles) ++stats.calls;
        crowns.count[k]=0;
    }
}

// Cache independent, world-aligned 8 m squares. Integer state is local
// to the renderer. Walking, panning and cache eviction cannot consume
// gameplay randomness or move a plant on the return trip.
enum { Side = DFPlantSide, Slots = 8 };
static DFPlantPatch cache[Slots][Slots];
static DFGroundPlant visible[DFMeadowForms][DFPlantBatch];

static float jitter(uint32_t *state) {
    *state = *state*1664525u + 1013904223u;
    return (*state >> 8) * (1.f/16777216.f);
}
// Clip the long country lane list once per patch. Keep the complete
// survey as the fallback for unusually dense intersections.
static void plantingPaths(Parcel *path, int area, int x, int z) {
    nearbyRoads(path,area,x,z);
    if (area!=FIELD || path->n<0) return;
    for (int i=0; i<nlanes; ++i) {
        const Track *t = lanes+i;
        float r = t->radius+.12f;
        for (int k=1; k<t->count; ++k) {
            Point a = t->path[k-1], b = t->path[k];
            if ((a.x < x-r && b.x < x-r) || (a.x > x+Side+r && b.x > x+Side+r) ||
                (a.z < z-r && b.z < z-r) || (a.z > z+Side+r && b.z > z+Side+r)) continue;
            if (path->n == COUNT(path->roads)) {
                path->n = -1;
                return;
            }
            path->roads[path->n++] = (Verge){a,b,r};
        }
    }
}
static bool grassland(int area, const Parcel *path, float x, float z, int *district) {
    if (onLocalRoad(path,x,z)) return false;
    if (area != FIELD)
        return dist(x,z-25) < 57 && !landscapeBlocks(area,x,z,.28f,0);
    if (path->n<0 && onLane(x,z,.12f)) return false;
    int i = blockX(x), j = blockZ(z);
    if (villageBlock(i,j)) {
        if (greyDepth(x,z) > -.39f || fabsf(x-road(z)) < 2.21f ||
            (dist(x-POND_X,z-POND_Z) < 4 && dist((x-POND_X)/(POND_WIDE+.4f),(z-POND_Z)/(POND_DEEP+.4f)) < 1) ||
            dist(x-8,z-69) < 4.3f || dist(x+3,z-1) < 2.2f) return false;
        for (int h=0; h<nhouses; ++h)
            if (fabsf(x-houses[h].x) < houses[h].w+.36f && fabsf(z-houses[h].z) < houses[h].d+.42f) return false;
        return true;
    }
    // Every far district already has a survey of viable 2 m planting
    // squares. Respect those clearings, then test our finer positions.
    const Relief *p = reliefAt(i,j);
    if (!p) return false;
    int col = (int)((x-i*FIELD_CELL)*.5f), row = (int)((z-(j*FIELD_CELL+HEART_Z))*.5f);
    if ((unsigned)col >= 16 || (unsigned)row >= 16 || !(p->verge[row] & (1u<<col))) return false;
    if (greyDepth(x,z) > -.26f) return false;
    *district = districtAt(x,z);
    return !(*district == 1 && x > 34 && x < 93 && z > -91 && z < -47);
}

const DFPlantPatch *dfMeadowPatch(int area, int i, int j) {
    DFPlantPatch *p = &cache[(unsigned)j%Slots][(unsigned)i%Slots];
    if (p->i == i && p->j == j && p->area == area+1) return p;
    p->area = area+1; p->i = i; p->j = j; p->count = 0;
    Parcel path;
    plantingPaths(&path,area,Side*i,Side*j);
    // The river coffer is a permanent solid, even after the reward.
    // Leave enough room for the outer fronds to sway past the lock.
    DFObjectBounds casework;
    const float width=Side;
    bool river=area==FIELD && fabsf(sites[CHEST].x-(i+.5f)*width)<width*.5f+2 &&
               fabsf(sites[CHEST].z-(j+.5f)*width)<width*.5f+2 &&
               dfSiteBounds(area,CHEST,&casework,1)==1;
    uint32_t state = 0xd112e76bu ^ (unsigned)i*0xe91ccfd5u ^ (unsigned)j*0xabd61u ^ (unsigned)area*0x630ceb3du;
    for (int k=0; k<Side*Side; ++k) {
        // A millimetre at each edge prevents float rounding into a
        // neighbour at the far end of the salt road.
        float x = i*Side + k%Side + (.001f+.998f*jitter(&state));
        float z = j*Side + k/Side + (.001f+.998f*jitter(&state));
        int d = 0;
        if (!grassland(area,&path,x,z,&d)) continue;
        bool forest = area == BLACKROOT || area == BELLBOUGH || d == 2 || d == 7 || d == 10;
        bool winter = area == SPINE;
        bool court = area == FIELD && fabsf(x)<15 && z>-19 && z<20;
        // Flowering drifts and shadier streaks span patch boundaries.
        float drift = sinf(x*.59f+z*.78f) + cosf(z*1.24f-x*.41f);
        float q = jitter(&state);
        if (q < (court ? .56f : winter ? .73f : .19f) - .11f*drift) continue;
        float pick = jitter(&state);
        unsigned form = winter ? DFGrass :
                        pick < (forest ? .32f : .066f) ? DFFern :
                        pick > .96f-.11f*fmaxf(0,drift-.56f) ? DFDaisy : DFGrass;
        float scale = (.64f+.52f*jitter(&state))*(court ? .62f : 1);
        float angle = jitter(&state)*2*PI;
        float height = scale*(.71f+.41f*jitter(&state));
        float brightness = .8f+.27f*jitter(&state);
        DFLightVector paint = forest ? (DFLightVector){.56f,.88f,1.49f,1} :
                              winter ? (DFLightVector){.65f,.85f,1.44f,1} :
                              d == 1 || d == 8 || d == 15 || area == WINDMERE ?
                              (DFLightVector){1.33f,.97f,.82f,1} : (DFLightVector){1,1,1,1};
        paint *= brightness;
        paint.w = form == DFFern ? .38f : .78f;
        if (area==FIELD && dfOnDoorstep(x,z)) continue;
        // Consume the full seed sequence before omitting a plant.
        if (river) {
            float reach=(form==DFFern ? .59f : form==DFDaisy ? .22f : .36f)*scale+.06f;
            if (fabsf(x-casework.x)<casework.w+reach && fabsf(z-casework.z)<casework.d+reach)
                continue;
        }
        float y = countryGround(area,x,z);
        p->form[p->count] = form;
        p->plants[p->count++] = (DFGroundPlant){{x,y,z,height},{scale*cosf(angle),scale*sinf(angle),0,0},paint};
    }
    return p;
}

static void submit(int form, int count) {
    unsigned triangles = dfMetalDrawMeadow(form,visible[form],count);
    stats.tris += (int)triangles;
    if (triangles) ++stats.calls;
}

void dfMeadow(const Game *g, int area, const Frustum *lens, int quality, float snow) {
    if (quality < 2 || !outside(area) || area == MARCH) return;
    const V eyePos = lens->eye;
    const float range = quality == 3 ? 20 : 15;
    int count[DFMeadowForms] = {0};
    const float span = Side;
    const int x0 = fieldFloor((eyePos.x-range)/span), x1 = fieldFloor((eyePos.x+range)/span);
    const int z0 = fieldFloor((eyePos.z-range)/span), z1 = fieldFloor((eyePos.z+range)/span);
    for (int j=z0; j<=z1; ++j) for (int i=x0; i<=x1; ++i) {
        float u = fmaxf(fabsf(eyePos.x-(i+.5f)*span)-.5f*span,0);
        float v = fmaxf(fabsf(eyePos.z-(j+.5f)*span)-.5f*span,0);
        if (u*u+v*v >= range*range) continue;
        const DFPlantPatch *p = dfMeadowPatch(area,i,j);
        for (int k=0; k<p->count; ++k) {
            DFGroundPlant plant = p->plants[k];
            float x = plant.root.x, y = plant.root.y, z = plant.root.z;
            float dx = x-eyePos.x, dy = y-eyePos.y, dz = z-eyePos.z;
            float d2 = dx*dx+dy*dy+dz*dz;
            if (d2 >= range*range) continue;
            // Pad the eye frustum for sway and off-screen shadows.
            int side = 0;
            for (; side<6; ++side) {
                Halfspace s = lens->side[side];
                if (s.normal.x*x+s.normal.y*y+s.normal.z*z+s.offset < -1.47f) break;
            }
            if (side < 6) continue;
            int form = p->form[k];
            float fade = clamp((range-sqrtf(d2))*.217f,0,1);
            fade = fade*fade*(3-2*fade);
            if (form == DFDaisy) fade *= 1-clamp(snow*1.85f,0,1);
            if (fade <= .005f) continue;
            plant.root.w *= fade*(1-.68f*snow);
            plant.pose.x *= fade; plant.pose.y *= fade;
            plant.tint.w *= plant.root.w;
            if (area == g->p.area && fabsf(g->y)<.54f) {
                float a = x-g->p.x, b = z-g->p.z;
                float contact = fmaxf(0,1-2.1f*(a*a+b*b));
                // The plant stays bent for a short time after a boot
                // has passed. Use the same displaced stem in shadow maps.
                if (a*a+b*b<16.f) {
                    float dx,dz;
                    float load = dfTreadPressure(x,z,&dx,&dz);
                    if (load>contact) {
                        a = dx; b = dz; contact = load;
                    }
                }
                plant.pose.z = a*contact*.81f*plant.root.w;
                plant.pose.w = b*contact*.81f*plant.root.w;
                plant.root.w *= 1-.73f*contact;
            }
            visible[form][count[form]++] = plant;
            if (count[form] == DFPlantBatch) {
                submit(form,count[form]);
                count[form] = 0;
            }
        }
    }
    for (int k=0; k<DFMeadowForms; ++k)
        if (count[k]) submit(k,count[k]);
}
