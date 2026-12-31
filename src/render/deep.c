#include "dungeon.h"
#include "thicket.h"
#include "masonry.h"

// Hushwater, the Pillow and the unlit rooms. Everything in the town is wrapped,
// padded or wearing a sock, because of who is asleep on the other side.
enum {
    NIGHTROCK = 0x3e4672,
    NIGHTDEEP = 0x2a2f55,
    NIGHTROOF = 0x2c3160,
    FELTFLOOR = 0x6a6d9e,
    SLATEDARK = 0x232038,
    ROOMSTONE = 0x3a3558,
    TIMBER = 0x6b4a52,
    PLANK = 0xa07a60,
    IRONDARK = 0x3c3a52,
    BRASSWORK = 0xd9a03f,
    LINEN = 0xf2e6da,
    LAKEDARK = 0x141b38,
    LAKEBLUE = 0x2a7fb8,
    LAKELIT = 0x7ff0ea,
    HIDE = 0xb98aa6,
    HIDELIT = 0xe2b3b8,
    GOLDHAIR = 0xffd98a,
    EYEGOLD = 0xffc83d
};
static const Color patches[] = {0xc97a8a, 0x6f8fd0, 0xe0b46a, 0x74b09a, 0x9a78c0, 0xe8d8c4};
static float hushRough(int i) {
    float v = sinf(i * 113.3f + 5.9f) * 24634.6f;
    return v - floorf(v);
}
// A house like an upside-down nest. Quilt outside, door like a porthole.
static void nestHouse(const CryptWall *w, int seed) {
    enum { SIDES = 14, RINGS = 5 };
    static const float wide[RINGS + 1] = {1.2f, 1.2f, 1.08f, .86f, .5f, .12f}, high[RINGS + 1] = {-.1f, .9f, 1.9f, 2.7f, 3.3f, 3.6f};
    for (int k = 0; k < RINGS; k++)
        for (int i = 0; i < SIDES; i++) {
            V p[4];
            for (int c = 0; c < 4; c++) {
                float a = (i + (c == 1 || c == 2)) * 2 * PI / SIDES, r = wide[k + (c > 1)];
                p[c] = (V){w->x + w->wide * r * sinf(a), high[k + (c > 1)], w->z + w->deep * r * cosf(a)};
            }
            quad(p[0], p[1], p[2], p[3], shade(k ? patches[(i * 5 + k * 3 + seed) % 6] : 0x4d4a78, .86f + .2f * hushRough(seed * 40 + i * 3 + k)));
        }
    // Running stitch, wherever two patches meet. Every house was sewn by whoever lives in it.
    for (int k = 1; k < RINGS - 1; k++)
        for (int i = 0; i < SIDES; i++) {
            float a0 = (i + .2f) * 2 * PI / SIDES, a1 = (i + .8f) * 2 * PI / SIDES, r = wide[k] * 1.012f;
            limb((V){w->x + w->wide * r * sinf(a0), high[k], w->z + w->deep * r * cosf(a0)}, (V){w->x + w->wide * r * sinf(a1), high[k], w->z + w->deep * r * cosf(a1)}, .022f, .022f, 3, LINEN);
        }
    for (int i = 0; i < SIDES; i++) { // A padded skirt, against stubbed toes, and tassels off the eaves
        float a0 = i * 2 * PI / SIDES, a1 = a0 + 2 * PI / SIDES, r = 1.22f;
        limb((V){w->x + w->wide * r * sinf(a0), .1f, w->z + w->deep * r * cosf(a0)}, (V){w->x + w->wide * r * sinf(a1), .1f, w->z + w->deep * r * cosf(a1)}, .16f, .16f, 5, patches[(i + seed) % 6]);
        float e = wide[2] * 1.03f;
        if (i % 2)
            taper(w->x + w->wide * e * sinf(a0), 1.64f, w->z + w->deep * e * cosf(a0), .07f, .03f, .26f, 5, patches[(i + seed + 3) % 6]);
    }
    // Turned to face the water.
    float a = atan2f(-w->x, LAKE_Z - w->z), s = sinf(a), c = cosf(a), r = 1.2f * w->wide;
    V at = {w->x + s * r, 0, w->z + c * r * w->deep / w->wide};
    Stand q = {at, s, c, 1, 1};
    if (nestDoor(w) < 0) {
        // The guest sleeps here, outside, under a window and a little
        // curtain strung up on either side. No step behind the pillow.
        part(&q, (V){0, 1.65f, -.6f}, (V){0, 1.65f, -.04f}, .62f, .6f, 14, TIMBER);
        part(&q, (V){0, 1.65f, -.065f}, (V){0, 1.65f, 0}, .48f, .46f, 14, 0xffcf74);
        part(&q, (V){0, 1.16f, .018f}, (V){0, 2.14f, .018f}, .04f, .04f, 4, TIMBER);
        part(&q, (V){-.5f, 1.65f, .018f}, (V){.5f, 1.65f, .018f}, .04f, .04f, 4, TIMBER);
        for (int i = -1; i <= 1; i += 2) {
            part(&q, (V){i * .64f, 1.12f, -.07f}, (V){i * .69f, 1.65f, -.12f}, .18f, .085f, 6, patches[0]);
            part(&q, (V){i * .69f, 1.65f, -.12f}, (V){i * .54f, 2.13f, -.31f}, .085f, .21f, 6, patches[0]);
        }
    } else {
        part(&q, (V){-.1f, .98f, -.16f}, (V){-.1f, .98f, .1f}, .98f, .94f, 14, TIMBER);
        part(&q, (V){-.1f, .98f, 0}, (V){-.1f, .98f, .16f}, .8f, .78f, 14, patches[(seed + 1) % 6]);
        part(&q, (V){.34f, .9f, .16f}, (V){.34f, .9f, .26f}, .06f, .05f, 6, BRASSWORK);
        box3(at.x + .6f * s, 0, at.z + .6f * c, .6f, .07f, .6f, PLANK);
        for (int i = 0; i < 2; i++) // Boots, outside, in a pair
            box3(at.x + .9f * s + (.6f + .22f * i) * c, 0, at.z + .9f * c - (.6f + .22f * i) * s, .09f, .26f, .14f, i ? 0x7a4a42 : 0x8a5648);
    }
    int first = nv;
    float y = 2.1f;
    part(&q, (V){-1.1f, y, -.62f}, (V){-1.1f, y, -.5f}, .24f, .24f, 9, 0xffdf9a);
    part(&q, (V){1, y, -.62f}, (V){1, y, -.5f}, .24f, .24f, 9, 0xffcf74);
    aglow(first);
    taper(w->x + .5f, 3.3f, w->z, .22f, .2f, .8f, 7, IRONDARK); // A chimney with a hat on
    taper(w->x + .5f, 4.1f, w->z, .28f, .06f, .3f, 7, patches[seed % 6]);
}
// Lamps down here all have cosies on, so they don't ping when they're set down.
static void cosyLamp(float x, float z, int i) {
    limb((V){x, 0, z}, (V){x, 1.9f, z}, .06f, .05f, 6, IRONDARK);
    for (int k = 0; k < 3; k++) // And a scarf, up the pole
        taper(x, .5f + .34f * k, z, .085f, .085f, .2f, 6, patches[(i + k) % 6]);
    taper(x, 0, z, .24f, .16f, .12f, 8, patches[(i + 2) % 6]);
    taper(x, 1.86f, z, .2f, .24f, .14f, 8, patches[i % 6]);
    int first = nv;
    taper(x, 2, z, .18f, .2f, .3f, 8, LAMPGOLD);
    aglow(first);
    taper(x, 2.3f, z, .27f, .05f, .26f, 8, patches[i % 6]);
    taper(x, 2.54f, z, .07f, .04f, .1f, 6, LINEN);
}
// High shelves with somebody on every one, and mushrooms where it's dampest.
static void hushShelves(float w, float d) {
    for (int k = 0; k < 2; k++) {
        Face f = inside(k ? WEST_WALL : EAST_WALL, w, d);
        for (int i = 0; i < 4; i++) {
            float z = -14.5f + 8.6f * i, y = 3.8f + .9f * ((i + k) % 2);
            Face here = {f.x, z, f.nx, 0}, out = {f.x + f.nx * .92f, z, f.nx, 0};
            slab(&here, 0, y - .34f, .4f, 1.9f, .34f, .95f, NIGHTDEEP);
            slab(&here, 0, y, .3f, 1.5f, 2.2f, .62f, 0x565c8c);
            for (int q = 0; q < 5; q++) // A quilt over the front of the house
                for (int r = 0; r < 3; r++)
                    slab(&here, -1.2f + .6f * q, y + .06f + .7f * r, .36f, .29f, .66f, .59f, shade(patches[(q * 5 + r * 3 + i + k) % 6], .8f));
            float door = i % 2 ? .75f : -.75f;
            lancet(&out, door, y, .06f, .48f, .9f, false, TIMBER);
            lancet(&out, door, y, .09f, .37f, .9f, false, patches[(i + 2 * k + 1) % 6]);
            int first = nv;
            lancet(&out, -door, y + .7f, .07f, .3f, .3f, false, 0xffd98a);
            aglow(first);
            lancet(&out, -door, y + .66f, .05f, .37f, .34f, false, TIMBER);
            balustrade(&here, 0, y, 1.34f, 1.7f, IRONDARK);
            // Blankets airing over the rail
            for (int q = 0; q < 2; q++)
                plate(&here, -.9f + 1.3f * q + .2f * (i % 2), y - .1f, 1.44f, .42f, .74f, patches[(i * 3 + q * 2 + k) % 6]);
        }
        for (int i = 0; i < 9; i++) {
            float z = -17 + 4.1f * i + hushRough(i + 9 * k), h = .3f + .5f * hushRough(i * 3 + k);
            V at = upon(&f, k ? z : -z, 0, .3f + .24f * hushRough(i + 40));
            at.z = z;
            taper(at.x, -.02f, z, .08f, .06f, h, 5, 0xc9bcd8);
            int first = nv;
            taper(at.x, h, z, .26f, .16f, .09f, 8, i % 2 ? 0x7fd8e8 : 0xb8a0f0);
            aglow(first);
            taper(at.x, h + .09f, z, .24f, .03f, .15f, 8, i % 2 ? 0x4a8fae : 0x7a68b8);
        }
    }
    // Lanterns let down out of the dark, each in its own knitted net.
    for (int i = 0; i < 9; i++) {
        float x = -10 + 10 * (i % 3) + 1.5f * hushRough(i), z = -13 + 12 * (i / 3) + 2 * hushRough(i + 20), y = 5 + 1.4f * hushRough(i + 5);
        limb((V){x, 10.6f, z}, (V){x, y + .4f, z}, .018f, .018f, 3, LINEN);
        int first = nv;
        taper(x, y - .3f, z, .1f, .28f, .3f, 8, 0xffd27a);
        taper(x, y, z, .28f, .12f, .3f, 8, 0xffe6a8);
        aglow(first);
        for (int k = 0; k < 6; k++) {
            float a = k * PI / 3;
            limb((V){x + .1f * sinf(a), y - .32f, z + .1f * cosf(a)}, (V){x + .3f * sinf(a), y, z + .3f * cosf(a)}, .018f, .018f, 3, patches[i % 6]);
            limb((V){x + .3f * sinf(a), y, z + .3f * cosf(a)}, (V){x, y + .4f, z}, .018f, .018f, 3, patches[i % 6]);
        }
    }
}
void hushwater(void) {
    float w = places[UNDERDEEP].width, d = places[UNDERDEEP].depth;
    box3(0, -.4f, 0, w, .37f, d, NIGHTDEEP);
    flagstones(w, d, 1.8f, FELTFLOOR, 71, 99, 99);
    cavern(UNDERDEEP, w, d, 10.4f, NIGHTROCK, NIGHTROOF, 63);
    for (int i = 0; i < deepWallCount; i++)
        nestHouse(deepWalls + i, i + 1);
    for (int i = 0; i < TOWN_LAMPS; i++)
        cosyLamp(townLamps[i].x, townLamps[i].z, i);
    hushShelves(w, d);
    for (int i = EMBER_END; i < HUSH_END; i++)
        callFront(i);
    // The lake, and a rim of stones with moss put on for sitting.
#if defined(__APPLE__)
    int waterStart = nv;
#endif
    taper(0, .012f, LAKE_Z, LAKE_R + .1f, LAKE_R - .1f, .05f, 32, LAKEDARK);
#if defined(__APPLE__)
    appleWaterLevel(waterStart, .062f);
#endif
    for (int i = 0; i < 34; i++) {
        float a = i * 2 * PI / 34, r = LAKE_R + .1f;
        boulder(r * sinf(a), 0, LAKE_Z + r * cosf(a), .46f, .3f + .14f * hushRough(i), i % 3 ? NIGHTROCK : 0x5a7a78, i + 11);
    }
    // Pan shelf. Three hooks, and a small sock for every handle.
    box3(10.9f, 0, -5, .24f, 2.4f, 1.3f, TIMBER);
    for (int k = 0; k < 3; k++) {
        box3(10.5f, .5f + .8f * k, -5, .36f, .06f, 1.26f, PLANK);
        for (int i = 0; i < 3; i++)
            taper(10.5f, .56f + .8f * k, -5.8f + .8f * i, .16f + .04f * ((i + k) % 3), .2f + .04f * ((i + k) % 3), .2f, 9, (i + k) % 2 ? 0xc07a4a : 0x8a8fa8);
    }
    // The guest bed.
    box3(-9.4f, .1f, -5.9f, .84f, .34f, .54f, TIMBER);
    box3(-9.4f, .44f, -5.9f, .8f, .16f, .5f, LINEN);
    for (int i = 0; i < 6; i++)
        box3(-9.8f + .26f * i, .58f, -5.9f, .125f, .05f, .52f, patches[i]);
    box3(-10, .6f, -5.9f, .2f, .16f, .36f, 0xffffff);
    // Letters, in blue wool. Forty-one of them and one empty place.
    box3(-16.5f, .3f, 7.4f, .16f, 2, 1.5f, TIMBER);
    for (int i = 0; i < 42; i++) {
        float z = 6.16f + .4f * (i % 7), y = .5f + .29f * (i / 7);
        if (i < 41)
            box3(-16.28f, y, z, .07f, .2f, .15f, i % 3 ? LINEN : 0xe8d0b0);
        if (i < 41)
            box3(-16.2f, y + .09f, z, .015f, .03f, .15f, i % 5 ? 0x5f8fd8 : 0xc4574a);
    }
    // Seven doorsteps from seven streets, each worn in the middle.
    for (int i = 0; i < 7; i++) {
        float x = -10.2f + .86f * i;
        box3(x, 0, 15.4f, .38f, .14f + .1f * i, .7f, i % 2 ? 0x8a8098 : 0xa09088);
        box3(x, .14f + .1f * i, 15.4f, .2f, .02f, .5f, 0x746c84);
    }
    // Three blankets deep.
    for (int s = -1; s <= 1; s += 2)
        limb((V){1.7f * s, 0, 17}, (V){1.6f * s, 3.7f, 17}, .2f, .17f, 7, TIMBER);
    limb((V){-2, 3.7f, 17}, (V){2, 3.7f, 17}, .15f, .15f, 7, TIMBER);
    for (int i = 0; i < 12; i++) {
        float x = -1.5f + .25f * i;
        quad((V){x, 3.6f, 16.9f}, (V){x + .27f, 3.6f, 16.86f + .1f * (i % 2)}, (V){x + .27f, .04f, 16.8f + .12f * (i % 2)}, (V){x, .04f, 16.86f},
             shade(i % 4 ? 0x4a62b0 : 0x6f8fd0, i % 2 ? 1.08f : .88f));
    }
    // A very small red sign.
    for (int s = -1; s <= 1; s += 2)
        limb((V){17.2f, 0, 12.4f + 1.2f * s}, (V){17.2f, 2.8f, 12.4f + 1.2f * s}, .16f, .14f, 6, TIMBER);
    box3(17.3f, 2.7f, 12.4f, .1f, .24f, 1.4f, TIMBER);
    box3(17.5f, 0, 12.4f, .1f, 2.8f, 1.1f, 0x0c0a18);
    box3(16.9f, 0, 14.6f, .05f, .8f, .05f, TIMBER);
    box3(16.84f, .78f, 14.6f, .05f, .5f, .44f, 0xc4473a);
    for (int i = 0; i < 3; i++)
        box3(16.78f, 1.12f - .11f * i, 14.6f, .01f, .03f, .3f - .06f * i, LINEN);
    // Bunting, made of socks that lost their partner.
    limb((V){-9, 4, -8}, (V){9, 4, -9}, .02f, .02f, 3, LINEN);
    for (int i = 0; i < 13; i++) {
        float x = -7.8f + 1.3f * i, z = -8.06f - .055f * (x + 8);
        box3(x, 3.46f, z, .1f, .5f, .04f, patches[i % 6]);
        box3(x + .1f, 3.4f, z, .18f, .14f, .04f, patches[i % 6]);
    }
    skyDoor(DEEP_UP, false);
}
static void newt(float a, float r, float t, bool asleep, int i) {
    V o = {r * sinf(a), asleep ? .1f : .13f, LAKE_Z + r * cosf(a)};
    Stand q = {o, cosf(a), -sinf(a), .8f, 1};
    Color c = i % 2 ? 0xe8906a : 0x9adfd0;
    part(&q, (V){0, 0, -.14f}, (V){0, .02f, .2f}, .07f, .09f, 6, c);
    part(&q, (V){0, .02f, .2f}, (V){0, .02f, .36f}, .1f, .05f, 6, c);
    float s = asleep ? 0 : .14f * sinf(t * 6 + i);
    part(&q, (V){0, 0, -.14f}, (V){s, 0, -.42f}, .06f, .03f, 5, c);
    int first = nv;
    part(&q, (V){s, 0, -.42f}, (V){s * 1.7f, .02f, -.54f}, .05f, .06f, 6, asleep ? 0x4d5a80 : 0xfff2b0);
    if (!asleep)
        aglow(first);
}
void hushScene(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.deep;
    bool lit = k & LIT_LAKE;
    for (int i = 0; i < TOWN_LAMPS; i++)
        if (inView(townLamps[i].x, townLamps[i].z, 3))
            lampPool(UNDERDEEP, townLamps[i].x, townLamps[i].z, 2.9f, 120);
    if (inView(0, LAKE_Z, LAKE_R + 1)) {
        // Crystals under the water, dozing or awake.
        for (int i = 0; i < 19; i++) {
            float a = i * 2.4f, r = 1.02f * sqrtf(i) + .1f, x = r * sinf(a), z = LAKE_Z + r * cosf(a), h = .24f + .5f * hushRough(i + 3);
            float on = lit ? 1 : g->page == LAKE_LIGHTS ? clamp((g->lake.round * 7 + (g->lake.wait ? 6 : 0) - i) * .4f, 0, 1) : 0;
            int first = nv;
            Color c = blend(0x2c3560, i % 3 ? LAKELIT : 0xbdf6ff, on * (.84f + .16f * sinf(t * 1.3f + i)));
            taper(x, .05f, z, .16f, .2f, h * .6f, 5, c);
            taper(x, .05f + h * .6f, z, .2f, 0, h * .4f, 5, on > .5f ? 0xeafffa : c);
            if (on > .4f)
                aglow(first);
        }
        if (lit) {
            int first = nv;
            for (int i = 0; i < 44; i++) { // Light moving about on the top of it
                float a = i * 2.4f, r = .74f * sqrtf(i) + .1f, x = r * sinf(a), z = LAKE_Z + r * cosf(a), s = .3f + .16f * sinf(t * 1.7f + i);
                quad((V){x - s, .075f, z}, (V){x, .08f, z - .09f}, (V){x + s, .075f, z}, (V){x, .08f, z + .09f}, i % 3 ? LAKEBLUE : 0x4fc4de);
            }
            aglow(first);
            glowPool(UNDERDEEP, 0, LAKE_Z, LAKE_R + 3.6f, 150, 0x5fd0f0);
            for (int i = 0; i < 6; i++)
                newt((i % 2 ? 1 : -1) * t * (.3f + .05f * i) + i * 1.9f, 1.8f + .56f * i, t, false, i);
        }
    }
    figure(g, (Guest){4, 3, 4, 2, 1, NIGHTCOAT}, (V){sites[NOD].x, 0, sites[NOD].z}, 0, 5, 31);
    figure(g, (Guest){1, 2, 1, 5, 0, 0}, (V){sites[TUCK].x, 0, sites[TUCK].z}, 1.8f, 5, 33);
    if (inView(2.4f, 1, 9)) // Fluff, because of all the blankets
        for (int i = 0; i < 12; i++) {
            float u = fmodf(t * .05f + hushRough(i * 3), 1), x = -13 + 26 * hushRough(i) + sinf(t * .4f + i), z = -13 + 26 * hushRough(i + 50);
            taper(x, .5f + 3 * u, z, .02f, .02f, .04f, 4, LINEN);
        }
}
// The way down, in the mine. A lid with a cover somebody knitted.
void deepLid(const Game *g) {
    float t = g->poseTime * DT;
    if (inView(10.8f, -15, 2)) {
        taper(10.8f, 0, -15, 1, 1, .26f, 14, IRONDARK);
        taper(10.8f, .26f, -15, 1.04f, .9f, .1f, 14, patches[1]);
        for (int k = 0; k < 3; k++)
            taper(10.8f, .36f + .02f * k, -15, .84f - .26f * k, .8f - .26f * k, .03f, 14, k % 2 ? LINEN : patches[k ? 4 : 2]);
        taper(10.8f, .42f, -15, .13f, .1f, .14f, 8, LINEN);
        box3(9.7f, 0, -14.6f, .04f, .6f, .04f, TIMBER);
        box3(9.7f, .52f, -14.56f, .26f, .24f, .03f, LINEN);
        if (g->p.ember & PULLED_SPLINTER)
            glowPool(LISTENING_MINE, 10.4f, -14, 2.2f, 100, 0x8fc8ff);
    }
    if (inView(12, 12.6f, 2)) {
        bool open = g->p.deep & NICHE_FIND;
        int first = nv;
        for (int i = 0; i < 5; i++) {
            float z = 12.6f + .36f * (i - 2) + (open ? .5f * (i > 2) - .4f * (i < 2) : 0), h = 1.2f + .9f * hushRough(i + 7) + .4f * (i == 2);
            Color c = open ? blend(0x4f9fc8, 0xbdf6ff, .5f + .4f * sinf(t * 1.2f + i)) : 0x2f3352;
            taper(12.2f, -.05f, z, .34f, .42f, h * .7f, 6, c);
            taper(12.2f, h * .7f - .05f, z, .42f, .02f, h * .4f, 6, open ? 0xeafffa : 0x3f4468);
        }
        if (open) {
            aglow(first);
            glowPool(LISTENING_MINE, 11, 12, 2.6f, 110, 0x8fe8ff);
        }
    }
}

// The Pillow. One whole wall of it is a cheek, and most of the rest is eyelash.
enum { FACE_W = 22, FACE_H = 8 };
#define EYE_Y 3.1f
#define EYE_W 5.4f
void pillowRoom(void) {
    float w = places[PILLOW].width, d = places[PILLOW].depth;
    box3(0, -.4f, 0, w, .37f, d, NIGHTDEEP);
    flagstones(w, d, 2, 0x6e6698, 83, 99, 99);
    cavern(PILLOW, w, d, 9, 0x4a4274, 0x342f5c, 91);
    // Rugs, laid on rugs.
    for (int i = 0; i < 7; i++)
        box3(-.4f + 1.1f * sinf(i * 2.2f), .004f + .006f * i, -10 + 3.1f * i, 2.3f - .1f * (i % 3), .02f, 1.5f, shade(patches[i % 6], .8f));
    for (int i = 0; i < pillowWallCount; i++) { // Heaps of bolsters
        const CryptWall *r = pillowWalls + i;
        int n = i == 2 ? 2 : 3;
        for (int k = 0; k < n + 1; k++) {
            float y = k < n ? 0 : .8f, x = r->x + (k < n ? (k - (n - 1) * .5f) * 1.1f : 0);
            limb((V){x, y + .46f, r->z - r->deep * .9f - .02f * k}, (V){x, y + .46f, r->z + r->deep * .9f + .02f * k}, .5f, .5f, 9, patches[(i * 2 + k) % 6]);
        }
    }
    // Eider's chair, a small table and a cup.
    box3(-6.2f, 0, 3.6f, .5f, .5f, .46f, TIMBER);
    box3(-6.2f, .5f, 3.6f, .46f, .16f, .42f, patches[0]);
    box3(-6.2f, .5f, 4.1f, .5f, 1.2f, .1f, TIMBER);
    taper(-3.6f, 0, 3.6f, .08f, .06f, .6f, 6, TIMBER);
    taper(-3.6f, .6f, 3.6f, .4f, .4f, .06f, 10, PLANK);
    taper(-3.5f, .66f, 3.5f, .07f, .1f, .14f, 7, LINEN);
    for (int i = 0; i < PILLOW_LAMPS; i++)
        cosyLamp(pillowLamps[i].x, pillowLamps[i].z, i * 2 + 1);
    skyDoor(PILLOW_OUT, false);
}
static float brow(float x) { // Where the lids meet
    return EYE_Y - .9f * (1 - x * x / (EYE_W * EYE_W));
}
void pillowScene(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.deep;
    bool turned = k & SANG_LOW, song = g->page == LOW_SONG;
    float in = song ? 1 - g->song.out : .5f + .5f * sinf(t * .8f), open = song ? g->song.eye : 0;
    for (int i = 0; i < PILLOW_LAMPS; i++)
        lampPool(PILLOW, pillowLamps[i].x, pillowLamps[i].z, 2.9f, 125);
    Guest eider = {4, 1, 5, 4, 2, NIGHTCOAT | (turned ? DOZING_OFF : 0)};
    figure(g, eider, (V){sites[EIDER].x, 0, sites[EIDER].z}, turned ? 1.6f : .4f, turned ? .1f : 5, 35);
    if (turned && inView(sites[EIDER].x, sites[EIDER].z, 1)) { // Zzz
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .3f + i / 3.f, 1), x = sites[EIDER].x + .3f + .5f * u, y = 1.9f + 1.1f * u, s = .1f + .08f * u;
            limb((V){x - s, y + s, 2.5f}, (V){x + s, y + s, 2.5f}, .018f, .018f, 3, LINEN);
            limb((V){x + s, y + s, 2.5f}, (V){x - s, y - s, 2.5f}, .018f, .018f, 3, LINEN);
            limb((V){x - s, y - s, 2.5f}, (V){x + s, y - s, 2.5f}, .018f, .018f, 3, LINEN);
        }
    }
    if (turned && inView(12.6f, 1.6f, 3)) { // A gap that wasn't there yesterday
        int first = nv;
        for (int i = 0; i < 5; i++)
            box3(12.86f, .7f * i, 1.6f + .24f * sinf(i * 1.9f), .06f, .72f, .74f - .12f * i, i % 2 ? 0xdff4fb : 0xc4e8f4);
        for (int i = 0; i < 9; i++) { // Bright specks, blowing in
            float u = fmodf(t * .16f + i / 9.f, 1), x = 12.6f - 3.4f * u, y = 2.6f - 2.2f * u + .2f * sinf(t + i * 2), z = 1.6f + .5f * sinf(i * 2.4f + t * .5f);
            taper(x, y, z, .025f, .02f, .05f, 4, 0xffffff);
        }
        aglow(first);
        glowPool(PILLOW, 10.2f, 1.6f, 3.4f, 150, 0xcfeeff);
        for (int s = -1; s <= 1; s += 2) // Broken edges, leaning on each other
            for (int i = 0; i < 4; i++) {
                float w = .9f - .13f * i, z = 1.6f + s * (.62f - .1f * i + .3f * w), y = .86f * i;
                quad((V){12.7f, y - .05f, z - s * .3f * w}, (V){12.4f, y, z + s * .7f * w}, (V){12.6f, y + .9f, z + s * .5f * w}, (V){12.75f, y + .94f, z - s * .36f * w},
                     i % 2 ? 0x5d5488 : 0x6b6198);
            }
        boulder(12.3f, 0, .2f, .36f, .4f, 0x5d5488, 81);
        boulder(12.4f, 0, 3.1f, .46f, .5f, 0x6b6198, 82);
    }
    if (!inView(0, 14, 14))
        return;
    // A cheek, rising and falling. After it has turned over it lies a little lower.
    V p[FACE_W + 1][FACE_H + 1];
    float drop = turned ? .16f : 0;
    for (int i = 0; i <= FACE_W; i++)
        for (int j = 0; j <= FACE_H; j++) {
            float x = -13.2f + 26.4f * i / FACE_W, a = j / (float)FACE_H, y = 9.4f * a - .2f;
            float swell = (2.4f + .36f * in) * sinf(PI * (.1f + .84f * a)) * (1 - .4f * x * x / 174);
            float lid = clamp(1 - dist(x / (EYE_W + .8f), (y - EYE_Y + drop) / 1.7f), 0, 1);
            p[i][j] = (V){x, y, 15.6f - swell - .7f * lid};
        }
    for (int i = 0; i < FACE_W; i++)
        for (int j = 0; j < FACE_H; j++) {
            Color c = blend(HIDE, HIDELIT, clamp(.1f * j + .3f * in, 0, 1));
            float tone = .92f + .04f * sinf(i * .8f + j * .6f) + .03f * sinf(i * .41f - j * 1.7f);
            quad(p[i][j], p[i + 1][j], p[i + 1][j + 1], p[i][j + 1], shade(c, tone));
            V l = p[i][j + 1], r = p[i + 1][j + 1], tip = {(p[i][j].x + p[i + 1][j].x) / 2, p[i][j].y - .05f, (p[i][j].z + p[i + 1][j].z) / 2 - .07f};
            if (dist(tip.x / (EYE_W + 2.6f), (tip.y - EYE_Y + drop) / 2.6f) < 1)
                continue; // Softer round the eye
            V s = {l.x, (l.y + p[i][j].y) / 2, (l.z + p[i][j].z) / 2 - .04f}, e = {r.x, s.y, (r.z + p[i + 1][j].z) / 2 - .04f};
            l.z -= .02f, r.z -= .02f;
            quad(l, r, e, s, shade(c, tone + .06f + .03f * (j & 1)));
            tri(s, e, tip, shade(c, tone + .12f));
        }
    // The eye itself. Shut, or open just far enough to see who's there.
    enum { LID = 18 };
    float front = 11.9f - .3f * in, y0 = -drop;
    if (open > .02f) {
        int first = nv;
        for (int i = 0; i < LID; i++) {
            float a = -EYE_W + 2 * EYE_W * i / LID, b = -EYE_W + 2 * EYE_W * (i + 1) / LID;
            float ha = 1.7f * open * (1 - a * a / (EYE_W * EYE_W)), hb = 1.7f * open * (1 - b * b / (EYE_W * EYE_W));
            float za = front + .05f * a * a, zb = front + .05f * b * b;
            quad((V){a, y0 + brow(a), za}, (V){b, y0 + brow(b), zb}, (V){b, y0 + brow(b) + hb, zb}, (V){a, y0 + brow(a) + ha, za}, i % 2 ? EYEGOLD : 0xffd866);
        }
        float px = clamp(g->p.x, -2, 2) * .5f, h = 1.6f * open; // It looks at you
        for (int j = 0; j < 5; j++) {
            float u = j / 5.f, v = (j + 1) / 5.f, wu = .62f * sinf(PI * u), wv = .62f * sinf(PI * v), base = y0 + brow(px);
            quad((V){px - wu, base + h * u, front - .06f}, (V){px + wu, base + h * u, front - .06f}, (V){px + wv, base + h * v, front - .06f}, (V){px - wv, base + h * v, front - .06f}, 0x2a1838);
        }
        taper(px + .3f, y0 + brow(px) + h * .62f, front - .16f, .1f, .1f, .14f, 6, 0xffffff);
        aglow(first);
        glowPool(PILLOW, 0, 8.6f, 5, (int)(170 * open), EYEGOLD);
    }
    for (int i = 0; i < LID; i++) {
        float a = -EYE_W + 2 * EYE_W * i / LID, b = -EYE_W + 2 * EYE_W * (i + 1) / LID, up = 1.7f * open;
        for (int s = 0; s < (open > .02f ? 2 : 1); s++) {
            float ha = s * up * (1 - a * a / (EYE_W * EYE_W)), hb = s * up * (1 - b * b / (EYE_W * EYE_W));
            limb((V){a, y0 + brow(a) + ha, front + .05f * a * a - .04f}, (V){b, y0 + brow(b) + hb, front + .05f * b * b - .04f}, .11f, .11f, 5, 0x4a2f4e);
        }
    }
    for (int i = 0; i < 13; i++) { // Lashes like fir trees
        float x = -4.8f + .8f * i, h = 1.7f * open * (1 - x * x / (EYE_W * EYE_W)), z = front + .05f * x * x, y = y0 + brow(x) + h;
        float down = open > .3f ? .5f : -.62f - .1f * sinf(t * .8f + i);
        for (int j = 0; j < 3; j++) {
            float u = j * .28f;
            limb((V){x * (1 + .05f * u), y + down * u, z - .1f - 1.1f * u}, (V){x * (1 + .05f * (u + .4f)), y + down * (u + .4f), z - .1f - 1.1f * (u + .4f)}, .15f - .035f * j, .02f, 5, j % 2 ? 0x3f5a5a : 0x2f4548);
        }
    }
    int first = nv;
    for (int i = 0; i < 46; i++) {
        int u = 1 + i * 7 % (FACE_W - 1), v = 1 + i * 5 % (FACE_H - 1);
        V a = p[u][v];
        if (dist(a.x / EYE_W, (a.y - EYE_Y) / 1.6f) < 1)
            continue;
        limb((V){a.x, a.y, a.z - .02f}, (V){a.x + .07f, a.y - .24f + .16f * in, a.z - .3f}, .02f, .005f, 3, GOLDHAIR);
    }
    aglow(first);
    glowPool(PILLOW, 0, 9.6f, 3.6f, 60 + (int)(50 * in), 0xffb8a0);
    if (song && g->song.humming) // Notes, going up like bubbles
        for (int i = 0; i < 5; i++) {
            float u = fmodf(t * .5f + i / 5.f, 1), x = g->p.x + .5f * sinf(i * 2.4f + t), z = g->p.z + 1 + 2.4f * u, y = 1.4f + 1.5f * u;
            first = nv;
            taper(x, y, z, .07f * (1 - u) + .02f, .05f, .08f, 6, GOLDHAIR);
            limb((V){x + .06f, y + .04f, z}, (V){x + .06f, y + .3f, z}, .012f, .012f, 3, GOLDHAIR);
            aglow(first);
        }
}

// The unlit rooms. Hooks for lamps, and no lamps.
// The light went to the palace. The old houses have kept their quilts.
// Catch just enough cold light at the eaves to distinguish the far row
// from the nearer doorways. Only the wake stones shine here.
static void quietGable(const Face *wall, float u, float y, float w, float high, float d,
                       int pattern) {
    const Color slate[] = {0x3f4167, 0x333358, 0x484365};
    Color c = slate[pattern % 3];
    float top = y + high;
    V a = upon(wall, u - w, y, d), b = upon(wall, u, top, d), e = upon(wall, u + w, y, d);
    tri(a, b, e, c);
    for (int s = -1; s <= 1; s += 2) {
        float x = u + s * w;
        quad(upon(wall, x, y, d + .036f), upon(wall, u, top, d + .036f),
             upon(wall, u, top + .152f, d + .036f), upon(wall, x, y + .152f, d + .036f),
             s < 0 ? 0x8079a4 : 0x5c638e);
    }
    float r = w * .132f;
    lancet(wall, u, y + .09f, d + .064f, r, high * .32f, true, 0x191831);
    facing(wall, u, y + .11f, d + .077f, .04f, high * .38f, 0x645f89);
}
static void emptyStreet(const Face *f) {
    for (int i = -4; i <= 4; i++) {
        float x = i * 3.451f, top = 3.31f + .814f * ((i + 5) % 3) + (i ? 0 : 1.32f);
        Color c = i % 2 ? 0x393559 : 0x464265;
        plate(f, x, 0, .479f, 1.715f, top, c);
        quietGable(f, x, top, 1.715f, 1.287f + (i ? 0 : .515f), .488f, i + 5);
        facing(f, x, top - .134f, .516f, 1.705f, .138f, 0x68688c);
        lancet(f, x, .027f, .508f, .785f, 1.54f, false, 0x19182e);
        if (i % 3)
            facing(f, x, .067f, .53f, .692f, 1.4f, i % 2 ? 0x26304d : 0x2c223c);
        for (int s = -1; s <= 1; s += 2) {
            float side = x + s * .621f;
            lancet(f, side, top - 1.21f, .533f, .314f, .495f, true, 0x17152b);
            facing(f, side, top - 1.303f, .572f, .417f, .097f, 0x60638b);
            facing(f, side + .052f, top - 1.193f, .582f, .038f, .693f, 0x50527a);
        }
    }
}
static void quiltEnds(const CryptWall *r) {
    for (int s = -1; s <= 1; s += 2) {
        Face f = {r->x, r->z + s * r->deep, 0, s};
        for (int k = -1; k <= 1; k++) {
            float u = k * 2.54f;
            if (k) {
                facing(&f, u, 1.162f, .081f, .624f, .13f, 0x8180a4);
                facing(&f, u, 1.316f, .099f, .045f, 1.1f, 0x5e658b);
                facing(&f, u, 1.948f, .11f, .45f, .062f, 0x666996);
            } else {
                facing(&f, .397f, 1.003f, .154f, .063f, .121f, 0xbaa176);
                facing(&f, 0, 1.31f, .143f, .341f, .644f, 0x262a4d);
            }
        }
        // A folded bedspread still hanging over the parapet.
        float u = (r->x > 0 ? -1 : 1) * s * 1.323f;
        quad(upon(&f, u - .565f, 3.638f, .135f), upon(&f, u + .565f, 3.638f, .135f),
             upon(&f, u + .565f, 2.138f, .177f), upon(&f, u - .565f, 2.315f, .172f), 0x363152);
        for (int i = 0; i < 3; i++) {
            float v = 2.28f + i * .43f;
            Color c = i == 1 ? 0x617b9a : 0x82617f;
            for (int j = -1; j <= 1; j++) {
                float x = u + j * .363f;
                quad(upon(&f, x - .169f, v + .258f, .196f), upon(&f, x, v + .455f, .196f),
                     upon(&f, x + .169f, v + .258f, .196f), upon(&f, x, v + .069f, .196f),
                     i == j + 1 ? 0x9990a8 : c);
            }
        }
    }
}
void unlitRooms(void) {
    float w = places[UNLIT_ROOMS].width, d = places[UNLIT_ROOMS].depth;
    box3(0, -.4f, 0, w, .37f, d, SLATEDARK);
    flagstones(w, d, 2.2f, 0x47426a, 101, 99, 99);
    cavern(UNLIT_ROOMS, w, d, 8.6f, 0x353052, 0x221e3a, 117);
    Face north=inside(NORTH_WALL,w,d);
    emptyStreet(&north);
    for (int i = 0; i < unlitWallCount; i++) {
        const CryptWall *r = unlitWalls + i;
        if (r->wide > 2) { // What's left of a street. Doors, and nobody to knock.
            quiltEnds(r);
            box3(r->x, 0, r->z, r->wide, 3.4f, r->deep, ROOMSTONE);
            box3(r->x, 3.4f, r->z, r->wide + .1f, .24f, r->deep + .1f, 0x4d4870);
            box3(r->x, 0, r->z, r->wide + .06f, .4f, r->deep + .06f, SLATEDARK);
            for (int s = -1; s <= 1; s += 2)
                for (int k = -1; k <= 1; k++) {
                    float x = r->x + 2.5f * k, z = r->z + s * (r->deep + .03f);
                    if (k)
                        box3(x, 1.3f, z, .5f, 1.1f, .04f, 0x14101f);
                    else {
                        box3(x, 0, z, .7f, 2.4f, .05f, 0x54496a);
                        box3(x, 0, z + .04f * s, .56f, 2.24f, .04f, 0x3a5a78);
                    }
                    limb((V){x + .9f, 2.7f, z}, (V){x + .9f, 2.8f, z + .4f * s}, .035f, .03f, 5, BRASSWORK);
                }
        } else {
            taper(r->x, 0, r->z, 1, .72f, 3.4f, 8, ROOMSTONE);
            taper(r->x, 3.4f, r->z, .72f, 1.3f, 5, 8, 0x34304f);
            taper(r->x, 1.7f, r->z, .96f, .94f, .2f, 8, 0x5f5f89);
            taper(r->x, 3.21f, r->z, .778f, .987f, .41f, 8, 0x565981);
            taper(r->x, 3.577f, r->z, .988f, .974f, .083f, 8, 0x8890a9);
        }
    }
    // Chalk, low down, where a child could reach.
    box3(-5.4f, .4f, -21.5f, 1.3f, 1.3f, .06f, 0x26223c);
    for (int i = 0; i < 6; i++)
        box3(-5.4f + .06f * (i % 2), 1.48f - .18f * i, -21.42f, 1 - .1f * (i % 3), .03f, .01f, LINEN);
    box3(5.8f, 0, -19.4f, .34f, .5f, .34f, PLANK);
    // Two boxes that got left behind.
    box3(-16.2f, 0, -2, .44f, .56f, .5f, 0x8a6a4a);
    box3(-16.2f, .56f, -2, .48f, .1f, .54f, BRASSWORK);
    box3(16.2f, 0, -1.6f, .44f, .6f, .6f, 0x6f5a90);
    box3(16.2f, .6f, -1.6f, .48f, .16f, .64f, patches[0]);
    skyDoor(UNLIT_OUT, false);
    int first = nv;
    for (int i = 0; i < 2; i++) // The same promise as everywhere else
        box3(0, .012f, UNLIT_LINE - .9f - .16f * i, w - .1f, .02f, .05f, i ? 0xffe3a3 : 0xffc64a);
    aglow(first);
}
void unlitScene(const Game *g) {
    float t = g->poseTime * DT;
    int first = nv;
    taper(5.8f, .56f, -19.4f, .15f, .17f, .34f, 7, LAMPGOLD);
    aglow(first);
    taper(5.8f, .48f, -19.4f, .34f, .3f, .2f, 9, patches[1]); // The blanket
    taper(5.8f, .9f, -19.4f, .22f, .04f, .2f, 7, IRONDARK);
    lampPool(UNLIT_ROOMS, 5.4f, -18.4f, 4.4f, 170);
    for (int i = 0; i < WAKERS; i++) {
        float x = wakers[i].x, z = wakers[i].z;
        int left = g->waker[i];
        // The whole pool stays useful through the last beat. Count
        // down the rim instead of flashing the floor on and off.
        bool on = left > 0;
        if (!inView(x, z, WAKER_REACH + 1))
            continue;
        first = nv;
        for (int j = 0; j < 5; j++) {
            float a = j * 1.257f, r = j ? .27f : 0, h = j ? .8f + .24f * hushRough(i * 5 + j) : 1.5f;
            Color c = on ? blend(LAKELIT, 0xffffff, .3f + .2f * sinf(t * 3 + j)) : left < 0 ? 0x2c2a4a : blend(0x3f4a80, 0x5f78b0, .5f + .5f * sinf(t * 1.2f + i));
            taper(x + r * sinf(a), 0, z + r * cosf(a), .15f, .19f, h * .66f, 6, c);
            taper(x + r * sinf(a), h * .66f, z + r * cosf(a), .19f, .01f, h * .34f, 6, on ? 0xffffff : c);
        }
        if (left >= 0) // Asleep ones still have a glimmer. That's how you find them.
            aglow(first);
        if (on) {
            int rim = (22 * left + AWAKE_TICKS - 1) / AWAKE_TICKS;
            int light = left >= 80 ? 170 : 58 + 112 * left / 80;
            glowPool(UNLIT_ROOMS, x, z, WAKER_REACH, light, 0x9ff0e8);
            first = nv;
            for (int j = 0; j < 22; j++) {
                float a = j * PI / 11, r = WAKER_REACH * .96f;
                taper(x + r * sinf(a), .03f, z + r * cosf(a), j < rim ? .056f : .035f,
                      .005f, j < rim ? .24f : .064f, 4, j < rim ? 0xbdf6ee : 0x598499);
            }
            aglow(first);
        } else if (!left)
            glowPool(UNLIT_ROOMS, x, z, 1.5f, 70, 0x5f78c0);
    }
    if ((g->p.deep & BEAT_BIG_DIM) && g->enemy[BIG_DIM_FOE].fading < 2 && inView(0, 18, 2))
        smallDim((V){0, 0, 18}, t);
}
