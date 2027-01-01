#include "wall.h"
#include "awning.h"
#if defined(DF_IOS_PORT)
#include "standing.h"
#include "DFSight.h"
#include "DFJoinery.h"
#if defined(DF_REPLAY_AUDIT)
#include "DFRowan.h"
#endif
#endif

// Architecture is authored against an outward-facing wall. Flat details are
// two triangles each. Use solid geometry for the footprint, silhouette and eaves.
static const Color heartwood = 0x573033, shadow = 0x382339, oak = 0x915033, copper = 0xe69c42,
                   lamp = 0xffda83, chalk = 0xffe6af;

V pt(Wall w, float u, float y, float d) {
    return (V){w.x - w.nz * u + w.nx * d, w.y + y, w.z + w.nx * u + w.nz * d};
}
void panelAt(Wall w, float x, float y, float a, float h, float d, Color c) {
    int first=nv;
    quad(pt(w, x - a, y, d), pt(w, x + a, y, d), pt(w, x + a, y + h, d), pt(w, x - a, y + h, d), c);
    // Zero alpha on an opaque batch identifies a luminous pane.
    if(c==lamp || c==0xffeeb1)
        for(int i=first;i<nv;i++) verts[i].a=0;
#if defined(__APPLE__)
    else if(c==heartwood || c==oak || c==shadow)
        appleMaterial(first,h>2*a ? DFPost : DFBeam);
#endif
}
static void slant(Wall w, float a, float b, float y, float v, float r, float d, Color c) {
    quad(pt(w, a - r, y, d), pt(w, a + r, y, d), pt(w, b + r, v, d), pt(w, b - r, v, d), c);
#if defined(__APPLE__)
    appleMaterial(nv-6,DFPost);
#endif
}
static void lampAt(Wall w, float u, float y) {
    V p = pt(w, u, y, .29f);
    int first=nv;
    taper(p.x, p.y, p.z, .102, .162, .366, 5, lamp);
    for(int i=first;i<nv;i++) verts[i].a=0;
    taper(p.x, p.y - .061f, p.z, .052, .142, .084, 5, shadow);
    taper(p.x, p.y + .367f, p.z, .208, .044, .14, 5, heartwood);
    limb(pt(w, u, y + .5f, .29f), pt(w, u, y + .565f, 0), .038, .048, 4, shadow);
}
void glass(Wall w, float x, float y, float r, Color paint, bool shutters) {
    float h = r * 2.09f;
    // Four panes share edges with the mullions instead of overlapping
    // a bright backing plane. This avoids stippling on a 16-bit depth buffer.
    const float d = .136f;
    for (int side = -1; side <= 1; side += 2) {
        panelAt(w, x + side * (r + .066f), y, .066f, h, d, heartwood);
        float u = x + side * (r + .044f) * .5f;
        panelAt(w, u, y, (r - .044f) * .5f, h * .47f, d, lamp);
        panelAt(w, u, y + h * .47f + .08f, (r - .044f) * .5f, h * .53f - .08f, d, 0xffeeb1);
        panelAt(w, u, y + h * .47f, (r - .044f) * .5f, .08f, d, heartwood);
    }
    panelAt(w, x, y, .044f, h, d, heartwood);
    panelAt(w, x, y - .15f, r + .185f, .15f, d, shadow);
    panelAt(w, x, y + h, r + .174f, .136f, d, heartwood);
    if (shutters) {
        for (int j = -1; j <= 1; j += 2) {
            float a = x + j * (r + .29f);
            panelAt(w, a, y - .052f, .176f, h + .099f, .074f, paint);
            for (int i = 0; i < 2; i++)
                panelAt(w, a, y + h * (.1f + i * .71f), .169f, .087f, .162f, shade(paint, .62f));
            slant(w, a - .13f, a + .13f, y + .16f, y + h - .188f, .042f, .146f,
                  shade(paint, 1.31f));
        }
    }
}
void farPane(Wall w, float x, float y, float r, Color paint, bool shutters) {
    float h = r * 2.09f;
    const float d = .136f;
    for (int side = -1; side <= 1; side += 2) {
        panelAt(w, x + side * (r + .066f), y, .066f, h, d, heartwood);
        panelAt(w, x + side * (r + .044f) * .5f, y, (r - .044f) * .5f, h, d, lamp);
        if (shutters) {
            float a = x + side * (r + .29f);
            panelAt(w, a, y - .052f, .176f, h + .099f, .074f, paint);
            slant(w, a - .13f, a + .13f, y + .16f, y + h - .188f, .042f, .146f, shade(paint, 1.31f));
        }
    }
    panelAt(w, x, y, .044f, h, d, heartwood);
    panelAt(w, x, y - .15f, r + .185f, .15f, d, shadow);
    panelAt(w, x, y + h, r + .174f, .136f, d, heartwood);
}
#ifndef DF_IOS_PORT
static void threshold(Wall w, Color c) {
    panelAt(w, 0, .04, .854, 2.45, .045, shadow);
    tri(pt(w, -.854, 2.49, .045), pt(w, .854, 2.49, .045), pt(w, 0, 2.99, .045), shadow);
    for (int i = 0; i < 6; i++) {
        float x = (i - 2.5f) * .21f;
        panelAt(w, x, .083, .105, 2.42f - .33f * fabsf(x), .071f, shade(c, .96f + .09f * (i % 3)));
    }
    for (int j = 0; j < 2; j++) {
        panelAt(w, -.39f, .39f + 1.36f * j, .26, .086, .097, shadow);
        panelAt(w, .38f, .87f + .135f * j, .091, .06, .096, copper);
    }
    panelAt(w, 0, 1.442, .255, .462, .113f, heartwood);
    panelAt(w, 0, 1.515, .181, .31, .139, lamp);
    panelAt(w, 0, 1.507, .024, .34, .153, oak);
    // Cedar hood over the entrance with a cut-out gable.
    for (int j = -1; j <= 1; j += 2) {
        quad(pt(w, 0, 3.171, .02), pt(w, j * 1.12f, 2.62, .02), pt(w, j * 1.12f, 2.62, .694f),
             pt(w, 0, 3.171, .694f), shade(c, j < 0 ? 1.01f : 1.31f));
        quad(pt(w, 0, 3.207, .704f), pt(w, 1.13f * j, 2.68, .704f), pt(w, 1.13f * j, 2.53, .704f),
             pt(w, 0, 3.052, .704f), oak);
    }
    lampAt(w, 1.08f, 1.72f);
    V step = pt(w, 0, -.19f, .22);
    box3(step.x, step.y, step.z, w.nx ? .33 : 1.02, .29, w.nz ? .33 : 1.02, 0x928173);
}
#endif
static void diamondPane(Wall w, float y, Color frame, Color fill) {
    for (int i = 0; i < 2; i++) {
        float r = i ? .39f : .54f, d = .059f + i * .024f;
        quad(pt(w, 0, y + r, d), pt(w, r, y, d), pt(w, 0, y - r, d), pt(w, -r, y, d),
             i ? fill : frame);
    }
    panelAt(w, 0, y - .427f, .046, .854, .108, frame);
    panelAt(w, 0, y - .036f, .428, .072, .108, frame);
}
void disc(Wall w, float x, float y, float r, float d, Color c) {
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 + .39f, b = a + PI / 4;
        tri(pt(w, x, y, d), pt(w, x + r * cosf(a), y + r * sinf(a), d), pt(w, x + r * cosf(b), y + r * sinf(b), d), c);
    }
}

// Each house belongs to somebody, and you can tell from outside. Everything on a
// wall stays within a hand's width of it, because you can walk right up close.
static void plank(Wall w, float u, float y, float d, float half, float h, float deep, Color c) {
    V p = pt(w, u, y, d);
    box3(p.x, p.y, p.z, w.nx ? deep : half, h, w.nx ? half : deep, c);
}
static unsigned hash(unsigned n) {
    n = (n ^ n >> 15) * 2246822519u;
    return n ^ n >> 13;
}
static float some(int seed) {
    return hash((unsigned)seed * 7919u + 17u) % 1000 * .001f;
}
void plinth(Wall w, int seed) {
    static const Color stones[] = {0x7d6d78, 0x8c7c80, 0x665762, 0x968688};
    float at = -w.width + .24f;
    for (int i = 0; at < w.width - .5f; i++) {
        float half = .19f + .2f * some(seed + i), low = i & 1 ? .02f : .2f;
        if (at + 2 * half > w.width - .14f)
            break;
        panelAt(w, at + half, low - .06f, half - .03f, .22f, .046f, stones[hash(seed + i) % 4]);
        at += 2 * half + .14f * some(seed + i + 40);
    }
}
// Four petals folded from one square, looking up and out
static void blossom(Wall w, float u, float y, float d, float r, Color c) {
    V heart = pt(w, u, y + .02f, d + .04f), p[4] = {pt(w, u - r, y + .02f, d), pt(w, u, y - r, d + .02f), pt(w, u + r, y + .02f, d), pt(w, u, y + r, d - .02f)};
    for (int i = 0; i < 4; i++)
        tri(p[i], p[(i + 1) & 3], heart, i & 1 ? c : shade(c, .86f));
}
void windowBox(Wall w, float u, float y, float half, Color box, const Color bloom[2], int seed) {
    plank(w, u, y - .4f, .24f, half, .24f, .12f, box);
    quad(pt(w, u - half + .04f, y - .15f, .13f), pt(w, u + half - .04f, y - .15f, .13f), pt(w, u + half - .04f, y - .15f, .35f), pt(w, u - half + .04f, y - .15f, .35f), 0x3f7d3f);
    int n = half > .6f ? 6 : 4;
    for (int i = 0; i < n; i++) {
        float x = u + (i - (n - 1) * .5f) * 2 * half / n;
        float d = .27f + .07f * (i & 1), tall = .13f + .08f * some(seed + i);
        tri(pt(w, x - .1f, y - .15f, d), pt(w, x + .1f, y - .15f, d), pt(w, x, y - .1f + tall, d), i & 1 ? 0x5a9a45 : 0x468640);
        blossom(w, x, y - .13f + tall, d + .02f, .095f, bloom[i & 1]);
    }
    for (int i = 0; i < 3; i++) // A little hangs over the edge
        tri(pt(w, u + (i - 1) * half * .7f - .1f, y - .16f, .372f), pt(w, u + (i - 1) * half * .7f + .1f, y - .16f, .372f),
            pt(w, u + (i - 1) * half * .7f, y - .36f - .1f * some(seed + i + 9), .372f), 0x4d8f41);
}
void vine(Wall w, float u, float top, float lean, Color bloom, int seed) {
    limb(pt(w, u, -.1f, .07f), pt(w, u + lean * .5f, top * .55f, .09f), .05f, .036f, 4, 0x6b4a35);
    limb(pt(w, u + lean * .5f, top * .55f, .09f), pt(w, u + lean, top * .95f, .08f), .036f, .02f, 4, 0x6b4a35);
    static const Color green[] = {0x3f7c42, 0x58963f, 0x4b8a4c};
    for (int i = 0; i < 11; i++) {
        float v = (i + .5f) / 11, r = .22f + .13f * some(seed + i);
        float x = u + lean * v + (some(seed + i + 50) - .5f) * (.5f + .5f * v), y = .1f + v * top, d = .1f + .012f * (i % 5);
        quad(pt(w, x, y - r, d), pt(w, x + r, y, d + .06f), pt(w, x, y + r, d), pt(w, x - r, y, d + .06f), green[i % 3]);
        if (bloom && i % 3 == 1) {
            blossom(w, x + .06f, y + .03f, d + .07f, .1f, bloom);
        }
    }
}
// A little window in the roof with a roof of its own. The end wall sets the way.
static void dormer(Wall end, int side, float along, float h, float peak, Color wall, Color roof) {
    float w = end.width + .53f, f = .74f * w, low = h + .26f * peak + .02f, r = .52f;
    float top = low + fminf(.8f, .31f * peak), tip = top + .42f;
    float in = w * clamp(1.02f - (top - h) / peak, .06f, 1), back = w * clamp(1.02f - (tip - h) / peak, .02f, 1);
#define D(out, u, v) pt(end, side *(out), v, along + (u))
    quad(D(f, -r, low), D(f, r, low), D(f, r, top), D(f, -r, top), wall);
    tri(D(f, -r, top), D(f, r, top), D(f, 0, tip - .06f), shade(wall, .85f));
    for (int j = -1; j <= 1; j += 2) {
        tri(D(f, j * r, low), D(f, j * r, top), D(in, j * r, top), shade(wall, j < 0 ? .72f : .9f));
        quad(D(f + .16f, 0, tip), D(f + .16f, j * (r + .17f), top - .12f), D(in - .05f, j * (r + .17f), top - .12f), D(back, 0, tip),
             shade(roof, j < 0 ? .86f : 1.12f));
        quad(D(f + .17f, 0, tip + .02f), D(f + .17f, j * (r + .18f), top - .1f), D(f + .17f, j * (r + .18f), top - .24f), D(f + .17f, 0, tip - .13f), heartwood);
        quad(D(f + .02f, j * r, low), D(f + .02f, j * (r - .11f), low), D(f + .02f, j * (r - .11f), top), D(f + .02f, j * r, top), heartwood);
        int first = nv;
        quad(D(f + .03f, j * .035f, low + .1f), D(f + .03f, j * .36f, low + .1f), D(f + .03f, j * .36f, top - .1f), D(f + .03f, j * .035f, top - .1f), lamp);
        for (int i = first; i < nv; i++)
            verts[i].a = 0;
    }
    quad(D(f + .025f, -r, low - .04f), D(f + .025f, r, low - .04f), D(f + .025f, r, low + .09f), D(f + .025f, -r, low + .09f), heartwood);
#undef D
}
static void pawPrint(Wall w, float x, float y, Color c) {
    const float d = .061f;
    quad(pt(w, x - .13f, y, d), pt(w, x, y - .1f, d), pt(w, x + .13f, y, d), pt(w, x, y + .09f, d), c);
    for (int i = -1; i <= 1; i++)
        panelAt(w, x + .12f * i, y + (i ? .1f : .14f), .042f, .085f, d, c);
}
void barrel(Wall w, float u, Color c) {
    V p = pt(w, u, 0, .37f);
    linkBeam((V){p.x, p.y - .1f, p.z}, (V){p.x, p.y + .36f, p.z}, .24f, .3f, 7, c);
    limb((V){p.x, p.y + .36f, p.z}, (V){p.x, p.y + .76f, p.z}, .3f, .25f, 7, shade(c, 1.1f));
    linkBeam((V){p.x, p.y + .52f, p.z}, (V){p.x, p.y + .59f, p.z}, .3f, .29f, 7, 0x4a3b46);
}
static void dressed(int index, House b, float y, float peak, bool north) {
    static const Color blooms[][2] = {
        {0xf07ba4, 0xfff0d4}, {0}, {0xe8543c, 0xf5b53d}, {0xf08a34, 0xf7d060}, {0xf5c23f, 0x5aa9e0},
        {0xb05a9e, 0xf3d9ef}, {0xf2a0b8, 0xffe08a}, {0x5a94e0, 0xf6f0ff}, {0xe0a03a, 0xb8d8f0}};
    static const Color boxes[] = {0xe07a98, 0, 0x7a4a2c, 0x6d3a30, 0x3d7f9a, 0x6a3f58, 0x9c5f35, 0x3e5f8a, 0x6b5340};
    float w = b.w, d = b.d, h = b.h;
    Wall side[4] = {{b.x, y, b.z - d, 0, -1, w}, {b.x, y, b.z + d, 0, 1, w}, {b.x - w, y, b.z, -1, 0, d}, {b.x + w, y, b.z, 1, 0, d}};
    for (int k = 0; k < 4; k++) {
        plinth(side[k], index * 40 + k * 9);
        if (!k) { // Beside the door
            for (int j = -1; j <= 1; j += 2)
                windowBox(side[k], j * w * .615f, 1.057f, .44f, boxes[index], blooms[index], index * 7 + j);
        } else if (side[k].width <= 3.45f)
            windowBox(side[k], 0, 1.035f, .68f, boxes[index], blooms[index], index * 11 + k);
        else
            for (int j = -1; j <= 1; j += 2)
                windowBox(side[k], j * side[k].width * .615f, 1.057f, .56f, boxes[index], blooms[index], index * 13 + j + k);
    }
    Wall end = {b.x, y, b.z, north ? 0 : 1, north ? -1 : 0, north ? w : d};
    float along = north ? d : w;
    Color plain = 0xf6dfb0;
    // The chimney's at .6 of the way along, so nothing else goes there.
    if (index == 2 || index == 7) {
        for (int j = -1; j <= 1; j += 2)
            dormer(end, 1, j * along * .5f, h, peak, plain, b.roof);
        dormer(end, -1, 0, h, peak, plain, b.roof);
    } else {
        dormer(end, 1, -.25f * along, h, peak, plain, b.roof);
        dormer(end, -1, .2f * along, h, peak, plain, b.roof);
    }
    Wall west = side[2], east = side[3], back = side[1];
    switch (index) {
    case 0: // Sweets: striped sticks at the door and spots on the wall
        for (int j = -1; j <= 1; j += 2) {
            V p = pt(side[0], j * 2.75f, 0, .24f);
            for (int i = 0; i < 6; i++)
                taper(p.x, p.y + .3f * i, p.z, .07f, .07f, .3f, 5, i & 1 ? 0xf6ecd2 : 0xe2577f);
            disc(side[0], j * 2.75f, 2.12f, .36f, .24f, j < 0 ? 0xe2577f : 0x59b5a8);
            disc(side[0], j * 2.75f, 2.12f, .25f, .252f, 0xf6ecd2);
            disc(side[0], j * 2.75f, 2.12f, .13f, .264f, j < 0 ? 0xe2577f : 0x59b5a8);
        }
        for (int i = 0; i < 9; i++)
            disc(west, (i % 2 ? 1 : -1) * (1.5f + .9f * some(i)), .85f + .32f * i, .11f, .056f, i % 3 ? 0xf3a7bd : 0x8fd0c4);
        vine(back, 2.2f, 3.2f, -.5f, 0xf07ba4, 3);
        break;
    case 2:
        vine(back, -3.3f, 4.2f, .7f, 0xf6ecd2, 21);
        vine(west, 2.5f, 3.9f, -.6f, 0, 25);
        barrel(east, -2.3f, 0x8a5a34);
        barrel(east, -1.66f, 0x9b6a3c);
        break;
    case 3: // Iron on the wall, and something to keep the fire in
        for (int k = 0; k < 9; k++) {
            int row = k < 4 ? 0 : k < 7 ? 1 : 2;
            float u = -1.9f + .34f * (row ? row == 1 ? k - 3.5f : k - 6 : k);
            limb(pt(back, u, .1f + .28f * row, .05f), pt(back, u, .1f + .28f * row, .42f), .15f, .15f, 5, k % 2 ? 0x8a5f3a : 0x9d6f45);
        }
        for (int j = 0; j < 3; j++)
            for (int i = 0; i < 5; i++) {
                float a = -.5f + i * 1.03f, e = a + 1.03f, u = 1.85f + (j - 1) * .5f * (j != 1), v = j == 1 ? 1.95f : 1.45f;
                slant(back, u + .16f * cosf(a), u + .16f * cosf(e), v + .16f * sinf(a), v + .16f * sinf(e), .035f, .07f, 0x5a5263);
            }
        break;
    case 4: // Somebody who paints can't leave a wall alone
        for (int k = 0; k < 2; k++) {
            Wall c = k ? east : west;
            for (int j = -1; j <= 1; j += 2)
                for (int i = 0; i < 2; i++) {
                    float u = j * (1.5f + .72f * i), v = 1.35f + .62f * ((i + k) & 1) + .1f * j;
                    Color petal = ((Color[]){0xe8703f, 0x4f9fd0, 0xf2b632, 0xc25a94})[(i * 2 + (j > 0) + k) % 4];
                    slant(c, u, u + .06f * j, .5f, v, .04f, .056f, 0x4c8f56);
                    slant(c, u, u + .3f, .8f, 1.02f, .07f, .06f, 0x5fa35f);
                    for (int q = 0; q < 6; q++)
                        disc(c, u + .06f * j + .24f * cosf(q * PI / 3), v + .24f * sinf(q * PI / 3), .13f, .058f + .002f * q, petal);
                    disc(c, u + .06f * j, v, .15f, .074f, 0xffe08a);
                }
        }
        break;
    case 5:
        vine(east, 2.2f, 3.1f, -.4f, 0, 51);
        for (int j = -1; j <= 1; j += 2) { // Colors
            panelAt(west, j * 1.9f, 1.3f, .3f, 1.5f, .06f, 0x2f6474);
            tri(pt(west, j * 1.9f - .3f, 1.3f, .06f), pt(west, j * 1.9f + .3f, 1.3f, .06f), pt(west, j * 1.9f, .95f, .06f), 0x2f6474);
            disc(west, j * 1.9f, 2.1f, .2f, .07f, 0xf2b632);
            panelAt(west, j * 1.9f, 2.78f, .36f, .07f, .08f, oak);
        }
        break;
    case 6:
        for (int i = 0; i < 7; i++) {
            pawPrint(east, -2.5f + .3f * i + (i > 3 ? 1.5f : 0), .72f + .4f * i + .1f * (i & 1), 0x9c5f35);
            pawPrint(back, 2.4f - .28f * i - (i > 3 ? 1.5f : 0), .72f + .4f * i + .1f * (i & 1), 0x9c5f35);
        }
        vine(west, -2.2f, 3, .5f, 0xffe08a, 61);
        break;
    case 7: { // Umbrellas, and water barrels for the days they're for
        static const Color cloth[] = {0xe2b04a, 0xc4574a, 0x4f9fd0, 0xf6ecd2, 0x5fa35f};
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < 8; i++) {
                float a = i * PI / 4, e = a + PI / 4;
                Wall c = k ? back : west;
                float u = k ? 0 : 2.05f, v = 1.95f;
                tri(pt(c, u, v, .3f), pt(c, u + .62f * cosf(a), v + .62f * sinf(a), .08f), pt(c, u + .62f * cosf(e), v + .62f * sinf(e), .08f),
                    cloth[(i & 1) + 2 * k]);
            }
        barrel(west, -2.35f, 0x5b7f96);
        barrel(east, 2.3f, 0x5b7f96);
        vine(back, 3.4f, 3.8f, -.4f, 0xf6f0ff, 71);
        break;
    }
    case 8: // Cogs, for a house that ticks
        for (int k = 0; k < 2; k++) {
            Wall c = k ? east : west;
            for (int i = 0; i < 3; i++) {
                float u = ((float[]){-2, -1.55f, 1.9f})[i], v = ((float[]){1.2f, 1.86f, 1.5f})[i], r = ((float[]){.36f, .27f, .42f})[i];
                Color brass = ((Color[]){0xc9913d, 0x9a6b45, 0xb5a05a})[i];
                for (int q = 0; q < 8; q++) {
                    float a = q * PI / 4 + .39f;
                    slant(c, u + r * .8f * cosf(a), u + r * 1.2f * cosf(a), v + r * .8f * sinf(a), v + r * 1.2f * sinf(a), .05f, .064f, brass);
                }
                disc(c, u, v, r, .07f + .012f * i, brass);
                disc(c, u, v, r * .4f, .084f + .012f * i, shade(brass, .55f));
            }
        }
        vine(back, -2.3f, 2.7f, .4f, 0xe0a03a, 81);
        break;
    }
}

Color cottagePaint[3] = {0xffebbf, 0x315769, 0x3d7773}; // Walls, roof and front door. See annex.c.
#if defined(__APPLE__)
// A real sill and bevel catch the key and cast short shadows on the
// plaster. Keep the panes inset behind the glazing bars at oblique views.
static void casement(Wall w, float u, float y, float r, Color paint, bool shutters) {
    float h = r * 2.09f;
    int first = nv;
    plank(w,u,y-.131f,.158f,r+.18f,.124f,.142f,heartwood);
    plank(w,u,y-.025f,.162f,r+.201f,.048f,.164f,shade(oak,1.14f));
    plank(w,u,y+h,.116f,r+.16f,.12f,.109f,heartwood);
    plank(w,u,y+h*.47f,.159f,r+.003f,.08f,.037f,heartwood);
    appleMaterial(first,DFBeam);
    first = nv;
    plank(w,u,y,.15f,.044f,h,.06f,heartwood);
    for (int j=-1; j<=1; j+=2) {
        float x = u+j*(r+.066f);
        plank(w,x,y,.115f,.061f,h,.1f,heartwood);
        plank(w,x-j*.052f,y,.178f,.017f,h,.045f,oak);
        if (shutters) {
            float edge = u+j*(r+.29f);
            for (int k=-1; k<=1; k+=2)
                panelAt(w,edge+.053f*k,y,.009f,h,.082f,shade(paint,.65f));
        }
    }
    appleMaterial(first,DFPost);
    if (shutters) {
        for (int j=-1; j<=1; j+=2) {
            for (int k=0; k<2; ++k) {
                float x=u+j*(r+.312f), base=y+h*(.1f+k*.71f);
                panelAt(w,x,base+.012f,.114f,.053f,.176f,shadow);
                panelAt(w,x+.073f*j,base+.022f,.016f,.033f,.18f,copper);
            }
        }
    }
}

// Each overlapping course has a shallow nose at the drip edge. The
// continuous base hides the sky between slates when seen from below.
static void slateCourse(Wall end, float d, float w, int side, int course,
                        float h, float peak, Color tint) {
    int start = nv, count = (int)ceilf(d*3.33f);
    float u = course*.2f, v = u+.2f;
    float high = h+peak*(1-u)+u*u*.19f-.14f*u;
    float low = h+peak*(1-v)+v*v*.19f-.14f*v;
    float a = side*w*u, b = side*w*v;
    quad(pt(end,a,high,-d),pt(end,a,high,d),pt(end,b,low,d),pt(end,b,low,-d),
         shade(tint,.58f));
    float pitch = (2.f*d)/count;
    float phase = course&1 ? .5f : 0.f;
    for (int i=0; i<count+(course&1); ++i) {
        float x = fmaxf(-d,-d+(i-phase)*pitch) + .006f;
        float z = fminf(d,-d+(i+1-phase)*pitch) - .006f;
        float wobble = some(i*23 + 97*course + 7*side);
        float lip = b+side*(.024f+.022f*wobble);
        Color slate = shade(tint,.95f+.094f*some(i*31+41*course));
        V p=pt(end,lip,low+.048f,x), q=pt(end,lip,low+.048f,z);
        quad(pt(end,a,high+.009f,x),pt(end,a,high+.009f,z),q,p,slate);
        V l=pt(end,lip+.022f*side,low+.025f,x+.017f);
        V r=pt(end,lip+.022f*side,low+.025f,z-.017f);
        quad(p,q,r,l,shade(slate,1.19f));
        quad(l,r,pt(end,b,low-.012f,z),pt(end,b,low-.012f,x),shade(slate,.59f));
    }
    appleMaterial(start,end.nx ? DFRoofX : DFRoofZ);
}
#endif

static void facade(Wall w, int style, float h, float peak, Color roof, bool front, bool gable) {
    float a = w.width;
    bool tall = h > 4.18f;
    Color shutters = style == 2   ? 0x407d76
                     : style == 0 ? 0x607f57
                     : style == 1 ? 0x416a82
                                  : shade(roof, .96f);
    panelAt(w, 0, .46, a, .14, .042, heartwood);
    panelAt(w, 0, h - .26, a, .26, .047, shadow);
    panelAt(w, 0, h - .32, a, .09, .069, oak);
    for (int j = -1; j <= 1; j += 2) {
        float edge = (a - .12f) * j;
        panelAt(w, edge, -.25f, .136f, h + .33f, .052, heartwood);
        panelAt(w, edge - .046f * j, .32f, .034f, h - .43f, .068, oak);
        slant(w, edge, edge - j * .88f, h - 1.22f, h - .22f, .096, .07, heartwood);
        if (a > 3.45f || front) {
            glass(w, j * a * .615f, 1.057f, front ? .408f : .524f, shutters,
                  style != 3 && a > 3.48f);
#if defined(__APPLE__)
            casement(w, j*a*.615f, 1.057f, front ? .408f : .524f, shutters,
                     style != 3 && a > 3.48f);
#endif
        }
        if (tall) {
            panelAt(w, j * a * .42f, 2.926, .087, h - 2.93f, .06, heartwood);
            slant(w, j * a * .43f, j * a * .12f, 3.025, h - .26, .085, .07, heartwood);
        }
    }
    if (tall) {
        panelAt(w, 0, 2.838, a, .19, .074, heartwood);
        for (int i = -1; i <= 1; i += 2) {
            glass(w, i * a * .684f, 3.227, .385, shutters, false);
#if defined(__APPLE__)
            casement(w, i*a*.684f, 3.227f, .385f, shutters, false);
#endif
        }
    }
    if (front) {
#if defined(DF_IOS_PORT)
        dfVillageDoor(w,style,cottagePaint[2],roof);
#else
        threshold(w, style == 1 ? cottagePaint[2] : 0x994c2d);
#endif
    } else if (a <= 3.45f) {
        glass(w, 0, 1.035f, .62, shutters, true);
#if defined(__APPLE__)
        casement(w, 0, 1.035f, .62f, shutters, true);
#endif
    } else
        panelAt(w, 0, .41f, .117f, h - .56f, .049, heartwood);
    if (!gable)
        return;
    tri(pt(w, -a, h, 0), pt(w, a, h, 0), pt(w, 0, h + peak, 0), style == COTTAGE_HOUSE && cottagePaint[0] != 0xffebbf ? shade(cottagePaint[0], .88f) : shade(chalk, .72f));
#if defined(__APPLE__)
    appleMaterial(nv-3,DFPlaster);
#endif
    panelAt(w, 0, h, .082f, peak, .04f, heartwood);
    for (int j = -1; j <= 1; j += 2) {
        slant(w, j * (a - .16f), 0, h, h + peak - .123f, .126, .042, heartwood);
        slant(w, j * a * .47f, j * a * .47f, h, h + peak * .53f, .077, .04, heartwood);
        slant(w, j * a * .47f, .05f * j, h, h + peak * .53f, .071, .043, heartwood);
    }
    diamondPane(w, h + peak * .366f, heartwood, lamp);
}
static void shingles(Wall end, float d, float h, float peak, Color roof) {
    float w = end.width + .53f;
    d += .56f;
    for (int j = -1; j <= 1; j += 2) {
        // Long curved roof kicks out at the eaves. Cut individual courses
        // into groups of slates rather than modeling thousands of shingles.
        for (int i = 0; i < 5; i++) {
            float u = i * .2f, v = u + .2f;
            float a = h + peak * (1 - u) + u * u * .19f,
                  b = h + peak * (1 - v) + v * v * .19f - .14f;
            Color tint = shade(roof, (j < 0 ? .82f : 1.1f) * (1 - .052f * i));
#if defined(__APPLE__)
            a -= .14f*u;
            b += .14f*(1-v);
            slateCourse(end,d,w,j,i,h,peak,tint);
#else
            for (int k = 0; k < 4; k++) {
                float x = -d + k * d * .5f, y = x + d * .5f;
                quad(pt(end, u * w * j, a, x), pt(end, u * w * j, a, y), pt(end, v * w * j, b, y),
                     pt(end, v * w * j, b, x), shade(tint, .974f + .046f * ((i + k * 5) % 3)));
            }
#endif
            for (int k = -1; k <= 1; k += 2) {
                float z = d * k;
                quad(pt(end, u * w * j, a, z), pt(end, v * w * j, b, z),
                     pt(end, v * w * j, b - .211f, z), pt(end, u * w * j, a - .211f, z),
                     i % 2 ? heartwood : shade(heartwood, 1.12f));
            }
        }
        quad(pt(end, w * j, h - .169, -d), pt(end, w * j, h - .169, d), pt(end, w * j, h + .058, d),
             pt(end, w * j, h + .058, -d), heartwood);
        quad(pt(end, w * j, h - .17, -d), pt(end, w * j, h - .17, d), pt(end, 0, h - .17, d),
             pt(end, 0, h - .17, -d), shadow);
    }
#if defined(__APPLE__)
    int ridge = (int)ceilf(2*d/.63f), start = nv;
    for (int k=0; k<ridge; ++k) {
        float a = -d-.13f + (2*d+.26f)*k/ridge;
        float b = -d-.13f + (2*d+.26f)*(k+1)/ridge;
        linkBeam(pt(end,0,h+peak,a),pt(end,0,h+peak,b),.167f,.184f,10,
                 shade(roof,.77f+.22f*some(k)));
        limb(pt(end,0,h+peak,b-.043f),pt(end,0,h+peak,b+.012f),.197f,.197f,10,
             shade(roof,.64f));
    }
    appleMaterial(start,end.nx ? DFRoofX : DFRoofZ);
#else
    limb(pt(end, 0, h + peak, -d - .13f), pt(end, 0, h + peak, d + .13f), .155, .155, 5,
         shade(roof, .69f));
#endif
    for (int j = -1; j <= 1; j += 2) {
        V finial = pt(end, 0, h + peak - .096f, j * d);
        taper(finial.x, finial.y, finial.z, .163, .111, .48, 5, heartwood);
        taper(finial.x, finial.y + .43f, finial.z, .14, 0, .25, 5, copper);
    }
}

static float roofPeak(int index) {
    return index == 1 ? 3.52f : index == 2 ? 3.68f : index == 3 ? 1.95f : 2.61f;
}
#if defined(__APPLE__)
// Drop endpoints use the same ridges as the visible village houses.
static bool northGable(int index) {
    return index == 1 || index == 2 || index == 4 || index == 7;
}
float appleRainFloor(int area, float x, float z) {
    if (area != FIELD) return surface(area,x,z);
    if (fabsf(x)<32 && fabsf(z)<25) {
        for (int i=0; i<nhouses; ++i) {
            House h = houses[i];
            float dx = fabsf(x-h.x), dz = fabsf(z-h.z);
            if (dx <= h.w+.21f && dz <= h.d+.21f) {
                float across = northGable(i) ? dx/h.w : dz/h.d;
                return ground(h.x,h.z) + h.h + .11f + (1-across)*roofPeak(i);
            }
        }
    }
    float y = surface(area,x,z);
    return greyDepth(x,z)>0 ? fmaxf(y,waterline(x)) : y;
}
// Collect window light only from the camera side of an actual facade.
// Fading as the wall turns edge-on keeps its glow off the other rooms.
static void roomLights(Wall w, bool front, float dark) {
    float along = (eye.x-w.x)*w.nx + (eye.z-w.z)*w.nz;
    float gain = dark*clamp(along*.76f,0,1);
    if (gain <= .02f)
        return;
    if (front) {
        V door = pt(w,1.08f,1.91f,.44f);
        dfFXLight(door.x,door.y,door.z,4.34f,0xffac49,1.86f*gain);
        dfFXFlare(door.x,door.y,door.z,1.36f,lamp,.67f*gain);
    }
    int n = front || w.width > 3.45f;
    for (int j = -n; j <= n; j += 2) {
        float u = j*w.width*.615f, y = front ? 1.48f : 1.637f;
        V glow = pt(w,u,y,.48f), light = pt(w,u,y,.71f);
        dfFXLight(light.x,light.y,light.z,3.19f,0xffb554,1.46f*gain);
        dfFXFlare(glow.x,glow.y,glow.z,1.64f,lamp,.38f*gain);
    }
}
void appleVillageEffects(int index, float time, float daylight) {
    House b = houses[index];
    float groundY = ground(b.x,b.z);
    float top = groundY+b.h+roofPeak(index)+1.18f;
    dfFXSmoke(b.x+b.w*.63f,top,b.z+.6f,.92f,time+index,0xdacdc1);
    if (daylight < .98f)
        for (int j = -1; j <= 1; j += 2) {
            roomLights((Wall){b.x,groundY,b.z+b.d*j,0,j,b.w},j<0,1-daylight);
            roomLights((Wall){b.x+b.w*j,groundY,b.z,j,0,b.d},false,1-daylight);
        }
}
#endif

int upClose[2]; // Which corners of a house are too small to see from across the village
void house(int index) {
    static const Color plaster[] = {0xf4c37f, 0xffebbf, 0xeeb06a, 0xcd8553, 0xe9ddb3,
                                    0xffc28b, 0xd6a06f, 0xcc9867, 0xffc876};
    House b = houses[index];
    bool ours = index == COTTAGE_HOUSE;
    if (ours)
        b.roof = cottagePaint[1];
    float x = b.x, z = b.z, y = ground(x, z), w = b.w, d = b.d, h = b.h;
#if defined(__APPLE__)
    bool north = northGable(index);
#else
    bool north = index == 1 || index == 2 || index == 4 || index == 7;
#endif
    float peak = roofPeak(index);
#if defined(__APPLE__)
    int wall = nv;
#endif
    box3(x, y - 1.6f, z, w, h + 1.6f, d, ours ? cottagePaint[0] : plaster[index % COUNT(plaster)]);
#if defined(__APPLE__)
    appleMaterial(wall,DFPlaster);
    wall = nv;
#endif
    box3(x, y - 1.15f, z, w + .034f, 1.63f, d + .034f, 0x70606a);
#if defined(__APPLE__)
    appleMaterial(wall,DFStone);
#endif
    for (int j = -1; j <= 1; j += 2) {
        facade((Wall){x, y, z + d * j, 0, j, w}, index, h, peak, b.roof, j == -1, north);
        facade((Wall){x + w * j, y, z, j, 0, d}, index, h, peak, b.roof, false, !north);
    }
    shingles((Wall){x, y, z, north ? 0 : 1, north ? -1 : 0, north ? w : d}, north ? d : w, h, peak,
             b.roof);
    upClose[0] = nv;
    if (ours) { // The rest is up to you. See annex.c.
        for (int j = -1; j <= 1; j += 2) {
            plinth((Wall){x, y, z + d * j, 0, j, w}, 60 + j);
            plinth((Wall){x + w * j, y, z, j, 0, d}, 70 + j);
            dormer((Wall){x, y, z, 0, -1, w}, j, j < 0 ? .1f : .9f, h, peak, cottagePaint[0], b.roof);
        }
        vine((Wall){PARLOR_X, ground(PARLOR_X, PARLOR_Z), PARLOR_Z, 0, 1, PARLOR_WIDE}, 0, 2, .12f, 0xf07ba4, 63);
        vine((Wall){x - w, y, z, -1, 0, d}, 1.75f, 2.9f, .4f, 0xfff0d4, 67);
    } else
        dressed(index, b, y, peak, north);
    upClose[1] = nv;
    if (index == 5)
        watchHouse(x, y, z - d);
    float top = y + h + peak + .7f;
    x += w * .63f;
    z += .6f;
#if defined(__APPLE__)
    wall = nv;
#endif
    box3(x, y + h - .23f, z, .383, peak + .96, .413, 0x995940);
    for (int i = 0; i < 5; i++) {
        float u = (i % 2) * .275f - .142f;
        box3(x + u, top - .47f - i * .376f, z - .414f, .116, .15, .014f, 0xc17b5b);
    }
    box3(x, top - .18f, z, .534, .335, .546, heartwood);
    box3(x, top + .14f, z, .412, .246, .41, 0xb76c4c);
#if defined(__APPLE__)
    box3(x, top-.27f, z, .427f, .115f, .463f, 0xb17256);
    box3(x, top+.38f, z, .449f, .086f, .45f, 0xc37c56);
    box3(x, top+.464f, z, .29f, .009f, .297f, 0x271e31);
    appleMaterial(wall,DFStone);
#endif
}

// Worn stones from the bell to the shop, the forge and the inn. Sunk well in.
static void paving(void) {
#if defined(__APPLE__)
    int start = nv;
#endif
    static const Color worn[] = {0xb09a86, 0xa08d80, 0xbfa88e, 0x968478};
    static const float way[][4] = {{-1, -1.6f, 5, -6}, {-.6f, 1.6f, 6, 1.4f}, {-5.2f, 1, -9.6f, 1.2f}, {-3, 3.4f, -1.4f, 9}};
    for (int k = 0; k < (int)COUNT(way); k++) {
        float dx = way[k][2] - way[k][0], dz = way[k][3] - way[k][1], far = dist(dx, dz);
        int n = (int)(far / .82f);
        for (int i = 0; i < n; i++) {
            float v = (i + .5f) / n, off = (i & 1 ? .36f : -.36f) + .2f * (some(k * 50 + i) - .5f);
            float x = way[k][0] + dx * v - dz / far * off, z = way[k][1] + dz * v + dx / far * off, r = .33f + .13f * some(k * 50 + i + 25);
            // Only the top and the worn edge. Nobody will ever see under it.
            float y = ground(x, z) + .035f;
            int sides = 5 + (i & 1);
            Color c = worn[hash(k * 31 + i) % 4];
            for (int q = 0; q < sides; q++) {
                float a = q * 2 * PI / sides, e = a + 2 * PI / sides;
                V p = {x + r * .82f * cosf(a), y, z + r * .82f * sinf(a)}, o = {x + r * .82f * cosf(e), y, z + r * .82f * sinf(e)};
                quad((V){x + r * cosf(a), y - .13f, z + r * sinf(a)}, p, o, (V){x + r * cosf(e), y - .13f, z + r * sinf(e)}, shade(c, .8f));
                if (q > 0 && q < sides - 1)
                    tri((V){x + r * .82f, y, z}, o, p, c);
            }
        }
    }
#if defined(__APPLE__)
    appleMaterial(start,DFStonePath);
#endif
}

// The flood bell hangs over an empty ring of paving stones.
static void belfry(void) {
    float x = -3, z = 1;
    taper(x, -.16, z, 2.04, 1.96, .32, 10, 0x615561);
    taper(x, .16, z, 1.87, 1.82, .23, 10, 0x988375);
    taper(x, .39, z, 1.22, 1.19, .077, 10, 0x4c3c49);
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            float a = x + j * 1.12f, b = z + k * 1.12f;
            box3(a, .38f, b, .265f, 5.36f, .265f, heartwood);
            box3(a, .43f, b, .326f, .51f, .326f, 0x70606a);
            box3(a, .89f, b, .297f, .128f, .299f, 0xc18a45);
            box3(a, 4.76f, b, .301f, .16f, .301f, copper);
            box3(a, 5.35f, b, .311f, .42f, .311f, oak);
            limb((V){a, 4.1f, b}, (V){x + .24f * j, 5.58f, b}, .124, .135, 5, heartwood);
            limb((V){a, 4.1f, b}, (V){a, 5.58f, z + .24f * k}, .124, .135, 5, heartwood);
        }
        Wall w = {x, 0, z + 1.38f * j, 0, j, 1.3f};
        lampAt(w, 1.1f, 2.41f);
        lampAt(w, -1.1f, 2.41f);
        box3(x, 5.63f, z + 1.22f * j, 1.69, .36, .14, heartwood);
        box3(x + 1.22f * j, 5.63f, z, .14, .36, 1.69, heartwood);
    }
    // Leave the south face free for the pipe console. The noticeboard
    // looks east over the square, entirely within the bell footprint.
    box3(x + 1.26f, .77f, z, .058f, 1.38f, 1.045f, heartwood);
    box3(x + 1.286f, 2.11f, z, .116f, .11f, 1.108f, copper);
    box3(x + 1.286f, .76f, z, .106f, .092f, 1.08f, oak);
    Wall board = {x + 1.318f, 0, z, 1, 0, 1};
    for (int i = 0; i < 5; ++i) {
        float u = i < 3 ? (i - 1) * .602f : (i - 3.5f) * .674f;
        float v = (i < 3 ? 1.52f : .946f) - .045f * (i & 1);
        panelAt(board, u, v, .253f, .483f, .014f, i % 2 ? 0xe8bc70 : 0xffebb7);
        panelAt(board, u - .047f, v + .112f, .132f, .026f, .036f, 0x804538);
        panelAt(board, u, v + .201f, .175f, .026f, .036f, 0x804538);
        panelAt(board, u, v + .285f, .175f, .035f, .036f, 0x804538);
        panelAt(board, u, v + .389f, .041f, .087f, .036f, i % 2 ? 0x356879 : 0xc44933);
    }
    // Dark interior visible from below, with no clapper.
    taper(x, 2.93f, z, 1.1f, 1.068f, .112f, 14, 0xc9772b);
    taper(x, 3.042f, z, 1.098f, .83f, .25f, 14, 0xffce56);
    taper(x, 3.292f, z, .83f, .568f, 1.01f, 14, 0xe79e30);
    taper(x, 4.302f, z, .568f, .379f, .32f, 14, 0xf6ba43);
    taper(x, 3.462f, z, .81f, .769f, .094f, 14, 0xb8652e);
    taper(x, 4.62f, z, .399f, .26f, .131f, 10, 0x97522c);
    taper(x, 4.75f, z, .168f, .159f, .987f, 7, shadow);
    taper(x, 3.83f, z, .51f, 1.041f, -.88f, 14, 0x663433);
    box3(x, 5.94, z, 1.81, .28, 1.81, shadow);
    taper(x, 6.22, z, 2.814, 1.952, .68, 4, 0x376578);
    taper(x, 6.88, z, 1.966, .688, 1.524, 4, 0x417a83);
    taper(x, 8.401, z, .689, .19, 1.031, 4, 0x285674);
    taper(x, 9.32, z, .237, .084, 1.22, 7, copper);
    taper(x, 10.51, z, .248, 0, .613, 5, lamp);
}

static void shopCanopy(void) {
    // Vico trades under a striped awning at market cross.
    Wall w = {FRUIT_X, 0, FRUIT_Z, -1, 0, 1.71f};
    for (int i = 0; i < 9; i++) {
        float u = (i - 4.5f) * STRIPE_WIDTH;
        Color c = i % 2 ? 0xffdf92 : 0x297b7a;
        quad(pt(w, u, 3.14, -.32), pt(w, u + STRIPE_WIDTH, 3.14, -.32), pt(w, u + STRIPE_WIDTH, 2.56, CLOTH_FRONT),
             pt(w, u, 2.56, CLOTH_FRONT), c);
        quad(pt(w, u, 3.14, -.32), pt(w, u + STRIPE_WIDTH, 3.14, -.32), pt(w, u + STRIPE_WIDTH, 2.62, -CLOTH_BACK),
             pt(w, u, 2.62, -CLOTH_BACK), shade(c, .72f));
        panelAt(w, u + .2035f, 2.312, .2035, .25, CLOTH_FRONT, shade(c, .84f));
        tri(pt(w, u, 2.324, CLOTH_FRONT), pt(w, u + .406, 2.324, CLOTH_FRONT), pt(w, u + .2, 2.154, CLOTH_FRONT),
            shade(c, .84f));
    }
    for (int j = -1; j <= 1; j += 2) {
        V p = pt(w, 1.625 * j, 0, .388);
        box3(p.x, 0, p.z, .103, 3, .103, heartwood);
        limb(pt(w, 1.625 * j, 2.021, .41), pt(w, 1.625 * j, 2.536, 1.24), .066, .064, 5, oak);
    }
    box3(w.x, 0, w.z, .676, .86, 1.744, oak);
    box3(w.x, .826, w.z, .751, .142, 1.809, heartwood);
    box3(w.x, .145, w.z, .712, .112, 1.783, heartwood);
    for (int j = -1; j <= 1; j++) {
        box3(w.x, .96, w.z + j * 1.123, .55, .155, .548, 0xb56839);
        for (int k = 0; k < 5; k++) {
            V p =
                pt(w, j * 1.14 + .34f * sinf(2 * PI * k / 5), 1.115f, .259f * cosf(2 * PI * k / 5));
            Color tint = j < 0 ? 0xe95c33 : j == 0 ? 0xe4ad39 : 0x9fca51;
            taper(p.x, p.y, p.z, .135, .189, .158, 5, tint);
            taper(p.x, p.y + .156f, p.z, .188, .088, .098, 5, shade(tint, 1.19f));
        }
    }
    lampAt(w, 1.553f, 1.93f);
}

// Every door you can go through has something hanging over it. You don't have to be able to read.
enum { HAMMER, TANKARD, LOLLIPOP, PAINTED_SUN, PAW, UMBRELLA, CLOCK };
static void signArt(Wall w, int sign) {
    const float d = .114f, m = -.86f;
    switch (sign) {
    case LOLLIPOP:
        panelAt(w, 0, m - .32f, .035f, .3f, d, 0xf6ecd2);
        disc(w, 0, m + .1f, .26f, d, 0xf6ecd2);
        disc(w, 0, m + .1f, .19f, d + .01f, 0xe2577f);
        disc(w, 0, m + .1f, .11f, d + .02f, 0xf6ecd2);
        disc(w, 0, m + .1f, .05f, d + .03f, 0xe2577f);
        break;
    case PAINTED_SUN:
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3 + .2f, u = cosf(a), v = sinf(a);
            tri(pt(w, u * .4f, m + v * .36f, d), pt(w, u * .2f - v * .07f, m + v * .2f + u * .07f, d),
                pt(w, u * .2f + v * .07f, m + v * .2f - u * .07f, d), 0xe8932f);
        }
        disc(w, 0, m, .19f, d + .01f, 0xf2b632);
        break;
    case PAW:
        disc(w, 0, m - .1f, .2f, d, 0xf6ecd2);
        for (int i = -1; i <= 1; i++)
            disc(w, .22f * i, m + (i ? .15f : .24f), .09f, d, 0xf6ecd2);
        break;
    case UMBRELLA:
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 4, b = a + PI / 4;
            tri(pt(w, 0, m, d), pt(w, .38f * cosf(a), m + .34f * sinf(a), d), pt(w, .38f * cosf(b), m + .34f * sinf(b), d),
                i % 2 ? 0xe2b04a : 0xc4574a);
        }
        panelAt(w, 0, m - .3f, .025f, .3f, d, 0xf6ecd2);
        panelAt(w, .06f, m - .32f, .08f, .05f, d, 0xf6ecd2);
        break;
    default:
        disc(w, 0, m, .32f, d, 0xe2b04a);
        disc(w, 0, m, .26f, d + .01f, 0xf6ecd2);
        panelAt(w, 0, m, .02f, .2f, d + .02f, shadow); // Three o'clock
        panelAt(w, .08f, m - .02f, .09f, .04f, d + .02f, shadow);
    }
}
static void signboard(Wall wall, float u, float y, int sign) {
    static const Color ground[] = {0x73302a, 0x205050, 0x8f3d5c, 0x3f7f96, 0x9a5a2c, 0x54407c, 0x3a5272};
    bool inn = sign == TANKARD;
    limb(pt(wall, u, y, 0), pt(wall, u, y, 1.814), .074, .066, 5, heartwood);
    Wall plaque = wall;
    V center = pt(wall, u, y, 1.083);
    plaque.x = center.x;
    plaque.y = y;
    plaque.z = center.z;
    for (int j = -1; j <= 1; j += 2) {
        V top = pt(wall, u, y, 1.083 + j * .441f);
        limb(top, (V){top.x, top.y - .396f, top.z}, .027, .026, 4, copper);
    }
    box3(center.x, y - 1.35f, center.z, .084, 1, .674, heartwood);
    for (int j = -1; j <= 1; j += 2) {
        plaque.nx = j;
        plaque.nz = 0;
        panelAt(plaque, 0, -1.228, .595, .769, .089, ground[sign]);
        if (inn) {
            panelAt(plaque, 0, -1.046, .262, .288, .114, lamp);
            panelAt(plaque, 0, -.772, .311, .059, .114, copper);
            panelAt(plaque, 0, -.689, .094, .083, .114, lamp);
            slant(plaque, .191, .37, -.965, -.69, .068, .119, lamp);
            slant(plaque, -.215, -.369, -.981, -.826, .063, .119, copper);
        } else if (sign > TANKARD)
            signArt(plaque, sign);
        else {
            panelAt(plaque, 0, -.88, .401, .206, .114, lamp);
            panelAt(plaque, 0, -1.124, .289, .069, .114, lamp);
            panelAt(plaque, 0, -1.06, .13, .206, .114, lamp);
        }
    }
}

#if defined(DF_IOS_PORT)
// The middle of the sun plaque used to fill the whole lens, even with
// the rider hidden. Keep it out of the static district mesh. Fade the
// arm, both hangers and the painted face together, from either direction.
void dfSunShop(const Game *g) {
    Point at=dfSunSign();
    if (!inView(at.x,at.z,2.3f)) return;
    House b=houses[DFHouseOfSun];
    float y=fminf(3.834f,b.h+.05f);
    Wall w={b.x,ground(b.x,b.z),b.z-b.d,0,-1,b.w};
    DFSight s=dfSightBegin(g,(V){at.x,w.y+y,at.z},.75f);
    float dx=fabsf(eye.x-at.x),dz=fmaxf(0,fabsf(eye.z-at.z)-.785f);
    float dy=fmaxf(0,fabsf(eye.y-(w.y+y-.675f))-.736f);
    float fade=clamp((sqrtf(dx*dx+dy*dy+dz*dz)-.63f)/1.11f,0,1);
    if (g->p.riding && g->page==PLAY) {
        // A sign level with the saddle can already cross an antler or
        // a rider's back before its center enters the camera segment.
        float u=g->p.x-at.x, v=fmaxf(0,fabsf(g->p.z-at.z)-.72f);
        fade=fminf(fade,clamp((hypotf(u,v)-1.27f)/1.24f,0,1));
    }
    int level=(int)(.5f+16*fade*fade*(3-2*fade));
    if (level<s.level) s.level=level;
#if defined(DF_REPLAY_AUDIT)
    if (dfReinsView) dfRowanTrace.sign=s.level;
#endif
    signboard(w,at.x-b.x,y,PAINTED_SUN);
    dfSightEnd(s);
}
#endif

static void forge(void) {
    for (int i = 0; i < 6; i++) {
        float x = 6.5f + i * .48f;
        box3(x, -.19f, 2.6f, .237, .44, .732, i % 2 ? 0x756675 : 0x675568);
    }
    box3(7.5, .249, 2.6, .563, .21, .422, shadow);
    box3(7.5, .455, 2.6, .261, .419, .281, 0x393047);
    box3(7.5, .826, 2.6, .713, .256, .356, 0x524657);
    limb((V){6.81, 1, 2.6}, (V){6.27, 1.057, 2.6}, .152, .043, 6, 0x746878);
    // A hot bar stays on the anvil while Talla turns to greet visitors.
    limb((V){7.12f, 1.118f, 2.327f}, (V){7.89f, 1.118f, 2.327f}, .053f, .038f, 5, 0xff9727);
    box3(8.74, .256, 2.71, .484, .843, .561, 0x873c32);
#if defined(__APPLE__)
    int coals = nv;
#endif
    box3(8.74, .914, 2.71, .449, .285, .509, 0xff8930);
#if !defined(__APPLE__)
    for (int i = 0; i < 6; i++) {
        float a = i * .167f - .41f;
        taper(8.75f + a, 1.039f, 2.69f + .13f * sinf(i * 2), .157, 0, i % 2 ? .427f : .72f, 5,
              i % 2 ? lamp : 0xf65923);
    }
#else
    // The flame and sparks move each frame. Keep the hot coals emissive.
    appleMaterial(coals,0);
#endif
}

void villageDetails(int X, int Z) {
#define WITHIN(x, z) ((x) >= X && (x) < X + 16 && (z) >= Z && (z) < Z + 16)
    if (WITHIN(-3, 1)) {
        belfry();
        paving();
    }
    if (WITHIN(6, -7))
        shopCanopy();
    if (WITHIN(7, 2)) {
        forge();
        signboard((Wall){12, 0, 3, 0, -1, 3.3f}, -2.97f, 3.91f, HAMMER);
    }
    if (WITHIN(-12, 2))
        signboard((Wall){-12, 0, 2, 0, -1, 4}, 3.431f, 3.834f, TANKARD);
    static const uint8_t trade[] = {[0] = LOLLIPOP, [4] = PAINTED_SUN, [6] = PAW, [7] = UMBRELLA, [8] = CLOCK};
    for (int i = 0; i < (int)COUNT(trade); i++) {
        House b = houses[i];
#if defined(DF_IOS_PORT)
        if (i==DFHouseOfSun) continue;
#endif
        if (trade[i] && WITHIN(b.x, b.z))
            signboard((Wall){b.x, ground(b.x, b.z), b.z - b.d, 0, -1, b.w}, .33f - b.w, fminf(3.834f, b.h + .05f), trade[i]);
    }
#undef WITHIN
}
