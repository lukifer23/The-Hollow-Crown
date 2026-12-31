#include <stdlib.h>
#include "dungeon.h"
#include "masonry.h"
#include "rig.h"
#include "interface.h"
#include "thicket.h"

// The round room, the sunlight store, the bad winter, and the very last pages.
enum {
    OLDSTONE = 0x8d8098,
    OLDDARK = 0x564c6a,
    TABLEWOOD = 0xb07a48,
    TABLELIT = 0xd09a60,
    OLDGOLD = 0xd9a648,
    MORNING = 0xffe9a8,
    MORNINGLIT = 0xfff8e0,
    SNOWLIT = 0xf4fbff,
    SNOWSHADE = 0xc4d8ee,
    SNOWDEEP = 0x9db8dc,
    ICECOLD = 0x8fc4ec,
    IRONBLACK = 0x3b3a4c,
    SPRINGGREEN = 0x7fb872
};
static const Color badges[FIRES] = {0x5fa8ff, 0xf4fbff, 0x6fd39a, 0xffd25a, 0xff6f5e};
static const Guest neighbors[FIRES] = {{0}, {0}, {2, 2, 3, 4, 1, SMITH_APRON}, {4, 3, 4, 2, 1, NIGHTCOAT}, {4, 2, 3, 5, 3, SMITH_APRON}};
static void guest(const Game *g, int i, V at, float face, float reach, bool seated) {
    static const int known[FIRES] = {SEDGE, YARA}; // The other three only live in their own rooms
    if (known[i]) {
        visitor(g, known[i], at, face, reach, seated);
        return;
    }
    Guest n = neighbors[i];
    if (seated)
        n.outfit |= SITTING_DOWN;
    figure(g, n, at, face, reach, GUEST_POSE + i);
}
static const Guest clerk = {3, 2, 1, 1, 4, WARDEN_SASH}, baker = {1, 3, 2, 2, 3, SMITH_APRON};
static float speck(int i) {
    float v = sinf(i * 41.3f + 2.7f) * 19471.7f;
    return v - floorf(v);
}
static V placeAt(int i, float r, float *face) { // Five places, and 5 is the small one
    static const float turn[] = {-60, -120, 180, 120, 60, 0};
    float a = turn[i] * PI / 180;
    if (face)
        *face = atan2f(-sinf(a), cosf(a));
    return (V){tableHeart.x + r * sinf(a), 0, tableHeart.z - r * cosf(a)};
}
static float fadingOut(const Enemy *e) {
    return e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
}
static void band(V c, float r, float thick, int n, Color a, Color b) {
    for (int i = 0; i < n; i++) {
        float p = i * 2 * PI / n, q = (i + 1) * 2 * PI / n;
        limb((V){c.x + r * sinf(p), c.y, c.z + r * cosf(p)}, (V){c.x + r * sinf(q), c.y, c.z + r * cosf(q)}, thick, thick, 5, i % 2 ? a : b);
    }
}
static void motes(V c, float r, float high, int n, float t) {
    int first = nv;
    for (int i = 0; i < n; i++) {
        float u = fmodf(speck(i) + t * (.05f + .04f * speck(i + 50)), 1), a = i * 2.4f + t * .3f;
        taper(c.x + r * sinf(a) * (.3f + .7f * speck(i + 9)), c.y + high * u, c.z + r * cosf(a) * (.3f + .7f * speck(i + 9)), .035f * sinf(PI * u), .02f, .05f, 4, i % 3 ? MORNING : MORNINGLIT);
    }
    aglow(first);
}

void roundRoom(void) {
    float w = places[ROUND_ROOM].width, d = places[ROUND_ROOM].depth, high = 6.4f;
    box3(0, -.4f, 0, w, .37f, d, OLDDARK);
    flagstones(w, d, 1.5f, OLDSTONE, 301, 99, 99);
    // It's round if you don't look at the corners.
    enum { SIDES = 16 };
    for (int i = 0; i < SIDES; i++) {
        float a = (i - .5f) * 2 * PI / SIDES, b = (i + .5f) * 2 * PI / SIDES;
        V p = {w * 1.04f * sinf(a), 0, d * 1.04f * cosf(a)}, q = {w * 1.04f * sinf(b), 0, d * 1.04f * cosf(b)};
        if (i == 0 || i == SIDES / 2) // The way in, and the way down
            continue;
        Color c = shade(OLDSTONE, .74f + .16f * speck(i));
        quad(p, q, (V){q.x, high * .56f, q.z}, (V){p.x, high * .56f, p.z}, c);
        quad((V){p.x, high * .56f, p.z}, (V){q.x, high * .56f, q.z}, (V){q.x * .98f, high, q.z * .98f}, (V){p.x * .98f, high, p.z * .98f}, shade(c, .84f));
        limb((V){p.x * .98f, 0, p.z * .98f}, (V){p.x * .96f, high, p.z * .96f}, .24f, .2f, 6, OLDDARK);
        limb((V){p.x * .97f, high * .56f, p.z * .97f}, (V){q.x * .97f, high * .56f, q.z * .97f}, .1f, .1f, 5, OLDGOLD);
        for (int k = 0; k < 6; k++) { // A line of very old letters
            float u = .12f + .14f * k, x = p.x + (q.x - p.x) * u, z = p.z + (q.z - p.z) * u, len = .05f + .07f * speck(i * 7 + k);
            limb((V){x * .955f, 2.3f - len, z * .955f}, (V){x * .955f, 2.3f + len, z * .955f}, .022f, .022f, 3, 0xf0dcb0);
        }
    }
    for (int k = -1; k <= 1; k += 2) {
        quad((V){-w, -.1f, k * d}, (V){w, -.1f, k * d}, (V){w, high, k * d}, (V){-w, high, k * d}, shade(OLDSTONE, .6f));
        quad((V){k * w * 1.06f, -.1f, -d}, (V){k * w * 1.06f, -.1f, d}, (V){k * w * 1.06f, high, d}, (V){k * w * 1.06f, high, -d}, shade(OLDSTONE, .56f));
    }
    for (int i = 0; i < SIDES; i++) { // A niche in every wall, with something left burning in it
        if (i % 8 == 0)
            continue;
        float a = i * 2 * PI / SIDES, s = sinf(a), k = cosf(a), half = .62f, y = 2.75f;
        V m = {w * 1.0f * s, 0, d * 1.0f * k}, u = {k, 0, -s};
        Color cloth = badges[i % FIRES];
        V p[7];
        for (int j = 0; j < 7; j++) {
            float b = PI * j / 6;
            p[j] = (V){m.x - u.x * half * cosf(b), y + 1.25f + half * sinf(b), m.z - u.z * half * cosf(b)};
        }
        quad((V){p[0].x, y, p[0].z}, (V){p[6].x, y, p[6].z}, p[6], p[0], shade(OLDDARK, .9f));
        for (int j = 0; j < 6; j++) {
            tri((V){m.x, y + 1.25f, m.z}, p[j], p[j + 1], shade(OLDDARK, .9f));
            limb(p[j], p[j + 1], .075f, .075f, 4, OLDGOLD);
        }
        for (int e = 0; e < 2; e++)
            limb((V){p[6 * e].x, y, p[6 * e].z}, p[6 * e], .075f, .075f, 4, OLDGOLD);
        limb((V){p[0].x * .98f - u.x * .12f, y, p[0].z * .98f - u.z * .12f}, (V){p[6].x * .98f + u.x * .12f, y, p[6].z * .98f + u.z * .12f}, .12f, .12f, 4, shade(OLDSTONE, 1.1f));
        taper(m.x * .97f, y + .1f, m.z * .97f, .13f, .2f, .34f, 7, OLDGOLD);
        int first = nv;
        taper(m.x * .97f, y + .44f, m.z * .97f, .13f, .01f, .5f, 6, cloth);
        taper(m.x * .97f, y + .44f, m.z * .97f, .07f, .01f, .3f, 5, MORNINGLIT);
        aglow(first);
        if (i % 2) // A long cloth below every other one
            for (int j = 0; j < 2; j++) {
                float x0 = (j - 1) * .42f, x1 = j * .42f;
                quad((V){m.x * .985f + u.x * x0, 2.05f, m.z * .985f + u.z * x0}, (V){m.x * .985f + u.x * x1, 2.05f, m.z * .985f + u.z * x1},
                     (V){m.x * .985f + u.x * x1, j ? .75f : .5f, m.z * .985f + u.z * x1}, (V){m.x * .985f + u.x * x0, j ? .5f : .75f, m.z * .985f + u.z * x0}, shade(cloth, j ? .52f : .46f));
            }
    }
    for (int i = 0; i < 24; i++) { // The old sun, round the foot of the table
        float a = i * PI / 12, b = a + PI / 24, r = i % 2 ? 4.3f : 5.1f;
        V o = {tableHeart.x, .026f, tableHeart.z}, tip = {o.x + r * sinf(a), .026f, o.z + r * cosf(a)};
        tri((V){o.x + 3.5f * sinf(a - (b - a)), .026f, o.z + 3.5f * cosf(a - (b - a))}, (V){o.x + 3.5f * sinf(b), .026f, o.z + 3.5f * cosf(b)}, tip, i % 2 ? 0xa8794a : 0xd0a052);
    }
    band((V){tableHeart.x, .0f, tableHeart.z}, 3.5f, .035f, 24, OLDGOLD, 0xb98a40);
    int stars = nv;
    for (int i = 0; i < 48; i++) {
        float a = i * 2.4f, u = .15f + .75f * speck(i + 70), r = .05f + .06f * speck(i);
        V m = {w * .97f * (1 - u) * sinf(a), high + 2.5f * u - .08f, 1 * u + d * .97f * (1 - u) * cosf(a)};
        quad((V){m.x - r, m.y, m.z}, (V){m.x, m.y, m.z + r}, (V){m.x + r, m.y, m.z}, (V){m.x, m.y, m.z - r}, 0xe8c878);
    }
    aglow(stars);
    for (int i = 0; i < SIDES; i++) { // Ribs, like the inside of an umbrella
        float a = (i - .5f) * 2 * PI / SIDES, b = (i + .5f) * 2 * PI / SIDES;
        V p = {w * sinf(a), high, d * cosf(a)}, q = {w * sinf(b), high, d * cosf(b)}, top = {0, high + 2.6f, 1};
        tri(p, q, top, shade(0x4d4468, .8f + .2f * (i % 2)));
        limb(p, top, .12f, .08f, 5, TABLEWOOD);
    }
    // The table. Somebody has polished it for three hundred years by leaning on it.
    float x = tableHeart.x, z = tableHeart.z;
    taper(x, 0, z, 1.1f, .7f, .34f, 12, OLDDARK);
    taper(x, .3f, z, .62f, .56f, .42f, 12, TABLEWOOD);
    taper(x, .7f, z, 2.8f, 3, .06f, 24, shade(TABLEWOOD, .7f));
    taper(x, .76f, z, 3, 2.96f, .08f, 24, TABLEWOOD);
    taper(x, .842f, z, 2.62f, 2.62f, .004f, 24, TABLELIT);
    taper(x, .848f, z, 1.1f, 1.1f, .004f, 20, TABLEWOOD);
    band((V){x, .85f, z}, 1.1f, .02f, 20, OLDGOLD, 0xb98a40);
    int first = nv;
    for (int i = 0; i < 6; i++) {
        V m = placeAt(i, 2.3f, NULL);
        taper(m.x, .848f, m.z, i == 5 ? .16f : .3f, i == 5 ? .16f : .3f, .012f, 12, OLDDARK);
        taper(m.x, .86f, m.z, i == 5 ? .11f : .23f, i == 5 ? .11f : .23f, .008f, 10, i == 5 ? MORNING : shade(badges[i], .84f));
    }
    aglow(first);
    skyDoor(ROUND_OUT, false);
    skyDoor(STORE_STAIRS, false);
}
static void chairFor(int who, V at, float face) {
    Stand q = {at, sinf(face), cosf(face), 1, 1};
    static const Color wood[] = {0x5f8fae, 0xc9a070, 0xa6e6cc, 0x8a72a8, 0x4a4858};
    Color c = wood[who], dark = shade(c, .72f);
    if (who == HAMMER_SEAT) { // An iron stool, still warm
        part(&q, (V){0, 0, 0}, (V){0, .4f, 0}, .24f, .1f, 8, dark);
        part(&q, (V){0, .4f, 0}, (V){0, .48f, 0}, .36f, .36f, 10, c);
        int first = nv;
        part(&q, (V){0, .47f, 0}, (V){0, .487f, 0}, .27f, .27f, 10, 0xff9a5c);
        aglow(first);
        return;
    }
    part(&q, (V){0, .4f, 0}, (V){0, .48f, 0}, .36f, .36f, who == GLASS_SEAT ? 6 : 8, c);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.24f * k, 0, .22f}, (V){.22f * k, .42f, .2f}, .045f, .045f, 5, dark);
        part(&q, (V){.24f * k, 0, -.24f}, (V){.25f * k, 1.16f, -.36f}, .05f, .04f, 5, dark);
    }
    for (int i = 0; i < 3; i++)
        part(&q, (V){-.25f, .66f + .2f * i, -.3f - .02f * i}, (V){.25f, .66f + .2f * i, -.3f - .02f * i}, .05f, .05f, 5, c);
    if (who == LAMP_SEAT) // A cushion
        part(&q, (V){0, .48f, 0}, (V){0, .56f, 0}, .32f, .26f, 9, 0xf0b8c8);
    if (who == WING_SEAT)
        for (int i = 0; i < 4; i++) // Mended with rope, by a rope maker
            part(&q, (V){.25f, .56f + .14f * i, -.3f}, (V){-.25f, .62f + .14f * i, -.34f}, .025f, .025f, 4, 0xf2e6cc);
}
static void flag(int who, V at, float face) { // Whose it is, on the back
    Stand q = {at, sinf(face), cosf(face), 1, 1};
    int first = nv;
    float y = who == HAMMER_SEAT ? .3f : 1.2f, z = who == HAMMER_SEAT ? -.34f : -.4f;
    part(&q, (V){0, y, z}, (V){0, y, z - .05f}, .15f, .15f, 9, badges[who]);
    aglow(first);
}
static void smallChair(V at, float face, bool coat) {
    Stand q = {at, sinf(face), cosf(face), .86f, 1};
    Color wood = 0xd39a5e;
    part(&q, (V){-.26f, .36f, 0}, (V){.26f, .36f, 0}, .06f, .06f, 5, wood);
    part(&q, (V){0, .36f, 0}, (V){0, .42f, 0}, .32f, .32f, 8, wood);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.22f * k, 0, .2f}, (V){.22f * k, .38f, .18f}, .035f, .035f, 5, shade(wood, .8f));
        part(&q, (V){.22f * k, 0, -.22f}, (V){.22f * k, .96f, -.3f}, .035f, .03f, 5, shade(wood, .8f));
    }
    for (int i = 0; i < 2; i++)
        part(&q, (V){-.22f, .62f + .22f * i, -.28f}, (V){.22f, .62f + .22f * i, -.28f}, .05f, .05f, 5, wood);
    if (coat) { // Folded over the back, where he left it
        part(&q, (V){-.2f, .84f, -.31f}, (V){.2f, .84f, -.31f}, .1f, .1f, 6, 0x5f6fa0);
        for (int i = 0; i < 4; i++) {
            float x = .095f * (i - 1.5f);
            part(&q, (V){x, .86f, -.26f}, (V){x, .55f, -.18f}, .085f, .075f, 6, i % 2 ? 0x687db6 : 0x6275a6);
        }
        part(&q, (V){-.18f, .54f, -.13f}, (V){.18f, .54f, -.13f}, .028f, .028f, 5, 0xffcf77);
    }
}
static float rising(float t) {
    t = clamp(t, 0, 1);
    return t * t * (3 - 2 * t);
}
// Old sunshine, in the shape of somebody who has been sitting still too long.
static void hollowKing(const Game *g, V at, float face, float t) {
    unsigned k = g->p.table;
    float breath = .02f * sinf(t * 1.3f), up = k & ANSWERED << 2 ? 1 : k & ANSWERED << 1 ? .66f : k & ANSWERED ? .33f : 0;
    bool going = k & KING_UP;
    float leave = going ? clamp(g->speaking / 260.f, 0, 1) : 0; // Up, and then only sunshine
    float rise = rising(leave * 3), step = rising((leave - .16f) * 2.4f);
    float glint = rising((leave - .7f) / .3f);
    at.x -= .83f * step;
    at.z -= .18f * rise + .18f * step;
    Stand q = {{at.x, .12f + .5f * rise + .82f * glint, at.z}, sinf(face), cosf(face), 1.12f * (1 - glint), 1};
    Color light = blend(0xffd070, 0xfff0b8, up), pale = blend(0xffe49a, 0xfffdf0, up);
    float bow = .22f * (1 - up);
    int first = nv;
    part(&q, (V){0, .3f, 0}, (V){0, .86f + breath, .02f}, .3f, .27f, 9, light);
    part(&q, (V){0, .84f + breath, .02f}, (V){0, 1.04f + breath, .04f + bow * .3f}, .29f, .12f, 9, light);
    // His lap and a blanket of evening. Keep the hem on the floor
    // until he's standing.
    V knee = {0, .36f - .46f * rise, .52f * (1 - rise)};
    part(&q, (V){0, .4f, .1f * (1 - rise)}, knee, .26f, .2f + .13f * rise, 8, light);
    part(&q, knee, (V){0, -.08f - .45f * rise, .6f * (1 - rise)}, .22f + .11f * rise, .3f + .12f * rise, 8, shade(light, .86f));
    V head = {0, 1.2f + breath - bow * .3f, .06f + bow};
    part(&q, (V){0, head.y - .16f, head.z - .03f}, (V){0, head.y + .06f, head.z}, .13f, .18f, 9, pale);
    part(&q, (V){0, head.y + .06f, head.z}, (V){0, head.y + .2f, head.z - .02f}, .18f, .09f, 9, pale);
    part(&q, (V){0, head.y - .12f, head.z + .1f}, (V){0, head.y - .34f, head.z + .12f}, .12f, .03f, 6, MORNINGLIT); // A beard
    for (int s = -1; s <= 1; s += 2) {
        part(&q, (V){.28f * s, .9f + breath, .04f}, (V){.3f * s, .62f, .22f}, .1f, .08f, 6, light);
        part(&q, (V){.3f * s, .62f, .22f}, (V){.07f * s, .54f, .46f}, .08f, .06f, 6, pale);
    }
    aglow(first);
    for (int s = -1; s <= 1; s += 2) { // Tired eyes, kind ones
        part(&q, (V){.03f * s, head.y + .02f, head.z + .17f}, (V){.1f * s, head.y + (up > .5f ? .03f : 0), head.z + .155f}, .014f, .012f, 4, 0x8a5a3a);
        part(&q, (V){.03f * s, head.y + .08f, head.z + .165f}, (V){.11f * s, head.y + .07f - .02f * (1 - up), head.z + .15f}, .012f, .01f, 4, MORNINGLIT);
    }
    motes((V){at.x, .3f, at.z}, .8f + leave, 2.2f, 14 + (int)(26 * leave), t);
}
void roundScene(const Game *g) {
    float t = g->poseTime * DT, face;
    unsigned k = g->p.table;
    bool everybody = (k & ALL_GUESTS) == ALL_GUESTS, gone = k & DAWN_CAME;
    for (int i = 0; i < FIRES; i++) {
        if (!everybody) { // Whoever is here so far is having a look round
            if (k & (unsigned)MET_GUEST << i) {
                V at = placeAt(i, 6.6f, &face);
                guest(g, i, at, face, 4, false);
                V by = placeAt(i, 5.6f, NULL);
                chairFor(i, by, face);
            }
            continue;
        }
        int who = k & TABLE_SET ? i : g->seating.at[i];
        V at = placeAt(i, 3.5f, &face);
        chairFor(who, at, face);
        flag(who, at, face);
        if (!gone)
            guest(g, who, at, face, 0, true);
        if (!(k & TABLE_SET))
            glowPool(ROUND_ROOM, at.x * 1.1f, at.z + (at.z - 1) * .1f, 1.1f, who == i ? 150 : 40, badges[who]);
    }
    V last = placeAt(5, 3.3f, &face);
    if (k & SIXTH_SET) {
        smallChair(last, face, k & KING_UP);
        if (!(k & KING_UP)) {
            hollowKing(g, last, face, t);
            glowPool(ROUND_ROOM, last.x, last.z, 3.4f + .1f * sinf(t * 1.3f), 190, MORNING);
        } else {
            glowPool(ROUND_ROOM, last.x, last.z, 1.8f, 120, MORNING);
            if (g->page == TALK && g->dialog == SIXTH_PLACE && g->kingRising && g->speaking < 260)
                hollowKing(g, last, face, t);
            motes((V){last.x, .5f, last.z}, .6f, 5, 10, t);
        }
    } else if (everybody)
        glowPool(ROUND_ROOM, last.x, last.z - .6f, 1.2f, 90 + (int)(40 * sinf(t * 2)), MORNING);
    if (atTable(&g->p)) {
        figure(g, clerk, (V){-7, 0, -5}, .6f, 6, CLERK_POSE);
        figure(g, baker, (V){7, 0, -5}, -.6f, 6, BAKER_POSE);
        // A plate for the table. Some of them are gone already.
        taper(1.3f, .85f, 1.6f, .4f, .44f, .04f, 10, 0xf2e6cc);
        for (int i = 0; i < 5; i++)
            taper(1.3f + .22f * sinf(i * 1.3f), .89f, 1.6f + .22f * cosf(i * 1.3f), .11f, .04f, .1f, 6, i ? 0xd99a52 : 0x5f4238);
    }
    if (everybody) { // Tea, and the forty-one letters
        for (int i = 0; i < FIRES; i++) {
            V c = placeAt(i, 1.75f, NULL);
            taper(c.x, .85f, c.z, .06f, .085f, .13f, 7, badges[i]);
        }
        if (k & KING_WOKE)
            for (int i = 0; i < 9; i++)
                box3(-1.1f + .02f * (i % 3), .85f + .03f * i, 1.1f, .17f, .014f, .12f, i % 2 ? 0xf2e6cc : 0xe0d0b0);
    }
    int first = nv;
    for (int i = 0; i < 6; i++) { // Little lamps round the wall
        float a = (i + .5f) * PI / 3, x = 9.1f * sinf(a), z = 10 * cosf(a);
        taper(x, 2.8f, z, .1f, .14f, .24f, 6, 0xffd98a);
    }
    aglow(first);
    lampPool(ROUND_ROOM, 0, 1, 7.6f, k & KING_WOKE ? 200 : 150);
    lampPool(ROUND_ROOM, 0, -8.4f, 3, 100);
    lampPool(ROUND_ROOM, 0, 8.6f, 3, 100);
    if (gone) // It has never once been this shape of light in here before
        for (int i = 0; i < 4; i++)
            glowPool(ROUND_ROOM, -3 + 2 * i, -6 + 3.4f * i, 1.7f, 120, MORNING);
}

static void bigWheel(float x, float z, Color c, float turn) {
    limb((V){x, 0, z + .2f}, (V){x, 1.4f, z + .2f}, .22f, .16f, 8, OLDDARK);
    enum { N = 14 };
    for (int i = 0; i < N; i++) {
        float a = turn + i * 2 * PI / N, b = a + 2 * PI / N;
        limb((V){x + .82f * cosf(a), 1.4f + .82f * sinf(a), z - .06f}, (V){x + .82f * cosf(b), 1.4f + .82f * sinf(b), z - .06f}, .085f, .085f, 6, i % 2 ? c : shade(c, .86f));
        if (i % 2 == 0)
            limb((V){x, 1.4f, z - .06f}, (V){x + .8f * cosf(a), 1.4f + .8f * sinf(a), z - .06f}, .045f, .04f, 5, OLDGOLD);
    }
    limb((V){x, 1.4f, z + .2f}, (V){x, 1.4f, z - .2f}, .16f, .13f, 8, OLDGOLD);
}
void sunStore(void) {
    float w = places[SUN_STORE].width, d = places[SUN_STORE].depth;
    box3(0, -.4f, 0, w, .37f, d, OLDDARK);
    flagstones(w, d, 1.8f, 0x7a7090, 321, 99, 99);
    static const Lining brick = {0x7a5a64, 0x5a4458, 0x9a7a72, OLDGOLD};
    float high = 5;
    barrelVault(w, d, high - .1f, 3, 4, 0x5a4458, 0x9a7a72, false);
    for (int k = 0; k < 4; k++) {
        Face f = inside(k, w, d);
        linedWall(&f, k < 2 ? d : w, high, k < 2 ? 4 : 3, k == SOUTH_WALL ? 2 : 0, &brick);
        // Two fat pipes all the way round, and a dial wherever somebody could reach
        for (int p = 0; p < 2; p++)
            for (int s = 0; s < 2; s++)
                limb(upon(&f, (s - 1) * w, 3.9f - .5f * p, .3f), upon(&f, s * w, 3.9f - .5f * p, .3f), .15f, .15f, 6, p ? 0xb76a3d : OLDGOLD);
        for (int i = 0; i < 3; i++) {
            float u = -w + 2 * w * (i + .5f) / 3;
            if (k == SOUTH_WALL && i == 1) {
                doorway(&f, 0, 1.2f, 2.5f, 0x9a7a72, TABLEWOOD, OLDGOLD);
                continue;
            }
            limb(upon(&f, u, 3.4f, .3f), upon(&f, u, 2.9f, .24f), .07f, .07f, 5, OLDGOLD);
            limb(upon(&f, u, 2.6f, .06f), upon(&f, u, 2.6f, .22f), .4f, .36f, 10, OLDGOLD);
            limb(upon(&f, u, 2.6f, .22f), upon(&f, u, 2.6f, .24f), .3f, .3f, 10, 0xfff0d8);
            limb(upon(&f, u, 2.6f, .27f), upon(&f, u + .24f * sinf(i * 2 + k), 2.6f + .24f * cosf(i * 2 + k), .27f), .025f, .01f, 4, 0xc4574a);
            for (int s = -1; s <= 1; s += 2) { // Odds and ends of mornings, in jars
                float at = u + 1.9f * s;
                plate(&f, at, 2.2f, .34f, .75f, .08f, TABLEWOOD);
                for (int j = 0; j < 4; j++) {
                    V m = upon(&f, at - .54f + .36f * j, 0, .18f);
                    float h = .2f + .14f * speck(j + 5 * i + k * 17);
                    int first = nv;
                    taper(m.x, 2.28f, m.z, .11f, .11f, h, 6, j % 3 ? MORNING : MORNINGLIT);
                    aglow(first);
                    taper(m.x, 2.28f + h, m.z, .12f, .09f, .07f, 6, 0xb76a3d);
                }
            }
        }
    }
    for (int i = 0; i < FIRES; i++) {
        float x = sunTanks[i].x, z = sunTanks[i].z;
        taper(x, 0, z, 1.9f, 1.8f, .5f, 14, OLDDARK);
        band((V){x, .5f, z}, 1.74f, .1f, 14, OLDGOLD, 0xb98a40);
        band((V){x, 3.9f, z}, 1.6f, .1f, 14, OLDGOLD, 0xb98a40);
        taper(x, 3.9f, z, 1.6f, .5f, .8f, 12, 0xb76a3d);
        limb((V){x, 4.6f, z}, (V){x, 7, z}, .3f, .3f, 8, OLDGOLD);
        for (int k = 0; k < 6; k++) {
            float a = k * PI / 3 + .3f;
            limb((V){x + 1.68f * sinf(a), .5f, z + 1.68f * cosf(a)}, (V){x + 1.62f * sinf(a), 3.9f, z + 1.62f * cosf(a)}, .06f, .06f, 5, 0xb76a3d);
        }
        taper(x * .84f, .52f, z - (z > 8 ? 1.7f : 0), .01f, .01f, .01f, 3, OLDGOLD);
        // Pipes along the floor, all running to the two wheels
        limb((V){x * .86f, .12f, z * .86f}, (V){x > 0 ? 3.4f : x < 0 ? -3.4f : 0, .12f, 2.4f}, .13f, .13f, 6, OLDGOLD);
        int first = nv;
        V face = {x - (x > 0 ? 1.76f : x < 0 ? -1.76f : 0), .9f, z - (x ? 0 : 1.76f)};
        limb(face, (V){face.x - (x > 0 ? .06f : x < 0 ? -.06f : 0), .9f, face.z - (x ? 0 : .06f)}, .26f, .26f, 10, badges[i]);
        aglow(first);
    }
    limb((V){-3.4f, .12f, 2.4f}, (V){3.4f, .12f, 2.4f}, .15f, .15f, 6, OLDGOLD);
    skyDoor(STORE_UP, false);
}
void storeScene(const Game *g) {
    float t = g->poseTime * DT, u = g->dawnTurn / (float)DAWN_TICKS;
    unsigned k = g->p.table;
    float level = !(k & DAWN_CAME) ? 1 : (k & SHARED_DAWN ? .5f : .04f) + (k & SHARED_DAWN ? .5f : .96f) * u;
    for (int i = 0; i < FIRES; i++) {
        float x = sunTanks[i].x, z = sunTanks[i].z, top = .5f + 3.3f * level;
        if (!inView(x, z, 3))
            continue;
        int first = nv;
        taper(x, .5f, z, 1.5f, 1.5f, top - .5f, 14, blend(0xffd872, 0xfff2b8, .5f + .5f * sinf(t * .7f + i)));
        taper(x, top, z, 1.5f, 1.44f, .04f, 14, MORNINGLIT);
        for (int j = 0; j < 7 && level > .1f; j++) { // Bubbles. It's fizzy, for some reason
            float v = fmodf(speck(j + 9 * i) + t * .11f, 1), a = j * 2.1f + i;
            taper(x + 1.54f * sinf(a), .6f + (top - .8f) * v, z + 1.54f * cosf(a), .05f, .03f, .09f, 5, MORNINGLIT);
        }
        aglow(first);
        glowPool(SUN_STORE, x, z, 2 + 2.2f * level, 60 + (int)(120 * level), MORNING);
        if ((k & RETURNED_HOURS) && i == 2 && !g->dawnTurn) { // One goldfish. Best house in Avarra.
            first = nv;
            taper(x, .54f, z, 1.52f, 1.52f, 1.6f, 14, 0x6fb4d8);
            aglow(first);
            float a = t * .5f;
            V f = {x + 1.56f * sinf(PI + .5f * sinf(a)), 1.3f + .16f * sinf(t), z + 1.56f * cosf(PI + .5f * sinf(a))};
            float way = cosf(a) > 0 ? -1 : 1;
            limb((V){f.x + .16f * way, f.y, f.z}, (V){f.x - .16f * way, f.y, f.z}, .05f, .11f, 7, 0xff8f3a);
            tri((V){f.x + .12f * way, f.y, f.z}, (V){f.x + .34f * way, f.y + .13f, f.z}, (V){f.x + .34f * way, f.y - .13f, f.z}, 0xffb45c);
            tri((V){f.x + .12f * way, f.y, f.z}, (V){f.x + .34f * way, f.y - .13f, f.z}, (V){f.x + .34f * way, f.y + .13f, f.z}, 0xffb45c);
        }
    }
    float turn = 6 * (1 - u) * (g->dawnTurn > 0);
    bigWheel(-3.4f, 1.9f, 0xffc64a, k & SHARED_DAWN ? turn : 0);
    bigWheel(3.4f, 1.9f, 0x9fd8f0, k & RETURNED_HOURS ? turn : 0);
    if ((k & DAWN_CAME) && !g->dawnTurn) { // Six handprints, and somebody's hat
        float x = k & SHARED_DAWN ? 3.4f : -3.4f;
        taper(x + .5f, 2.02f, 1.8f, .3f, .3f, .04f, 9, 0x7a4a5a);
        taper(x + .5f, 2.06f, 1.8f, .18f, .15f, .2f, 9, 0x9a5a6a);
    }
    if (g->dawnTurn) { // Out it all goes
        int first = nv;
        for (int i = 0; i < 40; i++) {
            float v = fmodf(speck(i) + t * .8f, 1), a = i * 2.4f + v * 3, r = 7 * (1 - v) + .4f;
            taper(r * sinf(a), .4f + 7 * v, 3 + r * cosf(a), .08f, .02f, .22f, 5, i % 2 ? MORNING : MORNINGLIT);
        }
        aglow(first);
    }
    lampPool(SUN_STORE, 0, -9.6f, 3.6f, 130);
    lampPool(SUN_STORE, 0, 0, 5, 150);
}

// The winter. It's a room full of one bad week, a very long time ago.
void badWinterRoom(void) {
    float w = places[BAD_WINTER].width, d = places[BAD_WINTER].depth;
    box3(0, -.4f, 0, w, .37f, d, SNOWDEEP);
    for (int i = 0; i < 15; i++)
        for (int j = 0; j < 19; j++) {
            V p[4];
            for (int c = 0; c < 4; c++) {
                int a = i + (c == 1 || c == 2), b = j + (c > 1);
                p[c] = (V){-w + 2 * w * a / 15, -.02f + .02f * speck(a * 31 + b), -d + 2 * d * b / 19};
            }
            quad(p[0], p[1], p[2], p[3], shade(p[0].z < WINTER_LINE - 1 ? 0x9a93ac : SNOWSHADE, .97f + .05f * speck(i * 19 + j)));
        }
    // Under all that it was only ever a room.
    static const Lining frozen = {0x9db6da, 0x7f9ac6, 0xc8dcf2, 0xe4f0fc};
    static const Glazing ice = {0xc8dcf2, 0xf4fbff, 0x7fb0e0, 0x9db6da, true};
    float high = 5.6f;
    barrelVault(w, d, high - .1f, 3.2f, 6, 0x6c86b4, 0xb4cbe8, false);
    for (int k = 0; k < 4; k++) {
        Face f = inside(k, w, d);
        bool side = k < 2;
        int bays = side ? 6 : 5;
        float half = side ? d : w;
        linedWall(&f, half, high, bays, k == SOUTH_WALL ? 1 << 2 : 0, &frozen);
        for (int i = 0; i < bays; i++) {
            float u = -half + 2 * half * (i + .5f) / bays;
            if (k == SOUTH_WALL && i == 2) {
                doorway(&f, 0, 1.2f, 2.6f, 0xc8dcf2, 0x6f8fc0, 0xf4fbff);
                continue;
            }
            if (i % 2 == 0)
                window(&f, u, 2.6f, .8f, 1.4f, true, &ice);
            else
                painting(&f, u, 2.7f, .8f, 1.3f, i + 3 * k, 0xe4f0fc); // Snowed over, nearly
            for (int j = 0; j < 7; j++) { // Icicles along the whole cornice
                float at = u - 2.6f + .85f * j;
                limb(upon(&f, at, high - .44f, .34f), upon(&f, at, high - .8f - .9f * speck(j * 5 + i * 11 + k * 29), .3f), .1f, .005f, 4, j % 2 ? 0xdff2ff : 0xbfdcf6);
            }
            // Snow blown up against the skirting
            V a = upon(&f, u - half / bays, 0, 1.1f), b = upon(&f, u + half / bays, 0, 1.1f), p = upon(&f, u + half / bays, .5f + .3f * speck(i + 1 + 9 * k), .1f), q = upon(&f, u - half / bays, .5f + .3f * speck(i + 9 * k), .1f);
            quad(a, b, p, q, i % 2 ? SNOWLIT : 0xe6f0fc);
        }
    }
    for (int i = 0; i < winterWallCount; i++) { // Drifts, frozen hard
        const CryptWall *r = winterWalls + i;
        bool post = r->wide == r->deep;
        box3(r->x, -.05f, r->z, r->wide, post ? 2.6f : 1.3f, r->deep, 0x86a4cc);
        box3(r->x, post ? 2.55f : 1.25f, r->z, r->wide + .1f, .28f, r->deep + .1f, SNOWLIT);
        for (int k = 0; k < 5; k++) {
            float x = r->x - r->wide + 2 * r->wide * (k + .5f) / 5;
            taper(x, 0, r->z - r->deep - .02f, .34f + .1f * speck(k + i), .1f, .4f + .3f * speck(k + 9 * i), 6, SNOWLIT);
            limb((V){x, post ? 2.6f : 1.3f, r->z - r->deep - .06f}, (V){x, (post ? 2.1f : .9f) - .2f * speck(i + k), r->z - r->deep - .06f}, .07f, .01f, 5, ICECOLD);
        }
    }
    for (int i = 0; i < 26; i++) { // Icicles, and heaps along the walls
        float side = i % 2 ? 1 : -1, z = -10 + 28 * speck(i);
        taper(side * (w - .5f - speck(i + 5)), -.05f, z, 1 + .5f * speck(i + 3), .2f, .5f + .7f * speck(i + 8), 7, i % 3 ? SNOWLIT : SNOWSHADE);
    }
    for (int i = 0; i < STOVES; i++) { // Cold iron
        float x = stoves[i].x, z = stoves[i].z;
        taper(x, 0, z, .56f, .5f, .14f, 9, shade(IRONBLACK, .8f));
        taper(x, .14f, z, .46f, .5f, .9f, 9, IRONBLACK);
        taper(x, 1.04f, z, .56f, .34f, .16f, 9, shade(IRONBLACK, 1.3f));
        limb((V){x, 1.2f, z}, (V){x, 7.4f, z}, .14f, .14f, 7, IRONBLACK);
    }
    box3(5.8f, 0, -16.2f, .34f, .5f, .34f, TABLEWOOD);
    taper(4.2f, 0, -17.2f, .5f, .5f, .3f, 9, 0xc4574a); // A heap of blankets
    taper(4.2f, .3f, -17.2f, .46f, .3f, .2f, 9, 0xf2d06a);
    for (int k = -1; k <= 1; k += 2) // One sledge
        limb((V){-14.6f, .1f, -3.4f + .3f * k}, (V){-13.4f, .16f, -3.4f + .3f * k}, .04f, .04f, 5, 0xc4574a);
    box3(-14.1f, .24f, -3.4f, .6f, .05f, .4f, TABLEWOOD);
    box3(-14.2f, .29f, -3.4f, .3f, .26f, .28f, 0x8a72a8);
    skyDoor(WINTER_OUT, false);
    int first = nv;
    for (int i = 0; i < 2; i++)
        box3(0, .034f, WINTER_LINE - .9f - .16f * i, w - .1f, .02f, .05f, i ? 0xffe3a3 : 0xffc64a);
    aglow(first);
}
void badWinterScene(const Game *g) {
    float t = g->poseTime * DT;
    bool spring = g->p.table & BEAT_WINTER;
    int first = nv;
    taper(5.8f, .5f, -16.2f, .15f, .19f, .34f, 8, 0xffe6a0);
    aglow(first);
    taper(5.8f, .84f, -16.2f, .24f, .03f, .2f, 8, OLDGOLD);
    lampPool(BAD_WINTER, 5.4f, -15.6f, 4.2f, 165);
    for (int i = 0; i < STOVES; i++) {
        float x = stoves[i].x, z = stoves[i].z, s = x > 0 ? -1 : 1;
        if (!inView(x, z, 3))
            continue;
        bool lit = spring || (g->stovesLit >> i & 1);
        first = nv;
        box3(x + .47f * s, .36f, z, .03f, .3f, .2f, lit ? 0xffa040 : 0x5a5a70);
        if (lit) {
            taper(x + .5f * s, .4f, z, .07f, .02f, .24f + .05f * sinf(t * 9 + i), 5, 0xffe08a);
            aglow(first);
            glowPool(BAD_WINTER, x, z, 3.4f + .1f * sinf(t * 5 + i), 170, 0xffb45c);
            for (int k = 0; k < 6; k++) { // It has started to melt
                float a = k * 1.05f + i, r = 1.3f + .5f * speck(k + i);
                taper(x + r * sinf(a), .025f, z + r * cosf(a), spring ? .5f : .34f, .24f, .012f, 7, spring ? SPRINGGREEN : 0x9ccbe8);
            }
        }
    }
    int flakes = (int)(46 * g->winterCold); // Going sideways, mostly
    first = nv;
    for (int i = 0; i < flakes; i++) {
        float v = fmodf(speck(i) + t * (.16f + .1f * speck(i + 60)), 1);
        float x = g->p.x - 9 + fmodf(18 * speck(i + 20) + t * 1.6f, 18), z = g->p.z - 4 + 16 * speck(i + 40);
        if (z > WINTER_LINE - .8f)
            taper(x, 5.4f * (1 - v), z, .035f, .035f, .05f, 4, SNOWLIT);
    }
    aglow(first);
    if (spring && inView(0, 14.6f, 6)) {
        for (int i = 0; i < 9; i++) { // Grass first
            float a = i * 2.4f, r = .85f * sqrtf(i);
            taper(r * sinf(a), .012f + .002f * i, 14.6f + r * cosf(a), 1.05f, .9f, .014f, 9, i % 2 ? SPRINGGREEN : 0x92c47e);
        }
        for (int i = 0; i < 24; i++) {
            float a = i * 2.4f, r = .55f * sqrtf(i), x = r * sinf(a), z = 14.6f + r * cosf(a), sway = .05f * sinf(t * 1.4f + i), h = .4f + .16f * speck(i);
            limb((V){x, 0, z}, (V){x + sway, h, z}, .03f, .022f, 4, 0x4a8a4e);
            limb((V){x + sway, h, z}, (V){x + sway + .09f, h - .05f, z}, .02f, .02f, 4, 0x4a8a4e);
            taper(x + sway + .09f, h - .24f, z, .1f, .04f, .19f, 6, 0xffffff);
        }
        glowPool(BAD_WINTER, 0, 14.4f, 3.4f, 130, 0xd8f4c0);
        if (!(g->p.table & LAST_ICICLE)) {
            first = nv;
            limb((V){0, .9f + .05f * sinf(t * 2), 14.2f}, (V){0, .4f + .05f * sinf(t * 2), 14.2f}, .09f, .01f, 6, 0xbfeaff);
            aglow(first);
        }
    }
}
static void snowling(const Enemy *e, V pos, float t) { // Somebody rolled it, and then went in for tea
    float gone = fadingOut(e), w = windUp(e), hop = fabsf(sinf(e->walk));
    Stand q = {{pos.x + (e->stun ? .03f * sinf(t * 28) : 0), pos.y + .16f * hop, pos.z}, sinf(e->yaw), cosf(e->yaw), 1 - .3f * gone, (1 - .85f * gone) * (1 - .14f * w)};
    Color c = e->flash ? 0xffffff : SNOWLIT, dark = e->flash ? 0xffffff : SNOWSHADE;
    part(&q, (V){0, .02f, 0}, (V){0, .36f, 0}, .3f, .42f, 9, dark);
    part(&q, (V){0, .36f, 0}, (V){0, .64f, 0}, .42f, .24f, 9, c);
    part(&q, (V){0, .64f, 0}, (V){0, .84f, .02f}, .22f, .3f, 9, c);
    part(&q, (V){0, .84f, .02f}, (V){0, 1.06f, 0}, .3f, .1f, 9, c);
    part(&q, (V){0, .6f, 0}, (V){0, .7f, 0}, .3f, .29f, 9, 0xc4574a); // One very small scarf
    part(&q, (V){.18f, .64f, .2f}, (V){.26f, .34f, .34f}, .07f, .08f, 5, 0xc4574a);
    part(&q, (V){0, .82f, .28f}, (V){0, .81f, .5f}, .055f, .01f, 5, 0xff9a4a);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.11f * k, .9f, .25f}, (V){.11f * k, .9f, .3f}, .04f, .03f, 5, 0x2c2a44);
        V hand = {(.62f - .12f * w) * k, .7f + .5f * w, .1f + .2f * w}; // Twigs
        part(&q, (V){.36f * k, .5f, 0}, hand, .03f, .025f, 4, 0x7a5a48);
        part(&q, hand, (V){hand.x + .1f * k, hand.y + .12f, hand.z}, .02f, .01f, 3, 0x7a5a48);
    }
    if (w > 0) // It has found a snowball
        part(&q, (V){0, 1.16f + .3f * w, .12f}, (V){0, 1.4f + .3f * w, .12f}, .16f, .15f, 7, SNOWLIT);
}
static void flurry(const Enemy *e, V pos, float t) { // A small bit of weather with opinions
    float gone = fadingOut(e), w = windUp(e), spin = t * 3 + 2 * PI * w * w;
    Stand q = {{pos.x, pos.y + .24f + .1f * sinf(t * 2 + pos.x), pos.z}, sinf(e->yaw), cosf(e->yaw), 1 + .5f * gone, 1};
    Color c = e->flash ? 0xffffff : 0xdff2ff, dark = e->flash ? 0xffffff : ICECOLD;
    for (int i = 0; i < 5 && gone < .9f; i++) {
        float r = (.16f + .1f * i) * (1 - gone), y = .2f + .27f * i, a = spin - .6f * i;
        V m = {.08f * sinf(a), y, .08f * cosf(a)};
        part(&q, m, (V){m.x, y + .19f, m.z}, r, r * 1.16f, 8, i % 2 ? c : dark);
    }
    int first = nv;
    for (int i = 0; i < 9; i++) {
        float a = spin * .8f + i * .7f, r = .6f + .25f * w + .5f * gone;
        V f = {r * sinf(a), .3f + .15f * i, r * cosf(a)};
        part(&q, f, (V){f.x, f.y + .06f, f.z}, .04f, .03f, 4, e->wind ? 0xffffff : SNOWLIT);
    }
    aglow(first);
    if (gone < .5f)
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.14f * k, 1.12f, .5f}, (V){.14f * k, 1.24f + .05f * w, .52f}, .05f, .045f, 5, 0x2f4a7a);
}
static void badWinter(const Enemy *e, V pos, float t, float coldLeft) {
    float gone = fadingOut(e), w = windUp(e), step = sinf(e->walk), size = (.62f + .38f * coldLeft) * (1 - .8f * gone);
    bool rest = e->stun || e->state == RECOVER, cast = e->wind && e->move == BLOTS;
    Stand q = {{pos.x + (e->stun ? .04f * sinf(t * 26) : 0), pos.y + .05f * fabsf(step), pos.z}, sinf(e->yaw), cosf(e->yaw), size, 1};
    Color c = e->flash ? 0xffffff : SNOWLIT, dark = e->flash ? 0xffffff : SNOWSHADE, deep = e->flash ? 0xffffff : SNOWDEEP;
    float sag = rest ? .24f : 0, breath = .04f * sinf(t * 1.5f);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.5f * k, .8f, 0}, (V){.54f * k, .1f, .16f * step * k}, .44f, .4f, 8, deep);
        V sh = {.84f * k, 1.94f - sag + breath, .1f}, el = {1.36f * k, 1.4f + (e->wind && !cast ? 1.1f * w : 0), .3f}, hand = {1.1f * k, .62f + (e->wind && !cast ? 2.3f * w : cast ? 1.3f * w : 0), .8f - .5f * w};
        part(&q, sh, el, .4f, .36f, 8, dark);
        part(&q, el, hand, .36f, .5f, 8, c);
        for (int i = 0; i < 3; i++) // Mittens made of icicle
            part(&q, (V){hand.x + .22f * (i - 1), hand.y - .1f, hand.z + .3f}, (V){hand.x + .24f * (i - 1), hand.y - .42f, hand.z + .5f}, .1f, .01f, 5, ICECOLD);
    }
    part(&q, (V){0, .5f, -.1f}, (V){0, 1.5f - sag, 0}, .8f, 1.04f, 11, dark);
    part(&q, (V){0, 1.5f - sag, 0}, (V){0, 2.3f - sag + breath, .1f}, 1.04f, .7f, 11, c);
    // A coat of snow that has been slept in. Every row hangs over the one below.
    static const float hem[4][3] = {{.62f, 1, .42f}, {1.1f, 1.12f, .44f}, {1.6f, 1.08f, .42f}, {2.06f, .9f, .38f}};
    for (int r = 0; r < 4; r++) {
        int n = 11 - r;
        for (int i = 0; i < n; i++) {
            float a = (i + .5f * (r & 1)) * 2 * PI / n, y = hem[r][0] - sag * (r > 1) + breath * (r > 1), R = hem[r][1], drop = hem[r][2] * (.8f + .4f * speck(i + 13 * r));
            part(&q, (V){.93f * R * sinf(a), y + .2f, .93f * R * cosf(a)}, (V){(R + .07f) * sinf(a), y + .2f - drop, (R + .07f) * cosf(a)}, .3f, .1f, 6, (i + r) % 3 ? c : dark);
        }
    }
    for (int k = -1; k <= 1; k += 2) { // Drifts on both shoulders, with icicles off the back
        part(&q, (V){.74f * k, 2.02f - sag + breath, .04f}, (V){.92f * k, 2.36f - sag + breath, -.02f}, .5f, .2f, 8, c);
        for (int i = 0; i < 4; i++)
            part(&q, (V){(.34f + .2f * i) * k, 2.3f - sag - .12f * i, -.62f + .06f * i}, (V){(.46f + .3f * i) * k, 2.86f - sag - .24f * i, -.98f + .04f * i}, .13f, .01f, 5, i % 2 ? ICECOLD : 0xdff2ff);
    }
    // Everything that blew away that week, and never got found.
    part(&q, (V){-.52f, 1.94f - sag, -.6f}, (V){-.9f, 3 - sag, -.92f}, .045f, .045f, 5, TABLEWOOD);
    V sign[4] = {{-1.3f, 2.72f - sag, -.86f}, {-.42f, 2.98f - sag, -.86f}, {-.34f, 2.7f - sag, -.8f}, {-1.22f, 2.44f - sag, -.8f}};
    quad(in(&q, sign[0].x, sign[0].y, sign[0].z), in(&q, sign[1].x, sign[1].y, sign[1].z), in(&q, sign[2].x, sign[2].y, sign[2].z), in(&q, sign[3].x, sign[3].y, sign[3].z), 0xd2503c);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.5f + .16f * k, 1.5f - sag, -.98f}, (V){.74f + .16f * k, 2.5f - sag, -1.06f}, .04f, .04f, 5, 0xc4574a);
    for (int i = 0; i < 3; i++)
        part(&q, (V){.4f + .07f * i, 1.66f + .3f * i - sag, -1.02f}, (V){.76f + .07f * i, 1.66f + .3f * i - sag, -1.05f}, .04f, .04f, 4, TABLEWOOD);
    // Somebody's scarf. He's rather fond of it.
    part(&q, (V){0, 2.16f - sag + breath, .16f}, (V){0, 2.3f - sag + breath, .24f}, .62f, .56f, 11, 0xd9705a);
    for (int i = 0; i < 3; i++)
        part(&q, (V){.26f + .02f * i, 2.14f - .26f * i - sag, .74f + .05f * i}, (V){.29f + .02f * i + .03f * sinf(t * 2 + i), 1.9f - .26f * i - sag, .79f + .05f * i}, .13f, .13f, 5, i % 2 ? 0xd9705a : 0xf2d06a);
    float hy = 2.42f - sag * 1.5f + breath, hz = .44f + sag * .6f;
    part(&q, (V){0, hy - .28f, hz - .1f}, (V){0, hy + .2f, hz}, .44f, .5f, 10, c);
    part(&q, (V){0, hy + .2f, hz}, (V){0, hy + .52f, hz - .06f}, .5f, .24f, 10, c);
    part(&q, (V){0, hy - .06f, hz + .38f}, (V){0, hy - .1f, hz + .64f}, .24f, .17f, 8, dark);
    for (int i = 0; i < 5; i++) { // It thinks it's a king. Winters often do
        float a = (i - 2) * .52f;
        part(&q, (V){.32f * sinf(a), hy + .42f, hz + .24f * cosf(a) - .06f}, (V){.44f * sinf(a), hy + .86f + (i == 2 ? .2f : 0), hz + .3f * cosf(a) - .1f}, .09f, .01f, 5, e->flash ? 0xffffff : ICECOLD);
    }
    for (int i = 0; i < 7; i++) { // A beard of icicles, combed
        float a = (i - 3) * .3f;
        part(&q, (V){.42f * sinf(a), hy - .12f, hz + .1f + .42f * cosf(a)}, (V){.4f * sinf(a), hy - .62f + .07f * abs(i - 3), hz + .16f + .5f * cosf(a)}, .09f, .008f, 5, i % 2 ? 0xdff2ff : ICECOLD);
    }
    for (int k = -1; k <= 1; k += 2) // Eyebrows. You could ski off them.
        part(&q, (V){.05f * k, hy + .19f + (e->wind ? -.03f : .03f), hz + .5f}, (V){.42f * k, hy + .3f + (e->wind ? .06f : -.03f), hz + .34f}, .1f, .05f, 5, dark);
    if (gone < .6f)
        eyes(&q, .19f, hy + .1f, hz + .44f, rest ? .035f : .07f, e->wind ? 0xffffff : 0x4f8fd8);
    int first = nv;
    for (int i = 0; i < 10; i++) {
        float a = t * .9f + i * .63f, r = 1.5f + .2f * sinf(t + i);
        V f = {r * sinf(a), .3f + .28f * i, r * cosf(a)};
        part(&q, f, (V){f.x, f.y + .07f, f.z}, .05f, .04f, 4, SNOWLIT);
    }
    aglow(first);
    if (cast)
        for (int i = -1; i <= 1; i++)
            part(&q, (V){.5f * i, 3.1f + .2f * w, .5f}, (V){.5f * i, 3.4f + .2f * w, .5f}, .24f * w, .22f * w, 8, 0xdff2ff);
}
void winterBody(const Enemy *e, int kind, V pos, float t, float coldLeft) {
    if (e->fading == 1)
        return;
    if (kind == SNOWLING)
        snowling(e, pos, t);
    else if (kind == FLURRY)
        flurry(e, pos, t);
    else
        badWinter(e, pos, t, coldLeft);
}

// The square, with company. Everybody waits by whatever they liked best.
// Something you left for yourself. A small glass lamp with nobody holding it.
static void littleLight(V at, float t, float size) {
    at.y += .07f * sinf(t * 1.7f);
    taper(at.x, at.y - .13f * size, at.z, .07f * size, .1f * size, .04f * size, 6, 0xd9a03f);
    taper(at.x, at.y - .09f * size, at.z, .09f * size, .11f * size, .2f * size, 6, 0xffe28a);
    taper(at.x, at.y + .11f * size, at.z, .12f * size, .02f * size, .09f * size, 6, 0xd9a03f);
}
void dawnLights(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    if (!p->again)
        return;
    for (int i = 0; i < LIGHTS; i++) {
        const Site *s = sites + DAWN_LIGHT + i;
        bool telling = g->page == TALK && g->dialog == DAWN_LIGHT + i; // It stays until you've heard it out
        if (s->area != p->area || (!telling && !againOpen(p, DAWN_LIGHT + i)) || !inView(s->x, s->z, 1.2f))
            continue;
        V at = {s->x, surface(p->area, s->x, s->z) + 2.75f, s->z};
        littleLight(at, t, 2.4f);
        if (dist(p->x - s->x, p->z - s->z) < 18)
            sparkle(at, t, .9f, 0xffe9a8);
    }
    const Site *hill = sites + HILL_SEAT;
    if (p->area != FIELD || !againOpen(p, HILL_SEAT) || !inView(hill->x, hill->z, 4))
        return;
    float y = surface(FIELD, hill->x, hill->z + 1.3f);
    contact(FIELD, hill->x, hill->z + 1.3f, 1, .4f, 130);
    limb((V){hill->x - .95f, y + .2f, hill->z + 1.3f}, (V){hill->x + .95f, y + .2f, hill->z + 1.3f}, .22f, .22f, 7, 0x8a5a3a);
    for (int i = 0; i < LIGHTS; i++) { // In a half ring behind the log, so nobody's in front
        float a = (i - 3.5f) * .4f, x = hill->x + 3.4f * sinf(a), z = hill->z + 1.3f + 3.4f * cosf(a) - 1;
        littleLight((V){x, surface(FIELD, x, z) + 2.1f + .7f * (i & 1), z}, t + i, 2.2f);
    }
}

// On the green by the bell, afterwards. Five that somebody carried, and one
// that nobody has to.
static void setTable(float y, bool near) {
    static const Color wood[] = {0x5f8fae, 0xc9a070, 0xa6e6cc, 0x8a72a8, 0x5a5868, 0xd39a5e};
    taper(GREEN_TABLE_X, y, GREEN_TABLE_Z, .34f, .2f, .7f, 5, 0x8a5a3a);
    taper(GREEN_TABLE_X, y + .7f, GREEN_TABLE_Z, 1.22f, 1.24f, .09f, 11, 0xc98a52);
    if (near)
        for (int i = 0; i < 3; i++) // Buns. Bettany sends them by dragon
            taper(GREEN_TABLE_X + .13f * sinf(i * 2.1f), y + .79f, GREEN_TABLE_Z + .13f * cosf(i * 2.1f), .11f, .05f, .1f, 5, 0xd99a52);
    for (int i = 0; i < 6; i++) {
        float a = GREEN_CHAIR_ANGLE + PI / 3 * (i - 5), s = sinf(a), c = cosf(a), size = i == 5 ? .8f : 1;
        Stand q = {{GREEN_TABLE_X + 1.78f * s, y, GREEN_TABLE_Z + 1.78f * c}, -s, -c, size, 1};
        Color dark = shade(wood[i], .74f);
        part(&q, (V){0, .4f, 0}, (V){0, .47f, 0}, .36f, .36f, 6, wood[i]);
        if (i == HAMMER_SEAT) {
            part(&q, (V){0, 0, 0}, (V){0, .4f, 0}, .24f, .1f, 5, dark);
        } else
            for (int k = -1; k <= 1; k += 2) {
                part(&q, (V){.22f * k, 0, .2f}, (V){.22f * k, .4f, .2f}, .045f, .045f, 3, dark);
                part(&q, (V){.22f * k, 0, -.24f}, (V){.22f * k, 1.04f, -.3f}, .045f, .04f, 3, dark);
                part(&q, (V){-.22f, .82f + .1f * k, -.28f}, (V){.22f, .82f + .1f * k, -.28f}, .06f, .06f, 3, i == 5 && k > 0 ? 0x5f6fa0 : wood[i]);
            }
        if (near)
            taper(GREEN_TABLE_X + .86f * s, y + .79f, GREEN_TABLE_Z + .86f * c, .07f, .085f, .13f, 4, badges[i % FIRES]);
    }
}
void greenTable(const Game *g) {
    if (!(g->p.table & RANG_HOME) || !inView(GREEN_TABLE_X, GREEN_TABLE_Z, 3))
        return;
    // The middle of town is the busiest view there is. These are the plain
    // versions of the chairs indoors, with the same colors and the same coat.
    float y = surface(FIELD, GREEN_TABLE_X, GREEN_TABLE_Z);
    bool near = dist(g->p.x - GREEN_TABLE_X, g->p.z - GREEN_TABLE_Z) < 9;
    contact(FIELD, GREEN_TABLE_X, GREEN_TABLE_Z, 1.5f, 1.5f, 120);
    static Still still[2]; // Far and near
    if (!stillAgain(still + near, 0)) {
        setTable(y, near);
        stillKeep(still + near);
    }
}
void companyScene(const Game *g) {
    unsigned k = g->p.table;
    float t = g->poseTime * DT;
    static const float home[FIRES] = {2.6f, .5f, PI, 1.2f, PI};
    if (!(k & ASKED_CHAIRS))
        return;
    quayRime(g);
    for (int i = 0; i < FIRES; i++) {
        if (k & (unsigned)MET_GUEST << i && !(g->page == TALK && g->dialog == SQUARE_GUEST + i))
            continue;
        const Site *s = sites + SQUARE_GUEST + i;
        V at = {s->x, 0, s->z};
        guest(g, i, at, home[i], 7, false);
        Stand q = {at, sinf(home[i]), cosf(home[i]), 1, 1};
        V by = in(&q, .95f, 0, -.2f);
        chairFor(i, by, home[i] + .4f);
    }
    if (!(k & DAWN_CAME))
        return;
    for (int i = 0; i < 9; i++) { // The swifts, back from wherever they go
        float a = t * (.7f + .1f * (i % 3)) + i * 1.4f, r = 7 + 2 * (i % 4), x = r * sinf(a), z = 4 + r * cosf(a) * .8f, y = 9 + 2 * sinf(t * .6f + i);
        float s = sinf(a + PI / 2), c = cosf(a + PI / 2), flap = .3f * sinf(t * 16 + i * 2);
        V nose = {x + .3f * s, y, z + .3f * c}, back = {x - .28f * s, y, z - .28f * c};
        for (int j = -1; j <= 1; j += 2) {
            V tip = {x - .2f * s + .8f * c * j, y + flap, z - .2f * c - .8f * s * j};
            tri(nose, tip, back, 0x3a3450);
            tri(nose, back, tip, 0x3a3450);
        }
    }
    static const Color bunting[] = {0xd9705a, 0xf2c86a, 0x4f949a, 0x7a6aa4, 0x6f9a6a};
    for (int line = 0; line < 3; line++) {
        float z = -13 + 9.4f * line;
        if (!inView(0, z, 12))
            continue;
        for (int i = 0; i < 12; i++) {
            float u = i / 12.f, v = (i + 1) / 12.f, x0 = -10.6f + 21.2f * u, x1 = -10.6f + 21.2f * v;
            float y0 = 5 - 4 * u * (1 - u), y1 = 5 - 4 * v * (1 - v), m = (x0 + x1) / 2, blow = .1f * sinf(t * 2 + i);
            limb((V){x0, y0, z}, (V){x1, y1, z}, .02f, .02f, 3, 0xf2e6cc);
            V a = {x0 + .2f, y0 - .02f, z}, b = {x1 - .2f, y1 - .02f, z}, c = {m, (y0 + y1) / 2 - .75f, z + blow};
            tri(a, b, c, bunting[(i + line) % 5]);
            tri(b, a, c, bunting[(i + line) % 5]);
        }
    }
    if (k & RETURNED_HOURS) // The first real snow, and somebody has had a go at a snowman
        if (inView(6.4f, 5, 2)) {
            taper(6.4f, 0, 5, .5f, .56f, .4f, 9, SNOWLIT);
            taper(6.4f, .4f, 5, .56f, .3f, .4f, 9, SNOWLIT);
            taper(6.4f, .8f, 5, .3f, .34f, .2f, 8, SNOWLIT);
            taper(6.4f, 1, 5, .34f, .1f, .24f, 8, SNOWLIT);
            limb((V){6.4f, 1.02f, 4.7f}, (V){6.4f, 1, 4.4f}, .05f, .01f, 5, 0xff9a4a);
        }
}

// The rope on the town bell. It used to have a bow in it.
void townRope(const Game *g) {
    float x = -4.3f, z = 1.2f, t = g->poseTime * DT;
    if (!inView(x, z, 2) || g->page == TITLE)
        return;
    Color rope = 0xe0c08a;
    if (!(g->p.table & DAWN_CAME)) { // Somebody tied it up, a long way out of reach
        limb((V){x, 4.7f, z}, (V){x, 3.7f, z}, .035f, .035f, 5, rope);
        for (int k = -1; k <= 1; k += 2) {
            limb((V){x, 3.72f, z}, (V){x, 3.94f, z + .24f * k}, .03f, .04f, 5, rope);
            limb((V){x, 3.94f, z + .24f * k}, (V){x, 3.7f, z + .26f * k}, .04f, .03f, 5, rope);
            limb((V){x, 3.7f, z + .26f * k}, (V){x, 3.72f, z}, .03f, .03f, 5, rope);
        }
        return;
    }
    float swing = g->bellSwing / (float)SWING_TICKS, s = .34f * swing * sinf(t * 6);
    limb((V){x, 4.7f, z}, (V){x, 2.2f, z + .5f * s}, .035f, .035f, 5, rope);
    limb((V){x, 2.2f, z + .5f * s}, (V){x, 1.1f, z + s}, .035f, .035f, 5, rope);
    limb((V){x, 1.5f, z + .8f * s}, (V){x, 1.08f, z + s}, .06f, .07f, 6, 0xc4574a);
    if (!g->bellSwing)
        return;
    int first = nv;
    for (int k = 0; k < 3; k++) { // Dong
        float u = fmodf(t * .7f + k / 3.f, 1), r = 1.6f + 5 * u;
        for (int i = 0; i < 18; i++) {
            float a = i * PI / 9;
            taper(-3 + r * sinf(a), 4 + .5f * u, 1 + r * cosf(a), .06f * (1 - u) * swing + .004f, .01f, .1f, 4, 0xffe9a8);
        }
    }
    aglow(first);
}

static void quillsCount(void) {
    panel(30, 20, 580, 440);
    icon(54, 36, 33, I_SUN, GOLD);
    label(101, 34, 1, GOLD, "Quill's count");
    label(56, 86, 0, CREAM, "Three each. You have the last vote.");
    for (int side = 0; side < 2; side++) {
        int y = 126 + 144 * side;
        label(56, y, 0, TEAL, "%s", side ? "Give it back" : "Share the light");
        rect(55, y + 26, 530, 1, TEAL, 140);
        for (int i = 0; i < TABLE_VOTES; i++) {
            const DawnVote *v = &dawnVotes[i];
            if (v->share != (side == 0))
                continue;
            y += 33;
            label(58, y, 0, GOLD, "%s", v->name);
            label(182, y, 0, CREAM, "%s", v->note);
        }
    }
    label(-320, 418, 0, GOLD, "B   Back to the wheel");
}
void dawnPanel(const Game *g) {
    bool back = g->row;
    rect(0, 0, 640, 480, INK, 120);
    if (g->dawnVotes) {
        quillsCount();
        return;
    }
    panel(35, 56, 570, 374);
    icon(56, 74, 33, I_SUN, GOLD);
    label(103, 72, 1, GOLD, "%s", back ? "The Returned Hours" : "The Shared Dawn");
    if (!g->dawnSure) {
        paragraph(back ? "Turn Nod's wheel, and every borrowed morning goes home. Nobody owes anybody anything, ever again."
                       : "Turn Bettany's wheel, and the light is shared out every winter, a bit each, for everybody.",
                  61, 128, 510, CREAM);
        rect(58, 226, 524, 2, GOLD, 110);
        label(61, 240, 0, GOLD, "What it costs");
        paragraph(back ? "King's Rest will have real winters. The first one will be hard. They'll need stoves, and jumpers, and friends."
                       : "Every road has to be kept open, every winter, by all of you. And nobody can ever miss the spring meeting.",
                  61, 272, 510, TEAL);
        label(-320, 384, 0, GOLD, "A  Think it over    X  Votes    B  Not yet");
        return;
    }
    paragraph("Both are kind. Both are hard work. You can't turn it back afterwards, and nobody at the table will be cross with you.", 61, 134, 510, CREAM);
    paragraph(back ? "Give all of it back?" : "Share it, every winter?", 61, 262, 510, GOLD);
    paragraph("You can go and ask everybody again first. There's no hurry at all.", 61, 304, 510, TEAL);
    label(-320, 384, 0, GOLD, "A  Turn the wheel    X  Votes    B  Back");
}
void finalePanel(const Game *g) {
    int count, row = g->row;
    StoryCard card = finaleCard(&g->p, row, &count);
    bool personal = row >= MY_ROAD;
    int first = personal ? MY_ROAD : FINALE_PAGES;
    if (row >= FINALE_PAGES && (!g->endingFrom || row >= first + count)) {
        row = FINALE_PAGES - 1;
        card = finaleCard(&g->p, row, NULL);
    }
    rect(0, 0, 640, 480, INK, 178);
    panel(17, 13, 606, 454);
    rect(40, 46, 262, 298, GOLD, 192);
    rect(41, 47, 260, 296, INK, 255);
    drawChapterAt(43, 49, 256, 292, card.plate);
    label(322, 62, 1, GOLD, "%s", card.title);
    paragraph(card.memory, 323, 112, 278, CREAM);
    if (row >= FINALE_PAGES) {
        int n = row - first + 1;
        label(-320, 374, 0, GOLD, "%s    %d of %d", personal ? "My road" : "More news", n, count);
        if (TOUCH_UI) {
            label(-320,424,0,CREAM,"Left   Back     %sB   %s     X   Story so far",
                  n < count ? "A   Next     " : "", personal ? "Ending" : "Meanwhile");
            return;
        }
        if (personal) {
            label(-320, 424, 0, CREAM, n == count ? "Left   Back     A   Ending     X   Story so far"
                                                  : "A Next    Left Back    B Ending    X Story so far");
            return;
        }
        label(-320, 424, 0, CREAM, n == count ? "Left   Back     A   Meanwhile     X   Story so far"
                                              : "Left/Right   Turn     B   Meanwhile     X   Story so far");
        return;
    }
    for (int i = 0; i < FINALE_PAGES; i++)
        rect(320 - 12 * FINALE_PAGES + 24 * i + 7, 380, 10, 10, i <= row ? GOLD : 0x3a4a60, 255);
    if (g->endingFrom) {
        if (!row && count) {
            label(-320, 424, 0, CREAM, "A   Next      Y   My road      B   Story so far");
            return;
        }
        if (row == MEANWHILE && count) {
            label(-320, 424, 0, CREAM, "A   Next    B   Back    Y   More news    X   Story so far");
            return;
        }
        label(-320, 424, 0, CREAM, row == FINALE_PAGES - 1 ? "A   Story so far      B   Back" :
              row ? "A   Next      B   Back      X   Story so far" : "A   Next      B   Story so far");
        return;
    }
    label(-320, 424, 0, CREAM, row == FINALE_PAGES - 1 ? "A   Good morning" : row ? "A   And then?      B   Back" : "A   And then?");
}
