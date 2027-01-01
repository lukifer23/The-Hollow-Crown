#include "fieldcraft.h"
#include "fieldmagic.h"
#include "dungeon.h"
#include "joinery.h"
#include "rig.h"
#include "pelt.h"
#include "visibility.h"

static const Guest gardener = {2, 2, 5, 1, 3, MOSSCLOAK};
static const V here = {-3.56f, 0, -7.78f};
enum {
    WATER_IRON = 0x154956,
    REED_GREEN = 0x859c42,
    SAP_GREEN = 0xc9dc63,
    TANGERINE = 0xfa763b,
    WAX = 0xffdd81,
    NACRE = 0xffe5bd,
    WALNUT = 0x523343,
    BRASS_LEAF = 0xde984a,
    OLIVE = 0x496843,
    WATER_LIP = 0x54c7c0
};
static const Color spellLight[] = {0x8debff, 0xffcd57, 0x9ef389};
static void nurseryLook(V from, V aimAt) {
    eye = from;
    yaw = atan2f(aimAt.x - from.x, aimAt.z - from.z);
    pitch = atan2f(from.y - aimAt.y, dist(aimAt.x - from.x, aimAt.z - from.z));
    setSightline();
}
// The edge of each little willow leaf folds down along the middle.
static void cutting(V p, float h, float bend, float wave) {
    V mid = {p.x + .18f * bend * h, p.y + h * .57f, p.z};
    V at = {mid.x + (.21f * bend + .06f * wave) * h, p.y + h, p.z + .05f * h};
    limb(p, mid, .038f * h, .027f * h, 4, OLIVE);
    limb(mid, at, .027f * h, .011f * h, 4, REED_GREEN);
    for (int j = 0; j < 7; j++) {
        float phase = 2.39f * j + .9f * bend;
        float reach = h * (.26f - .012f * j);
        V u = between3(mid, at, j / 6.f);
        V b = {u.x + cosf(phase) * reach, u.y + (.27f + .11f * j) * reach,
               u.z + sinf(phase) * reach};
        V rib = between3(u, b, .51f);
        rib.y += .23f * reach;
        V top = rib;
        top.y -= .11f * reach;
        V edge = {-sinf(phase) * reach, 0, cosf(phase) * reach};
        for (int s = -1; s <= 1; s += 2)
            quad3(u, add(top, edge, .211f * s), b, rib, OLIVE, s < 0 ? REED_GREEN : SAP_GREEN,
                  j % 2 ? 0x80ac48 : SAP_GREEN, SAP_GREEN);
    }
}
static void raceWheel(const Game *g, float t) {
    unsigned k = g->p.school;
    int n = runsOpen(k);
    bool forward = n == 3;
    float spin = forward ? .34f * t : -.21f * t + .078f * sinf(t * 3);
    float z = 15.31f;
    wheel((V){0, 4.69f, z}, 3.258f, .418f, 44, WATER_IRON);
    wheel((V){0, 4.69f, z - .016f}, 3.19f, .064f, 44, BRASS_LEAF);
    for (int j = 0; j < 18; j++) {
        float a = spin + j * PI / 9;
        V at = {sinf(a), cosf(a), 0};
        V c = {0, 4.69f, z - .081f};
        V end = add(c, at, 3.27f);
        if (!(j & 1))
            limb(c, add(c, at, 3.11f), .124f, .086f, 5, 0x98603a);
        V b = add(end, at, .124f);
        end.z += .302f;
        b.z -= .369f;
        limb(end, b, .244f, .188f, 5, j % 3 ? BRASS_LEAF : 0xb75932);
    }
    limb((V){0, 4.69f, z + .68f}, (V){0, 4.69f, z - .39f}, .63f, .512f, 12, BRASS_LEAF);
    wheel((V){0, 4.69f, z - .412f}, .451f, .319f, 16, forward ? WATER_LIP : WALNUT);
    // One valve per repair. The runnel trickles uphill until the third.
    for (int i = -1; i <= 1; i++) {
        bool clearGate = i + 1 < n;
        float x = 1.855f * i;
        box3(x, .054f, 14.946f, .691f, 1.403f, .273f, 0x784336);
        wheel((V){x, 1.091f, 14.642f}, .358f, .223f, 12,
              clearGate ? spellLight[raceHand(i + 1)] : WALNUT);
        if (clearGate) {
            box3(x, .519f, 14.57f, .32f, .313f, .053f, WATER_LIP);
            tri((V){x - .327f, .84f, 14.479f}, (V){x + .327f, .84f, 14.479f},
                (V){x, .691f, 13.618f}, 0xaff6e7);
        }
    }
}
static void runnel(const Game *g, float t) {
    // The spokes, pips and two beds are far apart. Keep the ripples
    // running down the middle even if neither end is on screen.
#ifdef DF_IOS_PORT
    Frustum view = dfOpenLens();
#else
    Frustum view = openLens(yaw, pitch, lensScale, eye);
#endif
    unsigned k = g->p.school;
    bool forward = runsOpen(k) == 3;
    if (inFrustum(&view, &(Bounds){{-3.74f, 0, 13.51f}, {3.74f, 8.37f, 16.12f}}))
        raceWheel(g, t);
    for (int s = -1; s <= 1; s += 2)
        for (int j = 0; j < 16; j++) {
            float reach = j * 1.685f + fmodf(t * 1.65f, 1.685f);
            float x = s * 2.76f + .107f * sinf(j * 3.7f);
            float center = forward ? 10.86f - reach : -13.54f + reach;
            if (center < 11.36f && center > -13.401f)
                box3(x, .051f, center, .038f, .009f, .148f, forward ? 0xabf2ec : 0x8ed1c8);
        }
    if ((k & BED_LESSON) &&
        inFrustum(&view, &(Bounds){{-10.04f, .89f, -6.02f}, {-6.93f, 1.72f, -5.1f}}))
        for (int j = 0; j < 5; j++)
            cutting((V){-9.546f + .533f * j, .933f, -5.56f}, .38f + .054f * (j % 3),
                    .57f * sinf(j * 2), sinf(t * 2 + j));
    if ((k & WILLOW_ROOTS) &&
        inFrustum(&view, &(Bounds){{-5.24f, .6f, 11.85f}, {5.24f, 2.32f, 14.04f}})) {
        float age = clamp(1 - g->magic.sap / 54.f, .05f, 1);
        for (int i = -7; i <= 7; i++) {
            float x = i * .543f;
            cutting((V){x, .679f, 12.53f}, age * (.933f + .315f * cosf(1.626f * i)), .95f * sinf(i),
                    sinf(t + i));
            cutting((V){x - .132f, .679f, 13.31f}, age * (.73f + .362f * sinf(2.8f * i)),
                    .78f * cosf(i), sinf(2 * t + i));
        }
    }
}
static Color pearlShell(V at, V out, float u) {
    float crescent = clamp(.14f + fabsf(out.x) * .54f + out.y * .29f, 0, 1);
    Color tone = blend(0x703644, 0xff9c6b, crescent);
    float flutes = cosf(12 * atan2f(at.z, at.y) + 2 * u);
    return blend(tone, NACRE, clamp(.24f * out.y + .12f * flutes, 0, .381f));
}
static Color sole(V at, V out, float u) {
    (void)at;
    return blend(0x246479, 0x8bc9ad, clamp(.38f + out.y * .34f + u * .2f, 0, 1));
}
// Whorl carries a split mill gear in the curl of his shell. His feelers
// retract before a jump and the weight hangs back on the downstroke.
static void snail(V at, float angle, float t, const Whorl *w) {
    bool spar = w != NULL;
    float phase = spar ? (float)w->age / w->duration : 0;
    float tuck = spar && w->state == WHORL_TELL ? phase * .381f : 0;
    bool hop = spar && w->state == WHORL_CHARGE && w->hand == GREEN_HAND;
    float y = hop ? 1.85f * sinf(PI * phase) : 0;
    contact(NURSERY, at.x, at.z, 1.46f, 1.418f, (int)(159 - 42 * y));
    at.y += y;
    lookedAt(at, 1.8f);
    if (spar)
        detail = .71f;
    Frame body = stood(at, angle, spar ? .96f : 1);
    // A single arch from the end of his foot to his chin.
    float breath = .036f * sinf(2 * t) - tuck;
    Hoop trail[] = {{{0, .106f, -1.58f}, .064f, .036f, .028f},
                    {{0, .2f, -1.172f}, .472f, .112f, .145f},
                    {{0, .29f, -.44f}, .712f, .284f, .26f},
                    {{0, .37f, .39f}, .721f, .364f, .326f},
                    {{0, .54f + .33f * breath, 1.04f}, .51f, .471f, .397f},
                    {{0, .814f + breath, 1.174f}, .422f, .383f, .304f},
                    {{0, 1.14f + breath, 1.119f}, .294f, .193f, .26f}};
    pelt(&body, trail, COUNT(trail), 2, 12, (V){0, 1, 0}, sole);
    for (int s = -1; s <= 1; s += 2)
        for (int j = 0; j < 6; j++) {
            float z = -1.086f + j * .37f,
                  b = .54f + .188f * cosf(z * 1.54f) + .034f * cosf(7 * t + j);
            bead(&body, (V){s * b, .124f, z}, (V){.141f, .105f, .238f}, 7, 0xbada9a);
        }
    Frame shell = joint(&body, (V){0, 1.253f + .32f * breath, -.241f}, 0,
                        .042f * sinf(t * 1.97f) - .55f * tuck, .04f * sinf(t));
    globe(&shell, (V){0}, (V){.881f, 1.011f, 1.033f}, 12, 20, pearlShell);
    for (int s = -1; s <= 1; s += 2) {
        V prev = {s * .899f, 0, 0};
        for (int j = 1; j <= 41; j++) {
            float r = j * .0227f, a = j * .32f;
            V v = {s * (.899f * sqrtf(1 - r * r) + .013f), r * cosf(a), 1.012f * r * sinf(a)};
            rod(&shell, prev, v, .064f, .061f, 5, j < 21 ? NACRE : WAX);
            prev = v;
        }
        for (int j = 0; j < 8; j++) {
            float a = j * PI * .25f;
            bead(&shell, (V){s * .52f, .831f * cosf(a), .841f * sinf(a)}, (V){.081f, .091f, .088f},
                 6, 0xffedc8);
        }
    }
    Color catchColor = spar ? spellLight[w->hand] : WAX;
    float high = spar && w->state == WHORL_OPEN ? .451f : 0;
    rod(&shell, (V){0, .811f, 0}, (V){0, 1.267f + high, 0}, .171f, .104f, 8, WALNUT);
    for (int j = 0; j < 9; j++) {
        float a = (j - 4) * .282f, r = 1.12f + high;
        V end = {sinf(a) * r, cosf(a) * r, 0};
        rod(&shell, (V){.848f * end.x, .848f * end.y, 0}, end, .142f, .139f, 5, BRASS_LEAF);
    }
    bead(&shell, (V){0, 1.291f + high, .003f}, (V){.228f, .211f, .227f}, 9, catchColor);
    Frame head = joint(&body, (V){0, 1.089f + breath, 1.136f}, .141f * sinf(.83f * t),
                       .062f * cosf(t * 1.15f), .05f * sinf(.8f * t));
    bead(&head, (V){0}, (V){.517f, .427f, .481f}, 12, 0x86ceb7);
    bead(&head, (V){0, -.125f, .281f}, (V){.431f, .233f, .264f}, 10, 0xf5d9aa);
    float blink = easy(.953f, .994f, cosf(t * 1.513f));
    for (int s = -1; s <= 1; s += 2) {
        V rim = {s * .234f, .259f, .136f};
        V end = {s * (.341f + .04f * sinf(t * 1.33f + s)),
                 .721f + .044f * sinf(t * 1.91f + s) - .55f * tuck, .187f};
        rod(&head, rim, end, .08f, .067f, 7, 0x75b099);
        bead(&head, end, (V){.179f, .162f, .174f}, 10, WATER_IRON);
        eyeball(&head, &(Eye){.at = {end.x, end.y, end.z + .066f},
                              .gaze = {-.121f * s, .018f, .982f},
                              .r = .143f,
                              .pupil = .453f,
                              .iris = .783f,
                              .upper = blink,
                              .lower = .055f,
                              .white = NACRE,
                              .light = 0x65b394,
                              .dark = 0x261c39,
                              .lid = 0x407469});
        bead(&head, (V){s * .352f, -.066f, .361f}, (V){.096f, .058f, .041f}, 6, 0xf89b79);
        rod(&head, (V){0, -.155f, .547f}, (V){s * .165f, -.083f, .524f}, .019f, .016f, 5, WALNUT);
    }
    ++stats.actors;
    detail = 1;
}
// Wind-up, line of travel and impact stay put after the click, even
// when you duck out of the way. The chime has a visible counterpart.
static void chalk(V a, V b, float width, Color c) {
    float dx = b.x - a.x, dz = b.z - a.z;
    float d = dist(dx, dz);
    if (d < .001f)
        return;
    V side = {dz / d, 0, -dx / d};
    quad(add(a, side, width), add(b, side, width), add(b, side, -width), add(a, side, -width), c);
}
static void whistle(const Whorl *w) {
    if (w->state != WHORL_CHARGE && w->state != WHORL_TELL)
        return;
    V start = {w->ax, .089f, w->az}, finish = {w->tx, .089f, w->tz};
    float r = w->hand == GREEN_HAND ? 2.8f : w->hand == BRIGHT_HAND ? 2.67f : 1.73f;
    float f = w->state == WHORL_TELL ? (float)w->age / w->duration : 1;
    dais(w->tx, .088f, w->tz, r, .108f, 32, TANGERINE);
    if (w->hand == GREEN_HAND) {
        dais(w->tx, .091f, w->tz, r * (.15f + .84f * f), .073f, 26, 0xffedb1);
        return;
    }
    V side = unit((V){finish.z - start.z, 0, start.x - finish.x});
    for (int s = -1; s <= 1; s += 2)
        chalk(add(start, side, r * s), add(finish, side, r * s), .067f, TANGERINE);
    V next = unit((V){finish.x - start.x, 0, finish.z - start.z});
    for (int j = 0; j < 6; j++) {
        V p = between3(start, finish, (j + .19f) / 6);
        for (int s = -1; s <= 1; s += 2)
            chalk(add(p, side, s * .332f), add(p, next, .441f), .061f,
                  j < f * 6 ? 0xffea8a : WALNUT);
    }
}
static void sparring(const Game *g) {
    const Whorl *w = &g->shell;
    float clock = w->clock * DT;
    Color color = spellLight[w->hand];
    // The seed beds and workbench sit outside this circle. Whorl joins
    // you here, leaving his old patch unoccupied.
    dais(0, .053f, 0, 5.659f, .093f, 56, WALNUT);
    for (int i = 0; i < 12; i++) {
        V p = {sinf(i * PI / 6), 0, cosf(i * PI / 6)};
        V center = {0, .078f, 0};
        chalk(add(center, p, 5.41f), add(center, p, 5.899f), .087f, WAX);
    }
    whistle(w);
    if (w->state == WHORL_REST && w->success && w->hits <= w->round)
        dais(w->sx, .12f, w->sz, WHORL_SPACE, .103f, 40, WAX);
    if (whirlSide(w)) {
        // The star and chevrons point to the dry side, regardless of hue.
        for (int j = 0; j < 3; j++) {
            // Point into the visible floor on either leg of the rush.
            float z = w->sz < 0 ? w->sz + 1.46f : w->sz - 1.46f;
            V c = {w->sx + w->kind * (1.32f + j * .76f), .162f, z};
            for (int s = -1; s <= 1; s += 2)
                chalk(c, (V){c.x - w->kind * .46f, c.y, c.z + s * .46f}, .148f, WAX);
        }
    }
    bool open = w->state == WHORL_OPEN;
    if (whorlReady(w) || open) {
        dais(w->sx, .116f, w->sz, 1.703f, .182f, w->hand == ICE_HAND ? 6 : open ? 18 : 10, color);
        if (open) {
            dais(w->sx, .139f, w->sz, finReach(g->p.weapon), .073f, 36, NACRE);
            rune(RUNE_SUN, (V){w->sx, .175f, w->sz + 1.756f}, .472f, false, WAX);
        }
    }
    snail((V){w->sx, .054f, w->sz}, w->state == WHORL_CHARGE ? w->heading : w->yaw + PI, clock, w);
    dais(w->x, .154f, w->z, .623f, .101f, 18, w->hurt ? TANGERINE : w->guard ? WATER_LIP : NACRE);
    contact(NURSERY, w->x, w->z, .61f, .483f, 147);
    traveler(g, (V){w->x, .064f, w->z}, w->yaw);
    ++stats.actors;
    V hand = handsNow[1];
    if (!g->p.weapon) {
        // A brass key for anybody who hasn't brought a weapon.
        V dir = {sinf(w->yaw), 0, cosf(w->yaw)};
        V end = add(hand, dir, w->swing ? .934f : .4f);
        end.y += w->swing ? .286f : .926f;
        limb(hand, end, .049f, .042f, 5, BRASS_LEAF);
        ball(end, .139f, WAX);
    }
    if (w->guard) {
        V middle = {w->x, 1.18f, w->z}, dir = {sinf(w->yaw), 0, cosf(w->yaw)};
        int h = cuffHand(g->p.school);
        limb(add(middle, dir, .595f), add(middle, dir, .717f), .581f, .513f, 12,
             h < 0 || w->rune ? WATER_LIP : spellLight[h]);
    }
    if (w->spark) {
        V catchAt = {w->sx, 2.58f, w->sz};
        float p = 1 - clamp(w->spark / 35.f, 0, 1);
        if (w->spell || w->swing) {
            V end = between3(hand, catchAt, clamp(p * 2.83f, 0, 1));
            ball(end, .184f, color);
            if (dist(end.x - hand.x, end.z - hand.z) > .12f)
                limb(hand, end, .042f, .062f, 5, color);
        }
        for (int i = 0; i < 7; i++) {
            float a = i * 2.4f + clock;
            V pos = add(catchAt, (V){cosf(a), .814f - 1.648f * p, sinf(a)}, p * 1.633f);
            ball(pos, .116f * (1 - p) + .035f, color);
        }
    }
}
static void glassNow(const Game *g, float t) {
    runnel(g, t);
    int h = cuffHand(g->p.school);
    if (h >= 0) {
        V c = {5.441f + .748f * h, 1.28f, -6.42f};
        wheel(c, .226f, .074f, 12, spellLight[h]);
        sparkle(c, t, .113f, spellLight[h]);
    }
    for (int s = -1; s <= 1; s += 2) {
        lampPool(NURSERY, 4.394f * s, -8.091f, 3.13f, 91);
        glowPool(NURSERY, s * 2.74f, 9.886f, 2.024f, 86, WATER_LIP);
    }
}
// A different little encore for each way of practicing. Both leave
// the mill running. Neither puts anything in the traveler's pack.
static void hisLettuce(int age) {
    float t = clamp((age - 5) / 44.f, 0, 1);
    float hop = clamp((age - 49) / 18.f, 0, 1);
    V c = {5.45f - .92f * t, 2.18f + 1.44f * t - 3.35f * t * t + .22f * sinf(PI * hop),
           5.4f + 1.69f * t + .39f * hop};
    contact(NURSERY, c.x, c.z, .307f, .29f, (int)(117 - 33 * c.y));
    ball(c, .238f, SAP_GREEN);
    for (int j = 0; j < 8; ++j) {
        float a = j * PI / 4 + 5.6f * t + 1.96f * hop;
        V n = {sinf(a), 0, cosf(a)}, side = {n.z, 0, -n.x};
        V base = add(c, n, .127f), mid = add(c, n, .277f);
        V curl = add(c, n, .213f + .057f * (j % 2));
        base.y -= .181f;
        curl.y += .187f + .047f * sinf(3 * a);
        for (int s = -1; s <= 1; s += 2)
            quad3(base, add(mid, side, s * .126f), curl, mid, 0x4b8245, 0x97cc49, 0xdbe977,
                  j % 2 ? SAP_GREEN : 0x77b739);
    }
}
static void downstream(int age) {
    float u = clamp(age / 137.f, 0, 1);
    V root = {2.76f + .116f * sinf(u * 2 * PI), .065f, 7.93f - 4.24f * u};
    nurseryLook((V){.81f, 2.38f, root.z - 1.73f}, (V){2.76f, -.345f, root.z});
    float a = u * 2 * PI;
    V dir = {sinf(a), .084f, cosf(a)}, side = {dir.z, 0, -dir.x};
    V mid = add(root, dir, .23f), end = add(root, dir, .462f);
    limb(add(root, dir, -.127f), mid, .019f, .011f, 4, OLIVE);
    for (int s = -1; s <= 1; s += 2) {
        V lip = add(mid, side, .125f * s);
        lip.y += .043f;
        quad3(root, lip, end, mid, OLIVE, SAP_GREEN, 0xffee86, REED_GREEN);
    }
}
bool cressTalk(const Game *g) {
    if (g->p.area != NURSERY)
        return false;
    bool spoken = g->page == TALK && g->dialog == CRESS;
    if (!spoken && g->page != MILL_PAGE)
        return false;
    int mode = g->mill.mode;
    if (!spoken && mode == MILL_NOTES)
        return false;
    if (!spoken && (mode == MILL_DUEL || mode == MILL_HOLD || mode == MILL_REST)) {
        // Leave the whole ring between the two strips of instructions.
        // Whorl turns at z = -4.32 with another 1.7 paces of shell and chalk.
        // Stay below the ridge beam at 14.23.
        lensScale = .886f;
        nurseryLook((V){0, 13.55f, -6.51f}, (V){0, .64f, -.684f});
        sparring(g);
        return true;
    }
    float t = (g->poseTime + g->mill.age) * DT;
    if (spoken || mode == MILL_ANSWER || mode == MILL_WELCOME) {
        nurseryLook((V){-2.34f, 1.62f, -9.68f}, (V){here.x, 1.116f, here.z});
        figure(g, gardener, here, 2.48f, 0, 143);
    } else if (mode == MILL_PRACTICE && !g->shell.repeat) {
        downstream(g->mill.age);
    } else if (mode == MILL_ROUND || mode == MILL_PRACTICE) {
        lensScale = .885f;
        nurseryLook((V){.94f, 2.336f, 1.416f}, (V){5.277f, .263f, 5.25f});
        snail((V){5.38f, 0, 5.41f}, -2.536f, t, NULL);
        if (mode == MILL_PRACTICE)
            hisLettuce(g->mill.age);
    } else if (mode == MILL_LESSON || mode == MILL_LEARNED)
        nurseryLook((V){-9.683f, 1.972f, -7.841f}, (V){-8.568f, .698f, -5.537f});
    else if (mode == MILL_BIND || mode == MILL_BENCH || mode == MILL_CHOICE || mode == MILL_APPLIED)
        nurseryLook((V){5.001f, 2.004f, -8.882f}, (V){6.52f, .821f, -6.439f});
    else
        nurseryLook((V){1.344f, 2.669f, 5.831f}, (V){0, 3.356f, 14.53f});
    glassNow(g, t);
    return true;
}
void cressNow(const Game *g) {
    float t = g->poseTime * DT;
    if (!blocksView(g, (V){here.x, 1.94f, here.z}, .59f) &&
        dist(eye.x - here.x, eye.z - here.z) > .64f)
        figure(g, gardener, here, 2.42f, 4.75f, 143);
    glassNow(g, t);
    if (inView(5.38f, 5.41f, 2.12f) && !blocksView(g, (V){5.38f, 2.48f, 5.41f}, 1.35f)) {
        float yawTo = atan2f(g->p.x - 5.38f, g->p.z - 5.41f);
        float near = clamp((6.4f - dist(g->p.x - 5.38f, g->p.z - 5.41f)) * .33f, 0, 1);
        float turn = -2.153f + clamp(remainderf(yawTo + 2.153f, 2 * PI), -.681f, .681f) * near;
        snail((V){5.38f, 0, 5.41f}, turn, t, NULL);
    }
}

static void archway(bool open, float t) {
    float x = GLASS_ARCH_X, z = GLASS_ARCH_Z;
    // A green door before you know the address. Then the packet
    // hangs there with its little river pouring out.
    box3(x, -.76f, z, 1.254f, 2.98f, .24f, WATER_IRON);
    box3(x, -.072f, z - .274f, 1.134f, .176f, .183f, WALNUT);
    // Both faces lead to the nursery. Glass wings like the ribs inside
    // and the same half-wheel in each pediment. Keep the boat lane free.
    for (int side = -1; side <= 1; side += 2) {
        float face = z + side * .313f;
        for (int j = -2; j <= 2; ++j) {
            float a = j * .431f;
            float left = x + a - .195f, right = x + a + .195f;
            quad3((V){left, 1.912f, face}, (V){right, 1.912f, face},
                  (V){right, 2.84f - fabsf(right - x) * .55f, face},
                  (V){left, 2.84f - fabsf(left - x) * .55f, face}, 0x3c997e, 0x2b9478,
                  j % 2 ? WAX : 0xb9e892, 0xa0e1bf);
        }
        for (int j = -2; j <= 2; ++j) {
            float a = j * .71f;
            limb((V){x, 2.027f, face + side * .041f},
                 (V){x + .71f * sinf(a), 2.027f + .71f * cosf(a), face + side * .041f}, .039f,
                 .027f, 4, WATER_IRON);
        }
        box3(x, 1.873f, face, 1.131f, .073f, .049f, WALNUT);
    }
    for (int s = -1; s <= 1; s += 2) {
        box3(x + s * .515f, .082f, z - .22f, .489f, 2.056f, .073f, open ? 0x52ad80 : 0x346f67);
        box3(x + s * 1.124f, -.681f, z, .118f, 3.102f, .386f, BRASS_LEAF);
        limb((V){x + s * 1.156f, 2.269f, z}, (V){x, 3.013f, z}, .136f, .111f, 6, WATER_IRON);
        limb((V){x + s * .861f, .485f, z - .346f}, (V){x, 1.652f, z - .336f}, .071f, .05f, 5,
             WATER_IRON);
        ball((V){x + s * .264f, 1.094f, z - .357f}, .081f, WAX);
        box3(x + s * 1.124f, .038f, z, .163f, .226f, .399f, WALNUT);
        box3(x + s * 1.124f, 1.843f, z, .173f, .183f, .42f, WATER_IRON);
        box3(x + s * 1.124f, 2.196f, z, .168f, .093f, .405f, WAX);
        quad3((V){x + 1.42f * s, 2.07f, z - .526f}, (V){x, 3.053f, z - .526f},
              (V){x, 3.053f, z + .526f}, (V){x + 1.42f * s, 2.07f, z + .526f}, WATER_IRON,
              BRASS_LEAF, BRASS_LEAF, WATER_IRON);
        limb((V){x + 1.42f * s, 2.07f, z - .522f}, (V){x, 3.053f, z - .522f}, .069f, .061f, 5,
             WALNUT);
        cutting((V){x + s * 1.104f, 1.956f, z - .41f}, .883f, .898f * s, sinf(t + s));
    }
    tri((V){x - 1.156f, 2.197f, z}, (V){x + 1.156f, 2.197f, z}, (V){x, 2.982f, z}, WATER_LIP);
    wheel((V){x, 2.318f, z - .438f}, .301f, .081f, 12, WAX);
    // The packet hangs clear of a traveler standing between the posts.
    x -= .491f;
    if (!open)
        return;
    box3(x, 1.394f, z - .441f, .364f, .483f, .047f, NACRE);
    tri((V){x - .353f, 1.873f, z - .496f}, (V){x + .353f, 1.873f, z - .496f},
        (V){x, 1.604f, z - .498f}, BRASS_LEAF);
    ball((V){x, 1.65f, z - .517f}, .095f, TANGERINE);
    for (int j = 0; j < 6; j++) {
        float u = fmodf(t * .856f + j / 6.f, 1);
        V p = {x + .056f * sinf(12 * u), 1.396f - u * u * 1.307f, z - .513f - .168f * u};
        taper(p.x, p.y, p.z, .042f, .016f, .112f, 5, 0xb9efff);
    }
    dais(x, .037f, z - .621f, .248f, .132f, 13, WATER_LIP);
}
static void boats(float t, bool learned) {
    float x = PAPER_BOAT_X, z = PAPER_BOAT_Z, h = surface(BELLBOUGH, x, z);
    box3(x, h - .214f, z, 1.146f, .812f, .554f, 0x743d31);
    box3(x, h + .599f, z, 1.056f, .056f, .461f, learned ? 0x94dcd9 : 0x48779e);
    // A long coopered raceway. The ship and its little pennant go
    // from one brass hoop to the other.
    for (int s = -1; s <= 1; s += 2) {
        float x1 = x + s * .871f;
        box3(x1, h - .157f, z, .067f, .76f, .582f, BRONZE);
        box3(x1, h + .481f, z, .073f, .067f, .597f, BRASS_LEAF);
        box3(x, h + .566f, z + s * .512f, 1.158f, .098f, .062f, 0xac6443);
    }
    float drift = .688f * sinf(.819f * t);
    V a = {x + drift, h + .662f, z};
    for (int s = -1; s <= 1; s += 2) {
        V c = {a.x + s * .324f, a.y + .218f, z};
        tri(c, (V){a.x, a.y, z + .169f}, (V){a.x, a.y, z - .169f}, s < 0 ? NACRE : WAX);
        tri(c, (V){a.x, a.y, z - .173f}, (V){a.x, a.y + .109f, z - .241f}, 0xf9c066);
    }
    limb(a, (V){a.x, h + 1.269f, z}, .031f, .016f, 4, WALNUT);
    V flag = {a.x - .239f, h + 1.18f, z + .063f * cosf(3.81f * t)};
    tri((V){a.x, h + 1.257f, z}, flag, (V){a.x, h + 1.114f, z}, TANGERINE);
    tri((V){a.x, h + 1.123f, z}, (V){a.x, h + .826f, z}, (V){a.x + .311f, h + .831f, z}, NACRE);
}
static void pans(const Game *g, float t) {
    float x = PAN_RACK_X, z = PAN_RACK_Z;
    legs(x, z, .721f, .374f, .643f, WALNUT);
    box3(x, .594f, z, .854f, .109f, .48f, 0x92514b);
    for (int i = -1; i <= 1; i++) {
        V center = {x + .521f * i, .97f, z};
        limb((V){center.x, .698f, z}, center, .054f, .032f, 5, WAX);
        plaque(center.x, center.y, z, .234f, BRASS_LEAF);
        plaque(center.x, center.y, z - .046f, .19f, 0xbbeefa);
        sparkle((V){center.x, center.y, z - .08f}, t + i, .085f, NACRE);
    }
    if (!(g->p.school & PAN_LESSON))
        return;
    bool lit = g->magic.beacon || g->fight.glow || (g->p.school & SAW_FOOTING);
    // The Midnight Kitchen is round and the patches are sewn on.
    // Follow the actual profile of its south wall.
    for (int j = 0; j < (lit ? 7 : 2); j++) {
        float y = .301f + .345f * j;
        float r = y < .9f ? 1.2f : y < 1.9f ? 1.2f - (y - .9f) * .12f : 1.08f - (y - 1.9f) * .275f;
        V spot = {11.8f + .166f * (j % 2 ? 1 : -1), y, -10.511f - r * 2.3f};
        Color pigment = !lit ? 0xa1a4ac : j == 6 ? WAX : NACRE;
        limb(spot, (V){spot.x, spot.y + .131f, spot.z + .034f}, .073f, .086f, 6, pigment);
        ball((V){spot.x + .012f, spot.y + .221f, spot.z + .036f}, .051f, pigment);
    }
}
static void oldValve(const Game *g, float t) {
    float x = OLD_VALVE_X, z = OLD_VALVE_Z;
    bool free = g->p.school & VALVE_GLASS, cool = free || g->magic.vent;
    Color col = cool ? 0x86ccec : 0xe45438;
    taper(x, 0, z, .481f, .46f, .179f, 10, BRONZE);
    taper(x, .168f, z, .323f, .294f, .823f, 10, WALNUT);
    taper(x, .99f, z, .399f, .421f, .112f, 10, col);
    wheel((V){x, .731f, z - .323f}, .311f, .071f, 10, col);
    for (int i = -1; i <= 1; i++) {
        float a = i * PI / 3;
        limb((V){x - .27f * sinf(a), .73f + .273f * cosf(a), z - .317f},
             (V){x + .27f * sinf(a), .73f - .273f * cosf(a), z - .317f}, .041f, .046f, 5,
             BRASS_LEAF);
        if (cool) {
            taper(x + i * .154f, 1.106f, z, .116f, .012f, .24f + .136f * cosf(1.7f * i), 5,
                  0xcbf4ff);
        }
    }
    if (g->magic.vent == VENT_LIT) {
        // A six-spoked sun inside the lip. Its thin reflection
        // travels up the pipe, clear of the wheel and the player's hand.
        V center = {x, 1.58f, z};
        ball(center, .112f, WAX);
        for (int i = 0; i < 6; i++) {
            float a = t * .84f + i * PI / 3;
            V ray = {cosf(a), sinf(a), 0};
            limb(add(center, ray, .143f), add(center, ray, .276f), .047f, .013f, 4, NACRE);
        }
        V lip = {x - .226f, 1.145f, z - .078f};
        limb(lip, center, .021f, .014f, 4, WAX);
        limb(center, (V){x + .226f, lip.y, lip.z}, .014f, .021f, 4, WAX);
    }
    if (!cool)
        steam(x, 1.108f, z, t, .33f);
    else if (free)
        cutting((V){x + .32f, .118f, z - .251f}, .464f, .729f, sinf(t));
}
// The beetle has found the leaf, too. Curl the five lobes around
// the midrib and let the feelers move with the wind.
static void littleHand(V stem, float t) {
    V palm = {stem.x - .206f, stem.y + .042f + .019f * sinf(t), stem.z - .19f};
    limb(stem, palm, .019f, .015f, 4, REED_GREEN);
    V left = {-.91f, 0, -.416f}, toward = {.416f, 0, -.91f};
    V root = add(palm, left, -.053f);
    V start = add(palm, toward, -.137f);
    for (int j = -2; j <= 2; ++j) {
        V end = add(palm, toward, .0548f * (j + .5f));
        V tip = add(add(palm, toward, .097f * j), left, .237f - .038f * j * j);
        tip.y += .114f - .013f * j * j + .019f * sinf(1.74f * t + .32f * j);
        V vein = add(between3(palm, tip, .514f), left, .02f);
        vein.y += .038f;
        quad3(root, start, tip, vein, OLIVE, 0xbbe852, 0xfff083, 0x78bb41);
        quad3(root, vein, tip, end, OLIVE, 0x9cd244, 0xffef71, 0x528e3c);
        start = end;
    }
    V bug = add(add(palm, left, .147f), toward, .052f);
    bug.y += .017f;
    int first = nv;
    ball(bug, .072f, 0xc83723);
    for (int i = first; i < nv; ++i)
        if (verts[i].r > 134)
            verts[i].a = 0;
    V head = add(bug, left, .069f);
    ball(head, .041f, 0x2f1b33);
    V speck = add(bug, toward, .068f);
    ball(speck, .016f, 0x291b34);
    for (int s = -1; s <= 1; s += 2) {
        V tip = add(add(head, toward, .035f * s), left, .071f);
        tip.y += .042f + .019f * sinf(4 * t + s);
        limb(head, tip, .006f, .004f, 3, WALNUT);
        for (int j = -1; j <= 1; ++j) {
            V foot = add(add(bug, toward, s * .05f), left, j * .063f);
            foot.y += .067f;
            limb(add(bug, left, j * .049f), foot, .008f, .006f, 3, 0x281c30);
        }
    }
}
static void appleBower(float x, float y, float z, float t) {
    V roof={x,y+1.79f,z};
    for(int s=-1;s<=1;s+=2) {
        V foot={x+s*.79f,y-.071f,z+.08f};
        V bend={x+s*.886f,y+1.02f,z+.12f};
        V top={x+s*.623f,y+1.618f,z};
        linkBeam(foot,bend,.086f,.064f,6,0x98583b);
        linkBeam(bend,top,.067f,.062f,6,0x9e5a46);
        linkBeam(top,roof,.068f,.042f,6,0x9c6649);
        taper(bend.x,bend.y-.11f,bend.z,.103f,.103f,.132f,7,0xffc25c);
        for (int i=0;i<4;i++) {
            float a=i*.735f+.29f;
            V f={x+s*(.16f+.147f*i),y+1.774f-.042f*i,z};
            V leaf={f.x+.104f*s, f.y+.11f*sinf(t*1.82f+a), z-.421f-.069f*sinf(a)};
            linkBeam(f,leaf,.092f,.114f,5,i%2?0x97c653:0x62854e);
            if (i%2==1) {
                linkBeam(leaf, add(leaf,(V){0,1,0},-.184f),.019f,.026f,5,0x6f5735);
                taper(leaf.x,leaf.y-.296f,leaf.z,.066f,.117f,.131f,7,0xd84232);
                taper(leaf.x,leaf.y-.165f,leaf.z,.113f,.056f,.048f,7,0xff7350);
            }
        }
    }
}

static void apple(const Game *g, float t) {
    float x = sites[APPLE_PIP].x, z = sites[APPLE_PIP].z, h = surface(WINDMERE, x, z);
    bool sprouted = g->p.school & APPLE_TREE;
    taper(x, h - .112f, z, .407f, .298f, .182f, 7, 0x76413c);
    for (int j = 0; j < 5; j++) {
        float a = j * 1.255f;
        taper(x + .29f * cosf(a), h - .075f, z + .29f * sinf(a), .123f, .047f, .166f, 6,
              j % 2 ? 0x947765 : 0xc3987d);
    }
    // The last speck of light stays in the stone after the lamp goes out.
    if (sprouted || g->magic.beacon)
        glowPool(WINDMERE, x, z, 1.08f, 169, WAX);
    if (sprouted) {
        if (g->p.watchfire & APPLE_SHELTER)
            appleBower(x,h,z,t);
        // The leaf they lit with Glow keeps a pale underside after dark.
        int first = nv;
        cutting((V){x, h + .04f, z}, 1.169f * clamp(1 - g->magic.sap / 54.f, .05f, 1), .48f,
                sinf(t * 1.92f));
        if (!g->magic.sap) {
            V join = {x + .14f, h + .83f, z};
            for (int j = 0; j < 3; j++) {
                float a = .51f + j * 2.14f + .044f * sinf(1.39f * t);
                V tip = {join.x + .326f * cosf(a), join.y + .147f + .024f * sinf(t + j),
                         join.z + .326f * sinf(a)};
                V middle = between3(join, tip, .48f), end = between3(join, tip, .78f);
                middle.y += .067f;
                V side = {sinf(a), 0, -cosf(a)};
                for (int s = -1; s <= 1; s += 2)
                    quad3(join, add(middle, side, s * .126f), add(end, side, s * .096f), tip,
                          0x41844a, SAP_GREEN, 0xe4f374, 0x97cd5d);
            }
            if (dist(eye.x - x, eye.z - z) < 8)
                littleHand((V){x + .108f, h + .647f, z}, t);
        }
        for (int i = first; i < nv; ++i)
            if (verts[i].g > 128)
                verts[i].a = 0;
    } else {
        taper(x + .064f, h + .054f, z, .099f, .016f, .214f, 6, 0xd69050);
        int first = nv;
        ball((V){x - .18f, h + .163f, z + .19f}, .167f, 0xe74e2d);
        for (int i = first; i < nv; ++i)
            if (verts[i].r > 166)
                verts[i].a = 0;
        limb((V){x - .18f, h + .316f, z + .19f}, (V){x - .13f, h + .413f, z + .19f}, .026f, .016f,
             4, WALNUT);
        if (g->magic.beacon)
            sparkle((V){x + .058f, h + .38f, z}, t, .194f, WAX);
    }
}
void schoolProps(const Game *g) {
    switch (g->p.area) {
    case OSIER_TOWN:
        if (inView(GLASS_ARCH_X, GLASS_ARCH_Z, 2.281f))
            archway(schoolSite(&g->p, SEED_DOOR), g->poseTime * DT);
        break;
    case BELLBOUGH:
        if (inView(PAPER_BOAT_X, PAPER_BOAT_Z, 1.27f))
            boats(g->poseTime * DT, g->p.school & TUB_LESSON);
        break;
    case EMBERFALL:
        if (inView(OLD_VALVE_X, OLD_VALVE_Z, 1.349f))
            oldValve(g, g->poseTime * DT);
        break;
    case UNDERDEEP:
        if (inView(9.4f, -12.06f, 3.871f))
            pans(g, g->poseTime * DT);
        break;
    case WINDMERE:
        if ((g->p.school & BED_LESSON) && inView(sites[APPLE_PIP].x, sites[APPLE_PIP].z, 1.294f))
            apple(g, g->poseTime * DT);
        break;
    }
}
void handLights(const Game *g) {
    const Casts *c = &g->magic;
    int hand = cuffHand(g->p.school), a = g->p.area;
    float t = g->poseTime * DT;
    if (hand >= 0) {
        V palm = handsNow[0];
        V dir = {sinf(g->face), 0, cosf(g->face)};
        Color stone = c->cooldown ? WALNUT : spellLight[hand];
        limb(add(palm, dir, -.047f), add(palm, dir, .064f), .117f, .102f, 7, BRASS_LEAF);
        ball(add(palm, dir, .097f), .071f, stone);
        if (c->spark)
            sparkle(add(palm, dir, .178f), t, .252f, spellLight[hand]);
    }
    if (c->shaft && inView(c->sx, c->sz, 3.3f)) {
        float y = surface(a, c->sx, c->sz);
        float f = clamp(c->shaft / 30.f, 0, 1);
        glowPool(a, c->sx, c->sz, 3, (int)(116 * f), 0xffbe54);
        rune(RUNE_SUN, (V){c->sx, y + .098f, c->sz}, .66f * f, false, WAX);
        for (int i = 0; i < 5; ++i) {
            float spin = i * 2 * PI / 5 + t * 1.13f;
            float radius = (2.12f + .389f * cosf(spin + t)) * f;
            float x = c->sx + cosf(spin) * radius, z = c->sz + sinf(spin) * radius;
            ball((V){x, y + .71f + .35f * sinf(spin + 2 * t), z}, .061f, 0xffffad);
        }
    }
    if (c->beacon) {
        float height = surface(a, c->bx, c->bz);
        V b = {c->bx, height + .421f + .076f * sinf(2.87f * t), c->bz};
        glowPool(a, b.x, b.z, LIGHT_POOL, 126, 0xffdb91);
        if (g->fight.lampGuard && g->fight.glow && styleReady(&g->p, LANTERN_KEEPER)) {
            // Eight little facets mark the edge of the armed reflection.
            for (int j = 0; j < 8; j++) {
                float u = j * PI / 4;
                float x = b.x + LIGHT_POOL * sinf(u), z = b.z + LIGHT_POOL * cosf(u);
                if (!solid(a, x, z, .08f))
                    dais(x, surface(a, x, z) + .081f, z, .116f, .046f, 4, 0xfff4a1);
            }
        }
        rune(RUNE_SUN, (V){b.x, height + .092f, b.z}, .479f, false, WAX);
        sparkle(b, t, .275f, 0xfffbae);
    }
    if (c->ice && !g->attack) {
        float u = (38 - c->ice) / 38.f;
        for (int j = -1; j <= 1; j++) {
            V p = handsNow[1];
            p.y += u * .431f;
            p.x += sinf(g->face + .51f * j) * u;
            p.z += cosf(g->face + .51f * j) * u;
            taper(p.x, p.y, p.z, .077f, .015f, .244f, 4, 0xadf4ff);
        }
    }
    if (c->roots) {
        float scale = clamp(fminf(ROOT_TIME - c->roots, c->roots) * .047f, .017f, 1);
        bool shelter = g->fight.rootGuard && styleReady(&g->p, GREENWRIGHT);
        float radius = g->p.school & ROOT_REACH ? 1.865f : ROOT_CIRCLE;
        for (int j = 0; j < 9; j++) {
            float u = j * 2 * PI / 9;
            float x = c->x + sinf(u) * radius, z = c->z + cosf(u) * radius;
            if (!solid(a, x, z, .08f)) {
                float height = surface(a, x, z);
                cutting((V){x, height, z}, scale * (.59f + .158f * sinf(u * 3)), sinf(u), cosf(u * 3 + t));
                if (shelter)
                    dais(x, height + .089f, z, .127f, .037f, 5, 0xfff7c1);
            }
        }
    }
    if (c->shelter)
        dais(g->p.x, surface(a, g->p.x, g->p.z) + .082f, g->p.z, .753f, .079f, 9, 0xbfee63);
}
