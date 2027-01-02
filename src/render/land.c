#include "dungeon.h"
#include "joinery.h"
#include "wildflowers.h"
#if defined(DF_IOS_PORT)
#include "DFJoinery.h"
#endif
#include <assert.h>
#include <stdlib.h>
#if defined(__APPLE__)
#include "DFMeadow.h"
// Mark the geometry itself. Fishing gear, mist, bridge planks and
// floating debris keep their own materials even when touching a sheet.
void appleWater(int first) {
    appleMaterial(first,DFWaterSurface);
}
// Only the upper face of a trough or pond catches the sky. The box
// builder offsets coincident faces by up to three millimetres.
void appleWaterLevel(int first, float y) {
    for (int i = first; i + 2 < nv; i += 3) {
        Vertex *v = verts + i;
        if (fabsf(v[0].y - y) < .004f && fabsf(v[1].y - y) < .004f &&
            fabsf(v[2].y - y) < .004f)
            v[0].a = v[1].a = v[2].a = DFWaterSurface;
    }
}

// Static mesh vertices carry three bend weights. The root stays anchored
// while the shoulder and tip follow the weather in both Metal passes.
static Vertex bladePoint(V p, Color color, int weight) {
    return (Vertex){p.x, p.y, p.z, color >> 16, color >> 8, color, DFGrassRoot + weight};
}
void meadowBlade(V foot, V head, float dx, float dz, Color color) {
    if (nv + 9 > COUNT(verts)) abort();
    V shoulder = {foot.x + .31f*(head.x-foot.x), foot.y + .61f*(head.y-foot.y),
                  foot.z + .31f*(head.z-foot.z)};
    V a = {foot.x-dx, foot.y, foot.z-dz}, b = {foot.x+dx, foot.y, foot.z+dz};
    V c = {shoulder.x+.57f*dx, shoulder.y, shoulder.z+.57f*dz};
    V d = {shoulder.x-.57f*dx, shoulder.y, shoulder.z-.57f*dz};
    Vertex baseL = bladePoint(a,shade(color,.52f),0);
    Vertex baseR = bladePoint(b,shade(color,.67f),0);
    Vertex bendR = bladePoint(c,shade(color,.98f),1);
    Vertex bendL = bladePoint(d,shade(color,.91f),1);
    Vertex tip = bladePoint(head,shade(color,1.23f),3);
    Vertex *v = verts + nv;
    v[0] = baseL; v[1] = baseR; v[2] = bendR;
    v[3] = bendR; v[4] = bendL; v[5] = baseL;
    v[6] = bendL; v[7] = bendR; v[8] = tip;
    nv += 9;
}

// Keep the original heads, colour and seed order. The five folded petals
// and the pollen share corners to stay within the landscape index budget.
void meadowFlower(V base, float height, float lift, Color color) {
    if (nv + 17*3 > COUNT(verts)) abort();
    float angle = 1.87f*base.x+.79f*base.z, x = base.x, y = base.y + height, z = base.z;
    V heart = {x,y,z};
    Vertex core = bladePoint(heart,color == 0xffbf41 ? 0xc4672d : 0xfcc342,3);
    Vertex rim[5];
    for (int k=0; k<5; ++k) {
        float a = angle + k*(2*PI/5);
        rim[k] = bladePoint((V){x+.039f*cosf(a),y-.021f,z+.039f*sinf(a)},shade(color,.83f),3);
    }
    Vertex *t = verts + nv;
    for (int k=0; k<2; ++k) {
        float dx = k ? .016f : 0, dz = k ? 0 : .016f;
        *t++ = bladePoint((V){x-dx,base.y,z-dz},0x446f3d,0);
        *t++ = bladePoint((V){x+dx,base.y,z+dz},0x709342,0);
        *t++ = core;
    }
    for (int k=0; k<5; ++k) {
        float a = angle + (k+.5f)*(2*PI/5), u = cosf(a), v = sinf(a);
        float tip = y + lift*(.55f+.29f*u+.15f*(k%2));
        float r = lift > .14f ? .076f : .129f;
        Vertex left = bladePoint((V){x+r*u-.041f*v,tip,z+r*v+.041f*u},shade(color,1.13f),3);
        Vertex right = bladePoint((V){x+r*u+.041f*v,tip-.017f,z+r*v-.041f*u},color,3);
        *t++ = core; *t++ = rim[k]; *t++ = rim[(k+1)%5];
        // Reverse the last edge of each preceding triangle so the
        // district packer needs just one new corner on either side.
        *t++ = rim[(k+1)%5]; *t++ = rim[k]; *t++ = left;
        *t++ = left; *t++ = rim[k]; *t++ = right;
    }
    nv = (int)(t-verts);
}

// Form a scalloped bough with an underside and a folded outer edge.
// Adjacent layers rotate independently around the trunk.
static void pineSpray(float x, float y, float z, float r, float h, float seed, Color col, bool close) {
    int first = nv;
    const int sides = 16, step = close ? 1 : 2;
    V rim[sides], crown[sides], top = {x+.034f*h*sinf(seed),y+h,z+.04f*h*cosf(seed)};
    for (int k=0;k<sides;k+=step) {
        float angle = seed + k*(2.f*PI/sides), dx = cosf(angle), dz = sinf(angle);
        float wave = sinf(angle*3 + seed);
        float radius = r*((k & 1 ? .73f : 1.f)+wave*.056f);
        float drop = (k & 1 ? .087f : -.052f)*h + wave*.032f*h;
        rim[k] = (V){x+radius*dx,y+drop,z+radius*dz};
        crown[k] = (V){x+radius*.59f*dx,y+h*.325f+drop*.4f,z+radius*.59f*dz};
    }
    for (int k=0;k<sides;k+=step) {
        int j=(k+step)%sides;
        float light = .94f + .105f*(rim[k].x-x)/r + (k & 1 ? .07f : -.04f);
        if (!close) {
            tri(rim[k], rim[j], top, shade(col, light));
            Color tip = shade(col, 1.27f);
            verts[nv-1].r = tip >> 16;
            verts[nv-1].g = tip >> 8;
            verts[nv-1].b = tip;
            continue;
        }
        if (!(k&1)) dfTreeTip(rim[k],shade(col,light));
        tri(rim[k],rim[j],(V){x,y+.15f*h,z},shade(col, .62f*light));
        quad(rim[k],crown[k],crown[j],rim[j],shade(col,light));
        tri(crown[k],top,crown[j],shade(col,light*1.13f));
    }
    appleMaterial(first,DFFir);
}

// Keep the long branch tips, tier heights and twist while streaming.
// Only the near tree carries the folded hem and underside.
void dfVillageFir(Tree b, float y, bool close) {
    float x = b.x, z = b.z, h = b.size;
    Color base = b.kind ? 0x236252 : 0x265356;
    for (int j=0; j<4; ++j)
        pineSpray(x,y+h*(1.24f+j*1.01f),z,h*(1.88f-.29f*j),3.08f*h,
                  x*.17f+z*.31f+j*.44f,shade(base,.94f+.135f*j),close);
}

// The broad crowns in the valley have room for a second layer of
// leaves. Tie each spray back into the old silhouette. Roots follow
// the local slope so the foot of the tree is solid even on the bank.
static void roots(Tree b, float y) {
    float h = b.size;
    int first = nv;
    for (int j=0; j<3; ++j) {
        float a = b.x*.69f + b.z*.285f + j*(PI*2.f/3.f);
        float u = sinf(a), v = cosf(a), r = h*(.73f+.11f*cosf(a*3.f));
        float x = b.x + r*u, z = b.z + r*v;
        V foot = {x,ground(x,z)-.135f*h,z};
        V start = {b.x+.125f*h*u,y+(.52f+.109f*v)*h,b.z+.125f*h*v};
        linkBeam(start,foot,.146f*h,.066f*h,3,j&1 ? 0x684236 : 0x613733);
    }
    appleMaterial(first,DFPost);
}

// A scalloped lower rim and staggered lobes keep the silhouette from
// reading as a single cone. Side faces share positions to avoid cracks
// when the shadow pass bends the canopy in the wind.
static void broadCrown(Tree b, float y, Color col) {
    enum { N = 11 };
    V layers[4][N];
    const float radius[] = {.42f,.94f,.91f,.59f};
    const float level[] = {.052f,.32f,.56f,.823f};
    float h = b.size, turn = b.x*.27f + b.z*.53f;
    V bottom = {b.x,y+1.86f*h,b.z};
    V top = {b.x+.24f*h*sinf(turn),y+5.42f*h,b.z+.24f*h*cosf(turn)};
    int first = nv;
    for (int j=0; j<4; ++j) {
        for (int k=0; k<N; ++k) {
            float a = turn + k*(2.f*PI/N) + (j&1)*PI/N;
            float swell = .09f*sinf(3*a+turn)+.088f*cosf(5*a-turn);
            float r = 2.18f*h*radius[j]*(1+swell);
            float rise = 3.54f*h*(level[j]+.065f*cosf(4*a+j*.73f));
            layers[j][k] = (V){b.x+r*sinf(a), bottom.y+rise, b.z+r*cosf(a)};
        }
    }
    for (int k=0; k<N; ++k) {
        int m=(k+1)%N;
        float light = .99f + .071f*sinf(turn+k*(2.f*PI/N));
        dfTreeTip(layers[1][k],shade(col,light*.89f));
        dfTreeTip(layers[2][k],shade(col,light*1.04f));
        tri(bottom,layers[0][k],layers[0][m],shade(col,light*.56f));
        for (int j=0; j<3; ++j) {
            V *lower=layers[j], *upper=layers[j+1];
            float value = light*(.72f+j*.185f);
            int tip = j&1 ? m : k;
            tri(lower[k],lower[m],upper[tip],shade(col,value*.958f));
            tri(upper[k],upper[m],lower[j&1 ? k : m],shade(col,value*1.055f));
        }
        tri(layers[3][k],layers[3][m],top,shade(col,light*1.22f));
    }
    appleMaterial(first,DFLeaves);
}

static void leafyTips(Tree b, float y, Color c) {
    float h = b.size;
    for (int j=0; j<3; ++j) {
        float a = b.x*.74f + b.z*.24f + j*(2.f*PI/3.f);
        float u = sinf(a), v = cosf(a);
        float reach = 1.65f+.16f*cosf(a*5.f);
        float rise = 2.69f + .5f*sinf(a*2.f);
        V stem = {b.x+.16f*h*u,y+1.96f*h,b.z+.16f*h*v};
        V tip = {b.x+reach*h*u,y+rise*h,b.z+reach*h*v};
        int first = nv;
        linkBeam(stem,tip,.086f*h,.037f*h,3,0x623c33);
        appleMaterial(first,DFPost);
        foliage(tip.x,tip.y-.18f*h,tip.z,(.79f+.08f*v)*h,1.41f*h,4,
                shade(c, .96f+.09f*u+.07f*sinf(a*3.f)));
    }
}
#endif

static inline int lit(float component) {
    return component < 255 ? (int)component : 255;
}
Color shade(Color c, float k) {
    return (lit((c >> 16) * k) << 16) | (lit(((c >> 8) & 255) * k) << 8) | lit((c & 255) * k);
}
void tri(V a, V b, V c, Color col) {
    if (nv + 3 > COUNT(verts))
        abort();
    unsigned char r = col >> 16, g = col >> 8, blue = col;
    Vertex *v = verts + nv;
    v[0] = (Vertex){a.x, a.y, a.z, r, g, blue, 255};
    v[1] = (Vertex){b.x, b.y, b.z, r, g, blue, 255};
    v[2] = (Vertex){c.x, c.y, c.z, r, g, blue, 255};
    nv += 3;
}
// Roofs and branches, once, when they're made. Plain faces reserve 254
// for snow. On Metal a pair of codes keeps the material. Flat things are
// floors, tables and the undersides of them, and upright ones are walls.
void snowCaps(int first) {
    for (int i = first; i + 2 < nv; i += 3) {
        Vertex *v = verts + i;
        unsigned char cap = 254;
#if defined(__APPLE__)
        unsigned char tag = v[0].a;
        if (tag == DFLeaves || tag == DFFir || tag == DFRoofX || tag == DFRoofZ)
            cap = tag + 1;
        else
#endif
        if (v[0].a != 255 || v[1].a != 255 || v[2].a != 255)
            continue;
        float ax = v[1].x - v[0].x, ay = v[1].y - v[0].y, az = v[1].z - v[0].z;
        float bx = v[2].x - v[0].x, by = v[2].y - v[0].y, bz = v[2].z - v[0].z;
        float x = ay * bz - az * by, y = az * bx - ax * bz, z = ax * by - ay * bx;
        float n = x * x + y * y + z * z;
        // A steep fir keeps some of its green. Count from this mesh:
        // the cottage can follow any number of moving triangles when
        // its buffer is first kept, even on a snowy day in the village.
        if (y * y < .96f * n && (y * y > .16f * n || (y * y > .05f * n && ((i - first) / 3 % 5 & 1))))
            v[0].a = v[1].a = v[2].a = cap;
    }
}
void quad(V a, V b, V c, V d, Color col) {
    tri(a, b, c, col);
    tri(c, d, a, col);
}
// Two boxes that share a face exactly take turns being in front, and the wall
// flickers as you walk by. So no two kinds of box are quite the size they say.
// The most is 3 mm, and it goes by shape and color, so nothing ever changes.
static float shy(float w, float h, float d, Color c) {
    unsigned n = (unsigned)lrintf(fabsf(w) * 1000) * 7919u + (unsigned)lrintf(fabsf(h) * 1000) * 104729u +
                 (unsigned)lrintf(fabsf(d) * 1000) * 1299709u + (unsigned)c * 2654435761u;
    n ^= n >> 15;
    return (n * 2246822519u >> 16) % 13 * .00025f;
}
static inline void block(float x, float y, float z, float w, float h, float d, Color c, bool viewed) {
    float s = shy(w, h, d, c);
    if (w > .03f && d > .03f && h > .03f) // Paint and paper stay as thin as they are
        w += s, d += s, y -= s, h += 2 * s;
    V a = {x - w, y, z - d}, b = {x + w, y, z - d}, e = {x + w, y, z + d}, f = {x - w, y, z + d};
    V A = {x - w, y + h, z - d}, B = {x + w, y + h, z - d}, E = {x + w, y + h, z + d},
      F = {x - w, y + h, z + d};
    // A closed box hides its own far faces. At close range the near
    // plane can cut through the box, so keep all six faces there.
    bool all = !viewed || (fabsf(eye.x - x) < w + 1 && fabsf(eye.z - z) < d + 1 &&
                           eye.y > y - 1 && eye.y < y + h + 1);
    if (all || eye.z <= a.z)
        quad(a, b, B, A, c);
    if (all || eye.x >= b.x)
        quad(b, e, E, B, shade(c, 1.15));
    if (all || eye.x <= a.x)
        quad(f, a, A, F, shade(c, .68));
    if (all || eye.z >= e.z)
        quad(e, f, F, E, shade(c, .84));
    if (all || eye.y >= A.y)
        quad(A, B, E, F, shade(c, 1.25));
    if (all || eye.y <= a.y)
        quad(a, b, e, f, shade(c, .55));
}
void box3(float x, float y, float z, float w, float h, float d, Color c) {
    block(x, y, z, w, h, d, c, false);
}
void viewedBox(float x, float y, float z, float w, float h, float d, Color c) {
    block(x, y, z, w, h, d, c, true);
}
static V ring(V a, V u, V v, float s, float c, float r) {
    return (V){a.x + r * (s * u.x + c * v.x), a.y + r * (s * u.y + c * v.y),
               a.z + r * (s * u.z + c * v.z)};
}
// The corners of a ring with n sides, worked out once.
enum { ROUND = 64 };
static const Point *spokes(int n) {
    static Point ring[ROUND + 1][ROUND];
    static bool cut[ROUND + 1];
    assert(n > 0 && n <= ROUND);
    if (!cut[n]) {
        for (int i = 1; i <= n; i++)
            ring[n][i - 1] = (Point){sinf(i * 2 * PI / n), cosf(i * 2 * PI / n)};
        cut[n] = true;
    }
    return ring[n];
}
static void beam(V a, V b, float r, float t, int n, Color col, bool cap) {
    const Point *spoke = spokes(n);
    float x = b.x - a.x, y = b.y - a.y, z = b.z - a.z, h = dist(x, z), l = dist(h, y);
    if (l < .00001f)
        return;
    V u = h > .0001 ? (V){z / h, 0, -x / h} : (V){1, 0, 0},
      v = {y * u.z / l, (z * u.x - x * u.z) / l, -y * u.x / l};
    V p = ring(a, u, v, 0, 1, r), q = ring(b, u, v, 0, 1, t);
    for (int i = 1; i <= n; i++) {
        float s = spoke[i - 1].x, c = spoke[i - 1].z;
        V f = ring(a, u, v, s, c, r), g = ring(b, u, v, s, c, t);
        Color m = shade(col, .84f + .18f * s - .10f * c);
        tri(p, f, q, m);
        if (t) {
            tri(q, f, g, m);
            if (cap)
                tri(b, q, g, shade(col, 1.18));
        }
        p = f;
        q = g;
    }
}
void limb(V a, V b, float r, float t, int n, Color col) {
    beam(a, b, r, t, n, col, true);
}
// No end face is visible on a continuous rim or between two joints.
void linkBeam(V a, V b, float r, float t, int n, Color col) {
    beam(a, b, r, t, n, col, false);
}
void taper(float x, float y, float z, float r, float top, float h, int n, Color c) {
    limb((V){x, y, z}, (V){x, y + h, z}, r, top, n, c);
}
static unsigned seed;
static float randf(void) {
    seed = seed * 1664525 + 1013904223;
    return (seed >> 8) / 16777216.f;
}
static V land(int a, float x, float z) {
    return (V){x, countryGround(a, x, z), z};
}
// Lay the jambs and the archivolt along the tower's arc. The previous
// flat posts projected into both the walking ring and the lens.
static V front(float h, float x, float y, float radius) {
    return (V){8 + x, h + y, 69 - sqrtf(radius * radius - x * x)};
}

static void watchGate(float h) {
    for (int i = 0; i < 8; ++i) {
        float a = -PI * .5f + i * PI / 8, b = a + PI / 8;
        V low = front(h, 1.123f * sinf(a), 2.25f + 1.26f * cosf(a), 3.924f);
        V high = front(h, 1.123f * sinf(b), 2.25f + 1.26f * cosf(b), 3.924f);
        Color rock[] = {0x59627f, 0x9393a3, 0x6a7394, 0x8f8090};
        Color shade = rock[i < 4 ? i : 7 - i];
        quad(front(h, low.x - 8, -.72f, 3.924f), low, high, front(h, high.x - 8, -.72f, 3.924f),
             0x201f39);
        V u = front(h, 1.212f * sinf(a), 2.25f + 1.348f * cosf(a), 3.983f);
        V v = front(h, 1.212f * sinf(b), 2.25f + 1.348f * cosf(b), 3.983f);
        quad(low, high, v, u, i % 2 ? 0x63dedd : 0xb8ffff);
        quad(u, v, front(h, 1.643f * sinf(b), 2.25f + 1.725f * cosf(b), 3.959f),
             front(h, 1.643f * sinf(a), 2.25f + 1.725f * cosf(a), 3.959f), shade);
    }
    // Two channels of blue glass. The downward arrows repeat in the
    // threshold and the first glimpse of the stairs below the arch.
    for (int s = -1; s <= 1; s += 2) {
        float x = 1.123f * s, u = 1.212f * s, v = 1.643f * s;
        quad(front(h, x, -.72f, 3.924f), front(h, x, 2.25f, 3.924f), front(h, u, 2.25f, 3.983f),
             front(h, u, -.72f, 3.983f), 0x78f5fa);
        for (int i = 0; i < 4; i++) {
            float y = 2.25f - .72f * i;
            quad(front(h, u, y, 3.983f), front(h, v, y, 3.959f), front(h, v, y - .72f, 3.959f),
                 front(h, u, y - .72f, 3.983f), i % 2 ? 0x666486 : 0x545677);
            V pip = front(h, 1.413f * s, y - .36f, 3.99f);
            tri(front(h, 1.302f * s, y - .178f, 3.99f), front(h, 1.529f * s, y - .178f, 3.99f), pip,
                0xffce7b);
        }
        for (int i = 0; i < 3; i++) {
            float y = .34f - i * .204f, wide = (.741f + i * .123f) * s;
            quad(front(h, 0, y, 3.973f), front(h, wide, y, 3.973f),
                 front(h, wide, y - .105f, 3.973f), front(h, 0, y - .105f, 3.973f), 0x515173);
        }
        for (int i = 0; i < 2; i++) {
            float y = 2.49f + i * .31f;
            quad(front(h, 0, y, 3.995f), front(h, .475f * s, y + .247f, 3.995f),
                 front(h, .475f * s, y + .12f, 3.995f), front(h, 0, y - .123f, 3.995f),
                 i ? 0xf5c879 : 0x68f9ef);
        }
    }
    tri(front(h, 0, 4.208f, 3.994f), front(h, 0, 3.347f, 3.994f), front(h, -.27f, 3.79f, 3.994f),
        0xffc36a);
    tri(front(h, 0, 4.208f, 3.994f), front(h, .27f, 3.79f, 3.994f), front(h, 0, 3.347f, 3.994f),
        0xd87d47);
}

void watchtower(void) {
    float h = ground(8, 69);
    taper(8, h - 2, 69, 3.863f, 3.33f, 16, 12, 0x858299);
    for (int j = 0; j < 4; j++)
        taper(8, h + j * 4, 69, 3.85f - j * .117f, 3.81f - j * .117f, .48f, 12, 0x545676);
    taper(8, h + 13, 69, 3.5f, 3.966f, 1.3f, 12, 0x66607c);
    for (int j = 0; j < 10; j++) {
        float s = sinf(j * PI * .2f), c = cosf(j * PI * .2f);
        box3(8 + 3.297f * s, h + 14, 69 + 3.297f * c, .434f, 1.6f, .44f, 0x817998);
        taper(8 + 3.593f * s, h + 9, 69 + 3.593f * c, .35f, .28f, 2.4f, 5, 0x56edea);
    }
    taper(8, h + 14, 69, 2, 0, 7, 8, 0x36537a);
    taper(8, h + 21, 69, .28f, 0, 3, 5, 0xffca5e);
    watchGate(h);
}
void soil(int area, int X, int Z) {
    if (area == MARCH) {
        marchSoil(X, Z);
        return;
    }
    // Adjacent squares share samples, including the last interpolated row.
    // Keep the same diagonal, corner order and shading in the two triangles.
    V grid[9][9];
    for (int i = 0; i <= 8; ++i)
        for (int j = 0; j <= 8; ++j)
            grid[i][j] = land(area, X + 2 * i, Z + 2 * j);
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j) {
            V a = grid[i][j];
            if (area != FIELD && dist(a.x, a.z - 25) > 79)
                continue;
            V b = grid[i + 1][j], c = grid[i + 1][j + 1], d = grid[i][j + 1];
            float k = clamp(.93f + .078f * (a.y - c.y), .64f, 1);
            tri(a, b, c, shade(0xffffff, k));
            tri(a, c, d, shade(0xffffff, k + .035f));
        }
}
// Glowing mushrooms and tall ferns. Half of them are always lost in the haze.
static bool inWoodland(Tree t) {
    return t.kind == TREE_FERN || t.kind == TREE_FAN;
}
static void woodland(int area, const uint16_t *local, int count, bool far) {
    const Grove *woods = grove(area);
    for (int k = 0; k < count; k++) {
        int i = local[k];
        Tree t = woods->trees[i];
        if (!inWoodland(t))
            continue;
        int begin = nv;
        woodTree(t, countryGround(area, t.x, t.z), far);
        if (!far)
            treerange(i, begin);
    }
}
void terrain(int area, int X, int Z, bool middle) {
    seed = 333u + X * 11231u + Z * 7727u;
    meadow = (Meadow){0};
    if (area == MARCH) {
        marchCell(X, Z);
        return;
    }
    // Collect in survey order once. The two fern passes and the canopy
    // need exactly the same tree IDs for fading and camera cutaways.
    const Grove *woods = grove(area);
    uint16_t local[CANOPY];
    int count = 0;
    for (int i = 0; i < woods->count; ++i) {
        const Tree *t = woods->trees + i;
        if (t->x >= X && t->x < X + 16 && t->z >= Z && t->z < Z + 16)
            local[count++] = i;
    }
    if (area != FIELD) {
        // Close to, then far off. See Meadow.
        int first = nv;
        Flowers flowers;
        fieldFlowers(&flowers, area, X, Z);
        woodland(area, local, count, false);
        if (area == BELLBOUGH)
            courtCell(X, Z);
        meadow.near = nv - first - meadow.grass;
        first = nv;
        woodland(area, local, count, true);
        distantFlowers(&flowers);
        meadow.far = nv - first;
        if (area == WINDMERE)
            harvest(X, Z);
    } else
        for (int x = X; x < X + 16; x += 2)
            for (int z = Z; z < Z + 16; z += 2) {
                float r = dist(x, z - 25);
                if (r > 79)
                    continue;
                if (r < 58 && fabsf(x - road(z)) > 2.1f && abs(z - 28) > 4) {
                    float u = x + randf() * 2, v = z + randf() * 2, y = ground(u, v) - .055;
                    if (fabsf(u - road(v)) < 2.19f || onTrail(FIELD, u, v, 0) ||
                        (r > 44 && onLane(u,v,0)) ||
                        (fabsf(u) < 14 && v > -18 && v < 21 && (int)(randf() * 3)))
                        continue;
                    // Talla's clear patch by the lane, bare until there's a pond in it.
                    // It still draws its numbers, so the rest stays where it was.
                    int cut = nv;
                    bool wet = dist((u - POND_X) / (POND_WIDE + .4f), (v - POND_Z) / (POND_DEEP + .4f)) < 1;
                    for (int j = 0; j < 3; j++) {
                        float o = j * .13;
                        float top=y+.15+randf()*.36;
                        if(middle && j!=1) continue;
#if defined(__APPLE__)
                        if (!middle) {
                            float dx = j == 1 ? -.028f : .045f;
                            float dz = j == 0 ? -.038f : .031f;
                            V foot = {u + o, y, v + .03f*j};
                            V tip = {u + o*1.55f - .049f, top, v + .12f*j};
                            meadowBlade(foot,tip,dx,dz,j ? 0x659448 : 0x99bc4f);
                            continue;
                        }
#endif
                        float spread=middle?.09f:0;
                        tri((V){u + o - .11 - spread, y, v}, (V){u + o + .09 + spread, y, v + .08},
                            (V){u + o * 1.5, top, v}, j ? 0x537e49 : 0xa8c853);
                    }
                    if (randf() < .28) {
                        Color flower=randf()<.5 ? 0xffbf41 : 0xffeee0;
                        if(middle)
                            tri((V){u-.12f,y+.24f,v},(V){u+.15f,y+.24f,v+.06f},(V){u,y+.43f,v},flower);
                        else
#if defined(__APPLE__)
                            meadowFlower((V){u,y,v},.31f,.083f,flower);
#else
                            taper(u, y + .24, v, .12, .04, .14, 4, flower);
#endif
                    }
#if defined(DF_IOS_PORT)
                    if (dfOnDoorstep(u+.13f,v+.05f)) nv=cut;
#endif
                    if (wet)
                        nv = cut;
                }
            }
    for (int k = 0; k < count; k++) {
        int i = local[k];
        Tree b = woods->trees[i];
        if(middle) {
            middleTree(b,true);
            continue;
        }
        if (inWoodland(b))
            continue;
        float x = b.x, z = b.z, h = b.size, y = countryGround(area, x, z);
        int begin = nv;
        if (area != FIELD) {
            farTree(b, y, area);
            if (b.kind == TREE_APPLE_TREE)
                farApples(b, y);
        }
        const int full = nv;
#if defined(__APPLE__)
        if (area == FIELD) dfVillageBegin(i,b,y);
#endif
        if (b.kind > TREE_BOULDER) {
            if (b.kind == TREE_APPLE_TREE)
                farApples(b, y);
            canopy(b, y, area);
            plantRange(i, begin, full);
            continue;
        }
        if (b.kind == 4) {
            taper(x, y - .4, z, h * 1.2, h * .63, h * 1.44, 6, area == SPINE ? 0x6779a4 : 0x777684);
            if (area == SPINE)
                taper(x, y + h * 1.31f - .44f, z, h * .76f, h * .51f, h * .29f, 6, 0xe6f6ff);
            plantRange(i, begin, full);
            continue;
        }
        linkBeam((V){x, y - .5, z}, (V){x, y - .5 + 4 * h, z}, .32 * h, .14 * h, 5, 0x683f36); // It ends inside the leaves
#if defined(__APPLE__)
        appleMaterial(full,DFPost);
        if (area == FIELD)
            roots(b,y);
#endif
        if (b.kind < 2) {
#if defined(__APPLE__)
            if (area == FIELD) {
                dfVillageFir(b, y, true);
                plantRange(i, begin, full);
                continue;
            }
#endif
            for (int j = 0; j < 3; j++)
                taper(x, y + h * (1.2 + j * 1.35), z, h * (1.86 - j * .34), 0, h * 3.3, 7,
                      shade(b.kind ? 0x206353 : 0x244e51, 1 + j * .14));
        } else {
            Color col = b.kind == 2 ? 0xd78336 : 0x67a13e;
            // Two boughs show under the leaves, and three crowns share the light.
            linkBeam((V){x, y + 1.3f * h, z}, (V){x + 1.05f * h, y + 2.75f * h, z + .3f * h}, .15f * h, .07f * h, 4, 0x683f36);
            linkBeam((V){x, y + 1.6f * h, z}, (V){x - .95f * h, y + 2.9f * h, z - .4f * h}, .14f * h, .07f * h, 4, 0x5b3732);
#if defined(__APPLE__)
            appleMaterial(full,DFPost);
            if (area == FIELD) {
                leafyTips(b,y,col);
                broadCrown(b,y,col);
            } else
#endif
                foliage(x, y + 1.85f * h, z, 2.26f * h, 3.52f * h, 7, col);
            foliage(x + 1.02f * h, y + 3.5f * h, z + .1f * h, 1.18f * h, 2.2f * h, 5, shade(col, 1.13f));
            foliage(x - .82f * h, y + 3.32f * h, z - .55f * h, 1.06f * h, 1.72f * h, 5, shade(col, .95f));
        }
        plantRange(i, begin, full);
    }
    if (area == BLACKROOT)
        forestCell(X, Z);
    if (area == BELLBOUGH)
        bellboughCell(X, Z);
}

void villageCell(int X, int Z) {
    villageDetails(X, Z);
}
void farSights(int area);
#if !defined(__APPLE__)
// Light on the water. Only the top of it is ever out of the water.
static void glint(float x, float z, float w) {
    const float y = -.33f;
    quad((V){x - w, y, z - .04f}, (V){x + w, y, z - .04f}, (V){x + w, y, z + .04f}, (V){x - w, y, z + .04f}, 0xb6ffff);
}
#endif
void buildLandmarks(int area) {
    for (int i = WEST_ROAD; i < SITES; ++i)
        if (sites[i].area == area && gateAt(i)) {
            roadArch(i);
            if (area == FIELD)
                endLandmark();
        }
    farSights(area);
    if (area == BLACKROOT || area == BELLBOUGH || area == MARCH)
        return;
    if (area == SPINE) {
        snowLandmarks();
        return;
    }
    if (area != FIELD) {
        countryBuildings(area);
        return;
    }
    for (int i = -2; i < 2; i++)
        for (int j = -2; j < 2; j++)
            fingerposts(i, j, false);
    endLandmark();
    watchtower();
    endLandmark();
    greywaterBanks();
    endLandmark();
    for (int j = 0; j < 16; j++) {
        float x = -4 + j * .55;
        taper(x, -.15, -1.6 + .28 * sinf(j), .28, .25, .21, 6, 0xb69270);
    }
    endLandmark();
    for (int j = -1; j <= 1; j += 2)
        for (int k = 0; k < 6; k++) {
            float x = j * .34f, z = 32.2f + k * .68f + j * .17f;
            taper(x, ground(x, z) + .11, z, .16, .12, .035, 6, 0x51efed);
        }
    for (int j = 0; j < 16; j++)
        box3(0, -.22, 24.25 + .5 * j, 2, .30, .239, shade(0xa46240, .8 + .25 * randf()));
    for (int j = -1; j <= 1; j += 2) {
        box3(2 * j, .82, 28, .07, .15, 4.2, 0x6b4037);
        for (int k = 0; k <= 4; k++)
            box3(2 * j, -.4, 24 + k * 2, .13, 1.6, .13, 0x603629);
    }
    endLandmark();
#if defined(__APPLE__)
    int river = nv;
#endif
    box3(0, -.7, 28, 64, .35, 3.51, 0x399ba9);
#if defined(__APPLE__)
    appleWaterLevel(river, -.35f);
#else
    for (int j = 0; j < 55; j++)
        glint(randf() * 70 - 35, 25.5 + randf() * 5, .12 + randf() * .61);
#endif
}
void room(int a) {
    int first = nv;
    if (a == UNDERFAIR)
        underfairHall();
    else if (a == OWLHOLD)
        owlHall();
    else if (a == CHOIR)
        choirHall();
    else if (a == CRYPT)
        cryptHall();
    else if (a == BRIAR)
        briarWood();
    else if (a == THORNWILD)
        thornWood();
    else if (a == THORN_COURT)
        thornHall();
    else if (a == ROADHOUSE)
        innRoom();
    else if (a == INN_CELLAR)
        innCellar();
    else if (a == EMBERFALL) {
        emberTown();
        whiteArch();
    }
    else if (a == LISTENING_MINE)
        listeningMine();
    else if (a == OLD_WORKINGS)
        oldWorkings();
    else if (a == UNDERDEEP)
        hushwater();
    else if (a == PILLOW)
        pillowRoom();
    else if (a == UNLIT_ROOMS)
        unlitRooms();
    else if (a == GLASS_COAST)
        glassCoast();
    else if (a == TIDE_CAVES)
        tideCaves();
    else if (a == OBSERVATORY)
        starRoom();
    else if (a == LOOKING_ROOMS)
        lookingRooms();
    else if (a == KINGS_REST)
        kingsRest();
    else if (a == LONG_HALL)
        longHall();
    else if (a == SUN_LOFT)
        sunLoft();
    else if (a == ARMORY)
        armoryRoom();
    else if (a == ROUND_ROOM)
        roundRoom();
    else if (a == SUN_STORE)
        sunStore();
    else if (a == BAD_WINTER)
        badWinterRoom();
    else if (a == HARES_TURN)
        postHills();
    else if (a == TOLL_CUT)
        slateRoom();
    else if (a == TOOTH_GAP)
        droveRoom();
    else if (a == GULLY)
        gullyRoom();
    else if (a == OSIER_TOWN)
        osierRoom();
    else if (a == SNOW_FAIR)
        snowfairGround();
    else if (a == SHED_ROOM)
        shedRoom();
    else if (hollowOf(a) >= 0)
        hollowRoom(a);
    else if (a == HALFWAY)
        halfwayGround();
    else if (a == DRIP_END)
        dripGround();
    else if (a == HIGH_TIDE)
        reefGround();
    else if (a == DAWDLE)
        dawdleGround();
    else if (a == LONG_HALLWAY)
        hallRoom();
    else if (a == TOPSY)
        topsyGround();
    else if (a == TOPSIDE)
        topsideGround();
    else if (a == UM)
        umGround();
    else if (a == BACK_CUPBOARD)
        cupboardRoom();
    else if (a == HOP_HILL)
        hillGround();
    else if (a == SORTING_ROOM)
        officeRoom();
    else if (inPalace(a))
        palaceRoom(a);
    else if (inAudience(a))
        relayRoom(a);
    else if (inFurnace(a))
        furnaceRoom(a);
    else if (inAbbey(a))
        abbeyRoom(a);
    else if (greyWalk(a))
        greyRoom(a);
    else if (a == ASHBANK || a == CINDER_CUT)
        ashRoom(a);
    else if (a == PEAR_YARD)
        pearRoom();
    else if (a == FARSTEP)
        farstepRoom();
    else if (a == TRESTLE)
        trestleRoom();
    else if (a == SUNDRIFT || a == UNDERGLASS)
        desertRoom(a);
    else if (a == TALLRAIN)
        tallrainRoom();
    else if (aboardShip(a))
        shipRoom(a);
    else if (a == NURSERY)
        nurseryRoom();
    else if (a == DROWNED_STAGE)
        greenRoom();
    else if (a == WEIGH_HOUSE)
        weighRoom();
    else if (a == DRILL_YARD)
        drillRoom();
    else if (a == WEST_ROOM)
        westRoom();
    else if (a == DRAGON_HOUSE)
        roostRoom();
    else if (a == REED_LOFT)
        reedRoom();
    else if (a == AIRING)
        airingRoom();
    else if (a == WARM_ROCK)
        warmGround();
    else if (a == OLD_ROAD)
        oldRoadGround();
    else if (a == DARK_BIT)
        darkRoom();
    else if (a == TEAPOT_ROOM)
        teapotRoom();
    else if (a == STARLESS)
        islesRoom();
    else if (houseOf(a) >= 0)
        homeRoom(a);
    else if (callOf(a) >= 0)
        callRoom(a);
    else if (a == TREASURE_HALL)
        treasureHall();
    else if (a == BIG_ROOM)
        bigRoom();
    else if (a == SNUG)
        snugRoom();
    else if (a == BACK_YARD)
        backYard();
    else if (ownRoom(a))
        annexRoom(a);
    else if (inSkyworks(a) || a == NIGHT_ROOM)
        skyRoom(a);
    else if (inCitadel(a))
        watchStone(a);
    else if (a == SCHOOLROOM)
        schoolRoom();
    else if (a == KITE_SEA)
        buildKiteSea();
    else if (a == TRAINING)
        trainingGround(false);
    else if (a == LEDGER)
        countingHouse();
    else if (inWorks(a))
        aqueduct(a);
    else if (places[a].underground)
        depths(a);
    else
        shelter(a);
    leftBehind(a); // Before the light, so that it falls on these too
    if (inCitadel(a) || inSkyworks(a) || a == UNDERFAIR)
        lastShift(a, first);
}
