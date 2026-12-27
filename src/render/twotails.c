#include "greywood.h"

// The keeper of the night fire fitted the pair with brass collars.
// One tail points to the ground. The other is a white fork, raised.
static V postFloor(float x, float z) {
    return (V){6.3f + .75f * x, .081f, -4.70f + .75f * z};
}
static void footmark(V at, float w, float d) {
    for (int j = 0; j < 10; j++) {
        float a = PI * j * .2f, b = a + PI * .2f;
        tri(at, add(at, (V){w * sinf(a), 0, d * cosf(a)}, 1),
            add(at, (V){w * sinf(b), 0, d * cosf(b)}, 1), 0x342432);
    }
}
static void mustelid(const Frame *f, float beat, float run, float arch, float fold, float t,
                     bool high, bool light, bool iced) {
    float crouch = .196f * fold, pulse = .02f * sinf(t * 3.774f);
    float y = .418f - crouch + pulse + .069f * run * fabsf(sinf(beat));
    V rump = {0, y + .058f + .063f * fold, -.417f}, neck = {0, y + .085f + .09f * arch, .374f};
    Color coat = iced ? 0x547789 : high ? 0x406577 : 0x7c302b;
    Color plate = iced ? 0xb5ffff : light ? PALE_CINDER : WARM_COPPER;
    rod(f, rump, neck, .219f, .18f, 7, coat);
    bead(f, rump, (V){.237f, .212f, .247f}, 6, coat);
    for (int i = 0; i < 3; i++) {
        V root = between3(rump, neck, .075f + i * .186f);
        rod(f, root, add(root, (V){0, .012f, .068f}, 1), .231f, .225f, 7,
            i == 1 ? plate : shade(plate, .78f));
    }
    bead(f, neck, (V){.259f, .242f, .254f}, 7, light ? ASH_FIRE : coat);
    // Hind legs tuck forward under the spine. Forelegs reach out in
    // midair. The toe remains planted on the stroke that carries weight.
    for (int s = -1; s <= 1; s += 2) {
        for (int e = -1; e <= 1; e += 2) {
            bool front = e == 1;
            float phase = beat + (front ? 0 : PI) + s * .32f;
            float stepHeight = fmaxf(0, sinf(phase)) * run;
            float shift = cosf(phase) * run * .142f;
            V root = front ? neck : rump;
            root.x = .147f * s;
            V knee = {.187f * s, .208f + .075f * stepHeight + .075f * arch - .084f * fold,
                      e * .224f + shift * .57f};
            V foot = {.149f * s, .063f + .134f * stepHeight + arch * .146f,
                      e * .383f + shift + arch * e * .23f};
            rod(f, root, knee, .103f, .076f, 5, coat);
            rod(f, knee, foot, .066f, .046f, 5, STEP_PITCH);
            bead(f, foot, (V){.067f, .068f, .117f}, 5, plate);
        }
    }
    V cheek = add(neck, (V){0, .164f - .072f * fold, .193f}, 1);
    Frame head = joint(f, cheek, .058f * cosf(t * 2), .063f * sinf(t * 3) - .19f * fold,
                       .069f * sinf(t * 1.45f));
    bead(&head, (V){0, 0, 0}, (V){.253f, .229f, .244f}, 7, plate);
    rod(&head, (V){0, -.043f, .112f}, (V){0, -.104f, .387f}, .149f, .081f, 6, FLAX);
    bead(&head, (V){0, -.091f, .399f}, (V){.069f, .064f, .061f}, 5, PEAT);
    for (int s = -1; s <= 1; s += 2) {
        bead(&head, (V){.169f * s, .167f, -.053f}, (V){.117f, .127f, .074f}, 5, coat);
        bead(&head, (V){.17f * s, .175f, .008f}, (V){.063f, .074f, .027f}, 5, COPPER_JAW);
        bead(&head, (V){.129f * s, .019f, .192f}, (V){.072f, .062f, .04f}, 5, PEAT);
        bead(&head, (V){.124f * s, .029f, .225f}, (V){.041f, .028f, .016f}, 4, ASH_FIRE);
    }
    V elbow = add(rump, (V){.137f * sinf(t * 2.71f), high ? .365f : .185f, -.413f}, 1);
    V bend = add(elbow, (V){.143f * sinf(t * 2.71f - .53f), high ? .254f : -.076f, -.263f}, 1);
    rod(f, rump, elbow, .128f, .147f, 6, coat);
    rod(f, elbow, bend, .151f, .104f, 6, plate);
    if (high) {
        for (int s = -1; s <= 1; s += 2)
            rod(f, bend, add(bend, (V){.185f * s, .218f, -.217f}, 1), .089f, .021f, 5, PALE_CINDER);
    } else {
        V tip = add(bend, (V){.162f, -.186f, -.18f}, 1);
        rod(f, bend, tip, .095f, .068f, 6, POST_RED);
        rod(f, tip, add(tip, (V){.151f, -.03f, .156f}, 1), .07f, .025f, 5, COPPER_JAW);
    }
}
static void circleOnAsh(V at, float r, float band, Color c, int skip) {
    for (int j = 0; j < 24; j++) {
        if (skip && j % 3 == 2)
            continue;
        float a = j * PI / 12, b = a + .256f;
        V u = {sinf(a), 0, cosf(a)}, v = {sinf(b), 0, cosf(b)};
        quad(add(at, u, r - band), add(at, v, r - band), add(at, v, r), add(at, u, r), c);
    }
}
static void trackHigh(const Marten *m) {
    if (m->action != MARTEN_CROUCH && m->action != MARTEN_LEAP)
        return;
    bool fixed = m->action == MARTEN_LEAP || m->warning - m->tick <= 30;
    V aim = postFloor(m->toX, m->toZ);
    aim.y += .049f;
    circleOnAsh(aim, 1.41f * .75f, fixed ? .096f : .045f, fixed ? PALE_CINDER : 0xadbfdf, !fixed);
    // Split feathers close at the centre thirty ticks before takeoff.
    for (int s = -1; s <= 1; s += 2) {
        V heel = add(aim, (V){.48f * s, 0, 0}, 1);
        for (int e = -1; e <= 1; e += 2)
            limb(heel, add(heel, (V){.263f * s, 0, .212f * e}, 1), .054f, .031f, 4, PALE_CINDER);
    }
}
static void trackLow(const Marten *m, bool frost, bool open, float t) {
    for (int side = -1; side <= 1; side += 2) {
        V at = postFloor(1.74f * side, -2.45f);
        at.y += .03f;
        bool hot = (m->toX * side > 0 && m->action != MARTEN_LAND);
        circleOnAsh(at, .417f, .143f, hot ? COPPER_JAW : GREY_PATH, !hot);
        if (hot) {
            V top = add(at, (V){.074f * sinf(6 * t), .473f, 0}, 1);
            limb(at, top, .23f, .033f, 6, PUNCH);
            limb(at, add(top, (V){.061f, .228f, .119f}, 1), .162f, .012f, 5, ASH_FIRE);
        }
    }
    if (m->action == MARTEN_LAND)
        return;
    V from = postFloor(m->x, m->z), to = postFloor(m->toX, m->toZ);
    float angle = atan2f(m->toX - m->x, m->toZ - m->z);
    float len = dist(to.x - from.x, to.z - from.z);
    Color c = frost ? 0x92e6fc : open ? PALE_CINDER : COPPER_JAW;
    for (int i = 1; i < 10; i++) {
        if (len * i < 3.1f || len * (10 - i) < 3.5f)
            continue;
        V mid = between3(from, to, i * .1f);
        mid.y += .071f;
        Frame f = stood(mid, angle, .72f);
        for (int s = -1; s <= 1; s += 2)
            rod(&f, (V){.139f * s, 0, -.108f}, (V){0, 0, .043f}, .05f, .028f, 4, c);
    }
}

void brassMartens(const Game *g) {
    const GreyHold *h = &g->grey.hold;
    int mode = g->page == GREY_PAGE ? g->grey.mode : -1;
    bool active = mode == GREY_RUN || mode == GREY_LOST || mode == GREY_PAUSE;
    float t = g->poseTime * DT;
    if (!active) {
        bool quiet = g->p.bellows & MISLED_PACK;
        for (int i = 0; i < 2; i++) {
            float side = i ? 1 : -1;
            V at = quiet ? (V){7.2f + side * 1.11f, .027f, 7.36f} : postFloor(side * 1.247f, -.26f);
            if (!inView(at.x, at.z, 1.94f))
                continue;
            float yawSide = quiet ? -side * 1.07f : PI + side * .31f;
            Frame model = stood(at, yawSide, 1.11f);
            footmark(at, .426f, .661f);
            mustelid(&model, 0, 0, 0, quiet ? .867f : .147f, t + i, i == 1, false, false);
        }
        return;
    }
    int low = hotMarten(h);
    trackLow(h->pair + low, h->frost, h->glow, t);
    trackHigh(h->pair + (1 - low));
    if (h->root) {
        V spot = postFloor(h->rootX, h->rootZ);
        spot.y += .081f;
        circleOnAsh(spot, 1.37f * .75f, .067f, VERDIGRIS, 1);
        for (int j = 0; j < 9; j++) {
            float a = 2 * PI * j / 9;
            V root = add(spot, (V){cosf(a), 0, sinf(a)}, .814f);
            limb(root, add(root, (V){.048f, .334f + .091f * cosf(j + t * 4), .04f}, 1), .074f, .01f,
                 4, STEP_LICHEN);
        }
    }
    for (int j = 0; j < 2; j++) {
        const Marten *m = &h->pair[j];
        bool high = j != low, leaping = m->action == MARTEN_LEAP,
             running = m->action == MARTEN_CIRCLE;
        float arc = leaping ? sinf(PI * m->tick / (high ? 58.f : 80.f)) : 0;
        float bend = m->action == MARTEN_CROUCH ? clamp(m->tick * .045f, 0, 1) : 0;
        V feet = postFloor(m->x, m->z);
        feet.y += j * .005f + .006f;
        footmark(feet, .359f - arc * .121f, .468f);
        feet.y += arc * (high ? 1.42f : .225f);
        float turn = m->turned ? clamp(m->tick / 19.f, 0, 1) * PI * .69f : 0;
        Frame model = stood(feet, m->face + turn, .884f);
        float run = running ? clamp((62 - m->tick) * .14f, 0, 1) : leaping ? .511f : 0;
        mustelid(&model, m->tick * .419f, run, arc, bend, t + j, high, h->glow && !high,
                 h->frost && !high);
    }
}

void woodGuard(const Game *g) {
    const GreyHold *h = &g->grey.hold;
    V feet = postFloor(h->x, h->z);
    feet.y += .018f;
    footmark(feet, .451f, .38f);
    traveler(g, feet, h->heading);
    if (h->guard || h->dodge || h->spark) {
        Color c = h->spark                    ? ASH_FIRE
                  : h->dodge                  ? PALE_CINDER
                  : h->guard <= woodWindow(g) ? VERDIGRIS
                                              : GREY_PATH;
        for (int i = -5; i < 5; i++) {
            float a = h->heading + .248f * i, b = a + .237f;
            V u = {sinf(a), .186f, cosf(a)}, v = {sinf(b), .186f, cosf(b)};
            quad(add(feet, u, .709f), add(feet, v, .709f), add(feet, v, .859f), add(feet, u, .859f),
                 c);
        }
    }
    if (h->bow) {
        const Marten *m = h->pair + h->target;
        V end = postFloor(m->x, m->z);
        end.y += .455f;
        V start = add(feet, (V){0, .996f, 0}, 1);
        V tip = between3(start, end, 1 - h->bow / 12.f);
        limb(between3(start, tip, .747f), tip, .018f, .042f, 4, PALE_CINDER);
    }
}
