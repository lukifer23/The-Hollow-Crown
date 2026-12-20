#include "render.h"
#include "memories.h"
#include "conversations.h"

// The Kettle and the cottage were built from the same dismantled mill.
// Shared joinery, but the Kettle has a pantry and an open stone chimney.
enum {
    POST = 0x5e3240,
    BEAM = 0x893f2b,
    PINE = 0xb4683a,
    BRASS = 0xf5b94c,
    CREAM_TILE = 0xffe3a0,
    IRON = 0x322539
};

static void lantern(int j, float z) {
    float x = 4.45f * j;
    limb((V){4.9f * j, 2.43f, z}, (V){x, 2.94f, z}, .08, .08, 5, IRON);
    taper(x, 2.59, z, .25, .195, .57, 6, 0xffbf48);
    taper(x, 2.73, z, .26, .21, .298, 6, 0xfff29a);
    taper(x, 3.14, z, .33, .087, .235, 6, IRON);
    taper(x, 2.47, z, .143, .279, .147, 6, IRON);
}

static void carpentry(bool home) {
    box3(0, -.4, 0, 5, .39, 5, 0x55363b);
    for (int k = 0; k < 23; ++k) {
        float z = -5 + (k + .5f) * 10 / 23;
        float start = -5;
        for (int m = 0; m < 4; ++m) {
            float end = m == 3 ? 5 : -3.52f + m * 2.67f + ((k * 7 + m * 3) % 5) * .365f;
            box3((start + end) * .5f, -.055, z, (end - start) * .5f - .008, .055, .209,
                 shade(0xa85837, .76f + .045f * ((k * 19 + m * 23) % 7)));
            start = end;
        }
    }
    box3(0, 5.7, 0, 5, .2, 5, 0x54313a);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 5.2f, 0, 0, .2, 5.8, 5, 0xe7a267);
        box3(0, 0, j * 5.2f, 5, 5.8, .2, 0xe7a267);
        for (int k = 0; k < 3; k++) {
            float y = k == 2 ? 4.48f : k * 1.15f;
            Color c = k == 1 ? BEAM : POST;
            box3(j * 4.966f, y, 0, .066, .18, 5, c);
            box3(0, y, j * 4.966f, 5, .18, .066, c);
        }
        for (int k = -5; k <= 5; k++) {
            box3(j * 4.959f, .16, k, .035, .99, .494, k % 2 ? PINE : BEAM);
            box3(k, .16, j * 4.959f, .494, .99, .035, k % 2 ? PINE : BEAM);
        }
        for (int k = -2; k <= 2; k++) {
            float z = k * 2.415f;
            box3(4.88f * j, 0, z, .14, 5.66, .129, POST);
            box3(z, 0, 4.88f * j, .125, 5.66, .14, POST);
            limb((V){4.84f * j, 3.59f, z}, (V){3.32f * j, 5.42f, z}, .16, .16, 4, BEAM);
            if (j > 0)
                box3(0, 5.14, z, 5, .34, .138, POST);
        }
        lantern(j, -2.414f);
        lantern(j, 2.414f);
    }
    box3(0, 0, -4.892, 1.09, 3.28, .113, POST);
    for (int k = -3; k <= 3; k++)
        box3(.262f * k, 0, -4.761, .127, 3.06, .044, k % 2 ? PINE : 0x9c502d);
    box3(0, 1.74, -4.65, .451, .81, .061, IRON);
    for (int i = -1; i <= 1; i += 2)
        for (int k = 0; k < 2; k++)
            box3(i * .18, 1.80 + k * .355f, -4.565, .158, .313, .058, 0xffd979);
    for (int k = 0; k < 2; k++)
        box3(0, .34 + k * 2.36, -4.684, .94, .13, .06, IRON);
    box3(.7, 1.21, -4.616, .084, .16, .064, BRASS);

    Color frame = home ? 0x35666a : 0x852837;
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 3.57f;
        box3(x, 1.35, 4.871, .862, 2.55, .112, POST);
        for (int k = -1; k <= 1; k += 2) {
            for (int n = 0; n < 3; n++)
                box3(x + k * .376f, 1.49 + n * .759f, 4.738, .326, .681, .032,
                     n == 0   ? 0xffc46b
                     : n == 1 ? 0xffe397
                              : 0xfff6c3);
            box3(x + k * .891f, 1.43, 4.63, .137, 2.59, .121, frame);
            box3(x + k * .891f, 1.92, 4.627, .147, .115, .134, BRASS);
        }
        box3(x, 1.29, 4.748, 1.061, .139, .286, PINE);
        box3(x, 3.92, 4.734, 1.09, .128, .217, POST);
        for (int k = -2; k <= 2; k++)
            tri((V){x + k * .38f - .19f, 3.92, 4.519}, (V){x + k * .38f + .19f, 3.92, 4.519},
                (V){x + k * .38f, 3.632, 4.519}, k % 2 ? frame : BRASS);
    }
}

static void jug(float x, float y, float z, float r, Color c) {
    taper(x, y, z, r * .63, r, r * .94, 7, c);
    taper(x, y + r * .94, z, r, r * .46, r * .73, 7, c);
    taper(x, y + r * 1.67, z, r * .46, r * .47, .59 * r, 7, c);
    taper(x, y + r * 2.26, z, r * .6, r * .62, .24 * r, 7, BRASS);
}
static void hearth(void) {
    // Recessed flue, iron rack, rope and suspended copper pot.
    box3(0, 0, 4.43, 1.86, 5.72, .57, 0x70404a);
    box3(0, .06, 3.869, 1.43, 2.31, .11, 0x361c35);
    for (int i = 0; i < 8; i++)
        for (int j = -1; j <= 1; j += 2) {
            Color c = (i + j) % 3 ? 0x956056 : 0xc6875d;
            box3(j * 1.573f, .427f * i, 3.618, .302, .414, .268, c);
            if (i > 4)
                box3(j * .636f, .427f * i, 3.616, .622, .414, .264, shade(c, .81f));
        }
    box3(0, 2.384, 3.51, 2.058, .276, .322, POST);
    box3(0, 2.642, 3.502, 2.16, .147, .374, PINE);
    for (int j = -1; j <= 1; j += 2) {
        jug(j * 1.58f, 2.79, 3.435, .246, 0x338796);
        jug(j * 1.172f, 2.79, 3.425, .156, 0xde5333);
    }
    box3(0, .03, 3.028, 1.76, .154, .87, 0x764551);
    box3(0, .137, 3.04, 1.227, .116, .622, 0xc0492e);
    for (int j = -1; j <= 1; j += 2) {
        limb((V){j * 1.11f, .29, 2.621f}, (V){j * 1.11f, .29, 3.68f}, .133, .142, 6, POST);
        limb((V){j * .87f, .351, 2.718f}, (V){-j * .68f, .41, 3.497f}, .16, .116, 6, IRON);
        limb((V){j * .477f, 1.184, 2.741f}, (V){0, 1.85, 2.741f}, .032, .032, 5, IRON);
        box3(j * .48f, 1.136, 2.741, .106, .103, .065, BRASS);
    }
    box3(0, 1.808, 2.741, .043, .5, .048, IRON);
    box3(0, 2.23, 3.193, .079, .122, .519, IRON);
    taper(0, .655, 2.741, .28, .51, .24, 10, 0x883324);
    taper(0, .895, 2.741, .51, .44, .341, 10, 0xcb6032);
    taper(0, 1.202, 2.741, .493, .497, .075, 10, BRASS);
    taper(0, 1.277, 2.741, .402, .402, .012, 10, 0x88281d);
    // Copper sunrise above the mantel
    limb((V){0, 3.586, 3.881}, (V){0, 3.586, 3.278}, .72, .72, 12, POST);
    limb((V){0, 3.586, 3.277}, (V){0, 3.586, 3.205}, .55, .48, 12, BRASS);
    for (int i = 0; i < 8; i++) {
        float s = sinf(i * PI / 4), c = cosf(i * PI / 4);
        limb((V){s * .57f, 3.586f + c * .57f, 3.23f}, (V){s * .77f, 3.586f + c * .77f, 3.23f}, .09,
             .01, 4, CREAM_TILE);
    }
}

static void table(float x, float z) {
    box3(x, .887, z, .713, .126, 1.291, PINE);
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            box3(x + j * .588f, 0, z + k * 1.169f, .062, .902, .074, BEAM);
            float u = x + j * 1.119f, v = z + k * .617f;
            taper(u, 0, v, .159, .127, .533, 5, POST);
            taper(u, .51, v, .349, .34, .11, 8, PINE);
        }
    }
    box3(x, 1.016, z, .71, .014, .283, 0x984045);
}
static void flowers(float x, float z) {
    for (int j = -1; j <= 1; j += 2) {
        taper(x, 1.02, z + j * .679, .26, .286, .031, 9, 0xefe2af);
        taper(x, 1.051, z + j * .679, .194, .092, .148, 7, 0xcf7127);
        taper(x + .379, 1.02, z + j * .612, .099, .127, .24, 7, 0x359ba4);
    }
    jug(x, 1.032, z, .212, 0x26818a);
    for (int j = -2; j <= 2; j++) {
        float w = x + j * .147f;
        float h = 1.932f - fabsf(j * .078f);
        limb((V){x, 1.49, z}, (V){w, h, z}, .023, .021, 4, 0x649040);
        taper(w, h, z, .106, .052, .12, 5, j % 2 ? 0xff7444 : 0xffd957);
    }
}

static void cottage(void) {
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            float x = -3 + j * .929f, z = 2 + k * 1.523f;
            float h = k == 1 ? 1.45f : .772f;
            box3(x, 0, z, .077, h, .082, POST);
            taper(x, h, z, .126, .063, .168, 5, BRASS);
        }
    }
    box3(-3, .16, 2, 1, .418, 1.65, BEAM);
    box3(-3, .52, 2, .974, .272, 1.588, 0xf4d4a5);
    box3(-3, .37, 3.567, .935, .953, .084, BEAM);
    box3(-3, .771, 3.142, .703, .193, .302, 0xffdfb3);
    // The cupboard has a lower door and a row of blue tea jars.
    box3(3, 0, 2.152, .774, 2.2, .307, POST);
    for (int j = -1; j <= 1; j += 2) {
        box3(3 + .331 * j, .129, 1.827, .313, 1.013, .133, 0xbe6238);
        box3(3 + .331 * j, .214, 1.669, .221, .807, .04, 0x9c4725);
        box3(3 + .107 * j, .812, 1.618, .044, .071, .044, BRASS);
    }
    for (int i = 0; i < 3; ++i) {
        box3(3, 1.176 + i * .492, 2, .819, .092, .503, PINE);
        if (i < 2)
            for (int k = -1; k <= 1; k++)
                jug(3 + k * .426, 1.268 + i * .492, 1.71, .149, i ? 0x2a7784 : 0xb94336);
    }
    // Wall-mounted loom. The hanging fabric changes with the active theme.
    for (int j = -1; j <= 1; j += 2)
        box3(j * .827, 0, 4.811, .086, 3.226, .123, BEAM);
    for (int j = 0; j < 2; j++)
        box3(0, .473 + j * 2.507, 4.755, 1.078, .139, .137, PINE);
    for (int k = -8; k <= 8; k++)
        box3(.085 * k, .528, 4.803, .014, 2.47, .024, CREAM_TILE);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 2.71, .423, 4.521, 1.606, .136, .321, BEAM);
        for (int k = -1; k <= 1; k += 2)
            box3(j * 2.71 + k * 1.409, 0, 4.521, .081, .473, .214, POST);
    }
}

static void woven(float x, float y, float z, float size, Color c) {
    quad((V){x - size, y, z}, (V){x, y, z + size}, (V){x + size, y, z}, (V){x, y, z - size}, c);
}

static void carpet(bool home, Color c, Color edge) {
    float r = home ? 1.508f : 1.573f;
    float z = home ? 0 : -.678f;
    float d = home ? 3.866f : 2.8f;
    box3(0, 0, z, r, .021, d, c);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * (r - .176), .021, z, .087, .003, d - .081, edge);
        box3(0, .021, z + j * (d - .142), r - .09, .003, .075, edge);
        for (int k = -4; k <= 4; k++) {
            float v = z + k * (d - .551f) * .24f;
            woven(j * 1.091, .027, v, .159, edge);
            woven(j * 1.091, .03, v, .076, c);
        }
    }
    for (int k = -2; k <= 2; k++) {
        float v = z + k * (d - .82f) * .46f;
        float w = home ? .449f : .357f;
        woven(0, .026, v, w, shade(c, 1.42f));
        woven(0, .027, v, w * .66f, edge);
        woven(0, .029, v, w * .24f, c);
    }
}

// Shade the static furniture once. Daylight falls away from the two
// windows. A second warm pool on the floor marks the open hearth.
static void bake(int start, bool home) {
    for (int i = start; i < nv; i++) {
        Vertex *v = verts + i;
        float x = fabsf(v->x), y = v->y, z = v->z;
        float skylight = fmaxf(0, 1 - dist(dist(x - 3.57f, y - 2.36f), z - 4.66f) / 3.5f);
        float fire = home ? 0 : fmaxf(0, 1 - dist(dist(x, y - .94f), z - 2.85f) / 4.27f);
        float wall = clamp((5 - fmaxf(x, fabsf(z))) * 1.12f, 0, 1);
        float high = clamp((y - 3) / 3, 0, 1);
        float m = .758f + .13f * wall + .345f * skylight - .216f * high;
        v->r = (unsigned char)clamp(v->r * (m + fire * .62f) + fire * 20, 0, 255);
        v->g = (unsigned char)clamp(v->g * (m + fire * .42f) + fire * 6, 0, 255);
        v->b = (unsigned char)clamp(v->b * (m + .05f + fire * .19f) + 9 * (1 - wall), 0, 255);
    }
}

void shelter(int area) {
    int start = nv;
    bool home = area == HOME;
    carpentry(home);
    if (home)
        cottage();
    else {
        hearth();
        table(-3.165f, -.37f);
        flowers(-3.165f, -.37f);
        table(3.165f, -.37f);
        carpet(false, 0x892c40, 0xe7a44f);
        for (int j = -1; j <= 1; j += 2) {
            float x = j * 3.615f;
            box3(x, 0, 4.392, 1.118, .953, .476, BEAM);
            box3(x, .948, 4.392, 1.142, .142, .515, PINE);
            for (int k = -2; k <= 2; k++)
                jug(x + .425 * k, 1.09, 4.281, .184 + (k % 2) * .044, k % 2 ? 0xb64e2c : 0x2b666d);
        }
    }
    bake(start, home);
}

static void flames(float t) {
    for (int k = -4; k <= 4; k++) {
        float x = k * .231f,
              h = .69f + .18f * sinf(t * 7 + k * 3.98f) + .115f * sinf(t * 10 + k * 3.01f);
        float z = 3.008f + .279f * cosf(k * 7.12f);
        limb((V){x, .306, z}, (V){x + .103f * sinf(t * 5 + k), .376f + h, z}, .212, .009, 5,
             0xff672a);
        taper(x, .343, z - .133f, .154, 0, .738 * h, 5, 0xffdd64);
        float q = fmodf(t * .749f + (k + 4) * .681f, 1);
        taper(x + .08 * sinf(t * 4 + k), .481 + q * 1.32, 2.848, .042, 0, .096, 4, 0xffbb47);
    }
    for (int k = 0; k < 4; k++) {
        float f = fmodf(t * .517f + k * .25f, 1);
        taper(.323f * sinf(5.1f * f + t), 1.245f + f * .899f, 2.655f + .18f * sinf(k * 2.f),
              .083f * (1 - f), .109f * (1 - f), .126f, 5, 0xffe098);
    }
}

void furnishings(const Game *g) {
    if (g->p.area == INN) {
        if (g->page == TALK && g->stories.mode == AT_TABLE)
            serveBreakfast(g);
        else {
            flowers(3.165f, -.37f);
            if (g->p.breakfast)
                innLadle(g->p.breakfast);
        }
        flames(g->poseTime * DT);
        return;
    }
    // All three sets of shelf objects reach below this bracket. The
    // lantern boats overhead still swing clear of either brass shape.
    if (g->p.breakfast) {
        box3(-1.486f, 1.637f, 4.589f, .391f, .072f, .293f, PINE);
        box3(-1.486f, 1.641f, 4.282f, .392f, .061f, .021f, BRASS);
        brassGift((V){-1.486f, 1.709f, 4.475f}, .512f, g->p.breakfast);
    }
    if (g->p.teaSet) {
        // A separate rack fixes the hooks to the wall even before the
        // little lamp arrives. Keep both cups clear of the loom and flowers.
        box3(1.399f, 1.617f, 4.791f, .39f, .073f, .191f, PINE);
        for (int i = 0; i < 2; i++) {
            float x = 1.194f + .361f * i;
            float y = 1.358f, z = 4.58f;
            taper(x, y, z, .103f, .126f, .202f, 8, 0x306d85);
            taper(x, y + .195f, z, .127f, .133f, .028f, 8, 0xffd069);
            limb((V){x, y + .212f, z}, (V){x, 1.654f, 4.64f}, .021f, .021f, 4, 0xe49936);
            if (g->p.teaSet == CUP_SUN)
                limb((V){x, y + .118f, z - .096f}, (V){x, y + .118f, z - .126f}, .069f, .068f, 8,
                     0xffb532);
            else
                for (int side = -1; side <= 1; side += 2) {
                    float u = x + .047f * side;
                    taper(u, y + .069f, z - .111f, 0, .049f, .051f, 4, 0xffe69c);
                    taper(u, y + .12f, z - .111f, .049f, 0, .051f, 4, 0xffffe5);
                }
        }
    }
    if (g->p.lamps == LAMPS_KEPT) {
        box3(1.486f, 1.637f, 4.589f, .391f, .072f, .293f, PINE);
        box3(1.486f, 1.641f, 4.282f, .392f, .061f, .021f, BRASS);
        loftGift((V){1.486f, 1.709f, 4.475f}, g->poseTime * DT);
    }
    cottageBoats(g);
    cottageWreath(&g->p);
    schoolLight(g, true);
    // On top of the tea cupboard. No new obstacles in the doorway or by the loom.
    if (g->page != KEEPSAKES && (g->p.ledger & KEYSTONE))
        goldenBand(&g->p, (V){3, 2.277f, 1.996f}, .392f, -.20f, false);
    Needlework n = (g->page == WEAVING || g->page == PAPER_FLEET) ? g->loom : decor(&g->p);
    static const Color dyes[][2] = {
        {0x225a63, 0xffce85}, {0xb43845, 0xffb445}, {0x513e79, 0x9bf9ee}, {0x697932, 0xffbe9e}};
    Color cloth = dyes[n.fabric][0], edge = dyes[n.fabric][1];
    carpet(true, cloth, edge);
    box3(-3, .572, 1.626, .974, .285, 1.154, cloth);
    for (int k = -1; k <= 1; k += 2)
        box3(-3, .592, 1.626 + k * .853, .984, .279, .086, edge);
    for (int i = -2; i <= 2; i++)
        for (int k = -1; k <= 1; k++)
            woven(-3 + i * .346f, .866f, 1.62f + k * .49f, .139f, (i + k) % 2 ? edge : 0xff9260);
    box3(0, .641, 4.679, .72, 1.885, .042, cloth);
    for (int k = -1; k <= 1; k += 2) {
        box3(.612 * k, .642, 4.627, .036, 1.881, .02, edge);
        box3(0, 1.562 + .801 * k, 4.627, .668, .064, .02, edge);
    }
    if (n.emblem == 0)
        for (int i = 0; i < 2; i++) {
            float w = i ? .286f : .47f, z = 4.604f - i * .012f;
            quad((V){-w, 1.615f, z}, (V){0, 1.615f + w, z}, (V){w, 1.615f, z},
                 (V){0, 1.615f - w, z}, i ? cloth : edge);
        }
    else {
        int rays = n.emblem == 1 ? 8 : n.emblem == 2 ? 5 : 6;
        for (int j = 0; j < rays * 2; j++) {
            float a = j * PI / rays, b = (j + 1) * PI / rays;
            float r = n.emblem == 1 ? .34f : n.emblem == 2 ? .21f : .112f;
            float s = j % 2 ? r : .541f, t = j % 2 ? .541f : r;
            tri((V){0, 1.615, 4.607}, (V){s * sinf(a), 1.615f + s * cosf(a), 4.607},
                (V){t * sinf(b), 1.615f + t * cosf(b), 4.607}, edge);
        }
        limb((V){0, 1.615, 4.601}, (V){0, 1.615, 4.584}, .15, .15, 8,
             n.emblem == 3 ? 0xffffff : 0xde7143);
    }
    for (int j = -1; j <= 1; j += 2) {
        for (int k = 0; k < 3; k++) {
            float x = j * (1.667f + k * .913f);
            if (n.shelf == 3) {
                taper(x, .559, 4.36, .288, .266, .064, 7, 0xc37640);
                for (int i = -1; i <= 1; i++) {
                    V tip = {x + i * .22f, 1.536f - fabsf(i * .427f), 4.36f + i * .082f};
                    limb((V){x, .613, 4.36}, tip, .138, .016, 5, i ? 0x3496aa : 0x79eeeb);
                }
            } else if (n.shelf == 2) {
                taper(x, .549, 4.36, .274, .254, .139, 6, IRON);
                taper(x, .688, 4.36, .194, .28, .231, 7, 0xe54431);
                taper(x, .919, 4.36, .28, .204, .34, 7, 0xffab2c);
                taper(x, 1.259, 4.36, .263, .14, .105, 7, IRON);
            } else {
                taper(x, .559, 4.36, .161, .242, .307, 6, 0xb65935);
                for (int n = -1; n <= 1; n++) {
                    V tip = {x + n * .227f, 1.425f - .172f * fabsf((float)n), 4.176f};
                    limb((V){x, .793, 4.33}, tip, .127, .042, 4, 0x728c37);
                    taper(tip.x, tip.y, tip.z, .111, .059, .133, 5, n ? 0xff9a6f : 0xffcf68);
                }
            }
        }
    }
}
