#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "animal.h"
#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"
#if defined(__APPLE__)
#include "DFPoseClock.h"
#endif

// Wings and Weather. The Weather Round is a long way over Hop Hill, on top of
// all the cloud. The Airing Cupboard is in the fifth heap along.
enum {
    FLUFFY = 0xfffaf4, FLUFFLIT = 0xffffff, FLUFFDIM = 0xd9dff2, FLUFFPINK = 0xffe3e0, SKYWOOD = 0x6fa8d6, SKYDARK = 0x4a7fb4, BRASSY2 = 0xf0b84a, HONEYED = 0xd99a5a, HONEYDARK = 0xa86f3c, GOOSEBILL = 0xffa03c, GOOSEDIM = 0xe3e6f0,
    TARTAN = 0xd9503f, TARTANLIT = 0xfff0d8, SPIKY = 0x7a5a44, SPIKEDARK = 0x553c30, SNOUTY = 0xe9c69a, INKED = 0x2a2438, APRON = 0x9fc4ee, PINNY = 0xe46a7a
};
static const float UP_HERE = 70;
static const Color labelInk[WIND_LABELS] = {0xffc83c, 0x5a9fe0, 0x9fdcf0, 0x9a97b0};
static const char *const labelName[WIND_LABELS] = {"SUN", "RAIN", "SNOW", "FOG"};

static float fleck(int i) {
    const float v = sinf(i * 53.17f + 1.3f) * 43758.547f;
    return v - floorf(v);
}
static void sided(V a, V b, V c, V d, Color front) {
    quad(a, b, c, d, front); // You can see it from both sides
}
static V aloft(WindSpot s) {
    return (V){s.x, UP_HERE + s.y, s.z};
}
// ---- Creatures
static void flyingGoose(V m, float yaw, float t, float flap, Color scarf) {
    const Stand s = {m, sinf(yaw), cosf(yaw), 1, 1};
    const float w = .75f * sinf(t * 7 + flap);
    part(&s, (V){0, 0, -.55f}, (V){0, .04f, .4f}, .2f, .27f, 7, FLUFFY);
    part(&s, (V){0, .04f, .3f}, (V){0, .2f, .95f}, .14f, .09f, 6, FLUFFY);
    part(&s, (V){0, .2f, .9f}, (V){0, .22f, 1.16f}, .13f, .09f, 6, FLUFFY);
    part(&s, (V){0, .2f, 1.14f}, (V){0, .17f, 1.38f}, .06f, .015f, 5, GOOSEBILL);
    part(&s, (V){0, .02f, .62f}, (V){0, .1f, .8f}, .16f, .16f, 7, scarf);
    part(&s, (V){.1f, .1f, .6f}, (V){.2f, .16f + .06f * sinf(t * 9), -.1f}, .05f, .02f, 4, scarf);
    part(&s, (V){0, 0, -.5f}, (V){0, .05f, -.85f}, .14f, .03f, 5, GOOSEDIM);
    for (int k = -1; k <= 1; k += 2) {
        const V a = in(&s, .2f * k, .1f, .28f), b = in(&s, .2f * k, .1f, -.3f), c = in(&s, .95f * k, .12f + .7f * w, -.24f), d = in(&s, .95f * k, .12f + .7f * w, .24f), e = in(&s, 1.6f * k, .12f + w, -.12f);
        sided(a, d, c, b, FLUFFY);
        sided(d, e, c, c, GOOSEDIM);
    }
}
static void standingGoose(V m, float yaw, float t, float size, bool shut) {
    const Stand s = {m, sinf(yaw), cosf(yaw), size, 1};
    const float bob = .02f * sinf(t * 2);
    for (int k = -1; k <= 1; k += 2) {
        part(&s, (V){.1f * k, .02f, .06f}, (V){.1f * k, .3f, 0}, .03f, .03f, 4, GOOSEBILL);
        part(&s, (V){.1f * k, .02f, .02f}, (V){.1f * k, .02f, .2f}, .05f, .07f, 4, GOOSEBILL);
        part(&s, (V){.24f * k, .5f + bob, .2f}, (V){.25f * k, .52f + bob, -.34f}, .13f, .05f, 6, GOOSEDIM);
        ball(in(&s, .085f * k, 1.06f + bob, .3f), (shut ? .018f : .03f) * size, INKED);
    }
    part(&s, (V){0, .46f + bob, -.32f}, (V){0, .48f + bob, .24f}, .22f, .25f, 8, FLUFFY);
    part(&s, (V){0, .5f + bob, -.32f}, (V){0, .62f + bob, -.56f}, .15f, .03f, 5, FLUFFY);
    part(&s, (V){0, .55f + bob, .2f}, (V){0, .98f + bob, .24f}, .12f, .08f, 7, FLUFFY);
    part(&s, (V){0, 1 + bob, .12f}, (V){0, 1.04f + bob, .32f}, .11f, .1f, 7, FLUFFLIT);
    part(&s, (V){0, 1 + bob, .34f}, (V){0, .98f + bob, .54f}, .055f, .02f, 5, GOOSEBILL);
}
static void hedgehog(V m, float yaw, float t, float size, bool shut) {
    const Stand s = {m, sinf(yaw), cosf(yaw), size, 1};
    const float nod = .015f * sinf(t * 3);
    part(&s, (V){0, .2f, -.26f}, (V){0, .22f, .14f}, .14f, .24f, 8, SPIKY);
    part(&s, (V){0, .2f, .12f}, (V){0, .17f + nod, .4f}, .17f, .03f, 7, SNOUTY);
    ball(in(&s, 0, .18f + nod, .42f), .035f * size, INKED);
    for (int k = 0; k < 13; k++) {
        const float a = -1.3f + .52f * (k % 6), z = -.24f + .16f * (k / 5);
        part(&s, (V){.19f * sinf(a), .2f + .19f * cosf(a), z}, (V){.33f * sinf(a), .2f + .33f * cosf(a), z - .1f}, .05f, .008f, 3, k % 2 ? SPIKEDARK : SPIKY);
    }
    for (int k = -1; k <= 1; k += 2) {
        ball(in(&s, .075f * k, .27f + nod, .27f), (shut ? .014f : .028f) * size, INKED);
        ball(in(&s, .14f * k, .33f, .14f), .05f * size, SNOUTY);
        part(&s, (V){.12f * k, .02f, .1f}, (V){.12f * k, .14f, .08f}, .045f, .04f, 4, SNOUTY);
    }
}
static Color sunlit(Color c) { // It does its own shading, so it's never the color of a rock
    const float d = .42f + .58f * day;
    const int r = (int)((c >> 16) * (d - .06f * (1 - day))), g = (int)((c >> 8 & 255) * d), b = (int)((c & 255) * fminf(1, d + .16f * (1 - day)));
    return (Color)r << 16 | (Color)g << 8 | (Color)b;
}
static void band(float x, float z, float low, float high, float r, float q, int n, Color c) { // Only just shaded, all the way round
    for (int i = 0; i < n; i++) {
        const float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        quad((V){x + r * sinf(a), low, z - r * cosf(a)}, (V){x + r * sinf(b), low, z - r * cosf(b)}, (V){x + q * sinf(b), high, z - q * cosf(b)}, (V){x + q * sinf(a), high, z - q * cosf(a)}, shade(c, .96f + .04f * sinf(a + b)));
    }
}
static void puff(float x, float y, float z, float r, int n) { // Lilac underneath, pink round the middle, and white where the sun is
    band(x, z, y - .75f * r, y - .15f * r, .62f * r, r, n, sunlit(0xc3cdf0));
    band(x, z, y - .15f * r, y + .34f * r, r, .92f * r, n, sunlit(0xe3def4));
    band(x, z, y + .34f * r, y + .74f * r, .92f * r, .6f * r, n, sunlit(0xfbeef0));
    band(x, z, y + .74f * r, y + .94f * r, .6f * r, 0, n, sunlit(0xffffff));
}
static void fluff(V c, float r, const Color col[3]) { // Somebody's cheek, or their elbow
    band(c.x, c.z, c.y - .85f * r, c.y - .3f * r, .5f * r, .96f * r, 9, col[0]);
    band(c.x, c.z, c.y - .3f * r, c.y + .3f * r, .96f * r, .96f * r, 9, col[1]);
    band(c.x, c.z, c.y + .3f * r, c.y + .78f * r, .96f * r, .56f * r, 9, col[2]);
    band(c.x, c.z, c.y + .78f * r, c.y + .95f * r, .56f * r, 0, 9, col[2]);
}
static void wisp(V m, float yaw, float size, float t, bool crying, bool apron) { // Somebody who's a cloud
    const Stand s = {{m.x, m.y + .05f * size * sinf(t * 1.7f), m.z}, sinf(yaw), cosf(yaw), size, 1};
    static const float puffs[][4] = {{0, .1f, 0, .46f}, {.42f, .02f, -.02f, .32f}, {-.42f, .04f, -.02f, .33f}, {.2f, .36f, -.06f, .32f}, {-.2f, .38f, -.06f, .3f}, {0, .02f, -.34f, .34f}};
    static const Color dry[] = {0xd9e0f6, 0xf4f1fa, 0xffffff}, wet[] = {0x7f9fd0, 0x9fc0e8, 0xc4def6};
    const int first = nv;
    for (int i = 0; i < COUNT(puffs); i++)
        fluff(in(&s, puffs[i][0], puffs[i][1], puffs[i][2]), puffs[i][3] * size * (1 + .02f * sinf(t * 2 + i)), crying ? wet : dry);
    aglow(first);
    for (int k = -1; k <= 1; k += 2) {
        ball(in(&s, .15f * k, .2f, .42f), .055f * size, INKED);
        ball(in(&s, .165f * k, .225f, .465f), .018f * size, FLUFFLIT);
        ball(in(&s, .29f * k, .08f, .385f), .06f * size, 0xffb3ba);
    }
    part(&s, (V){-.06f, crying ? .05f : .08f, .46f}, (V){0, crying ? .08f : .05f, .475f}, .014f, .014f, 4, INKED);
    part(&s, (V){0, crying ? .08f : .05f, .475f}, (V){.06f, crying ? .05f : .08f, .46f}, .014f, .014f, 4, INKED);
    if (apron) {
        sided(in(&s, -.26f, -.02f, .47f), in(&s, .26f, -.02f, .47f), in(&s, .33f, -.44f, .4f), in(&s, -.33f, -.44f, .4f), APRON);
        sided(in(&s, -.12f, -.14f, .485f), in(&s, .12f, -.14f, .485f), in(&s, .12f, -.3f, .462f), in(&s, -.12f, -.3f, .462f), PINNY);
        part(&s, (V){-.47f, -.04f, .1f}, (V){-.26f, -.03f, .44f}, .02f, .02f, 4, PINNY);
        part(&s, (V){.47f, -.04f, .1f}, (V){.26f, -.03f, .44f}, .02f, .02f, 4, PINNY);
        for (int k = -1; k <= 1; k += 2) // Three hundred years, and never lost the glasses
            for (int i = 0; i < 8; i++) {
                const float a = 2 * PI * i / 8, b = 2 * PI * (i + 1) / 8;
                part(&s, (V){.15f * k + .1f * sinf(a), .2f + .1f * cosf(a), .485f}, (V){.15f * k + .1f * sinf(b), .2f + .1f * cosf(b), .485f}, .013f, .013f, 3, BRASSY2);
            }
    }
    if (crying)
        for (int k = 0; k < 5; k++) {
            const float u = fmodf(t * .9f + k * .2f, 1);
            const V d = in(&s, -.36f + .18f * k, -.3f - 1.1f * u, .1f * (k % 2));
            limb(d, (V){d.x, d.y + .13f * size, d.z}, .028f * size, .006f, 4, 0x6fb4ee);
        }
}
static void picnicRug(V m, float yaw, float wave, float t) { // It's tartan, and there's nearly a whole picnic on it
    const Stand s = {m, sinf(yaw), cosf(yaw), 1, 1};
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 4; j++) {
#define RUG(u, v) in(&s, -1.2f + .4f * (u), .06f + wave * .13f * sinf(t * 3 + (u) + .6f * (v)) + wave * .05f * dist((u) - 3, (v) - 2), -.8f + .4f * (v))
            sided(RUG(i, j), RUG(i, j + 1), RUG(i + 1, j + 1), RUG(i + 1, j), (i + j) % 2 ? TARTAN : TARTANLIT);
#undef RUG
        }
    part(&s, (V){.62f, .08f, .3f}, (V){.62f, .36f, .3f}, .2f, .24f, 8, HONEYED);
    part(&s, (V){.42f, .38f, .3f}, (V){.82f, .38f, .3f}, .02f, .02f, 4, HONEYDARK);
    for (int k = 0; k < 3; k++)
        ball(in(&s, -.75f + .2f * k, .16f + .02f * (k % 2), .42f), .09f, k % 2 ? 0xd9503f : 0xf2c988);
}
static void smallLabel(V m, float yaw, int which, float size) { // On a bit of string
    const Stand s = {m, sinf(yaw), cosf(yaw), size, 1};
    sided(in(&s, -.34f, .17f, 0), in(&s, .3f, .17f, 0), in(&s, .3f, -.17f, 0), in(&s, -.34f, -.17f, 0), TARTANLIT);
    sided(in(&s, .3f, .17f, 0), in(&s, .46f, 0, 0), in(&s, .46f, 0, 0), in(&s, .3f, -.17f, 0), TARTANLIT);
    for (int side = -1; side <= 1; side += 2) {
        const float z = .02f * side;
        if (which == RACE_LABEL) {
            ball(in(&s, -.05f, 0, z), .085f * size, labelInk[which]);
            for (int i = 0; i < 8; i++)
                part(&s, (V){-.05f + .1f * sinf(i * .785f), .1f * cosf(i * .785f), z}, (V){-.05f + .15f * sinf(i * .785f), .15f * cosf(i * .785f), z}, .014f, .008f, 3, labelInk[which]);
        } else if (which == BLANKET_LABEL)
            for (int i = 0; i < 3; i++)
                part(&s, (V){-.19f + .14f * i, -.09f + .03f * (i % 2), z}, (V){-.16f + .14f * i, .1f, z}, .035f, .006f, 5, labelInk[which]);
        else if (which == GOOSE_LABEL)
            for (int i = 0; i < 3; i++)
                part(&s, (V){-.05f - .13f * sinf(i * 1.047f), -.13f * cosf(i * 1.047f), z}, (V){-.05f + .13f * sinf(i * 1.047f), .13f * cosf(i * 1.047f), z}, .016f, .016f, 3, 0x5fb4dc);
        else
            for (int i = 0; i < 3; i++)
                part(&s, (V){-.22f + .04f * (i % 2), -.08f + .08f * i, z}, (V){.12f + .04f * (i % 2), -.08f + .08f * i, z}, .018f, .018f, 3, labelInk[which]);
    }
}

// ---- Up there
static void mound(const float *h, int i) { // A great big heap of it. They're soft
    const float r = h[3], tall = h[1] + 3, low = UP_HERE - 3;
    const int first = nv;
    band(h[0], h[2], low, low + .8f * tall, .85f * r, .55f * r, 9, sunlit(0xcfd4f0));
    static const float tiers[][3] = {{.16f, .74f, .46f}, {.45f, .6f, .43f}, {.72f, .36f, .4f}}; // How high, how far out, how fat
    static const int many[] = {6, 5, 3};
    for (int k = 0; k < 3; k++)
        for (int j = 0; j < many[k]; j++) {
            const float a = 2 * PI * (j + .5f * k) / many[k] + i, fat = r * (tiers[k][2] + .1f * (fleck(i * 31 + k * 7 + j) - .5f));
            puff(h[0] + r * tiers[k][1] * sinf(a), low + tall * tiers[k][0], h[2] + r * tiers[k][1] * cosf(a), fat, 8);
        }
    puff(h[0], low + tall - .36f * r, h[2], .4f * r, 9);
    aglow(first);
}
static void cloudSea(void) {
    static const float ring[] = {0, 22, 48, 80, 120, 200};
    const int first = nv;
    for (int k = 0; k < 5; k++)
        for (int i = 0; i < 20; i++) {
            const float a = 2 * PI * i / 20, b = 2 * PI * (i + 1) / 20;
#define SEA(q, n) ((V){ring[q] * sinf(n), UP_HERE - 1.6f + 1.3f * sinf(3 * (n) + (q)) * ((q) > 0), ring[q] * cosf(n)})
            const Color c = sunlit((i * 7 + k * 5) % 3 ? 0xe6e6f6 : (i + k) % 2 ? 0xf6ebf2 : 0xdce0f4);
            quad(SEA(k, a), SEA(k, b), SEA(k + 1, b), SEA(k + 1, a), c);
#undef SEA
        }
    for (int i = 0; i < 46; i++) { // And lumps in it
        const float a = i * 2.4f, d = 15 * sqrtf(i + 1), x = d * sinf(a), z = d * cosf(a), r = 3 + 3.4f * fleck(i + 300);
        if (dist(x, z + 92) > 9)
            puff(x, UP_HERE - 1.7f, z, r, 7);
    }
    aglow(first);
}
static void gate(float t) { // Somebody's left a balloon tied up. It makes a very good starting line
    const V m = aloft(windGate);
    for (int side = -1; side <= 1; side += 2) {
        const V b = {m.x + 4.6f * side * .86f, m.y + .3f * sinf(t + side), m.z + 4.6f * side * -.5f};
        for (int k = 0; k < 3; k++)
            limb((V){b.x, b.y - 1.1f + .8f * k, b.z}, (V){b.x, b.y - .3f + .8f * k, b.z}, (float[]){.45f, 1.05f, 1.1f}[k], (float[]){1.05f, 1.1f, .35f}[k], 10, k % 2 ? TARTANLIT : side < 0 ? TARTAN : 0x5a9fe0);
        taper(b.x, b.y - 2.4f, b.z, .3f, .38f, .45f, 8, HONEYED);
        for (int k = 0; k < 4; k++)
            limb((V){b.x + .3f * sinf(k * 1.57f), b.y - 2, b.z + .3f * cosf(k * 1.57f)}, (V){b.x + .42f * sinf(k * 1.57f), b.y - 1.05f, b.z + .42f * cosf(k * 1.57f)}, .02f, .02f, 3, HONEYDARK);
    }
    V last = {m.x - 3.3f, m.y + .9f, m.z + 1.9f};
    for (int i = 1; i <= 8; i++) { // Bunting
        const float u = i / 8.f, sag = -3 * u * (1 - u);
        const V next = {m.x - 3.3f + 6.6f * u, m.y + .9f + sag, m.z + 1.9f - 3.8f * u};
        limb(last, next, .02f, .02f, 3, HONEYDARK);
        sided(last, next, (V){.5f * (last.x + next.x), .5f * (last.y + next.y) - .55f, .5f * (last.z + next.z)}, (V){.5f * (last.x + next.x), .5f * (last.y + next.y) - .55f, .5f * (last.z + next.z)}, (Color[]){0xffc83c, 0xe46a7a, 0x6fbcd0}[i % 3]);
        last = next;
    }
}
static void hoop(int k, float t, int how) { // Nothing yet, the next one, or been through
    const V m = aloft(windRings[k]);
    const WindSpot a = k ? windRings[k - 1] : windGate, b = k + 1 < RACE_RINGS ? windRings[k + 1] : windGate;
    const float yaw_ = atan2f(b.x - a.x, b.z - a.z), s = sinf(yaw_), c = cosf(yaw_), r = 4.1f * (how == 1 ? 1 + .04f * sinf(t * 5) : 1);
    const int first = nv;
    for (int i = 0; i < 12; i++) {
        const float u = 2 * PI * i / 12 + .3f * t;
        const V q = {m.x + r * sinf(u) * c, m.y + r * cosf(u), m.z - r * sinf(u) * s};
        const float fat = i % 2 ? .92f : .74f;
        static const Color rings[3][3] = {{0xc9d2f0, 0xeee9f8, 0xffffff}, {0xf0a030, 0xffc83c, 0xffe9a8}, {0x8fd0ac, 0xb6e8c8, 0xe6fbee}};
        fluff(q, fat, (Color[]){sunlit(rings[how][0]), sunlit(rings[how][1]), sunlit(rings[how][2])});
    }
    aglow(first);
}
static void cupboardDoor(const Game *g, float t) {
    const bool open = g->p.winds & LABEL_GOT << HANKY_LABEL;
    const V m = {windGoals[GO_CUPBOARD].x, UP_HERE + windGoals[GO_CUPBOARD].y, windGoals[GO_CUPBOARD].z};
    for (int i = 0; i < 12; i++) { // A round blue door, in the front of a cloud
        const float a = 2 * PI * i / 12, b = 2 * PI * (i + 1) / 12;
        quad((V){m.x, m.y, m.z}, (V){m.x + 3.1f * sinf(b), m.y + 3.1f * cosf(b), m.z}, (V){m.x + 3.1f * sinf(a), m.y + 3.1f * cosf(a), m.z}, m, i % 2 ? SKYWOOD : 0x7fb6e2);
        limb((V){m.x + 3.2f * sinf(a), m.y + 3.2f * cosf(a), m.z - .1f}, (V){m.x + 3.2f * sinf(b), m.y + 3.2f * cosf(b), m.z - .1f}, .34f, .34f, 6, SKYDARK);
    }
    ball((V){m.x + 1.9f, m.y - .1f, m.z - .3f}, .3f, BRASSY2);
    box3(m.x, m.y + 1.1f, m.z - .16f, 1.35f, .6f, .06f, TARTANLIT);
    for (int k = 0; k < 6; k++) // Something in very old, very neat handwriting
        limb((V){m.x + 1 - .36f * k, m.y + 1.42f + .08f * (k % 2), m.z - .26f}, (V){m.x + .84f - .36f * k, m.y + 1.36f - .08f * (k % 2), m.z - .26f}, .035f, .035f, 3, SKYDARK);
    int first = nv;
    for (int side = -1; side <= 1; side += 2)
        ball((V){m.x + 4.1f * side, m.y + 1.6f, m.z - .8f}, .42f + .03f * sinf(t * 4 + side), 0xffe08a);
    aglow(first);
    if (!open)
        for (int i = 0; i < 9; i++) { // It's all fog in there
            const float a = i * 2.4f + .1f * t, r = 2.9f * sqrtf(i / 9.f);
            ball((V){m.x + r * sinf(a), m.y + r * cosf(a), m.z - 1.3f - .4f * sinf(t * .8f + i)}, 1.2f, i % 2 ? 0xd3d8e6 : 0xe4e8f2);
        }
}
static void stuckOnes(const Game *g, float t) {
    const unsigned w = g->p.winds;
    if (!(w & LABEL_GOT << BLANKET_LABEL)) {
        V m = aloft(windGoals[GO_BLANKET]);
        m.y += .4f * sinf(t * .9f) - .6f;
        const float turn = .3f * t;
        picnicRug(m, turn, 1, t);
        hedgehog((V){m.x - .35f * cosf(turn), m.y + .1f, m.z + .35f * sinf(turn)}, turn + .4f, t, 1.4f, false);
        hedgehog((V){m.x + .1f * cosf(turn) - .5f * sinf(turn), m.y + .1f, m.z - .1f * sinf(turn) - .5f * cosf(turn)}, turn - .5f, t + 2, 1.4f, true);
        smallLabel((V){m.x, m.y - .55f, m.z}, turn, BLANKET_LABEL, 1.5f);
    }
    if (!(w & LABEL_GOT << GOOSE_LABEL)) { // Up on the weathercock, not looking
        const V m = aloft(windGoals[GO_GOOSE]);
        limb((V){m.x, m.y - 4, m.z}, (V){m.x, m.y - .5f, m.z}, .11f, .09f, 6, 0x5a5f78);
        for (int k = 0; k < 4; k++) {
            limb((V){m.x, m.y - 1.2f, m.z}, (V){m.x + 1.2f * sinf(k * 1.571f), m.y - 1.2f, m.z + 1.2f * cosf(k * 1.571f)}, .05f, .05f, 4, 0x5a5f78);
            ball((V){m.x + 1.25f * sinf(k * 1.571f), m.y - 1.2f, m.z + 1.25f * cosf(k * 1.571f)}, .13f, BRASSY2);
        }
        limb((V){m.x - .8f, m.y - .45f, m.z}, (V){m.x + .8f, m.y - .45f, m.z}, .07f, .07f, 5, BRASSY2);
        standingGoose((V){m.x + .04f * sinf(t * 21), m.y - .4f, m.z}, -2.2f, t, 1.4f, true);
        smallLabel((V){m.x - .7f, m.y - .85f, m.z - .1f}, -2.2f + .2f * sinf(t * 2), GOOSE_LABEL, 1.5f);
    }
    if (!(w & LABEL_GOT << HANKY_LABEL)) {
        const V m = aloft(windGoals[GO_HANKY]);
        wisp(m, atan2f(eye.x - m.x, eye.z - m.z), 1.5f, t, true, false);
        smallLabel((V){m.x + 1.5f, m.y - .2f + .1f * sinf(t * 2), m.z}, atan2f(eye.x - m.x, eye.z - m.z), HANKY_LABEL, 1.5f);
    }
}
static void homeward(float t) { // The top of the hill, sticking out
    const WindSpot *h = windGoals + GO_HOME;
    limb((V){h->x, UP_HERE - 6, h->z}, (V){h->x, UP_HERE - .4f, h->z}, 7, 4.2f, 13, 0x7cc46a);
    limb((V){h->x, UP_HERE - .5f, h->z}, (V){h->x, UP_HERE + 5.6f, h->z}, .14f, .09f, 6, FLUFFY);
    V from = {h->x, UP_HERE + 5.4f, h->z};
    for (int i = 0; i < 5; i++) {
        const V to = {from.x + .95f, from.y - .14f * i + .12f * sinf(t * 3 - i), from.z + .16f * sinf(t * 2.2f - i)};
        limb(from, to, .52f - .07f * i, .45f - .07f * i, 8, i % 2 ? FLUFFY : TARTAN);
        from = to;
    }
}
static void behindThem(const WindTrip *w, int who, V m, float t) { // Everybody leaves something different
    if (w->speed < 5)
        return;
    const float s = sinf(w->yaw), c = cosf(w->yaw), more = clamp(w->swoop / 8 + (w->flap ? .5f : 0) + .35f, 0, 1);
    const int first = nv;
    for (int i = 0; i < 16; i++) {
        const float u = fmodf(fleck(i) + t * (.7f + .3f * fleck(i + 20)), 1), back = 1.6f + 8 * u, side = (fleck(i + 40) - .5f) * (1 + 2.2f * u), high = .7f + (fleck(i + 60) - .5f) * (.8f + 1.4f * u) - .8f * u, r = more * .2f * (1 - u) * (.6f + .8f * fleck(i + 80));
        const V q = {m.x - s * back + c * side, m.y + high, m.z - c * back - s * side};
        if (r < .02f)
            continue;
        if (who == KIND_PARCEL) // Stamps
            sided((V){q.x - r, q.y + r, q.z}, (V){q.x + r, q.y + r * .8f, q.z}, (V){q.x + r, q.y - r, q.z}, (V){q.x - r, q.y - r * .8f, q.z}, (Color[]){0xd9503f, 0x5a9fe0, 0x7cc46a, 0xf0b84a}[i % 4]);
        else if (who == KIND_RUSTY) {
            const float a = t * 5 + i;
            sided((V){q.x - r * 1.3f * cosf(a), q.y, q.z}, (V){q.x, q.y + r, q.z + r * sinf(a)}, (V){q.x + r * 1.3f * cosf(a), q.y, q.z}, (V){q.x, q.y - r, q.z - r * sinf(a)}, (Color[]){0xe0612f, 0xf0a13a, 0xc9402f, 0xf2c24a}[i % 4]);
        } else if (who == KIND_NAN || who == ON_CINDER)
            limb((V){q.x, q.y - r, q.z}, (V){q.x, q.y + r, q.z}, r * .7f, .01f, 5, i % 3 ? 0xffb23c : 0xffe08a);
        else if (who == KIND_SLEET)
            for (int k = 0; k < 3; k++)
                limb((V){q.x - r * sinf(k * 1.05f), q.y - r * cosf(k * 1.05f), q.z}, (V){q.x + r * sinf(k * 1.05f), q.y + r * cosf(k * 1.05f), q.z}, .015f, .015f, 3, 0xffffff);
        else
            ball(q, r * .8f, who == KIND_FIZZ ? i % 2 ? 0xc4ecf7 : 0xe9d6ff : i % 2 ? 0xe9f4ff : 0xbfdcf5);
    }
    if (who == KIND_NAN || who == KIND_SLEET || who == ON_CINDER)
        aglow(first);
    if (w->swoop > 4) // Whoosh
        for (int i = 0; i < 9; i++) {
            const float u = fmodf(fleck(i + 200) + t * 2.6f, 1), a = i * .7f, x = 2.7f * sinf(a), y = 1 + 2.2f * cosf(a), z = 9 - 19 * u;
            limb((V){m.x + c * x + s * z, m.y + y, m.z - s * x + c * z}, (V){m.x + c * x + s * (z - 2.4f), m.y + y, m.z - s * x + c * (z - 2.4f)}, .004f, .03f * clamp((w->swoop - 4) / 5, 0, 1) * sinf(PI * u), 3, FLUFFLIT);
        }
}
static void onTheirBack(const Game *g, V m, float t) { // And anybody you've found
    const WindTrip *w = &g->winds;
    const float s = sinf(w->yaw), c = cosf(w->yaw);
    if (w->aboard & 1u << BLANKET_LABEL) {
        hedgehog((V){m.x - .75f * s + .16f * c, m.y + 1.38f, m.z - .75f * c - .16f * s}, w->yaw + .3f, t, .7f, false);
        hedgehog((V){m.x - .75f * s - .18f * c, m.y + 1.38f, m.z - .75f * c + .18f * s}, w->yaw - .3f, t + 1, .7f, true);
    }
    if (w->aboard & 1u << GOOSE_LABEL)
        standingGoose((V){m.x - 1.15f * s, m.y + 1.1f, m.z - 1.15f * c}, w->yaw, t, .75f, true);
    if (w->aboard & 1u << HANKY_LABEL)
        wisp((V){m.x - .4f * s + 2.9f * c, m.y + 2 + .2f * sinf(t * 2), m.z - .4f * c - 2.9f * s}, w->yaw + .5f, .8f, t, false, false);
}
static void pointer(const Game *g, V m, float t) { // Where to, on a bit of nothing
    const WindSpot q = goalSpot(g);
    const V to = {q.x - m.x, UP_HERE + q.y - m.y, q.z - m.z};
    const float d = dist(dist(to.x, to.z), to.y);
    if (d < 9)
        return;
    const V a = {m.x + 2 * to.x / d * .55f, m.y + 3.82f + .06f * sinf(t * 4) + .5f * to.y / d, m.z + 2 * to.z / d * .55f}, tail = {a.x - .8f * to.x / d, a.y - .8f * to.y / d, a.z - .8f * to.z / d}, tip = {a.x + .55f * to.x / d, a.y + .55f * to.y / d, a.z + .55f * to.z / d};
    const int first = nv;
    limb(tail, a, .08f, .08f, 6, 0xffd66e);
    limb(a, tip, .26f, .01f, 7, 0xffc83c);
    aglow(first);
}
bool roundUp(const Game *g) {
    return (g->page == ROUND_PAGE || g->page == COUNT_PAGE);
}
static void upInTheSaddle(const Game *g, float t) { // You, and whoever you came with
    const WindTrip *w = &g->winds;
    const int who = w->night.stage ? w->pick : lastFlyer(&g->p);
    const V m = {w->x, UP_HERE + w->y, w->z};
    RenderAge left=w->loop;
#if defined(__APPLE__)
    left+=appleDisplay.air.loop;
#endif
    const float loop = left ? 2 * PI * (1 - (float)left / LOOP_TICKS) : 0;
    if (who != ON_CINDER)
        drakeCoat(postCoat(who));
    bellwingGrown(true);
    drakePitch(w->dive - loop);
#if defined(__APPLE__)
    float landing=w->night.stage==NIGHT_PERCH ? clamp((w->night.age-appleDisplay.air.night-23)/18,0,1) : 0;
    float flap=(w->flap+appleDisplay.air.flap)/FLAP_TICKS;
    V perch=m;
    perch.y+=.12f*sinf(t*1.6f)*(1-landing);
    dfDrakeCruise(perch,w->yaw,t,1.3f,flap,w->bank,w->climb,w->dive,landing,-1);
#else
    if (w->night.stage == NIGHT_PERCH) {
        float age = w->night.age;
        drakeTouchdown(m,w->yaw,age/60.f,1.3f,w->bank,clamp((age-23)/18,0,1));
    } else
        drakeAloft((V){m.x, m.y + .12f * sinf(t * 1.6f), m.z}, w->yaw, t, 1.3f, w->flap ? (float)w->flap / FLAP_TICKS : clamp(w->climb / 14, 0, 1) * fmodf(1 - t * 1.4f + 40 * floorf(t), 1), w->bank, 0, -1);
#endif
    drakePitch(0);
    skyRider(g, drakeSaddle());
    bellwingGrown(cinderGrown(&g->p));
    drakeCoat(NULL);
    behindThem(w, who, m, t);
    if (!w->loop)
        onTheirBack(g, m, t);
    if (!w->loop && !w->night.stage)
        pointer(g, m, t);
}

void weatherRound(const Game *g) {
    const WindTrip *w = &g->winds;
    const float t = renderPose(g) * DT;
    if (w->night.stage) {
        mailScene(g, t);
        if (w->night.stage == NIGHT_FLY || w->night.stage == NIGHT_FIGHT ||
            (w->night.stage == NIGHT_PERCH && !w->night.relay))
            upInTheSaddle(g, t);
        return;
    }
    if (w->peak.here) {
        peakScene(g, t);
        if (g->page == ROUND_PAGE)
            upInTheSaddle(g, t);
        return;
    }
    if (g->p.peak & PEAK_ASKED)
        grumblingHeap(g, t);
    static Still sea, heaps[CLOUD_HEAPS]; // They don't go anywhere. Only the light changes, a little at a time
    const float now = day;
    const unsigned look = 1 + (unsigned)lrintf(day * 10);
    day = (look - 1) / 10.f;
    if (!stillAgain(&sea, look)) {
        cloudSea();
        stillKeep(&sea);
    }
    for (int i = 0; i < CLOUD_HEAPS; i++)
        if (inView(cloudHeaps[i][0], cloudHeaps[i][2], cloudHeaps[i][3] + 6) && !stillAgain(heaps + i, look)) {
            mound(cloudHeaps[i], i);
            stillKeep(heaps + i);
        }
    day = now;
    homeward(t);
    if (roostBuilt(&g->p) && g->winds.goal == GO_ROOST) {
        // Six warm landing lights under a pitched roof, open to both sides.
        V m = aloft(windGoals[GO_ROOST]);
        for (int side = -1; side <= 1; side += 2) {
            V eave = {m.x + side*5.5f, m.y + 3.1f, m.z};
            limb(eave, (V){m.x, m.y + 6.9f, m.z}, .31f, .31f, 7, 0xd95332);
            limb(eave, (V){eave.x, m.y - 5.6f, m.z}, .18f, .23f, 7, 0x884728);
            for (int j = 0; j < 3; j++) {
                V lamp = {eave.x, m.y + 2 - j * 2.5f, m.z};
                limb(lamp, (V){lamp.x, lamp.y - 1, lamp.z}, .39f, .42f, 6, 0xffd267);
            }
        }
    }
    cupboardDoor(g, t);
    stuckOnes(g, t);
    gate(t);
    crossSky(g, t);
    for (int k = 0; k < RACE_RINGS; k++)
        if (inView(windRings[k].x, windRings[k].z, 6))
            hoop(k, t, w->racing != GEESE_RUN ? 0 : k == w->ring ? 1 : k < w->ring ? 2 : 0);
    float face = 0;
    for (int k = 0; k < 3; k++) { // The Thursday Geese. They go round every Thursday
        const bool flying = w->racing == GEESE_RUN || (w->course == GEESE_RUN && w->done);
        const float lead = flying ? w->flown : 0, along = fmaxf(0, lead - 2.4f * (k > 0));
        WindSpot s = geeseAt(along, &face);
        if (!flying)
            s = (WindSpot){windGate.x + 6.5f * sinf(t * .5f + .5f * k), windGate.y + 5 + .4f * k, windGate.z + 6.5f * cosf(t * .5f + .5f * k)}, face = t * .5f + .5f * k + PI / 2;
        const float side = k == 1 ? 1.9f : k == 2 ? -1.9f : 0;
        V m = aloft(s);
        m.x += side * cosf(face), m.z -= side * sinf(face);
        flyingGoose(m, face, t, k * 1.1f, (Color[]){0xd9503f, 0x5a9fe0, 0xf0b84a}[k]);
        if (!k && !(g->p.winds & LABEL_GOT << RACE_LABEL))
            smallLabel((V){m.x, m.y - .55f, m.z}, face + PI / 2, RACE_LABEL, 1.2f);
    }
    upInTheSaddle(g, t);
}

// ---- Back down on the hill
void windBoardUp(void) { // It was behind the hut. Auntie Billow kept meaning to put it back
    const V m = {6.9f, 0, 5.1f};
    for (int s = -1; s <= 1; s += 2)
        limb((V){m.x + .5f * s, 0, m.z + .35f * s}, (V){m.x + .5f * s, 1.95f, m.z + .35f * s}, .07f, .06f, 6, HONEYDARK);
    const Stand s = {{m.x, 0, m.z}, sinf(-2.53f), cosf(-2.53f), 1, 1};
    sided(in(&s, -.62f, 1.7f, .06f), in(&s, .62f, 1.7f, .06f), in(&s, .62f, .85f, .06f), in(&s, -.62f, .85f, .06f), SKYWOOD);
    for (int k = 0; k < WIND_FLYERS - 1; k++) { // A peg for each of them
        const V q = in(&s, -.48f + .19f * k, 1.36f - .12f * (k % 2), .12f);
        ball(q, .075f, postCoat(k)[0]);
        limb((V){q.x, q.y + .06f, q.z}, (V){q.x, q.y + .17f, q.z}, .02f, .006f, 3, postCoat(k)[0]);
    }
    limb((V){m.x - .5f, 1.935f, m.z - .35f}, (V){m.x - .5f, 2.03f, m.z - .35f}, .3f, .03f, 8, TARTAN);
    limb((V){m.x + .5f, 1.92f, m.z + .35f}, (V){m.x + .1f, 2.1f, m.z + .07f}, .035f, .03f, 5, HONEYDARK);
    taper(m.x + .1f, 1.72f, m.z + .07f, .16f, .07f, .24f, 9, BRASSY2);
}
void windHillScene(const Game *g, float t) {
    const Save *p = &g->p;
    if (!(p->winds & WINDS_ASKED))
        return;
    windBoardUp();
    contact(HOP_HILL, 6.9f, 5.1f, .7f, .5f, 100);
    if (p->winds & LABEL_GOT << BLANKET_LABEL) {
        const float face = g->page == TALK && g->dialog == PICNICKERS ? 1.1f + PI : atan2f(p->x - 8.4f, p->z + 4.9f), near = dist(p->x - 8.4f, p->z + 4.9f) < 5;
        picnicRug((V){8.6f, 0, -4.9f}, .3f, 0, t);
        hedgehog((V){8.1f, .08f, -4.5f}, near ? face : -1.2f, t, 1.35f, false);
        hedgehog((V){8.2f, .08f, -5.3f}, near ? face + .2f : -1.9f, t + 2, 1.35f, false);
        if (g->page == TALK && g->dialog == PICNICKERS)
            noteFace(g, PICNICKERS, (V){8.1f, .3f, -4.6f}, true);
    }
    if (p->winds & LABEL_GOT << GOOSE_LABEL) {
        contact(HOP_HILL, 8.6f, .4f, .45f, .4f, 120);
        const float near = dist(p->x - 8.6f, p->z - .4f) < 5;
        standingGoose((V){8.6f, 0, .4f}, g->page == TALK && g->dialog == WOBBLE ? 1.35f + PI : near ? atan2f(p->x - 8.6f, p->z - .4f) : -1.4f + .2f * sinf(t * .3f), t, 1.15f, false);
        if (g->page == TALK && g->dialog == WOBBLE)
            noteFace(g, WOBBLE, (V){8.6f, 1.1f, .4f}, true);
    }
    if (p->peak & PEAK_ASKED)
        stormPost(g, t);
    if (g->page == WING_PAGE && flyerAsks(p, g->winds.pick)) { // Come down for a look at you
        const int who = g->winds.pick;
        if (who != ON_CINDER)
            drakeCoat(postCoat(who));
        bellwingGrown(true);
        drake((V){9.6f, 0, 8.6f}, -2.3f + .1f * sinf(t * .7f), t * .8f, 1.3f, 0, 0, who == ON_CINDER ? finerOn(p, BELLWING_PLACE) : -1);
        bellwingGrown(cinderGrown(p));
        drakeCoat(NULL);
        contact(HOP_HILL, 9.6f, 8.6f, 1.3f, 1.1f, 140);
    }
}

// ---- The Airing Cupboard
void airingRoom(void) {
    static const Decor decor = {0xd4e2f6, 0xb9cdee, 0x9ab6e2, 0xd6e2f4};
    const float W = 6, D = 5;
    roomShell(&decor, W, D);
    papered(W, D, 0xcfdff6, 0xe8f1ff);
    doorway2(W, D, AIRING);
    // One enormous chest of drawers
    box3(0, 0, 4.42f, 4.8f, .22f, .5f, HONEYDARK);
    box3(0, .22f, 4.45f, 4.75f, 1.75f, .46f, HONEYED);
    box3(0, 1.97f, 4.42f, 4.9f, .12f, .55f, HONEYDARK);
    for (int i = 0; i < WIND_LABELS; i++) {
        const float x = -3.6f + 2.4f * i;
        box3(x, .5f, 3.97f, 1.02f, 1.12f, .03f, 0xe6ae6c);
        box3(x, .56f, 3.93f, .92f, 1, .02f, 0xf0c084);
        for (int s = -1; s <= 1; s += 2)
            ball((V){x + .3f * s, .84f, 3.85f}, .08f, BRASSY2);
        box3(x, 1.24f, 3.905f, .42f, .24f, .012f, HONEYDARK); // Where a label goes
    }
    for (int i = 0; i < 9; i++) { // Folded, and put on top. Some of it's still a bit damp
        const float x = -4.2f + 1.05f * i;
        for (int k = 0; k < 2 + i % 3; k++)
            box3(x + .04f * (k % 2), 2.1f + .16f * k, 4.45f, .4f, .13f, .3f, (Color[]){FLUFFLIT, 0xbfdcf5, 0xffe3b0, 0xd8d2f0, FLUFFPINK}[(i + 2 * k) % 5]);
    }
    // Odds and ends
    box3(5.35f, 0, .6f, .42f, .72f, .78f, HONEYED);
    box3(5.35f, .72f, .6f, .47f, .07f, .84f, HONEYDARK);
    box3(4.92f, .14f, .6f, .02f, .48f, .66f, 0xf0c084);
    ball((V){4.86f, .4f, .6f}, .07f, BRASSY2);
    // Two washing lines, with yesterday on them
    for (int row = 0; row < 2; row++) {
        const float z = row ? .3f : -2.4f, from = row ? -5.9f : -5.9f, to = row ? 4 : 1.8f;
        V last = {from, 3, z};
        for (int i = 1; i <= 8; i++) {
            const float u = i / 8.f;
            const V next = {from + (to - from) * u, 3 - 1.3f * u * (1 - u), z};
            limb(last, next, .015f, .015f, 3, SKYDARK);
            if (i > 1 && i < 8) {
                const float x = .5f * (last.x + next.x), y = .5f * (last.y + next.y), wide = .36f, drop = .5f + .16f * ((i + row) % 3);
                const Color c = (Color[]){0xbfe0ff, FLUFFLIT, 0xffd66e, 0xd8d2f0, 0xffc0d0}[(i + 2 * row) % 5];
                sided((V){x - wide, y, z}, (V){x + wide, y, z}, (V){x + wide * .94f, y - drop, z}, (V){x - wide * .94f, y - drop, z}, c);
                for (int s = -1; s <= 1; s += 2)
                    box3(x + .24f * s, y - .06f, z, .025f, .13f, .03f, HONEYED);
            }
            last = next;
        }
    }
    // A boiler, which is just some of the sunshine in a tin
#if defined(__APPLE__)
    dfInteriorFixture(-4.51f,.39f,-3.26f,4.06f,0xffb25a,.96f,0);
#endif
    limb((V){-5, 0, -3.7f}, (V){-5, 1.55f, -3.7f}, .62f, .62f, 12, 0xd98a4a);
    limb((V){-5, 1.55f, -3.7f}, (V){-5, 1.95f, -3.7f}, .62f, .16f, 12, 0xe8a25c);
    limb((V){-5, 1.9f, -3.7f}, (V){-5, 3.2f, -3.7f}, .1f, .1f, 7, 0xb06a38);
    for (int k = 0; k < 2; k++)
        limb((V){-5, .35f + .85f * k, -3.7f}, (V){-5, .42f + .85f * k, -3.7f}, .65f, .65f, 12, BRASSY2);
    // An ironing board, for the flat days
    for (int s = -1; s <= 1; s += 2)
        limb((V){3.6f + .6f * s, 0, -3.8f}, (V){3.6f - .5f * s, .8f, -3.8f}, .04f, .04f, 5, 0x8b93ac);
    box3(3.6f, .8f, -3.8f, 1, .06f, .3f, 0xffc0d0);
    box3(3.1f, .86f, -3.8f, .2f, .12f, .12f, 0x8b93ac);
    limb((V){2.95f, 1.06f, -3.8f}, (V){3.25f, 1.06f, -3.8f}, .03f, .03f, 5, HONEYDARK);
    // A rug that's mostly fluff
    taper(0, .005f, -.6f, 1.9f, 1.9f, .012f, 20, 0xbfdcf5);
    taper(0, .018f, -.6f, 1.6f, 1.6f, .012f, 20, FLUFFLIT);
    taper(0, .031f, -.6f, .8f, .8f, .012f, 16, 0xffe3b0);
}
void airingScene(const Game *g) {
    if (g->p.loft & REEDS_SING) {
        box3(-3.6f, 0, -4.78f, .75f, 2.4f, .1f, SKYDARK);
        chuteLight(-3.6f, -4.61f);
    }
    const float t = renderPose(g) * DT;
    const Save *p = &g->p;
    const WindTrip *w = &g->winds;
    for (int i = 0; i < WIND_LABELS; i++)
        if (p->winds & (unsigned)LABEL_HUNG << i)
            smallLabel((V){-3.6f + 2.4f * i, 1.37f, 3.86f}, PI, labelFor(i), 1.05f);
    if (g->page == LABEL_PAGE && !w->hung) {
        const float x = -3.6f + 2.4f * w->drawer, fall = w->fell ? clamp((110 - w->fell) / 30.f, 0, 1) : 0;
        smallLabel((V){x + .2f * sinf(6 * fall), 1.4f - 1.25f * fall * fall, 3.5f - .3f * fall}, PI + 1.4f * fall, w->card, 1.2f);
    }
    const int open = skyPicked(p) - SKY_FOGGY; // Something's getting out
    if (open >= 0 && open < WIND_LABELS) {
        const float x = -3.6f + 2.4f * open;
        box3(x, .52f, 3.72f, 1, 1.05f, .2f, 0xf0c084);
        box3(x, 1.5f, 3.72f, .9f, .08f, .16f, (Color[]){0xd3d8e6, 0xffe08a, FLUFFLIT, 0x9fc7ee}[open]);
        const int first = nv;
        for (int k = 0; k < 9; k++) {
            const float u = fmodf(t * .35f + k / 9.f, 1), a = k * 2.4f + t * .5f, r = .25f + .5f * u;
            const V q = {x + r * sinf(a), 1.6f + 1.5f * u, 3.7f - .5f * u + .2f * r * cosf(a)};
            const float size = sinf(PI * u);
            if (open == SKY_RAINY - SKY_FOGGY)
                limb(q, (V){q.x, q.y + .14f, q.z}, .035f * size + .002f, .004f, 4, 0x6fb4ee);
            else
                ball(q, (open == SKY_FOGGY - SKY_FOGGY ? .2f : .07f) * size + .004f, (Color[]){0xe4e8f2, 0xffd66e, FLUFFLIT}[open]);
        }
        if (open == SKY_SUNNY - SKY_FOGGY)
            aglow(first);
    }
    if (open == SKY_RAINBOW - SKY_FOGGY)
        for (int k = 0; k < 6; k++) // Half of one. It's always half
            for (int i = 0; i < 7; i++) {
                const float a = PI * (.5f + .5f * i / 7), b = PI * (.5f + .5f * (i + 1) / 7), r = 1.7f - .09f * k;
                limb((V){5.1f, .75f + r * sinf(a), .5f + 1.5f + r * cosf(a)}, (V){5.1f, .75f + r * sinf(b), .5f + 1.5f + r * cosf(b)}, .045f, .045f, 4, (Color[]){0xf0605a, 0xf7a045, 0xf7da55, 0x74c878, 0x5fa8e8, 0xa987dc}[k]);
            }
    const float a = g->page == TALK && g->dialog == FLANNEL ? 2.04f : dist(p->x + 4.4f, p->z + .3f) < 5 ? atan2f(p->x + 4.4f, p->z + .3f) : .9f;
    wisp((V){-4.4f, 1.05f, -.3f}, a, 1.15f, t, false, true);
    contact(AIRING, -4.4f, -.3f, .7f, .6f, 100);
    if (g->page == TALK && g->dialog == FLANNEL)
        noteFace(g, FLANNEL, (V){-4.4f, 1.3f, -.3f}, true);
    const float b = g->page == TALK && g->dialog == HANKY ? 1.2f + PI : atan2f(p->x - 3.9f, p->z + 2.2f);
    wisp((V){3.9f, .75f + .06f * fabsf(sinf(t * 2.3f)), -2.2f}, b, .68f, t * 1.3f, false, false);
    contact(AIRING, 3.9f, -2.2f, .45f, .4f, 100);
    if (g->page == TALK && g->dialog == HANKY)
        noteFace(g, HANKY, (V){3.9f, .85f, -2.2f}, true);
    glowPool(AIRING, -5, -3.7f, 2.4f, 110, 0xffb25a);
    if (p->peak & PEAK_TOLD)
        hatbox(g, t);
}
bool windCamera(const Game *g) {
    if (g->page == ROUND_PAGE && g->winds.night.stage) {
        mailCamera(g);
        return true;
    }
    if (peakCamera(g))
        return true;
    const WindTrip *w = &g->winds;
    if (g->page == ROUND_PAGE) {
#if defined(__APPLE__)
        const float orbit = dfRoundOrbit(g);
#else
        const float orbit = w->orbit;
#endif
        const float a = w->yaw + orbit, s = sinf(a), c = cosf(a);
#if defined(__APPLE__)
        // A flap adds four units of boost instantly. Follow the real
        // speed instead, so the camera moves with the acceleration.
        float speed=clamp((w->speed-6)/22.f,0,1);
        const float back=g->opt.steady ? 9.2f : 8.2f+2.64f*speed*speed*(3-2*speed);
#else
        const float back=8.2f+.22f*w->swoop;
#endif
        // Keep the flight line clear above a wing. Ease back to the
        // centre while looking around or swinging round to a passenger.
        const float over = w->peak.here ? 1.3f : .62f;
        float across = w->peak.here ? 3.1f * clamp(1 - orbit / .6f, 0, 1.4f)
                                          : 2.19f * clamp(1 - fabsf(orbit) / .8f, 0, 1);
#if defined(__APPLE__)
        // The rider belongs between the pilot's two thumbs. Leave the
        // flight line clear on the same side as the altitude controls.
        if (TOUCH_UI) across=fminf(1.55f,across*.63f)*(appleDisplay.overlay.movementRight ? -1 : 1);
#endif
        eye = (V){w->x - (back + over) * s + across * c, UP_HERE + fmaxf(w->y + 3.4f + over + 2.6f * w->dive, 2.4f), w->z - (back + over) * c - across * s};
        yaw = a;
        pitch = .2f - .06f * over + .35f * w->dive;
        // Look down over a cloud at our back. Check the whole sightline,
        // including the part between the camera and the rider.
        float lift = 0;
        for (int i = 1; i <= 5; i++) {
            const float u = .2f*i, x = w->x + (eye.x - w->x)*u, z = w->z + (eye.z - w->z)*u;
            const float top = w->peak.here ? peakFloor(x, z) : roundFloor(x, z);
            const float ray = w->y + 1 + u*(eye.y - UP_HERE - w->y - 1);
            lift = fmaxf(lift, (top - ray) / u);
        }
        lift = fminf(8, lift);
        eye.y += lift;
        pitch += atanf(lift / (back + over + 3));
        return true;
    }
    if (g->page == WING_PAGE) {
        eye = (V){5.4f, 2.3f, 4.6f};
        yaw = atan2f(8.4f - eye.x, 8.8f - eye.z);
        pitch = .1f;
        return true;
    }
    if (g->page == LABEL_PAGE || (g->page == TALK && g->dialog >= AIR_DRAWER && g->dialog < AIR_DRAWER + WIND_LABELS)) {
        const float x = -3.6f + 2.4f * (g->page == LABEL_PAGE ? w->drawer : g->dialog - AIR_DRAWER);
        eye = (V){x * .82f, 1.95f, .9f};
        yaw = atan2f(x - eye.x, 4 - eye.z);
        pitch = .34f;
        return true;
    }
    if (g->page == TALK && g->dialog >= PICNICKERS && g->dialog <= HANKY && g->dialog != AIRING_OUT) { // Down where they are
        static const struct {
            V at;
            float from, back, up;
        } close[] = {{{8.2f, .35f, -4.9f}, 1.1f, 2.6f, 1.05f}, {{8.6f, .85f, .4f}, 1.15f, 2.5f, .55f}, {{0, 0, 0}, 0, 0, 0}, {{-4.4f, 1.15f, -.3f}, -1.1f, 2.6f, .35f}, {{3.9f, .85f, -2.2f}, 1.2f, 2, .3f}};
        const int i = g->dialog - PICNICKERS;
        const float a = close[i].from;
        eye = (V){close[i].at.x - close[i].back * sinf(a), close[i].at.y + close[i].up, close[i].at.z - close[i].back * cosf(a)};
        yaw = a;
        pitch = atanf(close[i].up / close[i].back) + .2f; // Room for the words
        return true;
    }
    if (g->page == TALK && g->dialog == LOFT_SCORE) {
        eye = (V){-4.9f, 2.37f, -5.03f};
        yaw = 0;
        pitch = 1.36f;
        return true;
    }
    if (g->page == TALK && g->dialog == LOFT_ECHO) {
        eye = (V){.26f, 1.97f, 4.5f};
        yaw = -.095f;
        pitch = .47f;
        return true;
    }
    if (g->page == TALK && g->dialog == LOFT_FURL) {
        eye = (V){3.23f, 1.55f, -2.42f};
        yaw = atan2f(5.48f - eye.x, -3.19f - eye.z);
        pitch = .27f;
        return true;
    }
    if (g->page == TALK && g->dialog >= LOFT_WEST && g->dialog <= LOFT_EAST) {
        eye = (V){6.1f*(g->dialog - LOFT_MIDDLE), 2.64f, -.82f};
        yaw = 0;
        pitch = .28f;
        return true;
    }
    if (g->page == TALK && g->dialog == MUTTER_FOLK) {
        eye = (V){-4.95f, 1.75f, .8f};
        yaw = atan2f(-7 - eye.x, 1.2f - eye.z);
        pitch = .34f;
        return true;
    }
    if (g->page == TALK && g->dialog == BOOM_BOX) {
        eye = (V){-1.6f, 1.9f, -.2f};
        yaw = atan2f(-4.9f - eye.x, 1.9f - eye.z);
        pitch = .28f;
        return true;
    }
    if (g->page == TALK && g->dialog == ODDS_DRAWER) {
        eye = (V){1.7f, 1.9f, -.4f};
        yaw = atan2f(5.3f - eye.x, 1 - eye.z);
        pitch = .26f;
        return true;
    }
    return false;
}

// ---- And what it says on the glass
void roundPanel(const Game *g) {
    if (g->winds.night.stage) {
        mailRunPanel(g);
        return;
    }
    if (g->winds.peak.here) {
        peakPanel(g);
        return;
    }
    static const char *const names[WIND_GOALS] = {"The Thursday Geese", "A picnic blanket", "Somebody stuck", "Somebody crying", "The Airing Cupboard", "Home to Hop Hill", "The Grumbling Peak", "The Shuttle", "The red kite", "The Reed Loft", "The Dragon House"};
    const WindTrip *w = &g->winds;
    const Save *p = &g->p;
    const WindSpot q = goalSpot(g);
    const int far = (int)dist(dist(q.x - w->x, q.z - w->z), q.y - w->y);
    const bool timing = w->racing || w->done;
    const bool wind = w->gust || w->racing == SHUTTLE_RUN || w->goal == GO_KITE ||
                      (w->goal == GO_LOFT && carryingFurl(p));
    const char *dest = names[w->goal];
    if (w->racing == GEESE_RUN)
        dest = w->ring < RACE_RINGS ? "The next ring" : "Back to the balloons";
    else if (w->racing == SHUTTLE_RUN)
        dest = w->ring < SHUTTLES ? "Between the flags" : "Back to the loom";
    else if (w->goal == GO_LOFT && carryingFurl(p) && !w->direct && w->lee < 2)
        dest = w->lee ? "Second white flag" : "First white flag";
    if (TOUCH_UI) touchFlight(g,dest,far);
    else {
        panel(16, 12, 312, 38);
        label(27, 22, 0, w->steer ? TEAL : GOLD, "< %s >", dest);
        label(-292, 22, 0, CREAM, "%dm", far);
    }
    int inset=touchInset(), extra=2*inset;
    if (!timing && !wind) {
        panel(372+extra, 12, 252, 38);
        for (int i = 0; i < WIND_LABELS; i++) {
            int x = extra + (int[]){386, 438, 498, 568}[i];
            bool found = p->winds & (unsigned)LABEL_GOT << i;
            label(x, 22, 0, found ? labelInk[i] : TOUCH_UI ? 0x939fb8 : 0x4a5274, "%s", labelName[i]);
            if (TOUCH_UI && found) rect(x, 45, textWidth(labelName[i], 0), 2, GOLD, 234);
        }
    }
    if (timing) {
        char time[20], goal[20];
        raceTime(time, sizeof time, w->clock);
        raceTime(goal, sizeof goal, targetTime(w->course));
        int top=TOUCH_UI ? 76 : 54;
        panel(16, top, 286, 38);
        if (w->racing)
            label(28, top+10, 0, w->practice ? MUTED : CREAM, "%s  %d/%d    %s",
                  w->practice ? "Practice" : "Passed", w->ring, courseGates(w->course), time);
        else
            label(28, top+10, 0, w->best ? GOLD : CREAM, "%s    %s",
                  w->practice ? "Practice" : w->best ? "Personal best!" : "Round in", time);
        panel(408+extra, 12, 216, 38);
        label(427+extra, 22, 0, w->clock <= targetTime(w->course) && !w->practice ? GOLD : MUTED, "Target   %s", goal);
    }
    if (wind) {
        float side = w->drift * cosf(w->yaw + w->orbit);
        const char *air = !w->gust ? "Sheltered" : side < -.6f ? "<<   Left" : side > .6f ? "Right   >>"
                          : w->drift * sinf(w->yaw + w->orbit) < 0 ? "Headwind" : "Tailwind";
        const float climb = q.y - w->y;
        panel(408+extra, timing ? 54 : 12, 216, 38);
        if (TOUCH_UI) {
            // Wind and target height are readings. A word such as Left
            // in this string must never become a destination command.
            drawText(418+extra,timing ? 64 : 22,0,CREAM,air,115);
            drawText(-579-extra,timing ? 64 : 22,0,TEAL,climb>3 ? "Rise" : climb< -3 ? "Dive" : "Level",70);
        } else label(418, timing ? 64 : 22, 0, CREAM, "%s    %s", air,
                     climb > 3 ? "Y  Up" : climb < -3 ? "B  Down" : "Level");
    }
    const char *say = w->home > 6                                  ? "Keep holding, and you'll fly home"
                      : w->boing                                   ? "Boing!"
                      : w->near == GO_KITE+1 && w->hold >= STEADY_FOR ? "She's thrown the string!   A   Catch it"
                      : w->near == GO_KITE+1 && !w->hold            ? "Slow down by the tail. Up helps you hover."
                      : w->missed && w->racing                      ? "Missed!   Turn back, or L to practice from the last gate"
                      : w->racing == SHUTTLE_RUN                    ? "L   Practice from last gate     R   Restart     Up   Guide"
                      : w->done && !carryingFurl(p)                  ? "R   Another go     Left / right   Choose a flight"
                      : w->goal == GO_LOFT && carryingFurl(p) && w->lee < 2
                        ? w->direct ? "R   White flags     Up   Guide me straight across"
                                    : "Up   Guide by the flags     R   Straight across"
                      : w->goal == GO_KITE && !w->steer              ? "Find the red kite. Pull back to slow down."
                      : w->near && w->hold                         ? "Hold it steady..."
                      : w->near && w->rushed                       ? "Gently! Pull back, and slow right down"
                      : w->near                                    ? "Nearly there. Nice and slow"
                      : w->racing && w->rest && w->rest < GEESE_REST ? "The geese have stopped to look at the view"
                      : w->racing                                   ? "L   Practice from last ring     R   Restart     Up   Guide"
                      : w->steer                                   ? "They know the way. Sit back"
                      : w->taken < 420                             ? "Stick: steer    Y: up    B: down    A: flap"
                                                                   : "Left / right: take me there    X: loop    Hold down: home";
    if (TOUCH_UI) {
        if (w->home > 6) say = "Keep holding Home to fly back";
        else if (w->near == GO_KITE+1) say = w->hold >= STEADY_FOR ? "Tap Catch for the string" : "Slow down by the tail. Guide helps you hover.";
        else if (w->missed && w->racing) say = "Missed! Try Practice from the last gate";
        else if (w->racing) say = "Tap Guide for help, or Practice from the last gate";
        else if (w->done) say = "Tap a destination arrow to choose another flight";
        else if (w->goal==GO_LOFT && carryingFurl(p) && w->lee<2)
            say=w->direct ? "Tap Guide to fly straight across." : "Tap Guide to follow the white flags.";
        else if (!w->near && !w->boing && !w->steer)
            say = w->taken < 270 ? "Push forward past the rim. Pull back to slow." :
                                   "Slide between Rise and Dive. Hold Home to land.";
    }
    panel(16+inset, 426, 608, 42);
#if defined(__APPLE__)
    if (TOUCH_UI) touchWindReport(g,say);
    else
#endif
        label(-320-inset, 438, 0, w->near || w->boing || w->home > 6 ? GOLD : CREAM, "%s", say);
    if (w->hold) {
        panel(230+inset, 386, 180, 26);
        rect(238+inset, 394, 164 * w->hold / STEADY_FOR, 10, GOLD, 255);
    }
}
void wingPanel(const Game *g) {
    const int who = g->winds.pick;
    const Flyer *f = flyers + who;
    const bool can = flyerAsks(&g->p, who);
    static const char *const what[3] = {"Fast", "Turny", "Floaty"};
#if defined(__APPLE__)
    if (TOUCH_UI) {
        for (int i=0;i<WIND_FLYERS;++i) {
            bool ready=flyerAsks(&g->p,i),on=i==who;
            int x=14+88*i;
            touchBox(x,10,84,60,9,on?GOLD:0x486780,250);
            touchBox(x+2,12,80,56,8,on?SELECTED:INK,247);
            if (!ready) icon(x+32,16,20,I_LOCK,MUTED);
            if (i==KIND_NAN) {
                label(-x-42,16,0,on?GOLD:CREAM,"Nan");
                label(-x-42,38,0,on?GOLD:CREAM,"Scorch");
            } else drawText(-x-42,ready?28:37,0,on?GOLD:ready?CREAM:MUTED,flyers[i].name,76);
            char name[96];
            snprintf(name,sizeof name,"%s%s%s",flyers[i].name,ready?"":", unavailable",on?", selected":"");
            touchCell(x,10,84,60,TOUCH_FLYER,i,0);
            touchName(name);
        }
        if (g->p.winds & LABEL_GOT) {
            char geese[20],shuttle[20];
            raceTime(geese,sizeof geese,g->p.gooseTime);
            raceTime(shuttle,sizeof shuttle,g->p.shuttleTime);
            touchBox(14,77,204,86,9,INK,220);
            label(26,83,0,GOLD,"Personal bests");
            label(26,109,0,CREAM,"Geese   %s",geese);
            label(26,134,0,CREAM,"Shuttle   %s",shuttle);
        }
        panel(16,280,608,124);
        paragraph(can ? f->how : who==KIND_BLUEBELL ?
                  "She can't come. She's got five of them on. She's waving." :
                  "She'd like to be a bit bigger first. Auntie Billow can help.",32,288,576,CREAM);
        for (int k=0;k<3;++k) {
            label(32+200*k,340,0,MUTED,"%s",what[k]);
            for (int j=0;j<5;++j)
                icon(32+200*k+j*30,366,26,I_SPARK,can && j<f->bars[k] ? GOLD : 0x3f4560);
        }
        if (can) {
            char name[64];
            snprintf(name,sizeof name,"Fly with %s",f->name);
            touchButton(16,410,416,60,name,A);
        }
        touchButton(440,410,184,60,"Later",B);
        return;
    }
#endif
    panel(16, 12, 300, 46);
    label(32, 20, 1, GOLD, "%s", f->name);
    if (g->p.winds & LABEL_GOT) {
        panel(16, 66, 300, 101);
        label(30, 76, 0, GOLD, "Personal bests");
        char goose[20], shuttleBest[20];
        raceTime(goose, sizeof goose, g->p.gooseTime);
        raceTime(shuttleBest, sizeof shuttleBest, g->p.shuttleTime);
        label(30, 106, 0, CREAM, "Geese     %s", goose);
        label(30, 135, 0, CREAM, "Shuttle    %s", shuttleBest);
    }
    panel(16, 300, 608, 124);
    label(32, 312, 0, CREAM, "%s", can ? f->how : who == KIND_BLUEBELL ? "She can't come. She's got five of them on. She's waving." : "She'd like to be a bit bigger first. Auntie Billow can help.");
    for (int k = 0; k < 3; k++) {
        label(32 + 200 * k, 344, 0, MUTED, "%s", what[k]);
        for (int i = 0; i < 5; i++)
            icon(32 + 200 * k + 30 * i, 370, 26, I_SPARK, can && i < f->bars[k] ? GOLD : 0x3f4560);
    }
    label(-320, 402, 0, MUTED, "%d / %d", who + 1, WIND_FLYERS);
    panel(16, 430, 608, 42);
    label(-320, 442, 0, can ? GOLD : MUTED, can ? "<  >  Choose       A   Up we go!       B   Later" : "<  >  Choose       B   Later");
}
void labelPanel(const Game *g) {
    static const char *const heard[WIND_LABELS] = {"It's very quiet in there, and rather close. Your ear's gone damp.", "Something's ticking over, nice and warm. It smells of hay.", "It's holding its breath. So are you, now.", "Plink.   Plink, plink.   Plink."};
    const WindTrip *w = &g->winds;
    panel(16, 12, 330, 46);
    label(32, 20, 1, GOLD, "What's in here?");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        panel(16,270,608,68);
        paragraph(heard[w->drawer],32,280,576,CREAM);
        int x=16;
        for (int i=0;i<WIND_LABELS;++i) {
            if (!labelInHand(&g->p,i) && !(w->hung && i==w->card)) continue;
            bool on=w->card==i;
            touchBox(x,344,146,60,9,on?0xfff0d8:0x2b3050,255);
            touchBox(x+10,354,6,40,3,labelInk[i],254);
            label(-x-78,362,0,on?0x2a2438:CREAM,"%s",labelName[i]);
            if (!w->hung) {
                char name[64];
                snprintf(name,sizeof name,"%s%s",labelName[i],on?", selected":"");
                touchCell(x,344,146,60,TOUCH_TAG,i,0);
                touchName(name);
            }
            x+=154;
        }
        if (w->hung || w->fell) {
            touchBox(16,410,w->hung?608:478,60,9,INK,240);
            drawText(w->hung?-320:-255,428,0,w->hung?TEAL:GOLD,
                     w->hung ? "That's the one. It's gone 'aaah'." :
                     "The label falls off. It's very polite about it.",456);
        } else touchButton(16,410,478,60,"Hang it up",A);
        if (!w->hung) touchButton(500,410,124,60,"Later",B);
        return;
    }
#endif
    panel(16, 312, 608, 110);
    label(32, 326, 0, CREAM, "%s", heard[w->drawer]);
    int x = 32;
    for (int i = 0; i < WIND_LABELS; i++) {
        if (!labelInHand(&g->p, i) && !(w->hung && i == w->card))
            continue;
        const bool on = i == w->card;
        rect(x, 364, 130, 42, on ? 0xfff0d8 : 0x2b3050, 255);
        label(x + 24, 376, 0, on ? 0x2a2438 : MUTED, "%s", labelName[i]);
        x += 144;
    }
    panel(16, 430, 608, 42);
    label(-320, 442, 0, w->hung ? TEAL : GOLD, "%s", w->hung ? "That's the one. It's gone 'aaah'." : w->fell ? "The label falls off. It's very polite about it." : "<  >  Choose       A   Hang it up       B   Later");
}
