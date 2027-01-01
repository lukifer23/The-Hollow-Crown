#include "glasswork.h"

// The ink is flush with its page. Keep the exact top faces of these
// strokes without building the sides and undersides of 45 small boxes.
static void inkStroke(float x, float y, float z, float w, float d, Color c) {
    quad((V){x - w, y, z - d}, (V){x + w, y, z - d}, (V){x + w, y, z + d}, (V){x - w, y, z + d},
         shade(c, 1.25f));
}

// A ledger the width of the clerk's desk. After the hearing the ink
// stays on the paper. A row of fine strokes, or a bar across the sum.
static void desk(float x, float z, float scale, bool bill) {
    float h = bill ? .852f : .711f;
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
            box3(x + i * .79f * scale, 0, z + j * .281f, .081f, h, .081f, STEP_BARK);
            box3(x + i * .79f * scale, .132f, z + j * .281f, .097f, .055f, .097f, WARM_COPPER);
        }
    box3(x, h, z, scale, .072f, .426f, OAK);
    box3(x, h + .076f, z, .842f * scale, .023f, .357f, bill ? BANK_TEAL : POST_RED);
    for (int s = -1; s <= 1; s += 2) {
        box3(x + s * .413f * scale, h + .099f, z, .395f * scale, .07f, .315f,
             s < 0 ? CHALK_ASH : STEP_CREAM);
        // Six fires on the left. Five, and the clerk's seal, on the right.
        int lines = bill && s > 0 ? 5 : 6;
        for (int i = 0; i < lines; ++i) {
            float u = x + s * .413f * scale, v = z + .211f - .079f * i;
            if (bill) {
                inkStroke(u - .274f, h + .176f, v, .021f, .021f, POST_RED);
                inkStroke(u - .055f, h + .176f, v, i % 2 ? .117f : .159f, .009f, SOOT_BRICK);
                inkStroke(u + .223f, h + .176f, v, .069f, .009f, BANK_TEAL);
            } else
                inkStroke(u, h + .176f, v, (i % 2 ? .276f : .324f) * scale, .012f, SOOT_BRICK);
        }
        if (bill && s > 0) {
            taper(x + .672f, h + .17f, z - .193f, .073f, .068f, .023f, 9, POST_RED);
            box3(x + .672f, h + .194f, z - .193f, .041f, .006f, .013f, FLAX);
        }
    }
    taper(x + .877f * scale, h + .076f, z + .145f, .089f, .07f, .158f, 7, DARK_FLUE);
    linkBeam((V){x + .88f * scale, h + .17f, z + .149f},
             (V){x + 1.08f * scale, h + .555f, z + .162f}, .015f, .035f, 5, CHALK_ASH);
}
static void yardArch(float x, float z, int sign, Color tone) {
    Face f = {x, z, 0, sign};
    slab(&f, 0, -.06f, -.223f, 2.39f, 5.52f, .28f, SOOT_BRICK);
    gable(&f, 0, 5.33f, 2.47f, 1.97f, 2.48f, 0x947586, BANK_BLUE, DARK_FLUE);
    lancet(&f, 0, .008f, .097f, 1.112f, 2.102f, true, DARK_FLUE);
    archBand(&f, 0, 2.102f, .167f, 1.125f, .225f, true, tone);
    for (int s = -1; s <= 1; s += 2) {
        for (int j = 0; j < 5; ++j)
            slab(&f, 1.23f * s, .416f * j, .12f, .116f, .4f, .193f, tone);
        lancet(&f, 1.78f * s, 1.34f, .139f, .24f, .8f, true, 0x95bccd);
        taper(x + s * 1.412f, 0, z - .37f * sign, .38f, .273f, 5.874f, 6, SOOT_BRICK);
        taper(x + s * 1.412f, 5.87f, z - .37f * sign, .42f, .015f, 2.254f, 6, BANK_BLUE);
    }
    sunCrest(&f, 0, 4.484f, .14f, .51f, tone);
    plate(&f, 0, .093f, .111f, .912f, .132f, tone);
}
static void kiln(void) {
    float x = 6.72f, z = 7.44f;
    for (int j = 0; j < 9; j++) {
        float r = 2.46f - .29f * fmaxf(0, j - 3);
        taper(x, j * .521f, z, r, r - .23f * (j > 3), .521f, 12, j & 1 ? 0x8e4846 : 0xa95546);
    }
    taper(x, 4.663f, z, 1.011f, .971f, .411f, 12, DARK_FLUE);
    taper(x, 5.071f, z, 1.019f, 1.099f, .289f, 12, CHALK_ASH);
    taper(x, 5.361f, z, .793f, .781f, .024f, 12, PEAT);
    Face f = {x, z - 2.336f, 0, -1};
    lancet(&f, 0, 0, .204f, 1.019f, 1.082f, false, DARK_FLUE);
    archBand(&f, 0, 1.082f, .245f, 1.024f, .271f, false, STEP_BARK);
    for (int i = -1; i <= 1; i += 2) {
        slab(&f, i * 1.156f, 0, .168f, .132f, 1.122f, .16f, STEP_BARK);
        for (int j = 0; j < 3; j++)
            plate(&f, i * .49f, .216f + .5f * j, .225f, .454f, .382f, SOOT_BRICK);
    }
    plate(&f, 0, .887f, .26f, 1.125f, .057f, 0xffc592);
    ball((V){x, .95f, 4.792f}, .177f, 0xfc654b);
    // Flour in the ridges must sit in front of the crown of the wax.
    for (int j = 0; j < 4; j++) {
        float r = .035f + .021f * j;
        for (int i = -3; i < 3; ++i) {
            float a = i * .67f, b = a + .67f;
            linkBeam((V){x + sinf(a) * r, .924f + cosf(a) * r * 1.1f, 4.606f},
                     (V){x + sinf(b) * r, .924f + cosf(b) * r * 1.1f, 4.606f}, .005f, .005f, 4,
                     0xffecbb);
        }
    }
}

void kilnSquare(void) {
    dryingWall();
    box3(0, -.832f, 0, 14, .816f, 15, 0x886877);
    for (int i = -10; i <= 10; ++i) {
        float z = i * 1.231f;
        box3(0, -.1f, z, 2.028f, .106f, .603f, i % 3 ? 0xb98b87 : 0xc49586);
        for (int s = -1; s <= 1; s += 2)
            box3(s * 2.171f, -.115f, z, .126f, .129f, .597f, 0xecd0aa);
    }
    for (int s = -1; s <= 1; s += 2) {
        for (int i = -2; i <= 2; i++) {
            int n = (i + 2 + (s > 0)) % 3;
            float h = 4.202f + n * .991f;
            Face f = {s * 11.24f, i * 5.236f, -s, 0};
            slab(&f, 0, -.083f, -1.86f, 2.614f, h + .084f, 1.871f, n == 1 ? 0x83404a : SOOT_BRICK);
            gable(&f, 0, h, 2.61f, 1.94f, 3.62f, n ? 0xaf6e56 : 0xcc976b, BANK_BLUE, PEAT);
            for (int j = -1; j <= 1; j++) {
                plate(&f, j * 1.57f, 1.332f, .154f, .51f, 1.561f, PEAT);
                for (int v = 0; v < 2; v++)
                    plate(&f, j * 1.57f + (v ? -.194f : .194f), 1.404f, .166f, .156f, 1.377f,
                          (i + j + n) % 3 == 0 ? 0xffc570 : 0x6e779c);
                slab(&f, j * 1.57f, 1.236f, .073f, .56f, .141f, .192f, 0xd5ac91);
            }
            V a = {s * 11.87f, h + .143f, i * 5.236f + 1.453f};
            V b = add(a, (V){-.56f * s, 2.943f, 1.32f}, 1);
            linkBeam(a, b, .525f, .367f, 6, SOOT_BRICK);
            linkBeam(b, add(b, (V){0, .324f, .041f}, 1), .479f, .414f, 6, CHALK_ASH);
        }
        for (int j = -1; j <= 1; j += 2) {
            Face f = {s * 7.12f, 13.263f * j, 0, -j};
            slab(&f, 0, -.092f, -.253f, 4.84f, 3.862f, .297f, 0x935056);
            for (int i = -2; i <= 2; i++) {
                lancet(&f, 1.849f * i, .727f, .09f, .416f, 1.298f, true, 0x5c6074);
                plate(&f, 1.849f * i, .846f, .102f, .057f, 1.306f, 0xfbc786);
            }
            gable(&f, 0, 3.746f, 4.832f, 1.42f, 2.58f, 0xb68168, BANK_BLUE, PEAT);
        }
        // Rope cut short of the post and doubled back on itself.
        taper(-5.1f + 1.21f * s, 0, -5.071f, .147f, .141f, 3.81f, 6, OAK);
        taper(-5.1f + 1.21f * s, .34f, -5.071f, .154f, .159f, .186f, 6, WARM_COPPER);
    }
    yardArch(0, 13.127f, -1, 0x9feaf0);
    yardArch(0, -13.127f, 1, 0xe3a772);
    box3(-5.1f, 3.61f, -5.072f, 1.608f, .152f, .173f, STEP_BARK);
    rainBell((V){-4.714f, 2.497f, -5.072f}, .84f, 0, true);
    // The knot and the post he slept against.
    for (int i = 0; i < 3; i++)
        taper(-3.89f, 1.022f + i * .078f, -5.071f, .192f, .193f, .056f, 9, FLAX);
    box3(-5.1f, .418f, -5.03f, 1.195f, .086f, .092f, OAK);
    for (int j = 0; j < 4; j++) {
        V a = {-5.46f + .24f * j, 2.392f, -5.666f};
        linkBeam(a, add(a, (V){.162f, .176f, .112f}, 1), .047f, .051f, 5, FLAX);
    }
    linkBeam((V){-4.834f, 2.454f, -5.666f}, (V){-3.88f, 1.057f, -5.19f}, .033f, .035f, 5, FLAX);
    desk(-6.81f, 5.42f, 1.f, true);
    desk(0, 2.93f, 1.831f, false);
    kiln();
    taper(5.5f, 0, -4.51f, .966f, .733f, .815f, 10, OAK);
    taper(5.5f, .756f, -4.51f, .87f, 1.02f, .143f, 12, BANK_TEAL);
    taper(5.5f, .899f, -4.51f, .911f, .923f, .044f, 12, STEP_CREAM);
    for (int i = 0; i < 18; i++) {
        float a = 2 * PI * i / 18;
        ball((V){5.5f + cosf(a) * .789f, .957f, -4.51f + sinf(a) * .789f}, .149f,
             i % 2 ? 0xd7823c : 0xedab4e);
    }
}
static void secretary(float t, bool looking) {
    // One paw on the spoon, one to call the meeting to order.
    float puff = .0093f * sinf(t * 3.21f), nod = .102f * sinf(t * 1.34f);
    Frame q = stood((V){5.5f, .951f, -4.557f}, PI - .117f, 1.f);
    lookedAt(q.o, 1);
    Color fur = 0x986454, cream = 0xffebc2, pink = 0xf59588;
    bead(&q, (V){0, .208f, -.018f}, (V){.226f, .211f + puff, .185f}, 9, fur);
    bead(&q, (V){0, .194f, .105f}, (V){.16f, .186f, .088f}, 8, cream);
    Frame h = joint(&q, (V){0, .433f + puff, 0}, looking ? .114f : nod, .77f * puff, nod * .411f);
    bead(&h, (V){0, 0, .057f}, (V){.24f, .216f, .197f}, 10, fur);
    bead(&h, (V){0, -.046f, .181f}, (V){.153f, .11f, .143f}, 9, cream);
    bead(&h, (V){0, -.004f, .32f}, (V){.036f, .022f, .036f}, 7, 0x51293b);
    V spoon = {.276f, .54f + .081f * sinf(t * 3.13f), .32f};
    for (int s = -1; s <= 1; s += 2) {
        V e = {s * .186f, .129f, .009f};
        bead(&h, e, (V){.142f, .151f, .066f}, 9, fur);
        e.z += .038f;
        bead(&h, e, (V){.107f, .116f, .046f}, 8, pink);
        bead(&q, (V){s * .128f, .035f, .122f}, (V){.081f, .041f, .113f}, 7, pink);
        bead(&h, (V){s * .104f, .049f, .222f}, (V){.043f, .057f, .029f}, 7, PEAT);
        bead(&h, (V){s * .104f - .012f, .068f, .246f}, (V){.012f, .014f, .009f}, 5, 0xffffea);
        for (int j = -1; j <= 1; j++)
            rod(&h, (V){s * .079f, -.034f, .286f}, (V){s * .27f, -.043f + j * .04f, .348f}, .004f,
                .0016f, 4, cream);
        V paw = s == 1 ? (V){.226f, .197f, .254f} : (V){-.276f, .279f + .052f * sinf(4 * t), .21f};
        rod(&q, (V){s * .135f, .262f, .034f}, paw, .081f, .042f, 6, fur);
        bead(&q, paw, (V){.051f, .043f, .044f}, 6, pink);
    }
    rod(&q, (V){.196f, .054f, .226f}, spoon, .016f, .022f, 5, PEAT);
    bead(&q, spoon, (V){.075f, .096f, .031f}, 8, PEAT);
    bead(&q, add(spoon, (V){0, -.023f, .025f}, 1), (V){.048f, .039f, .018f}, 6, CHALK_ASH);
    V prev = {0, .14f, -.16f};
    for (int i = 1; i <= 9; i++) {
        float a = i * .382f;
        V v = {-.32f + .34f * cosf(a), .067f + .064f * cosf(a * 2), -.16f - .408f * sinf(a)};
        rod(&q, prev, v, .026f - i * .002f, .024f - i * .002f, 5, pink);
        prev = v;
    }
}
void yardVoices(const Game *g) {
    dryingHour(g);
    float t = g->poseTime * DT;
    figure(g, (Guest){3, 2, 0, 3, 3, LAMP_CAPE}, (V){-5.1f, 0, -5.55f}, PI + .127f,
           g->page == TALK && g->dialog == SIVREN ? 0 : 3.5f, SIVREN);
    secretary(t, g->page == TALK && g->dialog == MINCE);
    if (g->p.debt & BILL_STRUCK) {
        bool list = g->p.debt & ALL_THE_NAMES;
        // One boy stayed downstairs. The other reading lets him sleep.
        if (list)
            figure(g, (Guest){3, 2, 0, 1, 3, STILL_SMALL | PATCHWORK}, (V){-4.42f, 0, -5.399f},
                   PI + .521f, 0, YARD_LANE);
        for (int s = -1; s <= 1; s += 2) {
            int n = list ? 6 : 1;
            for (int j = 0; j < n; ++j)
                box3(s * .713f, .902f, 2.718f + .079f * j, .659f, .011f, list ? .015f : .049f,
                     POST_RED);
        }
        // The change reaches the original ledger too.
        if (list) {
            for (int s = -1; s <= 1; s += 2) {
                float x = -6.81f + .413f * s;
                for (int j = 0; j < (s < 0 ? 6 : 5); ++j)
                    box3(x, 1.033f, 5.631f - j * .079f, .313f, .004f, .009f, POST_RED);
            }
            // A growing signature in the margin.
            for (int j = 0; j < 3; ++j) {
                for (int i = 0; i < 4; ++i) {
                    V a = {-6.71f + j * .158f + i * .023f, 1.036f, 5.212f};
                    V b = add(a, (V){.022f, 0, .014f * (1 + j)}, 1);
                    linkBeam(a, b, .006f, .006f, 4, BANK_TEAL);
                }
            }
        } else {
            linkBeam((V){-7.521f, 1.034f, 5.205f}, (V){-6.083f, 1.034f, 5.647f}, .014f, .014f, 4,
                     POST_RED);
            // A drawing under the total. Just a bed and a quiet bell.
            box3(-6.45f, 1.034f, 5.207f, .147f, .005f, .012f, BANK_TEAL);
            for (int s = -1; s <= 1; s += 2) {
                box3(-6.45f + s * .136f, 1.034f, 5.21f, .011f, .005f, .045f, BANK_TEAL);
                linkBeam((V){-6.45f + s * .044f, 1.034f, 5.273f}, (V){-6.45f, 1.034f, 5.34f}, .008f,
                         .008f, 4, BANK_TEAL);
            }
            box3(-6.45f, 1.034f, 5.273f, .059f, .005f, .009f, BANK_TEAL);
        }
    }
}
