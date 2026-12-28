#include "greywood.h"

static void fireAt(V seat, float t, float d) {
    for (int i = 0; i < 5; i++) {
        float a = i * PI * .4f;
        V start = add(seat, (V){sinf(a), 0, cosf(a)}, .154f * d);
        V tip =
            add(start, (V){.046f * sinf(7 * t + i), .364f + .099f * cosf(i + 6 * t), -.114f}, d);
        limb(start, tip, .117f * d, .01f * d, 5, i % 2 ? ASH_FIRE : 0xff7242);
    }
}

static void runnerFlag(float z, float t, float force) {
    float phase = t * 3 + z * .12f;
    V left = {-3.814f, 2.83f, z}, right = {-3.268f, 2.86f, z};
    for (int i = 0; i < 4; i++) {
        float w = force * .75f + .072f * sinf(phase + .965f * i);
        V air = {.015f, -sqrtf(1 - w * w), -w};
        V a = add(left, air, .239f), b = add(right, air, .251f);
        if (i == 3) {
            V bite = between3(a, b, .5f);
            bite.y += .163f;
            tri(left, bite, a, PUNCH);
            tri(right, b, bite, PUNCH);
            tri(left, right, bite, PUNCH);
        } else
            quad(left, right, b, a, i == 0 ? POST_RED : CHALK_ASH);
        left = a;
        right = b;
    }
}
static void weatherFront(const Game *g, float t) {
    float front = frontLine(g);
    float force = clamp((g->grey.wind + 12) / 101.f, 0, 1) * clamp((front + 27) / 17.f, 0, 1);
    for (int j = -3; j <= 3; j++)
        runnerFlag(j * 4.07f, t, force);
    if (front > 16.58f || front < -17.31f)
        return;
    // The teeth show the full width of the gust at ankle level.
    // Omit the lee, both shelters and the roped yard.
    for (int i = 0; i < 33; i++) {
        float x = -3.26f + i * .433f;
        if (inShelter(x, front) || alongThread(g, x, front) || (x > 1.73f && front > -8.68f && front < -.99f))
            continue;
        float a = i * 4.067f + t * 5;
        float high = .236f + .098f * sinf(a), tail = .85f + .276f * cosf(a);
        // A charcoal hem lets the teeth read against chalk and snow.
        V heel = {x, .074f, front - .507f};
        tri((V){x, .046f, front - .802f}, (V){x - .216f, .041f, front + .131f},
            (V){x + .215f, .041f, front + .131f}, PEAT);
        tri(heel, (V){x - .197f, high, front + .156f}, (V){x + .201f, high, front + .156f},
            PALE_CINDER);
        quad((V){x - .191f, high, front + .16f}, (V){x + .2f, high, front + .16f},
             (V){x + .12f, .044f, front + tail}, (V){x - .085f, .039f, front + tail}, SILVER_BARK);
        V air = {x, .416f + .244f * cosf(a), front + .131f * sinf(a)};
        tri(air, add(air, (V){1, .34f, 0}, .11f), add(air, (V){.062f, .135f, .668f}, 1), CHALK_ASH);
    }
}

static void screenCloth(float z, bool whole, int n, float t) {
    Color colour = whole ? REED_GREEN : STEP_BARK;
    for (int i = 0; i < 6; i++) {
        float x = -6.943f + .554f * i;
        bool torn = !whole && (i == 2 || i == 3);
        float base = torn ? 1.384f + .22f * sinf(i + .87f * t) : .454f;
        float edge = z - .111f - (torn ? .153f + .079f * sinf(t * 4 + i) : 0);
        quad((V){x - .274f, 1.867f, z - .132f}, (V){x + .274f, 1.867f, z - .132f},
             (V){x + .246f, base, edge}, (V){x - .246f, base, edge},
             i % 2 ? shade(colour, .87f) : colour);
        if (!torn)
            box3(x, .757f, z - .136f, .217f, .043f, .021f, FLAX);
    }
    for (int i = 0; i < n; i++)
        ball((V){-5.56f + (n == 2 ? i * .406f - .203f : 0), 1.663f, z - .148f}, .137f,
             whole ? ASH_FIRE : CHALK_ASH);
}
static void bag(float x, float y, float z, bool ribbon) {
    box3(x, y + .321f, z, .356f, .284f, .146f, POST_RED);
    box3(x, y + .51f, z - .069f, .36f, .125f, .149f, PUNCH);
    box3(x, y + .36f, z - .217f, .086f, .156f, .042f, FLAX);
    for (int s = -1; s <= 1; s += 2)
        limb((V){x + .262f * s, y + .626f, z}, (V){x, y + .839f, z}, .035f, .026f, 5, STEP_BARK);
    if (ribbon) {
        box3(x + .215f, y + .379f, z - .232f, .046f, .273f, .019f, PALE_CINDER);
        for (int s = -1; s <= 1; s += 2)
            limb((V){x + .215f, y + .616f, z - .22f},
                 (V){x + .215f + s * .119f, y + .715f, z - .178f}, .04f, .081f, 5, SILVER_BARK);
    }
}
// A letter folded into a courier. The black seam and repeated chevrons
// still show which way to walk with the little bird out of the frame.
static void paperWing(V a, V b, V c, Color paper) {
    tri(a, b, c, paper);
    tri(a, c, b, paper);
}

static void silverPost(const Game *g, float t) {
    int from = g->grey.spool, to = from == BRAZIER ? GHOST_KETTLE : BRAZIER;
    V a = {sites[from].x, .035f, sites[from].z};
    V b = {sites[to].x, .035f, sites[to].z};
    V u = unit((V){b.x - a.x, 0, b.z - a.z}), v = {u.z, 0, -u.x};
    for (int i = 0; i < 2; i++) {
        V edge = add(i ? b : a, u, i ? -.8f : .8f);
        V tail = add(edge, u, i ? -8.96f : 8.96f);
        for (int side = -1; side <= 1; side += 2)
            linkBeam(add(edge, v, side * .057f), add(tail, v, side * .057f), .04f, .04f, 4, PEAT);
        edge.y = tail.y = .064f;
        linkBeam(edge, tail, .053f, .053f, 4, 0xe5faff);
    }
    for (int i = 1; i <= 8; i++) {
        V nose = between3(a, b, i / 9.f);
        nose.y = .106f;
        V heel = add(nose, u, -.39f);
        for (int side = -1; side <= 1; side += 2)
            linkBeam(nose, add(heel, v, side * .27f), .069f, .055f, 4, COPPER_JAW);
    }
    float progress = clamp((NEEDLE_SPAN - g->grey.thread) / 206.f, 0, 1);
    V c = between3(a, b, .056f + progress * .888f);
    c.y = 1.72f + .165f * sinf(t * 5) + .31f * sinf(progress * PI);
    V nose = add(c, u, .6f), fold = add(c, u, -.57f), belly = add(c, (V){0,-1,0}, .20f);
    for (int s = -1; s <= 1; s += 2) {
        V elbow = add(c, v, s * .35f), wing = add(fold, v, s * .86f);
        elbow.y += .07f;
        wing.y += .57f * sinf(t * 12);
        paperWing(nose, fold, elbow, 0xffdfa4);
        paperWing(nose, elbow, wing, 0xfffbe9);
        paperWing(nose, belly, elbow, POST_RED);
        paperWing(fold, belly, elbow, FLAX);
    }
    limb(c, add(c, (V){0,1,0}, .069f), .142f, .104f, 7, POST_RED);
}

static void mileLife(const Game *g, float t) {
    unsigned k = g->p.bellows;
    bool talking = (g->page == TALK && g->dialog == PELLEN) ||
                   (g->page == GREY_PAGE && g->grey.site == PELLEN);
    figure(g, (Guest){2, 3, 1, 5, 2, STORMWEAVE}, (V){1, 0, -14.13f}, PI - .132f, talking ? 0 : 4,
           PELLEN);
    // The stick is planted at Pellen's good side, by the shoulder bag.
    linkBeam((V){1.556f, .006f, -14.339f}, (V){1.49f, 1.091f, -14.133f}, .043f, .057f, 5,
             STEP_BARK);
    linkBeam((V){1.318f, 1.087f, -14.151f}, (V){1.574f, 1.104f, -14.163f}, .062f, .062f, 6, FLAX);
    bag(.409f, 0, -14.231f, k & DRY_SATCHEL);
    weatherFront(g, t);
    if (g->grey.thread)
        silverPost(g, t);
    screenCloth(-10.16f, k & SOUTH_SCREEN, 1, t);
    screenCloth(5.84f, k & NORTH_SCREEN, 2, t);
    if (!(k & DEAD_FIRE) || (k & PASS_FREE))
        fireAt((V){-8.58f, 1.066f, -4.85f}, t, 1.42f);
    if (k & (KETTLE_FAR | PASS_FREE)) {
        fireAt((V){7.2f, .015f, 7.928f}, t, .887f);
        for (int j = 0; j < 5; j++) {
            float u = fmodf(.522f * t + j * .2f, 1);
            V steam = {6.503f - .17f * sinf(4 * u), 1.02f + u * .978f, 7.92f - .193f * u};
            limb(steam, add(steam, (V){.061f, .155f, -.118f}, 1), .043f + .026f * u, .009f, 4,
                 SILVER_BARK);
        }
    }
    brassMartens(g);
}

static void paper(const Game *g) {
    bool taken = g->p.bellows & BOX_OPEN;
    float y = 1.267f, z = 6.619f;
    for (int j = 0; j < (taken ? 4 : 16); j++) {
        float dz = j == 0 ? .118f : .022f;
        quad((V){-2.756f, y, z}, (V){-2.306f, y, z}, (V){-2.306f, y - .071f, z - dz},
             (V){-2.756f, y - .071f, z - dz}, LINEN);
        if (j < 3 || j >= 14)
            box3(-2.573f + j % 3 * .085f, y - .036f, z - dz - .011f, .019f, .017f, .013f, PEAT);
        else
            box3(-2.668f, y - .032f, z - dz - .009f, .044f, .007f, .01f, FOLD);
        y -= .071f;
        z -= dz;
    }
}

void greyLife(const Game *g) {
    int area = g->p.area;
    if (area == GREY_MILE)
        mileLife(g, g->poseTime * DT);
    else if (area == REED_VAULT)
        paper(g);
    else {
        lung(g);
        if (area == BELLOWS_HALL) {
            bool face = g->page == TALK && g->dialog == NERIS;
            figure(g, (Guest){1, 3, 4, 2, 1, GLASSBINDER}, (V){-2.74f, 0, -6.32f}, PI - .088f,
                   face ? 0 : 3.5f, NERIS);
        }
    }
}
static void followReed(V from, V to) {
    eye = from;
    yaw = atan2f(to.x - eye.x, to.z - eye.z);
    pitch = atan2f(eye.y - to.y, dist(to.x - eye.x, to.z - eye.z));
    setSightline();
}
bool greyCamera(const Game *g) {
    if (g->page != TALK && g->page != GREY_PAGE)
        return false;
    int site = g->page == TALK ? g->dialog : g->grey.site;
    int mode = g->grey.mode;
    if (g->page == GREY_PAGE && (mode == GREY_RUN || mode == GREY_PAUSE || mode == GREY_LOST)) {
        eye = (V){6.3f, 10.65f, -10.12f};
        yaw = 0;
        pitch = 1.157f;
        day = .89f;
        lensScale = 1.014f;
        setSightline();
        brassMartens(g);
        woodGuard(g);
        return true;
    }
    if (g->page == GREY_PAGE && mode == GREY_WIN) {
        bool quiet = g->p.bellows & MISLED_PACK;
        if (quiet)
            followReed((V){5.173f, 1.056f, 4.315f}, (V){7.18f, .31f, 7.417f});
        else
            followReed((V){4.725f, 1.38f, -7.906f}, (V){6.27f, .323f, -4.63f});
        brassMartens(g);
        if (quiet)
            fireAt((V){7.2f, .015f, 7.928f}, g->poseTime * DT, .887f);
        return true;
    }
    switch (site) {
    case PELLEN:
        followReed((V){1.37f, 1.37f, -16.59f}, (V){.997f, 1.093f, -14.13f});
        break;
    case NERIS:
        followReed((V){-2.483f, 1.41f, -8.846f}, (V){-2.74f, 1.073f, -6.32f});
        break;
    case LOW_SCREEN:
    case HIGH_SCREEN: {
        float z = sites[site].z + .6f;
        followReed((V){-4.314f, 1.96f, z - 3.921f}, (V){-5.574f, .818f, z});
        break;
    }
    case BRAZIER:
        followReed((V){-6.172f, 1.706f, -6.541f}, (V){-8.55f, .764f, -4.85f});
        break;
    case GHOST_KETTLE:
        followReed((V){6.298f, 1.522f, 5.383f}, (V){7.152f, .533f, 7.931f});
        break;
    case MARTEN_GATE:
        followReed((V){6.3f, 2.754f, -9.501f}, (V){6.3f, .13f, -3.89f});
        break;
    case MASS_WEST:
    case MASS_EAST:
    case BREATH_GLASS:
        followReed((V){sites[site].x, 1.983f, -8.85f}, (V){sites[site].x, .582f, -5.149f});
        break;
    case COUNTER_LETTER:
        followReed((V){-2.372f, 1.042f, 4.537f}, (V){-1.477f, .712f, 6.61f});
        break;
    default:
        return false;
    }
    greyLife(g);
    return true;
}
