#include "rig.h"

enum JointID {
    WAIST,
    RIBS,
    NECK,
    THIGH_L,
    THIGH_R,
    SHIN_L,
    SHIN_R,
    ARM_L,
    ARM_R,
    ELBOW_L,
    ELBOW_R,
    BOOT_L,
    BOOT_R,
    CAPE
};
enum Material {
    WOOL,
    DEEP,
    TRIM,
    COLLAR,
    LEATHER,
    POUCH,
    BRASS,
    MAIL_PLATE,
    SKIN,
    BLUSH,
    LIP,
    HAIR,
    HAIRLIGHT,
    BROW,
    TROUSERS,
    EYES,
    IRIS,
    IVORY,
    INK,
    GEM,
    DYES
};
#include "people.h"

const Color coats[3] = {0xba3848, 0x11848b, 0x804dac};
static const Model *const costumes[] = {&dress0,  &dress1,  &dress2, &dress3, &dress4,
                                        &dress5,  &dress6,  &dress7, &dress8, &dress9,
                                        &dress10, &dress11, &dress12};
_Static_assert(COUNT(costumes) == RESIDENTS, "a costume for each resident");

typedef struct {
    float height, breadth;
    Color hair, skin, scarf;
} Look;
static const Look residents[] = {
    {1.01f, 1.04f, 0xdcd4ba, 0xe9a675, 0xf4aa38},   {1.035f, 1.11f, 0x512f38, 0xb76b49, 0xfa9f41},
    {.965f, 1.13f, 0x844629, 0xf4af7d, 0x843837},   {.95f, 1.04f, 0x332943, 0x985439, 0x90e2c3},
    {.96f, .98f, 0x864d35, 0xe49863, 0xe7be61},     {.83f, .94f, 0xc85e28, 0xf7b980, 0xfece6d},
    {1.06f, .96f, 0xa9a3ad, 0x994f36, 0xd19f57},    {1.055f, 1.07f, 0x593e32, 0xba6a46, 0xc64434},
    {1, .94f, 0x583034, 0xf3b787, 0xffd374},        {1.09f, .96f, 0x35293a, 0xb77d62, 0x84e6e7},
    {1.014f, 1.041f, 0x45303c, 0x9e553a, 0xcc3c3b}, {1.06f, 1.092f, 0xf5b150, 0xc67d48, 0x9ae3de},
    {.913f, 1.019f, 0x98c9cf, 0x774639, 0xfee474},
};
_Static_assert(COUNT(residents) == RESIDENTS, "a look for every resident");
const Color hairDyes[] = {0x68313a, 0x302638, 0xc86129, 0xf1bd63, 0xc5cdda};
const Color complexions[] = {0xf5b07c, 0xa85838, 0x743f30, 0xd78359, 0xffcfac};

static void dyes(Rig *r, const Look *a, Color coat) {
    Color colors[] = {coat,
                      shade(coat, .58f),
                      0xffcc62,
                      a->scarf,
                      0x4a2c32,
                      0x9e5733,
                      0xe79b38,
                      0x819cb3,
                      a->skin,
                      shade(a->skin, .81f),
                      0x893e3a,
                      a->hair,
                      shade(a->hair, 1.29f),
                      shade(a->hair, .61f),
                      0x35314b,
                      0x261e35,
                      0x397d78,
                      0xffeecc,
                      0x241e36,
                      0x7efcde};
    _Static_assert(COUNT(colors) == DYES, "palette length");
    paintRig(r, colors, DYES);
}

typedef struct {
    float stride, phase, lift, roll, lean, turn, look, breath;
    float attack;
    int weapon;
    bool guard, seated;
} Pose;

static void skeleton(Rig *r, const Look *a, V feet, float angle, Pose p) {
    Joint *j = r->pose;
    float b = sinf(p.phase) * p.stride;
    float crouch = clamp(-p.lift / .195f, 0, 1);
    float drop = p.lift - .072f * b * b * (1 - crouch);
    feet.y += drop;
    rootJoint(j + WAIST, feet, angle, a->height);
    j[WAIST].x = scaleV(j[WAIST].x, a->breadth);
    rotateJoint(j + RIBS, j + WAIST, (V){0, .85, 0}, p.lean + .019f * p.breath, p.turn - .102f * b,
                p.roll + .034f * b);
    rotateJoint(j + NECK, j + RIBS, (V){0, 1.39, 0}, -.48f * p.lean - .027f * p.breath,
                p.look - .58f * p.turn + .084f * b, -p.roll * .45f);
    rotateJoint(j + CAPE, j + RIBS, (V){0, 1.32, -.17},
                (p.seated ? .691f : .032f) + .105f * p.stride + fabsf(b) * .136f, 0, .05f * b);

    for (int k = 0; k < 2; k++) {
        int sign = k ? 1 : -1;
        float v = b * sign;
        float hip = 0, shin = 0, ankle = 0;
        if (p.stride > 0 || crouch > 0) {
            // The foot travels backwards while planted. A two-link solve
            // holds the sole level, including on the low step of a dodge.
            float swing = fmaxf(0, cosf(p.phase) * sign) * p.stride;
            float forward = .30f * v * (1 - crouch) + .11f * sign * crouch;
            float down = .632f + drop - .169f * swing * (1 - crouch);
            float d = clamp(dist(forward, down), .143f, .643f);
            float angle = atan2f(forward, down);
            const float a = .3898f, b = .2543f;
            hip = .0642f - angle - acosf(clamp((a * a + d * d - b * b) / (2 * a * d), -1, 1));
            float lower =
                acosf(clamp((b * b + d * d - a * a) / (2 * b * d), -1, 1)) - angle - .0985f;
            shin = lower - hip;
            ankle = .24f * swing - lower;
        }
        float high = .43f * v + .05f - .45f * crouch, low = -.095f - .15f * fabsf(v),
              out = .11f * sign, yaw = 0;
        if (p.weapon == BOW && p.attack > 0) {
            high = -1.32f;
            yaw = sign * -.38f;
            out = .05f * sign;
            low = k ? -1.02f * p.attack : -.08f;
        } else if (k && p.attack > 0) {
            high = -1.7f * p.attack;
            yaw = p.weapon == SWORD ? -.86f * p.attack : -.19f * p.attack;
            low -= .23f * p.attack;
            out += .39f * p.attack;
        }
        if (!k && p.guard) {
            high = -.75f;
            low = -.65f;
            yaw = .34f;
        }
        if (p.seated) {
            hip = -.936f;
            shin = 1.279f;
            ankle = -.213f;
            high = -.441f;
            low = -.742f;
            yaw = -.248f * sign;
        }
        rotateJoint(j + THIGH_L + k, j + WAIST, (V){sign * .128f, .737f, 0}, hip, 0,
                    p.seated ? .793f * sign : 0);
        rotateJoint(j + SHIN_L + k, j + THIGH_L + k, (V){sign * .128f, .348f, .025f}, shin, 0,
                    p.seated ? -.316f * sign : 0);
        rotateJoint(j + BOOT_L + k, j + SHIN_L + k, (V){sign * .128f, .095f, 0}, ankle, 0, 0);
        rotateJoint(j + ARM_L + k, j + RIBS, (V){sign * .303f, 1.216f, 0}, high, yaw, out);
        rotateJoint(j + ELBOW_L + k, j + ARM_L + k, (V){sign * .302f, .97f, .018f}, low, 0, 0);
    }
}

static void body(const Rig *r, bool far, bool hair) {
    drawModel(r, far ? &townDistant : &townNear);
    drawModel(r, far ? &farFace : &portrait);
    if (hair)
        drawModel(r, far ? &farHair : &haircut);
}

void villager(const Game *g, int id, V feet, float angle, float distance) {
    if (distance > 33)
        return;
    int index = actorIndex(id);
    const Look *a = residents + index;
    Rig r;
    dyes(&r, a, sites[id].color);
    float t = g->poseTime * DT + id * 3.75f;
    Pose p = {.breath = sinf(t * 2.1f), .look = .112f * sinf(t), .turn = .055f * sinf(t * .43f)};
    if (g->page == TALK && g->dialog == id)
        p.lean = -.076f;
    skeleton(&r, a, feet, angle, p);
    body(&r, distance > 13.5f, id != STRANGER && id != GUARD && id != INNKEEPER && id != TRADER);
    drawModel(&r, costumes[index]);
}

static void gearInHand(const Rig *r, Pose p, bool sharp) {
    const Joint *j = r->pose + ELBOW_R;
    V hand = transform(j, (V){.302, .696, .16});
    Joint h;
    rotateJoint(&h, r->pose + WAIST, (V){0, 0, 0}, .42f + .92f * p.lift - .95f * p.attack,
                .44f - .95f * p.attack, -.07f);
    h.pos = hand;
#define LOCAL(x, y, z) transform(&h, (V){x, y, z})
    if (p.weapon == SWORD) {
        Color metal = sharp ? 0x9bedfd : 0xc7d8df;
        limb(LOCAL(0, 0, -.22), LOCAL(0, 0, .18), .032, .035, 5, 0x663935);
        limb(LOCAL(0, 0, -.24), LOCAL(0, 0, -.16), .056, .043, 6, 0xf0ae44);
        limb(LOCAL(-.19, 0, .146), LOCAL(.19, 0, .146), .043, .043, 6, 0xf9b93c);
        V a = LOCAL(-.071, 0, .16), b = LOCAL(.071, 0, .16), v = LOCAL(0, .032, .16),
          w = LOCAL(0, -.032, .16);
        V tip = LOCAL(0, 0, 1.19);
        tri(a, v, tip, metal);
        tri(v, b, tip, 0xfffde0);
        tri(b, w, tip, metal);
        tri(w, a, tip, 0x7aaabd);
        if (sharp)
            limb(LOCAL(0, .035, .18), LOCAL(0, .014, .928), .018, .007, 4, 0xffffff);
    } else if (p.weapon == STAFF) {
        rotateJoint(&h, r->pose + RIBS, (V){0}, p.attack * .9f, 0, -.15f);
        h.pos = hand;
        limb(LOCAL(0, -.64, 0), LOCAL(0, .851, 0), .031, .047, 6, 0x823d2a);
        for (int k = -1; k <= 1; k += 2)
            limb(LOCAL(0, .77, 0), LOCAL(.148 * k, 1.074, 0), .053, .015, 5, 0xfbae43);
        limb(LOCAL(0, .87, 0), LOCAL(0, 1.073, 0), .01, .106, 6, 0x1cb8ce);
        limb(LOCAL(0, 1.073, 0), LOCAL(0, 1.254, 0), .106, 0, 6, 0xadffff);
    } else if (p.weapon == BOW) {
        rotateJoint(&h, r->pose + RIBS, (V){0}, 0, 0, -.29f);
        if (p.attack)
            hand = transform(r->pose + ELBOW_L, (V){-.302, .696, .16});
        h.pos = hand;
        for (int k = -1; k <= 1; k += 2) {
            V a = LOCAL(0, k * .44, .09), b = LOCAL(0, k * .719, -.19);
            limb(hand, a, .043, .033, 5, 0xa35533);
            limb(a, b, .036, .014, 5, 0xe89449);
            limb(b, LOCAL(0, 0, -.19 - .39 * p.attack), .007, .007, 3, 0xffefc9);
        }
    }
    if (p.guard) {
        h = r->pose[RIBS];
        h.pos = transform(r->pose + ELBOW_L, (V){-.302, .696, .16});
        limb(LOCAL(0, 0, 0), LOCAL(0, 0, .13), .471, .453, 10, 0xf5b947);
        limb(LOCAL(0, 0, .13), LOCAL(0, 0, .196), .396, .365, 10, 0x254f73);
        limb(LOCAL(0, 0, .19), LOCAL(0, 0, .288), .17, .094, 8, 0xefad32);
    }
#undef LOCAL
}

void traveler(const Game *g, V feet, float angle) {
    Rig r;
    const Look playerLook = {1, 1, hairDyes[g->p.hair], complexions[g->p.skin], 0xffbb4b};
    dyes(&r, &playerLook, coats[g->p.coat]);
    float swing = g->attack ? sinf(g->attack * PI / 16) : 0;
    Pose p = {.stride = g->stride,
              .phase = g->walk,
              .breath = sinf(g->poseTime * .039f),
              .turn = -.44f * swing,
              .lean = .127f * g->stride,
              .guard = g->shield,
              .attack = swing,
              .weapon = g->attack ? g->attackId : g->p.weapon};
    if (g->p.riding && g->page != TITLE && g->page != CREATE && g->page != DRESSING) {
        float speed = fminf(1, g->stride);
        p = (Pose){.seated = true,
                   .breath = p.breath,
                   .lean = .085f + .241f * speed,
                   .lift = .874f + hartLift(g->tick * DT, g->walk, speed)};
    } else if (g->dodge) {
        float crouch = sinf(g->dodge * PI / 16);
        p.lean += .57f * crouch;
        p.lift = -.195f * crouch;
        p.roll = .31f * crouch;
    } else if (g->y > 0) {
        p.stride = .8f;
        p.phase = 1.33f;
        p.lean = -.11f;
    }
    if (g->page == CREATE || g->page == DRESSING) {
        p.weapon = 0;
        p.look = .064f;
        p.stride = p.lean = p.lift = 0;
    }
    skeleton(&r, &playerLook, feet, angle, p);
    body(&r, false, g->p.style != 2);
    drawModel(&r, &sunMantle);
    if (g->p.style == 0)
        drawModel(&r, &ponytail);
    if (g->p.style == 2)
        drawModel(&r, &hillHood);
    if (p.seated) {
        for (int i = 0; i < 2; i++) {
            float j = i ? 1 : -1;
            V palm = transform(r.pose + ELBOW_L + i, (V){.302f * j, .696f, .16f});
            V rein = transform(r.pose + WAIST, (V){.21f * j, .61f, .68f});
            limb(palm, rein, .016f, .022f, 4, 0x58303b);
        }
    }
    gearInHand(&r, p, g->p.flags & FORGED);
}
