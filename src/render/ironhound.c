#include "ashcroft.h"

// A long-backed turnspit, the shape of a brass firedog. The split ears
// are cut from a red post box. You can see the three clasps from above.
enum { DOG_WAX = 0xa4262b, DOG_BLUE = 0x1a3646, DOG_JADE = 0x398586, HOT_WAX = 0xff5e28 };
static V bank(float x, float y, float z) {
    return (V){4.45f + x, .091f + y, 2.84f + z};
}
static void shadeUnder(V at, float x, float z) {
    for (int j = 0; j < 12; j++) {
        float a = j * PI / 6, b = a + PI / 6;
        tri(at, add(at, (V){x * sinf(a), 0, z * cosf(a)}, 1),
            add(at, (V){x * sinf(b), 0, z * cosf(b)}, 1), 0x382635);
    }
}

static void paw(const Frame *body, int side, int end, float d, float pace, float sit, float rise) {
    bool fore = end > 0;
    float swing = sinf(d + PI * (side != end)), lift = pace * clamp(swing, 0, 1);
    float reach = pace * .277f * cosf(d + PI * (side != end));
    float leg = fore ? .321f : .281f;
    float up = fore ? rise : 0;
    V root = {side * leg, .719f - .407f * sit + .12f * lift + up * .26f, end * .543f};
    V toe = {side * (leg + .037f), .086f + lift * .318f + up * .456f,
             end * .537f + reach + .06f + sit * (fore ? .414f : .157f)};
    V bend = between3(root, toe, .464f);
    bend.z += fore ? -.182f : .191f;
    V hock = between3(bend, toe, .543f);
    hock.z -= fore ? .023f : .178f;
    rod(body, root, bend, .157f, .106f, 7, fore ? RUSK : DOG_JADE);
    rod(body, bend, hock, .095f, .078f, 6, DOG_BLUE);
    rod(body, hock, toe, .075f, .086f, 6, BRASSY);
    // The pivot sits outside the hinge even when the leg folds flat.
    rod(body, bend, add(bend, (V){side * .137f, 0, 0}, 1), .119f, .086f, 7, WARM_COPPER);
    bead(body, add(toe, (V){0, 0, .066f}, 1), (V){.143f, .095f, .188f}, 6, DOG_BLUE);
}

static void forgedHead(const Frame *body, float h, float nod, float ears, float t, bool awake) {
    V neck = {0, h + .097f, .391f};
    V cheek = {0, h + .265f + .29f * nod, .827f};
    rod(body, neck, cheek, .33f, .293f, 8, DOG_WAX);
    Frame f = joint(body, cheek, .063f * sinf(t * .64f), nod, .042f * cosf(t));
    bead(&f, (V){0}, (V){.376f, .365f, .379f}, 9, WARM_COPPER);
    rod(&f, (V){0, -.081f, .191f}, (V){0, -.109f, .642f}, .257f, .154f, 8, 0xf1b95e);
    bead(&f, (V){0, -.061f, .637f}, (V){.174f, .119f, .128f}, 7, DOG_BLUE);
    for (int i = -1; i <= 1; i += 2) {
        V ear = {i * .218f, .194f, -.133f};
        V tip = {i * (.325f + .12f * ears), .605f - ears * .455f, -.267f - ears * .331f};
        V middle = between3(ear, tip, .478f);
        rod(&f, ear, middle, .107f, .146f, 5, DOG_WAX);
        rod(&f, middle, tip, .139f, .026f, 5, DOG_WAX);
        rod(&f, add(middle, (V){0, .015f, .104f}, 1), tip, .076f, .009f, 4, BRASSY);
        V eyelet = {i * .227f, .042f, .289f};
        if (awake) {
            bead(&f, eyelet, (V){.106f, .104f, .065f}, 6, DOG_BLUE);
            bead(&f, add(eyelet, (V){0, .006f, .049f}, 1), (V){.061f, .044f, .034f}, 6, ASH_FIRE);
        } else {
            rod(&f, (V){i * .138f, .064f, .354f}, eyelet, .018f, .026f, 5, DOG_BLUE);
            rod(&f, eyelet, (V){i * .311f, .072f, .222f}, .026f, .014f, 5, DOG_BLUE);
        }
        rod(&f, (V){i * .137f, .149f, .332f}, (V){i * .308f, .184f, .217f}, .036f, .048f, 5,
            DARK_FLUE);
        rod(&f, (V){i * .096f, -.207f, .577f}, (V){i * .074f, -.318f, .524f}, .056f, .012f, 5,
            CHALK_ASH);
    }
}

static void badge(const Frame *f, float h, int count, bool ready, bool cold, bool practice) {
    rod(f, (V){0, h, .057f}, (V){0, h, .358f}, .381f, .423f, 10, practice ? BANK_TEAL : DOG_WAX);
    for (int j = -1; j <= 1; j += 2)
        rod(f, (V){j * .315f, h + .17f, .197f}, (V){j * .385f, h - .064f, .257f}, .092f, .101f, 6,
            BRASSY);
    for (int j = 0; j < count; j++) {
        float x = (j - 1) * .228f;
        V root = {x, h + .306f - .041f * (j != 1), .202f};
        float lift = ready ? .229f : .107f;
        V clasp = add(root, (V){0, lift, 0}, 1);
        rod(f, root, clasp, .058f, .044f, 6, DARK_FLUE);
        rod(f, clasp, add(clasp, (V){0, .117f, 0}, 1), .099f, .095f, 6,
            ready      ? 0xfffce5
            : practice ? 0xecd1af
            : cold     ? 0x8be6ff
                       : ASH_FIRE);
    }
}
static void dog(const Frame *f, int count, float gait, float pace, float t, float stay, float head,
                float ears, float rise, float whip, bool open, bool cool, bool practice) {
    float h = .74f - .426f * stay + .068f * pace * fabsf(sinf(gait)) + .022f * sinf(3.28f * t) +
              .249f * rise;
    Color colour = cool ? 0x5c9eb2 : 0xc57a38;
    V haunch = {0, h - .07f - .201f * rise, -.532f};
    V breast = {0, h, .421f};
    bead(f, haunch, (V){.32f, .326f, .394f}, 8, DOG_JADE);
    rod(f, haunch, breast, .264f, .359f, 9, DOG_BLUE);
    for (int i = 0; i < 3; i++) {
        V base = between3(haunch, breast, .099f + i * .161f);
        rod(f, base, add(base, (V){0, .017f, .112f}, 1), .306f + .017f * i, .312f + .017f * i, 8,
            colour);
    }
    bead(f, breast, (V){.42f, .438f, .371f}, 9, colour);
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            paw(f, i, j, gait, pace, stay, rise);
    V tail = {0, haunch.y + .124f, -.79f};
    for (int i = 0; i < 6; i++) {
        float a = whip * (1 - .114f * i) + .276f * sinf(4.24f * t - i * .632f);
        float curl = (.166f + .376f * i) * (1 - .47f * stay);
        V tip = add(tail, (V){sinf(a), sinf(curl), -cosf(curl) * cosf(a)}, .192f);
        rod(f, tail, tip, .093f - .007f * i, .089f - .007f * i, 6, i % 2 ? WARM_COPPER : DOG_BLUE);
        tail = tip;
    }
    bead(f, tail, (V){.112f, .118f, .093f}, 6, ASH_FIRE);
    forgedHead(f, h, head, ears, t, stay < .91f);
    if (count)
        badge(f, h, count, open, cool, practice);
}

// Telegraph the actual collision line and the radius of a tail sweep.
// The forks turn when his head turns. They stay on the road until his
// forefeet reach the wax, even if the traveler crosses them.
static void forked(const Game *g) {
    const Turnspit *u = &g->bake.dog;
    float x = u->targetX, z = u->targetZ;
    V wax = bank(x, .029f, z);
    if (u->state == HOUND_LOCK || u->state == HOUND_RUN) {
        Color c = u->frost                                              ? 0xa6edff
                  : u->state == HOUND_LOCK && turnWarn(g) - u->age > 31 ? ASH_FIRE
                                                                        : 0xfffbe4;
        V start = bank(u->dogX, .031f, u->dogZ);
        float gap = dist(u->dogX - x, u->dogZ - z);
        V slope = {sinf(u->face), 0, cosf(u->face)};
        V side = {slope.z, 0, -slope.x};
        for (float k = .41f; k < gap - .244f; k += .669f) {
            V peak = add(start, slope, k + .172f);
            for (int j = -1; j <= 1; j += 2) {
                V edge = add(add(start, slope, k), side, .236f * j);
                quad(edge, peak, add(peak, slope, -.102f), add(edge, slope, -.102f), c);
            }
        }
        box3(wax.x, .097f, wax.z, .489f, .287f, .304f, DOG_BLUE);
        box3(wax.x, .366f, wax.z, .528f, .132f, .338f, WARM_COPPER);
        box3(wax.x, .502f, wax.z, .082f, .036f, .341f, CHALK_ASH);
        taper(wax.x, .519f, wax.z, .191f, .178f, .067f, 7, DOG_WAX);
        for (int j = -1; j <= 1; j += 2)
            box3(wax.x + j * .626f, .121f, wax.z, .059f, .066f, .518f, c);
        if (u->vine)
            for (int j = -3; j <= 3; j++) {
                V base = bank(x + .39f * j, .039f, z + .68f);
                V tip =
                    add(base,
                        (V){.19f * sinf(2 * j + .1f * u->clock), .648f + .181f * (j % 2), .48f}, 1);
                linkBeam(base, tip, .129f, .035f, 5, 0x59bb54);
                limb(tip, add(tip, (V){.13f, .257f, -.08f}, 1), .121f, .008f, 5, 0xa8eb66);
            }
    }
    bool nearEnd =
        (u->state == HOUND_BREATHE || u->state == HOUND_OPEN) && turnRest(g) - u->age <= 35;
    if (nearEnd || u->state == HOUND_ARC) {
        float r = u->round == 2 ? 3.54f : 2.81f;
        float motion = u->state == HOUND_ARC ? u->age * .217f : .002f * u->age;
        for (int j = 0; j < 30; j++) {
            float a = motion + PI * j / 15, b = a + (nearEnd ? .141f : .202f);
            V base = bank(u->dogX, .064f, u->dogZ);
            V left = {sinf(a), 0, cosf(a)}, right = {sinf(b), 0, cosf(b)};
            if (fabsf(u->dogZ + r * left.z) > 4.461f || fabsf(u->dogX + r * left.x) > 6.13f ||
                fabsf(u->dogZ + r * right.z) > 4.461f || fabsf(u->dogX + r * right.x) > 6.13f)
                continue;
            quad(add(base, left, r), add(base, right, r), add(base, right, r - .129f),
                 add(base, left, r - .129f), nearEnd ? ASH_FIRE : CHALK_ASH);
            if (j % 3 == 0)
                tri(add(base, left, r - .173f), add(base, right, r - .173f),
                    add(base, left, r - .429f), HOT_WAX);
        }
    }
}

void ironHound(const Game *g) {
    int page = g->page == ASH_PAGE ? g->bake.mode : ASH_LOOK;
    if (page != ASH_RUN && page != ASH_HOLD && page != ASH_LOST) {
        bool settled = g->p.ashbank & MAIL_THROUGH;
        float t = g->poseTime * DT;
        bool laying =
            settled && (g->p.ashbank & COURAGE_COVER) && page != ASH_LESSON && page != ASH_RETURN;
        V pos = bank(0, .009f, settled ? -1.031f : 0);
        float turn = PI + .232f * sinf(t * 1.012f);
        if (!inView(pos.x, pos.z, 2.614f))
            return;
        Frame f = stood(pos, turn, 1.18f);
        shadeUnder(pos, .782f, 1.488f);
        dog(&f, settled ? 0 : 3, 0, 0, t, laying ? .964f : 0,
            laying    ? -.295f
            : settled ? .17f
                      : -.096f,
            laying ? .79f : .268f + .101f * cosf(t), 0,
            laying    ? .087f * sinf(t * 1.41f)
            : settled ? .686f * sinf(t * 4.2f)
                      : .093f,
            false, false, false);
        if (settled && !laying && (g->p.ashbank & COURAGE_ROAD)) {
            V a = to(&f, (V){0, .617f, 1.353f});
            limb(a, add(a, (V){0, .309f, 0}, 1), .038f, .036f, 5, DARK_FLUE);
            box3(a.x, a.y - .336f, a.z, .351f, .364f, .109f, RUSK);
            box3(a.x, a.y - .127f, a.z, .37f, .122f, .123f, BRASSY);
        }
        return;
    }
    const Turnspit *u = &g->bake.dog;
    forked(g);
    float clock = u->clock * DT;
    bool lock = u->state == HOUND_LOCK, run = u->state == HOUND_RUN, walk = u->state == HOUND_WALK;
    bool tired = u->state == HOUND_BREATHE || u->state == HOUND_OPEN;
    float rise = lock && u->round == 1 ? clamp(1 - fabsf(u->age - 27.f) / 22, 0, 1) : 0;
    float low = lock ? clamp(1 - (turnWarn(g) - u->age) / 38.f, 0, 1) : run;
    float arc = u->state == HOUND_ARC ? u->age / 22.f : 0;
    float head = rise * .394f - low * (u->round == 2 ? .626f : .404f) + (tired ? .407f : 0);
    V pos = bank(u->dogX, .014f, u->dogZ);
    shadeUnder(pos, .873f, .96f);
    Frame f = stood(pos, u->face + arc * PI * 2, .98f);
    bool ready = turnBare(g);
    dog(&f, u->nails, u->trail * 3.871f, walk || run ? 1 : 0, clock, 0, head, low * .871f, rise,
        arc > .01f ? 1.35f
        : tired    ? .587f
                   : 0,
        ready, u->frost > 0, g->p.ashbank & MAIL_THROUGH);
    if (ready || u->glow) {
        // The cut-out diamond sits over the clasp, not over the nose.
        V top = to(&f, (V){0, 1.689f, .144f});
        float r = .343f + .034f * sinf(5 * clock);
        for (int i = 0; i < 4; i++) {
            float a = i * PI * .5f, b = a + PI * .5f;
            limb(add(top, (V){sinf(a), 0, cosf(a)}, r), add(top, (V){sinf(b), 0, cosf(b)}, r),
                 .051f, .05f, 5, ready ? PALE_CINDER : ASH_FIRE);
        }
    }
    if (u->spark)
        for (int i = 0; i < 7; i++) {
            float a = i * PI * 2 / 7;
            float s = 1 - u->spark / 26.f;
            V k = {sinf(a), .311f, cosf(a)};
            V centre = bank(u->dogX, 1.26f, u->dogZ);
            linkBeam(add(centre, k, .641f + .65f * s), add(centre, k, .77f + .83f * s), .054f,
                     .016f, 5, ASH_FIRE);
        }
}

void ashWalk(const Game *g) {
    const Turnspit *u = &g->bake.dog;
    V foot = bank(u->x, .012f, u->z);
    shadeUnder(foot, .493f, .426f);
    float face = atan2f(u->dogX - u->x, u->dogZ - u->z);
    traveler(g, foot, face);
    if (u->guard || u->dodge || u->flash) {
        Color stripe = u->flash                    ? HOT_WAX
                       : u->dodge                  ? PALE_CINDER
                       : u->guard <= woodWindow(g) ? 0x9dfbdc
                                                   : 0x8ea9b8;
        for (int j = -4; j < 4; j++) {
            float a = face + j * .286f, b = a + .281f;
            V left = {sinf(a), 0, cosf(a)}, right = {sinf(b), 0, cosf(b)};
            V centre = add(foot, (V){0, .229f, 0}, 1);
            quad(add(centre, left, .663f), add(centre, right, .663f), add(centre, right, .814f),
                 add(centre, left, .814f), stripe);
        }
    }
    if (u->bolt) {
        float progress = 1 - u->bolt / 12.f;
        V a = add(foot, (V){0, 1.01f, 0}, 1), b = bank(u->dogX, 1.085f, u->dogZ);
        limb(between3(a, b, progress), between3(a, b, progress + .136f), .031f, .047f, 5,
             PALE_CINDER);
    }
    if (u->cast) {
        V a = add(foot, (V){0, 1.217f, 0}, 1), b = bank(u->dogX, 1.151f, u->dogZ);
        Color c = u->school == ICE_HAND ? 0xa4e9ff : u->school == GREEN_HAND ? 0xbcee70 : ASH_FIRE;
        for (int i = 0; i < 4; i++) {
            float v = clamp(1 - (u->cast + i) / 19.f, 0, 1);
            ball(between3(a, b, v), .129f - .021f * i, c);
        }
    }
}
