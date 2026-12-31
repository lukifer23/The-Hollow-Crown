#include "DFMeadow.h"
#include "DFTracks.h"
#include "../../src/render/roads.h"
#include "hillside.h"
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
void dfMeadowMesh(unsigned form, DFPlantMesh *mesh) {
    memset(mesh,0,sizeof *mesh);
    if (form == DFFern) fern(mesh);
    else if (form == DFDaisy) daisy(mesh);
    else {
        for (int j=0; j<8; ++j) {
            float t = j/7.f;
            blade(mesh,2.4f*j,.063f+.205f*t,.323f-.187f*t+.048f*sinf(17*t),.026f+.011f*t,
                  j % 3 == 0 ? 0xa6bf55 : j&1 ? 0x699a43 : 0x81b04c);
        }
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
