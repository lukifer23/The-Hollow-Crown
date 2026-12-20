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
    HIND_R,
    WRIST_L,
    WRIST_R,
    TAIL_MID,
    TAIL_FIN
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

static void frostCoat(Rig *r, bool warm, bool rare) {
    Color shades[] = {0xc5edfe, 0xfff9da, 0x94f9ff, 0x75cde5,
                      0x5988ba, 0x83aed4, 0x263f75, 0x247cad,
                      0xe88379, 0xffdfa2, 0xf4a738, 0x211f3e,
                      0xffdf57, 0xbe3734, 0x623338, warm ? 0xfffca1 : 0x343359};
    _Static_assert(COUNT(shades) == CUP + 1, "Rime colours");
    if (rare) {
        shades[GLAZE] = 0xffea92;
        shades[AZURE] = 0x595bc1;
        shades[LAPIS] = 0x402361;
        shades[GILT] = 0xffce51;
    }
    paintRig(r, shades, COUNT(shades));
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
    bool speak = (g->page == TALK && g->dialog == RIME) || g->page == AIRMAIL;
    bool eyesOpen = up > .317f && g->poseTime % 389 < 379;
    frostCoat(&body, up > .18f, g->p.feathers == ALL_PLUMES);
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

// Dragon and rider use the same articulated chest. Flapping is strongest
// during a climb. The wrist feathers trail the upper wing by half a beat.
void windDragon(const Game *g) {
    const Flight *f = &g->flight;
    float t = g->poseTime * DT, u = f->beat;
    float rise = clamp(f->climb * .113f, 0, 1);
    float glide = clamp(f->speed * .0625f - rise * .91f, 0, 1);
    float stroke = (1 - .61f * glide) * (.536f + .131f * rise);
    if (f->burst)
        stroke *= .61f;
    V feet = {g->p.x, f->altitude + (.057f + .194f * stroke) * sinf(u - 1.f), g->p.z};
    Rig r;
    frostCoat(&r, true, g->p.feathers == ALL_PLUMES);
    Joint *j = r.pose, root;
    rootJoint(&root, feet, g->p.yaw, 1);
    rotateJoint(j + DRAGON_CHEST, &root, (V){0, .84f, 0}, f->angle + .037f * sinf(u), 0, f->bank);
    float chase = sinf(1.376f * t);
    rotateJoint(j + THROAT, j + DRAGON_CHEST, (V){0, 1.03, .59},
                .107f * glide - .153f * rise + .045f * sinf(u - .94f), -.23f * f->bank,
                -.086f * f->bank);
    rotateJoint(j + SKULL, j + THROAT, (V){0, 1.73f, 1.97f}, -.116f * glide - .398f * f->angle,
                -.336f * f->bank + .091f * chase, -.4f * f->bank);
    j[LIP] = j[SKULL];
    rotateJoint(j + CHIN, j + SKULL, (V){0, 1.35, 2.22}, f->burst ? .157f : .051f, 0, 0);
    float beat = stroke * sinf(u);
    for (int k = 0; k < 2; ++k) {
        int s = k ? 1 : -1;
        rotateJoint(j + EAR_L + k, j + SKULL, (V){s * .618f, 1.923f, 1.984f}, -.176f * glide,
                    .162f * s, s * (.074f + .057f * sinf(2 * u)));
        rotateJoint(j + SAIL_L + k, j + DRAGON_CHEST, (V){.769f * s, 1.236f, .344f},
                    .073f * cosf(u), s * (glide * .196f - .08f),
                    s * (.041f + beat) - .253f * f->bank);
        rotateJoint(j + WRIST_L + k, j + SAIL_L + k, (V){2.933f * s, 1.673f, 1.153f},
                    -.164f * cosf(u - .62f), s * (.114f + .131f * glide),
                    s * (.133f + stroke * .731f * sinf(u - 1.94f)));
        rotateJoint(j + FORE_L + k, j + DRAGON_CHEST, (V){.535f * s, 1.067f, .72f},
                    .031f + .347f * glide + .127f * beat, -.073f * s, .09f * s);
        rotateJoint(j + HIND_L + k, j + DRAGON_CHEST, (V){.609f * s, 1.067f, -1.619f},
                    -.041f + .334f * glide + .086f * beat, -.054f * s, .113f * s);
    }
    rotateJoint(j + BELL_L, j + EAR_R, (V){1.139f, 2.178f, 1.809f},
                -.34f * glide - .13f * sinf(u - 1.41f), 0, -.62f * f->bank);
    int parent = DRAGON_CHEST;
    const int links[] = {HAUNCH, RUDDER, TAIL_MID, TAIL_FIN};
    for (int i = 0; i < COUNT(links); i++) {
        float wave = t * 2.246f - .73f * i;
        rotateJoint(j + links[i], j + parent, (V){0, .786f - .101f * i, -1.382f - .963f * i},
                    -.041f + .074f * sinf(wave) - .156f * f->angle,
                    .098f * cosf(wave) + .248f * f->bank, -.158f * f->bank);
        parent = links[i];
    }
    drawModel(&r, &courierBody);
    drawModel(&r, &courierSails);
    drawModel(&r, &rimeHead);
    drawModel(&r, g->poseTime % 389 < 379 ? &brightEyes : &dreaming);
    skyRider(g, j + DRAGON_CHEST);
}
