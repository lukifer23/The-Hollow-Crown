#include "render.h"

// Architecture is authored against an outward-facing wall. Flat details are
// two triangles each. Use solid geometry for the footprint, silhouette and eaves.
typedef struct {
    float x, y, z, nx, nz, width;
} Wall;
static const Color heartwood = 0x573033, shadow = 0x382339, oak = 0x915033, copper = 0xe69c42,
                   lamp = 0xffda83, chalk = 0xffe6af;

static V pt(Wall w, float u, float y, float d) {
    return (V){w.x - w.nz * u + w.nx * d, w.y + y, w.z + w.nx * u + w.nz * d};
}
static void panelAt(Wall w, float x, float y, float a, float h, float d, Color c) {
    int first=nv;
    quad(pt(w, x - a, y, d), pt(w, x + a, y, d), pt(w, x + a, y + h, d), pt(w, x - a, y + h, d), c);
    // Zero alpha on an opaque batch identifies a luminous pane.
    if(c==lamp || c==0xffeeb1)
        for(int i=first;i<nv;i++) verts[i].a=0;
}
static void slant(Wall w, float a, float b, float y, float v, float r, float d, Color c) {
    quad(pt(w, a - r, y, d), pt(w, a + r, y, d), pt(w, b + r, v, d), pt(w, b - r, v, d), c);
}
static void lampAt(Wall w, float u, float y) {
    V p = pt(w, u, y, .29f);
    int first=nv;
    taper(p.x, p.y, p.z, .102, .162, .366, 5, lamp);
    for(int i=first;i<nv;i++) verts[i].a=0;
    taper(p.x, p.y - .061f, p.z, .052, .142, .084, 5, shadow);
    taper(p.x, p.y + .367f, p.z, .208, .044, .14, 5, heartwood);
    limb(pt(w, u, y + .5f, .29f), pt(w, u, y + .565f, 0), .038, .048, 4, shadow);
}
static void glass(Wall w, float x, float y, float r, Color paint, bool shutters) {
    float h = r * 2.09f;
    // Four panes share edges with the mullions instead of overlapping
    // a bright backing plane. This avoids stippling on a 16-bit depth buffer.
    const float d = .136f;
    for (int side = -1; side <= 1; side += 2) {
        panelAt(w, x + side * (r + .066f), y, .066f, h, d, heartwood);
        float u = x + side * (r + .044f) * .5f;
        panelAt(w, u, y, (r - .044f) * .5f, h * .47f, d, lamp);
        panelAt(w, u, y + h * .47f + .08f, (r - .044f) * .5f, h * .53f - .08f, d, 0xffeeb1);
        panelAt(w, u, y + h * .47f, (r - .044f) * .5f, .08f, d, heartwood);
    }
    panelAt(w, x, y, .044f, h, d, heartwood);
    panelAt(w, x, y - .15f, r + .185f, .15f, d, shadow);
    panelAt(w, x, y + h, r + .174f, .136f, d, heartwood);
    if (shutters) {
        for (int j = -1; j <= 1; j += 2) {
            float a = x + j * (r + .29f);
            panelAt(w, a, y - .052f, .176f, h + .099f, .074f, paint);
            for (int i = 0; i < 2; i++)
                panelAt(w, a, y + h * (.1f + i * .71f), .169f, .087f, .162f, shade(paint, .62f));
            slant(w, a - .13f, a + .13f, y + .16f, y + h - .188f, .042f, .146f,
                  shade(paint, 1.31f));
        }
    }
}
static void threshold(Wall w, Color c) {
    panelAt(w, 0, .04, .854, 2.45, .045, shadow);
    tri(pt(w, -.854, 2.49, .045), pt(w, .854, 2.49, .045), pt(w, 0, 2.99, .045), shadow);
    for (int i = 0; i < 6; i++) {
        float x = (i - 2.5f) * .21f;
        panelAt(w, x, .083, .105, 2.42f - .33f * fabsf(x), .071f, shade(c, .96f + .09f * (i % 3)));
    }
    for (int j = 0; j < 2; j++) {
        panelAt(w, -.39f, .39f + 1.36f * j, .26, .086, .097, shadow);
        panelAt(w, .38f, .87f + .135f * j, .091, .06, .096, copper);
    }
    panelAt(w, 0, 1.442, .255, .462, .113f, heartwood);
    panelAt(w, 0, 1.515, .181, .31, .139, lamp);
    panelAt(w, 0, 1.507, .024, .34, .153, oak);
    // Cedar hood over the entrance with a cut-out gable.
    for (int j = -1; j <= 1; j += 2) {
        quad(pt(w, 0, 3.171, .02), pt(w, j * 1.12f, 2.62, .02), pt(w, j * 1.12f, 2.62, .694f),
             pt(w, 0, 3.171, .694f), shade(c, j < 0 ? 1.01f : 1.31f));
        quad(pt(w, 0, 3.207, .704f), pt(w, 1.13f * j, 2.68, .704f), pt(w, 1.13f * j, 2.53, .704f),
             pt(w, 0, 3.052, .704f), oak);
    }
    lampAt(w, 1.08f, 1.72f);
    V step = pt(w, 0, -.19f, .22);
    box3(step.x, step.y, step.z, w.nx ? .33 : 1.02, .29, w.nz ? .33 : 1.02, 0x928173);
}
static void diamondPane(Wall w, float y, Color frame, Color fill) {
    for (int i = 0; i < 2; i++) {
        float r = i ? .39f : .54f, d = .059f + i * .024f;
        quad(pt(w, 0, y + r, d), pt(w, r, y, d), pt(w, 0, y - r, d), pt(w, -r, y, d),
             i ? fill : frame);
    }
    panelAt(w, 0, y - .427f, .046, .854, .108, frame);
    panelAt(w, 0, y - .036f, .428, .072, .108, frame);
}
Color cottagePaint[2] = {0xffebbf, 0x315769}; // Walls and roof. See annex.c.
static void facade(Wall w, int style, float h, float peak, Color roof, bool front, bool gable) {
    float a = w.width;
    bool tall = h > 4.18f;
    Color shutters = style == 2   ? 0x407d76
                     : style == 0 ? 0x607f57
                     : style == 1 ? 0x416a82
                                  : shade(roof, .96f);
    panelAt(w, 0, .46, a, .14, .042, heartwood);
    panelAt(w, 0, h - .26, a, .26, .047, shadow);
    panelAt(w, 0, h - .32, a, .09, .069, oak);
    for (int j = -1; j <= 1; j += 2) {
        float edge = (a - .12f) * j;
        panelAt(w, edge, -.25f, .136f, h + .33f, .052, heartwood);
        panelAt(w, edge - .046f * j, .32f, .034f, h - .43f, .068, oak);
        slant(w, edge, edge - j * .88f, h - 1.22f, h - .22f, .096, .07, heartwood);
        if (a > 3.45f || front) {
            glass(w, j * a * .615f, 1.057f, front ? .408f : .524f, shutters,
                  style != 3 && a > 3.48f);
        }
        if (tall) {
            panelAt(w, j * a * .42f, 2.926, .087, h - 2.93f, .06, heartwood);
            slant(w, j * a * .43f, j * a * .12f, 3.025, h - .26, .085, .07, heartwood);
        }
    }
    if (tall) {
        panelAt(w, 0, 2.838, a, .19, .074, heartwood);
        for (int i = -1; i <= 1; i += 2)
            glass(w, i * a * .684f, 3.227, .385, shutters, false);
    }
    if (front)
        threshold(w, style == 1 ? 0x3d7773 : 0x994c2d);
    else if (a <= 3.45f)
        glass(w, 0, 1.035f, .62, shutters, true);
    else
        panelAt(w, 0, .41f, .117f, h - .56f, .049, heartwood);
    if (!gable)
        return;
    tri(pt(w, -a, h, 0), pt(w, a, h, 0), pt(w, 0, h + peak, 0), style == COTTAGE_HOUSE && cottagePaint[0] != 0xffebbf ? shade(cottagePaint[0], .88f) : shade(chalk, .72f));
    panelAt(w, 0, h, .082f, peak, .04f, heartwood);
    for (int j = -1; j <= 1; j += 2) {
        slant(w, j * (a - .16f), 0, h, h + peak - .123f, .126, .042, heartwood);
        slant(w, j * a * .47f, j * a * .47f, h, h + peak * .53f, .077, .04, heartwood);
        slant(w, j * a * .47f, .05f * j, h, h + peak * .53f, .071, .043, heartwood);
    }
    diamondPane(w, h + peak * .366f, heartwood, lamp);
}
static void shingles(Wall end, float d, float h, float peak, Color roof) {
    float w = end.width + .53f;
    d += .56f;
    for (int j = -1; j <= 1; j += 2) {
        // Long curved roof kicks out at the eaves. Cut individual courses
        // into groups of slates rather than modeling thousands of shingles.
        for (int i = 0; i < 5; i++) {
            float u = i * .2f, v = u + .2f;
            float a = h + peak * (1 - u) + u * u * .19f,
                  b = h + peak * (1 - v) + v * v * .19f - .14f;
            Color tint = shade(roof, (j < 0 ? .82f : 1.1f) * (1 - .052f * i));
            for (int k = 0; k < 4; k++) {
                float x = -d + k * d * .5f, y = x + d * .5f;
                quad(pt(end, u * w * j, a, x), pt(end, u * w * j, a, y), pt(end, v * w * j, b, y),
                     pt(end, v * w * j, b, x), shade(tint, .974f + .046f * ((i + k * 5) % 3)));
            }
            for (int k = -1; k <= 1; k += 2) {
                float z = d * k;
                quad(pt(end, u * w * j, a, z), pt(end, v * w * j, b, z),
                     pt(end, v * w * j, b - .211f, z), pt(end, u * w * j, a - .211f, z),
                     i % 2 ? heartwood : shade(heartwood, 1.12f));
            }
        }
        quad(pt(end, w * j, h - .169, -d), pt(end, w * j, h - .169, d), pt(end, w * j, h + .058, d),
             pt(end, w * j, h + .058, -d), heartwood);
        quad(pt(end, w * j, h - .17, -d), pt(end, w * j, h - .17, d), pt(end, 0, h - .17, d),
             pt(end, 0, h - .17, -d), shadow);
    }
    limb(pt(end, 0, h + peak, -d - .13f), pt(end, 0, h + peak, d + .13f), .155, .155, 5,
         shade(roof, .69f));
    for (int j = -1; j <= 1; j += 2) {
        V finial = pt(end, 0, h + peak - .096f, j * d);
        taper(finial.x, finial.y, finial.z, .163, .111, .48, 5, heartwood);
        taper(finial.x, finial.y + .43f, finial.z, .14, 0, .25, 5, copper);
    }
}

void house(int index) {
    static const Color plaster[] = {0xf4c37f, 0xffebbf, 0xeeb06a, 0xcd8553, 0xe9ddb3,
                                    0xffc28b, 0xd6a06f, 0xcc9867, 0xffc876};
    House b = houses[index];
    bool ours = index == COTTAGE_HOUSE;
    if (ours)
        b.roof = cottagePaint[1];
    float x = b.x, z = b.z, y = ground(x, z), w = b.w, d = b.d, h = b.h;
    bool north = index == 1 || index == 2 || index == 4 || index == 7;
    float peak = index == 1 ? 3.52f : index == 2 ? 3.68f : index == 3 ? 1.95f : 2.61f;
    box3(x, y - 1.6f, z, w, h + 1.6f, d, ours ? cottagePaint[0] : plaster[index % COUNT(plaster)]);
    box3(x, y - 1.15f, z, w + .034f, 1.63f, d + .034f, 0x70606a);
    for (int j = -1; j <= 1; j += 2) {
        facade((Wall){x, y, z + d * j, 0, j, w}, index, h, peak, b.roof, j == -1, north);
        facade((Wall){x + w * j, y, z, j, 0, d}, index, h, peak, b.roof, false, !north);
    }
    shingles((Wall){x, y, z, north ? 0 : 1, north ? -1 : 0, north ? w : d}, north ? d : w, h, peak,
             b.roof);
    if (index == 5)
        watchHouse(x, y, z - d);
    float top = y + h + peak + .7f;
    x += w * .63f;
    z += .6f;
    box3(x, y + h - .23f, z, .383, peak + .96, .413, 0x995940);
    for (int i = 0; i < 5; i++) {
        float u = (i % 2) * .275f - .142f;
        box3(x + u, top - .47f - i * .376f, z - .414f, .116, .15, .014f, 0xc17b5b);
    }
    box3(x, top - .18f, z, .534, .335, .546, heartwood);
    box3(x, top + .14f, z, .412, .246, .41, 0xb76c4c);
}

// The flood bell hangs over an empty ring of paving stones.
static void belfry(void) {
    float x = -3, z = 1;
    taper(x, -.16, z, 2.04, 1.96, .32, 10, 0x615561);
    taper(x, .16, z, 1.87, 1.82, .23, 10, 0x988375);
    taper(x, .39, z, 1.22, 1.19, .077, 10, 0x4c3c49);
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            float a = x + j * 1.12f, b = z + k * 1.12f;
            box3(a, .38f, b, .265f, 5.36f, .265f, heartwood);
            box3(a, .43f, b, .326f, .51f, .326f, 0x70606a);
            box3(a, .89f, b, .297f, .128f, .299f, 0xc18a45);
            box3(a, 4.76f, b, .301f, .16f, .301f, copper);
            box3(a, 5.35f, b, .311f, .42f, .311f, oak);
            limb((V){a, 4.1f, b}, (V){x + .24f * j, 5.58f, b}, .124, .135, 5, heartwood);
            limb((V){a, 4.1f, b}, (V){a, 5.58f, z + .24f * k}, .124, .135, 5, heartwood);
        }
        Wall w = {x, 0, z + 1.38f * j, 0, j, 1.3f};
        lampAt(w, 1.1f, 2.41f);
        lampAt(w, -1.1f, 2.41f);
        box3(x, 5.63f, z + 1.22f * j, 1.69, .36, .14, heartwood);
        box3(x + 1.22f * j, 5.63f, z, .14, .36, 1.69, heartwood);
    }
    // Leave the south face free for the pipe console. The noticeboard
    // looks east over the square, entirely within the bell footprint.
    box3(x + 1.26f, .77f, z, .058f, 1.38f, 1.045f, heartwood);
    box3(x + 1.286f, 2.11f, z, .116f, .11f, 1.108f, copper);
    box3(x + 1.286f, .76f, z, .106f, .092f, 1.08f, oak);
    Wall board = {x + 1.318f, 0, z, 1, 0, 1};
    for (int i = 0; i < 5; ++i) {
        float u = i < 3 ? (i - 1) * .602f : (i - 3.5f) * .674f;
        float v = (i < 3 ? 1.52f : .946f) - .045f * (i & 1);
        panelAt(board, u, v, .253f, .483f, .014f, i % 2 ? 0xe8bc70 : 0xffebb7);
        panelAt(board, u - .047f, v + .112f, .132f, .026f, .036f, 0x804538);
        panelAt(board, u, v + .201f, .175f, .026f, .036f, 0x804538);
        panelAt(board, u, v + .285f, .175f, .035f, .036f, 0x804538);
        panelAt(board, u, v + .389f, .041f, .087f, .036f, i % 2 ? 0x356879 : 0xc44933);
    }
    // Dark interior visible from below, with no clapper.
    taper(x, 2.93f, z, 1.1f, 1.068f, .112f, 14, 0xc9772b);
    taper(x, 3.042f, z, 1.098f, .83f, .25f, 14, 0xffce56);
    taper(x, 3.292f, z, .83f, .568f, 1.01f, 14, 0xe79e30);
    taper(x, 4.302f, z, .568f, .379f, .32f, 14, 0xf6ba43);
    taper(x, 3.462f, z, .81f, .769f, .094f, 14, 0xb8652e);
    taper(x, 4.62f, z, .399f, .26f, .131f, 10, 0x97522c);
    taper(x, 4.75f, z, .168f, .159f, .987f, 7, shadow);
    taper(x, 3.83f, z, .51f, 1.041f, -.88f, 14, 0x663433);
    box3(x, 5.94, z, 1.81, .28, 1.81, shadow);
    taper(x, 6.22, z, 2.814, 1.952, .68, 4, 0x376578);
    taper(x, 6.88, z, 1.966, .688, 1.524, 4, 0x417a83);
    taper(x, 8.401, z, .689, .19, 1.031, 4, 0x285674);
    taper(x, 9.32, z, .237, .084, 1.22, 7, copper);
    taper(x, 10.51, z, .248, 0, .613, 5, lamp);
}

static void shopCanopy(void) {
    // Vico trades under a striped awning at market cross.
    Wall w = {6.71f, 0, -6.97f, -1, 0, 1.71f};
    for (int i = 0; i < 9; i++) {
        float u = (i - 4.5f) * .407f;
        Color c = i % 2 ? 0xffdf92 : 0x297b7a;
        quad(pt(w, u, 3.14, -.32), pt(w, u + .407f, 3.14, -.32), pt(w, u + .407f, 2.56, 1.27),
             pt(w, u, 2.56, 1.27), c);
        quad(pt(w, u, 3.14, -.32), pt(w, u + .407f, 3.14, -.32), pt(w, u + .407f, 2.62, -1.06),
             pt(w, u, 2.62, -1.06), shade(c, .72f));
        panelAt(w, u + .2035f, 2.312, .2035, .25, 1.27, shade(c, .84f));
        tri(pt(w, u, 2.324, 1.27), pt(w, u + .406, 2.324, 1.27), pt(w, u + .2, 2.154, 1.27),
            shade(c, .84f));
    }
    for (int j = -1; j <= 1; j += 2) {
        V p = pt(w, 1.625 * j, 0, .388);
        box3(p.x, 0, p.z, .103, 3, .103, heartwood);
        limb(pt(w, 1.625 * j, 2.021, .41), pt(w, 1.625 * j, 2.536, 1.24), .066, .064, 5, oak);
    }
    box3(w.x, 0, w.z, .676, .86, 1.744, oak);
    box3(w.x, .826, w.z, .751, .142, 1.809, heartwood);
    box3(w.x, .145, w.z, .712, .112, 1.783, heartwood);
    for (int j = -1; j <= 1; j++) {
        box3(w.x, .96, w.z + j * 1.123, .55, .155, .548, 0xb56839);
        for (int k = 0; k < 5; k++) {
            V p =
                pt(w, j * 1.14 + .34f * sinf(2 * PI * k / 5), 1.115f, .259f * cosf(2 * PI * k / 5));
            Color tint = j < 0 ? 0xe95c33 : j == 0 ? 0xe4ad39 : 0x9fca51;
            taper(p.x, p.y, p.z, .135, .189, .158, 5, tint);
            taper(p.x, p.y + .156f, p.z, .188, .088, .098, 5, shade(tint, 1.19f));
        }
    }
    lampAt(w, 1.553f, 1.93f);
}

// Every door you can go through has something hanging over it. You don't have to be able to read.
enum { HAMMER, TANKARD, LOLLIPOP, PAINTED_SUN, PAW, UMBRELLA, CLOCK };
static void disc(Wall w, float x, float y, float r, float d, Color c) {
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 + .39f, b = a + PI / 4;
        tri(pt(w, x, y, d), pt(w, x + r * cosf(a), y + r * sinf(a), d), pt(w, x + r * cosf(b), y + r * sinf(b), d), c);
    }
}
static void signArt(Wall w, int sign) {
    const float d = .114f, m = -.86f;
    switch (sign) {
    case LOLLIPOP:
        panelAt(w, 0, m - .32f, .035f, .3f, d, 0xf6ecd2);
        disc(w, 0, m + .1f, .26f, d, 0xf6ecd2);
        disc(w, 0, m + .1f, .19f, d + .01f, 0xe2577f);
        disc(w, 0, m + .1f, .11f, d + .02f, 0xf6ecd2);
        disc(w, 0, m + .1f, .05f, d + .03f, 0xe2577f);
        break;
    case PAINTED_SUN:
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3 + .2f, u = cosf(a), v = sinf(a);
            tri(pt(w, u * .4f, m + v * .36f, d), pt(w, u * .2f - v * .07f, m + v * .2f + u * .07f, d),
                pt(w, u * .2f + v * .07f, m + v * .2f - u * .07f, d), 0xe8932f);
        }
        disc(w, 0, m, .19f, d + .01f, 0xf2b632);
        break;
    case PAW:
        disc(w, 0, m - .1f, .2f, d, 0xf6ecd2);
        for (int i = -1; i <= 1; i++)
            disc(w, .22f * i, m + (i ? .15f : .24f), .09f, d, 0xf6ecd2);
        break;
    case UMBRELLA:
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 4, b = a + PI / 4;
            tri(pt(w, 0, m, d), pt(w, .38f * cosf(a), m + .34f * sinf(a), d), pt(w, .38f * cosf(b), m + .34f * sinf(b), d),
                i % 2 ? 0xe2b04a : 0xc4574a);
        }
        panelAt(w, 0, m - .3f, .025f, .3f, d, 0xf6ecd2);
        panelAt(w, .06f, m - .32f, .08f, .05f, d, 0xf6ecd2);
        break;
    default:
        disc(w, 0, m, .32f, d, 0xe2b04a);
        disc(w, 0, m, .26f, d + .01f, 0xf6ecd2);
        panelAt(w, 0, m, .02f, .2f, d + .02f, shadow); // Three o'clock
        panelAt(w, .08f, m - .02f, .09f, .04f, d + .02f, shadow);
    }
}
static void signboard(Wall wall, float u, float y, int sign) {
    static const Color ground[] = {0x73302a, 0x205050, 0x8f3d5c, 0x3f7f96, 0x9a5a2c, 0x54407c, 0x3a5272};
    bool inn = sign == TANKARD;
    limb(pt(wall, u, y, 0), pt(wall, u, y, 1.814), .074, .066, 5, heartwood);
    Wall plaque = wall;
    V center = pt(wall, u, y, 1.083);
    plaque.x = center.x;
    plaque.y = y;
    plaque.z = center.z;
    for (int j = -1; j <= 1; j += 2) {
        V top = pt(wall, u, y, 1.083 + j * .441f);
        limb(top, (V){top.x, top.y - .396f, top.z}, .027, .026, 4, copper);
    }
    box3(center.x, y - 1.35f, center.z, .084, 1, .674, heartwood);
    for (int j = -1; j <= 1; j += 2) {
        plaque.nx = j;
        plaque.nz = 0;
        panelAt(plaque, 0, -1.228, .595, .769, .089, ground[sign]);
        if (inn) {
            panelAt(plaque, 0, -1.046, .262, .288, .114, lamp);
            panelAt(plaque, 0, -.772, .311, .059, .114, copper);
            panelAt(plaque, 0, -.689, .094, .083, .114, lamp);
            slant(plaque, .191, .37, -.965, -.69, .068, .119, lamp);
            slant(plaque, -.215, -.369, -.981, -.826, .063, .119, copper);
        } else if (sign > TANKARD)
            signArt(plaque, sign);
        else {
            panelAt(plaque, 0, -.88, .401, .206, .114, lamp);
            panelAt(plaque, 0, -1.124, .289, .069, .114, lamp);
            panelAt(plaque, 0, -1.06, .13, .206, .114, lamp);
        }
    }
}

static void forge(void) {
    for (int i = 0; i < 6; i++) {
        float x = 6.5f + i * .48f;
        box3(x, -.19f, 2.6f, .237, .44, .732, i % 2 ? 0x756675 : 0x675568);
    }
    box3(7.5, .249, 2.6, .563, .21, .422, shadow);
    box3(7.5, .455, 2.6, .261, .419, .281, 0x393047);
    box3(7.5, .826, 2.6, .713, .256, .356, 0x524657);
    limb((V){6.81, 1, 2.6}, (V){6.27, 1.057, 2.6}, .152, .043, 6, 0x746878);
    // A hot bar stays on the anvil while Talla turns to greet visitors.
    limb((V){7.12f, 1.118f, 2.327f}, (V){7.89f, 1.118f, 2.327f}, .053f, .038f, 5, 0xff9727);
    box3(8.74, .256, 2.71, .484, .843, .561, 0x873c32);
    box3(8.74, .914, 2.71, .449, .285, .509, 0xff8930);
    for (int i = 0; i < 6; i++) {
        float a = i * .167f - .41f;
        taper(8.75f + a, 1.039f, 2.69f + .13f * sinf(i * 2), .157, 0, i % 2 ? .427f : .72f, 5,
              i % 2 ? lamp : 0xf65923);
    }
}

void villageDetails(int X, int Z) {
#define WITHIN(x, z) ((x) >= X && (x) < X + 16 && (z) >= Z && (z) < Z + 16)
    if (WITHIN(-3, 1))
        belfry();
    if (WITHIN(6, -7))
        shopCanopy();
    if (WITHIN(7, 2)) {
        forge();
        signboard((Wall){12, 0, 3, 0, -1, 3.3f}, -2.97f, 3.91f, HAMMER);
    }
    if (WITHIN(-12, 2))
        signboard((Wall){-12, 0, 2, 0, -1, 4}, 3.431f, 3.834f, TANKARD);
    static const uint8_t trade[] = {[0] = LOLLIPOP, [4] = PAINTED_SUN, [6] = PAW, [7] = UMBRELLA, [8] = CLOCK};
    for (int i = 0; i < (int)COUNT(trade); i++) {
        House b = houses[i];
        if (trade[i] && WITHIN(b.x, b.z))
            signboard((Wall){b.x, ground(b.x, b.z), b.z - b.d, 0, -1, b.w}, .33f - b.w, fminf(3.834f, b.h + .05f), trade[i]);
    }
#undef WITHIN
}
