#include "frost.h"
#if defined(__APPLE__)
#include "DFFigures.h"
#include "DFRime.h"
#endif

_Static_assert((int)COURIER_BONES <= MAX_JOINTS, "courier skeleton");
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

static float ease01(float x) {
    x = clamp(x, 0, 1);
    return x * x * (3 - 2 * x);
}

// Block a little more of the iris each frame. The point on the brow
// stays fixed in the skull's frame, even while the chin is moving.
static float rimeGaze(Joint *j, RenderAge frame, float up, float alert) {
    float open = ease01((up - .137f) * 2.21f);
#if defined(__APPLE__)
    float blink = fabsf(fmodf(frame,389.f) - 377.f);
#else
    float blink = fabsf(frame % 389 - 377.f);
#endif
    if (up > .96f)
        open *= ease01((blink - 2) / 9);
    const Joint *head = j + RIME_HEAD;
    float brow = 2.118f;
    j[RIME_LID] = *head;
    j[RIME_LID].y = scaleV(head->y, 1 - open);
    j[RIME_LID].pos = addV(head->pos, scaleV(head->y, brow * open));
    for (int k = 0; k < 2; ++k) {
        int s = k ? 1 : -1;
        float arch = -.111f * (1 - open) + (k ? alert : .37f * alert);
        rotateJoint(j + RIME_BROW_L + k, head, (V){s * .768f, 2.196f, 2.32f}, -.065f * alert, 0,
                    s * arch);
    }
    return open;
}

static void rimeEyes(Rig *r, float open) {
    drawModel(r, open < .12f ? &dreaming : &brightEyes);
    if (open >= .12f && open < .992f)
        drawModel(r, &iceLids);
}

static void restingDragon(const Game *g, Joint origin, int area, float up, bool speak) {
    float time = renderPose(g) * DT;
    float lift = sinf(2.361f * time), prick = sinf(time * 3.127f);
    Rig body;
    Joint *j = body.pose;
    float range = dist(eye.x - origin.pos.x, eye.z - origin.pos.z);
    if (range > 57 || !inView(origin.pos.x, origin.pos.z, 5))
        return;
    frostCoat(&body, up > .18f, g->p.feathers == ALL_PLUMES);
    j[DRAGON_CHEST] = origin;
    j[DRAGON_CHEST].pos.y += lift * .036f;
    for (int i = FORE_L; i <= HIND_R; ++i)
        j[i] = origin;
    j[HAUNCH] = origin;
    rotateJoint(j + RUDDER, j + HAUNCH, (V){2.518, .313, -1.61}, 0, .123f * lift, 0);

    float tilt = .581f * (1 - up) + .043f * lift;
    rotateJoint(j + THROAT, j + DRAGON_CHEST, (V){0, 1.03, .59}, tilt, .054f * up * prick, 0);
    rotateJoint(j + RIME_HEAD, j + THROAT, (V){0, 1.73, 1.97}, -.82f * tilt + .051f * up * prick,
                .137f + up * (speak ? .36f : .089f), .034f * lift - .061f * up);
    j[LIP] = j[RIME_HEAD];
    float stretch = sinf(PI * up);
    float words = .187f * stretch + ((speak && g->speaking < 240)
                                         ? .121f * fabsf(sinf(time * 17.62f)) * up * up
                                         : .015f * lift * up);
    float open = rimeGaze(j, renderPose(g), up, -.149f * stretch + .046f * prick * up);
    rotateJoint(j + CHIN, j + RIME_HEAD, (V){0, 1.35, 2.22}, words, 0, 0);
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        rotateJoint(j + EAR_L + k, j + RIME_HEAD, (V){.618f * s, 1.923, 1.984}, 0,
                    .049f * s * prick,
                    s * (.21f * up - .235f + .041f * lift + .215f * stretch * (k ? 1 : .38f)));
        rotateJoint(j + SAIL_L + k, j + DRAGON_CHEST, (V){.61f * s, 1.19, .321f}, 0,
                    .081f * lift * s, -s * (.075f + .067f * lift + .196f * sinf(PI * up)));
    }
    rotateJoint(j + BELL_L, j + EAR_R, (V){1.139, 2.178, 1.809}, -.136f * lift, 0, .1f * prick);
    if (range > 28)
        drawModel(&body, &shoreline);
    else {
#if defined(__APPLE__)
        dfFigureBeginScaled(&body,origin.pos,DFWing,2.85f);
#endif
        drawModel(&body, &rimeBody);
        drawModel(&body, &rimeSails);
        drawModel(&body, &rimeHead);
#if defined(__APPLE__)
        dfFigureEnd();
#endif
        rimeEyes(&body, open);
    }
    contact(area, origin.pos.x, origin.pos.z, 2.91f, 2.57f, 188);
    V snout = transform(j + RIME_HEAD, (V){0, 1.713f, 3.194f});
    contact(area, snout.x, snout.z, 1.67f, 1.68f, 204 - up * 82);
    stats.actors++;
    if (range > 22)
        return;
    // Condensation disappears into wintry air.
    for (int i = 0; i < 7; i++) {
        float u = fmodf(time * .582f + .113f * i, 2.4f);
        if (u > 1)
            continue;
        float r = .083f * sinf(u * PI);
        V v = transform(j + RIME_HEAD,
                        (V){i % 2 ? .236f : -.236f, 1.748f + u * .604f, 3.198f + u * 1.143f});
        taper(v.x, v.y, v.z, r, r * .477f, r * 1.361f, 5, 0xd7f5ff);
    }
}

void courierDragon(const Game *g) {
    Joint home;
    nest(&home);
    restingDragon(g, home, SPINE, waking(g), (g->page == TALK && g->dialog == RIME) || g->page == AIRMAIL);
}
// Sixteen trips. She has stopped for a minute, right across the end of the quay.
void quayRime(const Game *g) {
    Joint quay;
    rootJoint(&quay, (V){-16.4f, 0, -18.6f}, PI / 2, 1);
    restingDragon(g, quay, KINGS_REST, 1, g->page == TALK && g->dialog == RIME_QUAY);
}

// On her own cloud, at the south end. She's nearly eaten the lunch.
void isleRime(const Game *g) {
    Joint perch;
    rootJoint(&perch, (V){8.9f, -.42f + .1f * sinf(renderPose(g) * DT * .9f), -18.6f}, -PI / 2, 1);
    restingDragon(g, perch, STARLESS, 1, g->page == TALK && g->dialog == ISLE_FLIGHT);
}

// A stroke starts at the breast, then runs out through wrist and primary
// feathers. Upstroke draws them aft. At speed the whole arm sweeps back.
float courierPose(Joint *j, const Game *g) {
    const Flight *f = &g->flight;
    float t = renderPose(g) * DT, u = f->beat;
    float rise = clamp(f->climb * .113f, 0, 1);
    float fast = ease01((f->speed + .5f) / 20.f);
    float glide = fast * (1 - .84f * rise);
    float dive = ease01(f->angle * 3.25f);
    RenderAge takeoff=f->takeoff, burst=f->burst;
#if defined(__APPLE__)
    takeoff+=appleDisplay.air.takeoff;
    burst+=appleDisplay.air.burst;
#endif
    float stretch = ease01(takeoff / 53.f);
#if defined(__APPLE__)
    float thrust = dfRimeThrust(burst, appleDisplay.air.carriedThrust);
#else
    float thrust = ease01(burst / 16.f) * ease01((105 - burst) / 16.f);
#endif
    float stroke = (1 - .74f * glide) * (.541f + .168f * rise) * (1 - .4f * thrust);
    V feet = {g->p.x, f->altitude + (.057f + .194f * stroke) * sinf(u - 1.f), g->p.z};
    Joint root;
    rootJoint(&root, feet, g->p.yaw, 1);
    rotateJoint(j + DRAGON_CHEST, &root, (V){0, .84f, 0}, f->angle + .037f * sinf(u), 0, f->bank);
    float chase = sinf(1.376f * t);
    rotateJoint(j + THROAT, j + DRAGON_CHEST, (V){0, 1.03, .59},
                .107f * glide - .153f * rise + .045f * sinf(u - .94f), -.23f * f->bank,
                -.086f * f->bank);
    rotateJoint(j + RIME_HEAD, j + THROAT, (V){0, 1.73f, 1.97f}, -.116f * glide - .398f * f->angle,
                -.336f * f->bank + .091f * chase, -.4f * f->bank);
    j[LIP] = j[RIME_HEAD];
    rotateJoint(j + CHIN, j + RIME_HEAD, (V){0, 1.35, 2.22}, .035f + .12f * thrust + .028f * rise,
                0, 0);
    float beat = stroke * sinf(u);
    float wind = stroke * cosf(u);
    float trail = sinf(u - 1.29f) * stroke;
    float recover = sinf(u - 2.03f) * stroke;
    float brake = (1 - fast) * (1 - stretch) + .24f * fabsf(f->bank);
    for (int k = 0; k < 2; ++k) {
        int s = k ? 1 : -1;
        rotateJoint(j + EAR_L + k, j + RIME_HEAD, (V){s * .618f, 1.923f, 1.984f}, -.176f * glide,
                    .162f * s, s * (.074f + .057f * sinf(2 * u)));
        float inside = -s * f->bank;
        rotateJoint(j + SAIL_L + k, j + DRAGON_CHEST, (V){.769f * s, 1.236f, .344f}, .154f * wind,
                    s * (.208f * glide - .132f + .121f * wind + .119f * inside),
                    s * (.048f + beat + .116f * inside));
        rotateJoint(j + WRIST_L + k, j + SAIL_L + k, (V){2.933f * s, 1.673f, 1.153f},
                    -.213f * wind + .105f * brake, s * (.072f + .163f * glide + .267f * wind),
                    s * (.103f + .622f * trail - .11f * inside));
        rotateJoint(j + PINION_L + k, j + WRIST_L + k, (V){3.967f * s, 1.54f, .88f},
                    -.142f * trail + .06f * brake, s * (.047f + .121f * glide + .175f * wind),
                    s * (.053f + .528f * recover - .079f * dive + .157f * inside));
        // Draw the wrists up under the chest. The back feet hang down
        // on approach, extend into the slipstream in a fast dive.
        float tuck = clamp(.851f * fast + .201f * dive + .098f * rise, 0, 1);
        float delay = .094f * trail + s * .124f * f->bank;
        rotateJoint(j + FORE_L + k, j + DRAGON_CHEST, (V){.535f * s, 1.067f, .72f},
                    .145f + .482f * tuck + delay - .279f * stretch, -.073f * s,
                    s * (.1f - .188f * tuck));
        rotateJoint(j + TALON_L + k, j + FORE_L + k, (V){.976f * s, .266f, .361f},
                    -.275f - .401f * tuck + .18f * wind + .26f * stretch, -.107f * s, -.12f * s);
        rotateJoint(j + HIND_L + k, j + DRAGON_CHEST, (V){.609f * s, 1.067f, -1.619f},
                    -.114f + .582f * tuck - delay, -.066f * s, s * (.106f + .113f * brake));
        rotateJoint(j + HOCK_L + k, j + HIND_L + k, (V){.811f * s, .166f, -1.113f},
                    -.517f + .223f * tuck + .104f * stretch + .118f * recover,
                    s * (.11f * brake + .043f * beat), s * .082f);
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
    // Spread the outer fan in a turn. All seven vanes share one base.
    for (int k = 0; k < 2; ++k) {
        int s = k ? 1 : -1;
        float open = .366f * brake - .163f * glide - .082f * dive + .076f * recover;
        rotateJoint(j + FAN_L + k, j + TAIL_FIN, (V){0, .509f, -4.67f},
                    .167f * brake + s * .272f * f->bank, -s * open, s * .102f * wind);
    }
    return rimeGaze(j, renderPose(g), 1, f->bank * .16f);
}

void windDragon(const Game *g) {
    Rig r;
    frostCoat(&r, true, g->p.feathers == ALL_PLUMES);
    float open = courierPose(r.pose, g);
#if defined(__APPLE__)
#ifdef DF_REPLAY_AUDIT
    appleDisplay.flight.type=2;
    for (int i=0;i<2;++i)
        appleDisplay.flight.wing[i]=transform(r.pose+PINION_L+i,(V){i ? 5.834f : -5.834f,1.346f,.471f});
#endif
    bool coat=dfRimeCoat(g,r.pose);
    dfFigureBeginScaled(&r,r.pose[DRAGON_CHEST].pos,DFWing,2.85f);
    if (!coat)
#endif
    {
        drawModel(&r, &courierBody);
        drawModel(&r, &courierSails);
    }
    drawModel(&r, &rimeHead);
#if defined(__APPLE__)
    dfFigureEnd();
#endif
    rimeEyes(&r, open);
    skyRider(g, r.pose + DRAGON_CHEST);
}
