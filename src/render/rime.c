#include "rig.h"

enum {
    DRAGON_CHEST,
    HAUNCH,
    RUDDER,
    THROAT,
    SKULL,
    LIP,
    CHIN,
    EAR_L,
    EAR_R,
    BELL_L,
    SAIL_L,
    SAIL_R,
    FORE_L,
    FORE_R,
    HIND_L,
    HIND_R
};
enum {
    IVORY,
    SNOW,
    GLAZE,
    ICE,
    DUSK,
    SKY,
    LAPIS,
    AZURE,
    CORAL,
    ANTLER,
    GILT,
    INKY,
    AMBER,
    SCARLET,
    LEATHER,
    CUP
};
#include "windwyrm.h"

static float waking(const Game *g) {
    if (!(g->p.snow & WOKE_RIME))
        return 0;
    float v = clamp(1 - g->wake / 114.f, 0, 1);
    return v * v * (3 - 2 * v);
}

static void nest(Joint *root) {
    rootJoint(root, (V){26.32f, 5.13f, 42.7f}, -2.54f, 1.171f);
}

void rimeView(const Game *g) {
    Joint n;
    nest(&n);
    float up = waking(g);
    eye = transform(&n, (V){3.672f, 1.69f + .832f * up, 5.721f});
    V focus = transform(&n, (V){0, .943f + up * .945f, 1.852f});
    yaw = atan2f(focus.x - eye.x, focus.z - eye.z);
    pitch = atan2f(eye.y - focus.y, dist(eye.x - focus.x, eye.z - focus.z)) + .142f;
}

void courierDragon(const Game *g) {
    float time = g->poseTime * DT, up = waking(g);
    float lift = sinf(2.361f * time), prick = sinf(time * 3.127f);
    Rig body;
    Joint origin, *j = body.pose;
    nest(&origin);
    float range = dist(eye.x - origin.pos.x, eye.z - origin.pos.z);
    if (range > 57 || !inView(origin.pos.x, origin.pos.z, 5))
        return;
    bool speak = g->page == TALK && g->dialog == RIME;
    bool eyesOpen = up > .317f && g->poseTime % 389 < 379;
    Color shades[] = {0xc5edfe, 0xfff9da, 0x94f9ff, 0x75cde5,
                      0x5988ba, 0x83aed4, 0x263f75, 0x247cad,
                      0xe88379, 0xffdfa2, 0xf4a738, 0x211f3e,
                      0xffdf57, 0xbe3734, 0x623338, up > .18f ? 0xfffca1 : 0x343359};
    _Static_assert(COUNT(shades) == CUP + 1, "Rime colours");
    paintRig(&body, shades, COUNT(shades));
    j[DRAGON_CHEST] = origin;
    j[DRAGON_CHEST].pos.y += lift * .036f;
    for (int i = FORE_L; i <= HIND_R; ++i)
        j[i] = origin;
    j[HAUNCH] = origin;
    rotateJoint(j + RUDDER, j + HAUNCH, (V){2.518, .313, -1.61}, 0, .123f * lift, 0);

    float tilt = .581f * (1 - up) + .043f * lift;
    rotateJoint(j + THROAT, j + DRAGON_CHEST, (V){0, 1.03, .59}, tilt, .054f * up * prick, 0);
    rotateJoint(j + SKULL, j + THROAT, (V){0, 1.73, 1.97}, -.82f * tilt + .051f * up * prick,
                .137f + up * (speak ? .36f : .089f), .034f * lift - .061f * up);
    j[LIP] = j[SKULL];
    float words = (speak && g->speaking < 240) ? .121f * fabsf(sinf(time * 17.62f)) * up : 0;
    rotateJoint(j + CHIN, j + SKULL, (V){0, 1.35, 2.22}, words, 0, 0);
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        rotateJoint(j + EAR_L + k, j + SKULL, (V){.618f * s, 1.923, 1.984}, 0, .049f * s * prick,
                    s * (.13f * up - .215f + .041f * lift));
        rotateJoint(j + SAIL_L + k, j + DRAGON_CHEST, (V){.61f * s, 1.19, .321f}, 0,
                    .081f * lift * s, -s * (.075f + .067f * lift + .196f * sinf(PI * up)));
    }
    rotateJoint(j + BELL_L, j + EAR_R, (V){1.139, 2.178, 1.809}, -.136f * lift, 0, .1f * prick);
    drawModel(&body, &rimeBody);
    drawModel(&body, &rimeSails);
    drawModel(&body, &rimeHead);
    drawModel(&body, eyesOpen ? &brightEyes : &dreaming);
    contact(SPINE, origin.pos.x, origin.pos.z, 2.91f, 2.57f, 188);
    V snout = transform(j + SKULL, (V){0, 1.713f, 3.194f});
    contact(SPINE, snout.x, snout.z, 1.67f, 1.68f, 204 - up * 82);
    stats.actors++;
    if (range > 22)
        return;
    // Condensation disappears into wintry air.
    for (int i = 0; i < 7; i++) {
        float u = fmodf(time * .582f + .113f * i, 2.4f);
        if (u > 1)
            continue;
        float r = .083f * sinf(u * PI);
        V v = transform(j + SKULL,
                        (V){i % 2 ? .236f : -.236f, 1.748f + u * .604f, 3.198f + u * 1.143f});
        taper(v.x, v.y, v.z, r, r * .477f, r * 1.361f, 5, 0xd7f5ff);
    }
}
