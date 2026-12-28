#include "ashcroft.h"

// Both faces of the pass are built of the same white firebrick. The
// strip of snow on the sill is grey on the side nearest the baker.
static void ashArch(float z, float x, int inward, Color trim) {
    Face f = {x, z, 0, inward};
    slab(&f, 0, -.04f, -.052f, 1.216f, 2.57f, .198f, 0xab897a);
    lancet(&f, 0, 0, .164f, .866f, 1.856f, false, DARK_FLUE);
    archBand(&f, 0, 1.856f, .22f, .874f, .27f, false, CHALK_ASH);
    for (int side = -1; side <= 1; side += 2) {
        for (int j = 0; j < 4; j++)
            slab(&f, side * 1.036f, .476f * j, .096f, .175f, .453f, .208f,
                 j % 2 ? 0xd1beb1 : CHALK_ASH);
        slab(&f, side * 1.035f, 1.726f, .107f, .24f, .168f, .237f, trim);
        slab(&f, side * .903f, .074f, .188f, .035f, 1.661f, .039f, WARM_COPPER);
    }
    slab(&f, 0, .005f, .285f, 1.238f, .11f, .265f, 0xb6a79e);
    slab(&f, 0, 2.654f, .108f, .188f, .352f, .236f, trim);
    slab(&f, 0, 2.707f, .358f, .059f, .205f, .039f, PALE_CINDER);
}

void whiteArch(void) {
    ashArch(-17.74f, -9.18f, 1, BANK_TEAL);
}

static void ashSpine(bool cut) {
    box3(0, -1.05f, 0, 17, 1.035f, 19, cut ? 0x8a7170 : 0xa68a80);
    // Ripples in the ash. Steep dark scree, then a second white crest.
    for (int i = 0; i < 29; i++) {
        float a = 2 * PI * i / 29.f, x = sinf(a), z = cosf(a), r = 21 + (i * 41 % 7);
        float h = 5.9f + 1.3f * (i * 17 % 6) + (cut ? 2.6f : 0);
        V base = {x * r, -2, z * r}, peak = {x * r + 1, h, z * r - 1.3f};
        V line = between3(base, peak, .674f);
        linkBeam(base, line, 8.7f, 3.18f, 6, i % 2 ? 0x796377 : 0x65546d);
        linkBeam(line, peak, 3.193f, .457f, 6, i % 2 ? 0xc8b6ba : 0xe1cbbf);
    }
    for (int j = -9; j <= 9; j++) {
        float z = j * 1.571f;
        int r = (j + 9) * 47 % 7;
        box3(.129f * (r - 3), -.093f, z, 1.55f + .092f * r, .098f, .764f,
             j % 2 ? 0xb5a29b : 0xbda498);
        for (int side = -1; side <= 1; side += 2) {
            float x = side * (2.26f + .04f * r);
            box3(x, -.094f, z, .15f, .109f, .772f, CUT_STONE);
            box3(x, .018f, z, .052f, .029f, .776f, WARM_COPPER);
            if (j % 2)
                box3(x, .021f, z, .104f, .047f, .071f, SOOT_BRICK);
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        box3(0, -.3f, side * 14.49f, 12, 1.318f, .47f, CUT_STONE);
        box3(0, 1.023f, side * 14.53f, 12.3f, .241f, .54f, CHALK_ASH);
        if (cut) {
            box3(12.48f, -.109f, 0, .475f, .996f, 14, SOOT_BRICK);
            box3(12.45f, .895f, 0, .45f, .2f, 14, CHALK_ASH);
            break;
        }
    }
    ashArch(-13.86f, 0, 1, BANK_TEAL);
    if (!cut)
        ashArch(13.85f, 0, -1, RUSK);
}
static Face houseFace(int side, int bay) {
    return (Face){side * 8.02f, bay * 5.6f, -side, 0};
}
static V stackTop(int side, int bay) {
    return (V){side * 8.411f, 6.28f + .37f * ((bay + 6 + side) % 3), bay * 5.6f + 1.152f};
}
static void hearth(int side, int bay) {
    Face f = houseFace(side, bay);
    float y = 3.27f + .37f * ((bay + 6 + side) % 3);
    Color brick = bay == 0 ? SOOT_BRICK : bay * side == 1 ? 0xb86749 : 0x915155;
    slab(&f, 0, -.07f, -2.136f, 2.797f, y + .079f, 2.136f, brick);
    gable(&f, 0, y, 2.58f, 1.63f, 4.19f, 0xd4ac92, BANK_BLUE, DARK_FLUE);
    for (int j = -1; j <= 1; j += 2) {
        plate(&f, j * 2.488f, 0, .148f, .14f, y + .19f, 0x6b4242);
        plate(&f, j * 1.281f, 1.042f, .156f, .602f, .173f, 0xedb570);
        lancet(&f, j * 1.281f, 1.21f, .074f, .537f, 1.017f, true, DARK_FLUE);
        plate(&f, j * 1.281f, 2.838f, .112f, .128f, .118f, 0xdc8960);
    }
    plate(&f, 0, y - .204f, .147f, 2.626f, .237f, DARK_FLUE);
    lancet(&f, 0, y + .079f, .119f, .322f, .247f, false, BANK_TEAL);
    if (bay==0 && side>0) {
        lancet(&f,0,.001f,.156f,.693f,1.73f,false,0x285788);
        archBand(&f,0,1.73f,.179f,.721f,.073f,false,CHALK_ASH);
        for (int j=-1;j<=1;j+=2)
            slab(&f,.71f*j,0,.157f,.053f,1.768f,.048f,CHALK_ASH);
        sunCrest(&f,0,1.715f,.208f,.241f,0xacedef);
        ball(upon(&f,.461f,1.034f,.214f),.074f,WARM_COPPER);
    } else
        plate(&f, 0, 0, .071f, .091f, y - .21f, WARM_COPPER);
    V tip = stackTop(side, bay), base = {side * 9.77f, y + .03f, f.z + .641f};
    V joint = between3(base, tip, .431f);
    joint.x = base.x;
    limb(base, joint, .433f, .366f, 5, SOOT_BRICK);
    linkBeam(joint, tip, .361f, .316f, 5, brick);
    V rim = between3(joint, tip, .86f);
    limb(rim, tip, .456f, .445f, 5, CHALK_ASH);
    limb(tip, between3(joint, tip, 1.026f), .278f, .28f, 5, DARK_FLUE);
}
static void lastFire(void) {
    // No gate or path up to it. A bank of narrow windows up one face
    // can be counted from all the way down the street.
    box3(0, 0, 26.15f, 4.08f, 18.3f, 3.52f, 0x231a31);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * 3.81f;
        taper(x, 0, 23.43f, 1.31f, .875f, 19.66f, 7, BLACK_GLASS);
        taper(x, 19.51f, 23.43f, 1.121f, .036f, 4.08f, 7, 0x18162a);
        taper(x, 17.69f, 23.43f, 1.109f, 1.172f, .437f, 7, WARM_COPPER);
        box3(x * 1.81f, 0, 25.9f, 3.095f, 11.4f, 2.539f, 0x302638);
        taper(x * 2.02f, 10.1f, 25.83f, 2.994f, .012f, 6.02f, 5, 0x251935);
    }
    box3(0, 17.48f, 26.1f, 4.62f, .576f, 3.904f, SOOT_BRICK);
    taper(0, 17.96f, 26.1f, 5.31f, 1.05f, 6.535f, 8, 0x1a1228);
    taper(0, 24.26f, 26.1f, 1.266f, 1.466f, .526f, 8, WARM_COPPER);
    taper(0, 24.78f, 26.1f, 1.082f, .144f, 2.791f, 8, 0x1a1629);
}
static void jobsOnTheStreet(void) {
    // A three way stove with a lark over the draught holes.
    const Face kiln = {-6.106f, 4.94f, 1, 0};
    slab(&kiln, 0, 0, -.95f, 1.254f, 1.98f, .962f, 0xa3422c);
    slab(&kiln, 0, 1.965f, -1.012f, 1.394f, .22f, 1.102f, SOOT_BRICK);
    slab(&kiln, 0, .42f, -.79f, 1.31f, .201f, 1.064f, CHALK_ASH);
    for (int i = -1; i <= 1; i++) {
        float k = .802f * i;
        plate(&kiln, k, .142f, .041f, .269f, .187f, DARK_FLUE);
        lancet(&kiln, k, .636f, .063f, .333f, .601f, false, DARK_FLUE);
        archBand(&kiln, k, 1.237f, .093f, .334f, .07f, false, WARM_COPPER);
        limb(upon(&kiln, k, 2.13f, -.574f), upon(&kiln, k, 2.88f, -1.977f), .142f, .178f, 6,
             i == 1 ? WARM_COPPER : CUT_STONE);
        if (i) {
            // Two folded brass wings and a split tail above the draughts.
            V shoulder = upon(&kiln, i * .057f, 1.806f, .157f);
            V edge = upon(&kiln, i * .246f, 1.762f, .108f);
            V tip = upon(&kiln, i * .487f, 1.967f, .096f);
            tri(shoulder, edge, tip, WARM_COPPER);
            tri(shoulder, tip, upon(&kiln, i * .237f, 1.912f, .171f), BRASSY);
            linkBeam(shoulder, upon(&kiln, i * .107f, 1.616f, .106f), .06f, .017f, 4, BRASSY);
        }
    }
    V head = upon(&kiln, .025f, 1.898f, .181f);
    limb(upon(&kiln, -.025f, 1.735f, .151f), head, .091f, .061f, 6, BRASSY);
    ball(head, .076f, ASH_FIRE);
    linkBeam(head, upon(&kiln, .196f, 1.918f, .203f), .044f, .003f, 4, PALE_CINDER);
    ball(upon(&kiln, .056f, 1.916f, .249f), .018f, DARK_FLUE);
    // A striped awning. Two old roasting forks hold it out from the wall.
    for (int i = 0; i < 9; i++) {
        float z = -.266f + i * .317f;
        Color col = i % 2 ? CHALK_ASH : 0xc04532;
        quad((V){-8.01f, 3.09f, z}, (V){-8.01f, 3.09f, z + .317f}, (V){-4.773f, 2.57f, z + .317f},
             (V){-4.773f, 2.57f, z}, col);
        tri((V){-4.773f, 2.57f, z}, (V){-4.773f, 2.57f, z + .317f}, (V){-4.742f, 2.36f, z + .159f},
            col);
    }
    for (int i = 0; i < 2; i++) {
        float z = -.264f + i * 2.845f;
        linkBeam((V){-8.025f, 1.906f, z}, (V){-4.795f, 2.548f, z}, .071f, .046f, 6, DARK_FLUE);
    }
    // The baker has wiped a half-circle clear of flour on the counter.
    legs(-4.16f, .82f, .627f, .241f, .661f, DARK_FLUE);
    box3(-4.16f, .637f, .82f, .741f, .145f, .318f, 0x9e5242);
    box3(-4.27f, .784f, .79f, .589f, .022f, .249f, CHALK_ASH);
    jar((V){-4.668f, .81f, .858f}, .136f, .221f, BANK_TEAL);
    // Simple bender. The coil lives on the end of the drum.
    box3(-7.042f, 0, -4.44f, .542f, .912f, .847f, SOOT_BRICK);
    box3(-7.03f, .912f, -4.44f, .559f, .095f, .937f, TARNISH);
    for (int i = -1; i <= 1; i++)
        taper(-6.81f, 1.005f, -4.44f + i * .412f, .123f, .075f, .281f, 7, DARK_FLUE);
    taper(-7.226f, 1, -4.49f, .266f, .271f, .217f, 9, WARM_COPPER);
    float bx = sites[ASH_WATCH].x, bz = sites[ASH_WATCH].z + .36f;
    for (int i = -1; i <= 1; i++)
        box3(bx, .432f, bz + i * .234f, 1.06f, .131f, .109f, i == 0 ? 0xcd7d4c : 0xbc6541);
    for (int i = -1; i <= 1; i += 2) {
        box3(bx + i * .843f, 0, bz, .106f, .433f, .262f, DARK_FLUE);
        box3(bx + i * .843f, .56f, bz, .059f, .022f, .37f, WARM_COPPER);
    }
    box3(bx, .149f, bz, .804f, .113f, .092f, SOOT_BRICK);
    // Queen's measure with a crown of five teeth.
    Face law = {4.74f, 5.813f, 0, -1};
    slab(&law, 0, 0, -.21f, .831f, 1.71f, .315f, BLACK_GLASS);
    plate(&law, 0, .376f, .134f, .69f, 1.216f, WARM_COPPER);
    plate(&law, 0, .426f, .147f, .627f, 1.11f, DARK_FLUE);
    for (int i = -2; i <= 2; i++) {
        float h = .272f - (i % 2 ? .16f : .002f);
        slab(&law, i * .296f, 1.709f, -.109f, .071f, h, .159f, BRASSY);
        facing(&law, .006f, .601f + .112f * (i + 2), .172f, i == 2 ? .416f : .524f, .026f,
               CHALK_ASH);
    }
    sunCrest(&law, 0, 1.309f, .179f, .151f, BRASSY);
    // The one drain is copper. Two frosted pipes loop above it.
    // The first spring crocus marks the trickle that would go to waste.
    V flower = {6.072f, .268f, -3.437f};
    taper(flower.x, 0, flower.z, .035f, .019f, flower.y, 5, 0x336b42);
    for (int i = -1; i <= 1; i++) {
        V root = {flower.x, .014f, flower.z};
        limb(root, add(root, (V){-.069f, .2f, i * .139f}, 1), .046f, .008f, 4, 0x4a9753);
        V tip = add(flower, (V){-.032f - i * .028f, .167f - .042f * i * i, i * .073f}, 1);
        limb(flower, tip, .041f, .054f, 5, i ? 0xd68bd0 : 0xecc7de);
    }
    ball(add(flower, (V){-.133f, .096f, 0}, 1), .044f, ASH_FIRE);
    for (int j = 0; j < 3; j++) {
        float z = -4.918f + .57f * j, h = 3.37f + .238f * j;
        Color c = j < 2 ? 0x9eb8c5 : WARM_COPPER;
        V knee = {7.033f, .471f, z};
        linkBeam(knee, (V){7.033f, h, z}, .217f, .157f, 7, c);
        limb((V){7.033f, h, z}, (V){8.191f, h + .375f, z}, .228f, .198f, 7, SOOT_BRICK);
        V lip = {6.516f, .424f, z};
        limb(knee, lip, .222f, .226f, 7, c);
        limb(lip, add(lip, (V){-.035f, 0, 0}, 1), .157f, .159f, 7, DARK_FLUE);
        for (int m = 0; m < 2; m++)
            taper(7.033f, .663f + 2.232f * m, z, .261f, .249f, .146f, 7, BANK_BLUE);
    }
}

static void gallery(void) {
    // Covered walk along the wall, with a glimpse of each tap from the
    // next one. The eaves stay behind the walking camera.
    box3(-10.53f, -.065f, 1.6f, 1.02f, 3.635f, 11.962f, SOOT_BRICK);
    for (int i = -3; i <= 3; i++) {
        float z = i * 3.37f + 1.431f;
        box3(-9.423f, 0, z, .108f, 3.97f, .201f, DARK_FLUE);
        linkBeam((V){-9.461f, 2.65f, z}, (V){-7.683f, 3.584f, z}, .16f, .093f, 5, RUSK);
    }
    quad((V){-9.636f, 3.956f, -9.55f}, (V){-7.347f, 3.565f, -9.55f}, (V){-7.347f, 3.565f, 12.34f},
         (V){-9.636f, 3.956f, 12.34f}, BANK_BLUE);
    box3(-7.35f, 3.462f, 1.39f, .12f, .176f, 10.94f, RUSK);
    for (int i = 0; i < 2; i++) {
        float x = -9.094f + i * .246f, h = 2.329f + .432f * i;
        limb((V){x, h, -10.12f}, (V){x, h, 9.18f}, .143f, .131f, 6, i ? TARNISH : WARM_COPPER);
        limb((V){x, h, 9.18f}, (V){-6.07f, h, 9.18f}, .148f, .131f, 6, WARM_COPPER);
        limb((V){-6.07f + .546f * (i - .5f), h, 9.18f},
             (V){-6.07f + .546f * (i - .5f), 1.65f, 9.18f}, .143f, .131f, 6, WARM_COPPER);
    }
    for (int i = 0; i < 3; i++) {
        const Site *s = &sites[WEST_TAP + i];
        Face f = i < 2 ? (Face){s->x - .083f, s->z, 1, 0} : (Face){s->x, s->z + .092f, 0, -1};
        slab(&f, 0, 0, -.605f, .688f, 1.615f, .614f, i == 2 ? SOOT_BRICK : BANK_TEAL);
        slab(&f, 0, 1.606f, -.62f, .749f, .114f, .683f, i == 2 ? TARNISH : WARM_COPPER);
        for (int j = 0; j <= i; j++)
            plate(&f, .19f * (j - .5f * i), 1.4f, .054f, .041f, .158f, PALE_CINDER);
        for (int j = -1; j <= 1; j += 2)
            plate(&f, j * .553f, 0, .04f, .052f, 1.61f, 0x152138);
    }
    // Waxed canvas behind the post runner. The white slash runs all the
    // way down the banked track from the awning to the dog's chain.
    Face awning = {-.37f, -6.44f, 0, -1};
    for (int side = -1; side <= 1; side += 2) {
        V a = upon(&awning, side * .342f, 2.041f, .439f), b = upon(&awning, 0, 2.27f, .45f);
        quad(a, b, add(b, (V){0, 0, .99f}, 1), add(a, (V){0, 0, .99f}, 1),
             side > 0 ? RUSK : 0x92333b);
        slab(&awning, side * .3f, 0, -.193f, .05f, 2.121f, .054f, DARK_FLUE);
    }
    // The mail carts have worn two wheel tracks through the clinker.
    // Keep the contrast low. A fork in the snow always belongs to the dog.
    box3(4.45f, -.126f, 2.84f, 6.723f, .217f, 4.967f, 0x56393f);
    for (int row = 0; row < 9; ++row) {
        float z = 2.84f + (row - 4) * 1.023f;
        for (int col = 0; col < 9; ++col) {
            float x = 4.45f + (col - 4) * 1.407f;
            int weather = (row * 23 + col * 17) % 7;
            Color clay = mixed(0x704747, 0x855450, weather * .109f);
            quad((V){x - .694f, .092f, z - .499f}, (V){x - .694f, .092f, z + .499f},
                 (V){x + .694f, .092f, z + .499f}, (V){x + .694f, .092f, z - .499f}, clay);
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        float verge = 4.45f + side * 6.616f;
        for (int i = -3; i <= 3; i++) {
            float z = 2.84f + i * 1.478f;
            box3(verge, .553f, z, .143f, .097f, .719f, CHALK_ASH);
            box3(verge, .051f, z, .221f, .873f, .127f, DARK_FLUE);
            box3(verge, .804f, z, .257f, .099f, .162f, WARM_COPPER);
        }
        for (int j = 0; j < 19; ++j) {
            float x = 4.45f + side * 1.11f + .247f * sinf(j * .263f), z = -1.498f + j * .482f;
            box3(x, .095f, z, .077f, .004f, .239f, 0x694446);
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        box3(4.45f, .097f, 2.84f + side * 4.69f, 6.44f, .016f, .071f, CHALK_ASH);
        box3(4.45f + side * 6.417f, .096f, 2.84f, .067f, .023f, 4.584f, CHALK_ASH);
        box3(4.45f + side * 6.616f, .03f, 2.84f, .11f, .541f, 4.975f, BANK_BLUE);
        box3(4.45f + side * 1.941f, 0, -2.437f, .135f, 1.043f, .237f, DARK_FLUE);
        box3(4.45f + side * 1.941f, .95f, -2.437f, .146f, .284f, .25f, RUSK);
    }
    box3(4.45f, .631f, -2.443f, 1.946f, .208f, .103f, 0xc94236);
    for (int i = -4; i <= 4; i++)
        linkBeam((V){4.37f + .409f * i, .646f, -2.561f}, (V){4.549f + .409f * i, .809f, -2.561f},
                 .039f, .039f, 4, CHALK_ASH);
    box3(4.45f, 0, 7.721f, 6.716f, .634f, .147f, BANK_BLUE);
}
void ashRoom(int area) {
    ashSpine(area == CINDER_CUT);
    if (area == CINDER_CUT) {
        gallery();
        birchArch();
        return;
    }
    lastFire();
    for (int side = -1; side <= 1; side += 2)
        for (int bay = -2; bay <= 2; bay++)
            hearth(side, bay);
    jobsOnTheStreet();
}

// At the bell the smoke comes back DOWN. Integrate the speed over a
// half-turn rather than reversing a looping animation in a single frame.
static void backdraught(V tip, int i, const Save *p, float cold, bool spared) {
    float tc = p->clock * DT;
    float night = fmaxf(0, tc - (ASH_BELL - DAWN_STOVE) * MINUTE_TICKS * DT);
    float turn = fminf(2, night);
    float w = tc - (spared ? 0 : .5f * turn * turn + 2 * fmaxf(0, night - 2));
    // A continuous trail and a travelling fold, with glowing flecks on
    // the near edge. Both follow the same speed through the reversal.
    float phase = fmodf(w * .308f + 7 + .087f * i, 1);
    Color soot = mixed(0xd5bdba, 0x43384e, cold);
    V prev = tip;
    float width = .126f;
    for (int j = 1; j <= 10; ++j) {
        float u = j * .1f;
        float drift = u * (1.39f - .39f * u), tail = sinf(PI * u);
        float curl = sinf(2 * PI * (1.76f * u - phase));
        float swell = .5f + .5f * cosf(2 * PI * (2 * u - 2 * phase));
        float r = .011f + (.134f + .249f * tail * (.27f + .87f * swell)) * (1 - u * u);
        V now = {tip.x * (1 - .334f * drift) + .164f * tail * curl,
                 tip.y + u * 3.535f + .069f * tail * curl,
                 tip.z + u * 2.481f + .142f * tail * sinf(2 * PI * u + i)};
        linkBeam(prev, now, width, r, 5, mixed(soot, 0xc7a0a1, .21f * swell));
        prev = now;
        width = r;
    }
    for (int j = 0; j < 2; j++) {
        float u = fmodf(phase + j * .5f, 1), size = .089f * sinf(PI * u);
        if (size < .018f)
            continue;
        V mote = {tip.x * (1 - .334f * u * (1.39f - .39f * u)), tip.y + 3.535f * u + .209f * j,
                  tip.z + 2.481f * u - .409f};
        taper(mote.x, mote.y - size, mote.z, size, .001f, 2.14f * size, 4, j ? ASH_FIRE : 0xff9254);
    }
}

void ashWindows(const Game *g) {
    const Save *p = &g->p;
    bool bread = p->ashbank & BREAD_RISEN;
    float pull = ashDraw(p), t = p->clock * DT;
    for (int side = -1; side <= 1; side += 2)
        for (int i = -2; i <= 2; i++) {
            Face f = houseFace(side, i);
            bool spared = (p->palace & FAMILY_FIRE) || (bread && side == -1 && i == 1);
            float fall = spared ? 0 : clamp(6 * pull - .546f * (i + 2) - .146f * (side + 1), 0, 1);
            if (pull == 0)
                fall = 0;
            Color light = mixed(0xffb74e, 0x454058, fall);
            for (int j = -1; j <= 1; j += 2) {
                float k = j * 1.281f;
                lancet(&f, k, 1.285f, .087f, .429f, .856f, true, light);
                facing(&f, k, 1.272f, .103f, .052f, 1.235f, DARK_FLUE);
                facing(&f, k, 1.812f, .114f, .438f, .064f, DARK_FLUE);
            }
            backdraught(stackTop(side, i), i + 4, p, fall, spared);
        }

    Face face = {0, 22.63f, 0, -1};
    for (int i = 0; i < 10; i++) {
        float lit = p->palace & WATCHED_FIRE ? (float)(i < 2) :
                    clamp((pull - .27f) * 14.25f - i, 0, 1);
        Color col = mixed(0x49263a, ASH_FIRE, lit);
        float u = i % 2 ? -.941f : .941f, y = 7.612f + (i / 2) * 1.995f;
        lancet(&face, u, y, .083f, .467f, 1.163f, true, col);
        facing(&face, u, y + .014f, .105f, .082f, 1.339f, BLACK_GLASS);
    }
    // A band of light travels down the little drain long after dusk.
    // It never reaches the tunnel in the steep roof above the oven.
    for (int j = 0; j < 4; j++) {
        float k = fmodf(t * .643f + .25f * j, 1);
        float r = .082f * sinf(PI * k);
        if (r > .006f)
            taper(6.31f - .64f * k, .387f + .921f * k, -3.79f + .067f * sinf(t + j), r, .61f * r,
                  2 * r, 6, LINEN);
    }
    if (bread) {
        const Face kiln = {-6.106f, 4.94f, 1, 0};
        for (int i = -1; i <= 1; i++)
            lancet(&kiln, .802f * i, .69f, .103f, .266f, .481f, false,
                   i == 1 ? 0xffb334 : 0x9d3d29);
        box3(-5.908f, .628f, 4.94f, .177f, .012f, .532f, 0xffe7bf);
        for (int i = -1; i <= 1; i += 2) {
            float z = 4.94f + .182f * i;
            taper(-5.853f, .64f, z, .073f, .07f, .008f, 8, 0x91573f);
            for (int j = -2; j < 2; j++) {
                float finger = z + j * i * .039f;
                float x = -5.977f + .012f * (j + 1) * j;
                box3(x, .64f, finger, .066f, .008f, .012f, 0x92543d);
            }
            box3(-5.89f, .64f, z - i * .086f, .044f, .008f, .018f, 0x92543d);
        }
        for (int i = 0; i < 3; i++)
            taper(-4.474f + i * .278f, .807f, .708f, .132f, .067f, .131f, 8, 0xe89c46);
    }
}
