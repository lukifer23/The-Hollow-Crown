#include "greywood.h"
#include <stdlib.h>

// You can follow one pair of pipes all the way from the upper gauge to
// the two landings. Three notches on the intake, one on the exhaust.
static Color tooth(int east) {
    return east ? VERDIGRIS : COPPER_JAW;
}

static void registerPipe(float x, float z, float h, int index) {
    float y = .197f;
    Color reed = index % 2 ? 0xaf6340 : 0xad8e62;
    taper(x, y, z, .197f, .205f, h, 7, reed);
    taper(x, h + y - .29f, z, .206f, .283f, .296f, 7, shade(reed, 1.18f));
    taper(x, h + y + .004f, z, .23f, .23f, .018f, 7, PEAT);
    taper(x, .285f, z, .226f, .236f, .173f, 7, PEAT);
    taper(x, .748f, z, .23f, .221f, .066f, 7, FLAX);
    box3(x, .982f, z - .191f, .098f, .074f, .035f, PEAT);
}

static void rackAt(int east) {
    int side = east ? 1 : -1;
    Color brass = tooth(east);
    Face f = {9.93f * side, 1.82f, -side, 0};
    slab(&f, 0, .003f, .003f, 1.372f, 4.82f, .113f, PEAT);
    lancet(&f, 0, .011f, .127f, .94f, 2.453f, false, NEEDLE_BLUE);
    archBand(&f, 0, 2.453f, .142f, .932f, .225f, false, brass);
    for (int s = -1; s <= 1; s += 2) {
        slab(&f, 1.148f * s, .066f, .184f, .117f, 4.448f, .12f, OAK);
        for (int j = 0; j < 9; j++)
            slab(&f, 1.114f * s, .117f + .485f * j, .325f, .128f, .129f, .108f, WARM_COPPER);
    }
    for (int j = 0; j < (east ? 1 : 3); j++)
        slab(&f, east ? 0 : (j - 1) * .447f, 3.785f, .11f, .128f, .406f, .077f, brass);
    box3(8.59f * side, .021f, 1.82f, 1.159f, .016f, 1.016f, PEAT);
    for (int j = -2; j <= 2; j++)
        box3((8.59f + j * .443f) * side, .041f, 1.82f, .201f, .019f, .976f, OAK);
    box3(7.422f * side, .044f, 1.82f, .108f, .025f, 1.038f, brass);
}

// A split bannister and the two sides of the same strip of carpet.
static void stairHead(float x, int spiral, bool down) {
    Face f = {x, 11.87f, 0, -1};
    Color c = spiral ? POST_RED : REED_GREEN;
    lancet(&f, 0, .046f, .02f, 1.258f, 2.373f, false, PEAT);
    archBand(&f, 0, 2.373f, .093f, 1.272f, .212f, false, c);
    for (int j = 0; j < 5; j++) {
        float w = down ? .09f : .198f;
        slab(&f, 0, .011f + j * w, .081f, 1.189f, w - .013f, 1.273f - .224f * j, STEP_BARK);
        slab(&f, 0, .006f + j * w, .117f, .548f, w + .001f, 1.261f - .224f * j, c);
    }
    for (int s = -1; s <= 1; s += 2) {
        slab(&f, s * 1.29f, .013f, .082f, .116f, 2.465f, .16f, FLAX);
        linkBeam(upon(&f, s * 1.11f, 1.161f, 1.47f), upon(&f, s * 1.11f, 1.877f, .24f), .074f,
                 .074f, 5, c);
        taper(x + s * 1.108f, .046f, 10.451f, .094f, .081f, 1.116f, 5, STEP_BARK);
        ball((V){x + s * 1.108f, 1.219f, 10.451f}, .137f, WARM_COPPER);
    }
}
static void handLift(float x, float z) {
    // Recess a stand in the floor so it can be stepped onto.
    box3(x, .018f, z, .926f, .017f, .919f, DARK_FLUE);
    for (int j = -2; j <= 2; j++)
        box3(x + j * .346f, .045f, z, .163f, .023f, .846f, OAK);
    for (int s = -1; s <= 1; s += 2) {
        box3(x + .906f * s, .072f, z, .075f, .073f, .859f, POST_RED);
        taper(x + .93f * s, .013f, z + .714f, .041f, .041f, 4.83f, 5, FLAX);
        taper(x + .93f * s, 1.42f, z + .714f, .12f, .089f, .26f, 6, POST_RED);
    }
}
static void telltale(void) {
    // The marks are cut right through the weight rack. One rack for
    // each side of the pump, with a narrow upright gauge in between.
    for (int i = -1; i <= 1; i++) {
        float x = 5.57f * i, z = i ? -5.30f : -5.06f;
        float r = i ? .492f : 1.014f;
        box3(x, .51f, z, r, .513f, .417f, STEP_BARK);
        box3(x, 1.048f, z, r + .072f, .062f, .477f, FLAX);
        box3(x, .644f, z - .421f, r - .061f, .246f, .021f, PEAT);
        if (i) {
            for (int j = 0; j < (i == 1 ? 1 : 3); j++)
                box3(x + (i == 1 ? 0 : (j - 1) * .228f), .642f, z - .45f, .062f, .157f, .028f,
                     tooth(i == 1));
            taper(x, 1.11f, z, .047f, .049f, .913f, 6, PEAT);
            ball((V){x, 2.024f, z}, .102f, tooth(i == 1));
        } else {
            box3(0, 1.405f, z, .915f, .295f, .108f, PEAT);
            for (int s = -1; s <= 1; s += 2)
                for (int j = 0; j < (s == 1 ? 1 : 3); j++)
                    box3(s * .53f + (s == 1 ? 0 : (j - 1) * .184f), 1.481f, z - .113f, .059f, .141f,
                         .017f, tooth(s == 1));
        }
    }
}

#if defined(__APPLE__)
// An organ builder's lamp with a bell-shaped copper reflector and a
// porcelain counterweight. Keep the lowest point above the passage.
static void bellLight(float x,float z,float top,Color pane) {
    int from=nv;
    linkBeam((V){x,4.95f,z},(V){x,top,z},.032f,.043f,6,PEAT);
    taper(x,top-.22f,z,.187f,.074f,.26f,10,WARM_COPPER);
    taper(x,top-.36f,z,.423f,.179f,.157f,12,WARM_COPPER);
    taper(x,top-.409f,z,.46f,.418f,.066f,12,FLAX);
    taper(x,top-.79f,z,.111f,.243f,.163f,10,WARM_COPPER);
    for (int j=0;j<4;++j) {
        float a=j*PI*.5f;
        linkBeam((V){x+.24f*cosf(a),top-.66f,z+.24f*sinf(a)},
                 (V){x+.33f*cosf(a),top-.39f,z+.33f*sinf(a)},.02f,.024f,4,WARM_COPPER);
    }
    appleMaterial(from,DFMetalwork);
    from=nv;
    linkBeam((V){x,top-.65f,z},(V){x,top-.396f,z},.222f,.32f,12,pane);
    appleMaterial(from,0);
    dfInteriorFixture(x,top-.737f,z,6.65f,pane,1.22f,.86f);
}
#endif
static void galleryHall(int area) {
    bool upper = area == BIRCH_LOFT;
    const Decor decor = {upper ? 0x596376 : 0x54505c, 0x643339, 0x503745,
                         upper ? 0x886957 : 0x755253};
    paneledWalls(&decor, 10, 12);
#if defined(__APPLE__)
    for (int s=-1;s<=1;s+=2)
        for (int n=-1;n<=1;n+=2)
            bellLight(s*3.84f,n*5.32f,4.38f,upper ? 0xffd390 : 0xffb768);
#endif
    for (int s = -1; s <= 1; s += 2) {
        int east = s > 0;
        rackAt(east);
        for (int j = 0; j < 5; j++) {
            registerPipe(9.33f * s, 6.46f + j * .84f, 3.935f - .466f * j, j);
            registerPipe(9.29f * s, -5.45f - j * .933f, 1.504f + .551f * j, j + 1);
        }
        for (int j = 0; j < 2; j++) {
            float z = 1.039f + j * 1.542f;
            linkBeam((V){s * 2.784f, 3.778f, z}, (V){s * 9.841f, 3.778f, z}, .159f, .158f, 7,
                     tooth(east));
            linkBeam((V){s * 3.056f, 3.779f, z}, (V){s * 3.056f, 1.03f, z}, .186f, .199f, 7,
                     WARM_COPPER);
        }
        for (int j = 0; j < 18; j++) {
            box3(s * (3.721f + j * .219f), .016f, 1.819f, .097f, .013f, .095f, tooth(east));
        }
        for (int j = -1; j <= 1; j += 2) {
            float z = .42f + j * 3.422f;
            taper(2.824f * s, 0, z, .287f, .241f, 4.733f, 7, STEP_PITCH);
            for (int k = 0; k < 4; k++)
                taper(2.824f * s, .113f + 1.31f * k, z, .324f, .328f, .23f, 7,
                      k % 2 ? WARM_COPPER : FLAX);
        }
    }
    taper(0, .002f, .42f, 3.287f, 3.18f, .336f, 12, PEAT);
    taper(0, .331f, .42f, 3.214f, 3.12f, .119f, 12, WARM_COPPER);
    stairHead(-5.6f, 0, upper);
    if (upper) {
        stairHead(3.7f, 1, true);
        telltale();
    } else {
        Face f = {0, -11.846f, 0, 1};
        doorway(&f, 0, 1.03f, 2.183f, SILVER_BARK, REED_GREEN, WARM_COPPER);
        handLift(4.94f, -8.3f);
    }
    for (int i = -4; i <= 4; i++) {
        float h = 4.16f - .61f * abs(i);
        registerPipe(.553f * i, 11.31f, h, i + 5);
    }
}

static void tuningRoom(void) {
    const Decor decor = {0x343851, 0x502d3b, 0x69354b, 0x674753};
    paneledWalls(&decor, 7, 9);
#if defined(__APPLE__)
    for (int n=-1;n<=1;n+=2)
        bellLight(0,n*4.58f,4.47f,0xffdb98);
#endif
    Face entry = {0, -8.846f, 0, 1};
    doorway(&entry, 0, 1.06f, 2.451f, WARM_COPPER, POST_RED, FLAX);
    handLift(4.96f, 2.3f);
    for (int s = -1; s <= 1; s += 2)
        for (int j = 0; j < 12; j++)
            registerPipe(s * 6.48f, -6.56f + j * 1.17f, 1.948f + 1.974f * fabsf(sinf(.437f * j)),
                         j);
    // The heart of the room is a stopped-up pipe organ. Cut the brass
    // short in one rank, exactly above the ivory keys that failed.
    box3(-.45f, .49f, .12f, 1.684f, .49f, 2.514f, PEAT);
    box3(-.45f, 1, .12f, 1.745f, .109f, 2.664f, STEP_BARK);
    for (int j = 0; j < 9; j++) {
        float x = -1.774f + .331f * j, h = 1.672f + .353f * abs(j - 4);
        for (int i = 0; i < 3; i++) {
            float z = -1.072f + i * 1.409f, height = i == 1 ? .217f : h - i * .27f;
            taper(x, 1.103f, z, .125f, .139f, height, 6, i ? WARM_COPPER : FLAX);
            taper(x, 1.09f + height, z, .163f, .177f, .101f, 6, i == 1 ? POST_RED : REED_GREEN);
        }
        box3(x, 1.142f, -2.069f, .143f, .053f, .491f, FLAX);
        if (j % 3)
            box3(x - .159f, 1.235f, -1.87f, .061f, .067f, .31f, PEAT);
    }
    taper(-2.53f, 0, 7.3f, .641f, .501f, 1.574f, 8, POST_RED);
    taper(-2.53f, 1.572f, 7.3f, .562f, .24f, .298f, 8, WARM_COPPER);
    ball((V){-2.53f, 1.87f, 7.3f}, .125f, COPPER_JAW);
    box3(-2.53f, 1.29f, 6.799f, .364f, .132f, .094f, WARM_COPPER);
    box3(-2.53f, 1.29f, 6.696f, .305f, .052f, .023f, PEAT);
}

void greyRoom(int area) {
    if (area == GREY_MILE)
        greyRoad();
    else if (area == REED_VAULT)
        tuningRoom();
    else
        galleryHall(area);
}

// Inhalation and exhalation really are half a turn apart. The clamped
// side idles open while the rest of the crank still turns.
void lung(const Game *g) {
    const Save *p = &g->p;
    bool upper = p->area == BIRCH_LOFT;
    float phase = g->grey.pressure * 2 * PI / 480.f;
    for (int s = -1; s <= 1; s += 2) {
        int east = s > 0;
        bool open = feedOpen(g, east), held = feedHeld(p->bellows, east);
        bool ridden = (p->bellows & (east ? HEART_UP : HEART_DOWN)) != 0;
        Color metal = tooth(east);
        float u = held ? 1 : (1 - s * sinf(phase)) * .5f;
        float height = .167f + .196f * u;
        float x = s * 1.375f;
        for (int i = 0; i < 8; i++) {
            float r = i % 2 ? .938f : 1.287f;
            taper(x, .443f + i * height, .42f, r, 2.225f - r, height + .004f, 9,
                  i % 2 ? FOLD : 0xb04b3f);
        }
        taper(x, .446f + 8 * height, .42f, 1.317f, 1.342f, .207f, 9, metal);
        taper(x, .625f + 8 * height, .42f, .151f, .151f, 3.97f - 8 * height, 7, WARM_COPPER);
        Face f = {9.914f * s, 1.82f, -s, 0};
        if (!open)
            for (int i = -2; i <= 2; i++)
                slab(&f, i * .322f, .054f, .328f, .065f, 2.22f, .048f, FOLD);
        slab(&f, 0, 2.768f, .235f, .392f, .282f, .084f, open ? PALE_CINDER : POST_RED);
        if (ridden)
            slab(&f, 0, 2.638f, .366f, .107f, .531f, .029f, metal);
        if (upper) {
            unsigned k =
                g->page == GREY_PAGE && g->grey.mode == GREY_WEIGHT ? g->grey.preview : p->bellows;
            for (int j = 0; j < woodWeight(k, east); j++)
                taper(s * 5.57f, 1.114f + .225f * j, -5.30f, .353f, .366f, .202f, 8, metal);
            box3(.514f * s, .434f + .434f * u, -5.502f, .185f, .08f, .05f,
                 open ? metal : SOOT_BRICK);
        }
    }
    if (upper) {
        for (int s = -1; s <= 1; s += 2) {
            bool pin = p->bellows & (s < 0 ? HEART_DOWN : HEART_UP);
            box3(3.70f + s * .421f, 1.512f, 11.50f, .184f, .293f, .104f,
                 pin ? tooth(s > 0) : NEEDLE_BLUE);
        }
        if ((p->bellows & BOTH_HEARTS) != BOTH_HEARTS)
            box3(3.70f, .934f, 10.392f, 1.07f, .095f, .087f, POST_RED);
    } else {
        box3(4.938f, 1.22f, -7.6f, .862f, .066f, .055f,
             p->bellows & SHORT_LIFT ? REED_GREEN : POST_RED);
    }
}
