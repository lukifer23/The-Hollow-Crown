#include "dungeon.h"
#include "joinery.h"
#include "rig.h"

// Practice water, in a copper pot. The flag dips with the rocking of
// the axle. A dark band around the bowl stays visible after a spill.
enum { COPPER_POT = 0xae5434, POT_LIP = 0xffca65, PLUM_WOOD = 0x512f34,
       WATER_BLUE = 0x60d9e1, BOAT_RED = 0xd35043, BIRCH = 0xf2d29a };

static void spokeWheel(float x, float z, float turn, int side) {
    float y = .414f;
    limb((V){x - .052f, y, z}, (V){x + .052f, y, z}, .303f, .303f, 10, PLUM_WOOD);
    x += side * .057f;
    limb((V){x, y, z}, (V){x + side * .039f, y, z}, .242f, .242f, 10, COPPER_POT);
    x += side * .046f;
    for (int j = 0; j < 3; ++j) {
        float a = turn + j * PI / 3;
        float u = .24f * cosf(a), v = .24f * sinf(a);
        limb((V){x, y - u, z - v}, (V){x, y + u, z + v}, .025f, .025f, 4, BIRCH);
    }
    limb((V){x, y, z}, (V){x + side * .047f, y, z}, .073f, .056f, 6, POT_LIP);
}
void supperCart(float x, float z, float turn, float depth) {
    float rock = sinf(turn * 1.5f);
    float rim = 1.066f + .014f * rock;
    contact(DRILL_YARD, x, z, .704f, .827f, 141);
    box3(x, .39f, z, .439f, .14f, .681f, PLUM_WOOD);
    box3(x, .539f, z, .458f, .087f, .693f, 0xd08844);
    for (int i = -1; i <= 1; i += 2) {
        for (int j = -1; j <= 1; j += 2)
            spokeWheel(x + .512f * i, z + j * .351f, turn, i);
        limb((V){x + i * .336f, .602f, z - .374f}, (V){x + i * .336f, .77f, z - .919f},
             .057f, .052f, 5, 0x815333);
        limb((V){x + i * .34f, rim - .14f, z}, (V){x + i * .558f, rim - .084f, z},
             .073f, .049f, 6, PLUM_WOOD);
    }
    taper(x, .621f, z, .267f, .416f, rim - .62f, 12, COPPER_POT);
    taper(x, rim, z, .431f, .413f, .046f, 12, POT_LIP);
    taper(x, rim + .048f, z, .394f, .392f, .008f, 12, PLUM_WOOD);
    if (depth > 0)
        taper(x, rim + .062f, z, .21f + .134f * depth, .178f + .158f * depth,
              .013f + .024f * depth, 12, WATER_BLUE);
    float tip = x + .167f * rock + .1f;
    limb((V){x, rim, z}, (V){tip, rim + .838f, z}, .027f, .018f, 5, PLUM_WOOD);
    tri((V){tip, rim + .82f, z}, (V){tip + .537f, rim + .68f, z + .076f},
        (V){tip - .055f, rim + .507f, z}, BOAT_RED);
    tri((V){tip, rim + .82f, z - .012f}, (V){tip + .171f, rim + .639f, z + .011f},
        (V){tip - .055f, rim + .507f, z - .012f}, POT_LIP);
}

// Carved symbols continue to work at night. No tile relies on hue.
static void signAt(float x, float z, enum CartGround kind) {
    const Color where[] = {0x578779, 0x55937c, 0x803537, 0x83503b, 0x26619b, 0x7e4768, 0x83503b};
    box3(x, .099f, z, 1.149f, .042f, .575f, PLUM_WOOD);
    box3(x, .143f, z, 1.1f, .036f, .534f, where[kind]);
    const float y = .211f;
    switch (kind) {
    case EASY_TRACK:
        for (int i = -1; i <= 1; i += 2)
            box3(x + i * .259f, y, z, .034f, .018f, .412f, BIRCH);
        break;
    case LOW_ROOF:
        box3(x, y, z - .15f, .343f, .044f, .232f, BIRCH);
        box3(x, y + .049f, z - .219f, .093f, .024f, .164f, PLUM_WOOD);
        tri((V){x - .564f, y + .02f, z + .08f}, (V){x, y + .03f, z + .461f},
            (V){x + .564f, y + .02f, z + .08f}, POT_LIP);
        break;
    case ROOF_GAP:
        for (int i = -1; i <= 1; i += 2) {
            box3(x + i * .44f, y, z - .11f, .055f, .029f, .252f, BIRCH);
            limb((V){x + i * .557f, y, z + .1f}, (V){x + i * .189f, y, z + .379f},
                 .05f, .053f, 5, POT_LIP);
        }
        break;
    case BRIAR_TRACK:
        for (int i = -2; i <= 2; ++i)
            tri((V){x + i * .308f - .174f, y, z - .274f},
                (V){x + i * .308f + .176f, y, z - .279f},
                (V){x + i * .308f, y + .174f, z + .329f}, BIRCH);
        break;
    case COLD_FORD:
        for (int j = 0; j < 6; ++j) {
            float u = x - .8f + j * .261f, v = j & 1 ? .17f : -.17f;
            limb((V){u, y, z + v}, (V){u + .26f, y, z - v}, .042f, .042f, 5, WATER_BLUE);
        }
        break;
    case LOOSE_GATE:
        for (int j = -1; j <= 1; ++j)
            box3(x - j * j * .111f, y, z + .211f * j, .65f - j * j * .194f, .02f, .04f, BIRCH);
        break;
    case SPLIT_BOARD:
        for (int i = -1; i <= 1; i += 2)
            limb((V){x - .784f * i, y, z}, (V){x - .147f * i, y, z + .234f * i}, .093f, .079f, 4, BIRCH);
        break;
    }
}
static float smoothRoll(float t) {
    return t * t * (3 - 2 * t);
}
static float trackX(int lane) {
    return (lane - 1) * 2.413f;
}
static void walkModel(const Escort *e) {
    int n = watchTurns(e->leg);
    float start = -3.53f + (5 - n) * .635f;
    for (int row = 0; row < n; ++row) {
        float z = start + (row + 1) * 1.278f;
        for (int j = 0; j < 3; ++j) {
            float x = trackX(j);
            signAt(x, z, shelterLane(e->leg, row, j));
            if (row == e->turn && e->lane == j)
                for (int k = -1; k <= 1; k += 2) {
                    box3(x + 1.107f * k, .191f, z, .036f, .03f, .574f, POT_LIP);
                    box3(x, .191f, z + .537f * k, 1.107f, .022f, .03f, POT_LIP);
                }
        }
    }
    float roll = e->moving ? smoothRoll(1 - e->moving / 36.f) : 0;
    float x = trackX(e->from) + (trackX(e->lane) - trackX(e->from)) * roll;
    float z = start + 1.278f * (e->turn + roll);
    supperCart(x, z, 4.22f * (e->turn + roll), 1 - e->hurts / 3.f);
}
static float postX(int lane) {
    return (lane - 1) * 1.961f;
}
static void postRibbon(float x, float z, bool selected, bool light) {
    Color edge = selected ? POT_LIP : light ? WATER_BLUE : 0xaa7960;
    dais(x, .099f, z, .773f, .071f, 16, edge);
    if (selected || light)
        tri((V){x - .303f, .141f, z - .578f}, (V){x + .303f, .141f, z - .578f},
            (V){x, .141f, z - .209f}, edge);
}
static float phaseTime(const Escort *e) {
    return e->length > 0 ? clamp((float)e->age / e->length, 0, 1) : 0;
}

// Move the cart and the eye on one rail. Neither a long guard
// window nor a late recovery moves the boots behind the controls.
float cartPosition(const Escort *e) {
    float path = (e->turn + (e->phase + phaseTime(e)) / 6) / watchTurns(e->leg);
    return -1.659f + clamp(path, 0, 1) * 3.69f;
}
static void guardModel(const Game *g) {
    const Escort *e = &g->escort;
    int n = watchTurns(e->leg);
    float f = phaseTime(e);
    float z = cartPosition(e);
    // Park the tip after the last turn. There is no fourth (or sixth) post.
    int k = e->turn < n ? e->turn : n - 1;
    int first = heavySide(e->leg, k), last = sweepSide(e->leg, k);
    int other = e->leg ? 3 - first - last : last;
    float u = postX(e->side), down = 0;
    if (e->phase == APPROACH_CART && k) {
        float was = postX(sweepSide(e->leg, k - 1));
        u = was + (u - was) * smoothRoll(clamp(f * 2.4f, 0, 1));
    } else if (e->phase == LOWER_OAR)
        down = f * f;
    else if (e->phase == FALSE_STEP) {
        u = postX(first) + (postX(other) - postX(first)) * smoothRoll(f);
        down = 1 - .78f * sinf(f * PI * .79f);
    } else if (e->phase == SWEEP_STEP) {
        u = postX(other) + (postX(last) - postX(other)) * smoothRoll(f);
        down = .52f + .48f * f;
    } else if (e->phase == REPLY_STEP)
        down = (1 - f) * (1 - f);
    float playerZ = z - 1.547f;
    for (int i = 0; i < 3; ++i)
        postRibbon(postX(i), playerZ, e->side == i, e->phase == FALSE_STEP && showSweep(g) && i == last);
    float a = postX(e->lane);
    if (e->moving) {
        int stride = e->trick == EXPLORING + 1 ? 4 : cartStride(&g->p);
        float t = smoothRoll(clamp(1 - (float)e->moving / stride, 0, 1));
        a = postX(e->from) + (a - postX(e->from)) * t;
    }
    supperCart(0, z, (z + 1.659f) / .303f, 1 - e->hurts / 3.f);
    // The practice oar hangs from a traveling yoke. A padded head
    // swings and the copper bands follow the same axis as the handle.
    float bob = .043f * sinf(z * 8.02f);
    V axle = {u, 2.89f + bob, z + 1.35f};
    // A fixed length shaft swings about the axle. Its low end meets
    // the raised guard just ahead of the person on the lit post.
    float arc = -.123f + .697f * down;
    V tip = {u, axle.y - 2.866f * sinf(arc), axle.z - 2.866f * cosf(arc)};
    limb((V){-3.544f, axle.y, axle.z}, (V){3.544f, axle.y, axle.z}, .069f, .069f, 6, PLUM_WOOD);
    for (int i = -1; i <= 1; i += 2)
        limb((V){3.54f * i, .102f, axle.z}, (V){3.54f * i, axle.y, axle.z}, .063f, .063f, 6, BIRCH);
    limb(axle, tip, .116f, .071f, 7, BIRCH);
    ball(axle, .221f, POT_LIP);
    Color c = e->frosted ? WATER_BLUE : e->phase == FALSE_STEP ? BOAT_RED :
                e->phase == REPLY_STEP ? POT_LIP : 0xc94a30;
    limb((V){tip.x - .44f, tip.y, tip.z}, (V){tip.x + .44f, tip.y, tip.z}, .219f, .211f, 8, c);
    for (int i = -1; i <= 1; i += 2)
        limb((V){tip.x + .291f * i, tip.y, tip.z}, (V){tip.x + .347f * i, tip.y, tip.z},
             .23f, .23f, 8, 0xffeca9);
    escortPerson(g, (V){a, .101f, playerZ}, atan2f((u - a) * .23f, 1));
}
static void changeOfWatch(const Game *g) {
    const Escort *e = &g->escort;
    const CartRelief *r = &e->relief;
    int partner = reliefSide(g);
    float f = r->reach / (float)RELIEF_TICKS;
    float weight = smoothRoll(f), lift = sinf(f * PI);
    float cart = r->slipped ? -.18f * partner * lift : partner * (e->armed ? .11f : .53f) * weight;
    float z = e->armed ? -.15f * lift : .43f * weight;
    // The incoming warden waits beyond the handles. Even the sheltered
    // transfer leaves the driver's tracks clear when control returns.
    V feet = {partner * 1.842f, .102f, .975f};
    ++stats.actors;
    contact(DRILL_YARD, feet.x, feet.z, .46f, .38f, 155);
    int warden = reliefWarden(&g->p);
    villager(g, warden, feet, -2.08f * partner, 3.2f);
    // Dot puts the lantern on the boards. Keep the old day watch's
    // little brass flag on the same side as the person taking over.
    float stem = partner * 2.61f;
    box3(stem, .274f, .71f, .164f, .183f, .164f, PLUM_WOOD);
    if (warden == DOT) {
        taper(stem, .455f, .71f, .155f, .138f, .287f, 6, 0xffdf75);
        taper(stem, .742f, .71f, .212f, .055f, .124f, 6, COPPER_POT);
        lampPool(DRILL_YARD, stem, .71f, 1.26f, 145);
    } else {
        limb((V){stem,.439f,.71f}, (V){stem,1.124f,.71f}, .031f, .027f, 5, BIRCH);
        tri((V){stem,1.104f,.71f}, (V){stem + .416f * partner,.923f,.789f},
            (V){stem,.776f,.71f}, POT_LIP);
    }
    float reach = r->step / (float)HANDLE_REACH;
    for (int side = -1; side <= 1; side += 2)
        postRibbon(1.34f * side, -.994f, side == r->side, side == partner);
    float x = 1.34f * reach;
    escortPerson(g, (V){x, .101f, -1.011f}, (e->armed ? .48f : -.977f) * reach);
    float filled = (3 - e->hurts) + (r->slipped ? 1 : r->refilled ? -1 : 0) * (1 - weight);
    supperCart(cart, z, z / .303f, filled / 3.f);
}
void escortScene(const Game *g) {
    if (g->escort.relief.time)
        changeOfWatch(g);
    else if (g->escort.armed)
        guardModel(g);
    else
        walkModel(&g->escort);
}
