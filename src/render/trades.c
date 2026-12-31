#include <stdio.h>
#include "barrow.h"
#include "dungeon.h"
#include "interface.h"
#include "masonry.h"
#include "joinery.h"
#include "rig.h"
#include "animal.h"

// Four beds, a wheelbarrow, six rocks worth knocking on, and a lot of feet.
enum { SOIL = 0x6b4632, WETSOIL = 0x46302c, PLANK = 0xa9764a, POST = 0x7a4a34, STONE = 0x8f98a8, SEAM = 0x7fe6f4, PRINT = 0x5b3f35 };
static const Guest president = {3, 3, 5, 1, 2, PATCHWORK};

static V up(float x, float y, float z) {
    return (V){x, ground(x, z) + y, z};
}
static void stick(float x, float y, float z, float r, float top, float h, int n, Color c) {
    taper(x, ground(x, z) + y, z, r, top, h, n, c);
}
static void plant(int crop, int age, V foot, float t, int k) {
    float grow = clamp((age + 1) / (float)(crops[crop].nights + 1), .25f, 1), s = .045f * sinf(t * 1.7f + k * 1.9f);
    bool ripe = age >= crops[crop].nights;
    switch (crop) {
    case SUNBEAN: {
        V top = {foot.x + s, foot.y + .95f * grow, foot.z};
        limb(foot, top, .03f, .02f, 4, 0x4d8f45);
        for (int i = 0; i < 3; i++) {
            float a = i * 2.1f + k, h = foot.y + (.3f + .25f * i) * grow;
            tri((V){foot.x, h, foot.z}, (V){foot.x + .25f * sinf(a), h + .1f, foot.z + .25f * cosf(a)}, (V){foot.x + .1f * sinf(a + 1), h + .18f, foot.z + .1f * cosf(a + 1)}, 0x74b85a);
            if (ripe)
                limb((V){foot.x + .1f * sinf(a), h, foot.z + .1f * cosf(a)}, (V){foot.x + .16f * sinf(a), h - .26f, foot.z + .16f * cosf(a)}, .045f, .03f, 5, 0xffd23e);
        }
        break;
    }
    case GOURD: {
        float shake = ripe ? .03f * sinf(t * 13) * (sinf(t * .9f + k) > .55f) : 0, r = .3f * grow;
        taper(foot.x + shake, foot.y - .05f, foot.z, r * .7f, r, r * .8f, 8, 0xf09a3e);
        taper(foot.x + shake, foot.y - .05f + r * .8f, foot.z, r, r * .3f, r * .8f, 8, 0xf6b04f);
        limb((V){foot.x + shake, foot.y + r * 1.5f, foot.z}, (V){foot.x + shake + .07f, foot.y + r * 1.5f + .15f, foot.z}, .035f, .025f, 4, 0x4d8f45);
        if (ripe) { // It's got a face. It's trying not to laugh.
            for (int e = -1; e <= 1; e += 2)
                box3(foot.x + shake + .09f * e, foot.y + r * .78f, foot.z + r * .98f, .03f, .06f, .02f, 0x2c2a44);
            float gx = foot.x + shake, gy = foot.y + r * .5f, gz = foot.z + r * 1.06f;
            tri((V){gx - .1f, gy, gz}, (V){gx + .1f, gy, gz}, (V){gx, gy - .08f, gz - .02f}, 0x8c3b34);
            tri((V){gx + .1f, gy, gz}, (V){gx - .1f, gy, gz}, (V){gx, gy - .08f, gz - .02f}, 0x8c3b34);
        }
        break;
    }
    case MOON_CABBAGE:
        for (int i = 0; i < 7; i++) {
            float a = i * 2 * PI / 7, r = .34f * grow;
            tri((V){foot.x, foot.y, foot.z}, (V){foot.x + r * sinf(a - .5f), foot.y + .2f * grow, foot.z + r * cosf(a - .5f)}, (V){foot.x + r * sinf(a + .5f), foot.y + .2f * grow, foot.z + r * cosf(a + .5f)}, i % 2 ? 0x86b7c9 : 0x9fcbd8);
        }
        taper(foot.x, foot.y - .02f, foot.z, .2f * grow, .11f * grow, .3f * grow, 7, ripe ? 0xe6f6ff : 0xb9dbe4);
        break;
    case SHY_CARROT:
        for (int i = 0; i < 5; i++) {
            float a = i * 1.257f, lean = .16f * grow;
            limb(foot, (V){foot.x + lean * sinf(a) + s, foot.y + .42f * grow, foot.z + lean * cosf(a)}, .022f, .012f, 3, i % 2 ? 0x57a355 : 0x6fbb62);
        }
        if (ripe)
            taper(foot.x, foot.y - .06f, foot.z, .1f, .12f, .12f, 6, 0xff7d3c);
        break;
    case MARROW: {
        float r = .15f * grow, len = .42f * grow, bob = ripe ? .03f * sinf(t * 3 + k * PI) : 0;
        limb((V){foot.x - len, foot.y + r, foot.z}, (V){foot.x + len, foot.y + r + bob, foot.z}, r, r * .8f, 7, k % 2 ? 0x4f9a50 : 0x65ab58);
        if (ripe)
            taper(foot.x + len, foot.y + r + bob - .04f, foot.z, .07f, .05f, .08f, 5, 0x8c3b34); // Singing
        break;
    }
    case CLOUD_MELON: { // It'd be off if you let it
        float r = .27f * grow, bob = .05f * sinf(t * 1.3f + k * 2), h = foot.y + .12f + (ripe ? .55f : .2f * grow) + bob;
        V c = {foot.x + 1.4f * s, h + r, foot.z};
        limb(foot, (V){c.x, h, c.z}, .012f, .012f, 3, 0xd9b483);
        for (int i = 0; i < 6; i++) { // Puffs, in two shades of sky
            float a = i * PI / 3;
            ball((V){c.x + .52f * r * sinf(a), c.y + (i % 2 ? .16f : -.12f) * r, c.z + .52f * r * cosf(a)}, .62f * r, i % 2 ? 0xf4fbff : 0xbfe4f6);
        }
        ball(c, .85f * r, 0xe4f4fc);
        limb((V){c.x, c.y + .75f * r, c.z}, (V){c.x + .05f, c.y + 1.2f * r, c.z}, .025f, .015f, 4, 0x4d8f45);
        if (ripe)
            for (int e = -1; e <= 1; e += 2)
                ball((V){c.x + .3f * r * e, c.y + .1f * r, c.z + 1.02f * r}, .1f * r, 0x2c2a44);
        break;
    }
    case GRUMPY_SPROUT: { // Arms folded, if it had arms
        float r = .2f * grow, h = foot.y + .22f * grow;
        limb(foot, (V){foot.x + .4f * s, h, foot.z}, .05f, .04f, 5, 0x9cc06a);
        ball((V){foot.x + .4f * s, h + .8f * r, foot.z}, r, 0x86b64e);
        for (int i = 0; i < 7; i++) {
            float a = i * 2 * PI / 7, q = 1.12f * r;
            V b = {foot.x + .4f * s, h + .2f * r, foot.z};
            tri((V){b.x + q * sinf(a - .45f), b.y + .5f * r, b.z + q * cosf(a - .45f)}, (V){b.x + q * sinf(a + .45f), b.y + .5f * r, b.z + q * cosf(a + .45f)}, (V){b.x + .7f * q * sinf(a), b.y + 1.7f * r, b.z + .7f * q * cosf(a)}, i % 2 ? 0x6d9c40 : 0xa3cf68);
        }
        if (ripe) {
            V f = {foot.x + .4f * s, h + .85f * r, foot.z + 1.16f * r};
            for (int e = -1; e <= 1; e += 2) {
                ball((V){f.x + .34f * r * e, f.y, f.z}, .13f * r, 0x2c2a44);
                limb((V){f.x + .12f * r * e, f.y + .2f * r, f.z + .02f}, (V){f.x + .62f * r * e, f.y + .42f * r, f.z}, .05f * r, .05f * r, 3, 0x3f5a28);
            }
            limb((V){f.x - .22f * r, f.y - .48f * r, f.z}, (V){f.x, f.y - .36f * r, f.z + .02f}, .05f * r, .05f * r, 3, 0x3f5a28);
            limb((V){f.x, f.y - .36f * r, f.z + .02f}, (V){f.x + .22f * r, f.y - .48f * r, f.z}, .05f * r, .05f * r, 3, 0x3f5a28);
        }
        break;
    }
    }
}
void ripeCrop(int crop, V foot, float t, int k) {
    plant(crop, crops[crop].nights, foot, t, k);
}
static void bed(const Game *g, int i, float t) {
    const Site *s = sites + PLOT + i;
    int what = bedAt(g->p.patch, i), crop = bedCrop(what);
    contact(FIELD, s->x, s->z, 1.12f, .8f, 96);
    // Level, on a hillside. The planks go down to the lowest corner.
    float y = ground(s->x, s->z), low = y;
    static Still still[PLOTS];
    if (!stillAgain(still + i, what & WET)) {
        for (int k = 0; k < 4; k++)
            low = fminf(low, ground(s->x + (k & 1 ? 1 : -1), s->z + (k & 2 ? .7f : -.7f)));
        float tall = y + .3f - low + .1f;
        box3(s->x, low - .1f, s->z, .95f, tall - .1f, .64f, what & WET ? WETSOIL : SOIL);
        for (int k = -1; k <= 1; k += 2) {
            box3(s->x, low - .1f, s->z + .66f * k, 1, tall, .05f, PLANK);
            box3(s->x + .97f * k, low - .1f, s->z, .05f, tall, .66f, PLANK);
        }
        stillKeep(still + i);
    }
    if (!crop)
        return;
    for (int k = 0; k < 3; k++)
        plant(crop, bedNights(what), (V){s->x - .58f + .58f * k, y + .2f, s->z + (k % 2 ? .16f : -.12f)}, t, k + 3 * i);
    if (what & HAPPY && bedReady(&g->p, i))
        for (int k = 0; k < 3; k++) {
            float q = fmodf(t * .4f + k / 3.f, 1), h = .7f + .8f * q;
            V m = up(s->x - .5f + .5f * k + .1f * sinf(t * 2 + k), h, s->z);
            tri((V){m.x - .06f, m.y, m.z}, (V){m.x + .06f, m.y, m.z}, (V){m.x, m.y - .1f, m.z}, 0xffd8ea);
        }
}
// The barrow, what you've put in it, and the sign. None of it goes anywhere.
static void loadedBarrow(const Save *p, float x, float y, float z) {
    V low[4] = {{x - .5f, y + .4f, z - .28f}, {x + .5f, y + .4f, z - .28f}, {x + .5f, y + .4f, z + .28f}, {x - .5f, y + .4f, z + .28f}};
    V high[4] = {{x - .72f, y + .86f, z - .48f}, {x + .72f, y + .86f, z - .48f}, {x + .72f, y + .86f, z + .48f}, {x - .72f, y + .86f, z + .48f}};
    for (int i = 0; i < 4; i++) {
        int k = (i + 1) % 4;
        quad(low[k], low[i], high[i], high[k], i % 2 ? 0x4f8f86 : 0x5fa79b);
        // The inside is a sheet of its own, a plank's width in.
        V a = low[i], b = low[k], c = high[k], d = high[i];
        a.x = x + .93f * (a.x - x), b.x = x + .93f * (b.x - x), c.x = x + .93f * (c.x - x), d.x = x + .93f * (d.x - x);
        a.z = z + .9f * (a.z - z), b.z = z + .9f * (b.z - z), c.z = z + .9f * (c.z - z), d.z = z + .9f * (d.z - z);
        quad(a, b, c, d, 0x3a6b66);
        quad(d, c, high[k], high[i], 0x6fb8ab); // The rim
    }
    quad((V){x - .64f, y + .76f, z - .41f}, (V){x + .64f, y + .76f, z - .41f}, (V){x + .64f, y + .76f, z + .41f}, (V){x - .64f, y + .76f, z + .41f}, SOIL);
    taper(x - .92f, y + .04f, z - .05f, .25f, .25f, .1f, 9, 0x3b3444);
    limb((V){x - .92f, y + .25f, z - .1f}, (V){x - .92f, y + .25f, z + .1f}, .25f, .25f, 9, 0x3b3444);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x - .9f, y + .28f, z + .2f * k}, (V){x + 1.35f, y + .72f, z + .4f * k}, .035f, .035f, 4, POST);
        limb((V){x + .5f, y + .5f, z + .34f * k}, (V){x + .56f, y, z + .38f * k}, .035f, .03f, 4, POST);
    }
    // What you've brought, in a heap
    int n = 0;
    static const Color heap[CROPS + 1] = {0, 0xffd23e, 0xf09a3e, 0xb9dbe4, 0xff7d3c, 0x4f9a50, 0xd9f2ff, 0x7fae4a};
    for (int k = 1; k <= CROPS; k++)
        for (int i = 0; i < cropsHeld(p, k) && i < 3; i++, n++)
            taper(x - .48f + .19f * (n % 6), y + .78f + .1f * (n / 6), z - .2f + .2f * (n % 3), .1f, .06f, .16f, 6, heap[k]);
    // The sign. Somebody has crossed out 'boots'.
    stick(x + 2.1f, 0, z + .5f, .06f, .05f, 1.7f, 5, POST);
    float sx = x + 2.1f, sz = z + .42f, sy = ground(sx, sz);
    box3(sx, sy + 1.05f, sz, .62f, .52f, .04f, 0xf4ead2);
    box3(sx, sy + 1.02f, sz + .05f, .67f, .58f, .04f, POST);
    for (int k = -1; k <= 1; k += 2) { // Two muddy knees
        taper(sx + .22f * k, sy + 1.17f, sz - .075f, .13f, .13f, .02f, 9, 0x6b4632);
        limb((V){sx + .22f * k, sy + 1.3f, sz - .03f}, (V){sx + .22f * k, sy + 1.3f, sz - .07f}, .14f, .14f, 9, 0x6b4632);
    }
}
static void barrow(const Game *g) {
    const Site *s = sites + BURDOCK;
    float x = s->x + 1.9f, z = s->z - .2f, y = ground(x, z);
    contact(FIELD, x, z, 1, .6f, 120);
    static Still still;
    unsigned load = 0;
    for (int k = 1; k <= CROPS; k++)
        load = load * 4 + (cropsHeld(&g->p, k) < 3 ? cropsHeld(&g->p, k) : 3);
    if (!stillAgain(&still, load)) {
        loadedBarrow(&g->p, x, y, z);
        stillKeep(&still);
    }
    float sx = x + 2.1f, sz = z + .42f;
    if (g->p.club & PRESIDENT) { // A flag for you
        stick(sx - .9f, 0, sz + .1f, .045f, .03f, 2.7f, 5, PLANK);
        float w = .12f * sinf(g->poseTime * DT * 3);
        V a = up(sx - .9f, 2.65f, sz + .1f), b = up(sx - .9f, 2.05f, sz + .1f), c = {a.x - .95f, a.y - .3f, a.z + w};
        tri(a, b, c, 0xffd25a);
        tri(b, a, c, 0xe2ae4c);
    }
}
static void rock(const Game *g, int i, float t) {
    const Site *s = sites + SEAM_ROCK + i;
    float y = surface(s->area, s->x, s->z);
    bool fresh = clubOpen(&g->p, SEAM_ROCK + i);
    contact(s->area, s->x, s->z, .95f, .9f, 120);
    static const Color body[] = {0x8f98a8, 0x86909c, 0x9b9486, 0x7c93a4, 0xa9bccb, 0x71837a};
    taper(s->x, y - .2f, s->z, .86f, .62f, .95f, 7, body[i]);
    taper(s->x + .06f, y + .75f, s->z + .04f, .62f, .2f, .5f, 7, shade(body[i], 1.12f));
    taper(s->x - .7f, y - .15f, s->z + .32f, .36f, .15f, .5f, 5, shade(body[i], .88f));
    if (!fresh)
        return;
    float glow = .75f + .25f * sinf(t * 2.2f + i);
    for (int k = 0; k < 4; k++) { // A seam of something, on every side
        float a = k * PI / 2 + .4f, u = sinf(a), v = cosf(a);
        int first = nv;
        V p = {s->x + .8f * u, y + .22f, s->z + .8f * v}, q = {s->x + .73f * u + .16f * v, y + .5f, s->z + .73f * v - .16f * u}, r = {s->x + .66f * u - .04f * v, y + .74f, s->z + .66f * v + .04f * u};
        tri(p, q, (V){p.x + .09f * v, p.y + .06f, p.z - .09f * u}, shade(SEAM, glow));
        tri(q, p, (V){q.x - .07f * v, q.y - .02f, q.z + .07f * u}, shade(SEAM, glow));
        tri(q, r, (V){q.x - .08f * v, q.y + .03f, q.z + .08f * u}, shade(SEAM, glow * 1.1f));
        for (int n = first; n < nv; n++)
            verts[n].a = 0;
    }
}
static V flat(int area, float x, float z) {
    return (V){x, surface(area, x, z) + .035f, z};
}
static void bootMark(int area, Point a, float angle, float side) {
    float s = sinf(angle), c = cosf(angle), x = a.x + .34f * side * c, z = a.z - .34f * side * s;
    const float part[2][2] = {{-.02f, .52f}, {-.5f, -.16f}};
    for (int k = 0; k < 2; k++) {
        float w = k ? .17f : .22f;
        quad(flat(area, x + part[k][0] * s - w * c, z + part[k][0] * c + w * s), flat(area, x + part[k][1] * s - w * c, z + part[k][1] * c + w * s),
             flat(area, x + part[k][1] * s + w * c, z + part[k][1] * c - w * s), flat(area, x + part[k][0] * s + w * c, z + part[k][0] * c - w * s), PRINT);
    }
}
// At the end of a trail there's somebody at home, standing well back. They
// stay to see what you do, and they're gone once you are.
static void somebody(const Game *g, int k) {
    int area = sites[SPOOR + k].area;
    Point b = clues[k][CLUES - 1], a = clues[k][CLUES - 2];
    if (dist(b.x - g->p.x, b.z - g->p.z) > 15)
        return;
    float dx = b.x - a.x, dz = b.z - a.z, len = dist(dx, dz), t = g->poseTime * DT;
    float x = b.x + (2.4f * dx + 1.7f * dz) / len, z = b.z + (2.4f * dz - 1.7f * dx) / len, home = atan2f(g->p.x - x, g->p.z - z);
    if (!inView(x, z, 1.3f))
        return;
    if (k < SPOORS - 1) {
        contact(area, x, z, .5f, .45f, 120);
        wildModel(spoorBook[k].kind, (V){x, surface(area, x, z), z}, home, t, 0, 0, 1, (Point){0}, 0);
        return;
    }
    figure(g, president, (V){x, surface(area, x, z) + .42f, z}, home, 6, 97);
    for (int side = -1; side <= 1; side += 2) { // Boots
        float u = x + .3f * side * cosf(home), v = z - .3f * side * sinf(home), y = surface(area, u, v);
        taper(u, y - .05f, v, .27f, .3f, .85f, 8, side < 0 ? 0x4f8f86 : 0x5fa79b);
        limb((V){u, y + .12f, v}, (V){u + .5f * sinf(home), y + .1f, v + .5f * cosf(home)}, .26f, .21f, 7, 0x4f8f86);
    }
}
static void prints(const Game *g, int k) {
    int area = sites[SPOOR + k].area;
    bool on = g->club.trail == k + 1;
    int leg = on ? g->club.clue : 0;
    // Three to say it starts here. Then the whole way to the next place.
    Point b = clues[k][leg], a = leg ? clues[k][leg - 1] : (Point){b.x - 1.5f * (clues[k][1].x - b.x) / 10, b.z - 1.5f * (clues[k][1].z - b.z) / 10};
    float dx = b.x - a.x, dz = b.z - a.z, len = dist(dx, dz), angle = atan2f(dx, dz), step = k == SPOORS - 1 ? 1.05f : .72f;
    float reach = 13 + 3 * tradeRank(&g->p, FOLLOWING);
    int i = 0;
    for (float d = 0; d <= len; d += step, i++) {
        Point at = {a.x + dx * d / len + .3f * sinf(d * .55f) * (len > 3), a.z + dz * d / len + .3f * cosf(d * .5f) * (len > 3)};
        if (dist(at.x - eye.x, at.z - eye.z) > reach || !inView(at.x, at.z, .5f))
            continue;
        if (k == SPOORS - 1)
            bootMark(area, at, angle, i % 2 ? 1 : -1);
        else
            hoofMark(area, (Point){at.x + (i % 2 ? .1f : -.1f) * cosf(angle), at.z - (i % 2 ? .1f : -.1f) * sinf(angle)}, angle, k == 0 ? .13f : k == 1 ? .15f : .17f,
                     shade(0xfff28d, .92f), k == 0 || k == 1 ? 3 : 2);
    }
    // Something to walk to: a flattened patch, and a bent stalk with a bit on it
    if (!inView(b.x, b.z, 1) || dist(b.x - eye.x, b.z - eye.z) > 34)
        return;
    float y = surface(area, b.x, b.z), wave = .05f * sinf(g->poseTime * DT * 2 + k);
    limb((V){b.x + .5f, y, b.z + .3f}, (V){b.x + .55f + wave, y + .85f, b.z + .3f}, .035f, .025f, 4, 0x8a6a3e);
    tri((V){b.x + .55f + wave, y + .85f, b.z + .3f}, (V){b.x + .53f + wave, y + .6f, b.z + .3f}, (V){b.x + .12f + 2 * wave, y + .7f, b.z + .28f}, 0xffcf5e);
    tri((V){b.x + .53f + wave, y + .6f, b.z + .3f}, (V){b.x + .55f + wave, y + .85f, b.z + .3f}, (V){b.x + .12f + 2 * wave, y + .7f, b.z + .28f}, 0xffcf5e);
}
static const char seedRank[] = "Reach gardening rank %d to plant it.";
static const char *showSeed(int k) {
    return k == CLOUD_MELON ? "Win a red ribbon at the Muddy Show."
                            : "Please all the judges at the Muddy Show.";
}

bool proofSeeds(void) {
    bool ok = true;
    for (int k = 1; k <= CROPS; ++k) {
        char rank[80];
        snprintf(rank, sizeof rank, seedRank, crops[k].rank);
        const char *lines[] = {rank, showSeed(k), crops[k].name, crops[k].hint, crops[k].secret};
        for (int i = 0; i < COUNT(lines); ++i)
            if (textWidth(lines[i], 0) > 490) {
                fprintf(stderr, "Gardening row %d needs another line for %s\n", k, lines[i]);
                ok = false;
            }
    }
    if (ok)
        printf("PASS %d gardening rows with locked, unknown and known seeds\n", CROPS);
    return ok;
}

void clubScene(const Game *g) {
    float t = g->poseTime * DT;
    int area = g->p.area;
    for (int i = 0; i < ROCKS_HERE; i++)
        if (sites[SEAM_ROCK + i].area == area && dist(sites[SEAM_ROCK + i].x - eye.x, sites[SEAM_ROCK + i].z - eye.z) < 46 && inView(sites[SEAM_ROCK + i].x, sites[SEAM_ROCK + i].z, 1.3f))
            rock(g, i, t);
    for (int k = 0; k < SPOORS; k++)
        if (sites[SPOOR + k].area == area && clubOpen(&g->p, SPOOR + k) && (!g->club.trail || g->club.trail == k + 1))
            prints(g, k);
    if (g->club.seen || g->club.clue == CLUES - 1) {
        int k = (g->club.clue == CLUES - 1 ? g->club.trail : g->club.seen) - 1;
        if (sites[SPOOR + k].area == area)
            somebody(g, k);
    }
    if (area != FIELD || dist(sites[BURDOCK].x - eye.x, sites[BURDOCK].z - eye.z) > 48)
        return;
    const Site *s = sites + BURDOCK;
    if (inView(s->x, s->z, 1.2f))
        figure(g, president, up(s->x, 0, s->z), PI, 6, 97);
    if (inView(s->x + 2.4f, s->z, 2.4f))
        barrow(g);
    for (int i = 0; i < PLOTS; i++)
        if (inView(sites[PLOT + i].x, sites[PLOT + i].z, 1.4f))
            bed(g, i, t);
}

// Whose feet? Drawn the way Burdock drew them, a bit too carefully.
static void blob(float x, float y, float rx, float ry, Color c) {
    Point mid = {x, y}, last = {x, y + ry};
    for (int i = 1; i <= 9; i++) {
        float a = i * 2 * PI / 9;
        Point next = {x + rx * sinf(a), y + ry * cosf(a)};
        inkFace(mid, last, next, c, 255);
        last = next;
    }
}
static void feet(int kind, float x, float y, float s, Color c) {
    switch (kind) {
    case 0: // Hare: two long at the front, two round behind
        blob(x - 12 * s, y - 13 * s, 6 * s, 15 * s, c);
        blob(x + 12 * s, y - 13 * s, 6 * s, 15 * s, c);
        blob(x - 5 * s, y + 14 * s, 6 * s, 7 * s, c);
        blob(x + 6 * s, y + 21 * s, 6 * s, 7 * s, c);
        break;
    case 1: // Goose: three toes and the skin between
        for (int k = -1; k <= 1; k++)
            blob(x + 15 * k * s, y - (k ? 9 : 17) * s, 4 * s, 7 * s, c);
        inkFace((Point){x - 16 * s, y - 8 * s}, (Point){x, y - 14 * s}, (Point){x, y + 22 * s}, c, 255);
        inkFace((Point){x, y - 14 * s}, (Point){x + 16 * s, y - 8 * s}, (Point){x, y + 22 * s}, c, 255);
        break;
    case 2: // Fawn: two neat slots with a point
        for (int k = -1; k <= 1; k += 2) {
            inkFace((Point){x + 3 * k * s, y - 24 * s}, (Point){x + 14 * k * s, y + 4 * s}, (Point){x + 3 * k * s, y + 17 * s}, c, 255);
            blob(x + 8 * k * s, y + 10 * s, 6 * s, 9 * s, c);
        }
        break;
    case 3: // Ibex: wide and blunt, with two little ones behind
        for (int k = -1; k <= 1; k += 2) {
            blob(x + 11 * k * s, y - 8 * s, 8 * s, 16 * s, c);
            blob(x + 10 * k * s, y + 19 * s, 4 * s, 4 * s, c);
        }
        break;
    default: // Boots. ENORMOUS ones.
        blob(x, y - 11 * s, 14 * s, 18 * s, c);
        blob(x, y + 18 * s, 11 * s, 10 * s, c);
        for (int k = 0; k < 3; k++)
            inkFace((Point){x - 9 * s, y + (-19 + 8 * k) * s}, (Point){x + 9 * s, y + (-19 + 8 * k) * s}, (Point){x, y + (-15 + 8 * k) * s}, 0xf4ead2, 255);
    }
}
static void footer(const Game *g, const char *keys) {
    if (g->notice) {
        if (TOUCH_UI) {
            touchBox(40,10,560,40,8,INK,243);
            drawText(-320,18,0,GOLD,g->msg,536);
        } else label(-320,401,0,GOLD,"%s",g->msg);
    }
    rect(16, 428, 608, 38, INK, 241);
    label(-320, 435, 0, CREAM, "%s", keys);
}
static void clubFooter(const Game *g) {
    char keys[64];
    clubKeys(&g->p, g->club.mode, g->club.row, keys, sizeof keys);
    footer(g, keys);
}
static void cartPage(const Game *g) {
    const Save *p = &g->p;
    int row = g->club.row;
    panel(40, 60, 560, 366);
    label(-320, 76, 1, GOLD, "The Muddy Knees Club");
    for (int k = 0; k < TRADES; k++) {
        label(62 + 180 * k, 116, 0, CREAM, "%s", tradeName(k));
        for (int i = 0; i < 5; i++)
            rect(62 + 180 * k + 27 * i, 140, 23, 8, i < tradeRank(p, k) ? GOLD : 0x49556a, 255);
    }
    for (int i = 0; i < CART_ROWS; i++) {
        int y = 164 + 33 * i, make = i - CART_MAKE;
        if (row == i)
            rect(54, y, 532, 32, SELECTED, 255);
        icon(64, y + 6, 20, i == CART_SELL ? I_COIN : i == CART_NOTES ? I_BOOK : I_HAMMER, row == i ? GOLD : MUTED);
        if (i == CART_SELL) {
            label(98, y + 7, 0, row == i ? GOLD : CREAM, "Sell what's in the barrow");
            label(430, y + 7, 0, TEAL, "%d coins", barrowWorth(p));
        } else if (i == CART_NOTES)
            label(98, y + 7, 0, row == i ? GOLD : CREAM, "Read the club book");
        else {
            label(98, y + 7, 0, row == i ? GOLD : CREAM, "%s", makeName(make));
            char cost[40];
            clubCost(NULL, make, cost, sizeof cost);
            bool made = madeIt(p, make);
            label(380, y + 7, 0, made || canMake(p, make) ? TEAL : row == i ? CREAM : MUTED, "%s", made ? "Made" : cost);
        }
    }
    rect(62, 340, 516, 1, GOLD, 145);
    paragraph(row == CART_SELL && barrowWorth(p) > MAX_COINS - p->gold ?
                  "Spend some coins first. Burdock will keep the whole barrow for you."
              : row == CART_SELL && canMake(p, COMPOST) && canMake(p, SOFT_BOOTS) ?
                  "Sell everything, or make Good compost and Soft boots first."
              : row == CART_SELL && canMake(p, COMPOST) ?
                  "Sell everything, or use the beans and gourds for Good compost first."
              : row == CART_SELL && canMake(p, SOFT_BOOTS) ?
                  "Sell everything, or use the tufts and feather for Soft boots first."
              : row == CART_SELL   ? "Burdock sells it in the next village. They've got a very long arm, or a very fast barrow."
              : row == CART_NOTES ? "Everything the club knows. There's a lot of room left in it."
                                 : makeWords(row - CART_MAKE), 62, 350, 510, TEAL);
    clubFooter(g);
}
static void seedPage(const Game *g) {
    const Save *p = &g->p;
    int row = g->club.row + 1;
    panel(40, 52, 560, 372);
    label(-320, 66, 1, GOLD, "What shall we grow?");
    for (int i = 1; i <= CROPS; i++) {
        int y = 106 + 29 * (i - 1);
        bool open = cropOpen(p, i);
        if (row == i)
            rect(54, y, 532, 28, SELECTED, 255);
        icon(64, y + 4, 20, open ? I_LEAF : I_LOCK, open ? 0x8fce78 : row == i ? CREAM : MUTED);
        label(98, y + 5, 0, row == i ? (open ? GOLD : CREAM) : open ? CREAM : MUTED, open && inSeason(p, i) ? "%s   (in season)" : "%s", crops[i].name);
        if (open)
            label(322, y + 5, 0, TEAL, "%d %s   seeds %d   sells %d", crops[i].nights, crops[i].nights == 1 ? "night" : "nights", crops[i].seed, crops[i].price);
        else
            label(322, y + 5, 0, row == i ? CREAM : MUTED, seedsWon(p, i) ? "Gardening rank %d" : "Won at the Muddy Show", crops[i].rank);
    }
    rect(62, 316, 516, 1, GOLD, 145);
    paragraph(!seedsWon(p, row) ? row == CLOUD_MELON ? "Win a red ribbon in the tent by the south gate, and somebody will give you a packet." : "Win a red ribbon from every one of the six judges. They're very proud of these."
              : !cropOpen(p, row) ? "Burdock's keeping these on a high shelf until you've had some practice."
              : knowsLike(p, row) ? crops[row].secret : crops[row].hint, 62, 328, 510, TEAL);
    label(62, 380, 0, CREAM, "Your purse   %d", p->gold);
    clubFooter(g);
}
static void rockPage(const Game *g) {
    const Club *c = &g->club;
    panel(76, 40, 488, 384);
    label(-320, 54, 1, GOLD, "Knock, knock");
    static const Color tone[] = {0xffd25a, 0xffb35c, 0xf58d62, 0xc98a86, 0x8f98a8};
    for (int j = 0; j < ROCK_HIGH; j++)
        for (int i = 0; i < ROCK_WIDE; i++) {
            int x = 116 + 68 * i, y = 96 + 54 * j, heard = c->heard[j * ROCK_WIDE + i] - 1;
            bool here = i == c->col && j == c->line;
            Color stone = shade(0x66707f, .9f + .06f * ((i * 3 + j * 5) % 4));
            rect(x, y, 64, 50, here ? GOLD : 0x3b4454, 255);
            rect(x + 3, y + 3, 58, 44, heard >= 0 ? tone[heard > 4 ? 4 : heard] : stone, 255);
            if (heard > 0)
                label(-(x + 32), y + 15, 0, INK, "%d", heard);
        }
    // The hammer hovers over the one you're about to hit.
    icon(116 + 68 * c->col + 36, 96 + 54 * c->line - 10, 26, I_HAMMER, CREAM);
    paragraph("Each number says how many steps it is to the hollow, going along and up or down.", 96, 322, 440, TEAL);
    label(-320, 374, 0, GOLD, "%d %s left", c->knocks, c->knocks == 1 ? "knock" : "knocks");
    footer(g, "D-pad  Move     A  Knock     B  Stop");
}
static void forkPage(const Game *g) {
    int own = g->club.trail - 1;
    panel(48, 56, 544, 368);
    label(-320, 72, 1, GOLD, "Whose feet are whose?");
    rect(70, 112, 500, 100, 0xf4ead2, 255);
    label(92, 130, 0, INK, "The club book says");
    label(92, 158, 0, 0x8c3b34, "%s", spoorBook[own].name);
    feet(own, 500, 162, 1.35f, PRINT);
    for (int k = 0; k < FEET; k++) {
        int x = 76 + 168 * k;
        bool here = g->club.row == k;
        rect(x, 226, 152, 128, here ? GOLD : 0x3b4454, 255);
        rect(x + 4, 230, 144, 120, 0xb98d62, 255);
        feet(feetAt(g, k), x + 76, 290, 1.5f, PRINT);
    }
    label(-320, 368, 0, TEAL, "%s", g->club.wrong ? "Look at the toes." : "Three trails cross here. Which one do we follow?");
    footer(g, "Left / Right  Choose     A  Follow     B  Wait");
}
static void bookPage(const Game *g) {
    const Save *p = &g->p;
    int page = g->club.row;
    panel(24, 24, 592, 400);
    label(48, 40, 1, GOLD, "%s", tradeName(page));
    label(410, 46, 0, TEAL, "Rank %d    %d / 100", tradeRank(p, page), marksIn(p, page));
    if (page == GROWING)
        for (int k = 1; k <= CROPS; k++) {
            int y = 82 + 48 * (k - 1);
            bool known = knowsLike(p, k);
            icon(48, y + 4, 26, known ? I_CHECK : I_LEAF, known ? GOLD : MUTED);
            label(90, y, 0, CREAM, "%s", crops[k].name);
            if (!seedsWon(p, k))
                label(90, y + 21, 0, MUTED, "%s", showSeed(k));
            else if (!cropOpen(p, k))
                label(90, y + 21, 0, MUTED, seedRank, crops[k].rank);
            else
                label(90, y + 21, 0, known ? TEAL : MUTED, "%s", known ? crops[k].secret : crops[k].hint);
        }
    else if (page == KNOCKING) {
        int n = 0;
        for (int k = 0; k < CURIOS; k++) {
            int x = 46 + 284 * (k % 2), y = 86 + 42 * (k / 2);
            bool have = p->finds >> k & 1;
            n += have;
            icon(x, y, 24, have ? I_CHECK : I_LOCK, have ? GOLD : 0x64708a);
            label(x + 34, y + 3, 0, have ? CREAM : MUTED, "%s", have ? curios[k].name : "Still in a rock");
        }
        paragraph(n == CURIOS ? "All twelve. Burdock's put them in order of how much they like them. The frog's first."
                              : "Two in each rock, and the second takes rank 2. Rocks are by the club, over the river, in Windmere, Bellwater, Blackroot and up on the Spine.", 48, TOUCH_UI?338:346, 544, TEAL);
    } else
        for (int k = 0; k < SPOORS; k++) {
            int y = 84 + 64 * k;
            bool known = p->finds >> (KNOWS_FEET + k) & 1, open = tradeRank(p, FOLLOWING) >= spoorBook[k].rank;
            static const char *const where[SPOORS] = {"South-west of the village.", "West bank, Bellwater.", "East of the lane in Windmere.", "The south-west of the Spine.", "North of the stones in Blackroot."};
            rect(46, y, 64, 56, 0xf4ead2, 255);
            if (open)
                feet(k, 78, y + 28, .78f, PRINT);
            label(128, y + 4, 0, known ? GOLD : CREAM, "%s", open ? spoorBook[k].name : "Somebody else's feet");
            if (open)
                label(128, y + 28, 0, TEAL, "%s", where[k]);
            else
                label(128, y + 28, 0, MUTED, "Tracking rank %d", spoorBook[k].rank);
            if (known)
                label(420, y + 28, 0, CREAM, "%s   x%d", spoorBook[k].gift, giftsHeld(p, k));
        }
    footer(g, "A  Turn the page     B  Close");
}
void clubPanel(const Game *g) {
    switch (g->club.mode) {
    case CLUB_CART:
        cartPage(g);
        break;
    case CLUB_SEEDS:
        seedPage(g);
        break;
    case CLUB_ROCK:
        rockPage(g);
        break;
    case CLUB_FORK:
        forkPage(g);
        break;
    default:
        bookPage(g);
    }
}
