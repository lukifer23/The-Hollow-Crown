#include "animal.h"
#include "joinery.h"
#include "dungeon.h"
#include "interface.h"
#include "shoal.h"
#include <stdio.h>

// Everything about fishing that isn't a fish: the tank, the stools, whoever's
// been on one for forty years, and the book.
enum { GLASSBLUE = 0x2f93b4, GLASSDEEP = 0x1d5f8a, SAND = 0xf0d9a0, TANKWOOD = 0x8a5a3a, TANKGOLD = 0xe2ae4c, WEED = 0x3f9a6a };
static const Guest oldHand = {4, 1, 5, 4, 2, FERRY_COAT | SITTING_DOWN};

static void face4(V a, V b, V c, V d, Color low, Color high) {
    quad3(a, b, c, d, low, low, high, high);
}
static void weed(V at, float tall, float t, Color c) {
    V last = at;
    int n = 5;
    for (int i = 1; i <= n; i++) {
        float u = i / (float)n;
        V next = {at.x + .07f * u * sinf(t * 1.3f + at.x * 5 + 3 * u), at.y + tall * u, at.z};
        limb(last, next, .03f * (1.1f - u), .03f * (1.05f - u) + .004f, 4, shade(c, .8f + .4f * u));
        if (i < n) {
            tri(next, (V){next.x + .09f, next.y + .06f, next.z}, (V){next.x, next.y + .07f, next.z}, shade(c, 1.1f));
            tri(next, (V){next.x - .09f, next.y + .03f, next.z}, (V){next.x, next.y + .06f, next.z}, c);
        }
        last = next;
    }
}
static void bubbles(V at, float rise, float t, int n) {
    for (int i = 0; i < n; i++) {
        float u = fmodf(t * .23f + i * (1.f / n) + at.x, 1);
        ball((V){at.x + .035f * sinf(t * 3 + i * 2), at.y + rise * u, at.z}, .012f + .014f * u, 0xdff7ff);
    }
}
// Everybody goes to and fro at their own speed, and nobody bumps into anybody.
static void swimmer(int kind, int lane, V mid, float half, float low, float high, float t) {
    bool eel = kind == AN_EEL || kind == SLIPPER_EEL, big = kind == GOT_AWAY;
    float speed = .16f + .02f * (lane * 7 % 5), u = t * speed + lane * 1.7f, reach = half - (big ? .42f : eel ? .3f : .2f);
    float x = mid.x + reach * sinf(u), along = cosf(u), turn = along > 0 ? PI / 2 : -PI / 2;
    turn *= easy(0, .3f, fabsf(along)); // Coming about, nose to the glass
    int row = lane * 3 % 7;
    float y = low + (high - low) * (row + .5f) / 7 + .025f * sinf(t * 1.1f + lane), z = mid.z + .3f * ((lane * 5 % 7) / 3.f - 1);
    if (kind == PANCAKE)
        y = low + .05f + .015f * sinf(t + lane);
    float size = big ? .62f : eel ? .36f : kind == RAINDROP || kind == LANTERN_GUPPY ? .2f : kind == MOON_CARP || kind == TOMORROW_TROUT ? .36f : .29f;
    Frame f = stood((V){x, y, z}, turn, size);
    drawFish(kind, &f, t + lane * 3, .28f * twoSpeeds(t, 3, 12, clamp(speed, 0, 1), lane));
}
void fishTank(const Game *g) {
    const Save *p = &g->p;
    const float x = -3.2f, z = -6.32f, half = 1.62f, low = .74f, high = 2.06f, front = z + .47f, back = z - .47f;
    float t = g->poseTime * DT;
    if (!inView(x, z, 2.2f))
        return;
    contact(BIG_ROOM, x, z + .1f, 1.7f, .6f, 150);
    // A stand with shells for handles
    box3(x, 0, z, half + .1f, .08f, .5f, shade(TANKWOOD, .7f));
    box3(x, .08f, z, half + .06f, .56f, .48f, TANKWOOD);
    box3(x, .64f, z, half + .14f, .07f, .55f, shade(TANKWOOD, 1.25f));
    for (int i = -1; i <= 1; i++) {
        box3(x + 1.06f * i, .14f, front + .012f, .48f, .44f, .012f, shade(TANKWOOD, 1.14f));
        ball((V){x + 1.06f * i, .5f, front + .045f}, .045f, 0xffe9d0);
    }
    int first = nv;
    face4((V){x - half, low, back}, (V){x + half, low, back}, (V){x + half, high, back}, (V){x - half, high, back}, GLASSDEEP, 0x57c0d4);
    for (int s = -1; s <= 1; s += 2)
        face4((V){x + s * half, low, back}, (V){x + s * half, low, front}, (V){x + s * half, high, front}, (V){x + s * half, high, back}, GLASSDEEP, GLASSBLUE);
    for (int i = 0; i < 5; i++) { // The light comes down in stripes
        float a = x - 1.3f + .62f * i + .08f * sinf(t * .4f + i);
        quad3((V){a, high, back + .01f}, (V){a + .2f, high, back + .01f}, (V){a + .02f, low + .1f, back + .012f}, (V){a - .3f, low + .1f, back + .012f}, 0x9fe6ea, 0x9fe6ea, 0x23688f, 0x23688f);
    }
    aglow(first);
    for (int i = 0; i < 8; i++) { // Sand, in drifts
        float a = x - half + half * i / 4, b = a + half / 4, u = low + .07f + .035f * sinf(i * 1.9f), v = low + .07f + .035f * sinf((i + 1) * 1.9f);
        face4((V){a, low, front - .01f}, (V){b, low, front - .01f}, (V){b, v, front - .01f}, (V){a, u, front - .01f}, shade(SAND, .8f), SAND);
        face4((V){a, u, front - .01f}, (V){b, v, front - .01f}, (V){b, v + .03f, back}, (V){a, u + .03f, back}, SAND, shade(SAND, 1.05f));
    }
    // A castle, because there's always a castle. Nobody's living in it
    float cx = x + .95f, cz = z - .16f;
    box3(cx, low + .05f, cz, .24f, .3f, .15f, 0xc4a7cf);
    box3(cx, low + .06f, cz + .155f, .07f, .17f, .01f, 0x3a3350);
    for (int s = -1; s <= 1; s += 2) {
        taper(cx + .25f * s, low + .04f, cz, .11f, .1f, .5f, 8, 0xd8bfe0);
        taper(cx + .25f * s, low + .54f, cz, .14f, 0, .2f, 8, 0xe0705a);
        ball((V){cx + .25f * s, low + .4f, cz + .1f}, .03f, 0xffe08a);
    }
    for (int i = -1; i <= 1; i++)
        box3(cx + .1f * i, low + .35f, cz + .1f, .03f, .06f, .03f, 0xc4a7cf);
    // Here lies half a boat, and a chest with bubbles in it
    float bx = x - .75f, bz = z - .1f;
    for (int i = 0; i < 4; i++)
        limb((V){bx - .3f + .14f * i, low + .08f, bz - .14f}, (V){bx - .34f + .15f * i, low + .42f - .05f * i, bz - .02f}, .025f, .016f, 5, 0x7a5236);
    limb((V){bx - .42f, low + .1f, bz}, (V){bx + .22f, low + .14f, bz}, .05f, .035f, 6, 0x6a442c);
    box3(bx + .42f, low + .05f, bz + .16f, .1f, .09f, .07f, 0xa8683a);
    limb((V){bx + .32f, low + .16f, bz + .1f}, (V){bx + .52f, low + .16f, bz + .1f}, .06f, .06f, 7, 0xc47f48);
    ball((V){bx + .42f, low + .15f, bz + .2f}, .035f, TANKGOLD);
    bubbles((V){bx + .42f, low + .2f, bz + .16f}, high - low - .26f, t, 5);
    for (int i = 0; i < 6; i++) {
        static const float at[] = {-1.5f, -1.32f, -.18f, .42f, 1.4f, 1.52f};
        weed((V){x + at[i], low + .06f, z - .3f + .12f * (i % 3)}, .5f + .13f * (i * 5 % 4), t, i % 2 ? WEED : 0x77b84e);
    }
    detail = dist(x - eye.x, z - eye.z) < 3.4f ? .62f : .45f;
    int lane = 0;
    for (int k = 0; k < FISH_KINDS; k++)
        if (fishBest(p, k))
            swimmer(k, lane++, (V){x, 0, z + .08f}, half, low + .2f, high - .12f, t);
    detail = 1;
    if (!lane) // Not empty. There's a sign
        box3(x - .1f, low + .5f, z, .42f, .2f, .02f, 0xfff1d0);
    // The frame, the lid and two lamps
    for (int s = -1; s <= 1; s += 2) {
        box3(x + s * half, low - .02f, front, .04f, high - low + .05f, .04f, TANKGOLD);
        box3(x + s * half, low - .02f, back, .04f, high - low + .05f, .04f, shade(TANKGOLD, .8f));
        taper(x + .8f * s, high + .15f, z, .12f, .2f, .12f, 9, 0x4d8f7a);
    }
    box3(x, low - .04f, front, half + .03f, .045f, .045f, TANKGOLD);
    box3(x, high, z, half + .06f, .09f, .52f, shade(TANKWOOD, 1.15f));
    box3(x, high + .02f, front + .04f, half + .06f, .04f, .02f, TANKGOLD);
    first = nv;
    for (int i = 0; i < 2; i++) { // The shine that says there's glass
        float a = x - 1.25f + 1.9f * i, w = i ? .05f : .1f;
        quad3((V){a, low + .25f, front + .004f}, (V){a + w, low + .25f, front + .004f}, (V){a + w + .33f, high - .12f, front + .004f}, (V){a + .33f, high - .12f, front + .004f}, 0x5fb4c8, 0x5fb4c8, 0xd8f6fa, 0xd8f6fa);
    }
    aglow(first);
    glowPool(BIG_ROOM, x, z + 1.5f, 1.9f, 110, 0x7fe0f0);
}
// A stool, a tin, a sign, and a rod in the crook of a stick
static void anglersStool(V at, float yaw_, float t, bool taken) {
    Frame f = stood(at, yaw_, 1);
    for (int i = 0; i < 3; i++) {
        float a = i * 2.1f;
        rod(&f, (V){.2f * sinf(a), -.04f, .2f * cosf(a)}, (V){.12f * sinf(a), .44f, .12f * cosf(a)}, .032f, .028f, 5, 0x7a5236);
    }
    rod(&f, (V){0, .43f, 0}, (V){0, .5f, 0}, .24f, .25f, 11, 0xc98f58);
    rod(&f, (V){0, .5f, 0}, (V){0, .54f, 0}, .22f, .17f, 11, 0xd9573f);
    V tin = to(&f, (V){.48f, 0, .1f});
    taper(tin.x, tin.y, tin.z, .1f, .1f, .15f, 9, 0x8fb0b8);
    taper(tin.x, tin.y + .15f, tin.z, .085f, .085f, .008f, 9, 0x5a3a2c);
    rod(&f, (V){.45f, .15f, .1f}, (V){.5f + .02f * sinf(t * 3), .23f, .12f}, .016f, .013f, 5, 0xf09a9a); // Hello
    if (taken)
        return;
    rod(&f, (V){-.42f, -.05f, .35f}, (V){-.42f, .5f, .35f}, .024f, .02f, 5, 0x7a5236);
    rod(&f, (V){-.48f, .05f, -.2f}, (V){-.36f, 1.25f, 1.7f}, .03f, .01f, 5, 0xebac52);
    rod(&f, (V){-.36f, 1.25f, 1.7f}, (V){-.36f, .1f, 1.85f + .04f * sinf(t)}, .006f, .006f, 3, 0xe9efde);
    // A fish on a post. It's pointing at the water, in case of doubt
    rod(&f, (V){.95f, -.1f, .2f}, (V){.95f, 1.24f, .2f}, .045f, .04f, 6, 0x7a5236);
    Frame s = joint(&f, (V){.95f, 1.36f, .24f}, -PI / 2, .04f * sinf(t * .7f), 0);
    s = (Frame){s.o, {s.x.x * .7f, s.x.y * .7f, s.x.z * .7f}, {s.y.x * .7f, s.y.y * .7f, s.y.z * .7f}, {s.z.x * .7f, s.z.y * .7f, s.z.z * .7f}};
    detail = .6f;
    drawFish(A_TROUT, &s, 0, 0);
    detail = 1;
}
// Somebody's been round the edge with a saw. It's very neat, for a fish
void holeInTheIce(float t) {
    const FishingSpot *k = fishingSpots + ICE_WATER - BELL_WATER;
    float x = k->x + 4.7f, z = k->z, y = k->level + .012f;
    if (!inView(x, z, 3.4f))
        return;
    enum { N = 26 };
    V at[3][N + 1];
    for (int i = 0; i <= N; i++) {
        float a = 2 * PI * i / N, r = 1 + .05f * sinf(i % N * 2.7f);
        for (int j = 0; j < 3; j++)
            at[j][i] = (V){x + (.98f + .2f * j) * r * cosf(a), y + (j == 1 ? .07f : 0), z + (2.55f + .22f * j) * r * sinf(a)};
    }
    for (int i = 0; i < N; i++) {
        tri3((V){x, y, z}, at[0][i], at[0][i + 1], 0x16587c, 0x2a86a6, 0x2a86a6);
        quad3(at[0][i], at[0][i + 1], at[1][i + 1], at[1][i], 0x8fdcf0, 0x8fdcf0, 0xf6fdff, 0xf6fdff);
        quad3(at[1][i], at[1][i + 1], at[2][i + 1], at[2][i], 0xf6fdff, 0xf6fdff, 0xc4ecf6, 0xc4ecf6);
    }
    for (int i = 0; i < 7; i++) { // Leftovers
        float a = i * 1.9f, u = x + (1.5f + .16f * (i % 3)) * cosf(a), v = z + (3.1f + .2f * (i % 2)) * sinf(a);
        taper(u, y - .02f, v, .16f, .12f, .17f, 5, i % 2 ? 0xd9f4fb : 0xaee4f2);
    }
    for (int i = 0; i < 3; i++) {
        float a = t * .3f + 2 * i;
        quad3((V){x + .3f * cosf(a) - .2f, y + .006f, z + 1.2f * sinf(a)}, (V){x + .3f * cosf(a), y + .006f, z + 1.2f * sinf(a) - .03f}, (V){x + .3f * cosf(a) + .2f, y + .006f, z + 1.2f * sinf(a)}, (V){x + .3f * cosf(a), y + .006f, z + 1.2f * sinf(a) + .03f}, 0x6fc4dc, 0x9fe0ee, 0x6fc4dc, 0x9fe0ee);
    }
}
void fishingStools(const Game *g) {
    float t = g->poseTime * DT;
    int a = g->p.area;
    if (a == SPINE)
        holeInTheIce(t);
    for (int i = 0; i < SPOTS; i++) {
        const FishingSpot *k = fishingSpots + i;
        const Site *s = sites + k->site;
        if (k->area != a || !tackleOpen(&g->p, k->site) || !inView(s->x, s->z, 2) || dist(s->x - eye.x, s->z - eye.z) > 48)
            continue;
        float side = 1.15f; // Beside you, so that it's never in the way
        V at = {s->x + side * cosf(k->yaw), 0, s->z - side * sinf(k->yaw)};
        at.y = ground(at.x, at.z);
        contact(a, at.x, at.z, .3f, .3f, 130);
        anglersStool(at, k->yaw, t, g->page == ANGLING);
    }
}
void fathomsPitch(const Game *g) {
    const Site *s = sites + FATHOM;
    float t = g->poseTime * DT;
    if (g->p.area != FIELD || !inView(s->x, s->z, 2.4f) || dist(s->x - eye.x, s->z - eye.z) > 44)
        return;
    V at = {s->x, ground(s->x, s->z), s->z};
    anglersStool(at, 0, t, true);
    figure(g, oldHand, (V){at.x, at.y + .02f, at.z}, 0, 5, 88);
    // The rod's been in the water since before you were born
    V hand = {at.x + .3f, at.y + .85f, at.z + .4f}, tip = {at.x + .5f, at.y + 1.7f + .02f * sinf(t * 1.3f), at.z + 2.4f};
    limb(hand, tip, .03f, .01f, 6, 0xebac52);
    limb(tip, (V){tip.x + .1f, -.25f, tip.z + 1.1f}, .006f, .006f, 3, 0xe9efde);
    // A flask, a bucket with nothing in it, and a sandwich that's being saved
    V b = {at.x - .75f, at.y, at.z + .15f};
    taper(b.x, b.y, b.z, .16f, .21f, .3f, 10, 0x4d8fb4);
    taper(b.x, b.y + .3f, b.z, .225f, .225f, .03f, 10, 0xe8eef0);
    taper(b.x, b.y + .29f, b.z, .185f, .185f, .02f, 10, 0x8fd2e4);
    taper(b.x - .1f, b.y, b.z - .5f, .07f, .06f, .26f, 8, 0xd9573f);
    taper(b.x - .1f, b.y + .26f, b.z - .5f, .055f, .045f, .07f, 8, 0xf4ead8);
    // Forty years of notches, on a board
    limb((V){at.x + 1.05f, at.y - .1f, at.z - .2f}, (V){at.x + 1.05f, at.y + 1.05f, at.z - .2f}, .045f, .04f, 6, 0x7a5236);
    box3(at.x + 1.05f, at.y + .72f, at.z - .26f, .34f, .42f, .03f, 0xd9b483);
    for (int i = 0; i < 40 && dist(eye.x - at.x, eye.z - at.z) < 9; i++) // Too thin to see from the green
        box3(at.x + 1.32f - .026f * (i % 20) - .008f * (i % 20 / 5), at.y + .98f - .13f * (i / 20), at.z - .293f, .005f, .05f, .003f, 0x5c3a2c);
}
// The book has a window in it, and whoever you're reading about swims past.
void fishPage(const Game *g) {
    float t = g->poseTime * DT;
    int k = g->row;
    bool known = fishBest(&g->p, k);
    eye = (V){0, 90, 0};
    yaw = pitch = 0;
    int first = nv;
    face4((V){-5, 87.2f, 4}, (V){6, 87.2f, 4}, (V){6, 92.6f, 4}, (V){-5, 92.6f, 4}, 0x1b4f7e, 0x66cbd8);
    for (int i = 0; i < 6; i++) {
        float a = -.6f + .95f * i + .14f * sinf(t * .4f + i);
        quad3((V){a, 92.6f, 3.98f}, (V){a + .4f, 92.6f, 3.98f}, (V){a - .3f, 88.4f, 3.97f}, (V){a - 1, 88.4f, 3.97f}, 0xa6ecee, 0xa6ecee, 0x24608c, 0x24608c);
    }
    for (int i = 0; i < 9; i++) {
        float a = -1 + .5f * i, u = 88.95f + .06f * sinf(i * 1.7f), v = 88.95f + .06f * sinf((i + 1) * 1.7f);
        face4((V){a, 88, 3.4f}, (V){a + .5f, 88, 3.4f}, (V){a + .5f, v, 3.6f}, (V){a, u, 3.6f}, shade(SAND, .7f), SAND);
    }
    for (int i = 0; i < 5; i++)
        weed((V){.35f + .62f * i + .2f * (i % 2), 88.9f, 3.45f}, .55f + .16f * (i * 5 % 4), t, i % 2 ? WEED : 0x77b84e);
    bubbles((V){2.15f, 89, 3.1f}, 2, t, 5);
    detail = 1;
    bool eel = k == AN_EEL || k == SLIPPER_EEL, flat = k == PANCAKE || k == FLYING_PLAICE;
    float turn = -PI / 2 - .3f + .45f * sinf(t * .6f), size = eel ? .92f : k == GOT_AWAY ? 1.22f : k == UMBRELLA_BREAM ? .98f : 1.1f;
    Frame f = stood((V){1.02f, 90.1f + .035f * sinf(t * 1.1f) - (k == UMBRELLA_BREAM ? .16f : 0), 2.75f}, turn, size);
    if (flat)
        f = joint(&f, (V){0, 0, 0}, 0, .12f, .75f);
    int from = nv;
    drawFish(k, &f, t, .22f * sinf(t * 3.4f));
    if (!known) // Only a shape, till you've met
        for (int i = from; i < nv; i++)
            verts[i].r = 24, verts[i].g = 62, verts[i].b = 96;
    aglow(first);
}
void fishBook(const Game *g) {
    const Save *p = &g->p;
    int k = g->row, best = fishBest(p, k);
    const Fish *f = fishes + k;
    char line[96];
#if defined(__APPLE__)
    if (TOUCH_UI) {
        int rows=appleDisplay.minTap>60 ? 3:4, pitch=240/rows;
        int first=touchList(k,FISH_KINDS,rows,k-1);
        appleDisplay.list.pitch=pitch;
        panel(16,12,264,291);
        icon(28,21,26,I_FISH,TEAL);
        label(62,21,1,GOLD,"Fish");
        label(163,27,0,TEAL,"%d of %d",fishKnown(p),FISH_KINDS);
        for (int i=0;i<rows;++i) {
            int n=first+i,y=59+pitch*i,cm=fishBest(p,n),center=y+pitch/2;
            const char *name=cm ? fishes[n].name : "Unknown";
            touchBox(22,y+1,246,pitch-2,7,n==k ? SELECTED:0x1c2c42,242);
            icon(30,center-13,26,I_FISH,cm ? TEAL:MUTED);
            drawText(64,center-12,0,n==k?GOLD:cm?CREAM:MUTED,name,cm?155:190);
            if (cm) label(224,center-12,0,TEAL,"%d",cm);
            touchRegion(22,y,246,pitch,n,0,0);
            char tag[80];
            snprintf(tag,sizeof tag,"%d. %s%s",n+1,name,n==k?", selected":"");
            touchName(tag);
        }
        rect(271,60,4,238,SELECTED,255);
        rect(271,60+first*238/FISH_KINDS,4,rows*238/FISH_KINDS,GOLD,255);
        panel(16,308,608,96);
        label(32,313,1,best?GOLD:MUTED,"%s",best?f->name:"Not yet");
        if (best) label(336,318,0,TEAL,"%d cm",best);
        if (p->year&YEAR_TURNS)
            label(425,318,0,plump(p,k)?GOLD:MUTED,"Biggest in %s",seasonNames[fishSeason(k)]);
        drawText(32,350,0,CREAM,best?f->landed:f->hint,576);
        const char *advice=g->notice ? g->msg : !best ? fishWhen(p,k,line,sizeof line) :
                           k<OLD_FISH ? "Good with honey, or in soup" : "In your tank, and very happy";
        drawText(32,375,0,g->notice?GOLD:best?MUTED:TEAL,advice,576);
        touchButton(16,411,176,60,k<FISH_KINDS/2 ? "Next ten":"First ten",R);
        touchButton(199,411,232,60,"Show me",A);
        touchButton(438,411,186,60,"Back",B);
        return;
    }
#endif
    panel(16, 12, 262, 322);
    icon(28, 21, 26, I_FISH, TEAL);
    label(62, 24, 1, GOLD, "Fish");
    label(176, 28, 0, TEAL, "%d of %d", fishKnown(p), FISH_KINDS);
    int top = k / 10 * 10;
    for (int i = 0; i < 10; i++) {
        int n = top + i, y = 62 + 26 * i;
        bool has = fishBest(p, n);
        if (n == k)
            rect(22, y - 1, 250, 25, SELECTED, 255);
        icon(28, y + 1, 21, I_FISH, has ? TEAL : MUTED);
        label(56, y + 2, 0, has ? n == k ? GOLD : CREAM : MUTED, "%s", has ? fishes[n].name : "? ? ?");
        if (has)
            label(240, y + 2, 0, MUTED, "%d", fishBest(p, n));
    }
    panel(16, 340, 608, 128);
    label(32, 348, 1, best ? GOLD : MUTED, "%s", best ? f->name : "Not yet");
    if (best)
        label(348, 354, 0, TEAL, "%d cm", best);
    label(32, 386, 0, CREAM, "%s", best ? f->landed : f->hint);
    label(32, 411, 0, best ? MUTED : TEAL, "%s", k < OLD_FISH && best ? "Good with honey, or in soup" : best ? "In your tank, and very happy" : fishWhen(p, k, line, sizeof line));
    if (p->year & YEAR_TURNS) // After the wheel goes round. On the right, where there's room
        label(430, 354, 0, plump(p, k) ? GOLD : MUTED, "Biggest in %s", seasonNames[fishSeason(k)]);
    label(-320, 440, 0, CREAM, "Up / Down     L1 / R1  Page %d of 2     A  Show me     B  Back", k / 10 + 1);
}
