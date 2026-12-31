#include <stdlib.h>
#include "dungeon.h"
#include "thicket.h"

// The looking rooms. The palace kept its mirrors down here, and forgot them.
enum {
    MARBLE = 0x5f7088,
    MARBLEDARK = 0x2f3a52,
    GILDED = 0xd9a94f,
    GILDEDLIT = 0xf6d88a,
    GLASSY = 0xa8d8e8,
    GLASSLIT = 0xe6faff,
    GLASSDARK = 0x4f7f98,
    PINKISH = 0xffb8c0,
    CRABBY = 0xf0805a
};
static float shine(int i) {
    float v = sinf(i * 71.9f + 8.3f) * 22541.7f;
    return v - floorf(v);
}
static void pane(float x, float z, float half, float s, int seed) { // Facing north or south
    box3(x, .5f, z, half, 2.5f, .05f, GILDED);
    int first = nv;
    box3(x, .62f, z + .04f * s, half - .12f, 2.26f, .03f, blend(GLASSDARK, GLASSY, .3f + .5f * shine(seed)));
    float y = 1 + shine(seed + 4);
    quad((V){x - half + .3f, y, z + .09f * s}, (V){x - half + .55f, y, z + .09f * s}, (V){x + half - .3f, y + .9f, z + .09f * s}, (V){x + half - .55f, y + .9f, z + .09f * s}, GLASSLIT);
    aglow(first);
    taper(x, 2.96f, z, .3f, .06f, .3f, 6, GILDEDLIT);
}
void lookingRooms(void) {
    float w = places[LOOKING_ROOMS].width, d = places[LOOKING_ROOMS].depth;
    box3(0, -.4f, 0, w, .37f, d, MARBLEDARK);
    flagstones(w, d, 1.9f, MARBLE, 171, 99, 99);
    cavern(LOOKING_ROOMS, w, d, 8, 0x46566e, 0x2c3850, 181);
    box3(0, .006f, 2.6f, 1.5f, .02f, 15.6f, 0x8a4a68); // A long carpet, for walking down slowly
    for (int k = -1; k <= 1; k += 2)
        box3(1.42f * k, .01f, 2.6f, .06f, .025f, 15.6f, GILDED);
    for (int i = 0; i < lookWallCount; i++) {
        const CryptWall *r = lookWalls + i;
        box3(r->x, 0, r->z, r->wide, .5f, r->deep, 0x55627c);
        box3(r->x, .5f, r->z, r->wide, 2.9f, r->deep - .16f, MARBLEDARK);
        box3(r->x, 3.3f, r->z, r->wide + .1f, .2f, r->deep, GILDED);
        int n = (int)(r->wide / .9f);
        for (int k = 0; k < n; k++)
            for (int s = -1; s <= 1; s += 2)
                pane(r->x - r->wide + (2 * k + 1) * r->wide / n, r->z + s * (r->deep - .08f), r->wide / n - .1f, s, i * 13 + k * 5 + s);
    }
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 6; i++) { // Ovals all down both walls, some a bit crooked
            float z = -15 + 6.2f * i, x = k * (w - .5f), lean = .14f * (shine(i * 3 + k) - .5f);
            for (int j = 0; j < 12; j++) {
                float a = j * PI / 6, b = a + PI / 6;
                V c = {x, 2.2f, z}, p = {x, 2.2f + 1.3f * cosf(a + lean), z + .8f * sinf(a)}, q = {x, 2.2f + 1.3f * cosf(b + lean), z + .8f * sinf(b)};
                int first = nv;
                tri(c, p, q, j < 5 ? GLASSY : GLASSDARK);
                aglow(first);
                limb((V){p.x - .04f * k, p.y, p.z}, (V){q.x - .04f * k, q.y, q.z}, .1f, .1f, 5, j % 3 ? GILDED : GILDEDLIT);
            }
        }
    box3(5.8f, 0, -17.4f, .34f, .5f, .34f, 0x9a6a45);
    // A box covered in shells, and a frame with a cupboard behind it.
    box3(-14.2f, 0, -4, .44f, .6f, .46f, 0x8a7a8a);
    for (int i = 0; i < 14; i++)
        taper(-13.74f, .1f + .12f * (i % 4), -4.4f + .22f * (i / 4 + .5f * (i % 2)), .06f, .03f, .06f, 5, i % 2 ? 0xffd9c2 : 0xf2a98a);
    box3(14.3f, 0, -4, .3f, 2, .7f, 0x6b4a52);
    box3(13.98f, .3f, -4, .05f, 1.6f, .62f, GILDED);
    box3(13.92f, .42f, -4, .04f, 1.36f, .48f, 0x3f5f86);
    skyDoor(LOOK_OUT, false);
    int first = nv;
    for (int i = 0; i < 2; i++) // The same promise as everywhere else
        box3(0, .034f, LOOK_LINE - .9f - .16f * i, w - .1f, .02f, .05f, i ? 0xffe3a3 : 0xffc64a);
    aglow(first);
}
void lookingScene(const Game *g) {
    float t = g->poseTime * DT;
    int first = nv;
    taper(5.8f, .5f, -17.4f, .17f, .17f, .34f, 8, 0xffe6a0);
    taper(5.8f, .56f, -17.4f, .07f, .02f, .22f + .02f * sinf(t * 7), 6, 0xffffff);
    aglow(first);
    taper(5.8f, .84f, -17.4f, .18f, .18f, .06f, 8, GILDED);
    taper(4.6f, 0, -18, .5f, .44f, .2f, 10, 0xc97a8a); // The cushion
    lampPool(LOOKING_ROOMS, 5.4f, -16.8f, 4.2f, 165);
    for (int i = 0; i < 9; i++) { // Spots of light that nobody is shining
        float a = t * (.17f + .02f * i) + i * 2.3f, x = 11 * sinf(a), z = 2 + 13 * cosf(a * .73f + i);
        if (inView(x, z, 1.2f) && clear(LOOKING_ROOMS, g->p.x, g->p.z, x, z))
            glowPool(LOOKING_ROOMS, x, z, .7f + .2f * sinf(t + i), 80, i % 3 ? GLASSLIT : PINKISH);
    }
    if ((g->p.coast & BEAT_LOOKING) && g->enemy[LOOKING_FOE].fading < 2 && inView(0, 17.6f, 2)) {
        static const Enemy calm = {0};
        tallMirror(&calm, (V){0, 0, 17.6f}, PI, t);
        glowPool(LOOKING_ROOMS, 0, 16.4f, 2.4f, 110, PINKISH);
    }
}
static float leaving(const Enemy *e) {
    return e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
}
// A crab who has moved into something with a view.
static void bottler(const Enemy *e, V pos, float t) {
    float gone = leaving(e), w = windUp(e), out = !e->wind && !e->drive && (e->stun || e->state == RECOVER) ? 1 : .12f;
    Stand q = {{pos.x, pos.y + .04f * fabsf(sinf(e->walk)), pos.z}, sinf(e->yaw), cosf(e->yaw), 1 - .8f * gone, 1};
    Color glass = e->flash ? 0xffffff : 0x7fcfa0, thick = e->flash ? 0xffffff : 0x4f9f84, shell = e->flash ? 0xffffff : CRABBY;
    if (e->drive) { // Whizzing
        float a = t * 16;
        q.s = sinf(a), q.c = cosf(a);
    }
    if (e->stun)
        q.o.x += .03f * sinf(t * 26);
    float up = .49f + .1f * w;
    part(&q, (V){0, up, -.86f}, (V){0, up, -.76f}, .36f, .46f, 10, thick);
    part(&q, (V){0, up, -.76f}, (V){0, up, .1f}, .46f, .46f, 10, glass);
    part(&q, (V){0, up, .1f}, (V){0, up, .4f}, .46f, .2f, 10, glass);
    part(&q, (V){0, up, .4f}, (V){0, up, .56f}, .2f, .22f, 9, thick);
    int first = nv;
    part(&q, (V){.24f, up + .34f, -.66f}, (V){.24f, up + .34f, .02f}, .04f, .04f, 4, 0xf4fff8);
    aglow(first);
    part(&q, (V){-.18f, up + .36f, -.4f}, (V){.02f, up + .46f, -.4f}, .18f, .18f, 4, 0xf2e6cc); // The label
    float z = .5f + .34f * out; // How much of him is showing
    part(&q, (V){0, up, z - .3f}, (V){0, up + .02f, z}, .17f, .2f, 8, shell);
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 3; i++)
            part(&q, (V){.14f * k, up - .06f, z - .1f * i}, (V){(.4f + .05f * i) * k, .02f, z + .1f - .18f * i + .1f * sinf(e->walk * 2 + i * 2 + k)}, .035f, .02f, 4, shell);
        float raise = e->wind ? .5f * w : out > .5f ? .3f + .06f * sinf(t * 6 + k) : 0; // Ta-da
        part(&q, (V){.16f * k, up, z}, (V){.38f * k, up + raise, z + .24f}, .05f, .05f, 5, shell);
        part(&q, (V){.38f * k, up + raise, z + .24f}, (V){.4f * k, up + raise + .2f, z + .38f}, .13f, .04f, 6, shell);
        part(&q, (V){.08f * k, up + .14f, z - .02f}, (V){.1f * k, up + .36f, z + .04f}, .02f, .02f, 4, shell);
    }
    if (gone < .6f)
        eyes(&q, .1f, up + .4f, z + .04f, .055f, e->wind ? 0xffd08a : 0x26223c);
}
// It's flat. It's never quite got over that.
static void glimmer(const Enemy *e, V pos, float t) {
    float gone = leaving(e), w = windUp(e), lean = .3f * w, sway = .04f * sinf(t * 3 + pos.x);
    Stand q = {{pos.x, pos.y + .08f + .05f * sinf(t * 2.2f + pos.z), pos.z}, sinf(e->yaw), cosf(e->yaw), 1, 1 - .96f * gone};
    Color c = e->flash ? 0xffffff : blend(GLASSY, GLASSLIT, .5f + .5f * sinf(t * 2 + pos.x)), dark = e->flash ? 0xffffff : 0x6fb0cc;
    if (e->stun)
        q.o.x += .04f * sinf(t * 30);
    int first = nv;
    for (int k = -1; k <= 1; k += 2) {
        float step = .24f * sinf(e->walk + (k > 0 ? PI : 0));
        part(&q, (V){.12f * k, .78f, 0}, (V){.13f * k, .04f, step}, .075f, .055f, 4, dark);
        V hand = k > 0 ? (V){.4f, 1.1f + .9f * w, .3f + (e->wind ? -.2f : .3f)} : (V){-.42f, .92f, .12f + .1f * sinf(e->walk)};
        part(&q, (V){.22f * k, 1.34f, lean * .4f}, hand, .06f, .045f, 4, dark);
        if (k > 0) // Whatever it saw somebody carrying
            part(&q, hand, (V){hand.x, hand.y + .8f, hand.z + .3f - .8f * w}, .045f, .015f, 4, GLASSLIT);
    }
    // Two thin sheets instead of a middle
    for (int s = -1; s <= 1; s += 2) {
        V a = in(&q, -.25f, 1.42f, lean * .4f + .03f * s), b = in(&q, .25f, 1.42f, lean * .4f + .03f * s), d = in(&q, .17f + sway, .74f, .03f * s), f = in(&q, -.17f + sway, .74f, .03f * s);
        quad(a, b, d, f, c);
    }
    part(&q, (V){0, 1.44f, lean * .5f}, (V){0, 1.8f, lean * .6f}, .15f, .13f, 8, c);
    part(&q, (V){0, 1.8f, lean * .6f}, (V){.05f, 1.98f, lean * .6f - .08f}, .16f, .03f, 6, GLASSLIT);
    // Edges. Splinters stand up at the shoulders and trail behind like a coat.
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 3; i++)
            part(&q, (V){(.18f + .07f * i) * k, 1.4f, lean * .4f}, (V){(.24f + .12f * i) * k, 1.68f - .09f * i, lean * .4f - .06f}, .05f, .005f, 4, i % 2 ? c : GLASSLIT);
        part(&q, (V){.13f * k, .42f, .12f * sinf(e->walk + (k > 0 ? PI : 0))}, (V){.13f * k, .52f, .06f + .12f * sinf(e->walk + (k > 0 ? PI : 0))}, .1f, .02f, 4, GLASSLIT);
        part(&q, (V){.09f * k, 1.78f, lean * .6f - .02f}, (V){.17f * k, 2.04f, lean * .6f - .16f}, .05f, .005f, 4, c);
    }
    for (int i = -1; i <= 1; i++) {
        V a = in(&q, .16f * i - .08f, 1.3f, lean * .4f - .06f), b = in(&q, .16f * i + .08f, 1.3f, lean * .4f - .06f), d = in(&q, .24f * i + sway, .36f + .08f * abs(i), -.26f - .06f * sinf(t * 2.1f + i));
        tri(a, b, d, i ? dark : c); // One two-sided shard per coat tail.
    }
    part(&q, (V){0, 1.2f, lean * .4f + .04f}, (V){0, 1.2f, lean * .4f + .1f}, .09f, .01f, 4, 0xffffff);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){0, 1.2f, lean * .4f + .04f}, (V){.2f * k, 1.36f, lean * .4f + .04f}, .012f, .012f, 3, dark);
    aglow(first);
    if (gone < .4f)
        eyes(&q, .065f, 1.64f, .14f + lean * .6f, .03f, 0x2f4f78);
    if (!e->fading)
        for (int i = 0; i < 3; i++) { // A sparkle where the edge catches the light
            float u = fmodf(t * .7f + i / 3.f, 1), y = .4f + 1.5f * u, s = .1f * sinf(PI * u);
            first = nv;
            part(&q, (V){.24f - s, y, .1f}, (V){.24f + s, y, .1f}, .012f, .012f, 3, 0xffffff);
            part(&q, (V){.24f, y - s, .1f}, (V){.24f, y + s, .1f}, .012f, .012f, 3, 0xffffff);
            aglow(first);
        }
}
void tallMirror(const Enemy *e, V pos, float yaw, float t) {
    float gone = leaving(e), w = windUp(e);
    bool calm = !e->hp && !e->fading, slam = e->wind && !e->pulse && !e->move, wave = e->wind && e->pulse, light = e->wind && e->move == BLOTS;
    bool proud = !calm && !e->wind && !e->drive && !e->fading && (e->stun || e->state == RECOVER);
    float rock = calm ? .03f * sinf(t * .9f) : .05f * sinf(e->walk) + (proud ? .1f * sinf(t * 2.4f) : 0), back = slam ? -.3f * w : wave ? -.16f * w : 0;
    Stand q = {{pos.x, pos.y + (wave ? .24f * w : 0), pos.z}, sinf(yaw), cosf(yaw), 1.05f, 1 - .12f * gone};
    Color gilt = e->flash ? 0xffffff : GILDED, lit = e->flash ? 0xffffff : GILDEDLIT, glass = e->flash ? 0xffffff : calm ? blend(GLASSY, PINKISH, .35f) : proud ? GLASSLIT : light ? blend(GLASSY, 0xfff2b0, w) : GLASSY;
    if (e->stun)
        q.o.x += .04f * sinf(t * 24);
    const float mid = 1.9f, wide = .92f, tall = 1.36f;
    for (int k = -1; k <= 1; k += 2) { // Lion's feet, and it's very proud of those as well
        part(&q, (V){.5f * k, .6f, 0}, (V){.76f * k, .2f, .2f}, .13f, .16f, 7, gilt);
        part(&q, (V){.76f * k, .16f, .1f}, (V){.78f * k, .14f, .46f}, .15f, .13f, 7, lit);
    }
    part(&q, (V){-.62f, .56f, 0}, (V){.62f, .56f, 0}, .12f, .12f, 7, gilt);
    enum { N = 18 };
    int first = nv;
    for (int i = 0; i < N; i++) {
        float a = i * 2 * PI / N, b = a + 2 * PI / N;
        V c = in(&q, rock, mid, .07f + back * .5f), p = in(&q, wide * sinf(a) + rock * cosf(a), mid + tall * cosf(a), .07f + back * (.5f + .5f * cosf(a))), r = in(&q, wide * sinf(b) + rock * cosf(b), mid + tall * cosf(b), .07f + back * (.5f + .5f * cosf(b)));
        tri(c, p, r, i > 9 && i < 14 ? shade(glass, 1.1f) : glass);
    }
    aglow(first);
    // The back is only boards, a bent nail and somebody's price ticket. It hopes you won't look.
    for (int i = 0; i < N; i++) {
        float a = i * 2 * PI / N, b = a + 2 * PI / N;
        V c = in(&q, rock, mid, -.17f + back * .5f), p = in(&q, wide * sinf(a) + rock * cosf(a), mid + tall * cosf(a), -.09f + back * (.5f + .5f * cosf(a))), r = in(&q, wide * sinf(b) + rock * cosf(b), mid + tall * cosf(b), -.09f + back * (.5f + .5f * cosf(b)));
        tri(c, p, r, shade(0x8a5f40, .84f + .1f * (i % 3)));
    }
    for (int i = -1; i <= 1; i++)
        part(&q, (V){-.7f + .08f * abs(i) + rock * (1 + .6f * i), mid + .7f * i, -.2f + back * (.5f + .35f * i)}, (V){.7f - .08f * abs(i) + rock * (1 + .6f * i), mid + .7f * i, -.2f + back * (.5f + .35f * i)}, .075f, .075f, 4, 0x6b4636);
    part(&q, (V){.3f, mid + .36f, -.2f}, (V){.3f, mid + .36f, -.25f}, .17f, .17f, 4, 0xfff0d8);
    part(&q, (V){.22f, mid + .36f, -.26f}, (V){.38f, mid + .36f, -.26f}, .02f, .02f, 3, 0xc4574a);
    for (int i = 0; i < N; i += 2) { // Leaves and pearls, all round. It chose them itself
        float a = (i + .5f) * 2 * PI / N, x = sinf(a), y = cosf(a), z = back * (.5f + .5f * y);
        if (fabsf(y) > .93f)
            continue;
        V m = {(wide + .1f) * x + rock * y, mid + (tall + .1f) * y, z};
        part(&q, m, (V){m.x + .22f * x - .12f * y, m.y + .22f * y + .12f * x, z + .03f}, .085f, .01f, 5, lit);
        part(&q, m, (V){m.x + .22f * x + .12f * y, m.y + .22f * y - .12f * x, z + .03f}, .085f, .01f, 5, gilt);
        part(&q, (V){m.x - .1f * x, m.y - .1f * y, z + .1f}, (V){m.x - .1f * x, m.y - .1f * y, z + .18f}, .06f, .035f, 6, 0xfdf4ea);
    }
    part(&q, (V){rock, mid + tall + .02f, back + .1f}, (V){rock, mid + tall + .02f, back + .24f}, .17f, .1f, 8, 0xd9507a); // One very large jewel
    part(&q, (V){rock, mid - tall - .02f, .1f}, (V){rock, mid - tall - .02f, .2f}, .12f, .08f, 7, 0x4fa8c8);
    for (int i = 0; i < N; i++) {
        float a = i * 2 * PI / N, b = a + 2 * PI / N;
        part(&q, (V){wide * sinf(a) + rock * cosf(a), mid + tall * cosf(a), back * (.5f + .5f * cosf(a))}, (V){wide * sinf(b) + rock * cosf(b), mid + tall * cosf(b), back * (.5f + .5f * cosf(b))}, .14f, .14f, 6, i % 3 ? gilt : lit);
    }
    // Curls on top, like somebody who has just had them done.
    for (int k = -1; k <= 1; k++)
        part(&q, (V){.4f * k + rock, mid + tall - .06f - .1f * k * k, back}, (V){.62f * k + rock, mid + tall + .5f - .16f * k * k + .03f * sinf(t * 2 + k), back - .06f}, .17f, .05f, 7, k ? gilt : lit);
    for (int k = -1; k <= 1; k += 2) { // Two scrolls for arms
        float up = slam && k > 0 ? 1.5f * w : light ? .7f * w : wave ? .4f * w : proud ? .5f + .06f * sinf(t * 3 + k) : .06f * sinf(t * 1.4f + k);
        bool hip = proud && k < 0;
        V sh = {.98f * k + rock, mid + .2f, .06f}, el = {1.44f * k, mid - .1f + up * .6f, .26f}, ha = {(hip ? .9f : 1.36f) * k, mid - .52f + 1.2f * up, hip ? .3f : .74f};
        part(&q, sh, el, .12f, .1f, 7, gilt);
        part(&q, el, ha, .1f, .13f, 7, lit);
        part(&q, ha, (V){ha.x, ha.y + .02f, ha.z + .16f}, .2f, .12f, 8, gilt);
    }
    if (gone > .8f)
        return;
    // The face is on the inside. It copies whoever is nicest to it.
    if ((eye.x - q.o.x) * q.s + (eye.z - q.o.z) * q.c < 0)
        return; // Round the back there's nothing to see
    first = nv;
    Color ink = 0x2f4f78;
    float ey = mid + .3f, z = .12f + back * .6f;
    for (int k = -1; k <= 1; k += 2) {
        if (proud || calm) // Eyes shut, very pleased
            for (int j = 0; j < 3; j++)
                part(&q, (V){(.18f + .11f * j) * k + rock, ey + .08f * sinf(j * PI / 3), z}, (V){(.29f + .11f * j) * k + rock, ey + .08f * sinf((j + 1) * PI / 3), z}, .028f, .028f, 4, ink);
        else
            part(&q, (V){.32f * k + rock, ey - .1f, z}, (V){.32f * k + rock, ey + .12f, z}, .1f, .08f, 6, ink);
        part(&q, (V){.46f * k + rock, ey - .32f, z - .02f}, (V){.56f * k + rock, ey - .32f, z - .02f}, .1f, .08f, 6, PINKISH);
        if (e->wind)
            part(&q, (V){.18f * k + rock, ey + .2f, z}, (V){.46f * k + rock, ey + .34f, z}, .03f, .03f, 4, ink);
    }
    for (int j = 0; j < 4; j++) {
        float a = -.24f + .12f * j, b = a + .12f, smile = calm || proud ? .16f : e->wind ? -.07f : .04f;
        part(&q, (V){a + rock, ey - .5f + smile * (a * a / .0576f - 1), z}, (V){b + rock, ey - .5f + smile * (b * b / .0576f - 1), z}, .03f, .03f, 4, ink);
    }
    aglow(first);
}
void mirrorBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    if (kind == BOTTLER)
        bottler(e, pos, t);
    else if (kind == GLIMMER)
        glimmer(e, pos, t);
    else
        tallMirror(e, pos, e->yaw, t);
}
