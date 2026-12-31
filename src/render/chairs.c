#include "dungeon.h"
#include "rig.h"
#include "thicket.h"

// A chair in every town, for whoever comes next. Nobody arranged it, so no two
// match. Each seat's top is half a pace up, which is where the traveler sits.
enum { TOP = 48 }; // In hundredths
#define SEAT (TOP / 100.f)
static void legs(const Stand *q, float wide, float back, Color c) {
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){wide * k, 0, .24f}, (V){(wide - .02f) * k, SEAT - .05f, .22f}, .05f, .045f, 5, c);
        part(q, (V){wide * k, 0, -.24f}, (V){(wide + .01f) * k, back, -.34f}, .05f, .04f, 5, c);
    }
}
static void cushion(const Stand *q, float r, Color c) {
    part(q, (V){0, SEAT - .06f, .02f}, (V){0, SEAT + .01f, .02f}, r, r * .86f, 9, c);
    part(q, (V){0, SEAT + .01f, .02f}, (V){0, SEAT + .025f, .02f}, .05f, .03f, 5, shade(c, .7f)); // The button
}
static void plank(const Stand *q, float side, float up, float ahead, float w, float h, float d, Color c) {
    V a = in(q, side - w, up - h, ahead - d), b = in(q, side + w, up - h, ahead - d), e = in(q, side + w, up - h, ahead + d), f = in(q, side - w, up - h, ahead + d);
    V A2 = a, B2 = b, E2 = e, F2 = f;
    A2.y = B2.y = E2.y = F2.y = in(q, 0, up + h, 0).y;
    quad(F2, E2, B2, A2, c);
    quad(a, b, e, f, shade(c, .6f));
    quad(f, e, E2, F2, shade(c, .92f));
    quad(b, a, A2, B2, shade(c, .86f));
    quad(e, b, B2, E2, shade(c, .78f));
    quad(a, f, F2, A2, shade(c, .78f));
}
// A thin board with two different sides. They need a gap, or they take turns
// being in front. The first color goes on the side away from the sitter.
static void board(const Stand *q, V a, V b, V c, V d, Color out, Color inside) {
    V m = in(q, 0, 0, 0), n = {(b.y - a.y) * (c.z - a.z) - (b.z - a.z) * (c.y - a.y), 0, (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)};
    float k = .016f / sqrtf(n.x * n.x + n.z * n.z);
    bool away = n.x * (a.x + c.x - 2 * m.x) + n.z * (a.z + c.z - 2 * m.z) > 0;
    if (away)
        k = -k;
    V e = {a.x + n.x * k, a.y, a.z + n.z * k}, f = {b.x + n.x * k, b.y, b.z + n.z * k}, g = {c.x + n.x * k, c.y, c.z + n.z * k},
      h = {d.x + n.x * k, d.y, d.z + n.z * k};
    if (away)
        quad(a, b, c, d, out), quad(h, g, f, e, inside);
    else
        quad(d, c, b, a, out), quad(e, f, g, h, inside);
}
static void card(const Stand *q, float up, float ahead) { // FOR WHOEVER'S NEXT, on a bit of string
    V a = in(q, -.15f, up - .07f, ahead), b = in(q, .15f, up - .08f, ahead), c = in(q, .15f, up + .08f, ahead), d = in(q, -.15f, up + .07f, ahead);
    quad(a, b, c, d, 0xfff4d8);
    for (int i = 0; i < 2; i++) {
        float y = up + .025f - .05f * i;
        V p = in(q, -.1f, y - .008f, ahead + .006f), r = in(q, .1f - .04f * i, y - .008f, ahead + .006f), s = in(q, .1f - .04f * i, y + .008f, ahead + .006f),
          t = in(q, -.1f, y + .008f, ahead + .006f);
        quad(p, r, s, t, 0x4a3f55);
    }
}
static void chairKind(const Stand *q, int k, bool tried) {
    switch (k) {
    case 1: // An apple crate, and a blanket off the mail saddle
        for (int i = 0; i < 3; i++) {
            plank(q, 0, .08f + .14f * i, .3f, .34f, .055f, .02f, 0xc9a070);
            plank(q, 0, .08f + .14f * i, -.3f, .34f, .055f, .02f, 0xb98f60);
            plank(q, .33f, .08f + .14f * i, 0, .02f, .055f, .3f, 0xb98f60);
            plank(q, -.33f, .08f + .14f * i, 0, .02f, .055f, .3f, 0xb98f60);
        }
        plank(q, 0, SEAT - .04f, 0, .37f, .03f, .34f, 0x9c4b46);
        plank(q, 0, .8f, -.36f, .34f, .3f, .03f, 0xc9a070);
        plank(q, 0, .8f, -.31f, .24f, .24f, .025f, 0x9c4b46);
        plank(q, 0, .8f, -.28f, .24f, .03f, .01f, 0xf2c86a);
        part(q, (V){.52f, 0, .1f}, (V){.52f, .12f, .1f}, .1f, .07f, 7, 0xd8453a); // One rolled out
        break;
    case 2: // The seat's a mill wheel, on a post
        part(q, (V){0, 0, 0}, (V){0, .1f, 0}, .34f, .28f, 9, 0x6a5a58);
        part(q, (V){0, .1f, 0}, (V){0, .4f, 0}, .08f, .08f, 7, 0xd99a3f);
        part(q, (V){0, .38f, 0}, (V){0, SEAT - .02f, 0}, .4f, .4f, 12, 0x8a6a4a);
        for (int i = 0; i < 12; i++) {
            float a = i * PI / 6;
            part(q, (V){.38f * sinf(a), .43f, .38f * cosf(a)}, (V){.48f * sinf(a), .43f, .48f * cosf(a)}, .045f, .035f, 4, 0xa97f55);
        }
        cushion(q, .32f, 0x3f8fa0);
        for (int i = -2; i <= 2; i++)
            part(q, (V){.13f * i, SEAT, -.33f}, (V){.17f * i, 1.12f - .03f * i * i, -.42f}, .03f, .026f, 4, 0xa97f55);
        part(q, (V){-.36f, 1.0f, -.41f}, (V){.36f, 1.0f, -.41f}, .045f, .045f, 5, 0x8a6a4a);
        break;
    case 3: { // Half a boat, on its end
        static const float wide[] = {.42f, .46f, .48f, .44f, .16f};
        for (int i = 0; i < 4; i++) {
            float y = .02f + .46f * i, t = y + .46f;
            float front = .16f - fmaxf(0, y - .64f) * .38f;
            float lip = .16f - fmaxf(0, t - .64f) * .38f;
            for (int j = -1; j <= 1; j += 2) {
                V a = in(q, wide[i] * j, y, front), b = in(q, wide[i + 1] * j, t, lip), c = in(q, .1f * j, t, -.46f), d = in(q, .1f * j, y, -.46f);
                Color c0 = i % 2 ? 0x3f8f8c : 0xe8dcc0;
                board(q, a, b, c, d, c0, shade(c0, .72f));
                part(q, (V){wide[i] * j, y, front}, (V){wide[i + 1] * j, t, lip}, .035f, .035f, 4, 0xb9774a);
            }
            V a = in(q, -.1f, y, -.46f), b = in(q, .1f, y, -.46f), c = in(q, .1f, t, -.46f), d = in(q, -.1f, t, -.46f);
            board(q, a, b, c, d, shade(0xe8dcc0, .8f), shade(0xe8dcc0, .6f));
        }
        plank(q, 0, SEAT - .1f, -.06f, .38f, .03f, .26f, 0xb9774a);
        cushion(q, .33f, 0xe0705a);
        break;
    }
    case 4: // A sledge, and a good deal of knitting
        for (int j = -1; j <= 1; j += 2) {
            part(q, (V){.3f * j, .04f, -.4f}, (V){.3f * j, .04f, .44f}, .035f, .035f, 5, 0xc0483e);
            part(q, (V){.3f * j, .04f, .44f}, (V){.3f * j, .26f, .6f}, .035f, .03f, 5, 0xc0483e);
            part(q, (V){.3f * j, .04f, -.24f}, (V){.3f * j, .4f, -.24f}, .035f, .035f, 4, 0x9a6a44);
            part(q, (V){.3f * j, .04f, .22f}, (V){.3f * j, .4f, .22f}, .035f, .035f, 4, 0x9a6a44);
            part(q, (V){.3f * j, .4f, -.3f}, (V){.3f * j, 1.1f, -.42f}, .04f, .04f, 5, 0x9a6a44);
            part(q, (V){.36f * j, .74f, -.34f}, (V){.36f * j, .7f, .2f}, .07f, .07f, 6, j > 0 ? 0xf2e6cc : 0x5f8fae);
        }
        plank(q, 0, SEAT - .07f, 0, .36f, .05f, .34f, 0x5f8fae);
        for (int i = 0; i < 5; i++)
            plank(q, 0, .6f + .12f * i, -.37f - .015f * i, .29f, .055f, .04f, i & 1 ? 0xf2e6cc : 0xc0483e);
        break;
    case 5: // A stump, with somewhere to put your arms
        part(q, (V){0, -.08f, 0}, (V){0, .14f, 0}, .52f, .4f, 9, 0x5a4334);
        part(q, (V){0, .14f, 0}, (V){0, SEAT - .02f, 0}, .4f, .38f, 9, 0x6d5140);
        part(q, (V){0, SEAT - .02f, 0}, (V){0, SEAT, 0}, .35f, .34f, 9, 0xd9b483);
        part(q, (V){0, SEAT, 0}, (V){0, SEAT + .008f, 0}, .2f, .19f, 9, 0xb98a5c);
        part(q, (V){0, .1f, -.36f}, (V){.03f, 1.24f, -.44f}, .3f, .16f, 7, 0x6d5140);
        for (int j = -1; j <= 1; j += 2) {
            part(q, (V){.3f * j, .3f, -.3f}, (V){.5f * j, .76f, -.02f}, .08f, .06f, 5, 0x6d5140);
            part(q, (V){.5f * j, .76f, -.02f}, (V){.47f * j, .8f, .28f}, .06f, .03f, 5, 0x6d5140);
            part(q, (V){.47f * j, .8f, .28f}, (V){.52f * j, .93f, .36f}, .09f, 0, 4, j > 0 ? 0xd98a3f : 0x7aa35a);
        }
        part(q, (V){.03f, 1.2f, -.44f}, (V){.1f, 1.48f, -.42f}, .15f, 0, 5, 0x7aa35a);
        break;
    case 6: // A soup barrel
        part(q, (V){0, 0, 0}, (V){0, .24f, 0}, .36f, .42f, 11, 0x9a6a44);
        part(q, (V){0, .24f, 0}, (V){0, SEAT - .08f, 0}, .42f, .4f, 11, 0xa9774e);
        part(q, (V){0, .1f, 0}, (V){0, .16f, 0}, .405f, .42f, 11, 0x4a4858);
        part(q, (V){0, SEAT - .1f, 0}, (V){0, SEAT, 0}, .37f, .3f, 9, 0xe8c46a); // Straw
        for (int i = -3; i <= 3; i++) {
            float a = PI + i * .36f, b = a + .34f, h = 1.2f - .035f * i * i;
            V p = in(q, .42f * sinf(a - .17f), .34f, .42f * cosf(a - .17f)), r = in(q, .42f * sinf(b - .17f), .34f, .42f * cosf(b - .17f)),
              s = in(q, .4f * sinf(b - .17f), h, .4f * cosf(b - .17f)), t = in(q, .4f * sinf(a - .17f), h, .4f * cosf(a - .17f));
            Color c = i & 1 ? 0xa9774e : 0x9a6a44;
            board(q, p, r, s, t, c, shade(c, .8f));
        }
        for (int j = -1; j <= 1; j += 2) { // The owl, looking over your head
            part(q, (V){.09f * j, 1.02f, -.38f}, (V){.09f * j, 1.02f, -.36f}, .075f, .075f, 8, 0xfff4d8);
            part(q, (V){.09f * j, 1.02f, -.365f}, (V){.09f * j, 1.02f, -.345f}, .03f, .03f, 6, 0x2a2438);
        }
        break;
    case 7: // A ferry seat. The oars came too
        legs(q, .32f, .98f, 0x7a5a48);
        plank(q, 0, SEAT - .04f, 0, .38f, .035f, .32f, 0x4aa8c9);
        for (int i = 0; i < 3; i++)
            plank(q, 0, .64f + .15f * i, -.32f - .01f * i, .34f, .05f, .025f, 0x4aa8c9);
        for (int j = -1; j <= 1; j += 2) {
            part(q, (V){.36f * j, SEAT, .06f}, (V){.42f * j, .66f, .06f}, .03f, .03f, 4, 0xd99a3f);
            part(q, (V){.3f * j, .9f, .34f}, (V){.72f * j, .3f, -.2f}, .028f, .028f, 4, 0xd9b483);
            part(q, (V){.72f * j, .3f, -.2f}, (V){.95f * j, .02f, -.46f}, .035f, .1f, 4, 0xd9b483);
        }
        break;
    case 8: { // Iron, and lovely and warm
        legs(q, .3f, 1.16f, 0x4a4858);
        plank(q, 0, SEAT - .04f, 0, .36f, .035f, .32f, 0x5f5c70);
        for (int i = -1; i <= 1; i++)
            part(q, (V){.16f * i, SEAT, -.3f}, (V){.16f * i, 1.12f, -.37f}, .025f, .025f, 4, 0x5f5c70);
        part(q, (V){-.34f, 1.14f, -.37f}, (V){.34f, 1.14f, -.37f}, .045f, .045f, 5, 0x5f5c70);
        part(q, (V){0, 1.14f, -.37f}, (V){0, 1.34f, -.38f}, .12f, 0, 5, 0xff9a5c);
        int first = nv;
        plank(q, 0, .11f, 0, .22f, .09f, .15f, 0xff8a4c); // The brick
        aglow(first);
        break;
    }
    case 9: { // Hushwater's idea of a chair
        static const Color soft[] = {0x8a72a8, 0xf0b8c8, 0x5f8fae, 0xf2e6cc, 0xb8b0ff};
        for (int i = 0; i < 7; i++) {
            float a = PI * .52f + i * PI * .16f;
            part(q, (V){.46f * sinf(a), .02f, .42f * cosf(a)}, (V){.44f * sinf(a), .3f, .4f * cosf(a)}, .22f, .17f, 7, soft[i % 5]);
            part(q, (V){.44f * sinf(a), .3f, .4f * cosf(a)}, (V){.42f * sinf(a), .58f, .4f * cosf(a)}, .19f, .12f, 7, soft[(i + 2) % 5]);
        }
        part(q, (V){0, 0, .04f}, (V){0, .26f, .04f}, .44f, .42f, 9, soft[2]);
        part(q, (V){0, .26f, .04f}, (V){0, SEAT, .04f}, .43f, .3f, 9, soft[1]);
        part(q, (V){0, .54f, -.34f}, (V){0, 1.0f, -.4f}, .24f, .16f, 7, soft[3]);
        break;
    }
    case 10: { // Driftwood and window
        for (int j = -1; j <= 1; j += 2) {
            part(q, (V){.36f * j, -.04f, .26f}, (V){.29f * j, SEAT - .04f, .2f}, .06f, .05f, 5, 0xb8aa98);
            part(q, (V){.36f * j, -.04f, -.22f}, (V){.31f * j, 1.3f, -.38f}, .065f, .04f, 5, 0xc9bca8);
            part(q, (V){.33f * j, .76f, -.3f}, (V){.4f * j, .7f, .26f}, .045f, .05f, 5, 0xb8aa98);
        }
        plank(q, 0, SEAT - .04f, 0, .36f, .035f, .32f, 0xc9bca8);
        part(q, (V){-.38f, 1.24f, -.38f}, (V){.4f, 1.3f, -.39f}, .055f, .045f, 5, 0xc9bca8);
        int first = nv;
        static const Color glass[] = {0x5fd0a0, 0x8ff0c0, 0x4fb8a0};
        for (int i = 0; i < 3; i++) {
            float x = -.27f + .19f * i;
            V a = in(q, x, .58f, -.32f), b = in(q, x + .17f, .58f, -.32f), c = in(q, x + .17f, 1.2f, -.37f), d = in(q, x, 1.2f, -.37f);
            quad(a, b, c, d, glass[i]);
        }
        aglow(first);
        break;
    }
    default: // Yellow, and exactly the right size
        legs(q, .3f, 1.12f, 0xf2c23e);
        plank(q, 0, SEAT - .06f, 0, .35f, .035f, .31f, 0xf2c23e);
        cushion(q, .3f, 0xf0b8c8);
        plank(q, 0, .72f, -.33f, .29f, .045f, .025f, 0xffdf7a);
        plank(q, 0, 1.02f, -.36f, .33f, .1f, .03f, 0xffdf7a);
        for (int j = -1; j <= 1; j++) // Three small suns
            part(q, (V){.18f * j, 1.02f, -.335f}, (V){.18f * j, 1.02f, -.315f}, .06f, .05f, 8, 0xff9a4e);
        if (!tried) { // Somebody left a pear
            part(q, (V){.16f, SEAT, .06f}, (V){.16f, SEAT + .1f, .06f}, .055f, .05f, 7, 0xb8cc5a);
            part(q, (V){.16f, SEAT + .1f, .06f}, (V){.16f, SEAT + .17f, .06f}, .05f, .02f, 7, 0xb8cc5a);
        }
        break;
    }
}
// The one for your own cottage: a bit of everybody's
void visitorsChair(void) {
    static const Color wood[] = {0xc0483e, 0x4aa8c9, 0xf2c23e, 0x6d5140}, slat[] = {0x5f8fae, 0xffdf7a, 0x7aa35a};
    Stand q = {{0, 0, 0}, sinf(PI), cosf(PI), 1.12f, 1};
    for (int i = 0; i < 4; i++) {
        float x = i & 1 ? .32f : -.32f;
        if (i < 2)
            part(&q, (V){x, 0, .26f}, (V){x * .94f, SEAT - .05f, .23f}, .055f, .05f, 6, wood[i]);
        else
            part(&q, (V){x, 0, -.25f}, (V){x * 1.05f, 1.18f, -.36f}, .055f, .045f, 6, wood[i]);
    }
    plank(&q, 0, SEAT - .05f, 0, .39f, .04f, .33f, 0xc9a070);
    cushion(&q, .34f, 0xe0705a);
    for (int i = 0; i < 3; i++)
        plank(&q, 0, .68f + .19f * i, -.315f - .017f * i, .31f, .065f, .025f, slat[i]);
    part(&q, (V){-.38f, 1.2f, -.36f}, (V){.38f, 1.2f, -.36f}, .05f, .05f, 6, 0xb8aa98);
    card(&q, .88f, -.27f);
}
// Room for the card on each, wherever the back is
static const struct {
    float up, ahead;
} cards[CHAIRS] = {{0, 0}, {.62f, .02f}, {.62f, .02f}, {.62f, .04f}, {.62f, .02f}, {.62f, .02f}, {.62f, .02f}, {.62f, .02f}, {.62f, .02f}, {.62f, .06f}, {.62f, .02f}, {.62f, .02f}};

void spareChair(int k, V at, float face, bool tried, bool taken) {
    Stand q = {at, sinf(face), cosf(face), 1, 1};
    chairKind(&q, k, tried || taken);
    if (!tried && !taken)
        card(&q, cards[k].up, cards[k].ahead);
}
// Orla's goes round, a bit one way and a bit the other, while you're on it
static float turning(const Game *g, int k) {
    return chairFace(k) + (k == 2 && !g->opt.steady ? 1.1f * sinf(g->poseTime * DT * .4f) : 0);
}
static void sitter(const Game *g, int k) {
    static Game you;
    Point c = chairPlace(k);
    float face = turning(g, k);
    you.p = g->p;
    you.p.x = c.x, you.p.z = c.z;
    you.p.riding = you.p.weapon = 0;
    you.p.yaw = face;
    you.page = PLAY;
    you.sitting = true;
    you.opt = g->opt;
    you.tick = g->tick;
    you.poseTime = g->poseTime;
    traveler(&you, (V){c.x, surface(g->p.area, c.x, c.z), c.z}, face);
}
void newsBubble(V at, float t) { // Somebody's got something to tell you
    float s = sinf(yaw), c = cosf(yaw);
    at.y += .05f * sinf(t * 2.4f);
    // Never bigger in the picture than it is from four metres away. News can wait
    // beside the lens without covering up whoever came to hear it.
    float k = fminf(1, sqrtf((at.x - eye.x) * (at.x - eye.x) + (at.y - eye.y) * (at.y - eye.y) + (at.z - eye.z) * (at.z - eye.z)) / 4);
    s *= k;
    c *= k;
#define FACE(X, Y, D) (V){at.x + (X) * c - (D) * s, at.y + (Y) * k, at.z - (X) * s - (D) * c}
    int first = nv;
    V rim[8]; // It always faces you, so it only needs a front
    for (int i = 0; i < 8; i++)
        rim[i] = FACE(.3f * cosf(i * PI / 4), .2f * sinf(i * PI / 4), 0);
    for (int i = 1; i < 7; i++)
        tri(rim[0], rim[i + 1], rim[i], 0xfff4d8);
    tri(FACE(-.12f, -.14f, 0), FACE(-.17f, -.34f, 0), FACE(.02f, -.17f, 0), 0xfff4d8);
    for (int i = -1; i <= 1; i++) {
        float up = .03f * fmaxf(0, sinf(t * 5 - i));
        V a = FACE(.13f * i - .035f, up - .035f, .02f), b = FACE(.13f * i + .035f, up - .035f, .02f), d = FACE(.13f * i + .035f, up + .035f, .02f),
          e = FACE(.13f * i - .035f, up + .035f, .02f);
        quad(e, d, b, a, 0xb0563c);
    }
    aglow(first);
#undef FACE
}
static float overHead(int site) {
    switch (site) {
    case RIME:
        return 3.3f;
    case RIVER_WARDEN:
        return 4.6f;
    case THORN_THRONE:
        return 4.2f;
    case POCKET:
        return 2.5f; // On a barrel
    case VELVET_MOLE:
        return 1.9f;
    case TOR_SITE:
    case FATHOM:
        return 2.1f;
    default:
        return 2.55f;
    }
}
void chairScene(const Game *g, bool portrait) {
    const Save *p = &g->p;
    int sat = chairSat(g);
    float t = g->poseTime * DT;
    if (!journeyDone(p))
        return;
    if (sat >= 0)
        sitter(g, sat);
    for (int k = 1; k < CHAIRS; k++) {
        const Site *s = sites + VISITOR_CHAIR + k;
        if (s->area != p->area || !inView(s->x, s->z, 1.4f) || dist(s->x - eye.x, s->z - eye.z) > 42)
            continue;
        V at = {s->x, surface(p->area, s->x, s->z), s->z};
        contact(p->area, at.x, at.z, .52f, .5f, 150);
        if (sat == k && k == 2) {
            spareChair(k, at, turning(g, k), false, true);
            continue;
        }
        static Still still[CHAIRS];
        unsigned look = 1 + chairTried(p, k) + 2 * (sat == k);
        if (!stillAgain(still + k, look)) {
            spareChair(k, at, chairFace(k), chairTried(p, k) && sat != k, sat == k);
            stillKeep(still + k);
        }
    }
    heardScene(g, t);
    if (portrait || g->page != PLAY)
        return;
    // Who's about changes a few times a minute, so only ask a few times a second
    static unsigned char here[NEWS_FOLK];
    static int count, area = -1;
    static uint32_t asked;
    if (area != p->area || (uint32_t)(g->tick - asked) > 15) {
        area = p->area, asked = g->tick, count = 0;
        for (int i = 0; i < NEWS_FOLK; i++) {
            int site = mateSite(p, newsSite(i));
            if (couldBeIn(site, area) && siteStands(g, site))
                here[count++] = i;
        }
    }
    for (int n = 0; n < count; n++) {
        int i = here[n], site = mateSite(p, newsSite(i));
        if (!hasNews(p, newsSite(i)) || (site != newsSite(i) && !siteStands(g, site)))
            continue;
        Site s = liveSite(g, site);
        float away = dist(s.x - eye.x, s.z - eye.z);
        if (s.area != p->area || away > 26 || away < 1.6f || !inView(s.x, s.z, 1))
            continue;
        V at = {s.x, 0, behindCounter(site, s.z)};
        if (site == POCKET)
            at.x -= 1.1f, at.z -= 1.1f;
        at.y = surface(p->area, s.x, s.z) + overHead(site);
        newsBubble(at, t + i);
    }
}
