#include "dungeon.h"
#include "thicket.h"
#include "masonry.h"

// The Glass Coast, the tide caves and the observatory. The sand and the rock are
// baked once. The sea isn't, because it changes its mind.
enum {
    SAND = 0xe6d3a4,
    WETSAND = 0xb39d7e,
    CHALKY = 0xd6c6b4,
    CHALKDARK = 0xa08f92,
    DUNEGRASS = 0x8fae6a,
    DRIFTPLANK = 0xa98d74,
    DRIFTDARK = 0x6f5a55,
    SHALLOW = 0x8fe0d4,
    DEEPSEA = 0x2f86a6,
    FARSEA = 0x3a7f9e,
    FOAM = 0xf6fffb,
    CAVEROCK = 0x3f6470,
    CAVEDARK = 0x24404f,
    BRICK = 0xb0664a,
    BRASSWORK = 0xd9a03f,
    LINEN = 0xf2e6cc,
    NIGHTWALL = 0x4a4672,
    NIGHTDOME = 0x2c2c58,
    SUNBEAM = 0xffe9a8
};
#define SEALEVEL -.12f
static const Color five[] = {0x5fa8ff, 0xf4fbff, 0x6fd39a, 0xffd25a, 0xff6f5e}; // River, wing, glass, lamp, hammer
static float grain(int i) {
    float v = sinf(i * 97.3f + 2.7f) * 31871.9f;
    return v - floorf(v);
}
static void tuft(float x, float z, int i) {
    for (int k = -1; k <= 1; k++)
        tri((V){x + .07f * k - .05f, 0, z}, (V){x + .07f * k + .05f, 0, z + .04f}, (V){x + .24f * k + .1f * sinf(i), .52f - .1f * k * k, z + .1f}, i % 2 ? DUNEGRASS : 0xb7c27a);
}
// Chalk, in level beds with a line of flints between them, and grass on top like a
// bad haircut. It leans back as it rises and never stands out past the old foot.
static void cliff(V a, V b, float high, float drop, int seed) {
    enum { BEDS = 5 };
    static const float up[BEDS + 1] = {0, .14f, .34f, .56f, .8f, 1}, back[BEDS + 1] = {0, .16f, .3f, .74f, .86f, 1.3f};
    static const Color bed[BEDS] = {0xa08f92, 0xd6c6b4, 0xc4b0a4, 0xe2d4c2, 0xcdb9a4};
    float len = dist(b.x - a.x, b.z - a.z), nx = -(b.z - a.z) / len, nz = (b.x - a.x) / len; // Towards the beach
    int n = (int)(len / 2);
    V p[BEDS + 1][2];
    for (int i = 0; i <= n; i++) {
        float u = i / (float)n, h = high * (1 - drop * u * u) * (.88f + .18f * grain(seed + i)), fold = .8f * grain(seed + i * 3 + 1);
        for (int k = 0; k <= BEDS; k++) {
            float in = back[k] + fold * (1 - up[k] * .5f) + .2f * grain(seed + i * 11 + k * 5);
            p[k][1] = (V){a.x + (b.x - a.x) * u - nx * in, k ? h * up[k] : -.4f, a.z + (b.z - a.z) * u - nz * in};
        }
        if (i) {
            for (int k = 0; k < BEDS; k++) {
                float t = .9f + .16f * grain(seed + i * 5 + k * 9);
                V o = p[k][0], q = p[k][1], r = p[k + 1][1], s = p[k + 1][0];
                if ((i + k) & 1) {
                    tri(o, q, r, shade(bed[k], t));
                    tri(o, r, s, shade(bed[k], t * 1.06f));
                } else {
                    tri(o, q, s, shade(bed[k], t * 1.05f));
                    tri(q, r, s, shade(bed[k], t * .97f));
                }
            }
            V m = {(p[2][0].x + p[2][1].x) / 2 + nx * .03f, (p[2][0].y + p[2][1].y) / 2, (p[2][0].z + p[2][1].z) / 2 + nz * .03f};
            if (i % 2)
                limb(m, (V){m.x + nx * .1f, m.y, m.z + nz * .1f}, .13f, .07f, 5, 0x5a5468); // A flint
            V q = p[BEDS][1], r = p[BEDS][0];
            q.x -= nx * 5, q.z -= nz * 5, r.x -= nx * 5, r.z -= nz * 5;
            quad(p[BEDS][0], p[BEDS][1], q, r, shade(DUNEGRASS, .9f + .2f * grain(seed + i)));
            for (int k = 0; k < 3; k++) { // Turf, hanging over the edge to look
                float f = (k + .5f) / 3;
                V t = {p[BEDS][0].x + (p[BEDS][1].x - p[BEDS][0].x) * f, p[BEDS][0].y + (p[BEDS][1].y - p[BEDS][0].y) * f, p[BEDS][0].z + (p[BEDS][1].z - p[BEDS][0].z) * f};
                limb((V){t.x - nx * .1f, t.y + .06f, t.z - nz * .1f}, (V){t.x + nx * .34f, t.y - .3f - .3f * grain(seed + i * 3 + k), t.z + nz * .34f}, .26f, .04f, 5, shade(DUNEGRASS, .84f + .1f * k));
            }
            if (grain(seed + i * 17) > .74f) // Something pink has got a roothold
                for (int k = 0; k < 4; k++) {
                    V t = {p[3][1].x + nx * .16f, p[3][1].y + .1f * (k % 2), p[3][1].z + nz * .16f};
                    taper(t.x + .16f * nz * (k - 1.5f), t.y, t.z + .16f * nx * (k - 1.5f), .1f, .03f, .16f, 5, k % 2 ? 0xf0a0b8 : DUNEGRASS);
                }
            if (grain(seed + i * 7) > .4f) // And what has come down
                boulder(p[0][1].x + nx * .1f, -.1f, p[0][1].z + nz * .1f, .34f + .3f * grain(i + seed), .4f + .3f * grain(i * 3), i % 2 ? CHALKY : CHALKDARK, seed + i);
        }
        for (int k = 0; k <= BEDS; k++)
            p[k][0] = p[k][1];
    }
}
static void bigShell(float x, float z, float turn) {
    limb((V){x, 0, z}, (V){x, .9f, z}, .16f, .11f, 6, DRIFTDARK);
    taper(x, .82f, z, .34f, .3f, .1f, 8, DRIFTPLANK);
    Stand q = {{x, 1.36f, z}, sinf(turn), cosf(turn), 1, 1};
    V was = {0, 0, 0};
    for (int i = 0; i <= 13; i++) { // Round and round, and out at the end
        float a = i * .62f, r = .05f + .04f * i;
        V at = {.11f * sinf(i * .3f), r * cosf(a), r * sinf(a)};
        if (i)
            part(&q, was, at, .05f + .021f * i, .05f + .021f * (i + 1), 8, i % 2 ? 0xffe2c4 : 0xf2a98a);
        was = at;
    }
    part(&q, was, (V){was.x, was.y + .1f, was.z + .5f}, .33f, .46f, 10, 0xffd9c2);
    int first = nv;
    part(&q, (V){was.x, was.y + .1f, was.z + .5f}, (V){was.x, was.y + .1f, was.z + .52f}, .38f, .38f, 10, 0xe07a86);
    aglow(first);
    for (int k = -1; k <= 1; k += 2)
        box3(x + .4f * k, 0, z + .1f, .1f, .16f, .16f, CHALKY);
}
// Planks for walls, bottles for windows, and an old boat for a roof.
static void hut(const CryptWall *w) {
    float front = w->z + w->deep;
    for (int i = 0; i < 9; i++) {
        float x = w->x - w->wide + w->wide / 9 * (2 * i + 1);
        box3(x, -.1f, w->z, w->wide / 9 - .02f, 2.3f + .1f * (i % 2), w->deep, shade(i % 3 ? DRIFTPLANK : 0xbf9f7c, .86f + .2f * grain(i + 40)));
    }
    enum { RIBS = 8, ARC = 6 };
    V p[RIBS + 1][ARC + 1];
    for (int i = 0; i <= RIBS; i++)
        for (int k = 0; k <= ARC; k++) {
            float u = 2.f * i / RIBS - 1, a = PI * k / ARC, wide = (w->deep + .5f) * sqrtf(1.04f - u * u * .92f);
            p[i][k] = (V){w->x + (w->wide + .7f) * u, 2.2f + (1.7f + .5f * u * u) * sinf(a), w->z + wide * cosf(a)};
        }
    for (int i = 0; i < RIBS; i++)
        for (int k = 0; k < ARC; k++)
            quad(p[i][k], p[i + 1][k], p[i + 1][k + 1], p[i][k + 1], shade(k % 2 ? 0x3f7f86 : 0x4f949a, .84f + .3f * grain(i * 7 + k)));
    limb((V){w->x - w->wide - .7f, 4.4f, w->z}, (V){w->x + w->wide + .7f, 4.4f, w->z}, .09f, .09f, 5, LINEN);
    box3(w->x + 1.2f, 0, front + .04f, .62f, 2, .05f, DRIFTDARK);
    box3(w->x + 1.2f, 0, front + .09f, .52f, 1.9f, .05f, 0xd9705a);
    taper(w->x + 1.6f, .9f, front + .16f, .05f, .05f, .08f, 6, BRASSWORK);
    int first = nv;
    for (int i = 0; i < 12; i++) // The round ends of old bottles
        limb((V){w->x - 2.2f + .42f * (i % 6), 1.05f + .42f * (i / 6), front}, (V){w->x - 2.2f + .42f * (i % 6), 1.05f + .42f * (i / 6), front + .08f}, .18f, .16f, 7, five[(i * 2 + i / 6) % 5]);
    aglow(first);
    Face face = {w->x, front, 0, 1}, east = {w->x + w->wide, w->z, 1, 0}, west = {w->x - w->wide, w->z, -1, 0};
    plate(&face, 0, 2.16f, .16f, w->wide + .1f, .16f, DRIFTDARK);
    for (int k = -1; k <= 1; k += 2)
        plate(&face, k * (w->wide - .1f), -.1f, .14f, .12f, 2.3f, DRIFTDARK);
    archBand(&face, 1.2f, 1.94f, .14f, .62f, .16f, false, 0xbf9f7c);
    wallLantern(&face, 2.15f, 1.75f, LAMPGOLD);
    static const Glazing salt = {0xbf9f7c, 0xe6d0a8, 0x9fe0dc, DRIFTDARK, true};
    window(&east, 0, .95f, .5f, .6f, false, &salt);
    window(&west, 0, .95f, .5f, .6f, false, &salt);
    flowerBox(&east, 0, .78f, .6f, 3);
    flowerBox(&west, 0, .78f, .6f, 6);
    for (int i = 0; i < 7; i++) { // Planks along the hull, and the seams between them
        float u = 2.f * (i + .5f) / 7 - 1, wide = (w->deep + .53f) * sqrtf(1.04f - u * u * .92f);
        limb((V){w->x + (w->wide + .7f) * u, 2.2f, w->z + wide}, (V){w->x + (w->wide + .7f) * u, 2.3f + (1.7f + .5f * u * u) * .87f, w->z + wide * .5f}, .035f, .035f, 4, 0x2f6068);
    }
    limb((V){w->x - 2, 3.7f, w->z}, (V){w->x - 2, 5.1f, w->z}, .15f, .13f, 7, 0x454254); // The stove
    taper(w->x - 2, 5.1f, w->z, .26f, .05f, .2f, 7, BRASSWORK);
    for (int i = 0; i < 4; i++) // Floats on a rope, along the eave
        limb((V){w->x - 2.6f + .9f * i, 2, front + .24f}, (V){w->x - 2.6f + .9f * i, 1.78f, front + .24f}, .06f, .11f, 7, i % 2 ? 0xe07a5a : 0xf2e6cc);
    box3(w->x - 1.2f, .5f, front + .3f, 1.3f, .08f, .3f, DRIFTPLANK); // Her sorting shelf
    first = nv;
    for (int i = 0; i < 15; i++)
        taper(w->x - 2.3f + .16f * i, .58f, front + .22f + .14f * (i % 2), .06f, .04f, .07f, 5, five[i % 5]);
    aglow(first);
}
static void kiln(float x, float z) {
    for (int k = 0; k < 5; k++)
        taper(x, .42f * k, z, 1.02f - .035f * k * k, 1.02f - .035f * (k + 1) * (k + 1), .42f, 11, k % 2 ? BRICK : 0xc47a58);
    taper(x, 2.1f, z, .2f, .24f, .7f, 7, 0x7a4a42);
    int first = nv;
    for (int i = 0; i < 5; i++)
        quad((V){x - .4f, .3f, z + 1.03f - .02f * i}, (V){x + .4f, .3f, z + 1.03f}, (V){x + .3f - .05f * i, .5f + .12f * i, z + 1.04f}, (V){x - .3f + .05f * i, .5f + .12f * i, z + 1.04f}, i % 2 ? 0xffb45c : 0xffdf8a);
    aglow(first);
    box3(x + 1.7f, 0, z + .4f, .3f, .4f, .3f, DRIFTPLANK); // A small chair, for whoever's next
    box3(x + 1.98f, .4f, z + .4f, .05f, .5f, .3f, DRIFTPLANK);
    limb((V){x - 1.4f, 0, z + .5f}, (V){x - 1.24f, 1.5f, z + .1f}, .03f, .03f, 5, 0x454254); // Blowpipe
}
static void farCity(void) {
    float x = 33, z = 96;
    int first = nv;
    for (int i = 0; i < 4; i++)
        taper(x, -.6f + 1.2f * i, z, 11 - 2.5f * i, 9.6f - 2.5f * i, 1.2f, 12, shade(0x71799a, 1 + .07f * i));
    for (int i = 0; i < 17; i++) {
        float a = i * 2.4f, r = .7f + 1.5f * sqrtf(i), h = 3.6f - .3f * r + 1.5f * grain(i), y = 4.2f - .5f * r;
        taper(x + r * sinf(a), y, z + r * .5f * cosf(a), .5f, .44f, h * .6f, 6, 0x868eae);
        taper(x + r * sinf(a), y + h * .6f, z + r * .5f * cosf(a), .62f, .03f, 1.1f, 6, 0x5d6390);
    }
    taper(x, 4.4f, z, 1, .8f, 5.4f, 8, 0x8b93b4);
    taper(x, 9.8f, z, 1.2f, .05f, 2.1f, 8, 0x585e8c);
    for (int i = 0; i < 9; i++) // Shut windows, and one that isn't
        box3(x - 3 + .8f * i, 4.4f + 1.1f * grain(i + 20), z - 5, .09f, .26f, .04f, i == 5 ? 0xffe28a : 0x4c527c);
    // Something round, in the way of the sun.
    taper(x, 14.2f, z, 9.4f, 10, .5f, 24, 0x3a3358);
    taper(x, 14.7f, z, 10, 8.6f, .5f, 24, 0x2c2748);
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8, b = a + PI / 8;
        limb((V){x + 9.8f * sinf(a), 14.5f, z + 9.8f * cosf(a)}, (V){x + 9.8f * sinf(b), 14.5f, z + 9.8f * cosf(b)}, .16f, .16f, 4, 0xffc98a);
    }
    for (int i = first; i < nv; i++) { // All the same size from here, but this side of the haze
        verts[i].x = 3 + (verts[i].x - 3) * .52f;
        verts[i].y = 1.1f + (verts[i].y - 1.1f) * .52f;
        verts[i].z = 17 + (verts[i].z - 17) * .52f;
    }
    aglow(first);
}
static void starTower(void) { // From outside. Half of a dome is still a dome.
    enum { N = 12, RIBS = 4 };
    float x = 0, z = 20.7f, r = 2.2f;
    taper(x, -.1f, z, r + .3f, r + .2f, .5f, N, CHALKDARK);
    taper(x, .3f, z, r, r - .1f, 3.2f, N, 0xe8dcc8);
    taper(x, 3.4f, z, r + .16f, r + .16f, .24f, N, BRASSWORK);
    for (int i = 0; i < N; i++)
        for (int k = 0; k < RIBS; k++) {
            if ((i == 3 && k > 0) || (i == 4 && k > 1) || (i == 2 && k > 2) || (i == 8 && k == 2)) // The bits that fell off
                continue;
            V p[4];
            for (int c = 0; c < 4; c++) {
                float a = (i + (c == 1 || c == 2)) * 2 * PI / N, b = (k + (c > 1)) * PI / 2 / RIBS;
                p[c] = (V){x + r * cosf(b) * sinf(a), 3.6f + r * sinf(b), z + r * cosf(b) * cosf(a)};
            }
            quad(p[0], p[1], p[2], p[3], shade(0x4f9a94, .8f + .3f * grain(i * 5 + k)));
        }
    box3(x, 0, z - r - .06f, .95f, 2.5f, .14f, BRASSWORK);
    box3(x, 0, z - r - .18f, .78f, 2.32f, .05f, 0x1c1a34);
    int first = nv;
    for (int i = 0; i < 5; i++) // The same five colors, over the door
        tri((V){x, 2.62f, z - r - .22f}, (V){x + .6f * cosf(i * PI / 5), 2.62f + .6f * sinf(i * PI / 5), z - r - .22f},
            (V){x + .6f * cosf((i + 1) * PI / 5), 2.62f + .6f * sinf((i + 1) * PI / 5), z - r - .22f}, five[i]);
    aglow(first);
}
void glassCoast(void) {
    const float s = 2.2f;
    int first = nv;
    for (int j = 0; j < 12; j++)
        for (int i = 0; i < 20; i++) {
            float x = -22 + s * i, z = -24.2f + s * j;
            quad((V){x, 0, z}, (V){x + s, 0, z}, (V){x + s, 0, z + s}, (V){x, 0, z + s}, SAND);
        }
    for (int i = first; i < nv; i++) {
        float x = verts[i].x, z = verts[i].z;
        Color c = shade(blend(SAND, 0xd0b98a, clamp((z + 5) / 7, 0, 1)), .95f + .05f * sinf(x * 1.3f + z * .7f) + .04f * sinf(z * 2.1f - x * .6f));
        verts[i].r = c >> 16;
        verts[i].g = c >> 8;
        verts[i].b = c;
    }
    for (int i = 0; i < 20; i++) // The edge goes under
        quad((V){-22 + s * i, 0, 2.2f}, (V){-22 + s * (i + 1), 0, 2.2f}, (V){-22 + s * (i + 1), -.5f, 3.4f}, (V){-22 + s * i, -.5f, 3.4f}, WETSAND);
    // Glass. Every color, no edges.
    first = nv;
    for (int i = 0; i < 230; i++) {
        float x = -21 + 42 * fmodf(i * .618034f, 1), z = 1.9f - 15 * grain(i + 9) * grain(i + 9);
        if (coastSolid(GLASS_COAST, x, z, .2f, 0))
            continue;
        taper(x, 0, z, .05f + .07f * grain(i), .03f + .04f * grain(i), .05f, 5, five[i % 5]);
    }
    aglow(first);
    for (int i = 0; i < 64; i++) {
        float x = -21 + 42 * fmodf(i * .754877f, 1), z = -23 + 11 * grain(i + 70);
        if (!coastSolid(GLASS_COAST, x, z, .3f, 0) && fabsf(x) > 1.8f)
            tuft(x, z, i);
    }
    cliff((V){-22, 0, 25}, (V){-22, 0, -25}, 7.4f, 0, 5);
    cliff((V){22, 0, -25}, (V){22, 0, 13}, 7, .86f, 71);
    cliff((V){-22.6f, 0, -24}, (V){22.6f, 0, -24}, 8, 0, 131);
    for (int i = 0; i < coastWallCount; i++) {
        const CryptWall *w = coastWalls + i;
        if (!i)
            hut(w);
        else
            for (int k = 0; k < 3; k++)
                boulder(w->x + (k - 1) * w->wide * .6f, 0, w->z + (i == 2 ? (k - 1) * 3.2f : .3f * (k % 2)), fmaxf(.9f, w->wide * .62f), 1.6f + .9f * grain(i * 7 + k), k % 2 ? CHALKY : CHALKDARK, i * 5 + k);
    }
    // What the last tide left: a tree that has been to sea, weed, and pools with somebody in.
    static const struct {
        float x, z, turn, size;
    } logs[] = {{-17, -1.6f, .3f, 1.2f}, {8.4f, -14.6f, 1.2f, .9f}, {17.2f, -5.4f, 2.5f, 1}, {-10.6f, 1.2f, 2.9f, .8f}};
    for (int i = 0; i < 4; i++) {
        if (coastSolid(GLASS_COAST, logs[i].x, logs[i].z, .4f, 0))
            continue;
        float s = sinf(logs[i].turn) * logs[i].size, c = cosf(logs[i].turn) * logs[i].size;
        V foot = {logs[i].x - 1.1f * s, .1f, logs[i].z - 1.1f * c}, top = {logs[i].x + 1.2f * s, .2f, logs[i].z + 1.2f * c};
        limb(foot, top, .2f, .12f, 6, 0xc4b2a0);
        for (int k = 0; k < 4; k++)
            limb(foot, (V){foot.x - .3f * s + .3f * c * (k - 1.5f), .02f + .2f * (k % 2), foot.z - .3f * c - .3f * s * (k - 1.5f)}, .08f, .02f, 4, 0xa8968a);
        limb((V){logs[i].x + .4f * s, .18f, logs[i].z + .4f * c}, (V){logs[i].x + .5f * s + .3f * c, .5f, logs[i].z + .5f * c - .3f * s}, .06f, .02f, 4, 0xb4a294);
    }
    for (int i = 0; i < 40; i++) { // The weed line, which is where the glass is
        float x = -20.6f + 1.05f * i, z = .55f + .5f * sinf(x * .5f) + .3f * grain(i + 300);
        for (int k = 0; k < 3; k++)
            tri((V){x + .16f * k, .012f, z - .08f}, (V){x + .16f * k + .1f, .012f, z + .1f}, (V){x + .16f * k + .34f * grain(i + k) - .1f, .03f, z + .26f - .2f * k}, i % 3 ? 0x6f7a4a : 0x8a5a4a);
    }
    static const Point pools[] = {{-13.4f, -.9f}, {11.8f, -1.8f}, {5.6f, -2.2f}};
    for (int i = 0; i < 3; i++) {
        float x = pools[i].x, z = pools[i].z;
        if (coastSolid(GLASS_COAST, x, z, .8f, 0))
            continue;
        taper(x, .004f, z, .82f, .8f, .012f, 11, 0x3f97a2);
        taper(x + .1f, .016f, z, .5f, .48f, .008f, 9, 0x6fc4c4);
        for (int k = 0; k < 9; k++) {
            float r = k * 2 * PI / 9;
            taper(x + .84f * sinf(r), -.04f, z + .84f * cosf(r), .17f, .1f, .12f + .08f * grain(k + i * 9), 5, k % 2 ? CHALKY : CHALKDARK);
        }
        for (int k = 0; k < 5; k++)
            limb((V){x + .2f, .04f, z - .1f}, (V){x + .2f + .16f * sinf(k * 1.257f), .03f, z - .1f + .16f * cosf(k * 1.257f)}, .05f, .015f, 4, i ? 0xf0906a : 0xe07a9a);
    }
    // The gap. Somebody has left a rope, and then a sign about the rope.
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 4; i++) {
            float w = 1.15f - .24f * i - .22f * k, y = .95f * i;
            quad((V){-w, y, -23.5f + .05f * k}, (V){w, y, -23.5f + .05f * k}, (V){w - .24f, y + .97f, -23.5f + .05f * k}, (V){.24f - w, y + .97f, -23.5f + .05f * k}, k ? 0x1d1a30 : CHALKDARK);
        }
    limb((V){.8f, 2.4f, -23.4f}, (V){1.5f, .1f, -22.6f}, .04f, .04f, 5, 0xc9a86a);
    kiln(-4.6f, -11.4f);
    bigShell(1, 1, 0);
    bigShell(-2.9f, 15.7f, PI);
    // The dune, with a view.
    for (int i = 0; i < 9; i++)
        tuft(14.4f + 2.1f * sinf(i * .7f), -11.6f + 1.7f * cosf(i * .7f), i);
    taper(14.4f, 0, -11.6f, .84f, .7f, .26f, 9, DRIFTPLANK);
    for (int i = 0; i < 12; i++)
        limb((V){14.4f + .74f * sinf(i * .52f), .22f, -11.6f + .74f * cosf(i * .52f)}, (V){14.4f + .8f * sinf(i * .52f + .9f), .34f, -11.6f + .8f * cosf(i * .52f + .9f)}, .05f, .02f, 4, i % 2 ? DRIFTDARK : 0xc9a86a);
    // Two posts and a net.
    for (int k = -1; k <= 1; k += 2)
        limb((V){20.4f, 0, -2.4f + 1.4f * k}, (V){20.4f, 1.7f, -2.4f + 1.4f * k}, .09f, .07f, 6, DRIFTDARK);
    for (int i = 0; i <= 8; i++) {
        float z = -3.7f + .325f * i, sag = .3f * sinf(PI * i / 8);
        limb((V){20.4f, 1.6f - sag, z}, (V){19.9f - sag, .1f, z}, .014f, .014f, 3, LINEN);
        if (i < 5)
            limb((V){20.36f - .1f * i, 1.5f - .32f * i, -3.7f}, (V){20.36f - .1f * i, 1.5f - .32f * i, -1.1f}, .014f, .014f, 3, LINEN);
    }
    // How high it came, with names.
    limb((V){-14.6f, 0, -6}, (V){-14.6f, 2.7f, -6}, .15f, .12f, 6, DRIFTPLANK);
    for (int i = 0; i < 6; i++)
        box3(-14.6f, .5f + .36f * i, -5.86f, .16f - .02f * (i % 2), .035f, .03f, i == 5 ? 0xd9705a : LINEN);
    // The island, on its own.
    taper(0, -.5f, ISLE_Z, ISLE_R + .7f, ISLE_R + .1f, .5f, 22, 0xb8a67e);
    first = nv;
    for (int i = 0; i < 34; i++) {
        float a = i * 2.4f, r = .78f * sqrtf(i);
        if (!coastSolid(GLASS_COAST, r * sinf(a), ISLE_Z + r * cosf(a), .1f, 1))
            taper(r * sinf(a), 0, ISLE_Z + r * cosf(a), .05f + .05f * grain(i), .04f, .05f, 5, five[i % 5]);
    }
    aglow(first);
    for (int i = 0; i < 15; i++) {
        float a = i * 2 * PI / 15, r = ISLE_R + .1f;
        if (cosf(a) > -.86f)
            boulder(r * sinf(a), -.1f, ISLE_Z + r * cosf(a), .4f + .2f * grain(i), .3f + .3f * grain(i + 3), i % 2 ? CHALKY : CHALKDARK, i + 60);
    }
    starTower();
    for (int k = 0; k < 3; k++)
        limb((V){3.8f, 1.2f, 18.4f}, (V){3.8f + .42f * sinf(k * 2.1f), 0, 18.4f + .42f * cosf(k * 2.1f)}, .04f, .035f, 5, DRIFTDARK);
    limb((V){3.62f, 1.22f, 17.98f}, (V){4.1f, 1.5f, 19.1f}, .1f, .15f, 9, BRASSWORK);
    limb((V){4.08f, 1.49f, 19.05f}, (V){4.14f, 1.52f, 19.18f}, .18f, .18f, 9, 0xf2c86a);
    farCity();
}
void coastGull(V at, float yaw, float t, float scale, bool sitting) {
    Stand q = {at, sinf(yaw), cosf(yaw), scale, 1};
    float nod = .03f * sinf(t * 1.7f), high = sitting ? 0 : .16f;
    if (!sitting)
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.08f * k, high + .1f, 0}, (V){.08f * k, 0, .03f}, .018f, .018f, 4, 0xffa64a);
    part(&q, (V){0, high + .14f, -.34f}, (V){0, high + .2f, .05f}, .07f, .21f, 9, 0xffffff);
    part(&q, (V){0, high + .2f, .05f}, (V){0, high + .3f, .24f}, .21f, .1f, 9, 0xffffff);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.17f * k, high + .26f, .1f}, (V){.09f * k, high + .2f, -.46f}, .1f, .02f, 6, 0xaab6c6);
    part(&q, (V){0, high + .3f, .24f}, (V){0, high + .52f + nod, .28f}, .1f, .11f, 8, 0xffffff);
    part(&q, (V){0, high + .52f + nod, .28f}, (V){0, high + .64f + nod, .29f}, .12f, .06f, 8, 0xffffff);
    part(&q, (V){0, high + .55f + nod, .36f}, (V){0, high + .5f + nod, .56f}, .04f, .015f, 5, 0xffb43a);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.09f * k, high + .58f + nod, .35f}, (V){.1f * k, high + .6f + nod, .36f}, .022f, .02f, 5, 0x26223c);
}
static void crab(V at, float yaw, float t) {
    Stand q = {at, sinf(yaw), cosf(yaw), 1, 1};
    part(&q, (V){-.2f, .16f, 0}, (V){.2f, .16f, 0}, .13f, .13f, 8, 0xf07a5a);
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 3; i++)
            part(&q, (V){.16f * k, .14f, .1f * (i - 1)}, (V){.4f * k, 0, .14f * (i - 1)}, .03f, .02f, 4, 0xd9604a);
        float up = k > 0 ? .3f + .16f * sinf(t * 5) : .1f; // Hello
        part(&q, (V){.2f * k, .2f, .1f}, (V){.4f * k, .2f + up, .2f}, .04f, .04f, 5, 0xd9604a);
        part(&q, (V){.4f * k, .2f + up, .2f}, (V){.46f * k, .38f + up, .24f}, .1f, .03f, 6, 0xf07a5a);
        part(&q, (V){.07f * k, .26f, .08f}, (V){.08f * k, .4f, .1f}, .02f, .02f, 4, 0xf07a5a);
        part(&q, (V){.08f * k, .4f, .1f}, (V){.08f * k, .45f, .11f}, .04f, .035f, 5, 0x26223c);
    }
}
// Three doors and a bathtub.
static void raftBoat(float x, float z, float t, bool afloat) {
    float y = afloat ? SEALEVEL - .02f + .05f * sinf(t * 1.1f) : -.04f, tilt = afloat ? .03f * sinf(t * .9f) : .07f;
    static const Color doors[] = {0xd9705a, 0x4f949a, 0xe0b04a};
    for (int i = 0; i < 3; i++) {
        float u = x + .86f * (i - 1), h = y + .14f + tilt * (i - 1);
        box3(u, h, z, .41f, .1f, 1.25f, doors[i]);
        for (int k = -1; k <= 1; k += 2)
            box3(u, h + .1f, z + .56f * k, .28f, .02f, .42f, shade(doors[i], 1.16f));
        taper(u + .3f, h + .12f, z, .05f, .04f, .06f, 6, BRASSWORK);
    }
    for (int k = -1; k <= 1; k += 2)
        limb((V){x - 1.3f, y + .1f, z + .9f * k}, (V){x + 1.3f, y + .16f, z + .9f * k}, .13f, .13f, 7, DRIFTDARK);
    taper(x + .1f, y + .28f, z - .3f, .3f, .46f, .4f, 10, 0xf4f0ea);
    taper(x + .1f, y + .64f, z - .3f, .5f, .5f, .06f, 10, 0xffffff);
    limb((V){x - .7f, y + .2f, z + .5f}, (V){x - .7f, y + 2.3f, z + .5f}, .05f, .04f, 6, DRIFTPLANK);
    float puff = .2f + .08f * sinf(t * 1.6f); // Somebody's pajamas
    quad((V){x - .7f, y + 2.2f, z + .5f}, (V){x + .5f, y + 2.05f, z + .5f + puff}, (V){x + .44f, y + 1.1f, z + .5f + puff}, (V){x - .7f, y + 1, z + .5f}, 0xf0b8c0);
    for (int i = 0; i < 3; i++)
        quad((V){x - .66f + .38f * i, y + 2.18f - .05f * i, z + .47f + puff * .33f * i}, (V){x - .54f + .38f * i, y + 2.16f - .05f * i, z + .47f + puff * .36f * i},
             (V){x - .56f + .37f * i, y + 1.04f + .03f * i, z + .47f + puff * .36f * i}, (V){x - .68f + .37f * i, y + 1.02f + .03f * i, z + .47f + puff * .33f * i}, 0xffffff);
}
static float seaEdge(const Game *g) {
    float now = g->p.coast & SEA_OUT ? CHANNEL_Z : SHORE_Z + .5f, was = g->p.coast & SEA_OUT ? SHORE_Z + .5f : CHANNEL_Z;
    float u = g->tideTurn / (float)TIDE_TURN;
    u = u * u * (3 - 2 * u);
    return now + (was - now) * u;
}
static Color seaColor(float x, float z, float edge, float t) {
    float deep = clamp((z - edge) / 11, 0, 1), sun = .5f + .5f * sinf(x * .9f + t * .8f) * sinf(z * 1.3f - t * .6f);
    return shade(blend(SHALLOW, DEEPSEA, sqrtf(deep)), .94f + .13f * sun);
}
static void sea(float edge, float t) {
    enum { ROWS = 9, COLS = 14 };
    float far = 27;
#if defined(__APPLE__)
    int water = nv;
#endif
    for (int j = 0; j < ROWS; j++)
        for (int i = 0; i < COLS; i++) {
            V p[4];
            float a = j / (float)ROWS, b = (j + 1) / (float)ROWS;
            for (int c = 0; c < 4; c++) {
                float x = -23.1f + 3.3f * (i + (c == 1 || c == 2)), u = c > 1 ? b : a, z = edge + (far - edge) * u * u;
                if (c < 2 && !j)
                    z += .3f * sinf(t * .8f + x * .5f) - .3f;
                p[c] = (V){x, SEALEVEL + (j || c > 1 ? .025f * sinf(t * 1.2f + x * .7f + z) : -.02f), z};
            }
            if (inView((p[0].x + p[2].x) * .5f, (p[0].z + p[2].z) * .5f, 3))
                quad(p[0], p[1], p[2], p[3], seaColor(p[0].x + 1.6f, (p[0].z + p[2].z) * .5f, edge, t));
        }
    for (int j = 0; j < 3; j++) { // On and on
        static const float to[] = {27, 44, 76, 128};
        for (int i = 0; i < 8; i++)
            quad((V){-140 + 35 * i, SEALEVEL, to[j]}, (V){-105 + 35 * i, SEALEVEL, to[j]}, (V){-105 + 35 * i, SEALEVEL, to[j + 1]}, (V){-140 + 35 * i, SEALEVEL, to[j + 1]},
                 blend(DEEPSEA, FARSEA, .33f * (j + 1)));
    }
#if defined(__APPLE__)
    appleWater(water);
#endif
    int first = nv;
    for (int k = 0; k < 3; k++) { // White edges, taking turns
        float u = fmodf(t * .11f + k / 3.f, 1);
        V was[2] = {{0}};
        for (int i = 0; i <= 30; i++) {
            float x = -22.4f + 1.5f * i, z = edge + 5 * (1 - u) + .3f * sinf(t * .8f + x * .5f) - .3f + .16f * sinf(x * 1.3f + k * 2);
            float w = (.03f + .15f * u) * clamp(.8f + sinf(x * .9f + k * 2.3f + t * .13f), 0, 1.5f);
            V now[2] = {{x, SEALEVEL + .05f, z - w}, {x, SEALEVEL + .05f, z + w * .5f}};
            if (i && w + was[1].z - was[0].z > .02f && inView(x, z, 2) && dist(x, z - ISLE_Z) > ISLE_R + 1.6f)
                quad(was[0], now[0], now[1], was[1], FOAM);
            was[0] = now[0], was[1] = now[1];
        }
    }
    for (int i = 0; i < 40; i++) { // Glitter
        float x = -22 + 44 * grain(i), z = edge + 2 + (25 - edge) * grain(i + 41), s = .5f + .5f * sinf(t * 2 + i * 1.9f);
        if (s > .5f && inView(x, z, .3f) && dist(x, z - ISLE_Z) > ISLE_R + .8f)
            quad((V){x - .3f * s, SEALEVEL + .05f, z}, (V){x, SEALEVEL + .05f, z - .04f}, (V){x + .3f * s, SEALEVEL + .05f, z}, (V){x, SEALEVEL + .05f, z + .04f}, FOAM);
    }
    aglow(first);
    for (int i = 0; i < 26; i++) { // It goes round the island as well
        float a = i * 2 * PI / 26, b = a + 2 * PI / 26, r = ISLE_R + .72f;
        float u = r + .08f * sinf(t + a * 5), v = r + .08f * sinf(t + b * 5), w = .05f + .05f * sinf(a * 3 + t * .4f), q = .05f + .05f * sinf(b * 3 + t * .4f);
        if (inView(r * sinf(a), ISLE_Z + r * cosf(a), 1))
            quad((V){u * sinf(a), SEALEVEL + .05f, ISLE_Z + u * cosf(a)}, (V){v * sinf(b), SEALEVEL + .05f, ISLE_Z + v * cosf(b)},
                 (V){(v + q) * sinf(b), SEALEVEL + .05f, ISLE_Z + (v + q) * cosf(b)}, (V){(u + w) * sinf(a), SEALEVEL + .05f, ISLE_Z + (u + w) * cosf(a)}, FOAM);
    }
}
static void flats(float edge, float t) {
    if (edge < 3)
        return;
    enum { COLS = 15 };
    int rows = (int)ceilf((edge - 2.2f) / 1.9f);
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < COLS; i++) {
            float x = -22.2f + 2.96f * i, z = 2.2f + (edge - 2.2f) * j / rows, w = 2.96f, d = (edge - 2.2f) / rows;
            if (!inView(x + 1.5f, z + 1, 2.4f))
                continue;
            float y = j == rows - 1 ? -.2f : 0;
            quad((V){x, 0, z}, (V){x + w, 0, z}, (V){x + w, y, z + d}, (V){x, y, z + d}, shade(WETSAND, .9f + .16f * grain(i * 7 + j * 3) + .04f * ((i + j) % 2)));
        }
    for (int i = 0; i < 70; i++) { // Ripples, worm casts and things that got left behind
        float x = -21 + 42 * grain(i + 300), z = 2.7f + 8 * grain(i + 400);
        if (z > edge - .8f || !inView(x, z, .8f))
            continue;
        if (i % 9 == 0)
            taper(x, 0, z, .14f, .09f, .07f, 5, five[i % 5]);
        else if (i % 9 == 1)
            for (int k = 0; k < 5; k++)
                limb((V){x, .04f, z}, (V){x + .2f * sinf(k * 1.257f + i), .02f, z + .2f * cosf(k * 1.257f + i)}, .05f, .015f, 4, 0xf0906a);
        else
            for (int k = 0; k < 7; k++) { // Puddles with a bit of sky in, and ridges with a bit of sun
                float a = k * 2 * PI / 7, b = a + 2 * PI / 7, w = .5f + .5f * grain(i + 9), d = i % 2 ? .06f : .22f + .1f * grain(i);
                tri((V){x, .022f, z}, (V){x + w * sinf(a), .02f, z + d * cosf(a)}, (V){x + w * sinf(b), .02f, z + d * cosf(b)}, i % 2 ? 0xc6b292 : 0x9cc0be);
            }
    }
    if (edge > 9 && inView(10.6f, 7.4f, 2.4f)) {
        for (int i = 0; i < 9; i++)
            boulder(10.6f + 1.2f * sinf(i * .7f), 0, 7.4f + 1.2f * cosf(i * .7f), .36f, .36f + .2f * grain(i), i % 2 ? 0x5d6a78 : 0x748292, i + 90);
        int first = nv;
        taper(10.6f, .1f, 7.4f, 1.02f, 1.02f, .06f, 14, 0x4fb8c4);
        aglow(first);
        for (int i = 0; i < 5; i++)
            taper(10.6f + .7f * sinf(i * 1.3f), .14f, 7.4f + .7f * cosf(i * 1.3f), .1f, .14f, .1f, 7, i % 2 ? 0xf08aa0 : 0xb07ad0);
        crab((V){10.3f, .16f, 6.9f}, PI * .8f, t);
    }
}
void coastScene(const Game *g) {
    float t = g->poseTime * DT, edge = seaEdge(g);
    unsigned k = g->p.coast;
    flats(edge, t);
    sea(edge, t);
    // The cave, in the left-hand cliff.
    if (inView(-21.6f, 8.4f, 3)) {
        float w = edge > 9 ? 0 : 1;
        for (int i = 0; i < 9; i++) {
            float a = PI * i / 8;
            boulder(-21.5f, 1.9f * sinf(a) - .1f, 8.4f + 1.7f * cosf(a), .5f, .7f, i % 2 ? CHALKY : CHALKDARK, i + 30);
        }
        for (int i = 0; i < 8; i++) {
            float a = PI * i / 8, b = PI * (i + 1) / 8;
            tri((V){-21.35f, SEALEVEL + .1f * w, 8.4f}, (V){-21.35f, 2 * sinf(a), 8.4f + 1.5f * cosf(a)}, (V){-21.35f, 2 * sinf(b), 8.4f + 1.5f * cosf(b)}, 0x182838);
        }
    }
    bool isle = g->p.z > CHANNEL_Z, out = k & SEA_OUT;
    if (isle)
        raftBoat(5.4f, 12.6f, t, true);
    else
        raftBoat(13.6f, 3.9f, t, !out || g->tideTurn);
    if (!isle && k & TOLD_MARRAM && inView(6.2f, 3.6f, 3))
        bigRaft(g, 3.6f);
    float turn = atan2f(g->p.x - 14.4f, g->p.z + 11.6f);
    if (inView(14.4f, -11.6f, 1)) {
        float fuss = g->gullWait > 150 ? sinf((g->gullWait - 150) * .2f) * .3f : 0;
        contact(GLASS_COAST, 14.4f, -11.6f, .5f, .5f, 130);
        coastGull((V){14.4f, .3f + fabsf(fuss) * .4f, -11.6f}, turn + (k & PIECE_WING ? .5f : 1.1f) * sinf(t * .4f) + fuss, t, 1, true);
        if (k & PIECE_WING)
            taper(15, .3f, -11.3f, .06f, .05f, .14f, 7, 0xdfe8d0);
    }
    for (int i = 0; i < 3; i++) { // More of them, going round
        float a = t * (.13f + .02f * i) + i * 2.1f, x = 4 * i - 2 + (9 + i) * sinf(a), z = 2 + (9 - i) * cosf(a), y = 6.6f + .7f * i + .4f * sinf(t * .5f + i), f = .34f * sinf(t * 3 + i * 2);
        if (!inView(x, z, 1))
            continue;
        Stand q = {{x, y, z}, sinf(a + PI / 2), cosf(a + PI / 2), .8f, 1};
        part(&q, (V){0, 0, -.34f}, (V){0, .03f, .3f}, .06f, .09f, 6, 0xffffff);
        for (int s = -1; s <= 1; s += 2) {
            part(&q, (V){.05f * s, .03f, .05f}, (V){.52f * s, .03f + f, 0}, .1f, .07f, 4, 0xffffff);
            part(&q, (V){.52f * s, .03f + f, 0}, (V){1.02f * s, .03f + f * .7f, -.16f}, .07f, .01f, 4, 0x8f9cb0);
        }
    }
    figure(g, (Guest){2, 2, 3, 4, 1, k & TOLD_MARRAM ? SMITH_APRON : BEACH_COAT}, (V){-8.6f, 0, -9.6f}, .3f, 5, 41);
    figure(g, (Guest){5, 4, 2, 1, 2, FERRY_COAT}, (V){10, 0, -5.2f}, .2f, 7, 43);
    if (inView(-4.6f, -11.4f, 3)) {
        glowPool(GLASS_COAST, -4.6f, -9.9f, 1.8f, 90, 0xffb45c);
        steam(-4.6f, 2.8f, -11.4f, t, .3f);
    }
    if (g->tideTurn && !isle) { // Hoooom
        int first = nv;
        float u = 1 - g->tideTurn / (float)TIDE_TURN;
        for (int i = 0; i < 24; i++) {
            float a = i * PI / 12, r = 1 + 7 * u;
            taper(1 + r * sinf(a), 1.5f, 1 + r * cosf(a), .05f * (1 - u) + .01f, .02f, .1f, 4, 0xfff0d0);
        }
        aglow(first);
    }
}

// The caves. Blue light, wet floor, and one or two things that go whoosh.
// The tide has worn a shelf in the stone. A pale band of shells marks
// the highest water, so the dark wet foot is readable from either side.
static void tideStone(float x, float z, float r, float h, int i) {
    float cut = .852f + .045f * grain(i + 9), u = .08f * r;
    taper(x, -.082f, z, r, r * .95f, cut + .076f, 7, shade(0x265769, .86f + .22f * grain(i + 2)));
    taper(x, cut - .016f, z, .954f * r, .93f * r, .119f, 7, shade(0x98bba6, .8f + .28f * grain(i)));
    taper(x, cut + .086f, z, .919f * r, .86f * r, .74f, 7,
          shade(CAVEROCK, .88f + .29f * grain(i + 5)));
    taper(x + u, cut + .801f, z, .875f * r, .415f * r, h - cut - .801f, 7,
          shade(0x577e89, .84f + .31f * grain(i + 4)));
    taper(x + u, h - .05f, z, .446f * r, .211f * r, .206f, 7,
          shade(0x98aeaa, .9f + .13f * grain(i + 7)));
}
// Delicate fans grow from the crevices. Give them forks like antlers
// so they read differently from the wisps of spray at a live vent.
static void seaFan(float x, float z, float height, int seed) {
    Color shell = seed % 3 ? 0xfa8e73 : 0xf6bd8f;
    float drift = .22f * (grain(seed + 3) - .5f);
    V start = {x, .435f, z};
    limb((V){x - drift, .083f, z + .046f}, start, .103f, .061f, 5, 0xa55d66);
    for (int i = -1; i <= 1; i++) {
        V joint = {x + height * .224f * i + drift,
                   start.y + height * (.53f - .232f * i * i + .13f * grain(i + seed)),
                   z + .117f * sinf(seed + i)};
        limb(start, joint, .068f, .044f, 4, 0xd46d69);
        for (int s = -1; s <= 1; s += 2) {
            V tine = {joint.x + height * (.129f * s + .103f * i) + drift * .67f,
                      joint.y + height * (.207f + .261f * grain(seed + i * 5 + s)),
                      joint.z + .053f * s};
            limb(joint, tine, .046f, .028f, 4, shell);
            limb(tine, (V){tine.x - .039f * s, tine.y + .147f, tine.z}, .032f, .018f, 4, 0xffcfac);
        }
    }
}
static void tidalArch(const Face *wall) {
    for (int i = -2; i <= 2; i++) {
        float x = 4.462f * i, level = i ? 2.283f : 3.584f;
        lancet(wall, x, .059f, .428f, 1.93f, level, false, 0x2a515d);
        archBand(wall, x, level + .059f, .498f, 1.93f, .256f, false, 0x779c9d);
        for (int j = -1; j <= 1; j += 2)
            facing(wall, x + 2.058f * j, .052f, .501f, .128f, level + .01f, 0x719293);
        for (int k = 0; k < 6; k++) {
            float u = x + 1.54f - k * .616f, y = level - .079f + sqrtf(3.74f - (u - x) * (u - x));
            tri(upon(wall, u - .188f, y, .462f), upon(wall, u + .188f, y, .462f),
                upon(wall, u - .109f, y - .39f - .98f * grain(90 + i * 8 + k), .513f), 0x47878c);
        }
        facing(wall, x, .086f, .511f, 1.91f, .764f, 0x3b818c);
        facing(wall, x, .854f, .547f, 1.925f, .054f, 0xb3d1c4);
        for (int k = 0; k < 13; k++) {
            float a = grain(67 + 19 * i + k), b = grain(i + 17 * k);
            facing(wall, x + 2.78f * (a - .5f), .141f + .592f * b, .568f + .003f * k,
                   .082f + .345f * grain(k + 6), .023f, k % 3 ? 0x529798 : 0x89c6be);
        }
        if (i != 1) {
            float u = -x + .989f * sinf(3.734f * i + 1);
            float z = wall->z - .699f;
            boulder(u, 0, z, .573f, .682f, CAVEDARK, 31 + i);
            seaFan(u, z - .217f, 1.01f + grain(3 * i + 8), i + 10);
        }
    }
}
void tideCaves(void) {
    float w = places[TIDE_CAVES].width, d = places[TIDE_CAVES].depth;
    box3(0, -.4f, 0, w, .37f, d, CAVEDARK);
    flagstones(w, d, 1.7f, 0x7f9a94, 141, 99, 99);
    cavern(TIDE_CAVES, w, d, 7.6f, CAVEROCK, 0x2f4f5e, 151);
    Face back=inside(NORTH_WALL,w,d);
    tidalArch(&back);
    for (int i = 0; i < caveWallCount; i++) {
        const CryptWall *r = caveWalls + i;
        int n = (int)(r->wide / .8f);
        for (int k = 0; k < n; k++) {
            float x = r->x - r->wide + (2 * k + 1) * r->wide / n, z = r->z + .2f * (k % 2 ? 1 : -1);
            int id = i * 9 + k;
            tideStone(x, z, r->deep * 1.08f, 2.472f + 1.44f * grain(id), id);
            for (int side = -1; side <= 1; side += 2) {
                taper(x, .903f, z + side * (r->deep + .085f), .084f, .032f, .082f, 5,
                      k % 2 ? LINEN : 0xf0b8a8);
                if (k == (side < 0 ? 0 : n - 1) || (n > 4 && k == 2))
                    seaFan(x, z + side * r->deep * .957f, 1.025f + .571f * grain(id + 3), id);
            }
        }
    }
    for (int i = 0; i < SPOUTS; i++) {
        taper(spouts[i].x, 0, spouts[i].z, .56f, .42f, .1f, 9, 0x5f8a90);
        taper(spouts[i].x, .1f, spouts[i].z, .3f, .3f, .015f, 9, 0x10222e);
    }
    for (int i = 0; i < 26; i++) { // Starfish, holding on
        float x = (i % 2 ? 1 : -1) * (w - .6f), y = .5f + 1.6f * grain(i + 5), z = -d + 1.6f + 1.15f * i;
        if (z < d - 1)
            for (int k = 0; k < 5; k++)
                limb((V){x, y, z}, (V){x, y + .2f * sinf(k * 1.257f + i), z + .2f * cosf(k * 1.257f + i)}, .06f, .02f, 4, i % 3 ? 0xf0906a : 0xe8c46a);
    }
    skyDoor(CAVE_OUT, false);
    // A lampwick of a crack, with something wedged in it.
    boulder(-7, 0, 12.8f, .8f, 1.3f, 0x55808a, 201);
    boulder(-5.7f, 0, 13, .7f, 1, CAVEROCK, 202);
    // A red sign, by a gap with a frame round it.
    box3(11.6f, 0, 8.4f, .12f, 3, 1.3f, BRASSWORK);
    box3(11.46f, 0, 8.4f, .06f, 2.8f, 1.06f, 0x0f1a28);
    box3(10.9f, 0, 9.9f, .05f, .9f, .05f, DRIFTPLANK);
    box3(10.82f, .86f, 9.9f, .05f, .6f, .56f, 0xc4473a);
    int first = nv;
    for (int k = 0; k < 2; k++) // A mirror, painted by somebody in a hurry
        box3(10.75f, 1 + .16f * k, 9.9f, .01f, .1f, .16f, 0xffe3a3);
    aglow(first);
}
void caveScene(const Game *g) {
    float t = g->poseTime * DT;
    static const Point holes[] = {{-3, -10}, {6, -1}, {-6, 8.6f}, {5.4f, 11.6f}};
    for (int i = 0; i < COUNT(holes); i++)
        if (inView(holes[i].x, holes[i].z, 3)) {
            glowPool(TIDE_CAVES, holes[i].x, holes[i].z, 2.6f, 105, 0x9fe8f0);
            int first = nv;
            for (int k = 0; k < 6; k++) { // Dust, going up a bit of sunlight
                float u = fmodf(t * .07f + k / 6.f, 1);
                taper(holes[i].x + .8f * sinf(k * 2.4f + t * .2f), 5 * u, holes[i].z + .8f * cosf(k * 2.4f), .02f, .02f, .04f, 4, 0xe4fbff);
            }
            aglow(first);
        }
    for (int i = 0; i < SPOUTS; i++) {
        int clock = spoutClock(g->tick, i);
        float x = spouts[i].x, z = spouts[i].z;
        if (!clock || !inView(x, z, 2))
            continue;
        int first = nv;
        if (clock == 1) { // Hiss
            for (int k = 0; k < 9; k++) {
                float u = fmodf(t * 1.4f + k / 9.f, 1);
                taper(x + .26f * sinf(k * 2.4f), .1f + .7f * u, z + .26f * cosf(k * 2.4f), .05f, .02f, .07f, 5, FOAM);
            }
            for (int k = 0; k < 20; k++) // How wide it's going to be
                taper(x + SPOUT_R * sinf(k * PI / 10), .02f, z + SPOUT_R * cosf(k * PI / 10), .04f, .02f, .05f, 4, 0xbfeaf2);
        } else {
            float u = ((g->tick + i * SPOUT_ROUND / 2) % SPOUT_ROUND - SPOUT_HISS) / (float)SPOUT_WET, h = 4.6f * sinf(PI * clamp(u * 1.1f + .1f, 0, 1));
            for (int k = 0; k < 4; k++)
                taper(x, h * k * .25f, z, .34f + .08f * k, .42f + .08f * k, h * .25f, 8, k % 2 ? 0xbfeaf2 : FOAM);
            for (int k = 0; k < 16; k++) {
                float a = k * PI / 8, r = .4f + 1.1f * u;
                taper(x + r * sinf(a), fmaxf(.02f, h * (.9f - .5f * u) + .3f * sinf(k * 3.1f)), z + r * cosf(a), .07f, .02f, .16f, 4, FOAM);
            }
        }
        aglow(first);
    }
    if (inView(-6.4f, 12.6f, 2)) {
        if (!(g->p.coast & PIECE_LAMP)) {
            int first = nv;
            taper(-6.35f, .5f, 12.2f, .16f, .2f, .1f, 6, five[3]);
            taper(-6.35f, .6f, 12.2f, .2f, .1f, .16f, 6, 0xffe9a0);
            aglow(first);
            glowPool(TIDE_CAVES, -6, 11.6f, 2.6f, 120, five[3]);
        }
        Stand q = {{-5.5f, .02f, 11.9f}, -.7f, -.7f, .7f, 1}; // A shrimp, reading
        for (int k = 0; k < 4; k++)
            part(&q, (V){0, .1f + .1f * k, -.1f * k * (k < 3)}, (V){0, .2f + .1f * k, -.1f * (k + 1) * (k < 2)}, .09f - .012f * k, .08f - .012f * k, 6, k % 2 ? 0xffa08a : 0xffc0a8);
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.03f * k, .5f, .04f}, (V){.2f * k, .84f + .03f * sinf(t * 3 + k), .3f}, .01f, .006f, 3, 0xffa08a);
        eyes(&q, .05f, .48f, .08f, .025f, 0x26223c);
    }
}

// The observatory. It has lost some roof, and it has kept its stars.
static void onEast(float z0, float y0, float z1, float y1, int layer, Color c) {
    float x = 9.8f - .035f * layer;
    quad((V){x, y0, z0}, (V){x, y0, z1}, (V){x, y1, z1}, (V){x, y1, z0}, c);
}
static void sixChairs(float t) {
    int first = nv;
    float c = 4.6f;
    onEast(c - 2.7f, .7f, c + 2.7f, 3.9f, 1, 0x2c4a78);
    onEast(c - 2.7f, .7f, c + 2.7f, 1.24f, 2, 0x8a5a4a);
    for (int i = 0; i < 9; i++) // A window in the picture, with the sun in it
        tri((V){9.72f, 3.5f, c}, (V){9.72f, 3.5f + .36f * sinf(i * PI / 4.5f), c + .36f * cosf(i * PI / 4.5f)}, (V){9.72f, 3.5f + .36f * sinf((i + 1) * PI / 4.5f), c + .36f * cosf((i + 1) * PI / 4.5f)}, 0xffe28a);
    for (int i = 0; i < 5; i++) {
        float z = c + 2 - .86f * i, sway = .015f * sinf(t * 1.2f + i);
        onEast(z - .28f, 1.2f, z + .28f, 2.72f, 3, 0xc08a55); // Chair
        onEast(z - .21f, 1.3f, z + .21f, 2.62f, 4, 0x8a5a3a);
        onEast(z - .24f, 1.3f, z + .24f, 2.2f, 5, shade(five[i], .92f)); // Neighbor
        onEast(z - .13f + sway, 2.2f, z + .13f + sway, 2.5f, 6, i % 2 ? 0xe8b48a : 0xa87050);
        onEast(z - .16f + sway, 2.42f, z + .16f + sway, 2.6f, 7, i % 2 ? 0x5a3a30 : 0xf0e6d8);
    }
    onEast(c - 1.76f, 1.5f, c + 2.4f, 1.66f, 8, 0xffd98a); // Table
    onEast(c - 1.6f, .9f, c - 1.46f, 1.5f, 8, 0xe0b060);
    onEast(c + 2.1f, .9f, c + 2.24f, 1.5f, 8, 0xe0b060);
    onEast(c - .02f, 1.66f, c + .62f, 1.86f, 9, 0xf0a860); // Pie
    for (int k = 0; k < 3; k++)
        onEast(c + .1f + .18f * k, 1.92f + .05f * sinf(t * 2 + k), c + .14f + .18f * k, 2.1f + .05f * sinf(t * 2 + k), 9, 0xffffff);
    // And a small one. There's nobody in it.
    float z = c - 2.24f, g = .5f + .5f * sinf(t * 1.4f);
    onEast(z - .2f, 1.16f, z + .2f, 2, 6, blend(0xffd98a, 0xfff6d8, g));
    onEast(z - .13f, 1.44f, z + .13f, 1.9f, 7, 0x2c4a78);
    onEast(z - .2f, 1.36f, z + .2f, 1.46f, 8, 0xfff0c0);
    for (int k = -1; k <= 1; k += 2)
        onEast(z + .17f * k - .03f, .94f, z + .17f * k + .03f, 1.4f, 9, 0xffd98a);
    aglow(first);
}
// Painted glass diagrams in the bays of the observatory. The wall
// keeps the cold colours. Only the real mirror path gets hot white.
static void glint(const Face *f, float u, float y, float r, Color c) {
    for (int s = -1; s <= 1; s += 2) {
        tri(upon(f, u - r * .345f, y, .129f), upon(f, u + r * .345f, y, .129f),
            upon(f, u, y + s * r, .129f), c);
        tri(upon(f, u, y - .249f * r, .141f), upon(f, u, y + .249f * r, .141f),
            upon(f, u + s * .761f * r, y, .141f), c);
    }
}
static void skyChart(const Face *wall, float x, int k) {
    facing(wall, x, .62f, .032f, 1.94f, 3.883f, 0x242957);
    facing(wall, x, .66f, .044f, 1.815f, 3.792f, 0x323766);
    for (int s = -1; s <= 1; s += 2) {
        facing(wall, x + 1.866f * s, .81f, .062f, .026f, 3.504f, 0xb19479);
        facing(wall, x, 2.52f + 1.877f * s, .079f, 1.797f, .05f, 0xb19479);
    }
    int id = 51 * k + (int)((x + 9) * 11);
    for (int i = 0; i < 19; i++) {
        float u = x - 1.63f + grain(id + i) * 3.26f, y = .977f + 3.08f * grain(id + 59 + 3 * i);
        glint(wall, u, y, i % 4 ? .067f : .166f, i % 4 ? 0x879fcc : 0xeacca2);
    }
    if (k <= 0) {
        // A different constellation in each empty bay.
        for (int i = 0; i < 5; i++) {
            float u = x - 1.32f + .61f * i, v = u + .61f;
            float a = 2.46f + .62f * sinf(i * 1.977f + x),
                  b = 2.46f + .62f * sinf((i + 1) * 1.977f + x);
            quad(upon(wall, u, a, .094f), upon(wall, v, b, .094f), upon(wall, v, b + .036f, .094f),
                 upon(wall, u, a + .036f, .094f), 0x8a8ab5);
            glint(wall, u, a, .171f, 0xc4e4ec);
            if (i == 4)
                glint(wall, v, b, .122f, 0xeec978);
        }
        return;
    }
    // Elliptic orbit, a small moon and the shadow side of the globe.
    float y = 2.55f;
    for (int i = 0; i < 30; i++) {
        float a = i * PI / 15, b = (i + 1) * PI / 15;
        float u = 1.61f * sinf(a), v = 1.61f * sinf(b);
        float p = .876f * cosf(a) + .38f * u, q = .876f * cosf(b) + .38f * v;
        quad(upon(wall, x + u, y + p, .161f), upon(wall, x + v, y + q, .161f),
             upon(wall, x + .936f * v, y + .946f * q, .161f),
             upon(wall, x + .936f * u, y + .946f * p, .161f), 0xbaa067);
        float r = .662f;
        tri(upon(wall, x, y, .178f), upon(wall, x + r * sinf(a), y + r * cosf(a), .178f),
            upon(wall, x + r * sinf(b), y + r * cosf(b), .178f), 0x5967a5);
        if (i < 15) {
            quad(upon(wall, x + r * sinf(a), y + r * cosf(a), .199f),
                 upon(wall, x + r * sinf(b), y + r * cosf(b), .199f),
                 upon(wall, x + .213f * sinf(b), y + r * cosf(b), .199f),
                 upon(wall, x + .213f * sinf(a), y + r * cosf(a), .199f), 0x91bdd4);
        }
    }
    glint(wall, x + 1.126f, 3.59f, .303f, 0xffcd81);
}
static void starFrieze(float w, float d) {
    Face north = inside(NORTH_WALL, w, d);
    for (int i = -3; i <= 3; i += 2)
        skyChart(&north, i * 2.25f, i == -3 ? 3 : -i * i);
    for (int side = -1; side <= 1; side += 2) {
        Face f = {side * w, 0, -side, 0};
        for (int k = -3; k <= 3; k += 2) {
            float z = k * 2.5f;
            if (side < 0 ? k != -1 : z < 0)
                skyChart(&f, z * f.nx, k == -3 ? 1 : -k * k);
        }
    }
    for (int i = -2; i <= 2; i++) {
        float x = i * 4.5f;
        plate(&north, x, .046f, .34f, .316f, .531f, 0x464370);
        plate(&north, x, .577f, .333f, .264f, .14f, 0xc18d47);
        plate(&north, x, 4.188f, .328f, .241f, .161f, 0xcca458);
        plate(&north, x, 4.35f, .359f, .41f, .267f, 0x8680ab);
    }
}
void starRoom(void) {
    float w = places[OBSERVATORY].width, d = places[OBSERVATORY].depth, high = 5;
    box3(0, -.4f, 0, w, .37f, d, 0x35325a);
    flagstones(w, d, 1.8f, 0x8f88b0, 161, 99, 99);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){k * w, -.1f, -d}, (V){k * w, -.1f, d}, (V){k * w, high, d}, (V){k * w, high, -d}, shade(NIGHTWALL, k > 0 ? 1.08f : .92f));
        quad((V){-w, -.1f, k * d}, (V){w, -.1f, k * d}, (V){w, high, k * d}, (V){-w, high, k * d}, shade(NIGHTWALL, k > 0 ? 1.02f : .84f));
        for (int i = 0; i < 5; i++) {
            float z = -d + 1 + (2 * d - 2) * i / 4, x = -w + 1 + (2 * w - 2) * i / 4;
            if (fabsf(x) > 1.8f || k > 0)
                box3(x, 0, k * (d - .12f), .16f, high, .14f, 0x6f6a98);
            if (fabsf(z - 4.6f) > 2.9f || k < 0)
                box3(k * (w - .12f), 0, z, .14f, high, .16f, 0x6f6a98);
        }
        box3(k * (w - .1f), high - .3f, 0, .2f, .3f, d, BRASSWORK);
        box3(0, high - .3f, k * (d - .1f), w, .3f, .2f, BRASSWORK);
    }
    starFrieze(w,d);
    enum { N = 16, TIERS = 4 };
    for (int k = 0; k < TIERS; k++) // Dome, and the night sky somebody painted on it
        for (int i = 0; i < N; i++) {
            V p[4];
            bool hole = (i == 9 || i == 10) && k == 1;
            for (int c = 0; c < 4; c++) {
                float a = (i + (c == 1 || c == 2)) * 2 * PI / N, b = (k + (c > 1)) * PI / 2 / TIERS, r = cosf(b) * 1.42f;
                p[c] = (V){clamp(w * r * sinf(a), -w, w), high + 3.4f * sinf(b), clamp(d * r * cosf(a), -d, d)};
            }
            int first = nv;
            quad(p[0], p[1], p[2], p[3], hole ? 0xbfe8f8 : shade(NIGHTDOME, .9f + .24f * grain(i + k * 17)));
            if (hole)
                aglow(first);
        }
    int first = nv;
    for (int i = 0; i < 40; i++) {
        float a = i * 2.4f, b = .16f + 1.2f * grain(i + 7), r = cosf(b) * 1.3f, x = clamp(w * r * sinf(a), -w + .2f, w - .2f), z = clamp(d * r * cosf(a), -d + .2f, d - .2f), y = high - .3f + 3.3f * sinf(b), s = .06f + .05f * grain(i);
        limb((V){x - s, y, z}, (V){x + s, y, z}, .02f, .02f, 3, 0xffe28a);
        limb((V){x, y, z - s}, (V){x, y, z + s}, .02f, .02f, 3, 0xffe28a);
    }
    aglow(first);
    // Shelves of rolled-up skies, and a globe with a dent in it.
    box3(-7.6f, 0, -8.4f, 1.4f, 2.4f, .8f, DRIFTDARK);
    for (int i = 0; i < 18; i++)
        limb((V){-8.7f + .42f * (i % 6), .4f + .7f * (i / 6), -7.7f}, (V){-8.7f + .42f * (i % 6), .4f + .7f * (i / 6), -7.5f}, .15f, .15f, 7, i % 4 ? LINEN : 0x8fb4d8);
    box3(7.8f, 0, -.4f, .8f, .8f, 1.5f, DRIFTDARK);
    taper(7.8f, .8f, -.4f, .1f, .08f, .3f, 6, BRASSWORK);
    for (int k = 0; k < 6; k++)
        taper(7.8f, 1.6f - .5f * cosf(k * PI / 6), -.4f, .5f * sinf(k * PI / 6) + .01f, .5f * sinf((k + 1) * PI / 6) + .01f, .5f * (cosf(k * PI / 6) - cosf((k + 1) * PI / 6)), 10, k % 2 ? 0x5fa8c0 : 0x7fc09a);
    // The hole the sun comes in by.
    box3(-9.9f, .9f, -4, .1f, 1.2f, .6f, BRASSWORK);
    first = nv;
    box3(-9.78f, 1, -4, .04f, 1, .48f, 0xfff6d0);
    aglow(first);
    for (int i = 0; i < 12; i++) { // The round window's frame
        float a = i * PI / 6, b = a + PI / 6;
        limb((V){-4 + 1.5f * sinf(a), 1.95f + 1.5f * cosf(a), 10.5f}, (V){-4 + 1.5f * sinf(b), 1.95f + 1.5f * cosf(b), 10.5f}, .13f, .13f, 6, BRASSWORK);
    }
    box3(-4, 0, 10.6f, 1.5f, .42f, .24f, 0x6f6a98);
    box3(9.88f, .56f, 4.6f, .06f, .12f, 2.9f, BRASSWORK);
    box3(9.88f, 3.94f, 4.6f, .06f, .12f, 2.9f, BRASSWORK);
    box3(9.87f, .68f, 4.6f, .03f, 3.26f, 2.8f, 0xd8cfc4);
    skyDoor(STAR_OUT, false);
}
void starScene(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.coast;
    int turn[SUN_MIRRORS];
    for (int i = 0; i < SUN_MIRRORS; i++)
        turn[i] = k & TURNED_SUN ? sunNotch(i) : g->sunlight.turn[i];
    for (int i = 0; i < SUN_MIRRORS; i++) {
        Point m = sunMirrors[i];
        if (!inView(m.x, m.z, 1.4f))
            continue;
        taper(m.x, 0, m.z, .46f, .34f, .16f, 9, DRIFTDARK);
        taper(m.x, .16f, m.z, .1f, .08f, .84f, 7, BRASSWORK);
        // It faces halfway between where the light comes from and where it goes.
        Point from = i ? sunMirrors[i - 1] : sunIn;
        float a = sunAim(i, turn[i]), u = sinf(a), v = cosf(a), fx = from.x - m.x, fz = from.z - m.z, d = dist(fx, fz), nx = u + fx / d, nz = v + fz / d;
        d = dist(nx, nz);
        if (d < .1f)
            nx = v, nz = -u, d = 1;
        nx /= d, nz /= d;
        V c = {m.x, 1.45f, m.z};
        limb((V){c.x - .03f * nx, c.y, c.z - .03f * nz}, (V){c.x + .05f * nx, c.y, c.z + .05f * nz}, .54f, .54f, 14, BRASSWORK);
        int first = nv;
        limb((V){c.x + .05f * nx, c.y, c.z + .05f * nz}, (V){c.x + .08f * nx, c.y, c.z + .08f * nz}, .46f, .46f, 14, 0xdff6ff);
        aglow(first);
        limb((V){m.x, .2f, m.z}, (V){m.x + .62f * u, .2f, m.z + .62f * v}, .05f, .02f, 5, 0xe98a72); // Which way it's sending things
        contact(OBSERVATORY, m.x, m.z, .5f, .5f, 150);
    }
    Point way[SUN_MIRRORS + 3];
    int n = sunPath(turn, way, COUNT(way)), first = nv;
    for (int i = 1; i < n; i++) {
        V a = {way[i - 1].x, 1.45f, way[i - 1].z}, b = {way[i].x, 1.45f, way[i].z};
        limb(a, b, .045f + .003f * i, .045f + .003f * i, 5, SUNBEAM); // It can come back the way it went
        for (int j = 0; j < 7; j++) { // Dust in it
            float u = fmodf(j / 7.f + t * .03f, 1);
            taper(a.x + (b.x - a.x) * u + .1f * sinf(t + j * 2), 1.45f + .14f * sinf(t * .7f + j * 3), a.z + (b.z - a.z) * u + .1f * cosf(t + j), .02f, .015f, .03f, 4, 0xffffff);
        }
    }
    aglow(first);
    glowPool(OBSERVATORY, way[n - 1].x, clamp(way[n - 1].z, -10, 9.4f), 1.6f, 110, SUNBEAM);
    if (inView(-4, 10.4f, 2)) {
        first = nv;
        for (int i = 0; i < 5; i++) {
            bool in = k & WINDOW_WHOLE;
            float a = i * PI / 2 + PI / 4, b = a + PI / 2;
            Color c = in ? shade(five[i == 4 ? 2 : i < 2 ? i : i + 1], k & TURNED_SUN ? 1 : .55f) : 0x1f2444;
            if (i == 4) { // The wonky one, in the middle
                limb((V){-4, 1.95f, 10.42f}, (V){-4.02f, 1.97f, 10.36f}, .5f, .46f, 7, c);
                continue;
            }
            for (int j = 0; j < 4; j++) {
                float p = a + (b - a) * j / 4, q = a + (b - a) * (j + 1) / 4;
                tri((V){-4, 1.95f, 10.48f}, (V){-4 + 1.4f * sinf(p), 1.95f + 1.4f * cosf(p), 10.48f}, (V){-4 + 1.4f * sinf(q), 1.95f + 1.4f * cosf(q), 10.48f}, c);
            }
        }
        if (k & TURNED_SUN)
            aglow(first);
        for (int i = 0; i < 4; i++)
            limb((V){-4, 1.95f, 10.44f}, (V){-4 + 1.44f * sinf(i * PI / 2 + PI / 4), 1.95f + 1.44f * cosf(i * PI / 2 + PI / 4), 10.44f}, .035f, .035f, 4, 0x35325a);
    }
    if (k & TURNED_SUN) {
        for (int i = 0; i < 5; i++)
            glowPool(OBSERVATORY, 8.4f - 2.3f * i, 5.2f + .9f * i, 1.7f, 90, five[i]);
        if (inView(9.6f, 4.6f, 3.4f))
            sixChairs(t);
    }
}
