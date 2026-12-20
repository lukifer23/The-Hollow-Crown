#include "rig.h"

// Like the village windows, these petals keep their own colours after
// dusk. Only the open blooms and the silk embroidered in gold catch light.
static void lantern(int from) {
    for (int k = from; k < nv; k++)
        verts[k].a = 0;
}

static void sprays(V center, float scale, bool open, int k) {
    Color main = k % 3 == 0 ? 0xff6785 : k % 3 == 1 ? 0xffecbc : 0x91e7ee;
    V bud = addV(center, (V){0, .43f * scale, 0});
    if (open) {
        limb(center, bud, .03f * scale, .026f * scale, 4, 0x327157);
        int first = nv;
        for (int i = 0; i < 5; ++i) {
            float a = i * 2 * PI / 5 + k * 2.31f;
            float x = scale * sinf(a), z = scale * cosf(a);
            V tip = addV(bud, (V){x * .378f, .16f * scale, z * .378f});
            V p = addV(bud, (V){x * .21f + .145f * z, .046f * scale, z * .21f - .145f * x});
            V q = addV(bud, (V){x * .21f - .145f * z, .046f * scale, z * .21f + .145f * x});
            tri(bud, p, tip, main);
            tri(bud, tip, q, shade(main, .827f));
        }
        taper(bud.x, bud.y, bud.z, .11f * scale, .058f * scale, .129f * scale, 6, 0xffcc51);
        lantern(first);
    } else {
        limb(center, bud, .047f * scale, .037f * scale, 4, 0x31665e);
        taper(bud.x, bud.y, bud.z, .046f * scale, .171f * scale, .214f * scale, 5, 0xf58024);
        taper(bud.x, bud.y + .214f * scale, bud.z, .171f * scale, .029f * scale, .147f * scale, 5,
              0xffef78);
    }
    V c = addV(center, (V){0, .12f * scale, 0});
    for (int i = -1; i <= 1; i += 2) {
        float s = sinf(k * 2.18f) * i * scale, u = cosf(k * 2.18f) * i * scale;
        quad(c, addV(c, (V){.22f * s + .115f * u, .07f * scale, .22f * u - .115f * s}),
             addV(c, (V){.36f * s, .22f * scale, .36f * u}),
             addV(c, (V){.22f * s - .115f * u, .07f * scale, .22f * u + .115f * s}),
             i == 1 ? 0x68c57b : 0x359877);
    }
}

void cottageWreath(const Save *p) {
    if (p->garland != FAMILY_RING)
        return;
    V a = {0, 1.89f, -4.465f};
    for (int k = 1; k <= SPRIGS; ++k) {
        float u = k * 2 * PI / SPRIGS;
        V b = {.418f * sinf(u), 1.45f + .44f * cosf(u), -4.465f};
        limb(a, b, .064f, .064f, 5, 0x186654);
        limb(b, addV(b, (V){.06f * sinf(3 * u), .078f * cosf(3 * u), .08f}), .098f, .061f, 5,
             (Color[]){0xffcf59, 0xff7596, 0xffecc7}[k % 3]);
        a = b;
    }
    for (int side = -1; side <= 1; side += 2) {
        limb(a, (V){.242f * side, 1.984f, -4.47f}, .051f, .122f, 4, 0x23b6c7);
        limb(a, (V){.21f * side, 1.674f, -4.34f}, .07f, .04f, 4, 0x259cc3);
    }
}

// The eleven chisel lines stop below a new uncut band. Lay open
// quads on the same octagon as the beech, clear of its crown.
static V knot(V root, float angle, float h, float r, float u) {
    float s = sinf(angle), c = cosf(angle);
    return addV(root, (V){r * s + u * c, h, r * c - u * s});
}
static void ribbon(V root) {
    for (int i = 0; i < 8; i++) {
        float a = (i + .5f) * PI * .25f;
#define R(y, r, u) knot(root, a, y, r, u)
        quad(R(3.655f, 1.742f, -.727f), R(3.655f, 1.742f, .727f), R(4.036f, 1.706f, .708f),
             R(4.036f, 1.706f, -.708f), i % 2 ? 0x168baf : 0x207b9e);
        int first = nv;
        for (int j = -1; j <= 1; j++) {
            float b = .49f * j;
            quad(R(3.72f, 1.756f, b), R(3.86f, 1.736f, b + .117f), R(3.973f, 1.726f, b),
                 R(3.86f, 1.736f, b - .117f), j ? 0x6de4da : 0xffcc7c);
        }
        lantern(first);
        if (i % 2)
            continue;
        for (int side = -1; side <= 1; side += 2) {
            float u = (float)side;
            V a1 = R(3.85f, 1.83f, 0), b = R(3.273f, 2.01f, .226f * u);
            limb(a1, R(4.121f, 2.013f, .392f * u), .052f, .223f, 5, 0xff567e);
            limb(a1, b, .079f, .112f, 4, 0xc43862);
            limb(b, R(2.68f + .203f * u, 2.183f, .173f * u), .112f, .075f, 4, 0xff7395);
        }
        limb(R(3.825f, 1.818f, 0), R(3.83f, 2.05f, 0), .176f, .132f, 7, 0xffc953);
#undef R
    }
}

static void bees(const Game *g, V base, float radius) {
    float t = g->poseTime * DT;
    for (int i = 0; i < 7; ++i) {
        float phase = i * 2.173f + t * (.603f + (i % 4) * .416f);
        V a = addV(base, (V){radius * sinf(phase), .223f * cosf(t * 3.1f + i) + i * .094f,
                             radius * cosf(phase)});
        V b = addV(a, (V){.103f * cosf(phase), .021f, -.103f * sinf(phase)});
        limb(a, b, .045f, .056f, 4, 0xffb61f);
        float h = .095f + .047f * sinf(t * 27 + i);
        tri(a, b, addV(a, (V){.108f * sinf(phase), h, .108f * cosf(phase)}), 0xfffbca);
        tri(a, b, addV(a, (V){-.108f * sinf(phase), h, -.108f * cosf(phase)}), 0xfffbca);
    }
}

// The stone hawk faces the bend where the sunhart approaches. Its
// upper feathers lift far enough to show the tube when she rings her bell.
static Joint stoneHawk(void) {
    const Waymark *tower = waymarks + RELAY;
    float x = tower->x, z = tower->z;
    Joint j;
    rootJoint(&j, (V){x - 2.58f, surface(FIELD, x, z) + .18f, z + 2.34f}, -.834f, 1);
    return j;
}

void hawkCamera(void) {
    Joint j = stoneHawk();
    eye = transform(&j, (V){1.15f, 2.24f, 6.638f});
    V head = transform(&j, (V){0, 2.36f, .32f});
    yaw = atan2f(head.x - eye.x, head.z - eye.z) + .205f;
    pitch = .236f;
}

static void mapHawk(const Save *p) {
    const Waymark *tower = waymarks + RELAY;
    float x = tower->x, z = tower->z;
    if (dist(x - eye.x, z - eye.z) > 45 || !inView(x, z, 5))
        return;
    Joint j = stoneHawk();
#define H(u, v, w) transform(&j, (V){u, v, w})
    const Color slate = 0x28455d, stone = 0x89c3cc, bronze = 0xffb841;
    limb(H(0, -.22f, 0), H(0, 1.43f, 0), .49f, .28f, 7, slate);
    limb(H(0, .93f, 0), H(0, 2.47f, 0), .23f, .57f, 7, stone);
    limb(H(0, 1.63f, .09f), H(0, 2.19f, .34f), .3f, .38f, 7, 0xffe4ac);
    limb(H(0, 2.36f, .17f), H(0, 2.94f, .25f), .57f, .34f, 7, slate);
    limb(H(0, 2.56f, .57f), H(0, 2.38f, .92f), .186f, .024f, 5, bronze);
    for (int s = -1; s <= 1; s += 2) {
        limb(H(.202f * s, 2.622f, .59f), H(.224f * s, 2.607f, .648f), .078f, .063f, 7, bronze);
        limb(H(.102f * s, 2.65f, .69f), H(.46f * s, 2.828f, .472f), .07f, .012f, 4, stone);
        float u = p->garland >= HAWK_REST ? .36f : -.44f;
        for (int k = 0; k < 5; k++) {
            float m = 2.08f + .097f * k;
            float n = 1.12f + .19f * k;
            V a = H(.38f * s, m, .02f), b = H(n * s, m + u * n + .114f * k, .068f);
            limb(a, b, .146f, .072f, 4, k % 2 ? slate : stone);
            limb(b, H((n + .2f) * s, m + u * n + .132f * k + .12f, .011f), .074f, .008f, 4, bronze);
        }
    }
    limb(H(-.21f, 1.27f, .362f), H(1.064f, 1.54f, .2f), .112f, .112f, 8, 0xb34c49);
    if (p->garland < HAWK_REST)
        limb(H(.94f, 1.52f, .214f), H(1.096f, 1.556f, .189f), .14f, .14f, 8, bronze);
    else {
        // Rolled vellum inside the open tube. Mallow brings a single spool.
        limb(H(1.02f, 1.532f, .212f), H(1.345f, 1.601f, .178f), .084f, .084f, 6, 0xffdf92);
        limb(H(1.162f, 1.533f, .241f), H(1.253f, 1.312f, .375f), .017f, .016f, 4, 0x4cdeef);
        if (p->garland == HAWK_REST) {
            limb(H(.62f, 1.518f, .286f), H(.65f, 1.29f, .417f), .026f, .028f, 4, 0x94fbde);
            limb(H(.662f, 1.327f, .42f), H(.696f, 1.012f, .476f), .125f, .125f, 8, 0x20bfe8);
            for (int i = 0; i < 2; i++) {
                float x = .662f + i * .035f, y = 1.29f - i * .32f, z = .421f + i * .054f;
                limb(H(x, y, z), H(x, y + .08f, z), .155f, .155f, 8, bronze);
            }
        }
    }
#undef H
}

static bool hiddenHart(const Game *g, const Procession *w) {
    V neck = {w->at.x, surface(FIELD, w->at.x, w->at.z) + 1.62f, w->at.z};
    V head = addV(neck, (V){.89f * sinf(w->yaw), .84f, .89f * cosf(w->yaw)});
    return blocksView(g, neck, .74f) || blocksView(g, head, .63f);
}

void procession(const Game *g) {
    const Save *p = &g->p;
    const Procession *w = &g->hart;
    if (p->area != FIELD || g->page <= CREATE)
        return;
    mapHawk(p);
    float x = w->at.x, z = w->at.z;
    float d = dist(eye.x - x, eye.z - z);
    if (d < 65 && d > 1.39f && inView(x, z, 3) && (d > 8 || !hiddenHart(g, w))) {
        float t = g->poseTime * DT, y = surface(FIELD, x, z);
        float rest = (1 - w->pace) * (.4f + .38f * cosf(t * 1.77f));
        sunhart((V){x, y, z}, w->yaw, t, w->step, w->pace * MALLOW_EFFORT, MALLOW_SCALE,
                WEDDING_POST, rest, footing(FIELD, x, z, w->yaw, MALLOW_SCALE), (HartSpring){0});
        if (d < 33)
            contact(FIELD, x, z, .78f, .96f, 151);
        if (d < 19 && w->pace < .55f)
            bees(g, (V){x, y + 1.12f, z}, .83f);
        ++stats.actors;
    }

    const Waymark *m = waymarks + LONELY_BEECH;
    float r = dist(eye.x - m->x, eye.z - m->z);
    if (p->garland < WAKING_WOOD || r > 52 || !inView(m->x, m->z, 9))
        return;
    if (p->garland >= VOWS_ALIGHT)
        ribbon((V){m->x, surface(FIELD, m->x, m->z), m->z});
    V a = {0};
    for (int i = 0; i <= SPRIGS; ++i) {
        Point pt = sprigAt(i);
        V b = {pt.x, surface(FIELD, pt.x, pt.z) + .076f, pt.z};
        if (i > 0) {
            bool open = p->wreath & (1 << (i - 1));
            V mid = scaleV(addV(a, b), .5f);
            mid.x += (mid.x - m->x) * .029f;
            mid.z += (mid.z - m->z) * .029f;
            mid.y = surface(FIELD, mid.x, mid.z) + .119f;
            Color twine = open ? 0x2a936d : 0x20c2d5;
            limb(a, mid, .033f, .05f, 3, twine);
            limb(mid, b, .05f, .033f, 3, twine);
            if (r < 24 && open)
                sprays(mid, .76f, true, i + 2);
        }
        if (i < SPRIGS)
            sprays(b, 1.28f, p->wreath & (1 << i), i);
        a = b;
    }
    if (r < 27)
        bees(g, (V){m->x, surface(FIELD, m->x, m->z) + 1.11f, m->z}, 3.48f);
}
