#include "dungeon.h"
#include <stdlib.h>

// Glazed blue brick, green copper, and the same seven brass drops above
// every service arch. The water board used colours long before lettering.
enum {
    QUAY = 0x253750,
    MARL = 0x536181,
    JOINT = 0x19233e,
    REED_GREEN = 0x2d8785,
    BRASS = 0xe3984b
};

static V tileCorner(int a, float x, float z, float lift) {
    return (V){x, surface(a, x, z) + lift, z};
}

static void riser(int a, float x, float z, float w, float d, float lift, Color color) {
    quad(tileCorner(a, x - w, z - d, lift), tileCorner(a, x + w, z - d, lift),
         tileCorner(a, x + w, z + d, lift), tileCorner(a, x - w, z + d, lift), color);
}

static void paving(int a) {
    const Place *s = places + a;
    // Split every two metres so that the ramp, landing and edge stones
    // have precisely the physics breakpoints at +/-8.
    for (int z = 1 - s->depth; z < s->depth; z += 2) {
        riser(a, 0, z, s->width, 1, -.055f, JOINT);
        for (int x = 1 - s->width; x < s->width; x += 2) {
            if (a == PAPER_LOCK && abs(x) < 6 && abs(z) < 8)
                continue;
            if (a == RAIN_STAIR && abs(x) < 3 && abs(z) < 8)
                continue;
            int hash = abs(x * 177 + z * 53 + x * z * 5);
            bool rim = abs(x) >= s->width - 2 || abs(z) >= s->depth - 2;
            Color c = a == FLOODGATE ? 0x785262 : a == RAIN_STAIR ? 0x326365 : 0x41617a;
            riser(a, x, z, .978f, .981f, 0, shade(rim ? QUAY : c, .78f + .036f * (hash % 8)));
            if (!rim && hash % 3 == 0)
                riser(a, x + .59f, z + .551f, .077f, .079f, .014f, 0xd3a460);
            if (a == RAIN_STAIR && abs(z) < 8 && abs(x) == 5)
                for (int j = -1; j <= 1; j += 2)
                    riser(a, x, z + j * .49f, .92f, .115f, .035f, 0x748c8b);
        }
    }
}

// t runs along the wall and d runs inwards, so door silhouettes stay
// identical on all four sides without rotating the scene's camera.
static V wallPoint(int a, int side, float t, float h, float d) {
    float w = places[a].width - d, z = places[a].depth - d;
    return side == 0   ? (V){t, h, z}
           : side == 1 ? (V){w, h, t}
           : side == 2 ? (V){t, h, -z}
                       : (V){-w, h, t};
}
static void trim(int a, int side, float x, float h, float w, float k, float d, Color c) {
    quad(wallPoint(a, side, x - w, h, d), wallPoint(a, side, x + w, h, d),
         wallPoint(a, side, x + w, h + k, d), wallPoint(a, side, x - w, h + k, d), c);
}

static void port(int a, int side, float x, float y, bool door, Color hue) {
    float span = door ? 2.16f : 1.27f, h = door ? 3.11f : 2.78f;
    trim(a, side, x, y, span, h, .08f, JOINT);
    if (door) {
        for (int j = -3; j <= 3; j++)
            trim(a, side, x + .496f * j, y, .233f, 2.57f, .109f, j % 2 ? 0x4b3038 : 0x633b38);
        for (int j = 0; j < 2; j++)
            trim(a, side, x, y + .52f + 1.59f * j, 1.82f, .147f, .133f, BRASS);
        trim(a, side, x, y, .068f, 3.05f, .151f, hue);
    } else {
        trim(a, side, x, y + .36f, .82f, h - .5f, .126f, shade(hue, .57f));
#if defined(__APPLE__)
        V pane=wallPoint(a,side,x,y+.36f,.136f);
        dfInteriorWindow(pane.x,pane.y,pane.z,(side==3)-(side==1),(side==2)-(side==0),
                         .82f,h-.5f,0,hue);
#endif
        for (int j = -1; j <= 1; j++)
            trim(a, side, x + .43f * j, y + .32f, .069f, h, .178f, JOINT);
        trim(a, side, x, y + 1.94f, .93f, .095f, .18f, BASALT);
    }
    for (int s = -1; s <= 1; s += 2) {
        V lo = wallPoint(a, side, x + s * span, y, .15f), hi = lo;
        hi.y += h;
        limb(lo, hi, .286f, .198f, 6, door ? BRASS : REED_GREEN);
        if (door) {
            V k = wallPoint(a, side, x + s * (span - .341f), y + 1.3f, .23f);
            taper(k.x, k.y, k.z, .16f, .104f, .67f, 5, hue);
#if defined(__APPLE__)
            dfInteriorFixture(k.x,k.y+.36f,k.z,3.78f,hue,.66f,.47f);
#endif
        }
    }
    V center = wallPoint(a, side, x, y + h, .089f);
    for (int i = 0; i < 12; i++) {
        float t = i * PI / 12, u = t + PI / 12;
        V lo = wallPoint(a, side, x + span * cosf(t), y + h + span * sinf(t), .106f);
        V hi = wallPoint(a, side, x + span * cosf(u), y + h + span * sinf(u), .106f);
        tri(center, lo, hi, JOINT);
        limb(lo, hi, .227f, .227f, 4, i % 2 ? REED_GREEN : BRASS);
    }
    for (int j = -3; j <= 3; j++) {
        float t = .386f * j;
        V v = wallPoint(a, side, x + span * .7f * sinf(t), y + h + span * .7f * cosf(t), .165f);
        taper(v.x, v.y, v.z, .089f, 0, .27f, 4, hue);
    }
}

static void shell(int a) {
    float top = a == RAIN_STAIR ? 13 : 10;
    for (int side = 0; side < 4; side++) {
        int length = side % 2 ? places[a].depth : places[a].width;
        bool door = a == PUMP_HALL || side == 2 || (side == 0 && a == RAIN_STAIR) ||
                    (side == 1 && a == FLOODGATE);
        float rise = a == RAIN_STAIR && side == 0 ? 4.f : 0;
        trim(a, side, 0, -.25f, length, top + .26f, -.02f, JOINT);
        for (int k = 0; k < 7; k++) {
            float dw = length / 7.f;
            for (int j = -3; j <= 3; j++)
                trim(
                    a, side, dw * 2 * j, .07f + k * 1.29f, dw - .03f, 1.255f, .009f,
                    shade(a == FLOODGATE ? 0x4a344d : QUAY, .78f + .053f * ((k * 13 + j * j) % 6)));
        }
        trim(a, side, 0, top - 1.1f, length, .17f, .075f, BRASS);
        trim(a, side, 0, top - 1.41f, length, .29f, .08f, REED_GREEN);
        if (door) {
            Color hue = a == PUMP_HALL && side == 1   ? MOONLIT
                        : a == PUMP_HALL && side == 3 ? 0xffac72
                                                      : SUNLIT;
            port(a, side, 0, rise, true, hue);
        } else
            port(a, side, 0, 1.84f + rise, false, MOONLIT);
        for (int k = -1; k <= 1; k += 2) {
            float x = length * .64f * k, base = rise;
            if (a == RAIN_STAIR && side % 2)
                base = surface(a, 0, x);
            port(a, side, x, .89f + base, false, a == FLOODGATE ? SUNLIT : MOONLIT);
            for (int j = 0; j < 2; j++) {
                V at = wallPoint(a, side, x + k * (j ? 2.68f : -2.68f), 0, .134f);
                taper(at.x, -.22f, at.z, .238f, .21f, top + .2f, 7, j ? 0x79504c : 0x376473);
                taper(at.x, top - 1.25f, at.z, .339f, .366f, .4f, 7, BRASS);
            }
        }
    }
    if (a != PAPER_LOCK) {
        box3(0, top, 0, places[a].width, .22f, places[a].depth, JOINT);
        for (int z = -10; z <= 10; z += 5) {
            V last = {-places[a].width, top - 3.8f, z};
            for (int n = 1; n <= 12; n++) {
                float theta = n * PI / 12;
                V v = {-places[a].width * cosf(theta), top - 3.8f + 3.53f * sinf(theta), z};
                limb(last, v, .22f, .224f, 5, n % 2 ? REED_GREEN : BRONZE);
                last = v;
            }
        }
    }
}

// A copper diver's face around a glass piston. The two empty eye sockets
// take their colours from the wing arches behind them.
static void pump(void) {
    dais(0, .029f, 0, 4.21f, .27f, 24, 0xb18f58);
    dais(0, .032f, 0, 3.77f, .09f, 24, MOONLIT);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){1.53f * s, 6.61f, 0}, (V){12 * s, 6.61f, 0}, .64f, .64f, 10, REED_GREEN);
        limb((V){0, 7.64f, s * 1.3f}, (V){0, 7.64f, s * 14}, .49f, .49f, 10, COPPER);
        for (int j = 4; j <= 10; j += 3) {
            limb((V){j * s, 6.61f, 0}, (V){j * s + .24f, 6.61f, 0}, .72f, .72f, 10, BRASS);
            limb((V){0, 7.64f, s * j}, (V){0, 7.64f, s * j + .24f}, .59f, .59f, 10, REED_GREEN);
        }
    }
    taper(0, 0, 0, 3.09f, 2.86f, .59f, 16, BRONZE);
    taper(0, .59f, 0, 2.92f, 2.51f, .88f, 16, BRASS);
    taper(0, 1.46f, 0, 2.61f, 2.27f, .45f, 16, REED_GREEN);
    taper(0, 1.89f, 0, 2.28f, 2.28f, 4.89f, 16, 0x245366);
    taper(0, 6.76f, 0, 2.59f, 1.41f, 1.83f, 16, BRASS);
    for (int i = 0; i < 12; i++) {
        float u = sinf(i * PI / 6), v = cosf(i * PI / 6);
        taper(2.37f * u, 1.72f, 2.37f * v, .18f, .16f, 4.83f, 6, COPPER);
        taper(2.37f * u, 5.8f, 2.37f * v, .23f, .25f, .45f, 6, SUNLIT);
        taper(2.05f * u, 7.42f, 2.05f * v, .31f, 0, 2.14f, 5, REED_GREEN);
    }
    for (int s = -1; s <= 1; s += 2) {
        plaque(s * 1.12f, 4.37f, -2.38f, 1.1f, 0x142e42);
        wheel((V){s * 1.12f, 4.37f, -2.43f}, 1.18f, .216f, 16, BRASS);
        limb((V){s * .19f, 4.93f, -2.38f}, (V){s * 2.07f, 5.74f, -2.08f}, .28f, .067f, 5,
             REED_GREEN);
        limb((V){0, 2.24f, -2.42f}, (V){s * 1.58f, 2.67f, -2.15f}, .22f, .083f, 6, BRASS);
    }
    taper(0, 2.69f, -2.56f, .521f, .049f, 1.17f, 5, SUNLIT);
    taper(0, .44f, -2.79f, .28f, .24f, 1.02f, 6, QUAY);
    box3(0, 1.45f, -2.8f, .43f, .13f, .34f, 0xd9954c);
}

static void stairs(void) {
    for (int s = -1; s <= 1; s += 2) {
        float x = 2.99f * s;
        limb((V){x, .18f, -8}, (V){x, 4.18f, 8}, .172f, .172f, 5, BRASS);
        for (int z = -8; z <= 8; z += 2) {
            float y = surface(RAIN_STAIR, x, z);
            taper(x, y, z, .169f, .137f, .53f, 5, REED_GREEN);
            taper(x, y + .49f, z, .196f, .05f, .15f, 6, MOONLIT);
        }
        box3(0, s < 0 ? .05f : 4.05f, 8 * s, 3.12f, .26f, .11f, BRONZE);
    }
    for (int j = 0; j < 16; j++) {
        float h = j * .25f;
        box3(0, h - .186f, j - 7.5f, 2.96f, .364f, .502f, j % 2 ? 0x174260 : 0x24617a);
        box3(0, h + .168f, j - 8, 2.96f, .064f, .18f, 0x267c85);
    }
    box3(-5.4f, 3.5f, 6, .69f, 1.72f, .31f, BRONZE);
    wheel((V){-5.4f, 5.18f, 6}, 1.27f, .193f, 18, BRASS);
    for (int s = -1; s <= 1; s += 2) {
        box3(5.4f, 1, -4 + .77f * s, 1, .63f, .137f, REED_GREEN);
        box3(5.4f + .93f * s, 1, -4, .097f, .65f, .84f, BRASS);
    }
    for (int i = 0; i <= 28; i++) {
        float u = i / 28.f, x = 5.35f - 10.74f * u, z = -4 + 10 * u;
        float y = surface(RAIN_STAIR, x, z) + .29f;
        limb((V){x, y, z}, (V){x - .255f, y + .055f, z + .232f}, .069f, .062f, 4, BRASS);
    }
}

static void paperHouse(void) {
    for (int k = -1; k <= 1; k += 2) {
        box3(6.02f * k, .02f, 0, .183f, .327f, 8.17f, BRONZE);
        box3(0, .02f, 8.02f * k, 6, .327f, .183f, BRONZE);
        for (int i = -8; i <= 8; i += 4)
            taper(6.04f * k, .025f, i, .244f, .157f, .72f, 5, BRASS);
    }
    box3(0, 0, -8.67f, .82f, 1.053f, .44f, REED_GREEN);
    box3(0, 1.046f, -8.67f, .87f, .138f, .49f, BRASS);
    dais(0, 1.202f, -8.67f, .38f, .091f, 14, MOONLIT);
    box3(4, 0, 9.1f, .638f, 1.41f, .44f, BRONZE);
    box3(4, 1.39f, 9.1f, .82f, .17f, .54f, BRASS);
    box3(4, 1.025f, 8.63f, .457f, .128f, .057f, BASALT);
    taper(4, 1.55f, 9.1f, .596f, 0, .91f, 4, 0xc04241);
    dais(7.6f, .035f, 2, .947f, .12f, 12, BRASS);
    for (int i = 0; i < 5; i++)
        taper(7.6f + .38f * cosf(i * .71f), .025f, 1.73f + .53f * sinf(i * .71f), .127f, .081f,
              .098f, 6, PEARL);
}

static void branchRoom(void) {
    static const Color books[] = {0xb35246, 0xdb8a4e, 0x2d8797, 0x506da2, 0x9b517c, 0x6f964f};
    for (int i = -2; i <= 2; i++) {
        float x = i * 4.23f;
        box3(x, 0, 13.954f, 1.97f, 6.38f, .151f, 0x3a2b44);
        for (int j = 0; j < 6; j++) {
            box3(x, .16f + j * .98f, 13.824f, 2.03f, .15f, .21f, BRONZE);
            for (int k = 0; k < 10; k++) {
                unsigned b = (i + 2) * 191 + j * 53 + k * 7 + k * j;
                if (b % 13 == 2)
                    continue;
                trim(FLOODGATE, 0, x - 1.71f + .38f * k, .302f + j * .98f, .177f,
                     .61f + .048f * (b % 5), .364f, books[b % 6]);
                trim(FLOODGATE, 0, x - 1.71f + .38f * k, .735f + j * .98f, .147f, .054f, .38f,
                     BRASS);
            }
        }
    }
    box3(-6, .04f, 7, 1.03f, 1.07f, .47f, 0x602d39);
    box3(-6, 1.11f, 7, 1.29f, .144f, .59f, BRASS);
    for (int j = 0; j < 7; j++) {
        box3(-7.017f + j * .335f, 1.251f, 7, .15f, .085f, .44f, PEARL);
        box3(-7.017f + j * .335f, 1.29f, 6.52f, .065f, .064f, .162f, 0xbd393b);
    }
    taper(0, .02f, 1, 1.86f, 1.36f, .713f, 12, REED_GREEN);
    taper(0, .695f, 1, 1.31f, 1.86f, .571f, 12, BRASS);
    dais(0, 1.271f, 1, 1.74f, 1.74f, 20, QUAY);
    dais(0, 1.293f, 1, 1.44f, .067f, 20, MOONLIT);
    for (int s = -1; s <= 1; s += 2)
        for (int j = 2; j < 12; j++)
            riser(FLOODGATE, s * (j + .5f), abs(j) * .66f + 1, .51f, .44f, .023f, JOINT);
}

void aqueduct(int a) {
    paving(a);
    shell(a);
    switch (a) {
    case PUMP_HALL:
        pump();
        break;
    case PAPER_LOCK:
        paperHouse();
        break;
    case FLOODGATE:
        branchRoom();
        break;
    case RAIN_STAIR:
        stairs();
        break;
    }
}
