#include "tin.h"

static void dot(const Frame *f, float x, float y, float z, float w, float h, float d, Color c) {
    bead(f, (V){x, y, z}, (V){w, h, d}, 7, c);
}

void knotOnHisSeat(V at, float scale, float t, bool wave) {
    // A thimble, upside down. There are eight feet under the front two claws.
    Frame f = stood(at, 0, scale);
    rod(&f, (V){0}, (V){0, .425f, 0}, .5, .423, 14, 0x8796ad);
    rod(&f, (V){0, .02, 0}, (V){0, .098, 0}, .54, .54, 14, HONEY);
    rod(&f, (V){0, .373, 0}, (V){0, .43, 0}, .469, .458, 14, 0xe9e3d4);
    for (int i = -3; i <= 3; i++) {
        float a = i * .4f;
        dot(&f, .465f * sinf(a), .238f, -.465f * cosf(a), .051, .062, .053, 0x374467);
    }
    float beat = sinf(t * 3.4f);
    Frame crab = joint(&f, (V){0, .697f + .023f * beat, 0}, .12f * sinf(t * 2.2f), 0, .033f * beat);
    dot(&crab, 0, 0, 0, .55, .354, .387, 0xff6241);
    dot(&crab, 0, -.118, -.122, .45, .234, .304, 0xffad5d);
    for (int side = -1; side <= 1; side += 2) {
        for (int j = 0; j < 4; j++) {
            V foot = {side * (.43f + .04f * sinf(j)), .42f, (j - 1.5f) * .191f};
            V knee = {side * (.635f - .024f * j), .555f + .02f * sinf(j + t * 4), foot.z};
            limb(to(&crab, (V){.36f * side, -.093f, foot.z * .66f}), to(&f, knee), .064f * scale,
                 .051f * scale, 5, PIPING);
            rod(&f, knee, foot, .052, .027, 5, 0xff782f);
        }
        bool up = wave && side > 0;
        Frame arm =
            joint(&crab, (V){side * .431f, -.027, -.139}, 0, 0,
                  side * (up ? 1 + .27f * sinf(14 * t) : .12f + .072f * sinf(3 * t + side)));
        rod(&arm, (V){0}, (V){.279f * side, .073, -.1}, .06, .09, 6, JAM);
        dot(&arm, .349f * side, .145, -.168, .223, .182, .189, PIPING);
        for (int j = -1; j <= 1; j += 2)
            rod(&arm, (V){.349f * side + .125f * j, .17, -.17},
                (V){.349f * side + .159f * j, .42f + .034f * j, -.19}, .113, .029, 6, 0xff6634);
        rod(&crab, (V){.19f * side, .21, -.13}, (V){.234f * side, .433, -.19}, .077, .091, 6,
            PIPING);
        dot(&crab, .237f * side, .44, -.193, .157, .17, .158, COTTON);
        float x = .219f * side + .027f * sinf(t * 1.9f);
        dot(&crab, x, .449, -.318, .097, .107, .074, BUTTON);
        dot(&crab, x - .027f, .5, -.381, .029, .036, .025, 0xfffaf0);
    }
    for (int i = -1; i <= 1; i += 2)
        rod(&crab, (V){0, -.062, -.429}, (V){.125f * i, .017, -.403}, .026, .021, 5, BELT);
    // Nettle gave him her pin cushion for a hat.
    dot(&crab, 0, .345, .056, .233, .094, .24, ENAMEL);
    dot(&crab, 0, .447, .054, .066, .06, .064, HONEY);
}

void sockToy(V at, float scale, float t, float tilt) {
    Frame foot = stood(at, .265f * sinf(t), scale);
    Frame f = joint(&foot, (V){0}, 0, 0, tilt);
    // One of a pair of fish socks. A brass peg still clipped to its cuff.
    dot(&f, .084, .143, 0, .431, .192, .19, PIPING);
    dot(&f, .413, .143, -.007, .187, .159, .174, HONEY);
    dot(&f, -.25, .128, .01, .196, .165, .182, COTTON);
    rod(&f, (V){-.239, .154, 0}, (V){-.233, .697, 0}, .195, .194, 9, PIPING);
    for (int j = 0; j < 2; j++) {
        float h = .317f + .195f * j;
        rod(&f, (V){-.237, h, 0}, (V){-.237f, h + .083f, 0}, .203, .203, 9, COTTON);
    }
    rod(&f, (V){-.234, .638, 0}, (V){-.234, .781, 0}, .211, .236, 10, ENAMEL);
    rod(&f, (V){-.22, .714, -.21}, (V){-.284, .93, -.145}, .045, .066, 5, HONEY);
    dot(&f, .223, .175, -.167, .085, .095, .055, COTTON);
    dot(&f, .25, .183, -.206, .047, .05, .04, BUTTON);
    for (int i = -1; i <= 1; i += 2)
        rod(&f, (V){-.358, .185, .021}, (V){-.617, .202f + i * .17f, .044f * sinf(t * 8)}, .045,
            .111, 5, ENAMEL);
}

void plateToy(V at, int plate, float scale, float t, float tilt) {
    Frame root = stood(at, 0, scale);
    Frame f = joint(&root, (V){0}, 0, 0, tilt);
    rod(&f, (V){0}, (V){0, .08, 0}, .31, .43, 11, COTTON);
    rod(&f, (V){0, .068, 0}, (V){0, .11, 0}, .44, .448, 11, ENAMEL);
    if (plate == 0) {
        dot(&f, 0, .393, 0, .335, .323, .304, ENAMEL);
        rod(&f, (V){0, .626, 0}, (V){0, .724, 0}, .25, .121, 9, HONEY);
        dot(&f, 0, .752, 0, .072, .064, .071, JAM);
        rod(&f, (V){-.199, .324, 0}, (V){-.45, .661, 0}, .117, .089, 7, ENAMEL);
        rod(&f, (V){-.432, .637, 0}, (V){-.465, .69, 0}, .091, .108, 7, HONEY);
        V end = {.256, .561, 0};
        for (int j = 1; j <= 6; j++) {
            float a = j * PI / 6;
            V next = {.256f + .214f * sinf(a), .421f + .14f * cosf(a), 0};
            rod(&f, end, next, .049, .049, 5, HONEY);
            end = next;
        }
        dot(&f, 0, .378, -.303, .112, .112, .038, COTTON);
    } else if (plate == 1) {
        // A rather indignant passenger.
        for (int j = -1; j <= 1; j += 2)
            dot(&f, -.077, .133, .115f * j, .164, .063, .085, 0xff8c2a);
        dot(&f, .022, .345, 0, .366, .236, .247, 0xfff4d8);
        dot(&f, .139, .36, -.161, .203, .157, .114, 0xf2c89c);
        rod(&f, (V){.24, .342, 0}, (V){.447, .565, 0}, .12, .024, 6, COTTON);
        float dip = .067f * sinf(t * 3.1f);
        Frame head = joint(&f, (V){-.2, .372, -.026}, .1, .04, dip);
        rod(&head, (V){0}, (V){.035, .406, 0}, .111, .098, 8, COTTON);
        dot(&head, -.012, .491, 0, .191, .169, .162, COTTON);
        dot(&head, -.202, .465, -.034, .147, .067, .095, 0xff8827);
        dot(&head, -.071, .529, -.144, .046, .052, .03, BUTTON);
        rod(&head, (V){.025, .17, .002}, (V){.021, .246, .002}, .132, .139, 8, PIPING);
        rod(&head, (V){.096, .192, -.051}, (V){.335, .178, -.152}, .058, .089, 5, PIPING);
    } else {
        dot(&f, 0, .28, 0, .348, .219, .313, 0xe38735);
        dot(&f, 0, .385, 0, .3, .153, .261, HONEY);
        for (int i = -1; i <= 1; i++)
            rod(&f, (V){.15f * i - .057f, .464f - .031f * i * i, -.171},
                (V){.15f * i + .049f, .49f - .031f * i * i, .126}, .027, .03, 5, COTTON);
        dot(&f, 0, .523, .01, .097, .067, .084, JAM);
    }
}

void slipperToys(V at, float scale, float t, float stride) {
    for (int side = -1; side <= 1; side += 2) {
        float step = stride * sinf(t * 12) * side;
        Frame root = stood(at, .23f * side, scale);
        Frame f = joint(&root, (V){.195f * side, .232f * fmaxf(0, step), step * .183f}, 0,
                        step * .211f, .08f * side);
        Color leather = side < 0 ? JAM : PIPING;
        dot(&f, 0, .058, -.063, .171, .069, .306, BELT);
        dot(&f, 0, .166, -.084, .17, .143, .273, leather);
        dot(&f, 0, .173, -.275, .174, .116, .128, HONEY);
        rod(&f, (V){0, .17, 0}, (V){0, .649, 0}, .145, .172, 8, leather);
        rod(&f, (V){0, .514, 0}, (V){0, .653, 0}, .191, .213, 8, HONEY);
        rod(&f, (V){0, .599, 0}, (V){0, .625, 0}, .207, .215, 8, COTTON);
        for (int j = -1; j <= 1; j += 2)
            rod(&f, (V){-.09f * j, .258, -.136}, (V){.09f * j, .45, -.145}, .025, .022, 5, COTTON);
    }
}
void floatToy(V at, int town, float scale, float t) {
    if (town == AT_TANGLE)
        sockToy(at, scale, t, .057f * sinf(6 * t));
    else if (town == AT_BAKERS)
        plateToy(at, 1, scale, t, 0);
    else
        slipperToys(at, scale, t, .7);
}
