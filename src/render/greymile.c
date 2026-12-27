#include "greywood.h"

// Silver bark in the lee. Every tree on the open side has lost its top
// and every living branch points down the mile.
static void ashBirch(float x, float z, float size, int i) {
    bool lost = x > 0 && i % 3;
    float high = size * (lost ? .43f : 1);
    V foot = {x, -.36f, z}, fork = {x + .26f, high * .62f, z - .38f};
    V tip = {x + .1f, high, z - 1.68f};
    linkBeam(foot, fork, .37f, .22f, 6, SILVER_BARK);
    linkBeam(fork, tip, .228f, .09f, 5, CHALK_ASH);
    for (int j = 0; j < 5; j++) {
        V mark = between3(foot, fork, .17f + j * .183f);
        float w = .367f - .028f * j;
        linkBeam(mark, add(mark, (V){0, 1, -.08f}, .066f + j * .012f), w, w - .003f, 6,
                 j == 1 ? GREY_PATH : PEAT);
    }
    for (int j = 0; j < 3; j++) {
        float h = (i + j * 7) % 5 * .2f;
        int s = j % 2 ? 1 : -1;
        V cut = between3(fork, tip, .22f * j);
        V elbow = add(cut, (V){s * .84f, .5f + h * .35f, -.51f}, lost ? .48f : 1.1f);
        V end = add(elbow, (V){s * .72f, .84f - h * .36f, -1.346f}, lost ? .36f : 1.3f);
        linkBeam(cut, elbow, .154f, .11f, 5, SILVER_BARK);
        linkBeam(elbow, end, .109f, .041f, 4, CHALK_ASH);
        if (!lost) {
            linkBeam(end, add(end, (V){.19f * s, .426f, -2.171f}, 1), .876f, .141f, 5,
                     j == 1  ? 0x417279
                     : i % 2 ? 0x244457
                             : 0x395966);
            linkBeam(add(end, (V){0, .64f, -.19f}, 1), add(end, (V){.19f * s, .74f, -2.212f}, 1),
                     .324f, .038f, 5, 0xb6c1c9);
        }
    }
}

static void knotGate(float x, float z, int direction) {
    Face f = {x, z, 0, direction};
    slab(&f, 0, -.048f, -.157f, 1.36f, 2.688f, .227f, REED_GREEN);
    lancet(&f, 0, 0, .094f, 1.04f, 1.761f, false, PEAT);
    archBand(&f, 0, 1.761f, .17f, 1.07f, .18f, false, SILVER_BARK);
    for (int s = -1; s <= 1; s += 2) {
        taper(x + s * 1.191f, 0, z + .208f * direction, .21f, .156f, 3.375f, 6, SILVER_BARK);
        for (int i = 0; i < 4; i++)
            taper(x + s * 1.191f, .18f + i * .923f, z + .208f * direction, .23f - i * .016f,
                  .23f - i * .016f, .135f, 6, i % 2 ? PEAT : WARM_COPPER);
    }
    slab(&f, 0, 2.87f, .175f, 1.65f, .221f, .194f, PEAT);
    slab(&f, 0, 3.077f, .2f, 1.765f, .104f, .243f, SILVER_BARK);
    for (int i = 0; i < 3; i++) {
        float u = (i - 1) * .31f;
        slab(&f, u, 2.574f, .268f, .109f, .524f, .173f, POST_RED);
        slab(&f, u, 2.672f, .459f, .065f, .172f, .026f, FLAX);
    }
}
void birchArch(void) {
    knotGate(-2.29f, 13.76f, -1);
}

void birchThread(const Game *g) {
    if (!greyOpen(&g->p))
        return;
    float t = g->poseTime * DT;
    for (int i = 0; i < 3; i++) {
        float x = -2.29f + (i - 1) * .31f;
        float dz = sinf(t * 3.56f + i * .8f) * .12f;
        V a = {x - .096f, 2.584f, 13.38f}, b = {x + .096f, 2.584f, 13.38f};
        quad(a, b, (V){x + .09f, 2.068f, 13.154f + dz}, (V){x - .092f, 2.173f, 13.129f + dz},
             PUNCH);
    }
}
static void screenPosts(float z, int n) {
    for (int s = -1; s <= 1; s += 2) {
        float x = -5.56f + s * 1.608f;
        taper(x, 0, z, .148f, .103f, 2.19f, 6, PEAT);
        taper(x, 1.85f, z, .13f, .144f, .248f, 6, PUNCH);
        taper(x, 2.098f, z, .145f, .039f, .301f, 6, COPPER_JAW);
        for (int i = 0; i < n; i++)
            taper(x, 1.532f - i * .267f, z, .172f, .154f, .147f, 6, CHALK_ASH);
    }
    box3(-5.56f, .332f, z, 1.635f, .173f, .132f, STEP_BARK);
    box3(-5.56f, 1.856f, z, 1.675f, .078f, .107f, STEP_BARK);
    for (int s = -1; s <= 1; s += 2)
        linkBeam((V){-5.56f + s * 1.51f, .34f, z}, (V){-5.56f + s * .95f, 1.81f, z}, .061f, .061f,
                 5, WARM_COPPER);
}

static void kettleAndCoals(void) {
    // The enamel pot in the empty shelter hangs from an iron hook.
    for (int s = -1; s <= 1; s += 2) {
        taper(7.2f + s * .685f, 0, 7.918f, .079f, .089f, 2.522f, 5, PEAT);
        linkBeam((V){7.2f + s * .64f, 2.22f, 7.92f}, (V){7.2f, 2.795f, 7.92f}, .093f, .105f, 5,
                 REED_GREEN);
    }
    box3(7.2f, 2.35f, 7.92f, .978f, .096f, .31f, SILVER_BARK);
    linkBeam((V){7.2f, 2.315f, 7.914f}, (V){7.2f, 1.05f, 7.914f}, .028f, .031f, 4, PEAT);
    for (int s = -1; s <= 1; s += 2)
        linkBeam((V){7.2f, 1.245f, 7.917f}, (V){7.2f + s * .387f, .797f, 7.917f}, .029f, .031f, 5,
                 WARM_COPPER);
    taper(7.2f, .412f, 7.92f, .335f, .454f, .193f, 9, 0x274858);
    taper(7.2f, .603f, 7.92f, .452f, .364f, .264f, 9, REED_GREEN);
    taper(7.2f, .869f, 7.92f, .404f, .196f, .107f, 9, WARM_COPPER);
    linkBeam((V){6.911f, .62f, 7.92f}, (V){6.512f, .981f, 7.92f}, .132f, .095f, 6, REED_GREEN);
    taper(-8.58f, 0, -4.85f, .588f, .332f, .544f, 8, PEAT);
    taper(-8.58f, .54f, -4.85f, .333f, .637f, .372f, 8, DARK_FLUE);
    taper(-8.58f, .886f, -4.85f, .661f, .651f, .119f, 8, WARM_COPPER);
    taper(-8.58f, 1.004f, -4.85f, .564f, .425f, .067f, 8, PEAT);
}
static void guardRail(void) {
    box3(6.3f, -.14f, -4.7f, 4.36f, .209f, 3.45f, 0x543840);
    for (int s = -1; s <= 1; s += 2) {
        float z = -4.7f + s * 3.495f, x = 6.3f + s * 4.365f;
        box3(6.3f, .135f, z, 4.404f, .122f, .089f, SILVER_BARK);
        box3(x, .13f, -4.7f, .097f, .130f, 3.47f, SILVER_BARK);
        for (int i = -3; i <= 3; i++) {
            box3(6.3f + i * 1.31f, .195f, z, .108f, .143f, .1f, REED_GREEN);
            box3(x, .19f, -4.7f + i * 1.05f, .112f, .151f, .104f, REED_GREEN);
        }
        box3(4.75f + s * 1.83f, .725f, -8.71f, .115f, .729f, .159f, PEAT);
        taper(4.75f + s * 1.83f, 1.364f, -8.71f, .179f, .055f, .4f, 5, POST_RED);
    }
    box3(4.75f, .92f, -8.71f, 1.842f, .124f, .063f, POST_RED);
    for (int i = -4; i <= 4; i++)
        box3(4.75f + i * .435f, .92f, -8.71f, .094f, .126f, .067f, CHALK_ASH);
    // A pan of live coals fixed to the centre planks.
    for (int s = -1; s <= 1; s += 2)
        box3(6.3f + s * .685f, .073f, -4.7f, .044f, .015f, .686f, WARM_COPPER);
}

void greyRoad(void) {
    box3(0, -.952f, 0, 19, .931f, 24, GREY_PATH);
    for (int j = -13; j <= 13; j++) {
        float z = 1.6f * j;
        box3(-1.14f, -.133f, z, 2.83f, .14f, .779f, j % 3 ? 0xad9592 : 0xb6a39d);
        box3(-3.433f, -.054f, z, .047f, .072f, .781f, CHALK_ASH);
        if (!(j % 2))
            box3(-3.44f, .022f, z, .109f, .025f, .193f, REED_GREEN);
    }
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 10; i++) {
            float z = i * 4.58f - 20.42f, h = 6.83f + i * 7 % 6;
            // The ridge steps back at the post yard. Leave both running
            // lanes clear from the high view, including their end rails.
            float gap = side > 0 && i >= 2 && i <= 5 ? 3.15f : 0;
            V a = {15.6f * side + gap, -1.48f, z}, b = {side * 18.94f + gap, h, z + .8f};
            V seam = between3(a, b, .62f);
            linkBeam(a, seam, 6.1f, 2.848f, 6, i % 2 ? 0x4e4057 : 0x695466);
            linkBeam(seam, b, 2.86f, .23f, 6, i % 2 ? 0xbaabb2 : SILVER_BARK);
            ashBirch((11.67f + (i % 3) * .36f) * side + gap * .48f, z - .42f, 6.4f + (i * 3 % 7) * .75f, i);
        }
        for (int i = -2; i <= 2; i++) {
            V a = {i * 5.24f, -.8f, 24.97f * side},
              b = {i * 4.93f, 6.37f + (i * i * 2 % 5), 26.871f * side};
            linkBeam(a, b, 4.44f, .351f, 6, 0x66536a);
            ashBirch(i * 5.08f + .97f, 23.1f * side, 8.61f, 3 + i);
        }
        box3(side * 11.46f, .31f, 0, .449f, .582f, 21.25f, NEEDLE_BLUE);
        box3(side * 11.46f, .982f, 0, .472f, .097f, 21.38f, SILVER_BARK);
        box3(0, .354f, side * 21.43f, 11.53f, .794f, .421f, PEAT);
    }
    // Suspended red tabs leave the full walking width clear.
    for (int j = -3; j <= 3; j++) {
        float z = j * 4.07f;
        linkBeam((V){-11.49f, 2.15f, z}, (V){-3.53f, 2.856f, z}, .036f, .029f, 4, FLAX);
        // Keep the yard open overhead. Each low cord ends on a rail post.
        if (j >= -2 && j <= 0) {
            V pin = {1.894f, 2.973f, z};
            linkBeam((V){1.894f, 0, z}, pin, .092f, .065f, 6, PEAT);
            linkBeam((V){-3.53f, 2.856f, z}, pin, .027f, .035f, 4, PEAT);
        } else
            linkBeam((V){-3.53f, 2.856f, z}, (V){11.38f, 3.53f, z}, .027f, .035f, 4, PEAT);
    }
    knotGate(0, -20.918f, 1);
    knotGate(-2.2f, 20.934f, -1);
    screenPosts(-10.16f, 1);
    screenPosts(5.84f, 2);
    kettleAndCoals();
    guardRail();
}
