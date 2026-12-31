#include "dungeon.h"
#include "animal.h"
#include "thicket.h"
#include "interface.h"
#include <stdio.h>
#if defined(__APPLE__)
#include "DFPanels.h"
#include "DFCloth.h"
#endif

// Hats, ribbons and one very small top hat. Each is drawn in the space of the
// bone it's fixed to, so it nods, turns and sleeps along with whoever has it on.
static float girth(const Joint *j) {
    return sqrtf(j->x.x * j->x.x + j->x.y * j->x.y + j->x.z * j->x.z);
}
static void rod(const Joint *j, V a, V b, float r, float s, int n, Color c) {
    float k = girth(j);
#if defined(__APPLE__)
    // Show the faces of petals, jewels, spots and ribbon ends, including
    // when the camera turns to look right down the axis of the detail.
    limb(transform(j, a), transform(j, b), r * k, s * k, n, c);
#else
    linkBeam(transform(j, a), transform(j, b), r * k, s * k, n, c);
#endif
}
static void sheet(const Joint *j, V a, V b, V c, V d, Color col) { // Cloth, seen from both sides
    V p = transform(j, a), q = transform(j, b), r = transform(j, c), s = transform(j, d);
    quad(p, q, r, s, col);
    quad(s, r, q, p, col);
}
static void loop(const Joint *j, V at, V u, V v, float r, float thick, int n, Color c) {
    for (int i = 0; i < n; i++) {
        float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        rod(j, addV(at, addV(scaleV(u, r * cosf(a)), scaleV(v, r * sinf(a)))),
            addV(at, addV(scaleV(u, r * cosf(b)), scaleV(v, r * sinf(b)))), thick, thick, 4, c);
    }
}
static void blossom(const Joint *j, V at, V out, float r, Color petal, Color heart) {
    V u = {out.z, 0, -out.x}, v = {-out.x * out.y, 1 - out.y * out.y, -out.z * out.y};
    float flat = sqrtf(u.x * u.x + u.z * u.z);
    u = flat < .05f ? (V){1, 0, 0} : scaleV(u, 1 / flat);
    if (flat < .05f)
        v = (V){0, 0, 1};
    for (int i = 0; i < 5; i++) {
        float a = 2 * PI * i / 5 + at.x * 7;
        V to = addV(at, addV(scaleV(u, r * cosf(a)), scaleV(v, r * sinf(a))));
        V side = addV(scaleV(u, -.44f * r * sinf(a)), scaleV(v, .44f * r * cosf(a)));
        V mid = addV(addV(at, scaleV(addV(to, scaleV(at, -1)), .62f)), scaleV(out, r * .16f));
        sheet(j, at, addV(mid, side), to, addV(mid, scaleV(side, -1)), petal);
    }
    rod(j, at, addV(at, scaleV(out, r * .55f)), r * .42f, r * .2f, 5, heart);
}
static void star(const Joint *j, V at, V out, float r, Color c) {
    float flat = fmaxf(.05f, sqrtf(out.x * out.x + out.z * out.z));
    V u = {out.z / flat, 0, -out.x / flat}, v = {0, 1, 0};
    for (int i = 0; i < 5; i++) {
        float a = PI / 2 + 2 * PI * i / 5;
        rod(j, at, addV(at, addV(scaleV(u, r * cosf(a)), scaleV(v, r * sinf(a)))), r * .42f, r * .05f, 4, c);
    }
}
// Two loops, two tails and a knot. Facing Z, or turned to face the other way.
static void bow(const Joint *j, V at, float s, float face, float flap, Color c, Color shadow) {
    for (int k = -1; k <= 1; k += 2) {
        V tip = {at.x + .3f * s * k, at.y + .06f * s, at.z - .03f * s * face};
        rod(j, at, tip, .035f * s, .14f * s, 6, c);
        rod(j, tip, addV(tip, (V){.05f * s * k, .01f * s, 0}), .14f * s, .07f * s, 6, shadow);
        sheet(j, addV(at, (V){.02f * s * k, 0, 0}), addV(at, (V){.1f * s * k, .01f * s, 0}),
              addV(at, (V){(.26f + flap) * s * k, -.33f * s, .05f * s * face}),
              addV(at, (V){(.13f + flap) * s * k, -.36f * s, .05f * s * face}), k < 0 ? c : shadow);
    }
    rod(j, addV(at, (V){0, -.05f * s, .04f * s * face}), addV(at, (V){0, .06f * s, .04f * s * face}), .06f * s, .06f * s, 6, shadow);
}
static V around(float a, float r, float y, float z) {
    return (V){r * sinf(a), y, z + r * cosf(a)};
}
static void ring(const Joint *j, float y, float z, float r, float s, float high, int n, Color c) {
    rod(j, (V){0, y, z}, (V){0, y + high, z}, r, s, n, c);
}

// Seven haircuts, one hat. Big hair wears it as it comes. Flat hair has it
// taken in a little and pulled down, or it would float.
void drawHat(const Joint *neck, int id, int style, float t) {
    static const struct {
        float size, drop;
    } fit[HAIRCUTS] = {{.87f, .06f}, {.88f, .065f}, {1, -.01f}, {.85f, .085f}, {.88f, .085f}, {1, 0}, {.88f, .045f}};
    if (id < 0)
        return;
    Joint worn = *neck;
    float k = fit[style].size, lift = 1.86f * (1 - k) - fit[style].drop;
    worn.pos = transform(neck, (V){0, lift, 0});
    worn.x = scaleV(neck->x, k);
    worn.y = scaleV(neck->y, k);
    worn.z = scaleV(neck->z, k);
    const float back = -.02f; // The middle of the head sits a little behind the neck
    const Joint *j = &worn;
#if defined(__APPLE__)
    bool fitted = dfHatShell(j, id);
#else
    const bool fitted = false;
#endif
    if (id == RED_BOW)
        bow(j, (V){.13f, 2.06f, .08f}, .8f, 1, .02f * sinf(t * 2.1f), 0xe9384f, 0xb3243f);
    if (id == DAISY_CROWN) {
        loop(j, (V){0, 1.93f, back}, (V){1, 0, 0}, (V){0, .1f, 1}, .335f, .024f, 12, 0x4f9a46);
        for (int i = 0; i < 10; i++) {
            float a = 2 * PI * i / 10;
            V at = around(a, .35f, 1.945f + .034f * cosf(a), back);
            blossom(j, at, (V){.9f * sinf(a), .43f, .9f * cosf(a)}, .078f, i % 3 == 2 ? 0xffc4dc : 0xffffff, 0xffc83a);
        }
    }
    if (id == STRAW_HAT) {
        if (!fitted) {
            ring(j, 1.9f, back, .6f, .4f, .06f, 14, 0xf2cf79);
            ring(j, 1.885f, back, .57f, .6f, .016f, 14, 0xc89a48);
            ring(j, 1.95f, back, .372f, .365f, .075f, 12, 0xe2516a);
            ring(j, 2.02f, back, .362f, .29f, .15f, 12, 0xf2cf79);
            ring(j, 2.17f, back, .29f, .12f, .04f, 12, 0xdfb65f);
        }
        blossom(j, (V){.27f, 1.99f, .25f}, (V){.7f, .1f, .7f}, .1f, 0xffffff, 0xffc83a);
        blossom(j, (V){.36f, 1.98f, .1f}, (V){.96f, .1f, .27f}, .075f, 0x8fb8ff, 0xffe28a);
    }
    if (id == STAR_PINS) {
        const V at[] = {{.27f, 1.93f, .19f}, {.32f, 1.81f, .13f}, {.17f, 2.01f, .19f}};
        int first = nv;
        for (int i = 0; i < 3; i++)
            star(j, at[i], (V){.72f, 0, .69f}, (i ? .07f : .1f) * (1 + .08f * sinf(t * 2.4f + i * 2)), i == 1 ? 0xbfe6ff : 0xffe27a);
        aglow(first);
    }
    if (id == FELT_EARS) {
        float flick = .05f * fmaxf(0, sinf(t * 1.7f) - .9f) * 10;
        loop(j, (V){0, 1.87f, -.01f}, (V){1, 0, 0}, (V){0, .74f, 0}, .325f, .022f, 14, 0x3b3047);
        for (int k = -1; k <= 1; k += 2) {
            V foot = {.2f * k, 2.0f, .01f}, tip = {(.31f + (k > 0 ? flick : 0)) * k, 2.33f, .0f};
            rod(j, foot, tip, .135f, .012f, 5, 0x574766);
            rod(j, addV(foot, (V){0, .02f, .062f}), addV(tip, (V){-.015f * k, -.07f, .02f}), .085f, .008f, 5, 0xffa9b8);
        }
    }
    if (id == FEATHER_CAP) {
        if (!fitted) {
            ring(j, 1.9f, back, .39f, .37f, .09f, 12, 0x1f6b52);
            ring(j, 1.99f, back, .37f, .2f, .18f, 12, 0x2f8f68);
            ring(j, 2.17f, back, .2f, .05f, .05f, 12, 0x2f8f68);
        }
        for (int k = -1; k <= 1; k += 2) // The peak, folded down the middle
            sheet(j, (V){0, 1.94f, .3f}, (V){.35f * k, 1.9f, .1f}, (V){.17f * k, 1.89f, .46f}, (V){0, 1.92f, .66f}, k < 0 ? 0x1f6b52 : 0x26795c);
        rod(j, (V){.35f, 1.97f, .1f}, (V){.36f, 2.0f, .1f}, .055f, .04f, 6, 0xffc84a);
        float w = .03f * sinf(t * 2.6f);
        V a = {.35f, 1.98f, .07f}, b = {.44f + w, 2.26f, -.12f}, c = {.42f + 2 * w, 2.46f, -.36f};
        rod(j, a, b, .02f, .075f, 5, 0xe34b3d);
        rod(j, b, c, .075f, .01f, 5, 0xffa53c);
    }
    if (id == TOADSTOOL_HAT) {
        if (!fitted) {
            ring(j, 1.86f, back, .36f, .36f, .06f, 12, 0xfff0d6);
            ring(j, 1.9f, back, .57f, .6f, .05f, 14, 0xffe3c0);
            ring(j, 1.95f, back, .6f, .47f, .15f, 14, 0xe23b3a);
            ring(j, 2.1f, back, .47f, .25f, .12f, 14, 0xe23b3a);
            ring(j, 2.22f, back, .25f, .04f, .04f, 14, 0xf04c46);
        }
        for (int i = 0; i < 9; i++) {
            float a = 2 * PI * i / 6 + (i > 5 ? .5f : .12f), r = i > 5 ? .35f : .535f, y = i > 5 ? 2.17f : 2.02f;
            if (i > 5)
                a = 2 * PI * i / 3 + .5f;
            V at = around(a, r, y, back), out = {.6f * sinf(a), .8f, .6f * cosf(a)};
            rod(j, addV(at, scaleV(out, -.03f)), addV(at, scaleV(out, .022f)), i % 2 ? .07f : .095f, .045f, 7, 0xfffaf0);
        }
    }
    if (id == HOLLY_CROWN) {
        ring(j, 1.93f, back, .37f, .37f, .05f, 14, 0x2f7a4a);
        for (int i = 0; i < 12; i++) {
            float a = 2 * PI * i / 12, up = i % 2 ? .13f : .04f;
            V foot = around(a, .37f, 1.95f, back), tip = around(a + .22f, .47f, 1.95f + up, back);
            rod(j, foot, tip, .075f, .008f, 4, i % 3 ? 0x3f9a5a : 0x2f7a4a);
        }
        for (int i = 0; i < 3; i++)
            star(j, around(.35f + .13f * i, .42f, 1.97f + (i == 1 ? .055f : 0), back), (V){.5f, 0, .86f}, .055f, 0xe8403a);
    }
    if (id == BEE_BONNET || id == MOTH_FEELERS) {
        bool bee = id == BEE_BONNET;
        loop(j, (V){0, 1.87f, -.01f}, (V){1, 0, 0}, (V){0, .74f, 0}, .325f, bee ? .035f : .022f, 14, bee ? 0xffc62e : 0xdcd4f4);
        for (int k = -1; k <= 1; k += 2) {
            float boing = (bee ? .05f : .025f) * sinf(t * (bee ? 5.3f : 1.9f) + k);
            V a = {.13f * k, 2.13f, .04f}, b = {(.2f + boing) * k, 2.33f, .1f}, c = {(.31f + 2 * boing) * k, 2.46f, .2f};
            rod(j, a, b, .02f, .017f, 4, bee ? 0x4a3028 : 0xc8bce8);
            rod(j, b, c, .017f, .012f, 4, bee ? 0x4a3028 : 0xc8bce8);
            if (bee)
                rod(j, addV(c, (V){0, -.05f, 0}), addV(c, (V){0, .05f, 0}), .062f, .062f, 7, 0xffc62e);
            else
                for (int i = 0; i < 4; i++) { // Little ferns
                    V m = {b.x + (c.x - b.x) * i / 3.f, b.y + (c.y - b.y) * i / 3.f, b.z + (c.z - b.z) * i / 3.f};
                    for (int s = -1; s <= 1; s += 2)
                        rod(j, m, addV(m, (V){.1f * s * (1 - .15f * i), .055f, .02f}), .014f, .004f, 3, 0xeee8ff);
                }
        }
    }
    if (id == COZY_HAT) { // Knitted for a teapot. It's got holes for the handle and the spout
        if (!fitted) {
            static const Color stripe[] = {0xd9574a, 0xfaeed2, 0x4f8fc4, 0xf4c04a, 0xd9574a};
            static const float round[] = {.39f, .4f, .36f, .28f, .17f, .05f};
            for (int i = 0; i < 5; i++)
                ring(j, 1.86f + .09f * i, back, round[i], round[i + 1], .09f, 14, stripe[i]);
        }
        for (int i = 0; i < 6; i++)
            rod(j, around(i * 1.05f, .05f, 2.32f, back), around(i * 1.05f, .1f, 2.42f, back), .06f, .05f, 5, i % 2 ? 0x6fa9d8 : 0x4f8fc4);
    }
    if (id == STARRY_CAP) { // It goes up, and then it thinks better of it
        ring(j, 1.8f, back, .37f, .37f, .1f, 14, 0xfaeed2);
        ring(j, 1.88f, back, .35f, .27f, .2f, 14, 0x3a3f8f);
        ring(j, 2.07f, back, .27f, .15f, .2f, 12, 0x474da6);
        rod(j, (V){0, 2.24f, back}, (V){.3f, 2.38f, back - .1f}, .15f, .09f, 9, 0x555cb8);
        rod(j, (V){.3f, 2.38f, back - .1f}, (V){.48f, 2.14f + .03f * sinf(t * 3), back - .14f}, .09f, .04f, 8, 0x474da6);
        rod(j, (V){.48f, 2.16f + .03f * sinf(t * 3), back - .14f}, (V){.49f, 2 + .03f * sinf(t * 3), back - .14f}, .07f, .085f, 8, 0xfff0a4);
        for (int i = 0; i < 8; i++)
            rod(j, around(i * .8f, .335f - .05f * (i % 2), 1.93f + .13f * (i % 2), back), around(i * .8f, .36f - .05f * (i % 2), 1.935f + .13f * (i % 2), back), .036f, .012f, 5, 0xffe38a);
    }
    if (id == PROPELLER_CAP) { // Four slices, and a propeller
        if (!fitted) {
            for (int i = 0; i < 4; i++)
                ring(j, 1.8f + .1f * i, back, .36f - .03f * i - .02f * i * i, .33f - .045f * i - .02f * i * i, .105f, 14, (Color[]){0xd9483f, 0xffc53d, 0x3f78c8, 0x4f9f62}[i]);
            rod(j, (V){0, 1.82f, back + .26f}, (V){0, 1.8f, back + .56f}, .2f, .14f, 9, 0xffc53d);
        }
        rod(j, (V){0, 2.18f, back}, (V){0, 2.4f, back}, .025f, .02f, 5, 0x8c95a8);
        for (int s = -1; s <= 1; s += 2)
            rod(j, (V){0, 2.38f, back}, (V){.42f * s * cosf(t * 5), 2.4f, back + .42f * s * sinf(t * 5)}, .03f, .075f, 5, s > 0 ? 0xd9483f : 0x3f78c8);
        rod(j, (V){0, 2.36f, back}, (V){0, 2.45f, back}, .06f, .03f, 6, 0xffcf5a);
    }
    if (id == HEAD_BOOT) { // A left one. For the left side
        ring(j, 1.86f, back, .33f, .32f, .16f, 14, 0x9a4a3a);
        ring(j, 1.86f, back, .345f, .345f, .05f, 14, 0x5c3528);
        ring(j, 2.0f, back, .31f, .27f, .34f, 12, 0xb25a44);
        ring(j, 2.32f, back, .3f, .3f, .07f, 12, 0xffd267);
        rod(j, (V){0, 1.96f, back + .18f}, (V){0, 1.95f, back + .56f}, .19f, .15f, 9, 0xb25a44);
        rod(j, (V){0, 1.95f, back + .5f}, (V){0, 1.96f, back + .66f}, .15f, .05f, 9, 0x9a4a3a);
        for (int i = 0; i < 3; i++) // Laces. They're tied to nothing at all
            rod(j, (V){-.09f, 2.06f + .09f * i, back + .29f}, (V){.09f, 2.09f + .09f * i, back + .29f}, .018f, .018f, 4, 0xfff1d6);
    }
    if (id == PAPER_CROWN) { // Nine points, and most of a spelling test
        ring(j, 1.86f, back, .35f, .365f, .15f, 18, 0xfff8dc);
        ring(j, 1.88f, back, .368f, .37f, .035f, 18, 0xffcb45);
        for (int i = 0; i < 9; i++) {
            float a = i * 2 * PI / 9;
            rod(j, around(a, .36f, 1.98f, back), around(a, .385f, 2.15f, back), .078f, .008f, 4, 0xfff8dc);
            rod(j, around(a, .372f, 1.955f, back), around(a, .388f, 1.955f, back), .034f, .03f, 7, (Color[]){0xe2574c, 0x4f8fd8, 0x58b368, 0xffcb45, 0xb27adf}[i % 5]);
        }
    }
    if (id == BROLLY_HAT) { // Up it goes. It stays up by itself
        static const float wide[] = {.62f, .5f, .3f, .04f}, high[] = {2.2f, 2.34f, 2.45f, 2.51f};
        ring(j, 1.87f, back, .37f, .37f, .06f, 14, 0xe0614f);
        rod(j, (V){0, 2, back}, (V){0, 2.6f, back}, .02f, .014f, 5, 0x8a6248);
        if (!fitted) {
            for (int i = 0; i < 3; i++)
                ring(j, high[i], back, wide[i], wide[i + 1], high[i + 1] - high[i], 14, i % 2 ? 0xffdc62 : 0xffd23f);
        }
        for (int i = 0; i < 7; i++)
            rod(j, around(i * 2 * PI / 7, .6f, 2.2f, back), around(i * 2 * PI / 7, .63f, 2.13f, back), .022f, .012f, 4, 0xfff1d4);
    }
    if (id == MOON_CROWN) {
        ring(j, 1.9f, back, .368f, .374f, .08f, 14, 0xdfe6f5);
        ring(j, 1.89f, back, .38f, .38f, .025f, 14, 0x9aa8cf);
        for (int i = 0; i < 9; i++) {
            float a = 2 * PI * i / 9;
            float high = i ? .15f : .06f;
            V foot = around(a, .368f, 1.97f, back), tip = around(a, .39f, 1.97f + high, back);
            rod(j, foot, tip, .075f, .012f, 4, 0xdfe6f5);
            if (i)
                rod(j, tip, addV(tip, (V){0, .045f, 0}), .026f, .02f, 5, i % 2 ? 0x8fd8ff : 0xc7a8ff);
        }
        int first = nv;
        for (int i = 0; i < 8; i++) { // A crescent, fat in the middle
            float a = -PI * .5f + (i - 4) * .52f - .5f, b = a + .52f;
            float u = 1 - fabsf(i - 3.5f) / 4.2f, w = 1 - fabsf(i + 1 - 4.f) / 4.2f;
            rod(j, (V){.115f * cosf(a), 2.13f + .115f * sinf(a), .375f}, (V){.115f * cosf(b), 2.13f + .115f * sinf(b), .375f}, .042f * u, .042f * fmaxf(w, .1f), 5, 0xfff3bd);
        }
        for (int i = first; i < nv; i++) // One soft light all over, like the real one
            verts[i].r = 255, verts[i].g = 246, verts[i].b = 200;
        aglow(first);
    }
}

// Rowan's ribbons and roses go on the antlers, and the antlers go with the head.
void drawAntlers(const Joint *skull, int id, float t, float speed) {
    if (id == ANTLER_RIBBONS)
        for (int k = -1; k <= 1; k += 2) {
            float f = (.03f + .1f * speed) * twoSpeeds(t, 3, 8, clamp(speed, 0, 1), k);
            V at = {.36f * k, 2.36f, .85f};
            bow(skull, at, .82f, 1, f, 0xff5c8f, 0xd63a70);
            sheet(skull, at, addV(at, (V){.05f * k, 0, 0}), addV(at, (V){(.12f + f) * k, -.42f, -.12f - .2f * speed}),
                  addV(at, (V){(.03f + f) * k, -.44f, -.12f - .2f * speed}), 0xff8fb2);
        }
    if (id == ROSE_GARLAND) {
        const V vine[] = {{-.62f, 2.62f, .76f}, {-.42f, 2.4f, .8f}, {-.22f, 2.22f, .86f}, {0, 2.15f, .93f},
                          {.22f, 2.22f, .86f},  {.42f, 2.4f, .8f},  {.62f, 2.62f, .76f}};
        for (int i = 0; i < 6; i++)
            rod(skull, vine[i], vine[i + 1], .026f, .026f, 4, 0x4a8d45);
        for (int i = 0; i < 7; i++) {
            V at = addV(vine[i], (V){0, 0, .035f});
            blossom(skull, at, (V){0, .3f, .95f}, i % 2 ? .075f : .1f, i % 3 == 1 ? 0xfff0e4 : i % 2 ? 0xffa0bd : 0xe8446c, 0xffd76a);
        }
    }
}
// Small things sewn along both sides, and one on the rug behind the saddle.
void drawBlanket(const Joint *body, int id, float t) {
    if (id != CLOUD_BLANKET && id != STAR_BLANKET)
        return;
    int first = nv;
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 4; i++) {
            V at = i < 3 ? (V){.48f * k, .99f + .1f * (i & 1), -.34f + .17f * i} : (V){.525f * k, 1.09f, -.6f};
            if (id == STAR_BLANKET) {
                star(body, at, (V){k, 0, 0}, (i & 1 ? .07f : .095f) * (1 + .07f * sinf(t * 2 + i)), 0xffdf7d);
                continue;
            }
            for (int n = -1; n <= 1; n++) { // Three round puffs to a cloud, sewn on flat
                V c = {at.x + .012f * k, at.y + (n ? 0 : .026f), at.z + .055f * n};
                float r = n ? .042f : .058f;
                for (int m = 0; m < 10; m += 2) {
                    float u = 2 * PI * m / 10, v = 2 * PI * (m + 1) / 10, w = 2 * PI * (m + 2) / 10;
                    sheet(body, c, addV(c, (V){0, r * cosf(u), r * sinf(u)}), addV(c, (V){0, r * cosf(v), r * sinf(v)}),
                          addV(c, (V){0, r * cosf(w), r * sinf(w)}), 0xffffff);
                }
            }
        }
    if (id == STAR_BLANKET)
        aglow(first);
}
void drawRabbit(const Joint *pose, int id, float t) {
    if (id == RABBIT_SCARF) {
        const Joint *b = pose + BODY;
        for (int i = 0; i < 10; i++) {
            float u = 2 * PI * i / 10, v = 2 * PI * (i + 1) / 10;
            rod(b, (V){.2f * sinf(u), .3f - .05f * cosf(u), .19f + .2f * cosf(u)}, (V){.2f * sinf(v), .3f - .05f * cosf(v), .19f + .2f * cosf(v)},
                .05f, .05f, 5, i % 2 ? 0xfff0d8 : 0xe0433f);
        }
        float f = .02f * sinf(t * 2.7f);
        rod(b, (V){.13f, .26f, .37f}, (V){.17f + f, .13f, .42f}, .034f, .04f, 5, 0xe0433f);
        rod(b, (V){.17f + f, .13f, .42f}, (V){.18f + f, .08f, .43f}, .042f, .046f, 5, 0xfff0d8);
    }
    if (id == RABBIT_HAT) {
        const Joint *s = pose + SKULL;
        V a = {.02f, .555f, .25f}, up = {.16f, .98f, .06f};
        rod(s, a, addV(a, scaleV(up, .016f)), .1f, .1f, 10, 0x2b2440);
        rod(s, a, addV(a, scaleV(up, .05f)), .068f, .069f, 10, 0xe0433f);
        rod(s, addV(a, scaleV(up, .05f)), addV(a, scaleV(up, .15f)), .066f, .075f, 10, 0x3a3155);
    }
}
void drawBellwing(const Joint *pose, int id, float t) {
    if (id == BELLWING_BOW)
        bow(pose + BODY, (V){0, .9f, .74f}, 1.25f, 1, .03f * sinf(t * 2.3f), 0x5aa9ff, 0x2f6fd0);
    if (id == BELLWING_CROWN) {
        const Joint *s = pose + SKULL;
        ring(s, 1.655f, .42f, .185f, .195f, .07f, 10, 0xffc93c);
        for (int i = 0; i < 6; i++) {
            float a = 2 * PI * i / 6;
            V foot = around(a, .185f, 1.72f, .42f), tip = around(a, .215f, 1.86f, .42f);
            rod(s, foot, tip, .07f, .01f, 4, 0xffdc6b);
            rod(s, tip, addV(tip, (V){0, .04f, 0}), .026f, .018f, 5, i % 2 ? 0xe8446c : 0x4fd0c0);
        }
    }
}

// What's on, or what's being tried on.
int showing(const Game *g, int place) {
    if (g->page == FINERY_BOX && finery[g->row].place == place)
        return g->row;
    return finerOn(&g->p, place);
}
int rowansPost(const Save *p, int blanket, int antlers) {
    int post = blanket == CLOUD_BLANKET  ? CLOUD_POST
               : blanket == STAR_BLANKET ? STAR_POST
               : p->fold & WOOL_GIFT     ? HILL_BLANKET
                                         : LETTER_POST;
    return post | (antlers + 1) << POST_FINERY | (rowanSock(p, 0, 0) ? SOCKED : 0);
}
void fittingScene(const Game *g) {
#if defined(__APPLE__)
    float spin, zoom;
    dfMirrorPose(g, &spin, &zoom);
    float t = renderPose(g) * DT;
#else
    float t = g->poseTime * DT, spin = g->spin;
#endif
    float angle = PI - .52f + spin;
    int place = finery[g->row].place;
    yaw = 0;
    day = 1;
    stats.actors = 1;
    if (place == HAT_PLACE) {
#if defined(__APPLE__)
        // Keep the antennae, the rotor and the umbrella visible at every yaw.
        // A single frame for all hats also keeps repeated swipes steady.
        eye = (V){0, 1.976f - .432f * zoom, -2.087f - 1.214f * zoom};
        pitch = .094f + .039f * zoom;
#else
        eye = g->closeUp ? (V){0, 1.472f, -2.85f} : (V){0, 1.63f, -1.75f};
        pitch = g->closeUp ? .145f : .1f;
#endif
        traveler(g, (V){0}, PI - .445f + spin);
    } else if (place == RABBIT_PLACE) {
#if defined(__APPLE__)
        eye = (V){.09f * sinf(angle), .814f - .12f * zoom, -1.59f + .39f * zoom + .09f * cosf(angle)};
#else
        eye = g->closeUp ? (V){0, .5f, -1.05f} : (V){0, .8f, -1.6f};
#endif
        pitch = .19f;
        Buddy b = {.active = true, .yaw = angle};
        trailHare(&b, HOME, 0, t, g->row);
    } else if (place == BELLWING_PLACE) {
#if defined(__APPLE__)
        float lead = .278f + .242f * zoom;
        eye = (V){lead * sinf(angle), 1.39f + .015f * zoom, -3.32f + 1.34f * zoom + lead * cosf(angle)};
#else
        eye = g->closeUp ? (V){0, 1.32f, -2.1f} : (V){0, 1.36f, -3.1f};
#endif
        pitch = .15f;
        drake((V){0, .12f, 0}, angle, t, .72f, .3f, .1f, g->row);
    } else {
        // Stand Rowan so that whichever end is being dressed is in the window.
#if defined(__APPLE__)
        bool roses = place == ANTLER_PLACE;
        float detail = roses ? 1 - zoom : zoom;
        eye = (V){0, 2.3f + (roses ? .32f : -.59f) * detail, -5.24f + (roses ? 2.52f : 1.72f) * detail};
        pitch = .137f - .043f * detail;
        float side = roses ? angle : angle - .75f, along = .21f + (roses ? .63f : -.19f) * detail;
#else
        bool roses = place == ANTLER_PLACE, whole = roses == g->closeUp;
        eye = whole ? (V){0, 2.4f, -5.3f} : roses ? (V){0, 2.5f, -3.4f} : (V){0, 1.6f, -3.2f};
        pitch = whole ? .13f : .09f;
        float side = roses ? angle : angle - .75f, along = roses ? .8f : whole ? .2f : -.4f;
#endif
        sunhart((V){-along * sinf(side), 0, -along * cosf(side)}, side, t, 0, 0, 1, rowansPost(&g->p, showing(g, BLANKET_PLACE), showing(g, ANTLER_PLACE)), 0,
                (Point){0}, (HartSpring){0});
    }
}

void fineryPanel(const Game *g) {
    static const char *const who[] = {"For you", "For Rowan", "For Rowan", "For a rabbit", "For a bellwing"};
    static const int marks[] = {I_CROWN, I_LEAF, I_LEAF, I_PAW, I_PAW};
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfFinery(g, who, marks);
        return;
    }
#endif
    const Finery *f = finery + g->row;
    bool mine = ownsFinery(&g->p, g->row), on = finerOn(&g->p, f->place) == g->row;
    const char *why = mine ? NULL : nobodyToWear(&g->p, g->row);
    panel(265, 21, 354, 63);
    label(284, 33, 1, GOLD, "Pretty things");
    icon(494, 37, 25, I_COIN, GOLD);
    label(526, 40, 0, CREAM, "%d", g->p.gold);
    panel(265, 94, 354, 323);
    enum { SHOWN = 7 };
    int first = (int)clamp(g->row - 3, 0, FINERY_COUNT - SHOWN);
    for (int i = first; i < first + SHOWN; i++) {
        bool own = ownsFinery(&g->p, i), worn = finerOn(&g->p, finery[i].place) == i;
        int y = 102 + (i - first) * 27;
        if (g->row == i)
            rect(277, y, 330, 27, SELECTED, 255);
        icon(285, y + 5, 22, marks[finery[i].place], worn ? TEAL : own ? GOLD : MUTED);
        label(319, y + 5, 0, g->row == i ? GOLD : own ? CREAM : MUTED, "%s", finery[i].name);
        if (worn) {
            icon(514, y + 5, 22, I_CHECK, TEAL);
            label(541, y + 5, 0, TEAL, "On");
        } else if (own)
            label(541, y + 5, 0, CREAM, "Yours");
        else if (!finery[i].price)
            label(526, y + 5, 0, MUTED, i == STARRY_CAP ? "Counting" : i == PROPELLER_CAP ? "Cards" : i == HEAD_BOOT ? "Supper" : i == PAPER_CROWN ? "Folding" : i == BROLLY_HAT ? "Mending" : i == COZY_HAT ? "Knitting" : "By hand");
        else {
            icon(531, y + 5, 20, I_COIN, GOLD);
            label(557, y + 5, 0, g->p.gold >= finery[i].price ? CREAM : MUTED, "%d", finery[i].price);
        }
    }
    rect(281, 293, 320, 1, GOLD, 145);
    label(284, 300, 0, TEAL, "%s", who[f->place]);
    label(500, 300, 0, MUTED, "%d of %d", fineryOwned(&g->p), FINERY_COUNT);
    paragraph(f->words, 284, 329, 321, CREAM);
    if (g->notice)
        label(284, 390, 0, GOLD, "%s", g->msg);
    else if (why)
        label(284, 390, 0, RUST, "%s", why);
    rect(16, 428, 608, 38, INK, 241);
    char act[40];
    snprintf(act, sizeof act, mine ? on ? "Take off" : "Put on" : !f->price ? "Show me the way" : g->box.sure ? "Yes, pay %d" : g->box.stall ? "Buy" : "Where to buy", f->price);
    label(-320, 435, 0, CREAM, "A  %s     X  %s     Y  Turn     B  %s", act,
          g->closeUp == (f->place == HAT_PLACE) ? "Zoom" : "Full view", g->box.sure ? "No, wait" : "Back");
}
