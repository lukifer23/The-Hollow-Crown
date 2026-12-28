#include "dungeon.h"
#include "animal.h"
#include "pelt.h"

enum {
    OLD_BRASS = 0xb76631,
    GILT_EDGE = 0xffd557,
    CREAM_SAIL = 0xffe6ae,
    TOW_ROPE = 0x52dddc,
    NIGHT_BLUE = 0x27304f,
    SCHOOL_PAINT = 0x3c8494,
    MOUSE_PINK = 0xf5a494,
    JET = 0x281f37,
    CRUST = 0xcc6d35,
    BERRY = 0x8c2346
};

static float ease(float f) {
    f = clamp(f, 0, 1);
    return f * f * (3 - 2 * f);
}

static void provisions(const Frame *m, int i, bool wet) {
    Frame a = joint(m, (V){0, .307f, -.116f}, 0, .09f, 0);
    if (i == CHIVE) {
        // A rind and two cut faces.
        V left = {-.135f, 0, -.052f}, right = {.135f, 0, -.052f}, tip = {0, 0, .091f};
        V l = to(&a, left), r = to(&a, right), t = to(&a, tip);
        V u = to(&a, (V){left.x, .088f, left.z}), v = to(&a, (V){right.x, .088f, right.z}),
          w = to(&a, (V){0, .088f, tip.z});
        tri(u, w, v, 0xffec83);
        quad(l, u, v, r, 0xe69d39);
        quad(l, t, w, u, 0xfecb53);
        quad(r, v, w, t, 0xfecb53);
        for (int k = -1; k <= 1; k += 2)
            bead(&a, (V){k * .053f, .087f, -.013f}, (V){.019f, .007f, .013f}, 5, 0xdf8f34);
    } else if (i == SKEIN) {
        rod(&a, (V){-.166f, .07f, 0}, (V){.166f, .07f, 0}, .079f, .079f, 9, 0xbe3852);
        for (int k = -1; k <= 1; k += 2) {
            rod(&a, (V){.08f * k, .07f, 0}, (V){.108f * k, .07f, 0}, .086f, .086f, 9, CREAM_SAIL);
            rod(&a, (V){.166f * k, .07f, 0}, (V){.174f * k, .07f, 0}, .045f, .045f, 7, CREAM_SAIL);
        }
    } else if (i == TEACAKE) {
        rod(&a, (V){0, 0, 0}, (V){0, .127f, 0}, .063f, .089f, 9, 0x80a8cc);
        rod(&a, (V){0, .121f, 0}, (V){0, .144f, 0}, .094f, .094f, 9, 0xecffff);
        rod(&a, (V){0, .141f, 0}, (V){0, .149f, 0}, .074f, .074f, 9, wet ? TOW_ROPE : NIGHT_BLUE);
        for (int k = -1; k <= 1; k += 2)
            rod(&a, (V){.07f, .079f + .043f * k, 0}, (V){.128f, .079f, 0}, .018f, .017f, 6,
                0xecffff);
    } else {
        rod(&a, (V){0, 0, 0}, (V){0, .077f, 0}, .087f, .134f, 10, CRUST);
        bead(&a, (V){0, .077f, 0}, (V){.114f, .029f, .114f}, 9, BERRY);
        for (int k = -1; k <= 1; k += 2) {
            rod(&a, (V){.053f * k, .101f, -.099f}, (V){.053f * k, .101f, .099f}, .014f, .014f, 5,
                0xffbd67);
            rod(&a, (V){-.1f, .109f, .048f * k}, (V){.1f, .109f, .048f * k}, .014f, .014f, 5,
                0xffbd67);
        }
    }
}

static void travelerMouse(Frame floor, int i, float phase, float step, bool packed, bool wet,
                          bool detail) {
    static const Color coat[] = {0x985c47, 0x6d6178, 0xf0c99e, 0x504256};
    Color c = coat[i], wrap = passengers[i].scarf;
    float flick = .065f * sinf(phase * .39f + i), trot = sinf(phase) * step;
    for (int k = -1; k <= 1; k += 2) {
        bead(&floor, (V){.07f * k, .031f + .052f * fmaxf(0, k * trot), .022f + .062f * k * trot},
             (V){.046f, .032f, .069f}, 5, MOUSE_PINK);
    }
    Frame m = joint(&floor, (V){0, .018f * fabsf(trot), 0}, 0, .05f * trot, 0);
    bead(&m, (V){0, .172f, -.015f}, (V){.14f, .158f, .176f}, detail ? 9 : 6, c);
    rod(&m, (V){0, .145f, -.15f}, (V){flick, .065f, -.265f}, .018f, .013f, 5, MOUSE_PINK);
    rod(&m, (V){flick, .065f, -.265f}, (V){.12f + flick, .084f, -.37f}, .013f, .007f, 5,
        MOUSE_PINK);
    bead(&m, (V){0, .247f, .071f}, (V){.16f, .052f, .149f}, 8, wrap);
    rod(&m, (V){-.137f, .25f, .071f}, (V){-.18f, .162f, -.04f + flick}, .037f, .03f, 5, wrap);
    Frame head = joint(&m, (V){0, .32f, .12f}, flick, .089f * cosf(phase * .31f), 0);
    rod(&head, (V){0, .008f, -.062f}, (V){0, -.039f, .176f}, .123f, .033f, 9, c);
    bead(&head, (V){0, -.031f, .18f}, (V){.029f, .026f, .024f}, 6, JET);
    for (int k = -1; k <= 1; k += 2) {
        bead(&head, (V){.104f * k, .113f, -.041f}, (V){.092f, .099f, .042f}, 8, c);
        bead(&head, (V){.104f * k, .112f, -.012f}, (V){.065f, .074f, .023f}, 7, MOUSE_PINK);
        bead(&head, (V){.074f * k, .018f, .055f}, (V){.024f, .027f, .024f}, 6, JET);
        if (detail) {
            bead(&head, (V){.078f * k, .03f, .069f}, (V){.009f, .009f, .009f}, 4, 0xffffff);
            rod(&head, (V){.035f * k, -.04f, .123f}, (V){.154f * k, -.031f, .162f}, .004f, .002f, 3,
                CREAM_SAIL);
        }
    }
    if (packed)
        provisions(&m, i, wet);
}

// Four gold eyelets, a rope across the middle and a blue spool slid by hand.
static void vessel(Frame deck, float spindle, bool close) {
    const Frame *b = &deck;
    int sides = close ? 28 : 16;
    rod(b, (V){0, -.19f, 0}, (V){0, -.044f, 0}, .885f, .997f, sides, OLD_BRASS);
    rod(b, (V){0, -.044f, 0}, (V){0, 0, 0}, 1, 1, sides, GILT_EDGE);
    rod(b, (V){0, 0, 0}, (V){0, .013f, 0}, .9f, .905f, sides, 0xe69439);
    for (int x = -1; x <= 1; x += 2)
        for (int z = -1; z <= 1; z += 2) {
            float a = x * .289f, d = z * .254f;
            rod(b, (V){a, .01f, d}, (V){a, .025f, d}, .119f, .128f, 9, CREAM_SAIL);
            rod(b, (V){a, .025f, d}, (V){a, .033f, d}, .093f, .091f, 9, 0x604034);
        }
    rod(b, (V){-.71f, .043f, -.532f}, (V){.71f, .043f, -.532f}, .034f, .034f, 7, NIGHT_BLUE);
    for (int k = -3; k <= 3; ++k)
        rod(b, (V){.194f * k, .059f, -.608f}, (V){.194f * k, .059f, -.701f}, .022f, .022f, 6,
            CREAM_SAIL);
    float x = .194f * spindle;
    rod(b, (V){x, .029f, -.52f}, (V){x, .23f, -.52f}, .127f, .124f, 9, 0x166891);
    for (int j = 0; j < 2; ++j) {
        float y = .03f + j * .182f;
        rod(b, (V){x, y, -.52f}, (V){x, y + .03f, -.52f}, .143f, .143f, 9, TOW_ROPE);
    }
    rod(b, (V){x, .239f, -.52f}, (V){x, .249f, -.52f}, .066f, .066f, 7, NIGHT_BLUE);
}

static void passage(const Game *g, V center, bool close) {
    const ButtonBoat *b = &g->tub;
    unsigned landed = buttonLog(g);
    float t = g->poseTime * DT;
    bool racing = close && b->mode == CAST_OFF, choosing = close && b->mode == AT_THE_QUAY;
    bool tea = picnicReady(landed),
         wet = close && (racing || choosing) ? b->wet : weatherAt(&g->p).rain > .25f;
    float way = racing ? ease((b->age - TIE_OFF) / (float)(CROSS_TUB - TIE_OFF))
                : close && b->mode == AT_FAR_BANK ? 1
                                                  : 0;
    float height = center.y + .143f + .011f * sinf(t * 3.1f);
    if (choosing || racing)
        way += ease(b->haul);
    float z = center.z - .63f + 1.26f * way;
    height += choosing || racing ? .178f * fabsf(b->tilt) : 0;
    float roll = choosing || racing ? -.71f * b->tilt : 0;
    Frame base = stood((V){center.x, height, z}, 0, 1);
    Frame deck = joint(&base, (V){0}, 0, 0, roll + .018f * sinf(t * 2.45f));
    if (!tea)
        vessel(deck, choosing || racing ? b->spindle : 0, close);
    for (int j = -1; !tea && j <= 1; j += 2) {
        V hook = to(&deck, (V){0, .02f, j * .945f}),
          pin = {center.x, center.y + .28f, center.z + 1.83f * j};
        limb(hook, pin, .013f, .016f, 5, TOW_ROPE);
        if (way > 0 && way < 1) {
            float h = center.y + .024f;
            V trail = {center.x + j * 1.06f, h, z - .27f};
            limb((V){center.x + j * .88f, h, z - .026f}, trail, .021f, .04f, 6, 0xbfffff);
            limb(trail, (V){center.x + j * 1.27f, h, z - .75f}, .04f, .011f, 6, 0xeaffff);
        }
    }
    for (int i = 0; i < MICE; ++i) {
        bool far = landed & (1u << i);
        float along = (i - 1.5f) * .612f;
        V near = {center.x + along, center.y + .21f, center.z - 1.879f};
        V other = {center.x + along, center.y + .21f, center.z + 1.914f};
        float face = far ? PI : 0, march = 0;
        V at = far ? other : near;
        if (!far && (racing || choosing)) {
            // Haul the empty button home before the next pair boards.
            float board = ease(b->board[i]) * (1 - ease(b->haul)),
                  off = racing ? ease((b->age - CROSS_TUB) / (float)(ALL_ASHORE - CROSS_TUB)) : 0;
            float side = i == b->pilot ? -1 : 1;
            V chair = to(&deck, (V){side * .483f, .026f, .12f});
            float arch = sinf(board * PI) + sinf(off * PI) * board;
#define AT(axis) (near.axis + board * (chair.axis - near.axis + off * (other.axis - chair.axis)))
            at = (V){AT(x), AT(y) + .299f * arch, AT(z)};
#undef AT
            march = arch;
            face = side * board * (1.93f + .97f * off);
        }
        if (tea) {
            face = atan2f(-along, -1.13f);
            at.y += .14f;
            at.x += .02f * sinf(t * 5 + i);
        } else if (!close && !far) {
            // Chive sets off. The next three follow, including the pie.
            float beat = t * 1.26f - .25f * i;
            at.x += .744f * sinf(beat);
            face = 1.57f * clamp(cosf(beat) * 4, -1, 1);
            march = fabsf(cosf(beat));
        }
        travelerMouse(stood(at, face, 1), i, t * 11 + i * 3, march, !tea, wet, close);
    }
}

static void highTea(V c, bool close) {
    float x = c.x, y = c.y + .297f, z = c.z;
    box3(x, y, z, 1.175f, .035f, 2.084f, 0xc93f50);
    for (int i = -3; i <= 3; ++i) {
        box3(x + i * .342f, y + .035f, z, .043f, .009f, 2.081f, 0xe98b79);
        box3(x, y + .044f, z + i * .59f, 1.174f, .009f, .069f, 0xf6cd90);
    }
    for (int i = 0; i < 4; ++i) {
        float a = i * PI * .5f;
        float u = x + .62f * sinf(a), v = z + .69f * cosf(a);
        taper(u, y + .054f, v, .174f, .201f, .034f, 10, CREAM_SAIL);
        Frame plate = stood((V){u, y - .22f, v + .09f}, 0, close ? 1.1f : 1);
        if (i == SKEIN) {
            // The rug is underfoot. Give Skein the crust with the most berries.
            taper(u, y + .088f, v, .124f, .129f, .071f, 9, CRUST);
            for (int k = -1; k <= 1; ++k)
                taper(u + k * .061f, y + .16f, v + (k ? .036f : -.051f), .059f, .031f, .056f, 7,
                      BERRY);
        } else
            provisions(&plate, i, false);
    }
    taper(x, y + .054f, z, .332f, .357f, .058f, 14, 0xe5faff);
    taper(x, y + .112f, z, .24f, .231f, .009f, 12, 0xffb94c);
}

// A few drops on the two open strips of water. Each crown spreads
// where its streak ends, clear of the button and the picnic rug.
static void patter(V c, float t) {
    for (int j = 0; j < 9; ++j) {
        float beat = t * (1.13f + j * .081f) + j * .42f;
        float u = beat - floorf(beat);
        float x = c.x + (j & 1 ? -1 : 1) * (1.315f + (j % 3) * .129f);
        float y = c.y + .029f, z = c.z + (j - 4) * .36f;
        if (u < .55f) {
            float high = 1.73f * (1 - u / .55f);
            limb((V){x - .08f * high, y + high, z},
                 (V){x - .08f * high - .027f, y + high + .245f, z}, .016f, .009f, 4, 0xb5eeff);
        } else {
            float size = (u - .55f) * .42f;
            if (size < .02f)
                continue;
            V here = {x, y, z + size};
            Color ring = mixed(0xeeffff, SCHOOL_PAINT, (u - .55f) / .45f);
            for (int k = 1; k <= 7; ++k) {
                float angle = k * (2 * PI / 7);
                V there = {x + size * sinf(angle), y, z + size * cosf(angle)};
                quad(here, there, (V){there.x, y + .028f, there.z}, (V){here.x, y + .028f, here.z},
                     ring);
                here = there;
            }
        }
    }
}

static void tub(const Game *g, V c, bool close) {
    float x = c.x, y = c.y, z = c.z;
    float t = g->poseTime * DT;
    box3(x, y - .47f, z, 2.45f, .44f, 2.11f, SCHOOL_PAINT);
    box3(x, y - .077f, z, 2.41f, .077f, 1.76f, 0x378e9f);
    for (int d = -1; d <= 1; d += 2) {
        box3(x + d * 2.16f, y - .38f, z, .33f, .55f, 1.722f, 0x87503a);
        box3(x + d * 2.16f, y + .152f, z, .346f, .059f, 1.722f, GILT_EDGE);
        box3(x, y - .4f, z + d * 1.921f, 2.504f, .611f, .237f, 0xba7948);
        box3(x, y + .034f, z + d * 2.16f, 2.517f, .075f, .021f, GILT_EDGE);
        for (int j = -1; j <= 1; j += 2)
            box3(x + j * 2.1f, y - 1.37f, z + d * 1.82f, .115f, 1.451f, .125f, 0x6b4235);
        for (int j = -1; j <= 1; ++j)
            box3(x + d * (1.42f + .079f * sinf(t + j * 1.27f)), y + .001f, z + .98f * j, .144f,
                 .007f, .021f, 0x85dddd);
    }
    bool served = picnicReady(buttonLog(g));
    bool choosing = g->tub.mode == AT_THE_QUAY || g->tub.mode == CAST_OFF;
    if (close && (choosing ? g->tub.wet : weatherAt(&g->p).rain > .25f))
        patter(c, t);
    if (served)
        highTea(c, close);
    passage(g, c, close);
    float turn = served ? -PI * .5f : -1.77f + .29f * sinf(t * 1.74f);
    valleyAnimal(BARLEY_GOOSE, (V){x + 2.126f, y + .213f, z}, turn, t, 0, 0, 1, (Point){0}, 0,
                 served ? .4f + .4f * sinf(t * 1.72f) : 0);
    if (!close) {
        // The flag, the button and the map agree, even with the sound off.
        float pole = x - .63f, f = z + 1.92f;
        taper(pole, y + .209f, f, .061f, .049f, 2.581f, 7, NIGHT_BLUE);
        box3(pole + .536f, y + 2.012f, f, .523f, .681f, .035f, 0xf5cc73);
        for (int d = -1; d <= 1; d += 2) {
            limb((V){pole + .548f, y + 2.353f, f + .038f * d},
                 (V){pole + .548f, y + 2.353f, f + .083f * d}, .289f, .253f, 12, OLD_BRASS);
            for (int j = 0; j < 4; ++j) {
                float a = pole + .548f + (j & 1 ? .091f : -.091f),
                      h = y + 2.353f + (j & 2 ? .091f : -.091f);
                limb((V){a, h, f + .079f * d}, (V){a, h, f + .104f * d}, .054f, .054f, 6,
                     NIGHT_BLUE);
            }
        }
    }
}

// The school bank, seen close up. Daisies grow in tufts, with a
// strip of long grass behind the far shore. Keep the middle clear.
static void daisies(float t, bool wet) {
    static const Point edges[] = {
        {-3.87f, .12f},  {-3.38f, .59f},   {-3.12f, 1.97f},  {-4.05f, 2.51f},
        {-2.19f, 3.78f}, {-1.74f, 4.02f},  {-.24f, 5.07f},   {.72f, 3.78f},
        {1.96f, 3.16f},  {2.41f, 3.46f},   {4.38f, 2.78f},   {3.23f, 1.41f},
        {3.19f, -.33f},  {-3.16f, -1.06f}, {-3.11f, -1.65f}, {3.56f, -.72f},
    };
    box3(0, -.93f, 0, 18, .24f, 22, wet ? 0x2a514b : 0x42644f);
    for (int i = 0; i < COUNT(edges); ++i) {
        float x = edges[i].x, z = edges[i].z;
        float sway = .069f * sinf(t * 1.74f + x * .8f - z);
        float y = -.173f + .089f * (i % 4) - (wet ? .11f : 0);
        for (int k = -2; k <= 2; ++k) {
            float dx = sinf(k * 1.26f + i), dz = cosf(k * 1.26f + i);
            V a = {x, -.673f, z}, b = {x + .31f * dx, -.56f, z + .31f * dz},
              c = {x + dx * .49f + sway, -.27f - .066f * k, z + dz * .49f};
            V left = {b.x + dz * .145f, b.y, b.z - dx * .145f};
            V right = {b.x - dz * .145f, b.y, b.z + dx * .145f};
            Color tip = k % 2 ? 0x84aa4f : 0x639758;
            tri3(a, left, c, 0x274638, 0x456f42, tip);
            tri3(a, c, right, 0x294b38, tip, 0x548349);
        }
        limb((V){x, -.67f, z}, (V){x + sway, y, z}, .042f, .032f, 4, 0x89b455);
        x += sway;
        Color petals = i % 4 ? 0xfaf2c9 : 0xff9585;
        for (int j = 0; j < 5; ++j) {
            float a = j * (2 * PI / 5) + i;
            float dx = sinf(a), dz = cosf(a);
            V l = {x + dx * .089f + dz * .065f, y, z + dz * .089f - dx * .065f};
            V r = {x + dx * .089f - dz * .065f, y, z + dz * .089f + dx * .065f};
            V head = {x + dx * .179f, y + (wet ? -.032f : .047f), z + dz * .179f};
            quad((V){x, y, z}, l, head, r, petals);
        }
        taper(x, y - .02f, z, .078f, .067f, .076f, 7, 0xe9a736);
    }
}

bool buttonCamera(const Game *g) {
    if (g->page != BUTTON_PAGE)
        return false;
    day = fmaxf(day, .76f);
    eye = (V){0, 4.935f, -4.59f};
    yaw = 0;
    pitch = atan2f(eye.y - .09f, -eye.z);
    setSightline();
    daisies(g->poseTime * DT, weatherAt(&g->p).rain > .25f);
    tub(g, (V){0}, true);
    return true;
}

void buttonScene(const Game *g) {
    if (!inView(TUB_X, TUB_Z, 3.3f) || dist(eye.x - TUB_X, eye.z - TUB_Z) > 37)
        return;
    float height = surface(FIELD, TUB_X, TUB_Z);
    tub(g, (V){TUB_X, height + .686f, TUB_Z}, false);
}
