#include "ironhouse.h"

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

static void regulator(const Game *g, float time) {
    unsigned k = g->p.palace;
    bool high = g->p.area == UPPER_GEAR;
    int route = palaceMethod(k, high);
    winterStair(high ? UPPER_OUT : LOWER_OUT, true);
    winterStair(high ? UPPER_RISE : LOWER_RISE, route != GEAR_STOPPED);
    float turn = route ? time * .698f : .04f * sinf(time * 2.7f);
    int count = high ? 5 : 4;
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 5.87f;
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
