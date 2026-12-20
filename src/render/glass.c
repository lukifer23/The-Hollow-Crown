#include "memories.h"
#include "rig.h"

// Eight divisions around a wheel rim. The same piece fits Eda's hands,
// the doors at the old school and the space above the cottage headboard.
void glassStar(V a, V b, V up, int sides, float gleam, bool fine) {
    Color clear = sides & EDA_BIT ? 0xffb329 : 0x27c8ba;
    Color deep = sides & JORY_BIT ? 0xfd5656 : 0x4d63db;
    V mid = scaleV(addV(a, b), .5f);
    V side = scaleV(addV(b, scaleV(a, -1)), .5f);
    float radius = dist(dist(side.x, side.z), side.y);
    static const float x[] = {1, .707107f, 0, -.707107f, -1, -.707107f, 0, .707107f, 1};
    static const float y[] = {0, .707107f, 1, .707107f, 0, -.707107f, -1, -.707107f, 0};
    V rim = b, inner = addV(mid, scaleV(side, .71f));
    for (int k = 1; k <= 8; k++) {
        V v = addV(scaleV(side, x[k]), scaleV(up, radius * y[k]));
        V outer = addV(mid, v), core = addV(mid, scaleV(v, k % 2 ? .34f : .71f));
        tri(mid, inner, core, k % 2 ? 0xfff599 : 0xffcd48);
        float band = clamp(1 - fabsf(gleam - .125f * k) * 9.f, 0, 1);
        tri(outer, core, inner, shade(k % 2 ? deep : clear, 1 + .21f * band));
        tri(rim, outer, inner, shade(k % 2 ? clear : deep, .94f + .6f * band));
        limb(rim, outer, .069f * radius, .069f * radius, 4, k % 2 ? 0xdd7832 : 0xffc755);
        if (fine)
            limb(inner, core, .023f * radius, .024f * radius, 3, 0x632735);
        rim = outer;
        inner = core;
    }
}

static void pendant(const Game *g, V top, float r) {
    float t = g->poseTime * DT;
    float yaw = .27f * sinf(t * 1.8f);
    V mid = {top.x + .117f * r * sinf(t * 2.71f), top.y - r * 1.64f, top.z};
    V side = {r * cosf(yaw), 0, r * sinf(yaw)};
    V knot = {mid.x, mid.y + r, mid.z};
    limb(top, knot, .023f, .018f, 4, 0x45bbff);
    glassStar(addV(mid, scaleV(side, -1)), addV(mid, side), (V){0, 1, 0}, g->p.bySun,
              .5f + .5f * sinf(t * 1.3f), true);
    for (int i = -1; i <= 1; i++) {
        V pin = addV(mid, scaleV(side, i * .707107f));
        pin.y -= r * (i ? .707107f : 1);
        V end = addV(pin, (V){r * .063f * sinf(t * 3.7f + i), -r * .48f, 0});
        limb(pin, end, .013f, .012f, 3, 0x73caff);
        V gem = addV(end, (V){0, -r * .135f, 0});
        limb(end, gem, .012f, .116f * r, 5, 0xffe38e);
        limb(gem, addV(gem, (V){0, -.25f * r, 0}), .116f * r, .001f, 5, 0x34eede);
    }
}

void schoolLight(const Game *g, bool cottage) {
    if (!schoolGlass(&g->p))
        return;
    if (cottage) {
        pendant(g, (V){-3, 3.357f, 3.508f}, .47f);
        return;
    }
    const Waymark *m = waymarks + SHAREHOUSE;
    if (dist(eye.x - m->x, eye.z - m->z) > 33 || !inView(m->x, m->z, 6))
        return;
    float y = ground(m->x, m->z);
    for (int k = -1; k <= 1; k += 2) {
        if ((eye.z - m->z) * k < 0)
            continue;
        pendant(g, (V){m->x, y + 2.96f, m->z + k * (m->d + .547f)}, .571f);
    }
}

// Author the cord in absolute coordinates. Each segment and support
// belongs to one cache cell, including the bit over the western edge.
void cartLine(int i, int j) {
    if (i < -5 || i > -4 || j < 2 || j > 3)
        return;
    static const Point ties[] = {{-124,92.2f}, {-123.13f,97.52f}, {-123.41f,101},
                                 {-125.1f,106}, {-129.5f,109.4f}, {-134.1f,113.04f},
                                 {-140.4f,114.18f}, {-145.55f,115.1f}, {-150,116.78f}};
    V last = {0};
    for (int n = 0; n < COUNT(ties); n++) {
        float x = ties[n].x, z = ties[n].z, y = ground(x, z);
        V here = {x, y + (n == 0 ? 1.44f : 1.01f), z};
        if (n && blockX(x) == i && blockZ(z) == j) {
            if (n < COUNT(ties) - 1) {
                taper(x, y - .19f, z, .061f, .047f, 1.34f, 5, 0x804735);
                taper(x, here.y - .11f, z, .082f, .084f, .17f, 5, 0xffb23a);
                taper(x, here.y + .05f, z, .084f, 0, .18f, 5, 0xffe5a3);
            }
            V mid = scaleV(addV(here, last), .5f);
            mid.y -= .226f;
            limb(last, mid, .026f, .024f, 3, 0x258fff);
            limb(mid, here, .024f, .026f, 3, 0x48d2ff);
            tri(mid, addV(mid, (V){-.125f, -.245f, .11f}), addV(mid, (V){.14f, -.39f, .023f}),
                0x59edff);
        }
        last = here;
    }
}

// Wheel window, seven hat pegs and two doors. Flat inlays and painted
// forms are part of the cached building, not extra collision boxes.
void schoolJoinery(const Waymark *m, float y, bool small) {
    float x = m->x, z = m->z;
    for (int s = -1; s <= 1; s += 2) {
        float q = z + s * m->d, b = x + s * (m->w + .272f);
        // Give the gable a circular silhouette, visible on the way up from Osier.
        V mid = {b, y + 4.07f, z};
        if (!small)
            glassStar(addV(mid, (V){0, 0, -1.143f}), addV(mid, (V){0, 0, 1.143f}), (V){0, 1, 0},
                      EDA_BIT, .75f, true);
        else {
            V prev = addV(mid, (V){0, 1.144f, 0});
            for (int k = 1; k <= 8; ++k) {
                V next = addV(mid, (V){0, 1.144f * cosf(k * PI / 4), 1.144f * sinf(k * PI / 4)});
                tri(prev, mid, next, k % 2 ? 0xffc44b : 0x4c64cd);
                prev = next;
            }
        }
        if (small)
            continue;
        float face = q + s * .172f, trim = q + s * .264f;
        for (int i = -3; i <= 3; i++) {
            float u = x + i * .314f;
            box3(u, y + .116f, face, .149f, 2.343f, .025f, (i & 1) ? 0x206071 : 0x205566);
            box3(u, y + .714f, trim, .036f, .092f, .035f, 0xffbf57);
        }
        box3(x, y + .53f, q + s * .202f, 1.14f, .148f, .059f, 0x75383a);
        box3(x, y + 2.498f, q + s * .23f, 1.42f, .218f, .133f, 0x743e35);
        box3(x, y + 2.55f, q + s * .371f, 1.42f, .054f, .028f, 0xf1b865);
        // Threshold and tread lie below the ankle at the traversable edge.
        box3(x, y - .122f, q, 1.39f, .296f, .53f, 0x84788b);
        box3(x, y - .206f, q, 1.51f, .28f, .84f, 0xad9d95);
        for (int k = -1; k <= 1; k += 2) {
            float u = x + k * .906f;
            box3(u, y + 1.02f, trim, .115f, .31f, .057f, 0x372c45);
            taper(u, y + 1.118f, trim + s * .096f, .111f, .08f, .116f, 6, 0xffbb42);
            limb((V){x + 1.094f * k, y + 1.98f, trim}, (V){x + .6f * k, y + 2.517f, trim}, .066f,
                 .117f, 4, 0xf2ba6a);
            float wall = x + k * 2.81f;
            box3(wall, y + 2.43f, trim, .64f, .14f, .127f, 0x743f39);
            box3(wall, y + 1.968f, trim, .482f, .08f, .039f, 0x572e34);
            box3(wall, y + .906f, trim, .667f, .261f, .21f, 0x904237);
            box3(wall, y + 1.087f, trim, .69f, .109f, .247f, 0xf5b55b);
            for (int j = -2; j <= 2; j++) {
                float pot = wall + .244f * j, h = y + 1.13f + .05f * cosf(j * 3.12f + k);
                taper(pot, h, trim + s * .09f, .208f, .107f, .251f, 5, j % 2 ? 0x447868 : 0x528448);
                taper(pot, h + .183f, trim + s * .221f, .057f, .119f, .149f, 5,
                      j % 2 ? 0xde5564 : 0xffefac);
            }
            // The names have faded. A sail remains in chalk.
            float slate = x + k * 1.795f;
            box3(slate, y + .88f, face, .411f, 1.21f, .049f, 0x426476);
            float ink = q + s * .237f;
            tri((V){slate - .32f, y + 1.23f, ink}, (V){slate + .31f, y + 1.23f, ink},
                (V){slate - .071f, y + 1.04f, ink}, 0x84ddff);
            tri((V){slate - .06f, y + 1.3f, ink}, (V){slate + .28f, y + 1.3f, ink},
                (V){slate - .06f, y + 1.86f, ink}, 0xffede1);
            tri((V){slate - .141f, y + 1.3f, ink}, (V){slate - .301f, y + 1.3f, ink},
                (V){slate - .141f, y + 1.66f, ink}, 0xffd452);
        }
    }
}
