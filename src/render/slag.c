#include "dungeon.h"
#include "thicket.h"

// What was left running in the old workings. A stone that never went cold, a
// bellows with nobody to blow on, and the machine that was told to dig.
enum { SLAGROCK = 0x5b4650, CRUST = 0x43323f, COALGLOW = 0xff8a3c, HOTGOLD = 0xffd36a, COLDROCK = 0x8f96a8, ASHIRON = 0x6c6070, OLDBRASS = 0xc98f3f, SOOTY = 0x241c2c };
static Color heat(const Enemy *e, float t, int i) {
    return e->flash ? 0xffffff : e->chill || e->fading ? 0x9fc4d8 : blend(COALGLOW, HOTGOLD, .5f + .5f * sinf(t * 4 + i));
}
static void clinker(const Enemy *e, V pos, float t) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, k = 1 - .5f * gone, w = windUp(e);
    bool roll = e->drive || e->wind;
    float s = sinf(e->yaw), c = cosf(e->yaw), turn = e->drive ? t * 13 : roll ? w * w * 7 : e->walk * .5f, r = .5f * k;
    V at = {pos.x, pos.y + r + .06f + (roll ? 0 : .12f * fabsf(sinf(e->walk * .5f))), pos.z};
    if (e->stun) // Seeing stars
        at.x += .04f * sinf(t * 30);
    Color rock = e->flash ? 0xffffff : e->chill || e->fading ? COLDROCK : SLAGROCK;
    // Lumps round two axes, so that it plainly turns over as it goes.
    for (int i = 0; i < 9; i++) {
        float a = turn + i * 2 * PI / 9, u = i % 3 - 1, y = cosf(a), f = sinf(a), side = .3f * u;
        float split = 1 + (e->stun ? .1f : 0) + 1.2f * gone;
        V p = {at.x + (f * s + side * c) * r * .74f * split, at.y + y * r * .74f * (1 - gone), at.z + (f * c - side * s) * r * .74f * split};
        limb((V){p.x - .1f * c, p.y, p.z + .1f * s}, (V){p.x + .1f * c, p.y, p.z - .1f * s}, .24f * k, .2f * k, 6, i % 2 ? rock : shade(rock, .8f));
    }
    int first = nv;
    limb((V){at.x - .3f * c * k, at.y, at.z + .3f * s * k}, (V){at.x + .3f * c * k, at.y, at.z - .3f * s * k}, .37f * k, .37f * k, 8, heat(e, t, 0));
    aglow(first);
    if (gone > .3f)
        return;
    Stand q = {pos, s, c, 1, 1};
    if (!roll) {
        for (int i = -1; i <= 1; i += 2)
            part(&q, (V){.2f * i, .2f, 0}, (V){.24f * i, 0, .16f * sinf(e->walk + (i > 0 ? PI : 0))}, .08f, .1f, 5, rock);
        eyes(&q, .15f, at.y - pos.y + .14f, .5f, .06f, e->chill ? 0xdff6ff : HOTGOLD);
    }
}
static void huffer(const Enemy *e, V pos, float t) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, w = windUp(e), full = e->wind ? w : e->drive ? e->drive / (float)GUST : .25f + .1f * sinf(t * 2.2f);
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1, 1 - .6f * gone};
    Color hide = e->flash ? 0xffffff : e->chill ? 0xa9c8d8 : 0xa8543c, wood = e->flash ? 0xffffff : 0x7a4d38;
    for (int i = 0; i < 4; i++) {
        float side = i % 2 ? .34f : -.34f, ahead = i < 2 ? .36f : -.36f;
        part(&q, (V){side, .34f, ahead}, (V){side * 1.1f, 0, ahead + .12f * sinf(e->walk + (i == 0 || i == 3 ? 0 : PI))}, .09f, .12f, 6, OLDBRASS);
    }
    float top = .62f + .72f * full; // It fills right up first
    part(&q, (V){0, .3f, -.02f}, (V){0, .42f, -.02f}, .58f, .58f, 9, wood);
    for (int i = 0; i < 5; i++) {
        float a = .42f + (top - .42f) * i / 5, b = .42f + (top - .42f) * (i + 1) / 5;
        part(&q, (V){0, a, -.02f}, (V){0, (a + b) / 2, -.02f}, .44f, .58f + .1f * full, 9, hide);
        part(&q, (V){0, (a + b) / 2, -.02f}, (V){0, b, -.02f}, .58f + .1f * full, .44f, 9, shade(hide, .8f));
    }
    part(&q, (V){0, top, -.02f}, (V){0, top + .1f, -.02f}, .56f, .5f, 9, wood);
    for (int i = -1; i <= 1; i += 2) // Handles, held up like two surprised arms
        part(&q, (V){.3f * i, top + .06f, -.1f}, (V){.52f * i, top + .4f + .24f * full, -.24f}, .06f, .05f, 5, wood);
    part(&q, (V){0, .52f, .4f}, (V){0, .56f, .84f}, .2f, .1f, 8, OLDBRASS);
    part(&q, (V){0, .56f, .84f}, (V){0, .56f, .9f}, .12f, .12f, 8, SOOTY);
    if (!e->fading)
        eyes(&q, .2f, top - .06f, .5f, .075f, e->wind || e->drive ? 0xffa04a : HOTGOLD);
    if (!e->drive)
        return;
    int first = nv; // Wind, with a few sparks in it so you can see where it goes
    for (int i = 0; i < 16; i++) {
        float u = fmodf(t * 1.9f + i * .137f, 1), a = e->aim - e->yaw + .5f * sinf(i * 2.4f), r = .9f + 4.2f * u;
        V p = {sinf(a) * r, .5f + .3f * sinf(i * 1.7f), cosf(a) * r}, z = {sinf(a) * (r + .5f), p.y, cosf(a) * (r + .5f)};
        part(&q, p, z, .035f * (1 - u) + .008f, .006f, 3, i % 3 ? 0xf2e6da : COALGLOW);
    }
    aglow(first);
}
// Sitting is the same machine with its feet out, so one body does for both.
static void colossus(V pos, float yaw, float t, const Enemy *e) {
    float w = e ? windUp(e) : 0, gone = e && e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, sit = e ? gone * gone : 1;
    bool stamp = e && e->pulse && e->wind, run = e && (e->drive || (e->wind && e->move == CLOCK_RUSH));
    bool toss = e && e->wind && e->move == RUBBLE, slam = e && e->wind && !e->pulse && !e->move;
    bool rest = e && e->state == RECOVER && !e->pulse && e->wait > species[COLOSSUS].rest - 24;
    float lean = run ? .3f : e && e->stun ? .28f : .1f * sit, sway = e && e->stun ? .1f * sinf(t * 6) : .03f * sinf(t * 1.1f), low = .62f * sit;
    float step = e ? .34f * clamp(e->speed / 2, 0, 1) * sinf(e->walk) : 0;
    Color iron = e && e->flash ? 0xffffff : e && e->chill ? 0xa9bccd : ASHIRON, brass = e && e->flash ? 0xffffff : OLDBRASS;
    Color fire = !e || e->chill || e->fading ? 0xc9724a : blend(COALGLOW, HOTGOLD, .5f + .5f * sinf(t * 3));
    Stand q = {pos, sinf(yaw), cosf(yaw), 1.04f, 1};
    for (int s = -1; s <= 1; s += 2) {
        float up = stamp && s > 0 ? .7f * w : 0;
        V hip = {.42f * s, 1.02f - low, 0}, knee = {.52f * s, .6f - .24f * sit + up, .2f + .5f * sit + step * s}, foot = {.54f * s, .12f + up + .2f * sit, .1f + 1.02f * sit + step * s};
        part(&q, hip, knee, .24f, .22f, 7, iron);
        part(&q, knee, foot, .24f, .32f, 7, CRUST);
        part(&q, (V){foot.x, foot.y - .12f, foot.z + .08f}, (V){foot.x, foot.y + .08f, foot.z + .06f}, .37f, .3f, 7, iron);
    }
    // A boiler with a door in the front, and somebody's idea of a waistcoat.
    float y = 1 - low;
    part(&q, (V){0, y, 0}, (V){sway * .4f, y + .5f, .1f * lean}, .66f, .94f, 11, iron);
    part(&q, (V){sway * .4f, y + .5f, .1f * lean}, (V){sway, y + 1.24f, lean}, .94f, .78f, 11, iron);
    part(&q, (V){sway * .4f, y + .46f, .1f * lean}, (V){sway * .4f, y + .56f, .12f * lean}, .97f, .97f, 11, brass);
    part(&q, (V){sway, y + 1.24f, lean}, (V){sway, y + 1.42f, lean}, .8f, .5f, 10, brass);
    part(&q, (V){sway * .5f, y + .74f, .78f + .4f * lean}, (V){sway * .5f, y + .74f, .94f + .4f * lean}, .44f, .4f, 10, SOOTY);
    int first = nv;
    part(&q, (V){sway * .5f, y + .74f, .9f + .4f * lean}, (V){sway * .5f, y + .74f, .97f + .4f * lean}, .33f, .31f, 10, fire);
    aglow(first);
    for (int i = -1; i <= 1; i++)
        part(&q, (V){sway * .5f + .19f * i, y + .46f, .99f + .4f * lean}, (V){sway * .5f + .19f * i, y + 1.02f, .99f + .4f * lean}, .03f, .03f, 4, SOOTY);
    for (int i = 0; i < 9; i++) { // Cracks full of light. They go dull when it's cold.
        float a = i * 2.2f, r = .9f, h = y + .3f + .1f * i;
        if (cosf(a) > .5f)
            continue;
        first = nv;
        part(&q, (V){r * sinf(a), h, r * cosf(a)}, (V){r * sinf(a + .2f), h + .24f, r * cosf(a + .2f)}, .035f, .01f, 3, fire);
        aglow(first);
    }
    for (int i = 0; i < 14; i++) { // Rivets, all the way round the waistcoat and once round the collar
        float a = i * PI / 7, r = .985f;
        if (cosf(a) < .82f)
            part(&q, (V){sway * .4f + r * sinf(a), y + .51f, .11f * lean + r * cosf(a)}, (V){sway * .4f + 1.05f * r * sinf(a), y + .51f, .11f * lean + 1.05f * r * cosf(a)}, .045f, .03f, 5, shade(brass, 1.25f));
    }
    for (int s = -1; s <= 1; s += 2) {
        // Shoulders cut from two old wheels, with a chimney behind each.
        part(&q, (V){.72f * s, y + 1.2f, lean}, (V){1.02f * s, y + 1.26f, lean}, .46f, .4f, 10, brass);
        part(&q, (V){1.02f * s, y + 1.26f, lean}, (V){1.1f * s, y + 1.27f, lean}, .28f, .16f, 8, iron);
        V foot = {.46f * s, y + 1, lean - .62f}, top = {.6f * s, y + 2.02f + .1f * s, lean - .8f};
        part(&q, foot, top, .17f, .15f, 8, iron);
        part(&q, top, (V){top.x + .02f * s, top.y + .16f, top.z - .02f}, .22f, .24f, 8, brass);
        part(&q, (V){(foot.x + top.x) / 2, y + 1.5f, lean - .71f}, (V){(foot.x + top.x) / 2 + .01f * s, y + 1.58f, lean - .72f}, .19f, .19f, 8, brass);
        if (e && !e->fading && !e->chill)
            for (int i = 0; i < 3; i++) { // Working hard, by the look of it
                float u = fmodf(t * (e->wind ? 1.1f : .5f) + i / 3.f + .2f * s, 1);
                part(&q, (V){top.x + .16f * u * s, top.y + .2f + .94f * u, top.z - .5f * u}, (V){top.x + .18f * u * s, top.y + .3f + 1.02f * u, top.z - .54f * u}, (.1f + .16f * u) * (1 - u * u), (.05f + .13f * u) * (1 - u * u), 6, blend(0x8a7f86, 0x5a5262, u));
            }
        // Bolts at the knee, and three square toes
        V kn = {.52f * s, .6f - .24f * sit, .42f + .5f * sit + step * s};
        if (!stamp || s < 0)
            part(&q, kn, (V){kn.x, kn.y, kn.z + .07f}, .15f, .11f, 6, brass);
        for (int i = -1; i <= 1 && sit < .5f; i++)
            part(&q, (V){.54f * s + .18f * i, .09f + (stamp && s > 0 ? .7f * w : 0), .4f + step * s}, (V){.54f * s + .2f * i, .07f + (stamp && s > 0 ? .7f * w : 0), .6f + step * s}, .11f, .08f, 5, brass);
    }
    // A coal bin on its back, a dial on its chest, and a small neat hinge.
    part(&q, (V){sway, y + .34f, lean - .72f}, (V){sway, y + .98f, lean - .98f}, .34f, .52f, 6, shade(iron, .8f));
    for (int i = 0; i < 5; i++)
        part(&q, (V){sway + .2f * sinf(i * 2.4f), y + .96f, lean - .98f + .2f * cosf(i * 2.4f)}, (V){sway + .22f * sinf(i * 2.4f), y + 1.14f, lean - .98f + .2f * cosf(i * 2.4f)}, .17f, .07f, 5, i % 2 ? SOOTY : 0x3a3440);
    part(&q, (V){sway + .5f, y + 1.1f, lean + .52f}, (V){sway + .53f, y + 1.12f, lean + .64f}, .16f, .15f, 9, brass);
    part(&q, (V){sway + .53f, y + 1.12f, lean + .63f}, (V){sway + .533f, y + 1.122f, lean + .65f}, .115f, .115f, 9, 0xfff0d8);
    for (int i = 0; i < 2; i++)
        part(&q, (V){sway * .5f - .5f, y + .58f + .3f * i, .84f + .4f * lean}, (V){sway * .5f - .36f, y + .58f + .3f * i, .95f + .4f * lean}, .05f, .05f, 5, brass);
    // A small head for so much machine. It has a lamp where a hat would go.
    V f = {sway * 1.4f, y + 1.62f - .1f * sit, lean + .22f};
    part(&q, (V){f.x, f.y - .24f, f.z}, (V){f.x, f.y + .14f, f.z}, .3f, .34f, 8, brass);
    part(&q, (V){f.x, f.y + .14f, f.z}, (V){f.x, f.y + .26f, f.z}, .36f, .2f, 8, iron);
    // Goggles pushed up, a hinged jaw, and a moustache made of a broken cog.
    part(&q, (V){f.x, f.y + .1f, f.z}, (V){f.x, f.y + .17f, f.z}, .38f, .38f, 8, shade(iron, .7f));
    part(&q, (V){f.x - .24f, f.y - .26f, f.z + .12f}, (V){f.x + .24f, f.y - .26f, f.z + .12f}, .13f, .13f, 6, iron);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 3; i++)
            part(&q, (V){f.x + (.03f + .1f * i) * s, f.y - .12f, f.z + .34f - .03f * i}, (V){f.x + (.06f + .11f * i) * s, f.y - .22f - .02f * i, f.z + .37f - .04f * i}, .055f, .03f, 4, 0xf2d58a);
    if (sit < .5f)
        eyes(&q, .14f, f.y, f.z + .32f, .075f, e->wind || e->drive ? 0xffa04a : HOTGOLD);
    else
        for (int s = -1; s <= 1; s += 2) // Shut. It has earned it.
            part(&q, (V){f.x + .06f * s, f.y - .02f, f.z + .34f}, (V){f.x + .22f * s, f.y + .02f, f.z + .3f}, .025f, .025f, 4, SOOTY);
    first = nv;
    part(&q, (V){f.x, f.y + .26f, f.z}, (V){f.x, f.y + .4f, f.z}, .1f, .07f, 6, sit > .5f ? 0xffe6a8 : fire);
    aglow(first);
    // One hammer and one drill. They were never given hands.
    float high = slam || toss ? w : 0, down = rest ? 1 : 0;
    V sh = {-.86f, y + 1.1f, lean}, el = {-1.2f, y + .7f + 1.1f * high, lean + .3f}, ha = {-1.1f + .5f * down, y + .1f + 2 * high - .5f * down + .1f * sit, lean + .62f - .4f * high + .8f * down};
    ha.y = fmaxf(.34f, ha.y);
    part(&q, sh, el, .22f, .17f, 7, iron);
    part(&q, el, ha, .17f, .15f, 7, CRUST);
    part(&q, (V){ha.x - .34f, ha.y, ha.z}, (V){ha.x + .34f, ha.y, ha.z}, .3f, .3f, 8, brass);
    if (toss) {
        first = nv;
        part(&q, (V){ha.x, ha.y + .36f, ha.z}, (V){ha.x, ha.y + .7f, ha.z}, .26f, .16f, 7, HOTGOLD);
        aglow(first);
    }
    sh.x = .86f, el = (V){1.16f, y + .66f, lean + .36f};
    float thrust = run ? .5f : 0, spin = e && !e->fading && !e->stun ? t * (run ? 24 : 5) : 0;
    V dr = {1.04f - thrust, y + .5f - .16f * sit, lean + .8f + thrust}, tip = {1 - thrust * 1.4f, y + .44f - .34f * sit, lean + 1.84f + thrust};
    part(&q, sh, el, .22f, .19f, 7, iron);
    part(&q, el, dr, .19f, .24f, 7, CRUST);
    part(&q, dr, (V){dr.x, dr.y, dr.z + .16f}, .38f, .36f, 9, brass);
    part(&q, (V){dr.x, dr.y, dr.z + .14f}, tip, .32f, .03f, 9, 0xb5793a);
    for (int i = 0; i < 6; i++) {
        float u = i / 6.f, a = spin + i * 1.4f, r = .32f * (1 - u) + .05f;
        V p = {dr.x + (tip.x - dr.x) * u + r * sinf(a), dr.y + (tip.y - dr.y) * u + r * cosf(a), dr.z + .16f + (tip.z - dr.z - .16f) * u};
        part(&q, p, (V){p.x + .06f * sinf(a), p.y + .06f * cosf(a), p.z + .13f}, .06f, .012f, 4, 0xffe3a3);
    }
    if (!e) { // Nub's blanket, on its knee
        V a = in(&q, .34f, .62f, .5f), b = in(&q, .9f, .56f, .5f), c = in(&q, .92f, .3f, 1.14f), d = in(&q, .3f, .36f, 1.16f);
        quad(a, b, c, d, 0x4f8fa8);
        for (int i = 0; i < 3; i++) {
            float u = .2f + .3f * i, v = u + .1f;
            quad((V){a.x + (d.x - a.x) * u, a.y + (d.y - a.y) * u + .012f, a.z + (d.z - a.z) * u}, (V){b.x + (c.x - b.x) * u, b.y + (c.y - b.y) * u + .012f, b.z + (c.z - b.z) * u},
                 (V){b.x + (c.x - b.x) * v, b.y + (c.y - b.y) * v + .012f, b.z + (c.z - b.z) * v}, (V){a.x + (d.x - a.x) * v, a.y + (d.y - a.y) * v + .012f, a.z + (d.z - a.z) * v}, 0xffe3a3);
        }
    }
}
void colossusSeated(V pos, float yaw, float t) {
    contact(OLD_WORKINGS, pos.x, pos.z, 1.5f, 1.3f, 180);
    colossus(pos, yaw, t, NULL);
}
void slagBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1) // Whatever is left belongs to the room now.
        return;
    if (kind == CLINKER)
        clinker(e, pos, t);
    else if (kind == HUFFER)
        huffer(e, pos, t);
    else
        colossus(pos, e->yaw, t, e);
}
