#include "farwood.h"
#include "petlook.h"

// Keep the warnings on the ground. Long diagonals end at the exact point
// the charge is committed to. A hook which still tracks the player is dotted.
static void ovalMark(V p, float r, float width, Color c) {
    for (int i = 0; i < 20; ++i) {
        float a = i * PI * .1f, b = (i + 1) * PI * .1f;
        V u = {sinf(a), 0, cosf(a)}, v = {sinf(b), 0, cosf(b)};
        quad(add(p, u, r), add(p, v, r), add(p, v, r - width), add(p, u, r - width), c);
    }
}
static void dash(V a, V b, float r, Color c) {
    V v = unit((V){b.z - a.z, 0, a.x - b.x});
    quad(add(a, v, -r), add(a, v, r), add(b, v, r), add(b, v, -r), c);
}
static void field(const Game *g) {
    const HedgeFight *d = &g->hedge;
    for (int i = -1; i <= 1; i += 2) {
        box3(i * 6.376f, .012f, 3, .247f, .17f, 4.89f, STEP_BARK);
        for (int j = -4; j <= 4; j++) {
            V p = {6.367f * i, .19f, 3 + j * 1.033f};
            limb(p, add(p, (V){i * .191f, .33f, .119f}, 1), .146f, .038f, 5,
                 j % 3 ? STEP_FERN : STEP_CREAM);
        }
        box3(0, .009f, 2.742f + 4.426f * i, 6.11f, .122f, .16f, STEP_HEART);
    }
    float drift = walkingRoot(d);
    Color wood = d->frost ? 0x6ed9f1 : 0xbb672f;
    for (int i = -2; i <= 2; i++) {
        float x = drift + i * .519f;
        box3(x, .016f, 3.265f, .252f, .063f, 3.41f, shade(wood, .78f + .094f * (i + 2)));
        if (i == -2 || i == 2)
            box3(x + i * .089f, .061f, 3.265f, .052f, .031f, 3.39f, STEP_CREAM);
    }
    int dir = slidingRoot(d) > 0 ? 1 : -1;
    for (int i = -2; i <= 2; i++) {
        V p = {drift, .104f, 3.265f + i * 1.306f};
        if (d->frost) {
            for (int k = 0; k < 3; k++) {
                V v = {cosf(k * PI / 3), 0, sinf(k * PI / 3)};
                dash(add(p, v, -.419f), add(p, v, .419f), .061f, STEP_CREAM);
            }
            continue;
        }
        for (int j = -1; j <= 1; j += 2) {
            V end = add(p, (V){-.54f * dir, 0, j * .28f}, 1);
            dash(end, add(p, (V){.208f * dir, 0, 0}, 1), .067f, STEP_CREAM);
            if (d->watch == WATCH_REST && d->age < 32)
                dash(add(end, (V){.53f * dir, 0, 0}, 1), add(p, (V){.738f * dir, 0, 0}, 1), .061f,
                     STEP_WAX);
        }
    }
    if (d->guards && (d->watch == WATCH_SETTLE || d->watch == WATCH_RUN)) {
        V p = {d->fromX, .132f, d->fromZ + 3}, q = {d->toX, .132f, d->toZ + 3};
        float hit = d->watch == WATCH_SETTLE ? d->age / (g->opt.mode ? 56.f : 80.f) : 1;
        V side = unit((V){p.z - q.z, 0, q.x - p.x});
        for (int i = -1; i <= 1; i += 2)
            dash(add(p, side, i * 1.057f), add(q, side, i * 1.057f), .064f, STEP_RED);
        dash(p, q, .096f, 0xff7338);
        ovalMark(q, 1.12f, .112f, STEP_RED);
        V a = between3(p, q, hit);
        a.y += .027f;
        dash(add(a, side, -1), add(a, side, 1), .112f, STEP_CREAM);
    }
    V arch = {d->archX, .162f, 6.59f};
    if (d->cords && d->drawTime <= 104) {
        V aim = {d->aimX, .162f, 3 + d->aimZ};
        bool lock = d->drawTime <= 54;
        if (lock || (g->p.quay & PENNANT_ON)) {
            int j = lock ? 1 : 14;
            for (int i = 0; i < j; i++)
                dash(between3(arch, aim, (float)i / j),
                     between3(arch, aim, (i + (lock ? 1 : .62f)) / j), .068f,
                     lock ? 0xff7994 : STEP_CREAM);
        }
        ovalMark(aim, .51f, .061f, STEP_CREAM);
        ovalMark(aim, .63f + .008f * d->drawTime, .101f, lock ? STEP_RED : STEP_WAX);
    }
}
static void elbow(V shoulder, V hand, float spread) {
    V m = between3(shoulder, hand, .53f);
    m.y -= .271f;
    m.x += spread;
    limb(shoulder, m, .148f, .089f, 6, STEP_HEART);
    // Stop inside the cuff. Two end caps at the knuckles flicker on turns.
    limb(m, between3(m, hand, .77f), .121f, .139f, 6, STEP_BARK);
    limb(between3(m, hand, .688f), hand, .153f, .168f, 6, STEP_WAX);
}
static void keeperBow(V at, V axis, V side, float draw) {
    V bow = add(at, axis, .818f);
    V string = add(at, axis, .566f - .38f * draw);
    string.y += .202f * draw;
    V tip = add(bow, axis, .134f);
    tip.y -= .143f * draw;
    for (int i = -1; i <= 1; i += 2) {
        V shoulder = add(at, side, i * .314f);
        elbow(shoulder, i == -1 ? bow : string, .16f * i * side.x);
        V middle = add(add(bow, side, .655f * i), axis, -.058f);
        V edge = add(add(bow, side, .964f * i), axis, -.27f + .089f * draw);
        middle.y += .216f * i;
        edge.y += .35f * i;
        limb(bow, middle, .077f, .055f, 5, 0xfa5f49);
        limb(middle, edge, .061f, .04f, 5, STEP_WAX);
        linkBeam(edge, string, .019f, .018f, 4, STEP_CREAM);
    }
    if (draw > 0)
        limb(string, tip, .032f, .079f, 5, 0xffebc1);
}
static void keeperShield(V at, V axis, V side, float open) {
    V front = add(at, axis, .553f);
    front.y -= .52f * open;
    for (int i = -1; i <= 1; i += 2) {
        V hand = add(front, side, i * (.417f + open * .603f));
        elbow(add(at, side, i * .439f), hand, .184f * i * side.x);
        V r = add(hand, axis, .096f);
        V a = add(r, side, -.397f), b = add(r, side, .397f);
        V lo = add(hand, (V){0, -.91f, 0}, 1), up = add(hand, (V){0, .917f, 0}, 1);
        V rim[6] = {lo, add(a, (V){0, -.456f, 0}, 1), add(a, (V){0, .58f, 0}, 1),
                    up, add(b, (V){0, .58f, 0}, 1),   add(b, (V){0, -.456f, 0}, 1)};
        V navel = add(r, axis, .214f);
        for (int j = 0; j < 6; j++) {
            tri(rim[j], rim[(j + 1) % 6], navel, j % 2 ? 0x266657 : 0x367b5b);
            linkBeam(rim[j], rim[(j + 1) % 6], .043f, .043f, 4, 0xaecb59);
        }
        limb(lo, up, .064f, .098f, 5, STEP_BARK);
        limb(navel, add(navel, axis, .28f), .145f, .013f, 6, STEP_CREAM);
    }
}
static void keeperTree(const Game *g, const HedgeFight *d, V at, int archer) {
    int count = archer ? d->cords : d->guards;
    int flinch = archer ? d->shock : d->flash;
    if (!count && !flinch)
        return;
    bool ready = barkOpen(d, archer);
    bool marked = !archer && d->watch == WATCH_SETTLE;
    bool charging = !archer && d->watch == WATCH_RUN;
    bool nock = archer && d->drawTime <= 104;
    V aim = nock                 ? (V){d->aimX, 0, 3 + d->aimZ}
            : marked || charging ? (V){d->toX, 0, 3 + d->toZ}
                                 : (V){d->x, 0, d->z + 3};
    float a = atan2f(aim.x - at.x, aim.z - at.z);
    V axis = {sinf(a), 0, cosf(a)}, side = {axis.z, 0, -axis.x};
    float run = charging                                                             ? 1
                : (!archer && d->watch == WATCH_FOLLOW && g->foot.mode != STEP_GATE) ? .48f
                                                                                     : 0;
    float t = DT * g->poseTime;
    float step = charging ? d->age * .264f : t * 6.05f;
    float pull = flinch ? .31f * clamp(flinch * .038f, 0, 1) : 0;
    float bow = marked ? -.263f : charging ? .238f : 0;
    float release = count ? 0 : 1 - easy(8, 76, flinch);
    float h = (archer ? 1.459f : 1.331f) + .051f * sinf(t * 4) - pull - .31f * fabsf(bow) -
              .086f * run * fabsf(cosf(step));
    V heart = add(at, axis, bow - pull);
    heart.y += h;
    V base = add(at, (V){0, .578f, .017f}, 1);
    V head = add(heart, (V){0, archer ? .576f : .728f, 0}, 1);
    if (release) {
        // Free of the order, the roots remember which way they were going.
        at = add(at, side, (archer ? -1 : 1) * release * 2);
        base = add(base, side, (archer ? -1 : 1) * release * 2);
        heart = add(heart, side, (archer ? -1 : 1) * release * 2);
        head = add(head, side, (archer ? -1 : 1) * release * 2);
    }
    ovalMark(at, archer ? .61f : .78f, .492f, 0x413040);
    for (int i = -1; i <= 1; i += 2) {
        V toe = add(add(at, side, i * .395f), axis, i * .396f * run * cosf(step));
        toe.y += .338f * run * fmaxf(0, i * sinf(step));
        V knee = add(add(between3(toe, base, .595f), side, i * .207f), axis, .206f);
        limb(toe, knee, .132f, .167f, 5, STEP_BARK);
        limb(knee, base, .168f, .212f, 5, STEP_HEART);
        for (int j = -1; j <= 1; j++)
            limb(toe, add(add(toe, axis, .418f), side, j * .183f), .109f, .032f, 4, 0x996138);
        V twig = add(add(head, side, i * (archer ? .31f : .497f)), axis, -.102f);
        twig.y += archer ? .571f : .306f;
        limb(head, twig, .136f, .064f, 5, STEP_HEART);
        for (int j = -1; j <= 1; j++) {
            V top = add(twig, side, j * .238f);
            top.y += .379f + .118f * sinf(t + j);
            limb(twig, top, .082f, .013f, 4, archer ? 0xe0812c : STEP_LICHEN);
        }
    }
    limb(base, heart, .26f, archer ? .287f : .449f, 8, 0xb16a41);
    limb(heart, head, archer ? .294f : .449f, .271f, 8, STEP_BARK);
    V chin = add(head, (V){0, -.193f, 0}, 1);
    V top = add(head, (V){0, .28f, 0}, 1);
    limb(chin, top, .253f, .423f, 8, 0xc0764c);
    limb(top, add(top, (V){0, .156f, 0}, 1), .532f, .357f, 8, archer ? 0xe65b27 : STEP_FIR);
    for (int i = -1; i <= 1; i += 2) {
        V pupil = add(add(head, axis, .352f), side, i * .134f);
        pupil.y += .073f;
        limb(pupil, add(pupil, (V){i * .066f, ready ? .024f : .148f, 0}, 1), .068f, .058f, 5,
             marked || nock ? STEP_RED : STEP_CREAM);
    }
    if (!count)
        return;
    for (int i = 0; i < count; i++) {
        V p = add(heart, side, (i ? 1 : -1) * (archer ? .226f : .33f));
        limb(add(p, (V){0, -.364f, 0}, 1), add(p, (V){0, .461f, 0}, 1), .115f, .119f, 6, 0x9b2030);
        V buckle = add(p, axis, .317f);
        limb(buckle, add(buckle, (V){0, .224f, 0}, 1), .142f, .183f, 6,
             ready ? STEP_WAX : STEP_PITCH);
    }
    if (archer)
        keeperBow(heart, axis, side, clamp((104 - d->drawTime) / 76.f, 0, 1));
    else
        keeperShield(heart, axis, side, ready ? 1 : 0);
    V mark = add(at, (V){0, .111f, 0}, 1);
    bool maul = marked && d->age >= 24 && !d->flash && g->p.weapon == MAUL;
    if (ready || maul) {
        float range = dist(d->x - at.x, d->z + 3 - at.z);
        ovalMark(mark, 1.113f, .112f, STEP_WAX);
        if (range <= woodReach(&g->p))
            ovalMark(mark, 1.257f, .062f, STEP_CREAM);
    }
    if (ready && d->glow)
        for (int j = 0; j < 6; j++) {
            float v = j * PI / 3;
            V axis2 = {cosf(v), 0, sinf(v)};
            limb(add(head, axis2, .649f), add(head, axis2, .936f), .079f, .011f, 4, STEP_WAX);
        }
}
static void thicketHands(const Game *g) {
    const HedgeFight *d = &g->hedge;
    V p = {d->x, .122f, d->z + 3};
    V aim = {sinf(d->face), 0, cosf(d->face)};
    ovalMark(p, .418f, .404f, 0x332533);
    if (g->p.tallrain & SHOES_ON)
        ovalMark(p, .491f, .059f, STEP_WAX);
    traveler(g, p, d->face);
    if (!g->p.weapon && !d->guard && !d->cast && !d->dodge) {
        // Two short handles and an iron hook. Even an unarmed traveler
        // can catch the straps with the keeper's own pruning knife.
        V a = handsNow[1];
        float arc = d->swung ? sinf((16 - d->swung) * (PI / 16)) : 0;
        V b = add(add(a, aim, .411f + arc * .23f), (V){0, .46f - .601f * arc, 0}, 1);
        limb(a, b, .042f, .063f, 6, STEP_HEART);
        V end = add(b, aim, .273f);
        limb(b, end, .082f, .061f, 6, STEP_CREAM);
        limb(end, add(end, (V){0, -.187f, 0}, 1), .071f, .007f, 6, STEP_CREAM);
    }
    if (d->bolt) {
        float u = (14 - d->bolt) / 14.f;
        V end = d->aim ? (V){d->archX, 1.45f, 6.59f} : (V){d->shieldX, 1.35f, d->shieldZ + 3};
        V head = between3(handsNow[0], end, u);
        limb(between3(handsNow[0], end, clamp(u - .15f, 0, 1)), head, .038f, .02f, 5, STEP_CREAM);
        ball(head, .087f, STEP_WAX);
    }
    if (d->vine) {
        for (int j = 0; j < 7; ++j) {
            float a = 2 * PI * j / 7;
            V r = {sinf(a), 0, cosf(a)};
            V v = add(p, r, .574f);
            V tip = add(add(v, r, .308f), (V){0, .431f, 0}, 1);
            limb(v, tip, .089f, .041f, 5, STEP_FERN);
            tri(tip, add(tip, (V){.139f, .207f, 0}, 1), add(tip, (V){-.19f, .294f, .04f}, 1),
                0x9ae96b);
        }
    }
    if (d->cast || d->parry || d->stun) {
        float u = 1 - (d->parry ? d->parry / 21.f : d->stun ? d->stun / 17.f : d->cast / 17.f);
        Color color = d->stun                   ? 0xff5937
                      : d->parry                ? STEP_CREAM
                      : d->school == ICE_HAND   ? 0x77e5ff
                      : d->school == GREEN_HAND ? STEP_FERN
                                                : STEP_WAX;
        for (int i = 0; i < 7; ++i) {
            V r = {sinf(i * 2 * PI / 7), .44f, cosf(i * 2 * PI / 7)};
            V from = {p.x, 1.23f, p.z};
            limb(add(from, r, .246f + .71f * u), add(from, r, .563f + u), .046f, .004f, 4, color);
        }
    }
    if (d->shot) {
        V tip = {d->shotX, 1.145f, 3 + d->shotZ}, dir = {d->vx, 0, d->vz};
        V tail = add(tip, dir, -.957f);
        limb(tail, tip, .051f, .091f, 5, 0xff4145);
        limb(tip, add(tip, dir, .257f), .164f, .011f, 6, STEP_CREAM);
        ovalMark((V){tip.x, .201f, tip.z}, .224f, .124f, STEP_RED);
    }
    // The catch lens gives a wider timing window at the cost of reach.
    if (g->p.sundrift & LENS_FITTED) {
        V a = handsNow[1], b = add(a, aim, -.162f);
        limb(a, b, .108f, .13f, 7, STEP_WAX);
        ball(b, .114f, 0x79dcff);
    }
    if (d->guard) {
        p.y = .21f;
        ovalMark(p, .72f, .066f, STEP_CREAM);
        if (d->guard <= woodWindow(g))
            ovalMark(p, .81f + .5f * (1 - d->guard / (float)woodWindow(g)), .104f, 0x66fff8);
    }
}
void keeperPosts(const Game *g) {
    // They wait for orders at the two posts. On later visits both are
    // off duty, holding their bows and shields for practice only.
    const HedgeFight standing = {
        .x = 0, .z = -13, .drawTime = 200, .guards = 2, .cords = 2, .watch = WATCH_FOLLOW};
    for (int i = 0; i < 2; ++i)
        keeperTree(g, &standing, (V){i ? 3.925f : -3.925f, .082f, -5.508f}, i);
}
void keeperView(const Game *g) {
    eye = (V){0, 15.11f, -6.02f};
    pitch = 1.083f;
    yaw = 0;
    day = .86f;
    lensScale = 1.021f;
    setSightline();
    const HedgeFight *d = &g->hedge;
    field(g);
    keeperTree(g, d, (V){d->shieldX, .121f, 3 + d->shieldZ}, 0);
    keeperTree(g, d, (V){d->archX, .121f, 6.59f}, 1);
    if (g->p.pets & WALKIES) {
        V p = {-7.42f, .299f, 3.9f};
        taper(p.x, .019f, p.z, 1.045f, .958f, .274f, 9, STEP_BARK);
        stats.actors++;
        bigDog(&(Sitter){.at = p,
                         .t = g->poseTime * DT,
                         .turn = atan2f(d->archX - p.x, 6.59f - p.z),
                         .size = .82f,
                         .mood = d->pet ? AT_HEEL : SIT_DOG,
                         .look = NOWHERE,
                         .who = OUT_WITH_YOU});
        if (d->pet)
            farstepTracks((V){p.x, .129f, p.z - 1.9f}, .953f, STEP_WAX);
    }
    thicketHands(g);
}
