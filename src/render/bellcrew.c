#include "ironhouse.h"
#include "visibility.h"

// The two ways in are recognisable at the foot and at the head.
// Counterweight on the right, paired brass rails on the table lift.
static void cage(int site, bool open, float t) {
    const Site *s = sites + site;
    float x = s->x, z = s->z;
    bool chain = site == PLUMB_CHAIN || site == BACK_CHAIN;
    Color bright = chain ? COLD_PANE : HONEYED;
    winterHoop((V){x, .053f, z}, 1.108f, .26f, 18, 0, open ? bright : HALL_IRON);
    for (int i = -1; i <= 1; i += 2) {
        float u = x + i * .978f;
        taper(u, 0, z + .21f, .086f, .071f, 7.25f, 5, HALL_IRON);
        taper(u, .267f, z + .21f, .121f, .117f, 2.615f, 6, open ? bright : INLAY);
        if (open)
            taper(u, 2.91f, z + .21f, .21f, .035f, .369f, 6, WHITE_GLASS);
    }
    if (chain) {
        float a = t * .782f;
        V clapper = {x + .093f * sinf(a), 1.146f, z + .527f};
        linkBeam((V){x, 7, z + .527f}, clapper, .061f, .069f, 4, GILT_WIRE);
        taper(clapper.x, .643f, clapper.z, .052f, .245f, .537f, 6, COLD_PANE);
    } else {
        box3(x, 2.722f, z + .21f, 1.184f, .14f, .207f, open ? BRONZE_CAST : HALL_IRON);
        for (int j = -2; j <= 2; j++)
            box3(x + .293f * j, open ? .17f : 1.346f, z + .026f, .075f, open ? .077f : 1.412f,
                 .091f, open ? bright : INLAY);
    }
}

static void vault(const Game *g, float t) {
    const Palace *w = &g->palace;
    bool gone = g->p.palace & PLUMMET;
    int room = g->page == PALACE_PAGE ? w->row : 1;
    float x = (room - 1) * .764f + .042f * sinf(t * 2);
    linkBeam((V){0, 6.42f, 5}, (V){x, 2.46f, 5}, .04f, .042f, 5, GILT_WIRE);
    linkBeam((V){x, 2.46f, 5}, (V){x - .076f, 2.32f, 5}, .043f, .043f, 5, BRONZE_CAST);
    if (!gone) {
        taper(x, 1.565f, 5, .018f, .228f, .553f, 8, BRONZE_CAST);
        taper(x, 2.116f, 5, .229f, .066f, .274f, 8, GILT_WIRE);
        taper(x, 2.05f, 5, .212f, .241f, .077f, 8, FROTH);
    }
    // One needle above each little stove. The one struck first keeps
    // its bead of fire even when the heat has been divided evenly.
    int first = firstEmber(&g->p);
    int hot = first == LINEN_COAL ? 2 : first == BREAD_COAL;
    for (int j = 0; j < 3; j++) {
        float u = (j - 1) * 1.874f;
        taper(u, 1.247f, 6.221f, .14f, .129f, 2.5f, 6, FIRE_IRON);
        if (j == hot) {
            taper(u, 1.573f, 6.185f, .151f, .151f, 2.349f, 6, FAIR_COAL);
            taper(u, 3.917f, 6.185f, .235f, .028f, .518f + .081f * sinf(t * 3.886f), 6, WARM_PANE);
        }
    }
}

static void airMail(const Palace *w) {
    if (!w->emberTicks)
        return;
    int pipe = (w->site - LOFT_PIPE + w->row + 1) % 3;
    const Site *a = sites + w->site, *b = sites + LOFT_PIPE + pipe;
    for (int i = 0; i < 6; i++) {
        float u = (59 - w->emberTicks - i * 2) / 49.f;
        if (u < 0 || u > 1)
            continue;
        V v = {a->x + (b->x - a->x) * u, 2.48f + u * (1 - u) * 10,
               a->z + (b->z - a->z) * u - .252f};
        ball(v, .218f - .028f * i, i ? FAIR_COAL : WHITE_GLASS);
    }
}

static void speakingKeys(unsigned k, float y) {
    bool cut = k & STREET_FIRES, watch = k & WATCHED_FIRE;
    y += 1.117f;
    for (int i = 0; i < (cut ? 3 : watch ? 2 : 1); i++) {
        float x = cut ? i * .408f - .815f : (i - 1) * .48f;
        winterHoop((V){x, y, -.21f}, .141f, .063f, 10, 0, HONEYED);
        box3(x, y, -.47f, .029f, .029f, .146f, GILT_WIRE);
        box3(x + .053f, y, -.59f, .067f, .026f, .038f, HONEYED);
        if (watch) {
            taper(x, y + .03f, -.193f, .144f, .161f, .207f, 6, FIRE_IRON);
            taper(x, y + .233f, -.193f, .117f, .113f, .296f, 6, WARM_PANE);
            taper(x, y + .526f, -.193f, .165f, .064f, .087f, 6, HALL_IRON);
        }
    }
    box3(.507f, y, -.687f, .298f, .015f, .397f, WHITE_GLASS);
    for (int j = 0; j < 5; j++)
        box3(.476f, y + .024f, -.491f - .061f * j, .157f + .037f * (j % 2), .007f, .008f, EGGPLANT);
    if (k & FAMILY_FIRE)
        taper(.619f, y + .019f, -.927f, .089f, .091f, .018f, 8, VESKA_RED);
    else
        brassHand((V){-.481f, y + .216f, .093f}, 1, .396f, .25f, EGGPLANT, INLAY);
}

// Malka sets her models on the old stops once regular heat is back.
// Red and blue mean little from the far stair. Give both choices a shape.
static void teachingSled(float x, bool home, bool bird) {
    const float y = 1.56f;
    viewedBox(x, y, -.14f, 1.092f, .072f, .441f, WHITE_GLASS);
    for (int s = -1; s <= 1; s += 2) {
        float z = -.14f + s * .296f;
        viewedBox(x - .097f, y + .068f, z, .832f, .088f, .067f, HALL_IRON);
        linkBeam((V){x + .669f, y + .144f, z}, (V){x + 1.046f, y + .426f, z},
                 .088f, .096f, 5, INLAY);
        viewedBox(x, y + .149f, z, .773f, .189f, .091f, HONEYED);
        // The little pine figures wait beside the sled and ride home together.
        float u = x + s * (home ? .284f : .904f) - .012f;
        float foot = y + (home ? .364f : .073f);
        taper(u, foot, -.16f, .203f, .114f, .395f, 6, s < 0 ? 0xef5a41 : 0x47ccbf);
        taper(u, foot + .381f, -.16f, .127f, .165f, .232f, 6, WHITE_GLASS);
    }
    viewedBox(x - .057f, y + .301f, -.16f, .638f, .063f, .281f, BRONZE_CAST);
    if (bird) {
        // The bonus passenger has decided to keep the best seat.
        x += .758f;
        viewedBox(x, y + .321f, -.273f, .196f, .312f, .126f, HONEYED);
        viewedBox(x + .09f, y + .607f, -.274f, .125f, .24f, .13f, HONEYED);
        viewedBox(x + .245f, y + .693f, -.279f, .102f, .061f, .06f, INLAY);
        viewedBox(x + .121f, y + .723f, -.41f, .041f, .056f, .031f, HALL_DARK);
        linkBeam((V){x - .14f, y + .594f, -.282f}, (V){x - .373f, y + .821f, -.25f},
                 .092f, .047f, 4, BRONZE_CAST);
        taper(x + .09f, y + .838f, -.274f, .208f, .204f, .055f, 6, 0xff9077);
        taper(x + .09f, y + .88f, -.274f, .127f, .097f, .133f, 6, VESKA_RED);
    }
}

static void teachingHelm(float x, bool high, bool won, bool star) {
    // The mirror on the upper watch, an ordinary iron face below.
    Color plate = high ? COLD_PANE : INLAY;
    taper(x, 1.137f, -.15f, .227f, .133f, 1.002f, 7, BRONZE_CAST);
    taper(x, 1.864f, -.15f, .497f, .539f, .562f, 8, plate);
    taper(x, 2.422f, -.15f, .541f, .218f, .287f, 8, plate);
    viewedBox(x, 2.175f, -.574f, .349f, .151f, .068f, HALL_DARK);
    viewedBox(x, 2.317f, -.584f, .426f, .091f, .084f, WHITE_GLASS);
    viewedBox(x, 1.974f, -.648f, .061f, .386f, .04f, WHITE_GLASS);
    for (int s = -1; s <= 1; s += 2)
        taper(x + .779f * s, 1.594f, -.143f, .364f, .266f, .286f, 6, plate);
    for (int i = -2; i <= 2; ++i)
        if (i)
            viewedBox(x + i * .14f, 1.922f, -.559f, .025f, .159f, .046f, HALL_IRON);
    if (won) {
        Color plume = star ? HONEYED : VESKA_RED;
        linkBeam((V){x, 2.573f, -.15f}, (V){x - .191f, 3.09f, -.167f},
                 .088f, .191f, 5, plume);
        linkBeam((V){x - .153f, 3.075f, -.167f}, (V){x - .548f, 2.889f, -.12f},
                 .192f, .071f, 5, plume);
    }
}

// Keep the desk and the working controls in place. As with the
// watch posts, cut away only a foreground prop masking the traveler.
// Use the live eye so a turn need not change either aim or steady view.
static bool inFrontOfModel(const Game *g, const Site *bench) {
    float dx = eye.x - g->p.x, dz = eye.z - g->p.z;
    float x = bench->x - g->p.x, z = bench->z + .73f - g->p.z;
    float along = x * dx + z * dz;
    if (along <= 0)
        return false;
    float u = fminf(1, along / fmaxf(.001f, dx * dx + dz * dz));
    return fabsf(x - dx * u) < 1.42f && fabsf(z - dz * u) < .87f;
}

static void regulator(const Game *g, float time) {
    unsigned k = g->p.palace;
    bool high = g->p.area == UPPER_GEAR;
    int route = palaceMethod(k, high);
    winterStair(high ? UPPER_OUT : LOWER_OUT, true);
    winterStair(high ? UPPER_RISE : LOWER_RISE, route != GEAR_STOPPED);
    unsigned marks = g->p.watchfire;
    if (practiceOpen(&g->p) && (!high || (marks & LOWER_STAMP))) {
        unsigned road = high ? SLED_CLEAR : ROAD_CLEAR, rail = high ? GUARD_CLEAR : FORGE_CLEAR;
        const Site *sled = sites + (high ? UPPER_CREW : LOWER_CREW);
        const Site *armor = sites + (high ? UPPER_RAIL : LOWER_RAIL);
        if (!inFrontOfModel(g, sled))
            teachingSled(sled->x, marks & road, marks & (road << 4));
        if (!inFrontOfModel(g, armor))
            teachingHelm(armor->x, high, marks & rail, marks & (rail << 4));
    }
    float turn = route ? time * .698f : .04f * sinf(time * 2.7f);
    int count = high ? 5 : 4;
    // On the way down the camera turns away from the two large wheels.
    // Bound the rotating teeth and studs together. Keep shifted portraits
    // and the full-view reference renderer independent of this shortcut.
    Frustum lens;
    if (g->page == PLAY) {
#ifdef DF_IOS_PORT
        lens = dfOpenLens();
#else
        lens = openLens(yaw, pitch, lensScale, eye);
#endif
    }
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 5.87f;
        Bounds wheel = {{x - 1.55f, 3.07f, 3.70f}, {x + 1.55f, 6.18f, 4.09f}};
        if (g->page == PLAY && !inFrustum(&lens, &wheel))
            continue;
        cogwheel((V){x, 4.622f, 3.927f}, 1.416f, 3 * count, turn * j, BRONZE_CAST);
        for (int i = 0; i < count; i++) {
            float a = turn * j + i * 2 * PI / count;
            box3(x + .719f * sinf(a), 4.622f + .719f * cosf(a), 3.815f, .089f, .103f, .035f,
                 route ? HONEYED : INLAY);
        }
    }
    // The gallery levers answer to the actual drum. A cleared floor
    // has handed its bits to the next one. Give it its finished stroke.
    const Palace *w = &g->palace;
    bool testing = g->page == PALACE_PAGE && w->mode == CREW_RESULT;
    int beat = (testing ? w->age : g->poseTime) / BEAT_TIME % count;
    int voices = route ? 1 << (beat % 3) : gearVoices(k, high, beat);
    for (int j = 0; j < 3; j++) {
        float x = -5.87f + (j - 1) * .839f;
        bool ringing = voices & (1 << j);
        linkBeam((V){x, 2.846f, 3.71f}, (V){x, 1.281f, 3.71f}, .036f, .031f, 4, BRONZE_CAST);
        float h = ringing ? 2.43f : 2.087f;
        taper(x, h - .474f, 3.71f, .293f, .117f, .418f, 6, ringing ? HONEYED : INLAY);
        taper(x, h - .531f, 3.71f, .301f, .298f, .077f, 6, ringing ? WHITE_GLASS : BRONZE_CAST);
    }
    figure(g, (Guest){3, 4, 1, 0, 2, SMITH_APRON}, (V){-7.882f, 1.184f, 4.635f}, PI - .447f, 7,
           high ? UPPER_CREW : LOWER_CREW);
    if (route)
        figure(g, (Guest){1, 1, 4, 4, 3, POST_RIDER}, (V){-3.86f, 1.184f, 4.741f}, PI + .53f, 7,
               high ? UPPER_RISE : LOWER_RISE);
    V cuff = {5.869f, route ? 1.788f : 2.229f + .11f * sinf(time * 2.31f), 4.453f};
    for (int s = -1; s <= 1; s += 2)
        linkBeam((V){5.869f + s * .749f, 3.604f, 4.813f}, cuff, .064f, .078f, 6, INLAY);
    brassHand(cuff, high ? -1 : 1, .93f, route ? 0 : .72f, route ? HALL_IRON : VESKA_RED,
              GILT_WIRE);
}

void palaceLife(const Game *g) {
    const Save *p = &g->p;
    unsigned k = p->palace;
    float t = g->poseTime * DT;
    switch (p->area) {
    case FIRST_FURNACE:
        cage(WEST_FLUE, true, t);
        for (int s = -1; s <= 1; s += 2) {
            const Site *d = sites + WEST_FLUE;
            taper(d->x + 1.113f * s, 2.843f, d->z, .235f, .38f, 4.864f, 6, FIRE_IRON);
        }
        break;
    case RELAY_ROOM:
        cage(BRASS_CRADLE, true, t);
        break;
    case WINTER_COURT:
        winterStair(FLUE_OUT, true);
        winterStair(CRADLE_OUT, true);
        winterStair(COURT_RISE, (k & FLUE_STATE) == FIRES_EVEN);
        cage(PALACE_LIFT, k & SEEN_TABLE, t);
        cage(PLUMB_CHAIN, true, t);
        flueGlow(p, 0);
        airMail(&g->palace);
        break;
    case PLUMB_CELLAR:
        winterStair(BACK_CHAIN, true);
        vault(g, t);
        break;
    case LOWER_GEAR:
    case UPPER_GEAR:
        regulator(g, t);
        break;
    case WINTER_TABLE:
        winterStair(RING_DESCENT, true);
        flueGlow(p, -7);
        cage(PALACE_DOWN, true, t);
        speakingKeys(k, 0);
        break;
    }
}

static void sight(V from, V at) {
    eye = from;
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(eye.y - at.y, dist(at.x - eye.x, at.z - eye.z));
    setSightline();
}

bool palaceCamera(const Game *g) {
    const Palace *w = &g->palace;
    if (w->mode == GLOVE_FIGHT || w->mode == GLOVE_BREAK || w->mode == GLOVE_LOST) {
        sight((V){0, 25.236f, -5.46f}, (V){0, 14, .018f});
        gloveFloor(g);
        return true;
    }
    const Site *s = sites + w->site;
    switch (w->site) {
    case GLASS_RING:
        sight((V){-.189f, 1.195f, -6.586f}, (V){0, 5.19f, .799f});
        break;
    case HANG_WEIGHT:
        sight((V){.281f, 1.76f, 1.367f}, (V){0, 1.115f, 5});
        break;
    case LOFT_PIPE:
    case BREAD_PIPE:
    case LINEN_PIPE:
        sight((V){s->x - .18f, 1.449f, s->z - 5.22f}, (V){s->x, 1.431f, s->z});
        break;
    case LOWER_RAIL:
    case UPPER_RAIL:
        sight((V){5.869f, 1.845f, 1.429f}, (V){5.869f, 1.347f, 4.453f});
        break;
    case LOWER_CREW:
    case UPPER_CREW:
        sight((V){s->x * .764f, 1.966f, -1.851f}, (V){s->x, 1.563f, 3.481f});
        break;
    case SPEAKING_TABLE:
        sight((V){.242f, 2.075f, -3.056f}, (V){0, .771f, -.26f});
        break;
    case BREAD_STOOL:
        sight((V){-3.427f, 1.821f, -6.632f}, (V){-2.5f, .672f, -3.614f});
        ashLife(g);
        return true;
    default:
        return false;
    }
    palaceLife(g);
    return true;
}
