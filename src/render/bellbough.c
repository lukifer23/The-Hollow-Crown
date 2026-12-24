#include "rig.h"

void callFront(int call); // callers.c

// Bellbough. A tree big enough to live *inside*. All four doorways and the
// suspension span share their dimensions with the outdoor collision survey.
// Static scenery is baked once per visit in the same 16 m cells as the wood.
enum {
    SHINGLE = 0x276267,
    GLASS = 0xffd57b,
    LAMP = 0xffea9b,
    CORD = 0x784344,
    HEARTWOOD = 0x844e47,
    COPPER = 0xdd774a,
    SAPWOOD = 0xf2af66,
    DARK = 0x30263c,
    LEAF = 0x6be9cf
};
static V lift(V p, float h) {
    p.y += h;
    return p;
}
static V orbit(V p, float a, float r, float h) {
    return (V){p.x + sinf(a) * r, p.y + h, p.z + cosf(a) * r};
}
static V floorAt(float x, float z) {
    return (V){x, countryGround(BELLBOUGH, x, z), z};
}
static void acorn(V p, float s, Color c) {
    V bottom = lift(p, -.466f * s), cap = lift(p, .59f * s);
    V low = orbit(p, 0, .277f * s, -.094f * s), high = orbit(p, 0, .322f * s, .245f * s);
    for (int k = 1; k <= 6; k++) {
        V m = orbit(p, k * PI / 3, .277f * s, -.094f * s),
          n = orbit(p, k * PI / 3, .322f * s, .245f * s);
        tri(bottom, low, m, shade(c, .86f));
        quad(low, m, n, high, k % 2 ? c : shade(c, 1.17f));
        tri(cap, n, high, k % 2 ? 0x9c4b38 : COPPER);
        low = m;
        high = n;
    }
}
static void bower(V p, float r, Color c) {
    V first = orbit(p, 0, r, 0);
    for (int k = 1; k <= 8; k++) {
        V next = orbit(p, k * PI * .25f, (k % 2 ? .85f : 1) * r, k % 2 ? -.129f * r : 0);
        tri(first, next, lift(p, .54f * r), shade(c, .91f + .12f * cosf(k * 1.8f)));
        tri(next, first, lift(p, -.35f * r), shade(c, .55f + .09f * sinf(k)));
        first = next;
    }
}

static void greatCypress(const GreatTree *tree, int index) {
    V foot = floorAt(tree->at.x, tree->at.z);
    float r = tree->radius, height = 6 * r + 2 * sinf(index * 4);
    V top = orbit(foot, index, r * .47f, height);
    linkBeam(lift(foot, -3.7f), top, r * 1.04f, r * .46f, 9, 0x54374c);
    for (int j = 0; j < 7; j++) {
        float a = j * 2 * PI / 7 + index;
        V knee = orbit(foot, a, r * .86f, -2);
        V tip = orbit(foot, a + .11f, r * .58f, 7.54f + 2 * sinf(index + j));
        linkBeam(knee, tip, .24f * r, .129f * r, 5, j % 2 ? 0x694051 : 0x79505c);
        V twig = orbit(top, a, r * (1.95f + .64f * sinf(a + index)), r * (1.18f * cosf(j * 2.42f)));
        linkBeam(lift(top, -r * (1.24f + .27f * j)), twig, .36f * r, .14f * r, 5, 0x50304a);
        bower(twig, 1.71f * r, j % 2 ? 0x13615f : 0x126577);
        if (j % 3 == 0) {
            V shelf = orbit(foot, a, r, 4.8f + .72f * j + .33f * sinf(index * 6 + j));
            bower(shelf, .84f, index % 2 ? LEAF : 0xff927c);
            bower(lift(orbit(shelf, a + 1.14f, .72f, 0), -.68f), .53f, 0x84dbef);
        }
    }
}

// A window is a shallow bay. The warm panes sit in front of the jambs
// when viewed from outside, and well clear of the bark inside the court.
static void dormer(V o, float a, float h, float r, int side, Color glow) {
    V root = orbit(o, a, r, h), forward = orbit(root, a, side * .22f, 0);
    V top = lift(forward, 1.4f);
    for (int k = -1; k <= 1; k += 2) {
        V bottom = orbit(forward, a + k * PI / 2, .67f, 0);
        V eave = lift(bottom, .93f);
        quad(bottom, eave, top, forward, k > 0 ? glow : shade(glow, .83f));
        linkBeam(bottom, eave, .07f, .07f, 4, DARK);
        linkBeam(eave, top, .11f, .09f, 4, 0x412034);
        V brim = orbit(bottom, a, .35f * side, .96f), ridge = orbit(top, a, .35f * side, 0);
        quad(brim, ridge, orbit(ridge, a, -1.07f * side, 0), orbit(brim, a, -1.07f * side, 0),
             SHINGLE);
        linkBeam(brim, ridge, .051f, .06f, 4, SAPWOOD);
    }
    linkBeam(forward, top, .053f, .045f, 4, HEARTWOOD);
    linkBeam(orbit(forward, a + PI / 2, .85f, 0), orbit(forward, a - PI / 2, .85f, 0), .124f, .124f,
             5, COPPER);
}

// High porches, round windows and a copper line twisted through the bark.
// None of the upper floors are part of the walking surface.
static void commonTree(void) {
    V o = floorAt(0, TREE_COURT_Z);
    const int panels = 8;
    for (int quarter = 0; quarter < 4; quarter++) {
        float door = quarter * PI * .5f;
        float a = door + .251f, range = PI * .5f - 2 * .251f;
        for (int j = 0; j < panels; j++) {
            float low = a + range * j / panels, high = a + range * (j + 1) / panels;
            float u = 11.52f + .24f * (j % 2), v = 11.52f + .24f * ((j + 1) % 2);
            Color c = shade(HEARTWOOD, .77f + .25f * sinf(1 + j * 2.4f + quarter));
            V p = orbit(o, low, u, -.65f), q = orbit(o, high, v, -.65f);
            V under = orbit(o, low, 11.36f, 6), next = orbit(o, high, 11.36f, 6);
            quad(p, q, next, under, c);
            quad(orbit(o, low, 9.41f, -.66f), orbit(o, high, 9.41f, -.66f),
                 orbit(o, high, 9.54f, 6), orbit(o, low, 9.54f, 6), shade(c, 1.37f));
            if (j % 2 == 1) {
                linkBeam(lift(p, .3f), under, .31f, .22f, 5, shade(c, 1.22f));
                linkBeam(orbit(o, low, 9.48f, -.36f), orbit(o, low, 9.57f, 6), .25f, .21f, 5,
                         HEARTWOOD);
            }
            if (j % 4 == 0) {
                dormer(o, (low + high) * .5f, 1.64f, 9.14f, -1, quarter % 2 ? 0xffca73 : 0xffe891);
                dormer(o, (low + high) * .5f, 2.69f, 11.94f, 1, j ? 0xffb060 : 0xffd661);
            }
        }
        for (int k = -1; k <= 1; k += 2) {
            float b = door + k * .251f;
            V p = orbit(o, b, 9.41f, -.33f), q = orbit(o, b, 11.52f, -.33f);
            quad(p, q, lift(q, 6.33f), lift(p, 6.33f), 0x532d41);
            for (int n = 0; n < 2; n++) {
                V post = n ? p : q;
                linkBeam(post, lift(post, 5.26f), .225f, .17f, 6, COPPER);
                linkBeam(lift(post, 4.02f), orbit(o, door, n ? 9.41f : 11.52f, 5.79f), .21f, .38f,
                         5, 0xad6347);
                linkBeam(lift(post, 3.51f), lift(post, 3.85f), .264f, .25f, 6, SAPWOOD);
                acorn(orbit(lift(post, 3.05f), b, n ? -.46f : .46f, 0), 1.19f,
                      quarter == 2 ? LEAF : GLASS);
            }
        }
        linkBeam(orbit(o, door - .29f, 10.31f, 5.94f), orbit(o, door + .29f, 10.31f, 5.94f), 1.22f,
                 1.22f, 7, SHINGLE);
        for (int j = 0; j < 10; j++) {
            float d = door + j * PI / 20, e = d + PI / 20;
            V p = orbit(o, d, 11.36f, 6), q = orbit(o, e, 11.36f, 6);
            V P = orbit(o, d + .21f, 9.55f + 1 * (j % 2), 22),
              Q = orbit(o, e + .21f, 9.55f + 1 * ((j + 1) % 2), 22);
            quad(p, q, Q, P, shade(HEARTWOOD, .74f + .18f * cosf(d * 13)));
            quad(orbit(o, d, 9.54f, 6), orbit(o, e, 9.54f, 6), orbit(o, e + .21f, 8.45f, 22),
                 orbit(o, d + .21f, 8.45f, 22), j % 2 ? 0x653340 : 0x7e403c);
            quad(orbit(o, d, 8.48f, 5.8f), orbit(o, e, 8.48f, 5.8f), orbit(o, e, 12.84f, 5.8f),
                 orbit(o, d, 12.84f, 5.8f), j % 3 ? 0x422537 : 0x613545);
            for (int side = -1; side <= 1; side += 2) {
                float r = side < 0 ? 8.48f : 12.84f;
                V l = orbit(o, d, r, 5.82f), m = orbit(o, e, r, 5.82f);
                linkBeam(l, m, .21f, .21f, 5, SAPWOOD);
                linkBeam(l, lift(l, 1.16f), .088f, .088f, 4, HEARTWOOD);
                linkBeam(lift(l, 1.16f), lift(m, 1.16f), .069f, .069f, 4, COPPER);
                if (j % 3 == 0)
                    dormer(o, d, 7.29f, side < 0 ? 8.92f : 11.53f, side, j == 0 ? 0x78e6cd : GLASS);
            }
            if (j % 2) {
                V tip = orbit(o, e + .12f, 24 + 2 * sinf(j), 22 + 4 * cosf(e * 8));
                linkBeam(lift(q, 4), tip, 2.44f, .78f, 7, 0x48263b);
                bower(tip, 10.38f + 1.57f * cosf(j), j % 3 ? 0x16586c : 0x287c70);
                V vine = lift(tip, -6.f - .33f * j);
                linkBeam(tip, vine, .12f, .073f, 4, 0x134959);
                acorn(vine, 1.69f, LEAF);
            }
        }
    }
}
// The small holes between the wheel spokes let the sky through.
static void courtWheel(void) {
    V o = floorAt(0, TREE_COURT_Z);
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8, b = a + PI / 8;
        V p = orbit(o, a, 8.35f, 5.36f), q = orbit(o, b, 8.35f, 5.36f);
        linkBeam(p, q, .133f, .133f, 4, 0xdd7937);
        linkBeam(lift(p, -.47f), lift(q, -.47f), .092f, .092f, 4, SAPWOOD);
        linkBeam(lift(p, -.51f), lift(p, .59f), .08f, .08f, 4, COPPER);
        acorn(lift(p, -.92f), .95f, GLASS);
        V inner = orbit(o, b, 2.94f, 9.85f);
        linkBeam(lift(p, .55f), inner, .29f, .18f, 4, 0x613d40);
        linkBeam(inner, orbit(o, a, 2.94f, 9.85f), .25f, .25f, 6, 0xbe7754);
        quad(orbit(o, a, 2.55f, .026f), orbit(o, b, 2.55f, .026f), orbit(o, b, 2.74f, .026f),
             orbit(o, a, 2.74f, .026f), i % 2 ? SAPWOOD : 0x68e8d9);
    }
}

static V rail(float x, float height, float z) {
    return (V){x, ropeFloor(z) + height, z};
}
static void chimeCut(void) {
    // Copper rails follow the suspension curve, not a line between the banks.
    for (int i = 0; i < 40; i++) {
        float a = CUT_SOUTH + i * .5f, b = a + .48f;
        float w = 2.24f + .058f * sinf(i * 22);
        V p = rail(-w, 0, a), q = rail(w, 0, a), u = rail(w, 0, b), v = rail(-w, 0, b);
        quad(p, q, u, v, i % 3 ? 0xc28058 : 0xdc996b);
        quad(p, q, lift(q, -.18f), lift(p, -.18f), HEARTWOOD);
        quad(u, v, lift(v, -.18f), lift(u, -.18f), 0x473042);
        for (int side = -1; side <= 1; side += 2) {
            float x = side * 2.08f;
            quad(rail(x, .02f, a + .028f), rail(x - .18f * side, .02f, a + .028f),
                 rail(x - .18f * side, .02f, b - .02f), rail(x, .02f, b - .02f), SAPWOOD);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 2.03f;
        for (int i = 0; i <= 10; i++) {
            float z = CUT_SOUTH + i * 2;
            float tall = 1.36f + .087f * (5 - i) * (5 - i);
            V base = rail(x, -.47f, z), high = rail(x, tall, z);
            bool tower = i == 0 || i == 10;
            float w = tower ? .25f : .076f;
            linkBeam(base, high, w, w * .7f, 5, tower ? SHINGLE : CORD);
            if (i < 10) {
                float next = 1.36f + .087f * (4 - i) * (4 - i);
                linkBeam(high, rail(x, next, z + 2), .098f, .098f, 5, SAPWOOD);
                linkBeam(rail(x, .93f, z), rail(x, .93f, z + 2), .073f, .073f, 4, CORD);
                linkBeam(rail(x, .38f, z), rail(x, .38f, z + 2), .04f, .04f, 4, COPPER);
                linkBeam(base, rail(x, -.47f, z + 2), .17f, .17f, 4, DARK);
            }
            if (tower) {
                acorn(lift(high, .4f), 1.15f, LEAF);
                V tie = floorAt(x * 1.92f, z + (i == 0 ? -3 : 3));
                linkBeam(tie, high, .093f, .093f, 5, SAPWOOD);
            } else if (!(i % 2)) {
                float h = .9f + .51f * sinf(i * 1.88f);
                linkBeam(base, lift(base, -h), .039f, .039f, 4, COPPER);
                acorn(lift(base, -h - .28f), .91f, 0x85ddfb);
            }
        }
    }
    // A pale line of water far below the bridge.
    quad((V){-28, -5, 36}, (V){28, -5, 36}, (V){28, -5, 56}, (V){-28, -5, 56}, 0x287684);
    for (int i = 0; i < 39; i++) {
        V start = {-26 + 49 * fmodf(.618f * i, 1), -4.92f, 40 + 12 * fmodf(.39f * i, 1)};
        tri(start, addV(start, (V){2.16f, 0, -.072f}), addV(start, (V){.913f, 0, .084f}),
            i % 3 ? 0x9af9ed : 0x4fb8c3);
    }
}

// Each end of a line has a different bell. Watch the reeds for a reply.
// Flowers on the exchange grow from the same copper as the crank handles.
static void pipeHead(V o, float a, float rise, float scale, Color c) {
    V stem = orbit(o, a, .33f * scale, rise);
    V lip = orbit(stem, a, .51f * scale, .21f * scale);
    limb(o, stem, scale * .083f, scale * .09f, 6, COPPER);
    limb(stem, lip, scale * .13f, scale * .38f, 8, shade(c, .77f));
    V rim = orbit(lip, a, .08f * scale, .033f * scale);
    limb(lip, rim, .417f * scale, .419f * scale, 9, SAPWOOD);
    limb(rim, orbit(rim, a, .02f, .008f), .33f * scale, .33f * scale, 9, DARK);
}
// Little rooms around the lower court. Carved half doors, brass handles,
// shaded cloth canopies and painted jambs fit into the bark's collision ring.
static void cubby(V o, float a, Color cloth, bool hanging) {
    V door = orbit(o, a, 9.22f, 0);
    V peak = lift(door, 2.73f);
    V ridge = orbit(door, a, -.79f, 2.39f);
    for (int s = -1; s <= 1; s += 2) {
        float side = a + s * PI / 2;
        V jamb = orbit(door, side, .865f, -.095f);
        V post = lift(jamb, 2.12f);
        quad(door, jamb, post, lift(door, 2.12f), s == 1 ? 0x483042 : 0x592e39);
        tri(peak, post, lift(door, 2.12f), cloth);
        linkBeam(jamb, post, .124f, .123f, 5, SAPWOOD);
        V eave = orbit(post, a, -.81f, -.18f);
        quad(eave, post, peak, ridge, s == 1 ? shade(cloth, 1.32f) : cloth);
        linkBeam(eave, ridge, .071f, .071f, 4, GLASS);
        if (hanging) {
            linkBeam(eave, lift(eave, -.34f), .027f, .027f, 3, CORD);
            acorn(lift(eave, -.53f), .57f, LAMP);
        }
        for (int k = 0; k < 3; k++) {
            V u = orbit(lift(door, .188f + .63f * k), a, -.047f, 0);
            linkBeam(u, orbit(u, side, .855f, 0), .055f, .055f, 4, cloth);
        }
        V knob = orbit(door, side, .154f, 1.07f);
        limb(knob, orbit(knob, a, -.131f, 0), .088f, .089f, 6, SAPWOOD);
    }
}

static void boughStalls(V o) {
    Color shutters[] = {0xab3c53, 0x146974, 0x416e96, 0xdf7044};
    for (int q = 0; q < 4; q++)
        cubby(o, q * PI / 2 + 1.104f, shutters[q], q % 2);
    // Tansy's spare receivers hang on the hoops outside her workshop.
    for (int i = 0; i < 6; i++) {
        float a = PI / 2 + .36f + .125f * i;
        V hook = orbit(o, a, 8.37f, 4.79f);
        V end = lift(hook, -1.66f + .31f * sinf(i * 3.35f));
        linkBeam(hook, end, .031f, .031f, 4, 0x78cabc);
        limb(end, lift(end, -.369f), .092f, .206f, 7, i % 2 ? SAPWOOD : SHINGLE);
    }
    // Inlaid rings cross the paths without narrowing a doorway.
    for (int i = 0; i < 32; i++) {
        float a = i * PI / 16, b = a + PI / 16;
        Color c = i % 2 ? 0xad6942 : 0x944d48;
        quad(orbit(o, a, 6.91f, .021f), orbit(o, b, 6.91f, .021f), orbit(o, b, 7.97f, .021f),
             orbit(o, a, 7.97f, .021f), c);
        quad(orbit(o, a, 7.81f, .031f), orbit(o, b, 7.81f, .031f), orbit(o, b, 7.92f, .031f),
             orbit(o, a, 7.92f, .031f), SAPWOOD);
    }
}

static void kitchen(V p) {
    float x = p.x, y = p.y, z = p.z;
    taper(x, y - .22f, z, 1.02f, 1, .33f, 9, 0x4d3740);
    for (int i = 0; i < 10; i++) {
        V a = orbit(p, i * PI / 5, .866f, .08f);
        taper(a.x, a.y, a.z, .218f, .171f, .239f, 6, i % 3 ? 0x964d46 : 0xcd7854);
    }
    taper(x, y + .075f, z, .852f, .433f, .318f, 8, 0xf94622);
    taper(x, y + .195f, z, .395f, .76f, .481f, 9, DARK);
    taper(x, y + .592f, z, .759f, .684f, .265f, 9, 0x51314a);
    taper(x, y + .833f, z, .728f, .755f, .099f, 9, COPPER);
    taper(x, y + .922f, z, .687f, .688f, .018f, 9, 0xffb046);
    for (int s = -1; s <= 1; s += 2) {
        linkBeam(orbit(p, s * PI / 2, .65f, .71f), orbit(p, s * PI / 2, 1, .811f), .116f, .088f, 6,
                 0x824151);
        V a = orbit(p, 1.39f * s, .844f, 0);
        linkBeam(a, lift(a, 2.5f), .07f, .07f, 4, DARK);
    }
    linkBeam((V){x - 1.03f, y + 2.39f, z + .151f}, (V){x + 1.03f, y + 2.39f, z + .151f}, .079f,
             .079f, 4, HEARTWOOD);
    for (int k = -2; k <= 2; k++) {
        float a = x + k * .32f;
        linkBeam((V){a, y + 2.4f, z + .15f}, (V){a, y + 1.91f, z + .15f}, .014f, .013f, 3, CORD);
        taper(a, y + 1.78f, z + .15f, .13f, .081f, .173f, 6, k % 2 ? LEAF : SAPWOOD);
    }
    limb((V){x - .23f, y + .939f, z}, (V){x - .724f, y + 1.499f, z - .45f}, .047f, .051f, 4,
         SAPWOOD);
    for (int k = 0; k < 7; k++) {
        V pt = orbit(p, k * 2.388f, .407f + .14f * cosf(k), .937f);
        box3(pt.x, pt.y, pt.z, .076f, .039f, .054f, k % 2 ? 0xc47338 : 0x84c051);
    }
}

static void openBook(V p) {
    box3(p.x, p.y, p.z, .527f, .046f, .32f, 0x8a3536);
    V spine = lift(p, .065f);
    for (int s = -1; s <= 1; s += 2) {
        V tip = addV(spine, (V){.489f * s, .085f, 0});
        quad(addV(spine, (V){0, 0, -.30f}), addV(spine, (V){0, 0, .30f}),
             addV(tip, (V){0, 0, .30f}), addV(tip, (V){0, 0, -.30f}), s < 0 ? 0xffe39d : 0xffedbe);
        for (int i = 0; i < 4; i++) {
            V a = addV(spine, (V){s * .06f, .022f, .19f - .118f * i});
            V b = addV(a, (V){s * (i % 3 ? .36f : .221f), i % 3 ? .063f : .04f, 0});
            linkBeam(a, b, .012f, .012f, 3, i ? 0x502d38 : 0xaa3434);
        }
    }
}

static void workbench(V p) {
    float x = p.x, y = p.y, z = p.z;
    box3(x, y + .88f, z, 1.361f, .214f, .711f, 0xb56749);
    box3(x, y + .75f, z, 1.178f, .151f, .579f, DARK);
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 1.012f * s;
        box3(u, y - .46f, z, .226f, 1.29f, .511f, HEARTWOOD);
        box3(u, y + .25f, z, .24f, .083f, .541f, COPPER);
        float h = s == 1 ? .59f : .79f;
        taper(u, y + 1.072f, z, .211f, .217f, h, 7, s == 1 ? 0x5ec7c7 : 0xd24d3a);
        for (int i = 0; i < 3; i++)
            taper(u, y + 1.09f + .46f * i * h, z, .255f, .255f, .062f, 7, SAPWOOD);
    }
    openBook(lift(p, 1.094f));
}

// A ferry still waiting for the river, a keel on two sawhorses.
static void dryDock(V p) {
    V c = lift(p, .888f);
    float x = c.x, y = c.y, z = c.z;
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 1.26f * s;
        box3(u, y + .013f, z, .141f, .194f, 1.15f, 0xb3794c);
        for (int v = -1; v <= 1; v += 2) {
            V leg = {u, y + .018f, z + .84f * v};
            limb(leg, addV(leg, (V){.16f * v, -2.39f, .15f * v}), .12f, .16f, 5, HEARTWOOD);
        }
    }
    for (int i = -5; i < 5; i++) {
        float a = i * .2f, b = a + .2f;
        V l = {x + 2.97f * a, y + .194f + .66f * a * a, z},
          r = {x + 2.97f * b, y + .194f + .66f * b * b, z};
        for (int side = -1; side <= 1; side += 2) {
            V t = addV(l, (V){0, .72f + .227f * a * a, side * .936f * (1 - a * a)});
            V v = addV(r, (V){0, .72f + .227f * b * b, side * .936f * (1 - b * b)});
            V m = addV(l, (V){0, .252f, side * .692f * (1 - a * a)});
            V n = addV(r, (V){0, .252f, side * .692f * (1 - b * b)});
            quad(l, r, n, m, i % 2 ? 0x473542 : 0x5b3742);
            if (i != 3 || side < 0)
                quad(m, n, v, t, i % 2 ? 0x146579 : 0x2f8a91);
            linkBeam(t, v, .076f, .076f, 4, SAPWOOD);
            linkBeam(m, n, .031f, .031f, 4, COPPER);
            if (i % 2) {
                linkBeam(l, m, .051f, .059f, 4, SAPWOOD);
                linkBeam(m, t, .052f, .05f, 4, SAPWOOD);
            }
        }
        if (i % 2 == 0 && i >= -2 && i <= 2)
            box3(l.x, l.y + .48f, z, .125f, .09f, .776f * (1 - a * a), 0xf3ac67);
    }
    V bow = addV(c, (V){2.915f, 1.615f, 0});
    limb(bow, lift(bow, 1.43f), .048f, .061f, 5, CORD);
    tri(lift(bow, 1.384f), addV(bow, (V){-.77f, 1.279f, .071f}), lift(bow, .918f), 0xff754b);
    acorn(lift(bow, 1.561f), .592f, GLASS);
}
static void ferryLanding(V p) {
    // Under the toll the red steps can still be followed up to the roots.
    for (int i = 0; i < 8; i++) {
        float x = p.x - .79f * (i + 1);
        V at = floorAt(x, p.z + 1.94f);
        for (int k = 0; k < 3; k++) {
            float z = at.z + .923f * (k - 1);
            V l = floorAt(x - .375f, z - .446f), r = floorAt(x + .375f, z - .446f);
            V b = floorAt(x - .375f, z + .446f), c = floorAt(x + .375f, z + .446f);
            Color red = (k + i) % 3 ? 0xbb5441 : 0xd7674e;
            tri(lift(l, .05f), lift(r, .05f), lift(c, .05f), red);
            tri(lift(l, .05f), lift(b, .05f), lift(c, .05f), red);
        }
    }
    V a = floorAt(-28.88f, 63);
    // The old ferry door is still visible, sealed between living roots.
    for (int j = -3; j <= 3; j++) {
        float h = 3.07f - .094f * j * j;
        box3(a.x + 1.11f, a.y - .59f, a.z + .462f * j, .147f, h + .59f, .222f,
             j % 2 ? SHINGLE : 0x24535b);
    }
    for (int i = -1; i <= 1; i++) {
        V c = addV(a, (V){1.306f, 1.227f + .92f * i, 0});
        linkBeam(addV(c, (V){0, 0, -1.614f}), addV(c, (V){0, 0, 1.614f}), .117f, .117f, 4, COPPER);
    }
    V badge = addV(a, (V){1.485f, 1.44f, 0});
    limb(badge, addV(badge, (V){.116f, 0, 0}), .508f, .506f, 8, SAPWOOD);
    V hub = addV(badge, (V){.142f, 0, 0});
    tri(lift(hub, -.231f), addV(hub, (V){0, .126f, -.357f}), addV(hub, (V){0, .126f, .357f}), DARK);
    for (int s = -1; s <= 1; s += 2) {
        V left = addV(a, (V){2.13f, -1, s * 2.67f});
        V high = addV(a, (V){1.23f, 2.79f, s * 2});
        limb(left, high, .776f, .414f, 6, HEARTWOOD);
        limb(high, lift(a, 3.44f), .487f, .62f, 6, HEARTWOOD);
        acorn(addV(high, (V){.51f, -.923f, 0}), 1.15f, 0xf87942);
    }
    float x = p.x, y = p.y, z = p.z;
    box3(x, y - 1, z, .174f, 3.67f, .159f, HEARTWOOD);
    box3(x, y + .938f, z, .991f, .968f, .146f, SHINGLE);
    for (int s = -1; s <= 1; s += 2) {
        box3(x, y + 1.403f + .452f * s, z, 1.081f, .089f, .193f, SAPWOOD);
        V m = {x, y + 1.431f, z + .154f * s};
        tri(addV(m, (V){-.836f, 0, 0}), addV(m, (V){-.32f, .284f, 0}),
            addV(m, (V){-.32f, -.284f, 0}), LAMP);
        linkBeam(addV(m, (V){-.361f, 0, 0}), addV(m, (V){.217f, 0, 0}), .074f, .073f, 4, LAMP);
        V fare = addV(m, (V){.56f, 0, .013f * s});
        limb(fare, addV(fare, (V){0, 0, .028f * s}), .217f, .219f, 8, COPPER);
    }
    acorn(lift(p, 2.72f), 1.098f, GLASS);
}
static void palmOnSap(V p, float s) {
    V hand = lift(p, .08f);
    limb(p, hand, .161f, .187f, 7, 0xffc662);
    for (int j = -2; j <= 2; j++) {
        V finger = addV(hand, (V){j * .05f, 0, 0});
        V end = addV(finger, (V){j * .061f, .384f - .044f * j * j, .06f * s});
        limb(finger, end, .048f, .03f, 5, 0xffda72);
    }
}
static void splice(V p) {
    float x = p.x, y = p.y, z = p.z;
    taper(x, y - 1.036f, z, 1.16f, 1.259f, 1.263f, 10, 0x724450);
    taper(x, y + .16f, z, 1.02f, .742f, 2.175f, 9, 0x713847);
    for (int s = -1; s <= 1; s += 2) {
        box3(x, y + 1.011f, z + s * .786f, .681f, .854f, .151f, 0xad6239);
        for (int u = -1; u <= 1; u += 2) {
            V q = {x + .298f * u, y + 1.279f, z + s * .971f};
            palmOnSap(q, s);
            V b = {x + .926f * u, y + .182f, z + s * .299f};
            limb(b, lift(b, 2.1f), .108f, .121f, 6, COPPER);
            limb(lift(b, 2.1f), addV(b, (V){-u * .934f, 2.422f, .03f * s}), .121f, .11f, 6, COPPER);
        }
        V tie = {x, y + 2.67f, z + .321f * s};
        limb(addV(tie, (V){-.258f, .014f, 0}), addV(tie, (V){.258f, .014f, 0}), .154f, .164f, 5,
             0x53d8b7);
        tri(tie, addV(tie, (V){.21f, -.027f, .201f * s}), addV(tie, (V){.562f, -.85f, .62f * s}),
            0x85ffee);
    }
    taper(x, y + 2.718f, z, 1.472f, .382f, .652f, 9, SHINGLE);
    acorn(lift(p, 3.62f), 1.074f, LEAF);
}
static void rainBook(V p) {
    float x = p.x, y = p.y, z = p.z;
    taper(x, y - .685f, z, .92f, .826f, 1.794f, 8, SHINGLE);
    taper(x, y + 1.088f, z, 1.031f, 1.021f, .129f, 8, SAPWOOD);
    openBook((V){x, y + 1.217f, z - .334f});
    z += .349f;
    taper(x, y + 1.217f, z, .26f, .263f, 1.05f, 9, 0x237188);
    for (int k = 0; k < 5; k++)
        taper(x, y + 1.336f + .19f * k, z, .274f, .274f, .028f, 8, k == 2 ? LAMP : 0x8ef7ed);
    taper(x, y + 2.258f, z, .265f, .681f, .311f, 9, COPPER);
    taper(x, y + 2.564f, z, .754f, .731f, .084f, 9, LEAF);
    for (int j = 0; j < 22; j++) {
        float angle = j * 2.4f;
        V a = orbit(p, angle, 1.33f + fmodf(j * .821f, 1.633f), 0);
        a = floorAt(a.x, a.z);
        V shoot = orbit(a, angle, .139f, .346f + .201f * cosf(j));
        linkBeam(a, shoot, .023f, .031f, 3, 0x68c79b);
        bower(shoot, .171f, j % 2 ? 0xff74ad : 0x89fddc);
    }
}

static void station(V p, int id) {
    float x = p.x, z = p.z, y = p.y;
    bool high = id == HIGH_RELAY, reed = id == REED_BELL;
    float w = high ? 1.66f : 1.23f;
    Color top = reed ? 0x54baa9 : high ? 0x547ec5 : 0xe7906b;
    box3(x, y - 1.1f, z, w, 1.46f, .79f, DARK);
    box3(x, y + .36f, z, w - .09f, .54f, .73f, HEARTWOOD);
    box3(x, y + .9f, z, w + .08f, .13f, .91f, 0xd99659);
    box3(x, y + 1.03f, z, w - .14f, .91f, .61f, SHINGLE);
    for (int s = -1; s <= 1; s += 2) {
        box3(x, y + 1.14f, z + .641f * s, w - .21f, .69f, .056f, 0x182344);
        for (int k = -1; k <= 1; k++) {
            V at = {x + .52f * k, y + 1.48f, z + .73f * s};
            limb(at, addV(at, (V){0, 0, s * .07f}), .212f, .212f, 8, k == 0 ? SAPWOOD : top);
            limb(addV(at, (V){0, 0, s * .08f}), addV(at, (V){k * .09f, .2f, s * .1f}), .056f, .05f,
                 5, DARK);
        }
        float f = x + s * (w - .07f);
        taper(f, y + .38f, z, .16f, .135f, 1.99f, 6, COPPER);
        acorn((V){f, y + 2.48f, z}, .92f, high ? GLASS : LEAF);
    }
    if (reed) {
        for (int i = -2; i <= 2; i++)
            pipeHead((V){x + i * .36f, y + 1.77f, z}, PI + .29f * i, 1.21f + .62f * cosf(i * .96f),
                     .73f, LEAF);
    } else if (!high) {
        V c = lift(p, 2.44f);
        limb(addV(c, (V){-.87f, 0, 0}), addV(c, (V){.87f, 0, 0}), .57f, .57f, 12, 0x58bdda);
        for (int i = -2; i <= 2; i++)
            limb(addV(c, (V){i * .39f - .06f, 0, 0}), addV(c, (V){i * .39f + .06f, 0, 0}), .601f,
                 .601f, 12, SAPWOOD);
        pipeHead(lift(p, 2.91f), PI * .81f, .45f, 1.21f, COPPER);
    } else {
        // Crown collecting horn, with a hollow gold sun over the player.
        pipeHead(lift(p, 1.68f), PI, 2.38f, 2.09f, COPPER);
        for (int k = 0; k < 16; k++) {
            float a = PI * k / 8, b = a + PI / 8;
            V u = {x + 1.46f * cosf(a), y + 4.04f + 1.46f * sinf(a), z + .11f};
            V v = {x + 1.46f * cosf(b), y + 4.04f + 1.46f * sinf(b), z + .11f};
            limb(u, v, .12f, .12f, 5, SAPWOOD);
            if (k < 10)
                limb(u, (V){x + 1.96f * cosf(a), y + 4.04f + 1.96f * sinf(a), z + .11f}, .18f,
                     .027f, 5, COPPER);
        }
    }
}

#define IN_CELL(u, v) ((u) >= x && (u) < x + 16 && (v) >= z && (v) < z + 16)
// Everything inside the Common Tree. Nobody can see it from the far side of the wood.
void courtCell(int x, int z) {
    if (!IN_CELL(0, TREE_COURT_Z))
        return;
    courtWheel();
    boughStalls(floorAt(0, TREE_COURT_Z));
    for (int i = SALT_CALLS; i < CALLS; i++)
        callFront(i);
}
void bellboughCell(int x, int z) {
    for (int i = 0; i < nredwoods; i++)
        if (IN_CELL(redwoods[i].at.x, redwoods[i].at.z))
            greatCypress(redwoods + i, i);
    if (IN_CELL(0, TREE_COURT_Z)) {
        commonTree();
    }
    if (IN_CELL(sites[HOLD_DOOR].x, sites[HOLD_DOOR].z))
        owlGate();
    nightPosts(x, z);
    if (IN_CELL(-17, -12))
        dryDock(floorAt(-17, -12));
    for (int i = EVENING_POT; i <= RAIN_GAUGE; i++) {
        Site s = sites[i];
        if (!IN_CELL(s.x, s.z))
            continue;
        V p = floorAt(s.x, s.z);
        switch (i) {
        case EVENING_POT:
            kitchen(p);
            break;
        case MENDER_BENCH:
            workbench(p);
            break;
        case FERRY_SIGN:
            ferryLanding(p);
            break;
        case FIRST_SPLICE:
            splice(p);
            break;
        case RAIN_GAUGE:
            rainBook(p);
            break;
        case SOUNDING_POST:
            limb(lift(p, -.65f), lift(p, 1.71f), .38f, .27f, 7, HEARTWOOD);
            limb(lift(p, 1.66f), lift(p, 1.91f), .382f, .41f, 7, SAPWOOD);
            linkBeam(lift(p, 1.76f), rail(-2.03f, 1.41f, CUT_SOUTH), .061f, .061f, 5, COPPER);
            break;
        }
    }
    if (IN_CELL(0, 46))
        chimeCut();
    for (int id = COPY_BELL; id <= HIGH_RELAY; id++) {
        Site s = sites[id];
        if (IN_CELL(s.x, s.z))
            station(floorAt(s.x, s.z), id);
    }
#undef IN_CELL
}

// When the lines work each rail carries a wave. A return wave only comes
// back towards the kitchen once a living voice has got through.
static void pulseRail(int side, float seconds, bool answer) {
    Color color = side < 0 ? LAMP : 0xb2fff2;
    float x = side * 2.03f;
    for (int j = 0; j < 5; j++) {
        float beat = fmodf(seconds * .32f + j * .2f, 1.f);
        float z = CUT_SOUTH + 1 + (answer ? 1.f - beat : beat) * 18;
        float h = answer ? .93f : .38f;
        V a = rail(x, h, z - .257f), b = rail(x, h, z), c = rail(x, h, z + .257f);
        linkBeam(a, b, .029f, .175f, 5, color);
        linkBeam(b, c, .175f, .029f, 5, color);
    }
}

static void pennant(V p, float t, Color cloth) {
    // Folded into three broad pleats. The brass ring is at the top edge.
    V a = p, b = lift(p, -.754f);
    for (int j = 1; j <= 3; j++) {
        float ripple = sinf(4.42f * t - j * 1.51f);
        V c = addV(p, (V){.39f * j, .054f * ripple, .163f * ripple});
        V d = lift(c, -.754f);
        if (j == 3) {
            V tip = addV(a, (V){-.124f, -.368f, 0});
            tri(a, c, tip, cloth);
            tri(tip, d, b, cloth);
        } else {
            quad(a, c, d, b, j == 2 ? shade(cloth, .77f) : cloth);
            if (j == 1)
                for (int s = -1; s <= 1; s += 2) {
                    V f = {0, 0, .012f * s}, u = addV(a, f), v = addV(c, f);
                    quad(lift(u, -.147f), lift(v, -.147f), lift(v, -.256f), lift(u, -.256f), LAMP);
                }
        }
        a = c;
        b = d;
    }
}

void dialLights(const Game *g) {
    const Save *p = &g->p;
    float t = g->tick * DT;
    owlRoad(g);
    for (int i = 0; i < STATIONS; i++) {
        bool high = i == ON_CROWN;
        bool active = p->knock & (high ? HEARD_SEDGE : i == ON_GLASS ? DRUM_LIVE : REED_LIVE);
        if (!active)
            continue;
        Site s = sites[COPY_BELL + i];
        if (dist(p->x - s.x, p->z - s.z) > 39.f)
            continue;
        V base = addV(floorAt(s.x, s.z), (V){high ? 1.59f : 1.16f, 2.84f, 0});
        linkBeam(base, lift(base, 1.4f), .049f, .049f, 5, SAPWOOD);
        pennant(lift(base, 1.33f), t + i, high ? 0x7cdaff : i == ON_GLASS ? 0xff8b61 : 0x54f7d1);
    }
    if (fabsf(p->x) < 26 && fabsf(p->z - 46) < 34) {
        for (int s = -1; s <= 1; s += 2) {
            if (p->knock & (s < 0 ? DRUM_LIVE : REED_LIVE))
                pulseRail(s, t, false);
            if (p->knock & HEARD_SEDGE)
                pulseRail(s, t, true);
        }
    }
    if (dist(p->x, p->z - TREE_COURT_Z) > 24)
        return;
    V o = floorAt(0, TREE_COURT_Z);
    if (p->knock & HEARD_SEDGE) {
        // Tansy has tied the good blue ribbons to the four lintels.
        for (int j = 0; j < 4; j++) {
            float a = j * PI / 2;
            V at = orbit(o, a, 11.91f, 5.4f);
            for (int s = -1; s <= 1; s += 2) {
                V tie = orbit(at, a + PI / 2, 1.87f * s, 0);
                V end = orbit(tie, a, 1.016f + .21f * sinf(3 * t + s), -1.653f);
                V corner = orbit(end, a + PI / 2, .419f * s, -.738f);
                quad(orbit(tie, a + PI / 2, -.476f * s, 0), tie, corner,
                     orbit(corner, a + PI / 2, -.56f * s, .296f), 0x70d5ff);
                tri(corner, orbit(corner, a + PI / 2, -.58f * s, .306f),
                    orbit(corner, a, .062f, -.383f), LAMP);
            }
        }
    }
    V pot = floorAt(sites[EVENING_POT].x, sites[EVENING_POT].z);
    for (int j = 0; j < 6; j++) {
        float u = fmodf(.446f * t + j * .169f, 1.f);
        V a = orbit(pot, t + j * 2.39f, .345f, .975f + .879f * u);
        float w = .065f * sinf(u * PI);
        tri(orbit(a, yaw + PI / 2, w, 0), orbit(a, yaw + PI / 2, -w, 0), orbit(a, t, .035f, w * 3),
            0xffdaab);
    }
}
