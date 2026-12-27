#include "farwood.h"

// A gilt bell tied to the after rail. The narrow end is turned back
// towards the helmsman. Only the inspection view needs the inner flare.
static void curvedHorn(V at, float scale, bool close) {
    V a = add(at, (V){.017f, .41f, .57f}, scale), b = add(at, (V){0, .172f, .196f}, scale);
    V c = add(at, (V){-.078f, .203f, -.181f}, scale),
      d = add(at, (V){-.376f, .473f, -.566f}, scale);
    int n = close ? 12 : 6;
    linkBeam(a, b, .038f * scale, .077f * scale, n, STEP_WAX);
    linkBeam(b, c, .082f * scale, .132f * scale, n, STEP_RED);
    linkBeam(c, d, .124f * scale, .299f * scale, n, 0xf09b35);
    V v = unit((V){d.x - c.x, d.y - c.y, d.z - c.z});
    V rim = add(d, v, .086f * scale);
    limb(d, rim, .312f * scale, .329f * scale, n, STEP_CREAM);
    // Draw the lip from the outside in. The bell has a dark throat.
    if (close) {
        limb(rim, add(rim, v, .019f * scale), .279f * scale, .28f * scale, 12, 0x8b3f22);
        limb(add(rim, v, .018f * scale), add(rim, v, .024f * scale), .144f * scale, .143f * scale,
             10, STEP_PITCH);
        limb(a, add(a, (V){-.044f, .055f, .061f}, scale), .061f * scale, .079f * scale, 7,
             STEP_CREAM);
        for (int i = -1; i <= 1; i += 2) {
            V lo = add(at, (V){i * .091f, -.13f, .052f}, scale);
            V hi = add(at, (V){-.025f, .282f, .022f}, scale);
            limb(lo, hi, .022f * scale, .026f * scale, 5, STEP_RED);
        }
    }
}
void signalHorn(bool close) {
    // 72 triangles on deck, including the lashing.
    box3(5.94f, .987f, -10.86f, .14f, .126f, .21f, 0x9c2731);
    curvedHorn((V){5.96f, 1, -10.86f}, 1, close);
}
static void sprig(V stem, V tip, float r, Color col) {
    V a = between3(stem, tip, .47f);
    V b = {a.x - r, a.y + .052f * r, a.z - .19f * r}, c = {a.x + r, a.y, a.z + .19f * r};
    a.y += .372f * r;
    tri(stem, b, a, col);
    tri(a, b, tip, shade(col, 1.1f));
    tri(stem, a, c, shade(col, .77f));
    tri(a, tip, c, shade(col, .88f));
}
void farstepTwig(V p, float s, float t, float walk, bool sneeze, bool returning) {
    float fwd = returning ? 1 : -1;
    // The youngest tree has only two roots long enough to stand on.
    // A shiver travels from its trunk to the three leaves above its face.
    float lift = walk * fabsf(sinf(t)), a = fmodf(t, 8.7f);
    float sn = sneeze ? sinf(PI * clamp((a - 6.68f) * 2.74f, 0, 1)) -
                            .44f * sinf(PI * clamp((a - 5.87f) * 1.24f, 0, 1))
                      : 0;
    V hip = add(p, (V){.057f * sinf(t), .493f + .056f * lift, -.04f * fwd * sn}, s);
    V nose =
        add(hip, (V){.063f * cosf(t), .517f - .19f * sn - .047f * cosf(t * 2), .23f * fwd * sn}, s);
    V top = add(nose, (V){0, .192f, 0}, s);
    limb(hip, nose, .138f * s, .227f * s, 7, 0xad5e39);
    limb(nose, top, .227f * s, .198f * s, 7, 0xc87737);
    for (int i = -1; i <= 1; i += 2) {
        float step = i * sinf(t) * walk;
        V toe = add(
            p, (V){i * .166f, .042f + .151f * fmaxf(0, step), -.193f * fwd * i * walk * cosf(t)},
            s);
        V knee = between3(toe, hip, .457f);
        knee.x += .062f * i * s;
        knee.z += .081f * fwd * s;
        limb(toe, knee, .064f * s, .089f * s, 5, STEP_BARK);
        limb(knee, hip, .085f * s, .112f * s, 5, STEP_HEART);
        for (int j = -1; j <= 1; j++)
            limb(toe, add(toe, (V){.116f * j, 0, fwd * (.23f - .046f * j * j)}, s), .054f * s,
                 .019f * s, 4, 0xc47d39);
        V hand = add(
            hip, (V){.418f * i, .39f + i * .159f * sinf(t * 2) - .246f * sn, -.102f * fwd * step},
            s);
        limb(between3(hip, nose, .4f), hand, .083f * s, .029f * s, 5, 0xb05729);
        sprig(hand, add(hand, (V){i * .109f, .236f, .041f * fwd}, s), .106f * s, STEP_LICHEN);
        V eyeAt = add(nose, (V){.102f * i, .036f, .193f * fwd}, s);
        float open = sn > .6f || a < .125f ? .007f : .046f;
        limb(add(eyeAt, (V){-.027f, -open, 0}, s), add(eyeAt, (V){.027f, open, 0}, s), .036f * s,
             .041f * s, 6, STEP_PITCH);
        if (open > .02f)
            ball(add(eyeAt, (V){.02f, .031f, .039f * fwd}, s), .014f * s, STEP_CREAM);
    }
    limb(add(nose, (V){0, -.039f, .161f * fwd}, s), add(nose, (V){.023f, -.058f, .325f * fwd}, s),
         .071f * s, .042f * s, 6, 0xf1a339);
    for (int i = -1; i <= 1; i++) {
        float angle = .83f * i + .25f * cosf(t * 2 + i) + .35f * sn;
        V q = add(top,
                  (V){.618f * sinf(angle), .58f * cosf(angle), fwd * (-.166f * sn + .087f * i)}, s);
        sprig(top, q, s * .168f, i == 0 ? 0xf7cd36 : i == 1 ? 0x4dda50 : 0xa8da39);
    }
    if (sn > .14f)
        for (int i = -2; i <= 2; i++)
            ball(add(nose,
                     (V){sn * .165f * i, -.17f + .061f * sinf(5 * a + i),
                         fwd * (.33f + sn * .19f * (i + 3))},
                     s),
                 .031f * sn * s, STEP_CREAM);
}
// Each giant lifts one foot as the other takes its weight. Let them
// pass behind the firs on the shelf, on their way out over the sound.
static void longProcession(float t) {
    for (int i = 0; i < 8; i++) {
        float radius = 42 + i % 2 * 3.9f, angle = i * PI * .25f + t * .028f;
        V at = {radius * sinf(angle), -2, radius * cosf(angle)};
        if (!inView(at.x, at.z, 10))
            continue;
        V along = {cosf(angle), 0, -sinf(angle)};
        float step = .763f * t + i * 3.5f;
        V hip = add(at, (V){0, 1, 0}, 6.1f + .58f * fabsf(sinf(step)));
        V neck = add(hip, (V){0, 1, 0}, 7.42f);
        V shoulder = between3(hip, neck, .721f);
        for (int s = -1; s <= 1; s += 2) {
            float f = s * sinf(step);
            // During stance the heel turns back at the same rate that
            // the body advances, leaving the toes planted in the sound.
            float u = fmodf(step / PI + (s < 0), 2);
            float lead = u > 1 ? 1.5f - u : easy(0, 1, u) - .5f;
            float a = angle + .028f * PI * lead / .763f;
            float radial = radius + s * 1.18f;
            V heel = {radial * sinf(a), at.y - .12f + 3.08f * fmaxf(0, f), radial * cosf(a)};
            V forward = {cosf(a), 0, -sinf(a)};
            V knee = add(between3(hip, heel, .62f), along, 1.53f);
            knee.x += s * 1.62f * sinf(angle);
            knee.z += s * 1.62f * cosf(angle);
            linkBeam(hip, knee, 1.2f, .806f, 5, 0x73493c);
            limb(knee, heel, .77f, 1.02f, 5, STEP_BARK);
            for (int j = -1; j <= 1; j++) {
                V foot = add(heel, forward, 1.77f);
                foot.x += j * 1.01f * sinf(a);
                foot.z += j * 1.01f * cosf(a);
                limb(heel, foot, .64f, .05f, 4, STEP_HEART);
            }
            V tip = add(shoulder, along, s * 4.f + .52f * f);
            tip.y += 2.43f + 1.18f * f;
            limb(shoulder, tip, .571f, .321f, 6, STEP_BARK);
            farstepFir(tip, 5.55f, 2.627f, 2, 6, STEP_CROWN);
        }
        limb(hip, neck, 1.78f, 1.08f, 6, STEP_BARK);
        farstepFir(add(neck, (V){0, -4, 0}, 1), 14 + i % 4 * 1.2f, 5.289f, 4, 8,
                   i % 2 ? STEP_CROWN : STEP_FIR);
        limb(shoulder, add(shoulder, (V){0, .52f, 0}, 1), 1.364f, 1.337f, 6, STEP_WAX);
    }
}
static void forty(unsigned k, float t) {
    // Thirty-nine old cuts. The fortieth, still pale inside, is shorter.
    box3(-.855f, .124f, 14.742f, .052f, .089f, .016f, STEP_WAX);
    farstepTwig((V){-1.72f, 0, 14.47f}, 1, t * 1.8f, 0, true, true);
    contact(FARSTEP, -1.72f, 14.47f, .367f, .268f, 162);
    if (k & HORN_TRAIL)
        curvedHorn((V){.03f, 1.111f, 14.37f}, .96f, true);
    if (k & HEEL_TRAIL)
        for (int i = 0; i < 20; i++) {
            float at = -7 + i * 1.059f;
            farstepTracks((V){(i % 2 ? -.22f : .22f) + .39f * sinf(at * .76f), .037f, at}, .736f,
                          STEP_CREAM);
        }
}
void farstepLife(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.farstep;
    longProcession(t);
    if (k & TREE_ACROSS) {
        forty(k, t);
        V a = {4.867f, .05f, -18.28f}, b = {5.243f, .138f, -18.19f};
        tri(a, b, (V){5.087f, .024f, -18.57f}, STEP_CREAM);
        tri(a, b, (V){5.16f, .022f, -18.02f}, 0xeb8b6d);
    } else {
        farstepTwig((V){5.1f, 0, -18}, 1.19f, t * 1.83f, 0, true, false);
        contact(FARSTEP, 5.1f, -18, .432f, .334f, 162);
    }
    for (int i = 0; i < 3; i++)
        if (k & (HEEL_SKETCH << i)) {
            const Site *site = sites + HEEL_ROCK + i;
            farstepTracks((V){site->x + .634f, .031f, site->z - 1.172f}, .619f, STEP_CREAM);
        }
    if (k & FOUND_NUT)
        for (int i = 0; i < 3; i++) {
            float a = i * 2.07f + t;
            ball((V){22 + .378f * sinf(a), 1.01f + .1f * sinf(3 * t + i), 22.51f + .38f * cosf(a)},
                 .047f, STEP_WAX);
        }
    figure(g, (Guest){4, 3, 5, 3, 4, MOSSCLOAK}, (V){-5.1f, 0, -18}, PI - .28f,
           g->page == TALK && g->dialog == HESTER ? 0 : 4, HESTER);
}
static void lookAtGap(V from, V to) {
    eye = from;
    yaw = atan2f(to.x - eye.x, to.z - eye.z);
    pitch = atan2f(eye.y - to.y, dist(to.x - eye.x, to.z - eye.z));
    setSightline();
}
bool farstepCamera(const Game *g) {
    if (g->page == TALK && (g->dialog == HESTER || g->dialog == LAST_TREE)) {
        if (g->dialog == HESTER)
            lookAtGap((V){-4.23f, 1.52f, -20.33f}, (V){-5.117f, 1.065f, -18.06f});
        else
            lookAtGap((V){4.11f, 1.294f, -20.88f},
                      (V){5.16f, g->p.farstep & TREE_ACROSS ? -.173f : .87f, -18.07f});
        farstepLife(g);
        return true;
    }
    if (g->page != FARSTEP_PAGE)
        return false;
    const Footpath *f = &g->foot;
    switch (f->mode) {
    case STEP_OUT:
        lookAtGap((V){8.592f, 2.427f, -11.438f}, (V){5.83f, .895f, -10.886f});
        signalHorn(true);
        return true;
    case STEP_TRACK: {
        const Site *site = sites + f->site;
        bool heel = f->site == HEEL_ROCK;
        bool nest = f->site == NEST_WALK;
        lookAtGap((V){site->x + 1.152f,
                      heel   ? 2.475f
                      : nest ? 2.975f
                             : 2.429f,
                      site->z - (heel   ? 4.25f
                                 : nest ? 3.68f
                                        : 5.12f)},
                  (V){site->x,
                      heel   ? -.273f
                      : nest ? .923f
                             : .778f,
                      site->z + .42f});
        break;
    }
    case STEP_NUT:
        lookAtGap((V){20.8f, 1.63f, 20.92f}, (V){22, .228f, 22.43f});
        break;
    case STEP_SONG:
    case STEP_HELP:
        marchView(g);
        return true;
    case STEP_BOUT:
    case STEP_LOST:
    case STEP_PAUSE:
        keeperView(g);
        return true;
    case STEP_TRAIL:
    case STEP_SIGN:
    case STEP_CODA:
    case STEP_WON:
        lookAtGap((V){-.597f, 2.09f, 18.913f}, (V){-.376f, .187f, 14.46f});
        break;
    case STEP_BACK:
        lookAtGap((V){1.77f, 2.859f, -23.7f}, (V){0, .114f, -29});
        break;
    case STEP_GATE:
        lookAtGap((V){-.052f, 2.822f, -15.151f}, (V){0, .195f, -5.667f});
        keeperPosts(g);
        break;
    default:
        lookAtGap((V){-.41f, 3.42f, -13.22f}, (V){0, .328f, -5.62f});
        break;
    }
    farstepLife(g);
    return true;
}
