#include "interface.h"
#include "rig.h"
#if defined(__APPLE__)
#include "DFCloth.h"
#endif

// The same brass practice circle appears at two scales. On the High Watch
// its outer edge is exactly the minimum shooting distance for the bow.
static V spoke(float a, float r, float y, float z) {
    return (V){sinf(a) * r, y, z + cosf(a) * r};
}

static void inlay(float radius, float z) {
    const Color boards[] = {0x6b5153, 0x735957, 0x7b6058, 0x775655, 0x795b54};
    const Color border[] = {0xc68940, 0xffdb77, 0x273f51, 0x3d5860, 0xe5a451};
    const float cuts[] = {1, .991f, .96f, .93f, .869f, .851f};
    for (int i = 0; i < 48; i++) {
        float a = i * PI / 24, b = (i + 1) * PI / 24;
#if defined(__APPLE__)
        int trim = nv;
#endif
        for (int j = 0; j < COUNT(border); j++) {
            float r = radius * cuts[j], l = radius * cuts[j + 1];
            quad(spoke(a, l, .003, z), spoke(a, r, .003, z), spoke(b, r, .003, z),
                 spoke(b, l, .003, z), j == 3 && i % 2 ? 0x334957 : border[j]);
        }
        if (i % 2) {
            float mid = (a + b) * .5f;
            quad(spoke(a, radius * .897f, .014, z), spoke(mid, radius * .857f, .014, z),
                 spoke(b, radius * .897f, .014, z), spoke(mid, radius * .921f, .014, z), 0xd79a4a);
        }
#if defined(__APPLE__)
        appleMaterial(trim,DFBrass);
        int floor = nv;
#endif
        float r = radius * .851f;
        tri(spoke(a, r, .003, z), spoke(b, r, .003, z), (V){0, .003, z}, boards[(i / 2) % 5]);
#if defined(__APPLE__)
        appleMaterial(floor,DFFloor);
        if (radius<3 && appleDisplay.quality>=2) {
            V pin = spoke((a+b)*.5f,radius*.804f,.004f,z);
            int head = nv;
            taper(pin.x,pin.y,pin.z,.021f,.015f,.006f,6,i%2 ? 0xda9045 : 0xfab445);
            appleMaterial(head,DFBrass);
        }
#endif
        if (i % 3 == 0) {
            float d = i % 6 ? .411f : .674f;
            V left = spoke(a - .147f, radius * .219f, .013, z),
              right = spoke(a + .147f, radius * .219f, .013, z),
              tip = spoke(a, d * radius, .013, z), mid = spoke(a, .187f * radius, .013, z);
            tri(left, tip, mid, 0xba7846);
            tri(mid, tip, right, 0x99593f);
        }
    }
    taper(0, .005, z, radius * .217f, radius * .217f, .009, 24, 0xaf7541);
    taper(0, .014, z, radius * .196f, radius * .196f, .008, 24, 0x392d3a);
}

static void parapet(float r, int n, bool half) {
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n;
        V p = spoke(a, r, .617f, 0), q = spoke(b, r, .617f, 0);
        if (half && p.z < -1.4f)
            continue;
#if defined(__APPLE__)
        int rail = nv;
#endif
        limb(p, q, .096, .094, 5, 0x665068);
        taper(p.x, -.037, p.z, .202, .14, .757, 6, 0x50455b);
#if defined(__APPLE__)
        appleMaterial(rail,DFPost);
        int cap = nv;
        if (half && appleDisplay.quality>=2) {
            taper(p.x,.151f,p.z,.194f,.207f,.053f,8,0xb37447);
            taper(p.x,.664f,p.z,.162f,.173f,.062f,8,0xf7bb5e);
        }
#endif
        taper(p.x, .72, p.z, .166, .109, .115, 6, 0xc48a48);
#if defined(__APPLE__)
        appleMaterial(cap,DFBrass);
#endif
        if (!half) {
            limb(spoke(a, r, .18f, 0), spoke(b, r, .18f, 0), .216, .216, 5, 0x564c61);
            if (i % 4 == 0) {
                taper(p.x, .836, p.z, .127, .081, .227, 6, 0xffbc4a);
                taper(p.x, 1.063, p.z, .147, 0, .221, 6, 0x883337);
            }
        }
    }
}

// The watch is open all the way round. At the rail the player can
// look past the eaves to the ring road and inner courts below.
static void lowerTown(void) {
    static const Color plots[] = {0x55835e, 0x588659, 0x6b8654, 0x49765c, 0x578561};
    for (int i = 0; i < 48; i++) {
        float a = i * PI / 24, b = (i + 1) * PI / 24;
        V nearA = spoke(a, 12, -15.32f, 0), nearB = spoke(b, 12, -15.32f, 0);
        V roadA = spoke(a, 16, -15.34f, 0), roadB = spoke(b, 16, -15.34f, 0);
        V lawnA = spoke(a, 37, -15.5f, 0), lawnB = spoke(b, 37, -15.5f, 0);
        tri((V){0, -15.32f, 0}, nearA, nearB, 0x78655c);
        quad(nearA, nearB, roadB, roadA, i % 3 ? 0xb3835a : 0xb78761);
        quad(roadA, roadB, lawnB, lawnA, i % 6 ? plots[i % COUNT(plots)] : 0xab7959);
        float ridge = -5 + 3 * sinf(a * 7), next = -5 + 3 * sinf(b * 7);
        quad(lawnA, lawnB, spoke(b, 68, next, 0), spoke(a, 68, ridge, 0),
             plots[(i + 2) % COUNT(plots)]);
        if (i % 4 == 2) {
            V p = spoke(a, 17.5f, -15.5f, 0);
            taper(p.x, p.y, p.z, .43f, .28f, 3.7f, 5, 0x63434b);
            taper(p.x, p.y + 2.6f, p.z, 1.83f, 2.45f, 1.49f, 6, 0x2c5e58);
            taper(p.x, p.y + 4.09f, p.z, 2.45f, 0, 2.45f, 6, i % 3 ? 0x498250 : 0xb77931);
        }
    }
}

static V windowCorner(V p, float height, float delta, float side, float angle, float half) {
    float d = (2.31f + .86f * delta / height) * cosf(half) + .02f;
    return (V){p.x + d * sinf(angle) + side * cosf(angle), p.y + height - delta,
               p.z - d * cosf(angle) + side * sinf(angle)};
}

void trainingGround(bool small) {
    float radius = small ? 4.82f : 10.93f;
    taper(0, -.46, 0, radius - .12f, radius, .435, 32, 0x423745);
    int n = small ? 24 : 32;
#if defined(__APPLE__)
    int tile = nv;
#endif
    for (int i = 0; i < n; i++) {
        float a = (i + .009f) * 2 * PI / n, b = (i + .991f) * 2 * PI / n;
        Color stone[] = {0x6a6070, 0x736876, 0x655969, 0x665d6c, 0x726572};
        tri((V){0, -.012, 0}, spoke(a, radius, -.012, 0), spoke(b, radius, -.012, 0), stone[i % 5]);
        if (!small) {
            quad(spoke(a, 9.83f, -.003, 0), spoke(a, 9.49f, -.003, 0), spoke(b, 9.49f, -.003, 0),
                 spoke(b, 9.83f, -.003, 0), i % 2 ? 0x50465c : 0x3b364b);
            tri(spoke(a, 9.38f, -.003, 0), spoke((a + b) * .5f, 8.45f, -.003, 0),
                spoke(b, 9.38f, -.003, 0), 0x89737b);
        }
    }
#if defined(__APPLE__)
    appleMaterial(tile,DFStonePath);
#endif
    parapet(small ? 4.19f : 10.45f, n, small);
    inlay(small ? 2.88f : BOW_RING, small ? 0 : encounters[CAPTAIN].z);
    if (small)
        return;
    lowerTown();
    // Brindlewick and the chimneys of the imperial aqueduct below the rail.
    for (int i = 0; i < 36; i++) {
        float a = i * PI / 18;
        V p = spoke(a, 27 + 8 * sinf(7 * a), -16, 0);
        float h = 13.4f + 2.28f * cosf(5 * a) + 1.6f * cosf(13 * a);
        bool tower = i % 5 == 1;
        if (tower)
            h += 3.4f;
        taper(p.x, p.y, p.z, 3.17, 2.31, h, tower ? 8 : 5, 0xa5837b);
        taper(p.x, p.y + h, p.z, 2.98, 1.66, 1.46, 6, i % 3 ? 0x854452 : 0x3f536c);
        taper(p.x, p.y + h + 1.46f, p.z, 1.66, 0, tower ? 5.56 : 1.62, 6,
              i % 3 ? 0x9d5351 : 0x446075);
        if (tower || !(i % 2)) {
            // Warm window slits on the inward wall and a band under the roof.
            taper(p.x, p.y + h - .66f, p.z, 2.54f, 2.63f, .617f, tower ? 8 : 5, 0x655166);
            float half = PI / (tower ? 8 : 5);
            float face = (.5f + floorf(-a / (2 * half))) * 2 * half;
            for (int j = -1; j <= 1; j += 2) {
                float l = .57f * j - .216f, r = l + .432f;
                quad(windowCorner(p, h, 3.94f, l, face, half),
                     windowCorner(p, h, 3.94f, r, face, half),
                     windowCorner(p, h, 2.23f, r, face, half),
                     windowCorner(p, h, 2.23f, l, face, half), i % 3 ? 0x4c455b : 0xffcd70);
            }
        }
        if (tower)
            taper(p.x, p.y + h + 6.75f, p.z, .21, 0, 1.66, 5, 0xfbc865);
    }
    // Stairwell grips and stripes at the south parapet.
    for (int i = 0; i < 6; i++)
        box3(0, -.008, -8.71f - .253f * i, 1.065, .026, .103, i % 2 ? 0x51363b : 0x875441);
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 1.143f;
        taper(x, 0, -8.73, .132, .087, .716, 6, 0x693a3f);
        limb((V){x, .718f, -8.73f}, (V){x, .961, -10.34f}, .102, .092, 6, 0xe8a549);
    }
}
static void pedestal(float x, float z) {
    taper(x, -.015, z, .611, .478, .149, 8, 0x41364a);
    taper(x, .134, z, .49, .236, .435, 8, 0x254862);
    taper(x, .57, z, .296, .447, .139, 8, 0xd58235);
    taper(x, .709, z, .45, .429, .096, 8, 0x5e2a37);
    taper(x, 1.81, z, .462, .451, .113, 8, 0x6d3533);
    taper(x, 1.923, z, .474, .294, .079, 8, 0xf2ad48);
    for (int s = -1; s <= 1; s += 2)
        for (int j = -1; j <= 1; j += 2)
            taper(x + s * .301f, .798f, z + j * .244f, .046, .054, 1.023, 5, 0xffcb65);
}

static void banner(float x, float y, float z, int s, float t) {
    taper(x, y, z, .144, .056, 3.77, 6, 0x3b344a);
    taper(x, y + 3.6f, z, .145, 0, .426, 6, 0xffc86d);
    limb((V){x - s * .096f, y + 3.32f, z}, (V){x + s * 1.072f, y + 3.32f, z}, .06, .059, 5,
         0xd29a52);
    for (int i = 0; i < 7; i++) {
        float a = .064f * sinf(t * 1.332f + .76f * i) * i;
        float b = .064f * sinf(t * 1.332f + .76f * (i + 1)) * (i + 1);
        float h = y + 3.33f - i * .31f;
        V l = {x + s * .167f, h, z + a}, r = {x + s * .95f, h, z + a};
        V ll = {l.x, h - .31f, z + b}, rr = {r.x, h - .31f, z + b};
        if (i == 6)
            tri(l, r, (V){x + s * .555f, h - .53f, z + b}, 0xfbc478);
        else
            quad(l, r, rr, ll, i == 1 || i == 5 ? 0xffce70 : i < 3 ? 0x8b283e : 0xbc3340);
        if (i == 3) {
            float mid = x + s * .559f;
            V u = {mid, h + .22f, z + a - .025f}, v = {mid, h - .541f, z + b - .025f};
            quad(u, (V){mid - .229f, h - .15f, z + (a + b) * .5f - .026f}, v,
                 (V){mid + .229f, h - .15f, z + (a + b) * .5f - .026f}, 0xffe6a4);
        }
    }
}

void watchHouse(float x, float y, float z) {
    for (int s = -1; s <= 1; s += 2)
        banner(x + s * 1.36f, y + .967f, z - .505f, s, 0);
    limb((V){x, y + 3.198f, z}, (V){x, y + 3.198f, z - .32f}, .542, .465, 10, 0xd18c40);
    limb((V){x, y + 3.198f, z - .32f}, (V){x, y + 3.198f, z - .37f}, .384, .384, 10, 0x374661);
    for (int s = -1; s <= 1; s += 2) {
        float u = x + s * .177f;
        limb((V){u, y + 3.219f, z - .36f}, (V){u, y + 3.219f, z - .397f}, .148, .155, 7, 0xffdf85);
        tri((V){u - s * .114f, y + 3.247f, z - .397f}, (V){u + s * .224f, y + 3.524f, z - .39f},
            (V){u + s * .073f, y + 3.235f, z - .405f}, 0xffbf53);
    }
    tri((V){x - .091f, y + 3.123f, z - .397f}, (V){x + .091f, y + 3.123f, z - .397f},
        (V){x, y + 2.977f, z - .394f}, 0xe77b37);
}

static void paradeDrum(const Game *g, float t) {
    float x = sites[PARADE_DRUM].x, z = sites[PARADE_DRUM].z;
    if (!inView(x, z, 1.32f) || dist(eye.x - x, eye.z - z) < 1.08f)
        return;
    taper(x, .17f, z, .135f, .104f, 1.38f, 6, 0x763e39);
    taper(x, .82f, z, .128f, .154f, .23f, 6, 0xf2a843);
    V middle = {x, 1.51f, z}, toward = {-.66f, 0, .7513f}, side = {.7513f, 0, .66f};
    for (int i = 0; i < 3; i++) {
        V v = addV(middle, scaleV(toward, .196f * i - .294f));
        V w = addV(v, scaleV(toward, .196f));
        limb(v, w, .591f, .591f, 12, i == 1 ? 0xb73537 : 0xe69a33);
    }
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6;
        V v = addV(middle, scaleV(side, .609f * cosf(a)));
        v.y += .609f * sinf(a);
        limb(addV(v, scaleV(toward, -.179f)), addV(v, scaleV(toward, .18f)), .044f, .044f, 4,
             0xffc667);
        V w = addV(middle, scaleV(toward, .323f));
        for (int s = -1; s <= 1; s += 2) {
            float b = a + s * PI / 12;
            V end = addV(w, scaleV(side, .592f * cosf(b)));
            end.y += .592f * sinf(b);
            tri(w, addV(v, scaleV(toward, .323f)), end, i % 2 ? 0xffe5a3 : 0xfcd490);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        V v = addV(addV(middle, scaleV(toward, .38f)), scaleV(side, .321f * s));
        V w = addV(addV(middle, scaleV(toward, .401f)), scaleV(side, -.318f * s));
        v.y += .343f + .053f * sinf(t * 5 + s);
        w.y -= .38f;
        limb(w, v, .044f, .035f, 5, 0x513248);
        taper(v.x, v.y - .115f, v.z, .081f, .112f, .145f, 6, 0xc64123);
        taper(v.x, v.y + .03f, v.z, .112f, 0, .086f, 6, 0xee7251);
    }
    if (g->p.badges == GRADUATED && !g->parade.active) {
        for (int i = 0; i < ACTS; i++) {
            float a = x + (i - 1) * .274f, b = z + (i - 1) * .24f;
            float h = 2.39f + .094f * sinf(t * 2.64f + i) - (i == 1 ? 0 : .17f);
            Color jewel = bestTime(&g->p, i) ? 0x6ffff2 : 0xffc85e;
            taper(a, h - .149f, b, 0, .118f, .202f, 5, jewel);
            taper(a, h + .053f, b, .118f, 0, .129f, 5, 0xffeda5);
        }
    }
}
// Her best cap has its own stand. Once somebody has had all six feathers
// she hangs a gilt one underneath, where she can see it from the ring.
static void capStand(const Game *g, float t) {
    float x = sites[BEST_CAP].x, z = sites[BEST_CAP].z;
    if (!inView(x, z, .8f))
        return;
    V up = {0, 1, 0}, front = {.93f, 0, .37f}, side = {.37f, 0, -.93f};
    taper(x, 0, z, .4f, .33f, .09f, 8, 0x4a2c33);
    taper(x, .09f, z, .3f, .12f, .13f, 8, 0xc98d3a);
    taper(x, .2f, z, .075f, .06f, .93f, 8, 0x7c4a35);
    taper(x, .62f, z, .1f, .1f, .06f, 8, 0xe3b04c);
    taper(x, 1.13f, z, .12f, .25f, .13f, 10, 0x8c5539);
    V card = {x + front.x * .29f, .3f, z + front.z * .29f};
    limb(card, addV(card, (V){0, .26f, 0}), .012f, .012f, 4, 0x6a3f33);
    V low = addV(card, (V){0, .2f, 0});
    quad(addV(low, scaleV(side, -.16f)), addV(low, scaleV(side, .16f)),
         addV(low, addV(scaleV(side, .16f), (V){-.05f, .19f, 0})),
         addV(low, addV(scaleV(side, -.16f), (V){-.05f, .19f, 0})), 0xffeccb);
    if (!g->bout.remembers)
        bestCap((V){x, 1.26f, z}, up, side, front, 1, CAP_FEATHERS);
    if (stoodUp(&g->p)) {
        V hook = {x + front.x * .1f, 1.1f, z + front.z * .1f};
        float swing = .06f * sinf(t * 1.7f);
        V drop = addV(hook, addV((V){0, -.16f, 0}, scaleV(side, swing)));
        V end = addV(drop, addV((V){0, -.34f, 0}, scaleV(side, swing)));
        V mid = scaleV(addV(drop, end), .5f);
        limb(hook, drop, .012f, .012f, 4, 0xb93a3f);
        limb(drop, mid, .012f, .07f, 6, 0xffc23d);
        limb(mid, end, .07f, .006f, 6, 0xffedb0);
    }
}
// Tick was a teapot. She still has the spout, the handle and the lid.
static void ensign(const Game *g, float t) {
    const Bout *b = &g->bout;
    float x = sites[ENSIGN_TICK].x, z = sites[ENSIGN_TICK].z;
    bool out = b->remembers && b->rail;
    if (inView(x, z, .7f)) {
        taper(x, .4f, z, .4f, .43f, .09f, 10, 0x9c6240);
        for (int i = 0; i < 3; ++i) {
            float a = i * 2 * PI / 3 + .4f;
            limb((V){x + .33f * sinf(a), 0, z + .33f * cosf(a)}, (V){x + .2f * sinf(a), .42f, z + .2f * cosf(a)},
                 .05f, .045f, 6, 0x6e4034);
        }
    }
    Enemy e = b->pupil;
    V at = {e.x, 0, e.z};
    if (!out) {
        e = (Enemy){.hp = 1, .yaw = 1.45f};
        at = (V){x, .49f, z};
        float dx = g->p.x - x, dz = g->p.z - z;
        if (dist(dx, dz) < 4)
            e.yaw = atan2f(dx, dz);
    }
    if (!inView(at.x, at.z, .9f))
        return;
    at.y += .035f * fabsf(sinf(t * 2.3f));
    owl(&e, at, t + 1.3f, TICK_SIZE, -1);
    float s = sinf(e.yaw), c = cosf(e.yaw);
#define ON_TICK(a, b, d) ((V){at.x + (a) * c + (d) * s, at.y + (b), at.z - (a) * s + (d) * c})
    taper(at.x, at.y + 1.13f, at.z, .2f, .1f, .09f, 10, 0xb9c4cc);
    taper(at.x, at.y + 1.22f, at.z, .045f, .06f, .07f, 6, 0x6b4a8a);
    limb(ON_TICK(.2f, .4f, -.12f), ON_TICK(.46f, .56f, -.16f), .07f, .05f, 7, 0xb9c4cc);
    limb(ON_TICK(.46f, .56f, -.16f), ON_TICK(.54f, .8f, -.17f), .05f, .038f, 7, 0xd3dde2);
    V ring[] = {ON_TICK(-.2f, .78f, -.13f), ON_TICK(-.46f, .8f, -.16f), ON_TICK(-.52f, .55f, -.16f), ON_TICK(-.24f, .36f, -.13f)};
    for (int i = 0; i < 3; ++i)
        limb(ring[i], ring[i + 1], .034f, .034f, 6, 0x9aa7b0);
    if (out && b->guard) {
        // A saucepan lid. It has a very good handle.
        V hub = ON_TICK(0, .66f, .47f), face = ON_TICK(0, .66f, .53f), knob = ON_TICK(0, .66f, .6f);
        limb(hub, face, .4f, .34f, 12, 0xd98a45);
        limb(face, knob, .06f, .07f, 6, 0xffd58a);
    }
    if (out && b->calledFor && b->called != BY_CUT) {
        const Enemy *w = g->enemy + CAPTAIN;
        float k = 1 - b->calledFor / (float)TICK_MOVE;
        V from = ON_TICK(0, .8f, .3f), to = {w->x, 1.3f, w->z};
        V here = addV(scaleV(from, 1 - k), scaleV(to, k)), step = scaleV(addV(to, scaleV(from, -1)), .16f);
        limb(addV(here, scaleV(step, -1)), here, .02f, b->called == BY_SPARK ? .1f : .035f, 6,
             b->called == BY_SPARK ? 0x86ffff : 0xe7c07a);
    }
#undef ON_TICK
}
void trainingMotion(const Game *g) {
    float t = renderPose(g) * DT;
    for (int s = -1; s <= 1; s += 2) {
        if (g->page == MOVES) {
#if defined(__APPLE__)
            if (dfPracticeBanner(s*3.51f,1.98f,s,t)) continue;
#endif
            banner(s * 3.51f, 0, 1.98f, s, t);
            continue;
        }
        for (int k = -1; k <= 1; k += 2) {
            float x = s * (k < 0 ? 1.51f : 5.64f), z = k < 0 ? -10.41f : 8.914f;
            if (dist(eye.x - x, eye.z - z) > 2.f && inView(x, z, 1.6f))
                banner(x, 0, z, s, t + s);
        }
    }
    if (g->page == MOVES)
        return;
    paradeDrum(g, t);
    if (rivalReady(&g->p) && !g->parade.active) {
        capStand(g, t);
        ensign(g, t);
    }
    float x = sites[HOURGLASS].x, z = sites[HOURGLASS].z;
    if (!inView(x, z, .62f))
        return;
    float dx = g->p.x - eye.x, dz = g->p.z - eye.z, d = dist(dx, dz);
    if (d > 1.f && (x - g->p.x) * dx + (z - g->p.z) * dz < 0 &&
        fabsf((x - eye.x) * dz - (z - eye.z) * dx) < .893f * d)
        return;
    pedestal(x, z);
    Color sand = g->bout.running ? 0x65faff : 0xffcf51;
    taper(x, .817, z, .31, .028, .483, 9, 0x5dacc0);
    taper(x, 1.3, z, .028, .31, .487, 9, 0x74c0ce);
    float pulse = g->bout.running ? .5f + .48f * sinf(t * 3.21f) : .155f;
    taper(x, .817, z, .333, .338f - .26f * pulse, .476f * pulse, 9, sand);
    taper(x, 1.3, z, .029, .325f - .264f * pulse, .482f * (1 - pulse), 9, sand);
    if (g->bout.running)
        for (int i = 0; i < 4; i++)
            taper(x, 1.24f - .391f * fmodf(i * .25f + t * 2, 1), z + .087f, .036, 0, .079, 4,
                  0xffffff);
}
