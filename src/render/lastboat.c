#include "tallrain.h"
#include "manners.h"

// A cast bell is thick at the very lip and hollow below. Tilt the
// clapper independently, either on the gantry or in the keeper's hand.
void rainBell(V lip, float size, float tilt, bool tied) {
    V up = {sinf(tilt), cosf(tilt), 0};
    V neck = add(lip, up, size * .36f);
    V cap = add(lip, up, size * 1.06f);
    // The gold band alone closes the top. Leave the mouth hollow
    // all the way to that cap, including on the swinging pair.
    linkBeam(lip, neck, .756f * size, .531f * size, 10, OLD_BRASS);
    linkBeam(neck, cap, .531f * size, .377f * size, 10, 0xbb6322);
    limb(lip, add(lip, up, .128f * size), .817f * size, .782f * size, 10, DRY_BRASS);
    limb(add(cap, up, -.118f * size), cap, .473f * size, .436f * size, 9, PENCIL);
    limb(cap, add(cap, up, .229f * size), size * .322f, size * .134f, 8, OLD_BRASS);
    V tongue = add(lip, up, -.39f * size);
    tongue.x += tilt * size * .41f;
    limb(lip, tongue, .078f * size, .124f * size, 6, DARK_BARK);
    ball(tongue, size * .176f, tied ? WAKE_RED : DRY_BRASS);
    if (tied) {
        V a = add(lip, up, .36f * size);
        limb(a, add(a, up, .226f * size), .621f * size, .604f * size, 10, WAKE_RED);
        V tail = add(tongue, (V){-.395f, -.526f, 0}, size);
        tri(tongue, tail, add(tail, (V){.294f, .122f, 0}, size), WAKE_RED);
    }
}
static void paperBend(float x, float h, float z, int which, bool done) {
    float a = x + .14f * (which - 1);
    for (int i = 0; i < 3; i++) {
        float b = x + sinf(i * 4.7f + which) * .35f;
        float y = h + 1.811f - .296f * i;
        if (i != 1 || done)
            limb((V){a, y, z}, (V){b, y - .296f, z}, .044f, .045f, 4, done ? 0x157478 : LEDGER_INK);
        a = b;
    }
    for (int i = 0; i < 2; i++) {
        float v = x + (i ? -.518f : .518f);
        limb((V){v, h + 1.755f, z}, (V){v, h + .96f, z}, .044f, .044f, 5, DRY_BRASS);
    }
}
void eastwardChart(const Game *g) {
    const Save *p = &g->p;
    float x = 3.23f, z = 10.31f;
    box3(x, .026f, z, .91f, .752f, .405f, 0x67312b);
    box3(x, .773f, z, .957f, .099f, .462f, OLD_BRASS);
    if (!rainOpen(p)) {
        // A roll of paper, still waiting for a place to put it.
        limb((V){x - .69f, .999f, z}, (V){x + .69f, .999f, z}, .139f, .139f, 8, PENCIL);
        limb((V){x - .102f, .999f, z}, (V){x + .115f, .999f, z}, .152f, .152f, 8, WAKE_RED);
        return;
    }
    box3(x, .882f, z, .698f, .976f, .071f, PENCIL);
    for (int i = -1; i <= 1; i += 2) {
        taper(x + i * .699f, .876f, z, .088f, .093f, 1.094f, 6, 0xffedb3);
        taper(x + i * .699f, 1.888f, z, .101f, .097f, .1f, 6, WAKE_RED);
    }
    paperBend(x, -.004f, z - .099f, 0, p->tallrain & MAP_POSTED);
    if (p->tallrain & MAP_POSTED)
        ball((V){x + .341f, 1.023f, z - .094f}, .092f, WAKE_RED);
}
// The two hulls lie alongside the end of the piers, beyond the last row of planks.
static void ferry(float t, float away) {
    float x = 7.73f + away * 4.71f, h = -.48f + .048f * sinf(t * 1.877f);
    float z = -39.783f - 9.317f * away;
    rowBoat((V){x, h, z}, PI * .5f, .02f * sinf(t), 0xb74c28, false);
    for (int i = -1; i <= 1; i += 2) {
        taper(x + i * .839f, h + .111f, z, .048f, .046f, 1.419f, 5, DARK_BARK);
    }
    for (int k = -3; k < 3; k++)
        box3(x + (k + .5f) * .334f, h + 1.519f, z, .162f, .064f, .699f,
             k % 2 ? 0xff9459 : 0xffeebd);
    taper(x - .97f, h + .183f, z, .049f, .043f, 2.527f, 5, OLD_BRASS);
    V last = {x - .97f, h + 2.591f, z};
    for (int i = 1; i <= 8; i++) {
        V b = {x - .97f - i * .175f, h + 2.592f - .175f * i / 8 + .112f * sinf(i * .52f - t * 4),
               z + .139f * sinf(i * .89f - t * 4)};
        V down = {0, -.302f, 0};
        quad(last, b, add(b, down, 1), add(last, down, 1), i == 7 ? PENCIL : WAKE_RED);
        last = b;
    }
    box3(x + .27f, h + .037f, z + .164f, .364f, .35f, .247f, OLD_BRASS);
    for (int i = 0; i < 5; i++)
        ball((V){x + .126f * i, h + .459f + .093f * (i % 2), z + .189f}, .11f, FIG_PULP);
    if (away == 0)
        limb((V){x - .79f, h + .36f, z + .28f}, (V){x - 1.718f, .554f, -37.862f}, .025f, .025f, 4,
             PENCIL);
    for (int i = 0; i < 31; i++) {
        float a = i * 2.398f, len = 3.5f + .66f * i;
        V at = {x + len * sinf(a), -.635f + .01f * sinf(t * 2 + i),
                z - 2.2f + len * cosf(a) * .67f};
        if (at.z < -36 && at.z > -54 && fabsf(at.x) < 36)
            tri(at, add(at, (V){1, 0, 0}, .64f + .192f * sinf(t + i)),
                add(at, (V){.132f, 0, .067f}, 1), i % 3 ? 0x55adad : GREEN_FOAM);
    }
}
static void lights(const Game *g, float t) {
    unsigned k = g->p.tallrain;
    for (int i = 0; i < RAIN_STATIONS; i++) {
        int site = TALL_MOTH + i;
        float x = sites[site].x, z = sites[site].z + .97f, h = rainHeight(z);
        bool done = k & (MOTH_BANK << i);
        paperBend(x, h, z - .197f, i, done);
        if (done) {
            lampPool(TALLRAIN, x, z - 1.48f, 1.631f, 101);
            ball((V){x, h + 2.674f, z}, .139f, GREEN_FOAM);
        }
        float q = rainHeight(31);
        for (int s = 0; s < 2; s++) {
            bool good = bankSign(i) == s;
            bool tied = !good && (k & (MOTH_WRAP << i));
            float swing =
                (!good && (k & NEW_CHANNEL)) ? 0 : .183f * sinf(t * 3.3f + i * 3.27f + s * .62f);
            V hook = {2 + (i - 1) * 1.786f + (s ? .379f : -.379f), q + 5.05f, 29.255f};
            float len = s ? 1.586f : 2.611f;
            V lip = {hook.x - len * sinf(swing), hook.y - len * cosf(swing), hook.z};
            limb(hook, lip, .032f, .032f, 5, DARK_BARK);
            rainBell(lip, s ? .427f : .486f, swing, tied);
        }
    }
    if (k & SAW_BEACON)
        for (int i = 0; i < 3; i++)
            ball((V){2 + (i - 1) * 1.786f + (bankSign(i) ? .379f : -.379f), rainHeight(31) + 4.355f,
                     29.029f},
                 .116f, GREEN_FOAM);
    if (!(k & POD_FOUND)) {
        float h = rainHeight(27.67f);
        ball((V){21.59f, h + 1.124f, 26.206f}, .211f, PENCIL);
        sparkle((V){21.59f, h + 1.294f, 26.036f}, t, .37f, DRY_BRASS);
    }
}
static void flow(const Game *g, float t) {
    for (int i = 0; i < 2; i++) {
        float s = i ? 1 : -1, z = i ? 12.5f : -9.5f;
        float h = rainHeight(z) - .487f;
        for (int j = 0; j < 35; j++) {
            float x = s * (fmodf(37.157f * j + t * 2.1f, 58) - 29),
                  u = z + 1.289f * sinf(j * 9.157f);
            if (fabsf(x) < 2.51f || fabsf(fabsf(x) - 15) < 2.51f)
                continue;
            tri((V){x, h, u}, (V){x + .424f * s, h + .004f, u + .016f},
                (V){x + .389f * s, h + .013f, u + .086f}, GREEN_FOAM);
        }
    }
    unsigned k = g->p.tallrain;
    float y = rainHeight(0);
    for (int j = 0; j < 3; j++) {
        bool froze = k & FROST_STONE;
        float h = y + .36f + j * .327f;
        float z = -1.631f + j * .336f;
        box3(-18.88f, h, z, .75f, .023f, .167f, froze ? 0xb4f7fa : 0x176d81);
        if (!froze)
            box3(-18.88f + .122f * sinf(t * 5 + j), h - .369f, z - .17f, .607f, .403f, .036f,
                 0x4eb6bb);
    }
    if (k & VINE_PATH) {
        for (int i = 0; i < 2; i++) {
            V at = i ? (V){21.35f, rainHeight(25), 25.95f} : (V){-18.88f, y, -.31f};
            for (int s = -1; s <= 1; s += 2) {
                V prev = at;
                prev.x += 1.128f * s;
                for (int j = 1; j <= 10; j++) {
                    float a = j * .15708f;
                    V b = {at.x + s * 1.128f * cosf(a), at.y + 3.849f * sinf(a),
                           at.z + .159f * sinf(j)};
                    limb(prev, b, .126f, .102f, 5, j % 2 ? FROND : VINE_PAINT);
                    if (j % 3 == 2)
                        palmCrown(b, .546f, 5, YOUNG_FERN);
                    prev = b;
                }
            }
        }
    }
    for (int i = 0; i < 6; i++) {
        bool lit = (k & SAW_BEACON) && (i % 2) == bankSign(i / 2);
        float a = i * PI / 3;
        taper(21.07f + .615f * cosf(a), 1.336f, -20.38f + .615f * sinf(a), .151f, .127f,
              lit ? .285f : .068f, 6, lit ? GREEN_FOAM : DRY_BRASS);
    }
}
static const Guest seller = {0, 3, 4, 2, 3, FERRY_COAT};
static void pinda(const Game *g, bool speaking) {
    const V at = {-5.97f, 0, -27.16f};
    figure(g, seller, at, 2.536f, speaking ? 0 : 4.8f, PINDA);
}
// Bright beneath the awning and in the kitchen. The tip of the leaf
// points out of the hand that holds it.
void ferryOrange(V at, V leaf) {
    V low = at, waist = at, high = at, top = at;
    low.y -= .084f;
    waist.y -= .017f;
    high.y += .044f;
    top.y += .09f;
    limb(low, waist, .052f, .111f, 9, 0xff8526);
    linkBeam(waist, high, .111f, .104f, 9, 0xffac22);
    limb(high, top, .104f, .054f, 9, 0xffc039);
    V mid = add(top, leaf, .45f);
    mid.y += .083f;
    tri(top, mid, add(top, leaf, 1), YOUNG_FERN);
}

// Pinda's mum has kept back two oranges. Keep them in her hands as
// she turns. The stripe behind them is the scarf that guided you home.
static void firstOranges(const Game *g, bool paid) {
    V daughter = {7.147f, .032f, -37.725f}, pilot = {8.327f, .032f, -37.811f};
    guestHabit = paid ? HANDS_TOGETHER : AT_EASE;
    figure(g, seller, daughter, paid ? .876f : 1.206f, 0, PINDA);
    guestHabit = HANDS_TOGETHER;
    int before = stats.actors;
    figure(g, (Guest){4, 3, 0, 4, 5, POST_RIDER}, pilot, paid ? -.94f : -1.174f, 0, FERRY_POST);
    guestHabit = -1;
    if (stats.actors > before) {
        for (int i = 0; i < 2; i++) {
            V at = handsNow[i];
            at.x += (i ? .071f : -.071f);
            at.y += .076f;
            float side = i ? 1 : -1;
            ferryOrange(at, (V){.156f * side, .053f, .02f});
        }
    }
}
void riverLife(const Game *g) {
    float t = g->poseTime * DT;
    flow(g, t);
    lights(g, t);
    ferry(t, g->p.tallrain & NEW_CHANNEL ? 0 : 1);
    rowBoat((V){0, -.438f + .039f * sinf(t * 2), -39.74f}, -PI * .5f, .026f * sinf(t), LEDGER_INK,
            true);
    pinda(g, false);
}
static void fromBank(V from, V target) {
    eye = from;
    yaw = atan2f(target.x - from.x, target.z - from.z);
    pitch = atan2f(from.y - target.y, dist(target.x - from.x, target.z - from.z));
    setSightline();
}
bool rainCamera(const Game *g) {
    bool speaking = g->page == TALK && g->dialog == PINDA;
    if (!speaking && g->page != RAIN_PAGE)
        return false;
    int mode = g->rain.mode;
    float t = g->poseTime * DT;
    if (speaking || mode == RAIN_ASK || mode == RAIN_STORY) {
        fromBank((V){-4.676f, 1.667f, -29.145f}, (V){-5.97f, 1.149f, -27.16f});
        pinda(g, true);
    } else if (mode == RAIN_REST) {
        float away = g->p.tallrain & FERRY_HOME ? 0 : clamp(1 - g->rain.age / 206.f, 0, 1);
        fromBank((V){3.927f, 2.514f, -36.02f}, (V){7.71f + 3 * away, -.321f, -39.782f - 7 * away});
        ferry(t, away);
    } else if (mode == RAIN_POST || mode == RAIN_HOME) {
        fromBank((V){7.753f, 1.654f, -34.779f}, (V){7.748f, .944f, -37.75f});
        ferry(t, 0);
        firstOranges(g, mode == RAIN_POST);
    } else if (mode == RAIN_GATE || mode == RAIN_LISTEN) {
        fromBank((V){2, 7.532f, 21.668f}, (V){2, 7.658f, 29.3f});
        lights(g, t);
    } else if (mode == RAIN_BASKET) {
        fromBank((V){20, 6.279f, 21.622f}, (V){21.35f, 7, 26.2f});
        lights(g, t);
        flow(g, t);
    } else if (mode == RAIN_STAIRWAY || mode == RAIN_STONE) {
        if (mode == RAIN_STAIRWAY)
            fromBank((V){-17.973f, 4.616f, -5.324f}, (V){-18.88f, 3.317f, -.71f});
        else
            fromBank((V){21.07f, 3.96f, -23.633f}, (V){21.07f, .872f, -20.38f});
        flow(g, t);
    } else if (mode == RAIN_PAY || mode == RAIN_BENCH || mode == RAIN_COAT) {
        fromBank((V){-10.17f, 2.107f, -29.491f}, (V){-10.72f, .729f, -26.78f});
    } else
        return false;
    return true;
}
