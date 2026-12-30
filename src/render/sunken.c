#include "dungeon.h"
#include "joinery.h"
#include "rig.h"

// Seen from above the water the village has peaked tin roofs. From
// underneath there are rafters, little glints of light and, at either
// end of the street, the remains of a bright red painted sign.
enum {
    DEEP = 0x0c3647,
    DARK = 0x103a3e,
    ALGAE = 0x287a66,
    AQUA = 0x61e3bf,
    BUBBLE = 0xccfff1,
    GREEN_INK = 0x285863,
    MOSS = 0x678553,
    VERDIGRIS = 0x4ea293,
    DIM = 0x265460,
    CORAL_RED = 0xd45039,
    SAFFRON = 0xff9142,
    CHESTNUT = 0x612d33,
    BULLION = 0xffcb61,
    CITRON = 0xfff494,
    RIVET = 0xa15128,
    RUBBER = 0x292941
};
#define SKIN -32.f
#define BED (SKIN - 10.887f)
static V rotate(V at, float face, float x, float y, float z) {
    float a = sinf(face), b = cosf(face);
    return (V){at.x + x * b + z * a, at.y + y, at.z + z * b - x * a};
}
static void coil(V p, float r) {
    float a = r * .54f;
    taper(p.x, p.y, p.z, r, r, .079f, 9, RIVET);
    taper(p.x, p.y + .079f, p.z, .67f * r, .67f * r, 2 * a, 12, BULLION);
    for (int i = 0; i < 3; i++)
        taper(p.x, p.y + .13f + .31f * r * i, p.z, .73f * r, .73f * r, .03f, 9, COPPER);
    taper(p.x, p.y + .079f + 2 * a, p.z, r, r, .078f, 9, HONEYPINE);
    taper(p.x, p.y + .157f + 2 * a, p.z, .33f * r, .28f * r, .034f, 8, CHESTNUT);
}
static void glassHood(V at, float yaw, float k, bool lamp) {
#define H(x, y, z) rotate(at, yaw, (x) * k, (y) * k, (z) * k)
    ball(at, .387f * k, COPPER);
    taper(at.x, at.y - .362f * k, at.z, .402f * k, .295f * k, .141f * k, 12, BULLION);
    taper(at.x, at.y - .393f * k, at.z, .347f * k, .414f * k, .041f * k, 12, RIVET);
    taper(at.x, at.y + .189f * k, at.z, .344f * k, .293f * k, .052f * k, 12, BULLION);
    limb(H(0, 0, .219f), H(0, 0, .392f), .347f * k, .271f * k, 12, BULLION);
    limb(H(0, 0, .391f), H(0, 0, .406f), .234f * k, .219f * k, 12, 0x27576a);
    limb(H(-.124f, .114f, .41f), H(-.067f, .16f, .411f), .036f * k, .021f * k, 5, BUBBLE);
    limb(H(.132f, -.126f, .413f), H(.173f, -.069f, .412f), .009f * k, .016f * k, 4, AQUA);
    for (int s = -1; s <= 1; s += 2) {
        limb(H(s * .283f, .015f, 0), H(s * .416f, .015f, 0), .143f * k, .123f * k, 9, SUNLIT);
        limb(H(s * .414f, .015f, 0), H(s * .441f, .015f, 0), .082f * k, .075f * k, 9, DIM);
        limb(H(s * .227f, -.187f, -.222f), H(s * .11f, .136f, -.372f), .029f * k, .026f * k, 5,
             BULLION);
    }
    // A little lamp above the visor and two studs for the line.
    limb(H(0, .289f, -.081f), H(0, .373f, .223f), .123f * k, .113f * k, 7, RUBBER);
    limb(H(0, .374f, .223f), H(0, .377f, .242f), .089f * k, .089f * k, 7,
         lamp ? CITRON : VERDIGRIS);
    limb(H(-.09f, .035f, -.36f), H(.09f, .035f, -.36f), .049f * k, .049f * k, 6, CITRON);
#undef H
}
void shoreHood(const Game *g) {
    const unsigned k = g->p.curtain;
    float t = g->poseTime * DT;
    const float x = -4.98f, z = -11.22f;
    // The two booths have entirely different profiles from the boat.
    for (int i = -1; i <= 1; i += 2) {
        box3(x + i * .426f, 0, z, .073f, .947f, .162f, CHESTNUT);
        box3(-9.63f + i * .824f, 0, -11.27f, .067f, 2.182f, .082f, HONEYPINE);
        box3(-9.63f + i * .824f, .19f, -11.27f, .09f, .247f, .121f, ALGAE);
    }
    box3(x, .797f, z, .618f, .129f, .37f, HONEYPINE);
    box3(x, .63f, z, .51f, .146f, .115f, COPPER);
    glassHood((V){x, 1.353f, z}, PI - .31f, 1.1f, true);
    V a = {x + .351f, 1.274f, z + .109f};
    for (int i = 1; i <= 14; i++) {
        V b = {x + .38f + .29f * sinf(.282f * i), 1.3f - .155f * i + .044f * sinf(t + i),
               z + .011f * i * i};
        linkBeam(a, b, .038f, .038f, 5, i % 2 ? SAFFRON : CHESTNUT);
        a = b;
    }
    if (k & LIFELINE)
        coil((V){x - .375f, .927f, z - .083f}, .187f);
    box3(-9.63f, .185f, -11.27f, .814f, .607f, .308f, GREEN_INK);
    box3(-9.63f, .794f, -11.27f, .924f, .091f, .387f, BULLION);
    for (int i = -3; i <= 3; i++) {
        float u = -9.63f + i * .297f;
        Color c = i % 2 ? CITRON : VERDIGRIS;
        quad((V){u - .146f, 1.947f, -11.842f}, (V){u + .146f, 1.947f, -11.842f},
             (V){u + .146f, 2.267f, -10.932f}, (V){u - .146f, 2.267f, -10.932f}, c);
        tri((V){u - .145f, 1.947f, -11.842f}, (V){u + .145f, 1.947f, -11.842f},
            (V){u, 1.765f, -11.851f}, c);
    }
    coil((V){-10.153f, .89f, -11.266f}, .211f);
    if (!(k & PAID_SPOOL))
        coil((V){-9.62f, .889f, -11.266f}, .247f);
    jar((V){-9.119f, .89f, -11.274f}, .169f, .423f, CORAL_RED);
    if (k & GAVE_SHOW)
        for (int i = 0; i < 7; i++) {
            float u = x - .62f * i;
            float y = 2.76f - .4f * sinf(PI * i / 6);
            if (!i)
                box3(x + .108f, 0, z + .341f, .042f, 2.91f, .039f, HONEYPINE);
            ball((V){u, y - .107f, z + .24f}, .089f, i % 2 ? SUNLIT : AQUA);
            linkBeam((V){u, y, z + .24f},
                     (V){u - .62f, 2.76f - .4f * sinf(PI * (i + 1) / 6), z + .24f}, .018f, .018f, 4,
                     RUBBER);
        }
}

// Arms scull together on the pull line. At rest the little bronze
// boots hang down. Under way the knees bend in opposition and a broad
// leather fin follows each heel.
static void diver(const Game *g, V p) {
    const GreenWater *u = &g->green;
    Color jacket = coats[g->p.coat];
    float face = u->face, m = u->turn ? 1 : clamp(dist(u->side, u->swim) * .261f, 0, 1);
    float f = u->kick, bend = .211f + u->pitch + .079f * sinf(f);
    float w = cosf(bend), h = sinf(bend);
#define D(x, y, z) rotate(p, face, (x), (y) * w - (z) * h, (z) * w + (y) * h)
    V collar = D(0, .228f, 0), waist = D(0, -.207f, 0);
    limb(waist, collar, .198f, .256f, 9, jacket);
    limb(D(0, -.234f, 0), D(0, -.126f, 0), .211f, .235f, 9, RUBBER);
    limb(D(0, -.15f, 0), D(0, -.12f, 0), .241f, .238f, 9, SAFFRON);
    V tank = D(0, .015f, -.259f);
    limb(D(0, -.173f, -.259f), D(0, .21f, -.247f), .123f, .112f, 7, VERDIGRIS);
    limb(tank, D(0, .065f, -.259f), .129f, .13f, 7, SUNLIT);
    for (int s = -1; s <= 1; s += 2) {
        float stroke = s * sinf(f), flutter = s * cosf(f);
        V shoulder = D(.237f * s, .136f, 0), elbow = D(.394f * s, .029f + .13f * stroke, .154f);
        V hand = D(.519f * s, .101f + .174f * stroke, .253f + .116f * flutter);
        if (u->pull > 0) {
            // Reach past the other fist, take the weight, draw back.
            // Both hands stay clear of the hood on the way out.
            float k = u->pull * u->pull * (3 - 2 * u->pull);
            float reach = s * sinf(2 * f), sweep = s * cosf(2 * f);
            V arm = D((.435f - .056f * reach) * s, .255f + .114f * reach,
                      .187f + .036f * sweep);
            V grip = D((.164f + .048f * sweep) * s, .42f + .16f * reach, .418f + .057f * sweep);
            elbow = addV(scaleV(elbow, 1 - k), scaleV(arm, k));
            hand = addV(scaleV(hand, 1 - k), scaleV(grip, k));
        }
        limb(shoulder, elbow, .109f, .092f, 7, jacket);
        limb(elbow, hand, .094f, .083f, 7, SAFFRON);
        ball(hand, .082f, CHESTNUT);
        // Bend at the joints. The shin trails the thigh, the fin trails
        // the ankle. Each segment keeps its length through a kick.
        float hip = .414f * stroke, shin = hip - .362f - .236f * flutter;
        float fin = .58f + .271f * stroke - .316f * flutter;
        float ky = -.192f - .327f * cosf(hip), kz = .327f * sinf(hip);
        float ay = ky - .291f * cosf(shin), az = kz + .291f * sinf(shin);
        float dy = cosf(fin), dz = sinf(fin);
        V thigh = D(.123f * s, -.192f, 0), knee = D(.169f * s, ky, kz);
        V heel = D(.181f * s, ay, az);
        limb(thigh, knee, .113f, .087f, 7, GREEN_INK);
        limb(knee, heel, .098f, .071f, 6, RUBBER);
        limb(heel, D(.19f * s, ay - .082f * dy, az + .082f * dz), .079f, .091f, 5, SAFFRON);
        V end = D(.221f * s, ay - .293f * dy, az + .293f * dz);
        limb(heel, end, .067f, .115f, 4, COPPER);
        V lip = D(.229f * s, ay - .347f * dy, az + .347f * dz);
        limb(end, lip, .116f, .124f, 4, BULLION);
        if (u->turn)
            linkBeam(hand, (V){0, SKIN - 7.3f, 12.48f}, .014f, .01f, 4, CITRON);
    }
    V head = D(0, .439f, .021f);
    glassHood(head, face, .817f, true);
    for (int i = 0; i < 7; i++) {
        float t = fmodf(u->time * .023f + i * .31f, 1.92f);
        V b = {head.x + .388f + .106f * sinf(7 * t), head.y + t, head.z - .15f - .21f * m * t};
        taper(b.x, b.y, b.z, .016f, .043f + .019f * cosf(i), .072f, 5, i % 2 ? AQUA : BUBBLE);
    }
#undef D
}
static void beamArch(float z, float y, float radius, Color stone) {
    // A real gap, all the way to the floor. Each voussoir has a face
    // on the inside so it stays visible from underneath the lip.
    for (int i = 0; i < 14; i++) {
        float a = PI * i / 14, b = a + PI / 14;
        float r = radius + (i == 6 || i == 7 ? .64f : .491f);
        V x = {radius * cosf(a), y + radius * sinf(a), z},
          u = {radius * cosf(b), y + radius * sinf(b), z};
        V w = {r * cosf(a), y + r * sinf(a), z}, v = {r * cosf(b), y + r * sinf(b), z};
        quad(x, w, v, u, shade(stone, i % 2 ? .8f : 1));
        w = x;
        v = u;
        w.z += .521f;
        v.z += .521f;
        quad(x, w, v, u, GREEN_INK);
        linkBeam(x, u, .054f, .055f, 5, AQUA);
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = (radius + .241f) * s;
        box3(x, BED, z + .256f, .241f, y - BED, .253f, stone);
        box3(x, y - .215f, z + .239f, .363f, .287f, .348f, BULLION);
        box3(x, BED, z + .28f, .35f, .847f, .371f, GREEN_INK);
    }
}
static void backdrop(void) {
    box3(0, BED - .135f, 4, 19, .135f, 20, DIM);
    box3(0, SKIN + 4, 4, 19, .321f, 20, 0x499d98);
    for (int s = -1; s <= 1; s += 2) {
        box3(s * 18.467f, BED, 4, .313f, 15, 20, DEEP);
        box3(0, BED, 4 + s * 19.021f, 19, 15, .334f, DEEP);
        for (int j = 0; j < 11; j++) {
            float x = s * (12.25f + .93f * sinf(1.249f * j)), z = j * 2.75f - 9;
            float height = 6.92f + 3.9f * cosf(4.131f * j);
            box3(x, BED, z, 1.101f, height, 1.164f, shade(DIM, .74f + .25f * sinf(j)));
            taper(x, BED + height, z, 1.764f, .234f, 2.271f, 5, DARK);
            for (int w = 0; w < 3; w++)
                box3(x - .463f + w * .46f, BED + height - 1.569f, z - 1.174f, .133f, .746f, .013f,
                     w == j % 7 ? AQUA : DEEP);
        }
    }
    // Lit doors behind the inner arch, with three theatre lamps.
    box3(0, BED, 15.416f, 12.41f, 10.753f, .42f, DEEP);
    for (int i = -4; i <= 4; i++) {
        float x = i * 2.58f;
        box3(x, BED, 14.685f, .272f, 10.04f, .284f, GREEN_INK);
        box3(x, BED + 4.517f, 14.56f, .407f, .318f, .469f, VERDIGRIS);
        if (i) {
            float u = x + copysignf(1.23f, x);
            box3(u, BED + 6.797f, 14.964f, .534f, 2.49f, .065f, ALGAE);
            box3(u, BED + 6.8f, 14.822f, .054f, 2.5f, .097f, DEEP);
            taper(x, BED + 9.957f, 14.62f, .477f, .01f, 1.315f, 6, AQUA);
        }
    }
    for (int i = -3; i <= 3; i++)
        box3(i * .663f, BED, 13.577f, .327f, 5.102f, .125f, i % 2 ? 0x5ab9a0 : 0x4eab98);
    for (int i = 0; i < 6; i++)
        box3(0, BED + i * .236f, 10.21f + i * .578f, 2.629f, .245f, .303f,
             shade(VERDIGRIS, .69f + .049f * i));
    beamArch(12.587f, SKIN - 7.069f, 2.082f, 0x429783);
    limb((V){-2.51f, SKIN - 6.106f, 12.422f}, (V){2.51f, SKIN - 6.106f, 12.422f}, .117f, .106f, 8,
         RIVET);
    for (int s = -1; s <= 1; s++) {
        float x = s * 1.434f, y = SKIN - 5.981f;
        ball((V){x, y, 12.339f}, .246f, s ? BULLION : CITRON);
        taper(x, y + .17f, 12.339f, .19f, .085f, .163f, 7, SAFFRON);
    }
}
static void chimney(const SunkenBlock *b, int i, const Game *g) {
    float x = b->x, z = b->z, y = SKIN - b->top, h = y - BED, w = b->w, l = b->d;
    Color wall = !i ? 0x974441 : i == 1 ? 0x62795a : i == 2 ? 0x477490 : GREEN_INK;
    box3(x, BED, z, w, h - .11f, l, wall);
    box3(x, y - .202f, z, w + .08f, .21f, l + .085f, !i ? SAFFRON : VERDIGRIS);
    // Windows, quoins, fallen ridge and the sill of the shop.
    for (int s = -1; s <= 1; s += 2) {
        box3(x + s * (w - .129f), BED, z, .142f, h - .208f, l + .017f, shade(wall, .721f));
        float u = x + s * w * .467f;
        if (i && h > 2.17f) {
            box3(u, y - 1.963f, z - l - .018f, .252f, 1.166f, .038f, DEEP);
            box3(u, y - 1.967f, z - l - .043f, .043f, 1.172f, .031f, AQUA);
            box3(u, y - 1.258f, z - l - .053f, .25f, .061f, .033f, VERDIGRIS);
        }
        if (i == 1 || i == 2)
            limb((V){x + w * s, y + .026f, z + l - .282f}, (V){x, y + 1.77f, z + l - .282f}, .112f,
                 .116f, 5, wall);
    }
    if (!i) {
        for (int j = 1; j <= 6; j++) {
            float u = BED + j * .97f;
            box3(x, u, z, w + .038f, .084f, l + .029f, CHESTNUT);
            box3(x - w - .074f, u + .274f, z, .131f, .119f, l * .64f, SAFFRON);
        }
        box3(x, y + .021f, z, .993f, .046f, .997f, DARK);
        for (int s = -1; s <= 1; s += 2)
            limb((V){x + s * .464f, y - 1.358f, z - l - .092f},
                 (V){x + s * .971f, y - 1.697f, z - l - .097f}, .083f, .127f, 5, BULLION);
    } else if (i == 1) {
        for (int k = -1; k <= 1; k++) {
            float a = x + k * 1.045f, c = z - .48f * k;
            taper(a, y + .031f, c, .361f, .478f, .519f, 9, k ? OAK : HONEYPINE);
            for (int j = 0; j < 3; j++)
                taper(a, y + .147f + j * .168f, c, .422f + j * .034f, .421f + j * .034f, .042f, 9,
                      CHESTNUT);
        }
        if (!(g->p.curtain & HAS_SPOOL))
            coil((V){x, y + .567f, z - .053f}, .399f);
    } else if (i == 2) {
        box3(x, y + .039f, z - .961f, .562f, .661f, .356f, CHESTNUT);
        box3(x, y + .694f, z - .961f, .61f, .12f, .383f, HONEYPINE);
        if (!(g->p.curtain & PROMPT_CARD)) {
            box3(x, y + .828f, z - .935f, .333f, .043f, .212f, CITRON);
            for (int n = -1; n <= 1; n++)
                box3(x, y + .874f, z - .935f + n * .093f, .195f, .009f, .017f, CHESTNUT);
        }
    }
}
static void life(const Game *g) {
    const GreenWater *d = &g->green;
    float time = d->time * DT;
    for (int i = 0; i < 62; i++) {
        float a = i * 1.975f, x = 9.41f * sinf(a),
              z = i % 2 ? 9.96f * cosf(2.479f * i) + 3.34f : 7.07f * cosf(i) + 5;
        float h = 1.632f + 1.319f * sinf(i * 4.157f);
        float tide = .673f + .583f * sinf(time * 1.4f + a);
        V l = {x - .218f, BED, z}, r = {x + .196f, BED, z + .014f},
          m = {x + tide * .369f, BED + h * .543f, z - .071f};
        V t = {x + tide, BED + h, z + .39f};
        tri(l, r, m, ALGAE);
        l = m;
        l.x -= .159f;
        r = m;
        r.x += .233f;
        tri(l, r, t, i % 3 ? VERDIGRIS : MOSS);
        float j = fmodf(9 * time + i * 2.362f, 23.f);
        V speck = {j - 12, SKIN - 6.422f + 1.26f * cosf(a), 5.956f + 3.59f * sinf(i)};
        V q = speck;
        q.x += .132f + .24f * cosf(i);
        linkBeam(speck, q, .018f, .012f, 3, AQUA);
    }
    for (int i = 0; i < 36; i++) {
        float t = i * 1.639f + time;
        V a = {-9.7f + fmodf(6.275f * i + 2.16f * time, 20.35f),
               SKIN - .87f - 5.1f * powf(cosf(3.261f * i), 2), -3 + 14.42f * fabsf(sinf(i))};
        if (i % 4 == 0) {
            V h = a;
            h.y -= .085f;
            limb(h, a, .033f, .061f, 4, BUBBLE);
            continue;
        }
        V b = {a.x - .386f, a.y + .091f * sinf(t), a.z + .062f * cosf(5 * t)};
        limb(a, b, .039f, .096f, 5, i % 3 ? AQUA : BULLION);
        tri(b, (V){b.x - .275f, b.y + .145f, b.z + .137f * sinf(9 * t)},
            (V){b.x - .302f, b.y - .146f, b.z + .139f * sinf(9 * t)}, SAFFRON);
    }
    for (int i = 0; i < 39; i++) {
        float x = 9.68f * sinf(3.768f * i) + .798f * sinf(.82f * time + i),
              z = 11.81f * cosf(1.631f * i) + 3;
        V a = {x, BED + .012f + .005f * i, z};
        V b = {x + .413f, BED + .012f + .005f * i, z + .332f}, c = {x + 1.687f, b.y, z + .156f};
        tri(a, b, c, ALGAE);
    }
    // Chevrons on three lengths of bunting all point with the current.
    for (int i = 0; i < 3; i++) {
        float z = 6.81f + i * .91f, x = i == 0 ? -5.23f : i == 1 ? 3.98f : -4.51f;
        if (d->z > z + .44f)
            continue;
        V a = {x, BED, z}, b = {x, SKIN - 5.13f - .711f * i, z};
        limb(a, b, .038f, .027f, 5, COPPER);
        for (int k = 0; k < 4; k++) {
            float y = b.y - .161f + .171f * sinf(k - time * 3);
            V p = {x + .497f * k, y, z}, q = {p.x + .47f, y - .149f, z}, r = {p.x, y - .288f, z};
            tri(p, q, r, k % 2 ? SAFFRON : CITRON);
        }
    }
}
void lakeBelow(const Game *g) {
    const GreenWater *d = &g->green;
    V p = {d->x, SKIN - d->depth, d->z};
    // Raise the camera as the diver crosses the back of a roof. Do
    // not pull it through the chimney or swing left when input is right.
    float tilt = .446f, distBack = 4.77f;
    for (int i = 0; i < ruinCount; i++) {
        const SunkenBlock *b = ruins + i;
        float height = d->depth - b->top + .579f;
        float reach = p.z - b->z - b->d;
        if (height > 0 && reach > 0 && reach < 5.91f && fabsf(p.x - b->x) < b->w + .78f) {
            float angle = atan2f(height + .355f, reach);
            float ease =
                clamp((b->w + .78f - fabsf(p.x - b->x)) / .712f, 0, 1) * clamp(5.91f - reach, 0, 1);
            tilt = fmaxf(tilt, .446f + (angle - .446f) * ease);
        }
    }
    eye = (V){p.x, p.y + distBack * sinf(tilt), p.z - distBack * cosf(tilt)};
    yaw = 0;
    pitch = tilt - .035f;
    day = 1;
    setSightline();
    backdrop();
    for (int i = 0; i < ruinCount; i++)
        chimney(ruins + i, i, g);
    life(g);
    diver(g, p);
    ++stats.actors;
}
