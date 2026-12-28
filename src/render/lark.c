#include "render.h"

// Miss Lark's mark, cut on the barge, copied in chalk and pieced in glass.
// Coordinates are in hundredths of the wing's reach. The same drawing can
// face four ways. The eye and the key must always sit on the viewer's side.
typedef struct {
    V c;
    float right, along, scale;
} Print;

static Print sheet(V c, float size, LarkSide side) {
    float x = (side == HULL_NEAR) - (side == HULL_FAR);
    float z = (side == WEST_SLATE) - (side == EAST_CUPBOARD);
    return (Print){c, x, z, size * .01f};
}

static V pt(Print m, float u, float v, float depth) {
    return (V){m.c.x + u * m.right * m.scale + depth * m.along, m.c.y + v * m.scale,
               m.c.z + u * m.along * m.scale - depth * m.right};
}

static void oval(Print m, float u, float v, float w, float h, float depth, Color c) {
    V a = pt(m, u, v + h, depth);
    for (int j = 1; j <= 8; ++j) {
        float t = PI * j / 4;
        V b = pt(m, u + w * sinf(t), v + h * cosf(t), depth);
        tri(pt(m, u, v, depth), a, b, c);
        a = b;
    }
}

static void hoop(Print m, float x, float y, float outer, float inner, float depth, Color color,
                 int steps) {
    V a = pt(m, x, y + outer, depth), b = pt(m, x, y + inner, depth);
    for (int i = 1; i <= steps; i++) {
        float t = 2 * PI * i / steps, s = sinf(t), c = cosf(t);
        V p = pt(m, x + s * outer, y + c * outer, depth);
        V q = pt(m, x + s * inner, y + c * inner, depth);
        quad(a, b, q, p, color);
        a = p;
        b = q;
    }
}

// The bow of the key is open, wide enough for the light from the hub.
// Two square wards keep it readable at 320 even on the small keel plate.
static void parcelKey(Print m) {
    Color gold = 0xffc13e, fire = 0xfff396;
    if (m.along > 0)
        oval(m, 79, -3, 16, 16, .006f, 0x133446);
    hoop(m, 79, -3, 17.6f, 9.1f, .009f, gold, 10);
    quad(pt(m, 74, -18, .009f), pt(m, 84, -18, .009f), pt(m, 84, -70, .009f), pt(m, 74, -70, .009f),
         gold);
    for (int k = 0; k < 2; k++) {
        float u = 53 + 4 * k, v = -43 - 18 * k;
        quad(pt(m, u, v, .014f), pt(m, 75, v, .014f), pt(m, 75, v - 10, .014f),
             pt(m, u, v - 10, .014f), gold);
    }
    quad(pt(m, 69, -25, .017f), pt(m, 89, -25, .017f), pt(m, 89, -32, .017f), pt(m, 69, -32, .017f),
         fire);
    tri(pt(m, 84, -35, .016f), pt(m, 79, -35, .016f), pt(m, 84, -66, .016f), fire);
    tri(pt(m, 65, 3, .015f), pt(m, 71, 3, .015f), pt(m, 79, 14, .015f), fire);
}

void larkEmblem(V center, float size, LarkSide side, bool key, bool lit) {
    Print m = sheet(center, size, side);
    // Long swept wing, forked tail, lifted crest and a pale throat.
    Color dark = lit ? 0xb45230 : 0x177599, blue = lit ? 0xf2902a : 0x29bcca;
    Color tip = lit ? 0xffd44b : 0x8ae7ed, pale = lit ? 0xfff79b : 0xd5fff5;
    Color sun = lit ? 0xff842e : 0xffc34a;
    if (side == WEST_SLATE) {
        dark = 0x337aab;
        blue = 0x5bbddd;
        tip = 0x8be9ff;
        pale = 0xd6fffb;
    }
    // The hidden wing behind the head.
    tri(pt(m, -31, 1, 0), pt(m, 1, 62, 0), pt(m, 18, 11, 0), dark);
    tri(pt(m, 2, 10, .002f), pt(m, 12, 52, .002f), pt(m, 24, 10, .002f), blue);
    // Split tail and two bright tips.
    V tail = pt(m, -41, -12, .004f);
    tri(tail, pt(m, -103, -8, 0), pt(m, -66, -28, 0), tip);
    tri(tail, pt(m, -98, -46, 0), pt(m, -34, -28, 0), blue);
    tri(pt(m, -73, -36, .005f), pt(m, -98, -46, .005f), pt(m, -66, -33, .005f), pale);
    // Rounded breast. Use a continuous solid outline even on the unlit glass.
    static const signed char body[][2] = {{-69, -26}, {-37, -4},  {-4, 12},  {26, 23},
                                          {43, 23},   {60, 8},    {43, -12}, {21, -27},
                                          {-4, -33},  {-47, -25}, {-69, -26}};
    for (int k = 1; k < COUNT(body); k++)
        tri(pt(m, -3, -9, .007f), pt(m, body[k - 1][0], body[k - 1][1], .007f),
            pt(m, body[k][0], body[k][1], .007f),
            k < 6    ? blue
            : k < 10 ? pale
                     : tip);
    // A rising fan of long primaries in three bands.
    V joint = pt(m, 11, -4, .014f);
    tri(joint, pt(m, -45, 9, .014f), pt(m, -74, 74, .014f), tip);
    tri(joint, pt(m, -76, 48, .018f), pt(m, -53, 4, .018f), blue);
    tri(joint, pt(m, -72, 23, .022f), pt(m, -40, -12, .022f), dark);
    tri(joint, pt(m, -34, 2, .026f), pt(m, -70, 70, .026f), pale);
    tri(pt(m, -32, 1, .019f), pt(m, -16, -2, .019f), pt(m, -70, 45, .019f), tip);
    tri(joint, pt(m, -48, -9, .021f), pt(m, -28, -20, .021f), blue);
    tri(pt(m, -26, -15, .023f), pt(m, 5, -9, .023f), pt(m, -33, -10, .023f), tip);
    // Head, copper cheek, eye ring, beak and the two fine plumes.
    tri(pt(m, 27, 26, .012f), pt(m, 14, 51, .012f), pt(m, 47, 40, .012f), tip);
    tri(pt(m, 31, 29, .0135f), pt(m, 30, 58, .0135f), pt(m, 49, 39, .0135f), blue);
    oval(m, 40, 21, 27, 23, .015f, tip);
    tri(pt(m, 13, 20, .018f), pt(m, 65, 20, .018f), pt(m, 39, -9, .018f), pale);
    oval(m, 31, 10, 8, 6, .022f, sun);
    oval(m, 47, 24, 11, 11, .022f, pale);
    oval(m, 47, 24, 7.8f, 7.8f, .026f, 0x1e2037);
    tri(pt(m, 45, 30, .029f), pt(m, 49, 27, .029f), pt(m, 44, 24, .029f), 0xfffce0);
    if (key)
        parcelKey(m);
    tri(pt(m, 61, 21, .017f), pt(m, 93, 17, .017f), pt(m, 60, 10, .017f), 0xffae37);
    tri(pt(m, 62, 22, .021f), pt(m, 86, 18, .021f), pt(m, 60, 28, .021f), 0xffe880);
}

// The delivery door is built into the window itself. At a distance
// the bevel alone reads as a clasp. Up close you can see through to the
// shelves of the pantry, whether or not you have the cottage key yet.
void larkWindow(V center, bool key, bool lit, bool complete, bool close) {
    Print m = sheet(center, .389f, HULL_NEAR);
    if (close) {
        oval(m, -4, 7, 126, 115, -.028f, lit ? 0x9c4e43 : 0x3c3254);
        oval(m, -4, 7, 118, 108, -.022f, lit ? 0x34234a : 0x162440);
    }
    larkEmblem(center, .389f, HULL_NEAR, key, lit);
    if (!complete)
        return;
    // A tiny peaked door edged with brass, with the shutter folded out.
    Color rim = 0xffb436, ink = 0x372441;
    V a = pt(m, -44, -5, .033f), b = pt(m, -12, -5, .033f);
    V c = pt(m, -12, 26, .033f), d = pt(m, -44, 26, .033f);
    quad(a, b, c, d, ink);
    tri(d, c, pt(m, -28, 40, .033f), ink);
    if (!close)
        return;
    quad(pt(m, -40, -1, .037f), pt(m, -16, -1, .037f), pt(m, -16, 24, .037f), pt(m, -40, 24, .037f),
         0x0e455a);
    tri(pt(m, -40, 24, .037f), pt(m, -16, 24, .037f), pt(m, -28, 35, .037f), 0x16817e);
    oval(m, -28, 26, 3.3f, 3.3f, .042f, 0xffefa0);
    for (int i = 0; i < 2; i++) {
        float y = i * 11;
        quad(pt(m, -40, y, .042f), pt(m, -16, y, .042f), pt(m, -16, y + 2, .042f),
             pt(m, -40, y + 2, .042f), rim);
        for (int j = 0; j < 2; j++) {
            float x = -35 + j * 11;
            Color jar = (i == j) ? 0x7bf1c6 : 0xff7372;
            quad(pt(m, x - 3, y + 2, .046f), pt(m, x + 3, y + 2, .046f), pt(m, x + 4, y + 8, .046f),
                 pt(m, x - 4, y + 8, .046f), jar);
            quad(pt(m, x - 2, y + 8, .046f), pt(m, x + 2, y + 8, .046f),
                 pt(m, x + 2, y + 10, .046f), pt(m, x - 2, y + 10, .046f), 0xffdb84);
        }
    }
    quad(a, d, pt(m, -57, 32, .074f), pt(m, -57, -10, .074f), 0xb24b38);
    quad(pt(m, -48, 1, .054f), pt(m, -48, 20, .054f), pt(m, -54, 24, .068f), pt(m, -54, -3, .068f),
         0xff9753);
    oval(m, -51, 10, 2, 2, .078f, 0xfff7aa);
}

// A signature small enough to fit beside the key. The four scarf
// colors run in queue order, the same way round on either crossing.
static void ferryMarks(Print slate) {
    oval(slate, 135, 26, 24, 24, .023f, 0xffd262);
    oval(slate, 135, 26, 20, 20, .029f, 0xd78649);
    for (int i = 0; i < MICE; ++i) {
        oval(slate, 135 + (i & 1 ? 7 : -7), 26 + (i & 2 ? -7 : 7), 4, 4, .034f, 0x263747);
        float u = 122 + (i % 2) * 24;
        float v = -16 - i * 16;
        Color chalk = passengers[i].scarf;
        oval(slate, u, v, 7, 6, .022f, chalk);
        for (int k = -1; k <= 1; k += 2)
            oval(slate, u + 5 * k, v + 8, 2.5f, 3, .026f, chalk);
        oval(slate, u, v + 10, 2.5f, 3.5f, .026f, chalk);
    }
}

// The seven pupils sign below their teacher's mark. Their colored
// fingerprints replace the seven pale tally marks when the eighth light wakes.
void schoolDrawing(const Save *p) {
    bool done = (p->lark & EIGHTH_LIGHT) != 0;
    bool hasKey = (p->lark & BOTH_TRACES) == BOTH_TRACES;
    Print slate = sheet((V){-5.47f, 2.037f, 2.8f}, 1, WEST_SLATE);
    if (done && picnicReady(p->picnic))
        ferryMarks(slate);
    if (hasKey) {
        for (int j = 0; j < 3; j++) {
            float r = 66 + 8 * j;
            hoop(slate, 0, 0, r, r - 3, .002f, done ? 0xeeb767 : 0x57899e, 24);
        }
    }
    larkEmblem((V){-5.459f, 2.037f, 2.8f}, 1.05f, WEST_SLATE, hasKey, false);
    static const Color chalk[] = {0xff857e, 0xffb648, 0xffee98, 0x8bd96b,
                                  0x71e3e6, 0x89a4ff, 0xd792fa};
    for (int i = 0; i < COUNT(chalk); ++i) {
        float u = 36 * (i - 3);
        if (done) {
            oval(slate, u, -97 + ((i * 11) % 5), 10, 12, .028f, chalk[i]);
            oval(slate, u - 3, -93 + ((i * 11) % 5), 5, 6, .034f, shade(chalk[i], 1.31f));
        } else {
            quad(pt(slate, u - 4, -101, 0), pt(slate, u + 4, -101, 0), pt(slate, u + 7, -88, 0),
                 pt(slate, u - 1, -88, 0), 0xeed486);
        }
    }
    larkEmblem((V){4.729f, 1.297f, 2.8f}, .275f, EAST_CUPBOARD, true, true);
}
