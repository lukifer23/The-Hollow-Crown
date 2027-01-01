#include "dungeon.h"
#include "joinery.h"
#include "rig.h"

// The actors' stair, kept dry by the curtain. Oil lights low down,
// a second, green light from the windows that used to face uphill.
enum {
    RUSSET = 0x853143,
    TAB = 0xc23c36,
    ROSE = 0xf37f4f,
    POINT = 0xfcd680,
    BRIGHT = 0xfff8c9,
    GLAZE = 0x5edab8,
    WATER_BLUE = 0x33868c,
    BLACK_WATER = 0x0b384b,
    SLIP = 0x1a5263,
    DEEP_WOOD = 0x46283c,
    BROWN_RED = 0x793e36,
    TICK = 0x281d36,
    PIT_OAK = 0xbd7047,
    METAL = 0xd5934a,
    DANGER = 0xff5a32
};
static void floorLine(float x, float z, float dx, float dz, float y, float w, Color ink) {
    float d = dist(dx, dz);
    if (d < .0001f)
        return;
    float ex = dz * w / d, ez = -dx * w / d;
    quad((V){x + ex, y, z + ez}, (V){x + dx + ex, y, z + dz + ez}, (V){x + dx - ex, y, z + dz - ez},
         (V){x - ex, y, z - ez}, ink);
}
static void screenWall(int side) {
    float x = side * 11.249f;
    box3(x, -.34f, 0, .249f, 14, 12.406f, SLIP);
    box3(x * .97f, 0, 0, .151f, 1.281f, 12.311f, DEEP_WOOD);
    box3(x * .966f, 1.296f, 0, .131f, .117f, 12.341f, METAL);
    for (int i = 0; i < 5; i++) {
        float z = (i - 2) * 4.723f;
#if defined(__APPLE__)
        dfInteriorWindow(side*10.69f,1.919f,z,-side,0,1.38f,3.35f,DFRectangular,0x57c9b1);
        dfInteriorFixture(side*10.26f,4.87f,z-1.727f,6.1f,BRIGHT,1.05f,.54f);
#endif
        box3(side * 10.911f, 1.706f, z, .135f, 4.291f, 1.546f, BLACK_WATER);
        for (int j = -1; j <= 1; j++) {
            float h = j ? 3.069f : 3.764f;
            box3(side * 10.781f, 1.919f, z + .96f * j, .071f, h, .417f, j ? WATER_BLUE : 0x57c9b1);
            box3(side * 10.627f, 1.873f, z + .96f * j, .098f, h, .054f, SLIP);
        }
        for (int j = 0; j < 2; j++)
            box3(side * 10.601f, 3.071f + j * 1.349f, z, .125f, .079f, 1.612f, SLIP);
        box3(side * 10.587f, 1.579f, z - 1.788f, .334f, 10.587f, .206f, DEEP_WOOD);
        box3(side * 10.553f, 6.03f, z, .421f, .294f, 2.374f, BROWN_RED);
        for (int j = 0; j < 2; j++) {
            int s = j ? 1 : -1;
            box3(side * 9.719f, 6.361f, z + s * 1.902f, .287f, 2.618f, .276f, METAL);
            linkBeam((V){side * 9.719f, 8.927f, z + s * 1.902f},
                     (V){side * 7.324f, 12.42f, z + s * 1.902f}, .15f, .23f, 6, PIT_OAK);
        }
        box3(side * 10.35f, 6.329f, z, .69f, .139f, 2.37f, DEEP_WOOD);
        box3(side * 9.518f, 6.39f, z, .121f, .69f, 2.38f, BROWN_RED);
        box3(side * 9.51f, 7.083f, z, .144f, .071f, 2.396f, POINT);
        taper(side * 10.438f, 4.753f, z - 1.727f, .104f, .238f, .56f, 6, BRIGHT);
    }
}
static void footPost(int side, bool upper) {
    float x = 3.91f * side, z = 3.05f;
    if (!upper) {
        taper(x, 0, z, .761f, .712f, .479f, 8, DEEP_WOOD);
        taper(x, .481f, z, .688f, .54f, .491f, 8, METAL);
        return;
    }
    taper(x, .973f, z, .548f, .423f, 6.913f, 8, SLIP);
    for (int i = 0; i < 5; i++) {
        float y = 1.072f + 1.279f * i;
        taper(x, y, z, .563f, .541f, .117f, 9, i == 0 ? POINT : WATER_BLUE);
        for (int j = 0; j < 4; j++) {
            float a = j * PI / 2 + i * PI / 4, b = a + PI / 4;
            linkBeam((V){x + .588f * cosf(a), y + .061f, z + .588f * sinf(a)},
                     (V){x + .588f * cosf(b), y + 1.34f, z + .588f * sinf(b)}, .051f, .052f, 5,
                     METAL);
        }
    }
    taper(x, 7.644f, z, .61f, .993f, .852f, 8, COPPER);
    box3(x, 8.465f, z, .793f, .256f, .825f, POINT);
    for (int k = 0; k < 3; k++)
        linkBeam((V){x, 8.627f, z}, (V){side * (10 - k * 5), 11.151f, z + (k - 1) * 5.241f}, .17f,
                 .31f, 6, BROWN_RED);
}
static void velvet(int s) {
    for (int j = 0; j < 9; j++) {
        float x = (3.17f + .886f * j) * s, z = 11.741f, y = 8.611f + .28f * sinf(j);
        Color red = shade(TAB, .69f + .18f * (j % 3));
        float gather = s * (6.013f + .491f * j);
        V a = {x - s * .451f, y, z}, b = {x + s * .437f, y, z - .431f},
          c = {gather + s * .215f, 3.102f, z - .591f}, d = {gather - s * .27f, 3.102f, z - .47f};
        quad(a, b, c, d, red);
        quad(c, d, (V){x - s * .28f, .104f, z - .23f}, (V){x + s * .651f, .102f, z - .443f},
             shade(red, .821f));
        linkBeam(d, c, .132f, .14f, 7, POINT);
    }
    // Round upper lights and the tall pipes on the far wall
    for (int j = 0; j < 6; j++) {
        float x = s * (.271f + .522f * j), h = 4.96f + 1.21f * cosf(j * 1.23f);
        taper(x, .021f, 11.416f, .211f, .226f, h, 9, j % 2 ? WATER_BLUE : 0x379596);
        taper(x, h - .014f, 11.416f, .249f, .181f, .208f, 9, METAL);
        box3(x, h - .988f, 11.176f, .137f, .429f, .047f, BLACK_WATER);
        ball((V){x, 7.15f + .67f * sinf(j * .661f), 11.517f}, .151f, BRIGHT);
    }
}
static void woodwork(void) {
    // Prompt box, ticket rail, the framed bill and the seat.
    box3(-9.46f, 0, 4.21f, .772f, .97f, 1.33f, SLIP);
    box3(-9.46f, .976f, 4.21f, .809f, .122f, 1.362f, METAL);
    box3(-9.81f, 1.102f, 4.21f, .347f, 1.19f, 1.26f, BLACK_WATER);
    for (int i = 0; i < ELBOWS; i++) {
        float z = 3.281f + i * .463f;
        limb((V){-9.68f, 1.527f, z}, (V){-9.058f, 1.527f, z}, .063f, .052f, 6, POINT);
        limb((V){-9.09f, 1.527f, z}, (V){-9.018f, 1.527f, z}, .211f, .19f, 8,
             i % 2 ? TAB : WATER_BLUE);
        limb((V){-9.018f, 1.527f, z}, (V){-8.987f, 1.527f, z}, .073f, .071f, 7, BRIGHT);
    }
    box3(9.14f, 0, 4.247f, .787f, .95f, 1.83f, BROWN_RED);
    box3(9.14f, .971f, 4.247f, .82f, .114f, 1.871f, PIT_OAK);
    for (int i = 0; i < 7; i++) {
        float z = 2.762f + i * .489f;
        box3(8.813f, 1.09f, z, .217f, .082f, .164f, PEARL);
        box3(8.781f, 1.177f, z, .052f, .016f, .144f, TAB);
    }
    for (int s = -1; s <= 1; s += 2) {
        box3(-3.01f + s * .54f, 0, -5.79f, .064f, 2.316f, .067f, BROWN_RED);
        for (int k = -1; k <= 1; k += 2)
            box3(s * .458f, 0, 9.178f + k * .377f, .068f, k > 0 ? 1.571f : .655f, .069f, BROWN_RED);
    }
    box3(-3.01f, .646f, -5.79f, .86f, 1.644f, .076f, METAL);
    box3(-3.01f, .743f, -5.881f, .746f, 1.431f, .038f, PEARL);
    for (int i = 0; i < 4; i++)
        box3(-3.01f, 1.019f + i * .173f, -5.937f, .527f - .047f * i, .063f, .016f,
             i % 2 ? RUSSET : BROWN_RED);
    wheel((V){-3.01f, 1.859f, -5.931f}, .207f, .061f, 12, SLIP);
    box3(0, .55f, 9.178f, .587f, .151f, .485f, TAB);
    box3(0, 1.265f, 9.56f, .602f, .274f, .078f, PIT_OAK);
    box3(0, 1.489f, 9.542f, .62f, .081f, .092f, POINT);
    for (int s = -1; s <= 1; s++)
        box3(.228f * s, .643f, 9.55f, .052f, .637f, .044f, METAL);
}
void greenRoom(void) {
    box3(0, -.273f, 0, 11.13f, .219f, 12.227f, DEEP_WOOD);
    for (int j = -15; j <= 15; j++) {
        float z = j * .78f;
        box3(0, -.083f, z, 11.033f, .083f, .384f, shade(PIT_OAK, .613f + .052f * ((j + 17) % 5)));
    }
    for (int s = -1; s <= 1; s += 2) {
        screenWall(s);
        box3(0, -.134f, 12.336f * s, 11.29f, 13.344f, .329f, BLACK_WATER);
        footPost(s, false);
        velvet(s);
        for (int j = 0; j < 2; j++)
            floorLine(s * (5.94f + j * .172f), -4.26f, 0, 10.207f, .027f, .051f,
                      j ? WATER_BLUE : METAL);
        for (int i = 0; i < 12; i++)
            box3(s * (1.523f + .721f * i), .062f, -11.902f, .307f, 6.527f, .092f,
                 i % 2 ? SLIP : DEEP_WOOD);
        box3(s * 1.233f, .051f, -11.81f, .226f, 4.013f, .129f, METAL);
        ball((V){s * 1.298f, 3.996f, -11.647f}, .24f, BRIGHT);
    }
    box3(0, 13.071f, 0, 11.38f, .287f, 12.273f, SLIP);
    box3(0, .081f, -11.856f, 1.163f, 3.921f, .126f, WATER_BLUE);
    for (int i = 0; i < 8; i++)
        box3(0, .173f + i * .414f, -11.691f, .727f, .061f, .047f, GLAZE);
    for (int s = -1; s <= 1; s += 2)
        box3(s * .679f, .085f, -11.693f, .061f, 3.879f, .081f, POINT);
    // Inlaid seats and the two access lines stay below the feet.
    floorLine(-6.147f, -4.224f, 12.29f, 0, .047f, .077f, TAB);
    for (int i = -3; i <= 3; i++)
        floorLine(i * .59f - .141f, -4.259f, .251f, .32f, .064f, .094f, POINT);
    for (int i = 0; i < 28; i++) {
        float x = i % 14 * .831f - 5.393f, z = i / 14 * 1.17f - 9.289f;
        floorLine(x - .354f, z, .692f, 0, .03f, .323f, RUSSET);
        floorLine(x - .354f, z - .352f, .703f, 0, .044f, .031f, POINT);
    }
    dais(0, .018f, 1.11f, 4.656f, .177f, 48, METAL);
    dais(0, .017f, 1.11f, 4.328f, .095f, 48, SLIP);
    dais(0, .021f, 1.11f, 1.233f, .128f, 18, POINT);
    for (int j = 0; j < 12; j++) {
        float a = j * PI / 6;
        floorLine(1.31f * cosf(a), 1.11f + 1.31f * sinf(a), 2.804f * cosf(a), 2.804f * sinf(a),
                  .022f, .029f, METAL);
    }
    woodwork();
}

static V across(V v, float a, float x, float y, float z) {
    return (V){v.x + cosf(a) * x + sinf(a) * z, v.y + y, v.z - sinf(a) * x + cosf(a) * z};
}
// The old singer is a theatre machine. Six overlapping brass plates
// protect the bellows. A fan of tuned reeds runs up the spine and the
// lower jaw is hinged just behind the nearest pair of eyes.
static void singer(V at, float angle, float t, int state, float phase) {
    float wind = state == FIN_BREATH ? 1 : state == FIN_DRAG ? phase : 0;
    float jaw = .079f + .421f * wind + .047f * sinf(t * 4) + (state == FIN_DASH ? .18f : 0);
    float fan = state == FIN_SWEEP ? .353f + .647f * phase : .123f + .077f * sinf(t * 5);
    float flash = state == FIN_REST || state == FIN_BREATH || state == FIN_WIN;
    Color scale = flash ? 0x52baad : 0x19868a, eyeLight = flash ? BRIGHT : POINT;
    V spine = at;
    float bend = angle;
    for (int i = 0; i < 7; i++) {
        float width = .603f - i * .069f;
        float wave = sinf(4.611f * t - i * .834f);
        float next = bend + .094f * wave * (1 + i * .521f);
        V back = across(spine, next, 0, .068f * wave - .032f, -.358f);
        limb(spine, back, width, width * .782f, 9, i % 2 ? scale : shade(scale, .796f));
        V neck = across(spine, next, 0, 0, -.091f);
        limb(spine, neck, width * 1.044f, width * .985f, 9, i % 2 ? METAL : COPPER);
        V tip = across(back, next, 0, .929f - .048f * i + fan * .217f * sinf(i), -.18f);
        limb(back, tip, .114f, .078f, 6, i % 2 ? POINT : BRONZE);
        taper(tip.x, tip.y - .09f, tip.z, .073f, .137f, .131f, 6, POINT);
        if (i < 6) {
            V fin = across(back, next, 0, width * .779f, 0);
            tri(fin, tip, across(tip, next, 0, -.205f, -.393f), ROSE);
        }
        for (int s = -1; s <= 1; s += 2) {
            V gill = across(back, next, .721f * width * s, .092f, .091f);
            limb(gill, across(gill, next, .1f * s, .01f, -.271f), .072f, .091f, 6,
                 i % 2 ? GLAZE : POINT);
        }
        bend = next;
        spine = back;
    }
    for (int s = -1; s <= 1; s += 2) {
        V tip = across(spine, bend, s * .391f, s * .695f + .146f, -.819f),
          root = across(spine, bend, 0, 0, -.454f);
        tri(spine, root, tip, TAB);
        limb(spine, tip, .11f, .042f, 6, ROSE);
        V a = across(at, angle, .39f * s, 0, 0);
        for (int j = 0; j < 4; j++) {
            float w = .908f + fan * .924f + .099f * j;
            V ray = across(a, angle, s * w, .05f + j * .089f + .216f * sinf(5 * t + j * .437f),
                           .298f - .421f * j);
            limb(a, ray, .062f, .026f, 6, j ? POINT : BRIGHT);
            if (j)
                tri(a, ray, across(ray, angle, -.122f * s, -.085f, .414f), j % 2 ? TAB : ROSE);
        }
    }
#define F(x, y, z) across(at, angle, (x), (y), (z))
    limb(F(0, .069f, -.058f), F(0, .057f, .659f), .661f, .432f, 10, scale);
    limb(F(0, .014f, .429f), F(0, .132f, .988f), .39f, .291f, 9, METAL);
    limb(F(0, .084f, .744f), F(0, .086f, 1.031f), .336f, .308f, 9, POINT);
    limb(F(0, -.148f, .917f), F(0, -.153f, 1.049f), .192f, .219f, 8, TICK);
    V hinge = F(0, -.284f, .346f), chin = F(0, -.253f - jaw, 1.016f - jaw * .177f);
    limb(hinge, chin, .302f, .23f, 9, BROWN_RED);
    for (int s = -1; s <= 1; s += 2) {
        V a = F(.494f * s, .284f, .379f), b = F(.628f * s, .343f, .554f);
        limb(a, b, .244f, .184f, 9, DEEP_WOOD);
        limb(b, F(.654f * s, .358f, .596f), .17f, .156f, 9, eyeLight);
        limb(F(.655f * s, .358f, .593f), F(.689f * s, .372f, .642f), .092f, .071f, 7, TICK);
        limb(F(.132f * s, .533f, .31f), F(.712f * s, .564f, .286f), .123f, .091f, 6, METAL);
        limb(F(.212f * s, -.014f, .824f), F(.197f * s, -.301f, 1.082f), .074f, .012f, 6, BRIGHT);
        V lip = across(chin, angle, .192f * s, .013f, 0);
        limb(lip, across(lip, angle, 0, .212f, .063f), .064f, .016f, 5, BRIGHT);
        V barb = F(.384f * s, -.191f, .644f);
        V wick = F(.618f * s, -.339f + .129f * sinf(5 * t), 1.327f);
        linkBeam(barb, wick, .031f, .014f, 4, COPPER);
        ball(wick, .069f, GLAZE);
    }
#undef F
    ++stats.actors;
}
static void lights(const Game *g) {
    unsigned k = g->p.curtain;
    const float t = g->green.time * DT + g->poseTime * .011f;
    for (int i = 0; i < 3; i++) {
        float x = (i - 1) * 2.109f;
        bool lit = k & (LAMP_UP << i);
        float w = lit ? .04f * sinf(t * 1.89f + i) : 0;
        float y = lit ? 5.18f : 3.329f;
        for (int j = 0; j < 8; j++) {
            V a = {x + w * j, 8.531f - (8.531f - y) * j / 8, 10.621f},
              b = {x + w * (j + 1), 8.531f - (8.531f - y) * (j + 1) / 8, 10.621f};
            limb(a, b, j % 2 ? .061f : .104f, j % 2 ? .068f : .105f, 5, j % 2 ? DEEP_WOOD : COPPER);
        }
        x += 8 * w;
        taper(x, y - .174f, 10.621f, .514f, .143f, .233f, 8, METAL);
        taper(x, y - 1.018f, 10.621f, .333f, .442f, .852f, 8, lit ? BRIGHT : SLIP);
        taper(x, y - 1.171f, 10.621f, .204f, .426f, .173f, 8, COPPER);
        if (lit) {
#if defined(__APPLE__)
            dfFXLight(x,y-1.22f,10.381f,6.9f,BRIGHT,1.25f);
            dfFXFlare(x,y-1.22f,10.381f,.99f,BRIGHT,.52f);
#endif
            ball((V){x, y - 1.202f, 10.621f}, .125f, GLAZE);
            sparkle((V){x + .193f, y - .332f, 10.112f}, t + i, .127f, BRIGHT);
        }
    }
    // A sprung shutter uncovers a lit step. The dry public stair is
    // below the boards. A return visit can see straight into its light.
    int n = houseRound(k);
    for (int i = 0; i < 3; i++) {
        float x = -2.012f + 2.012f * i;
        box3(x, .028f, 11.009f, .963f, .764f, .159f, i < n ? GLAZE : DEEP_WOOD);
        for (int j = 0; j < 3; j++)
            box3(x, .127f + .237f * j, 10.819f, .906f, .045f, .053f, i < n ? BRIGHT : METAL);
    }
}
static void stageMarks(const Game *g) {
    int round = houseRound(g->p.curtain);
    const Singer *s = &g->fin;
    int state = s->state;
    float t = s->length ? s->age / (float)s->length : 0;
    float angle = s->heading;
    if (state == FIN_LASH || state == FIN_DASH) {
        float x = s->endX - s->fromX, z = s->endZ - s->fromZ;
        // The edges lock on to the exact path, including a blocking post.
        if (dist(x, z) > .015f) {
            angle = atan2f(x, z);
            for (int sign = -1; sign <= 1; sign += 2) {
                V v = across((V){s->fromX, 0, s->fromZ}, angle, sign * 1.283f, 0, 0);
                floorLine(v.x, v.z, x, z, .082f, .061f, DANGER);
            }
            for (int i = 0; i <= 5; i++) {
                V pt = {s->fromX + x * i * .166f, 0, s->fromZ + z * i * .166f};
                V h = across(pt, angle, 0, 0, .39f);
                for (int sign = -1; sign <= 1; sign += 2) {
                    V b = across(pt, angle, .38f * sign, 0, 0);
                    floorLine(h.x, h.z, b.x - h.x, b.z - h.z, .097f, .049f,
                              i < 6 * t ? BRIGHT : DANGER);
                }
            }
        }
    } else if (state == FIN_SWEEP) {
        dais(s->fx, .094f, s->fz, 3.698f, .145f, 36, DANGER);
        dais(s->fx, .088f, s->fz, 3.524f * t + .174f, .108f, 36, BRIGHT);
    } else if (state == FIN_DRAG) {
        for (int i = 0; i < 9; i++) {
            float a = i * 2 * PI / 9;
            for (int j = 0; j < 2; j++) {
                float r = 1.299f + fmodf(6.f - 5 * t + j * 1.631f, 3.264f);
                floorLine(s->fx + r * cosf(a), s->fz + r * sinf(a), -.665f * cosf(a),
                          -.665f * sinf(a), .081f, .052f, GLAZE);
            }
        }
    } else if (state == FIN_BREATH || (state == FIN_REST && s->exposed)) {
        dais(s->fx, .097f, s->fz, 1.32f, .142f, 22, BRIGHT);
        dais(s->fx, .093f, s->fz, 1.58f, .133f, 22, GLAZE);
    }
    float y = 1.094f + .061f * sin(g->green.time * .101f);
    if (state == FIN_RISE)
        y *= clamp(1.425f * t, .16f, 1);
    if (state == FIN_WIN)
        y += .367f * sinf(t * PI);
    singer((V){s->fx, y, s->fz}, angle, g->green.time * DT, state, t);
    dais(s->x, .112f, s->z, .59f, .089f, 16, s->hurt ? ROSE : s->shield ? GLAZE : BRIGHT);
    traveler(g, (V){s->x, .084f, s->z}, s->face);
    ++stats.actors;
    if (!g->p.weapon) {
        // Rill lends a boat hook even to somebody with no kit.
        V m = handsNow[1];
        float lift = .61f - .45f * clamp(s->reel * .18f, 0, 1);
        V tip = across(m, s->face, 0, lift, 1.133f - lift * .44f);
        limb(across(m, s->face, 0, -.19f, -.318f), tip, .048f, .04f, 6, METAL);
        V bill = across(tip, s->face, .147f, .034f, .131f);
        limb(tip, bill, .069f, .063f, 6, BRIGHT);
        limb(bill, across(tip, s->face, .284f, -.09f, -.073f), .062f, .019f, 6, BRIGHT);
    }
    if (s->shield || (s->braced && s->state == FIN_REST && s->age < 9)) {
        V m = across((V){s->x, 1.12f, s->z}, s->face, 0, 0, .677f);
        limb(across(m, s->face, 0, 0, -.046f), m, .502f, .481f, 11, s->braced ? BRIGHT : GLAZE);
    }
    if (s->reel && !s->charge && (g->p.weapon == STAFF || g->p.weapon == BOW)) {
        float f = clamp((15 - s->reel) * .13f, 0, 1);
        V start = {s->x, 1.193f, s->z};
        limb(start, (V){start.x + f * (s->fx - start.x), 1.128f, start.z + f * (s->fz - start.z)},
             .013f, .048f, 6, GLAZE);
    }
    if (state == FIN_WIN && round < 3)
        for (int i = 0; i < 9; i++)
            sparkle((V){s->fx + 1.54f * sinf(1.462f * i), y + t * 2.147f,
                        s->fz + 1.412f * cosf(1.462f * i)},
                    i + t * 7, .153f, POINT);
}
void greenHall(const Game *g) {
    lights(g);
    // Looking down from the flies in a fight, only the bases remain.
    footPost(-1, true);
    footPost(1, true);
    unsigned k = g->p.curtain;
    float t = g->poseTime * DT + g->green.time * DT;
    bool free = houseRound(k) == HOUSE_CATCHES;
    bool sitting = g->page == GREEN_PAGE && g->green.mode == STAGE_BOW && (k & TOOK_SEAT);
    if (sitting) {
        traveler(g, (V){0, .082f, 8.915f}, PI);
        ++stats.actors;
    } else if (free) {
        box3(.013f, .711f, 9.08f, .314f, .012f, .242f, PEARL);
        for (int i = 0; i < 3; i++)
            box3(-.051f, .724f, 9.147f - i * .059f, .153f - .022f * i, .007f, .011f, SLIP);
        if (k & TOOK_SEAT)
            for (int i = 0; i < 4; i++)
                box3(.105f + .031f * i, .737f, 8.954f + .053f * i, .018f, .012f, .031f, TAB);
    }
    float h = free ? 4.197f : 3.733f;
    float x = free ? 4.578f * sinf(t * .438f) : 1.53f * sinf(t * .846f);
    singer((V){x, h + .264f * sinf(t * 1.32f), 6.98f}, PI + .671f * cosf(t * .419f), t, FIN_RISE,
           0);
    if (k & PROMPT_CARD) {
        box3(8.642f, 1.146f, 5.59f, .311f, .07f, .279f, PEARL);
        box3(8.661f, 1.22f, 5.59f, .166f, .016f, .033f, TAB);
    }
    if (!free) {
        for (int i = 0; i < 5; i++) {
            float u = .2f * i, v = u + .2f;
            V a = {x + (2.46f - x) * u, h + .248f * sinf(t * 1.32f) - 1.27f * u,
                   7.208f + 3.302f * u};
            V b = {x + (2.46f - x) * v, h + .248f * sinf(t * 1.32f) - 1.27f * v,
                   7.208f + 3.302f * v};
            limb(a, b, .057f, .062f, 5, i % 2 ? METAL : TICK);
        }
    }
}
static void gaze(V from, V to) {
    eye = from;
    yaw = atan2f(to.x - from.x, to.z - from.z);
    pitch = atan2f(from.y - to.y, dist(to.x - from.x, to.z - from.z));
    setSightline();
}
bool greenCamera(const Game *g) {
    if (g->page != GREEN_PAGE)
        return false;
    int mode = g->green.mode;
    if (mode == BELOW_WATER || mode == DIVER_FOUND || mode == SURFACE_LINE) {
        lakeBelow(g);
        return true;
    }
    if (g->p.area == OSIER_TOWN) {
        bool shop = mode == SPOOL_PAGE || mode == SPOOL_CONFIRM || mode == SPOOL_RECEIPT;
        if (mode == STAGE_ENCORE || mode == STAGE_RILL) {
            gaze((V){-5.31f, 2.764f, -15.67f}, (V){-5.12f, .582f, -11.15f});
            osierScene(g);
            return true;
        }
        if (shop)
            gaze((V){-8.538f, 1.681f, -14.81f}, (V){-9.604f, 1.119f, -11.203f});
        else
            gaze((V){-5.22f, 1.924f, -13.55f}, (V){-4.98f, 1.166f, -11.292f});
        osierScene(g);
        return true;
    }
    if (mode == STAGE_FIGHT || mode == STAGE_STOP || mode == STAGE_REST) {
        gaze((V){0, 11.761f, -8.156f}, (V){0, .124f, .745f});
        stageMarks(g);
        lights(g);
        return true;
    }
    // Leave the singer and the slip of paper in the visible upper
    // part of the theatre above the touch choices.
    if (TOUCH_UI && mode == STAGE_RULES)
        gaze((V){-.671f, 2.053f, -3.431f}, (V){.247f, .31f, 6.84f});
    else if (TOUCH_UI && mode == STAGE_CHAIR)
        gaze((V){-2.1f, 2.5f, 4.86f}, (V){0, -1.08f, 9.18f});
    else if (mode == STAGE_BILL)
        gaze((V){-3.55f, 1.895f, -8.89f}, (V){-3.063f, 1.217f, -5.592f});
    else if (mode == STAGE_BOW && (g->p.curtain & TOOK_SEAT))
        gaze((V){-1.82f, 1.752f, 5.734f}, (V){0, .732f, 8.915f});
    else if (mode == STAGE_CHAIR || mode == STAGE_BOW)
        gaze((V){-1.57f, 1.761f, 6.49f}, (V){0, .517f, 9.271f});
    else
        gaze((V){-.671f, 2.053f, -3.431f}, (V){.247f, 2.214f, 6.84f});
    greenHall(g);
    return true;
}
