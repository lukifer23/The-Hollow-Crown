#include "dungeon.h"
#include "animal.h"
#include "pelt.h"
#include "roadtime.h"

// The old survey sheet in turnpanel.c takes its three bearings here.
// There are no concealed rungs. The entire road south of gold is safe.
enum {
    RED_POST = 0xbb4439, OLD_POST = 0x743d37, POST_BEAM = 0x58393a,
    MARL = 0x988476, WET_ROCK = 0x605363, LAST_SNOW = 0xffedc7,
    SAGE_HILL = 0x63785b, MILESTONE = 0x9d9482, POST_TEAL = 0x287784,
    INK_BLUE = 0x273e55, CROSS_GOLD = 0xffc455, VERDIGRIS = 0x8eefde
};

static void picket(float x, float y, float z, bool open) {
    box3(x, y - .26f, z, .123f, 2.99f, .123f, OLD_POST);
    box3(x, y + .13f, z, .164f, .29f, .164f, POST_BEAM);
    if (!open)
        taper(x, y + 2.73f, z, .28f, .052f, .29f, 4, CROSS_GOLD);
}

// A pair of tall ears and a white tail give both posts the same
// silhouette. Until the letter is found this is just a mile marker.
void turnRoad(const Game *g) {
    int area = g->p.area;
    if (area != FIELD && area != BELLWATER)
        return;
    const Site *s = sites + (area == FIELD ? TURN_WAYSIDE : TURN_RIVERSIDE);
    float x = s->x, z = s->z;
    if (!inView(x, z, 3.98f) || dist(x - g->p.x, z - g->p.z) > 43)
        return;
    float y = surface(area, x, z);
    picket(x, y, z, turnOpen(&g->p));
    for (int i = 0; i < 3; ++i)
        box3(x, y + .77f + .17f * i, z, .132f, .082f, .132f, LAST_SNOW);
    if (!turnOpen(&g->p))
        return;
    Color paint = g->p.turn & DRY_WALK ? POST_TEAL : RED_POST;
    // Both walking approaches are east-west. Face the road, leaving
    // the plaque and both ears clear of a traveler reading the sign.
    float top = y + 2.22f;
    box3(x, top, z, .17f, .85f, .807f, CROSS_GOLD);
    box3(x, top + .064f, z, .19f, .727f, .742f, paint);
    int enamel = nv;
    for (int k = -1; k <= 1; k += 2) {
        float a = x + k * .199f;
        box3(a, top + .153f, z - .064f, .022f, .368f, .263f, LAST_SNOW);
        box3(a, top + .346f, z + .263f, .027f, .294f, .155f, LAST_SNOW);
        box3(a, top + .324f, z - .39f, .017f, .149f, .09f, LAST_SNOW);
        box3(a, top + .084f, z - .211f, .021f, .094f, .142f, LAST_SNOW);
        box3(a, top + .088f, z + .129f, .022f, .129f, .062f, LAST_SNOW);
        box3(a, top + .62f, z + .219f, .025f, .163f, .044f, LAST_SNOW);
        box3(a + .027f * k, top + .498f, z + .287f, .013f, .078f, .044f, INK_BLUE);
        float ear = z + .235f + .103f * k;
        limb((V){x, top + .51f, ear}, (V){x, top + 1.486f, ear - .29f + .166f * k}, .126f, .072f, 5, LAST_SNOW);
    }
    aglow(enamel);
    if (!(g->p.turn & PUBLIC_WAY)) {
        float t = g->poseTime * DT;
        int first = nv;
        box3(x, y + 1.275f, z, .147f, .145f, .147f, CROSS_GOLD);
        for (int i = 0; i < 2; ++i)
            limb((V){x, y + 1.34f, z}, (V){x + .61f - .19f * i, y + 1.47f - .13f * i,
                z + .14f * sinf(t * 3 + i)}, .082f, .043f, 4, RED_POST);
        aglow(first);
    }
}

static Color postSoil(float x, float z) {
    float strip = fabsf(z - TURN_ROAD_Z);
    if (z > HARE_LINE)
        strip = fminf(fabsf(fabsf(x) - LANTERN_X), fabsf(z - POST_HILL));
    else if (z < TURN_ROAD_Z)
        strip = fminf(strip, fabsf(x) + .45f);
    float mix = .55f + .23f * sinf(.64f * x + .81f * z) + .17f * cosf(1.11f * x - .91f * z);
    Color green = blend(z > HARE_LINE ? 0x3b5758 : 0x385c45, z > HARE_LINE ? 0x88776b : 0x92a662, mix);
    return blend(green, z > HARE_LINE ? 0xa48b6b : 0xd4ab78, clamp((2.75f - strip) * .56f, 0, 1));
}

static void oldArch(int side) {
    float x = side * TURN_GATE_X, z = TURN_ROAD_Z;
    for (int i = -1; i <= 1; i += 2) {
        float b = z + 1.67f * i;
        box3(x, 0, b, .22f, 3.49f, .222f, OLD_POST);
        box3(x, .037f, b, .285f, .84f, .282f, WET_ROCK);
        box3(x, 2.48f, b, .245f, .261f, .242f, CROSS_GOLD);
        limb((V){x, 3.18f, z + 2.22f * i}, (V){x, 4.38f, z}, .269f, .223f, 5, POST_TEAL);
    }
    box3(x, 2.94f, z, .257f, .38f, 1.98f, RED_POST);
}

static void gooseStone(void) {
    float x = -TURN_FOOT_X, z = -3.93f;
    box3(x, 1.61f, z, .076f, 1.21f, .076f, POST_BEAM);
    box3(x, 2.51f, z, 1.09f, .089f, .08f, CROSS_GOLD);
    for (int i = -1; i <= 1; i += 2)
        limb((V){x - 1.15f, 2.55f, z}, (V){x - .9f, 2.55f + .155f * i, z}, .064f, .05f, 5, CROSS_GOLD);
    limb((V){x - .34f, 2.91f, z}, (V){x + .38f, 2.9f, z}, .333f, .261f, 8, LAST_SNOW);
    limb((V){x - .4f, 2.91f, z}, (V){x - .52f, 3.58f, z}, .19f, .114f, 7, LAST_SNOW);
    limb((V){x - .34f, 3.58f, z}, (V){x - .71f, 3.57f, z}, .165f, .211f, 7, LAST_SNOW);
    limb((V){x - .63f, 3.54f, z}, (V){x - 1.01f, 3.5f, z}, .118f, .064f, 6, CROSS_GOLD);
    limb((V){x + .24f, 2.96f, z}, (V){x + .73f, 3.25f, z}, .221f, .068f, 6, LAST_SNOW);
    for (int i = -1; i <= 1; i += 2) {
        box3(x - .58f, 3.582f, z + i * .181f, .049f, .078f, .036f, INK_BLUE);
        limb((V){x - .21f, 2.91f, z + i * .295f}, (V){x + .34f, 3, z + i * .213f},
             .177f, .1f, 6, 0x91bed5);
    }
}

static void bellStone(void) {
    float x = TURN_FOOT_X, z = -3.93f;
    for (int i = -1; i <= 1; i += 2)
        box3(x + .571f * i, .8f, z, .087f, 2.76f, .112f, OLD_POST);
    box3(x, 3.51f, z, .87f, .19f, .21f, RED_POST);
    taper(x, 2.46f, z, .486f, .412f, .18f, 10, CROSS_GOLD);
    taper(x, 2.64f, z, .412f, .266f, .614f, 10, COPPER);
    taper(x, 3.254f, z, .14f, .146f, .314f, 8, CROSS_GOLD);
    taper(x, 2.217f, z, .132f, .098f, .29f, 6, CROSS_GOLD);
    taper(x, 2.096f, z, .123f, .156f, .121f, 6, LAST_SNOW);
}

static void tableLegs(float x, float z, float w) {
    for (int i = -1; i <= 1; i += 2)
        box3(x + (w - .16f) * i, 0, z, .106f, .86f, .327f, POST_BEAM);
    box3(x, .83f, z, w, .134f, .512f, OLD_POST);
    box3(x, .969f, z, .82f * w, .023f, .379f, LAST_SNOW);
}

void postHills(void) {
    for (int z = -19; z < 20; ++z)
        for (int x = -20; x < 20; ++x)
            quad3((V){x, 0, z}, (V){x + 1, 0, z}, (V){x + 1, 0, z + 1}, (V){x, 0, z + 1},
                  postSoil(x, z), postSoil(x + 1, z), postSoil(x + 1, z + 1), postSoil(x, z + 1));
    for (int i = 0; i < 3; ++i) {
        float x = (i - 1) * 12.5f;
        float h = i == trueSky(1) ? 24 : 13.4f + 1.7f * i;
        float z = 31.25f - 1.3f * i;
        // Cut the snow cap on the last ring rather than laying two
        // cones on top of each other.
        taper(x, -2, z, 13, 3.61f, h * .74f, 7, i == 0 ? WET_ROCK : 0x676885);
        taper(x, h * .74f - 2, z, 3.61f, .042f, h * .26f, 7, LAST_SNOW);
    }
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 13; ++i) {
            float h = 4.84f + (i * 11 + side) % 6;
            float a = -16.82f + i * 2.95f;
            bool road = fabsf(a - TURN_ROAD_Z) < 3;
            boulder(side * 22.36f, -1.26f, a, 4.14f, road ? 2.18f : h, i % 2 ? WET_ROCK : MARL, i + 19);
            if (i % 3 && !road)
                woodBeyond(side * 19.25f, a, .24f, h + .54f, i + 15);
        }
        for (int i = 0; i < 6; ++i) {
            float x = side * (1.75f + i * 3.84f);
            boulder(x, -1.71f, 21.34f, 4.22f, 4.17f + i * .63f, SAGE_HILL, 28 + i);
            boulder(x, -1.47f, -22.3f, 4.56f, 5.23f + i * .42f, MARL, 67 + i);
            woodBeyond(x, 18.71f, .19f, 2.93f + (i * 7) % 3, 11 + i);
            if (i && !(i % 2))
                woodBeyond(x + 1.29f, -18.58f, .24f, 6.54f, i + 34);
        }
        oldArch(side);
        float x = side * TURN_FOOT_X;
        box3(x, -.03f, -3.93f, .54f, .396f, .44f, WET_ROCK);
        box3(x, .36f, -3.93f, .446f, .973f, .363f, MILESTONE);
        box3(x, 1.33f, -3.93f, .512f, .31f, .4f, POST_TEAL);
        box3(x, .54f, -4.32f, .324f, .59f, .043f, INK_BLUE);
        box3(0, .012f, HARE_LINE + .166f * side, 18.06f, .019f, .038f, INK_BLUE);
        dais(side * LANTERN_X, .018f, LANTERN_Z, LANTERN_R + .11f, .31f, 24, INK_BLUE);
    }
    int first = nv;
    box3(0, .011f, HARE_LINE, 18.12f, .021f, .105f, CROSS_GOLD);
    aglow(first);
    gooseStone();
    bellStone();
    tableLegs(0, -12.27f, 1.42f);
    // An address for every notch on the surveyor's paper. A missing
    // door at the end of the row.
    for (int i = 0; i < 7; ++i)
        box3(.26f * (i - 3), .994f, -12.19f, .059f, .012f, .09f, i == 6 ? RED_POST : POST_TEAL);
    for (int i = -1; i <= 1; i += 2)
        taper(1.12f * i, .976f, -12.22f, .113f, .068f, .21f, 6, INK_BLUE);
    tableLegs(-3.5f, -3.28f, .936f);
    for (int i = -1; i <= 1; i++) {
        float x = -3.5f + .598f * i;
        box3(x, .997f, -3.33f, .053f, .553f, .063f, POST_BEAM);
        wheel((V){x, 1.462f, -3.436f}, .271f, .087f, 12, CROSS_GOLD);
        limb((V){x, 1.462f, -3.39f}, (V){x, 1.462f, -3.435f}, .205f, .201f, 12, POST_TEAL);
    }
    // Strike the challenge bell, well away from the hanging one.
    box3(3.5f, 0, -3.28f, .42f, .86f, .36f, OLD_POST);
    taper(3.5f, .86f, -3.28f, .49f, .21f, .63f, 8, RED_POST);
    for (int i = -1; i <= 1; i += 2)
        limb((V){3.5f + i * .09f, 1.34f, -3.28f}, (V){3.5f + i * .24f, 1.998f, -3.38f},
             .113f, .057f, 6, CROSS_GOLD);
    // The delivery counter starts empty.
    tableLegs(6, -12.26f, 1.06f);
}

static void laneLamp(int side, bool active, bool held) {
    float x = LANTERN_X * side, z = LANTERN_Z;
    Color c = held ? VERDIGRIS : active ? CROSS_GOLD : MILESTONE;
    int first = nv;
    dais(x, .05f, z, LANTERN_R, held ? .228f : .164f, 24, c);
    dais(x, .042f, z, .755f, .115f, 10, c);
    if (active) {
        box3(x, .027f, z, .265f, .024f, .29f, c);
        for (int s = -1; s <= 1; s += 2)
            box3(x + s * .17f, .032f, z + .47f, .072f, .024f, .153f, c);
        aglow(first);
    }
}

static void surveyLines(const Game *g) {
    const Save *p = &g->p;
    unsigned k = p->turn;
    bool match = turnSurveyed(k);
    for (int side = -1; side <= 1; side += 2) {
        bool stamped = k & (side > 0 ? POST_BELL_PRINT : GOOSE_PRINT);
        bool open = (k & PUBLIC_WAY) || (side > 0) == !!(k & TURN_EAST);
        float x = side * TURN_FOOT_X;
        if (!open) {
            box3(side * TURN_GATE_X, .73f, TURN_ROAD_Z, .178f, .216f, 1.63f, OLD_POST);
            for (int i = -1; i <= 1; i += 2)
                box3(side * TURN_GATE_X, .689f, TURN_ROAD_Z + i * .252f, .202f, .304f, .131f, CROSS_GOLD);
        }
        int start = nv;
        box3(x, .657f, -4.38f, .171f, .364f, .043f, stamped ? VERDIGRIS : CROSS_GOLD);
        if (match && !(k & PUBLIC_WAY)) {
            for (int i = 1; i <= 14; ++i) {
                float u = x * i / 14;
                box3(u, .012f, TURN_ROAD_Z, .28f, .021f, .042f, stamped ? VERDIGRIS : CROSS_GOLD);
            }
            box3(x, .013f, TURN_ROAD_Z + .598f, .038f, .022f, .55f, stamped ? VERDIGRIS : CROSS_GOLD);
        }
        if (match)
            aglow(start);
    }
    if (k & SET_GLASS) {
        int start = nv;
        for (int i = -1; i <= 1; i++)
            limb((V){-3.5f + .598f * i, 1.462f, -3.44f}, (V){-3.5f + .598f * i, 1.462f, -3.46f},
                 .189f, .18f, 12, VERDIGRIS);
        aglow(start);
    }
}

static const Guest olwen = {7, 2, 3, 0, 1, LAMP_CAPE};
static const Guest corin = {2, 3, 4, 6, 2, WARDEN_SASH};

static void cartTraffic(const Game *g) {
    const StreetTraffic *m = &g->traffic;
    if (!m->here || !inView(m->x, m->z, 2.7f))
        return;
    int side = m->tick < MAIL_CYCLE ? 1 : -1;
    float x = m->x, z = m->z;
    if (g->p.turn & DRY_WALK) {
        keepingUp(g, olwen, (V){x, 0, z}, side * .5f * PI, x * side, 39 * 60.f / WALK_PASS, 815);
        return;
    }
    // A short clockwork coach. The brass spring in the back winds
    // the wheels. Corin rides in front with the bag of letters.
    if (fabsf(eye.x - x) < 1.91f && fabsf(eye.z - z) < 1.05f && eye.y < 2.47f)
        return;
    contact(HARES_TURN, x, z, 1.62f, .831f, 174);
    box3(x, .438f, z, 1.456f, .252f, .647f, POST_BEAM);
    box3(x, .698f, z, 1.408f, .347f, .605f, RED_POST);
    box3(x, 1.056f, z, 1.418f, .075f, .658f, CROSS_GOLD);
    float spin = -x / .459f;
    for (int i = -1; i <= 1; i += 2) {
        float u = x + i * .984f;
        for (int j = -1; j <= 1; j += 2) {
            float v = z + j * .752f;
            wheel((V){u, .463f, v}, .459f, .091f, 12, POST_BEAM);
            wheel((V){u, .463f, v}, .373f, .055f, 12, CROSS_GOLD);
            for (int k = 0; k < 3; ++k) {
                float a = spin + k * PI / 3;
                float du = cosf(a) * .341f, h = sinf(a) * .341f;
                limb((V){u - du, .463f - h, v}, (V){u + du, .463f + h, v}, .034f, .034f, 4, OLD_POST);
            }
            box3(u, .373f, v, .101f, .187f, .058f, CROSS_GOLD);
        }
        float b = x - side * (.69f + i * .523f);
        box3(b, 1.132f, z, .493f, .657f, .571f, POST_TEAL);
        box3(b + side * .098f, 1.17f, z, .041f, .649f, .592f, VERDIGRIS);
    }
    box3(x - side * .69f, 1.797f, z, 1.04f, .11f, .642f, LAST_SNOW);
    box3(x - side * .66f, 1.908f, z, .853f, .178f, .573f, RED_POST);
    // The seated pose starts at the soles. Give Corin a driver's box,
    // footboard and back rest above the moving axle.
    float seat = x + side * .785f;
    box3(seat, 1.132f, z, .34f, .425f, .502f, OLD_POST);
    box3(seat, 1.54f, z, .353f, .102f, .511f, CROSS_GOLD);
    box3(seat - side * .342f, 1.437f, z, .071f, .668f, .513f, OLD_POST);
    box3(x + side * 1.293f, 1.13f, z, .126f, .381f, .413f, OLD_POST);
    Guest driver = corin;
    driver.outfit |= SITTING_DOWN;
    figure(g, driver, (V){seat, 1.139f, z}, side * .5f * PI, 0, 816);
}

static void awnings(const Game *g) {
    // A long, slung canvas roof. Open the bay between the traveler
    // and a high camera, leaving the other bays and their scallops.
    float left = fminf(g->p.x, eye.x) - 1.97f;
    float right = fmaxf(g->p.x, eye.x) + 1.97f;
    bool cut = eye.y > 2.87f && fminf(g->p.z, eye.z) < -4 && fmaxf(g->p.z, eye.z) > -8.5f;
    for (int i = -5; i <= 5; ++i) {
        float x = i * 2.96f;
        if ((cut && x > left && x < right) || !inView(x, TURN_ROAD_Z, 4.5f))
            continue;
        for (int j = -1; j <= 1; j += 2) {
            float edge = TURN_ROAD_Z + j * 1.923f;
            Color c = (i & 1) ? POST_TEAL : 0x47728a;
            // Brass ties, high enough for a walker. The ridge and side
            // ropes run through the posts of the two existing arches.
            if (i & 1)
                limb((V){x, 3.7f, TURN_ROAD_Z}, (V){x, 3.03f, edge}, .072f, .084f, 4, OLD_POST);
            if (i == -5 || i == 5) {
                float end = copysignf(TURN_GATE_X, x);
                limb((V){x, 3.123f, edge}, (V){end, 3.28f, TURN_ROAD_Z + j * 1.67f}, .074f, .089f, 4, OLD_POST);
                limb((V){x, 3.784f, TURN_ROAD_Z + j * .088f}, (V){end, 4.25f, TURN_ROAD_Z + j * .104f},
                     .069f, .065f, 4, CROSS_GOLD);
            }
            quad((V){x - 1.48f, 3.77f, TURN_ROAD_Z}, (V){x + 1.48f, 3.77f, TURN_ROAD_Z},
                 (V){x + 1.48f, 3.113f, edge}, (V){x - 1.48f, 3.113f, edge}, c);
            box3(x, 3.034f, edge, 1.48f, .124f, .053f, CROSS_GOLD);
            for (int k = -1; k <= 1; ++k) {
                float u = x + k * .986f;
                limb((V){u, 3.046f, edge}, (V){u, 2.843f, edge}, .42f, .25f, 4, c);
            }
        }
    }
}

static void marketShelf(const Game *g) {
    bool coach = g->p.turn & MAIL_COACH;
    if (!inView(6, -12.26f, 3))
        return;
    for (int side = -1; side <= 1; side += 2)
        box3(6 + side * .924f, 0, -12.61f, .078f, 2.55f, .075f, POST_BEAM);
    box3(6, 2.534f, -12.34f, 1.28f, .139f, .846f, coach ? POST_TEAL : RED_POST);
    box3(6, 2.412f, -11.594f, 1.27f, .147f, .078f, LAST_SNOW);
    if (coach) {
        for (int i = 0; i < 5; ++i) {
            float x = 5.33f + i * .32f, z = -12.26f + .145f * (i % 2);
            float h = .29f + .131f * (i * 7 % 3);
            taper(x, .995f, z, .148f, .115f, h, 5, POST_TEAL);
            taper(x, .995f + h, z, .12f, .001f, .16f, 5, VERDIGRIS);
        }
    } else {
        taper(6, 1, -12.26f, .26f, .445f, .46f, 9, INK_BLUE);
        taper(6, 1.46f, -12.26f, .39f, .376f, .018f, 9, CROSS_GOLD);
        for (int i = 0; i < 3; ++i) {
            float a = fmodf(g->poseTime * DT + i * .45f, 1.35f);
            float u = 6 + .125f * sinf(a * 4);
            taper(u, 1.52f + a * .54f, -12.26f, .044f, .071f, .081f, 5, LAST_SNOW);
        }
        for (int i = -1; i <= 1; i += 2)
            taper(6 + i * .649f, .995f, -12.26f, .105f, .174f, .168f, 7, RED_POST);
    }
}

static void blueCloth(float x, float z) {
    box3(x, .007f, z, 1.62f, .014f, .89f, 0x376fc4);
    for (int side = -1; side <= 1; side += 2) {
        for (int j = 0; j < 2; j++) {
            Color c = j ? LAST_SNOW : CROSS_GOLD;
            box3(x, .022f, z + side * (.816f - .077f * j), 1.58f, .007f, .021f, c);
            box3(x + side * (1.546f - .077f * j), .022f, z, .021f, .007f, .699f, c);
        }
        for (int i = -6; i <= 6; ++i)
            box3(x + side * 1.667f, .008f, z + .131f * i, .05f, .011f, .032f, LAST_SNOW);
    }
}

static void teaAndToast(float x, float z, float t) {
    taper(x, .18f, z, .26f, .351f, .534f, 7, POST_BEAM);
    taper(x, .712f, z, .783f, .783f, .121f, 14, OLD_POST);
    taper(x, .837f, z, .75f, .72f, .027f, 14, CROSS_GOLD);
    for (int i = -1; i <= 1; i += 2) {
        // Two different cups. One full right to the top.
        float u = x + .38f * i, v = z + .213f;
        Color c = i < 0 ? RED_POST : POST_TEAL;
        taper(u, .868f, v, .154f, .186f, .036f, 9, LAST_SNOW);
        taper(u, .906f, v, .083f, .13f, .184f, 9, c);
        taper(u, 1.092f, v, .129f, .127f, .02f, 9, LAST_SNOW);
        taper(u, 1.114f, v, .114f, .113f, .008f, 9, 0xa0492c);
        limb((V){u + i * .1f, 1.064f, v}, (V){u + i * .183f, 1.02f, v}, .025f, .022f, 5, c);
        limb((V){u + i * .183f, 1.02f, v}, (V){u + i * .094f, .954f, v}, .024f, .023f, 5, c);
        for (int n = 0; n < 3; ++n) {
            float h = fmodf(t + n * .471f + 1 + i, 1.41f);
            float r = .026f * (1.41f - h);
            taper(u + .061f * sinf(h * 5 + i), 1.128f + h * .228f, v, r, r * .87f, .061f, 5, LAST_SNOW);
        }
    }
    box3(x, .886f, z - .247f, .251f, .039f, .224f, LAST_SNOW);
    for (int i = 0; i < 3; ++i)
        box3(x + .043f*(i%2), .932f + .061f*i, z - .262f, .162f, .058f, .138f, i == 1 ? OLD_POST : 0xd68746);
    box3(x, 1.117f, z - .28f, .052f, .027f, .047f, 0xffed7b);
}

// Keep visits legible without adding a permanent obstacle in an old
// traveler's path. The two innkeepers only sit for the actual exchange
// or when rereading the menus, never while free to travel to the inns.
static void breakfastScene(const Game *g) {
    float x = BREAKFAST_X, z = BREAKFAST_Z, t = g->poseTime * DT;
    if (!inView(x, z, 2.94f))
        return;
    blueCloth(x, z);
    for (int i = 0; i < 22; ++i) {
        float u = x - 3.28f + .343f * i, v = z - 2.117f - .319f * (i * 7 % 4);
        float h = .42f + .11f * (i * 11 % 6), sway = .07f * sinf(t * 2 + u);
        if (i % 4 == 2 || !inView(u, v, 1.31f))
            continue;
        taper(u, -.03f, v, .291f, .041f, h * .78f, 5, i % 2 ? 0x568458 : 0x649259);
        for (int j = -1; j <= 1; j += 2) {
            float a = u + j * .121f + sway, b = h * (.78f + .13f * j);
            limb((V){u, .01f, v}, (V){a, b, v}, .034f, .022f, 3, 0x7a964c);
            taper(a, b, v, .046f, .107f, .102f, 6, j > 0 ? LAST_SNOW : i%3 ? CROSS_GOLD : 0xf59e70);
        }
    }
    bool sitting = g->page == HAUL_PAGE && g->haul.mode == GOOSE_GUESTS;
    if (sitting) {
        for (int i = -1; i <= 1; i += 2) {
            taper(x + 1.21f * i, .04f, z - .26f, .292f, .23f, .477f, 7, POST_BEAM);
            taper(x + 1.21f * i, .516f, z - .26f, .39f, .393f, .121f, 8, i > 0 ? POST_TEAL : OLD_POST);
        }
        visitor(g, INNKEEPER, (V){x - 1.21f, .024f, z - .26f}, .977f, 0, true);
        Guest hettie = hettieLook;
        hettie.outfit |= SITTING_DOWN;
        figure(g, hettie, (V){x + 1.21f, .024f, z - .26f}, -.977f, 0, 3);
        teaAndToast(x, z, t);
    } else if (!(g->p.postscript & GOOSE_BAG)) {
        for (int i = -1; i <= 1; i += 2) {
            float u = x + .763f * i, v = z - .203f;
            Color ribbon = i < 0 ? RED_POST : POST_TEAL;
            box3(u, .033f, v, .318f, .369f, .295f, 0xe2ab62);
            box3(u, .028f, v, .057f, .392f, .306f, ribbon);
            box3(u, .026f, v, .331f, .387f, .052f, ribbon);
            box3(u - .159f, .415f, v, .072f, .022f, .154f, LAST_SNOW);
        }
    } else {
        for (int i = -1; i <= 1; i += 2) {
            float u = x + .7f * i;
            box3(u, .031f, z, .231f, .053f, .364f, LAST_SNOW);
            for (int j = 0; j < 4; ++j)
                box3(u, .086f, z + .118f * j - .195f, j ? .19f : .117f, .009f, .019f, j ? POST_BEAM : RED_POST);
            if (g->p.postscript & SHARED_MORNING)
                taper(u, .107f, z - .121f, .086f, .152f, .199f, 8, i > 0 ? RED_POST : POST_TEAL);
        }
    }
    float u = x + (sitting ? -.094f : 1.392f), v = z + (sitting ? -.98f : .394f);
    if (sitting || (dist(g->p.x - u, g->p.z - v) > .61f && dist(eye.x - u, eye.z - v) > .87f)) {
        float turn = sitting ? .2f : atan2f(g->p.x - u, g->p.z - v);
        valleyAnimal(BARLEY_GOOSE, (V){u, sitting ? .404f : .23f, v}, turn + .26f * sinf(t * 1.4f),
                     t, 0, 0, 1, (Point){0}, 0, .33f + .31f * sinf(t * 1.85f));
    }
}

void turnScene(const Game *g) {
    const Save *p = &g->p;
    const HareWatch *t = &g->hares;
    surveyLines(g);
    for (int i = 0; i < 2; ++i) {
        int side = i ? 1 : -1;
        bool held = t->anchor && (t->anchor == SURE_FOE) == ((side > 0) != t->reversed);
        laneLamp(side, hostile(g, SWIFT_FOE) && hostile(g, SURE_FOE), held);
        // The keeper has the road. The other surveyor takes the cart.
        if (p->turn & (i ? MAIL_COACH : DRY_WALK))
            continue;
        const MapWalker *w = g->surveyors + i;
        if (dist(w->x - p->x, w->z - p->z) > .63f && dist(w->x - eye.x, w->z - eye.z) > .95f)
            keepingUp(g, i ? corin : olwen, (V){w->x, 0, w->z}, w->yaw, w->distance, w->pace, 815 + i);
    }
    if (t->anchor) {
        const Enemy *e = g->enemy + t->anchor;
        int first = nv;
        for (int i = 0; i < 3; ++i)
            dais(e->x, .21f + .36f * i, e->z, .78f, .091f, 14, VERDIGRIS);
        aglow(first);
    }
    if (p->turn & PUBLIC_WAY) {
        if (p->turn & DRY_WALK)
            awnings(g);
        breakfastScene(g);
        marketShelf(g);
        cartTraffic(g);
    }
}
