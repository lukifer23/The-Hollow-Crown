#include "dungeon.h"

void waterSign(V p, float r, bool water, Color c) {
    if (!water) {
        dais(p.x, p.y, p.z, r, r * .22f, 4, c);
        dais(p.x, p.y, p.z, r * .45f, r * .45f, 4, c);
        return;
    }
    for (int j = -1; j <= 1; j++) {
        V q = {0};
        for (int i = -6; i <= 6; i++) {
            float u = i / 6.f, z = p.z + r * (.5f * j + .155f * cosf(u * PI + .35f));
            V v = {p.x + r * u, p.y, z};
            if (i > -6)
                quad(q, v, (V){v.x, v.y, v.z + .157f * r}, (V){q.x, q.y, q.z + .157f * r}, c);
            q = v;
        }
    }
}
static void crank(int station) {
    Site s = sites[station];
    float y = surface(s.area, s.x, s.z);
    Color tint = station == TIDE_ROW ? MOONLIT : SUNLIT;
    taper(s.x, y, s.z, .704f, .475f, .59f, 8, SLATE);
    taper(s.x, y + .59f, s.z, .471f, .514f, .091f, 8, COPPER);
    taper(s.x, y + .68f, s.z, .16f, .126f, .5f, 8, BRONZE);
    for (int j = 0; j < 6; j++) {
        float theta = j * PI / 3;
        V p = {s.x + .676f * sinf(theta), y + 1.128f, s.z + .676f * cosf(theta)};
        limb((V){s.x, y + 1.128f, s.z}, p, .048f, .052f, 5, COPPER);
        taper(p.x, p.y - .046f, p.z, .081f, .061f, .217f, 6, tint);
    }
    dais(s.x, y + 1.137f, s.z, .634f, .126f, 24, tint);
    dais(s.x, y + .036f, s.z, 1.128f, .081f, 24, tint);
    rune(station == TIDE_ROW ? RUNE_MOON : RUNE_SUN, (V){s.x, y + 1.196f, s.z}, .264f, false, tint);
}

// Blue and amber lead the two shutter wheels back to different walls.
void cisternVault(void) {
    skyDesk(TIDE_TABLE);
    crank(TIDE_ROW);
    crank(TIDE_COLUMN);
    for (int j = -1; j <= 1; j += 2) {
        box3(0, .012f, 1 + 6.35f * j, 6.42f, .05f, .123f, COPPER);
        box3(6.35f * j, .012f, 1, .121f, .05f, 6.32f, COPPER);
        // Suspended water pipes. Droplets fall onto the rims of each basin.
        float x = j * 10.29f;
        for (int k = -1; k <= 1; k++) {
            float z = 2.f + 5.04f * k;
            limb((V){j * 13.6f, 7.41f, z}, (V){x, 7.41f, z}, .35f, .297f, 9, BRONZE);
            taper(x, 6.62f, z, .447f, .283f, 1.12f, 9, COPPER);
            taper(x, 6.46f, z, .539f, .535f, .254f, 9, SUNLIT);
            dais(x, .029f, z, 1.469f, 1.46f, 22, 0x237497);
            dais(x, .038f, z, 1.548f, .083f, 24, 0x969ab5);
        }
    }
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++) {
            float x = starX(i), z = starZ(j);
            Color c = (i + j) % 2 ? 0x285171 : 0x386881;
            box3(x, .006f, z, 1.24f, .044f, 1.24f, 0x16334f);
            box3(x, .048f, z, 1.182f, .025f, 1.182f, c);
            for (int k = -1; k <= 1; k += 2) {
                tri((V){x - 1.125f, .08f, z + k * .95f}, (V){x - 1.125f, .08f, z + k * 1.125f},
                    (V){x - .95f, .08f, z + k * 1.125f}, SUNLIT);
                tri((V){x + 1.125f, .08f, z + k * .95f}, (V){x + 1.125f, .08f, z + k * 1.125f},
                    (V){x + .95f, .08f, z + k * 1.125f}, SUNLIT);
            }
        }
    // The middle square looks ordinary at a glance.
    for (int j = -1; j <= 1; j += 2) {
        for (int k = 0; k < 3; k++)
            dais(j * (.16f + k * .143f), .115f, 1 + .13f * (1 - k % 2), .062f, .062f, 6, 0xa4c5bc);
        dais(j * .325f, .115f, .891f, .137f, .131f, 8, 0xa4c5bc);
    }
    for (int i = 0; i < 2; i++) {
        float x = starX(starWells[i].x), z = starZ(starWells[i].z);
        dais(x, .085f, z, 1.105f, 1.105f, 28, 0x102641);
        dais(x, .092f, z, 1.119f, .093f, 28, i ? MOONLIT : SUNLIT);
        waterSign((V){x, .137f, z}, .78f, i, i ? MOONLIT : PEARL);
    }
}
static void streamOfStars(const Game *g, float t) {
    unsigned w = g->p.skyworks;
    float x = starX(skyWheel(w, SKY_COL)), z = starZ(skyWheel(w, SKY_ROW));
    box3(x, .09f, -.37f, .111f, .023f, 7.056f, 0xffb239);
    box3(-.9f, .098f, z, 7.46f, .021f, .129f, 0x7ff9e7);
    box3(x, .12f, -.37f, .036f, .007f, 7.056f, PEARL);
    box3(-.9f, .123f, z, 7.46f, .006f, .035f, 0xe5ffff);
    dais(x, .145f, z, .75f + .08f * sinf(t * 4), .079f, 16, PEARL);
    for (int i = 0; i < 18; i++) {
        float phase = (g->poseTime + i * 51) % 122 / 122.f, a = t + i * 2.276f;
        float r = .61f - .45f * phase;
        taper(x + sinf(a) * r, .16f + phase * 3.4f, z + cosf(a) * r, .035f, .007f, .128f, 4,
              i % 3 ? PEARL : MOONLIT);
    }
    for (int i = 0; i < 3; i++) {
        StarWell s = starWells[i];
        if (!(s.fire & w))
            continue;
        float q = starX(s.x), p = starZ(s.z);
        dais(q, .159f, p, 1.025f, .14f, 24, 0xfffdc7);
        for (int j = 0; j < 8; j++) {
            float a = j * PI * .25f + t;
            taper(q + .922f * sinf(a), .15f, p + .922f * cosf(a), .046f, .014f, .254f, 5, MOONLIT);
        }
    }
    for (int j = -1; j <= 1; j += 2)
        for (int k = -1; k <= 1; k++) {
            float x = j * 10.29f, z = 2.f + k * 5.04f;
            if (!inView(x, z, 1.9f))
                continue;
            for (int a = 0; a < 3; a++) {
                float f = (g->poseTime + 59 * (1 + j) + a * 47 + k * 11 + 122) % 122 / 122.f;
                taper(x + .161f * sinf(2 * a), .013f, z + .19f * cosf(2 * a), .059f, .088f, 6.49f,
                      5, a == 0 ? 0xa0fbf6 : 0x50adc3);
                dais(x, .049f + .006f * a, z, .12f + 1.27f * f, .046f, 13,
                     a % 2 ? MOONLIT : 0x65bbd0);
            }
        }
}

static void bowl(int site, bool tall) {
    Site s = sites[site];
    float x = s.x, z = s.z, y = surface(s.area, x, z);
    float h = tall ? 1.93f : .676f;
    taper(x, y, z, .823f, .43f, h, 9, BRONZE);
    for (int j = 0; j < 3; j++)
        taper(x, y + h * j / 3, z, .8f - .119f * j, .817f - .119f * j, .118f, 9, SLATE);
    taper(x, y + h, z, .43f, .84f, .374f, 10, COPPER);
    taper(x, y + h + .37f, z, .83f, .85f, .088f, 10, SUNLIT);
    dais(x, y + h + .47f, z, .75f, .75f, 10, 0x58293d);
    if (tall) {
        for (int i = 0; i < 6; i++) {
            float a = PI * i / 3;
            taper(x + .757f * cosf(a), y + h + .42f, z + .757f * sinf(a), .049f, .043f, 1.04f, 5,
                  BRONZE);
        }
        taper(x, y + h + 1.416f, z, .92f, .258f, .463f, 9, COPPER);
        taper(x, y + h + 1.84f, z, .23f, .159f, .41f, 8, SUNLIT);
    }
}

void lampHouse(void) {
    crank(RISE_WIND);
    bowl(RISE_SPARK, false);
    bowl(RISE_WICK, true);
    // Two bowed leather leaves with a steel heel between them.
    for (int j = -1; j <= 1; j += 2) {
        float x = -6 + .179f * j;
        box3(x, .04f, -7.5f, .121f, .067f, .47f, BRONZE);
        taper(x, .1f, -7.26f, .198f, .181f, .06f, 8, SUNLIT);
        box3(x, .1f, -7.6f, .125f, .056f, .243f, SUNLIT);
        taper(x, .105f, -7.955f, .118f, .119f, .05f, 6, SUNLIT);
        dais(-6, .032f, -7.5f, j > 0 ? 1.31f : 1.51f, .069f, 30, j > 0 ? SUNLIT : COPPER);
    }
    for (int j = 0; j < 10; j++) {
        box3(-5.25f + j * 1.13f, .03f, -7.5f, .37f, .026f, .055f, 0xf59347);
        box3(-6, .019f, -8.25f - .813f * j, .088f, .016f, .373f, BRONZE);
    }
    // The wall nozzles and the moving air share their exact centerlines.
    for (int i = 0; i < 2; i++) {
        float z = i ? 5.5f : -1, x = (i ? -1 : 1) * 13.4f, y = surface(EMBER_RISE, x, z);
        for (int k = 0; k < 3; k++) {
            V tip = {x * .93f, y + .52f + .762f * k, z};
            limb((V){x * 1.04f, tip.y, z}, tip, .44f, .38f, 10, BRONZE);
            limb(tip, (V){x * .929f, tip.y, z}, .322f, .322f, 9, BASALT);
        }
        for (int j = 0; j < 8; j++) {
            float z0 = z - 1.42f + .414f * j;
            skyStrip(EMBER_RISE, i ? 2.5f : -2.5f, .069f, z0, z0 + .243f, .047f, SUNLIT);
        }
        // Two low-profile bars show where the draught stops.
        skyStrip(EMBER_RISE, i ? -5.45f : 5.45f, 7.95f, z - .092f, z + .092f, .05f, 0x472838);
        for (int k = 0; k < 9; k++) {
            float x = (i ? -1 : 1) * (3.52f + k * 1.108f);
            skyStrip(EMBER_RISE, x, .35f, z - .105f, z + .105f, .063f, 0xffc854);
        }
    }
}

static void flame(V b, float t, float size) {
    for (int i = 0; i < 11; i++) {
        float a = t * .86f + i * 1.713f;
        float r = size * (.1f + .032f * (i % 4)),
              h = size * (.58f + .246f * sinf(3 * t + .64f * i));
        V p = {b.x + r * sinf(a), b.y, b.z + r * cosf(a)};
        limb(p, (V){p.x + .11f * size * cosf(a + t), b.y + h, p.z + .07f * size * sinf(t)},
             .145f * size, 0, 5,
             i % 3 == 0   ? PEARL
             : i % 3 == 1 ? 0xff7331
                          : SUNLIT);
    }
}
static void foundry(const Game *g, float t) {
    bool quiet = g->p.skyworks & STORED_WIND;
    bool air = quiet || (g->shade.set && onAnvil(g->shade.foot.x, g->shade.foot.z));
    bool hot = (g->p.skyworks & FIRED_SMITH) || air;
    if (hot)
        flame((V){6, 1.14f, -7.5f}, t, 1.63f);
    if (g->p.skyworks & FIRED_LAMP)
        flame((V){6, 8.426f, 11.8f}, t, 1.51f);
    if (air) {
        float q = .44f + .31f * sinf(t * 3);
        dais(-6, .183f, -7.5f, 1.25f, .12f, 22, MOONLIT);
        for (int j = 0; j < 6; j++) {
            float z = -7.5f;
            box3(-4.87f + j * 1.71f + q, .09f, z, .268f, .016f, .09f, PEARL);
        }
    }
    if (g->vault.coal) {
        float x = g->p.x + .61f * cosf(g->p.yaw), z = g->p.z - .61f * sinf(g->p.yaw);
        V pos = {x, surface(EMBER_RISE, g->p.x, g->p.z) + g->y + 1.11f + .073f * sinf(3 * t), z};
        taper(pos.x, pos.y - .065f, pos.z, .102f, .089f, .14f, 6, 0xff7240);
        flame(pos, t, .48f);
    }
    if (quiet)
        return;
    for (int i = 0; i < 2; i++) {
        float z = i ? 5.5f : -1, y = surface(EMBER_RISE, 0, z);
        float side = i ? -1 : 1;
        // Brass grates light only where the air is running. Tall curls
        // at the free end are visible even looking uphill from the forge.
        skyStrip(EMBER_RISE, 5.45f * side, 7.95f, z - .65f, z + .65f, .054f, 0x284668);
        for (int j = -1; j <= 1; j += 2) {
            float lo = z + .55f * j;
            skyStrip(EMBER_RISE, 5.45f * side, 7.95f, lo - .07f, lo + .07f, .075f, MOONLIT);
        }
        for (int j = 0; j < 10; j++) {
            float x = side * (-1.38f + 1.494f * j);
            for (int k = -1; k <= 1; k += 2) {
                float v = z + .414f * k;
                quad((V){x, y + .079f, z}, (V){x + .431f * side, y + .079f, z},
                     (V){x + 1.103f * side, y + (v - z) * .4f + .079f, v},
                     (V){x + .687f * side, y + (v - z) * .4f + .079f, v}, MOONLIT);
            }
        }
        for (int m = 0; m < 3; m++) {
            float h = y + .7f + m * .71f + .091f * cosf(t * 4 + m), r = .379f + .056f * m;
            float x = -side * (2.5f - r), v = z - .19f + m * .14f;
            V a = {x, h - r, v};
            for (int j = 1; j <= 10; j++) {
                float u = .525f * j, b = r * (1 - .048f * j);
                V p = {x - side * sinf(u) * b, h - cosf(u) * b, v};
                limb(a, p, .076f - j * .004f, .072f - j * .004f, 4, m == 1 ? PEARL : MOONLIT);
                a = p;
            }
        }
        for (int k = 0; k < 27; k++) {
            float p = (g->poseTime + k * 13) % 67 / 67.f;
            float x = (i ? -1 : 1) * (12.4f - 14.33f * p);
            float h = y + .25f + .23f * (k % 7) + .171f * sinf(p * 12.56f + k);
            float v = z + .42f * cosf(p * 3.141f + k);
            float spread = .24f + .446f * (k % 3);
            limb((V){x - spread, h, v}, (V){x + spread, h + .038f, v + .07f}, .072f, .024f, 4,
                 k % 2 ? 0x7fddd9 : 0xebfff3);
        }
    }
}

static void mailRack(float x, float z) {
    // Each slot was cut for a leather packet, an ear of wheat or a
    // little fish. The dragon post carried living things in the cold.
    box3(x, 0, z, 3.8f, 4.73f, .84f, 0x342134);
    for (int k = -1; k <= 1; k += 2) {
        for (int row = 0; row < 5; row++) {
            float y = .213f + 1.04f * row;
            box3(x, y, z + k * 1.019f, 3.86f, .095f, .181f, 0xaa6855);
            box3(x, y + .021f, z + k * 1.196f, 3.86f, .034f, .036f, SUNLIT);
            for (int i = 0; i < 8; i++) {
                float u = x + (i - 3.5f) * .925f;
                if ((i * row + i + 2 * row) % 5 == 0 || row == 4)
                    continue;
                Color col = (i + row) % 3 == 1   ? 0xa04b41
                            : (i + row) % 3 == 0 ? 0x5f8895
                                                 : 0xc49668;
                int count = (3 * i + row) % 5;
                if (count < 2) {
                    for (int n = 0; n <= count; n++)
                        limb((V){u, .292f * n + y + .24f, z + .72f * k},
                             (V){u, .292f * n + y + .24f, z + 1.237f * k}, .137f, .138f, 6,
                             0xc78f65);
                } else {
                    float h = count * .147f;
                    box3(u, y + .094f, z + k * .991f, .338f, h, .182f, col);
                    box3(u, y + .094f, z + k * 1.16f, .036f, h, .031f, PEARL);
                    box3(u, y + .18f, z + k * 1.17f, .317f, .045f, .036f, BRONZE);
                }
            }
        }
    }
    for (int i = -4; i <= 4; i++)
        box3(x + .926f * i, 0, z, .06f, 4.55f, 1.17f, 0x8f5947);
    box3(x, 4.55f, z, 3.84f, .13f, 1.213f, 0x754458);
}
void postLoft(void) {
    mailRack(-6.8f, -.5f);
    mailRack(6.8f, -.5f);
    mailRack(6.8f, 7.5f);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * .761f, 0, 13.24f, .077f, 8.5f, .125f, BRONZE);
        box3(j * .84f, .05f, -2, .051f, .013f, 10, SUNLIT);
        for (int k = 0; k < 6; k++) {
            float h = 6.952f - .141f * k;
            V a = {j * (6.f - k * .8f), h, -8.88f};
            box3(a.x, h, a.z, .325f, .45f, .031f, PEARL);
            box3(a.x, h + .216f, a.z, .349f, .05f, .057f, COPPER);
            limb(a, (V){a.x, 9.15f, a.z}, .018f, .018f, 4, BRONZE);
        }
    }
    for (int i = 0; i < 18; i++)
        box3(0, .241f + i * .459f, 13.209f, .781f, .062f, .082f, SUNLIT);
    box3(0, .02f, -2, .8f, .023f, 10, 0x8d354e);
    box3(0, .02f, -6, 10.91f, .034f, .766f, 0x904052);
    for (int j = -1; j <= 1; j += 2)
        box3(0, .01f, -6 + .816f * j, 10.91f, .036f, .061f, SUNLIT);
    float x = -4, z = 5;
    box3(x, 0, z, 1.151f, .69f, .761f, 0x7b463c);
    box3(x, .683f, z, 1.16f, .096f, .774f, COPPER);
    box3(x, .779f, z, .676f, .471f, .29f, 0x934533);
    box3(x, .98f, z, .716f, .309f, .322f, 0xb9573d);
    for (int i = -1; i <= 1; i += 2) {
        box3(x + i * .49f, .784f, z, .066f, .52f, .362f, BRONZE);
        tri((V){x + .061f * i, 1.156f, z - .355f}, (V){x + .139f * i, 1.264f, z - .355f},
            (V){x + .168f * i, 1.1f, z - .355f}, SUNLIT);
    }
    plaque(x, 1.081f, z - .349f, .137f, SUNLIT);
    for (int j = -1; j <= 1; j += 2) {
        float eye = x + .065f * j;
        box3(eye, 1.11f, z - .36f, .034f, .016f, .008f, BASALT);
        for (int i = 0; i < 3; i++) {
            V root = {x + .056f * j, 1.058f, z - .369f};
            V tip = {x + j * .213f, 1.06f + (i - 1) * .049f, z - .368f};
            limb(root, tip, .008f, .004f, 4, 0x674046);
        }
        box3(x + j * .49f, 1.013f, z - .371f, .081f, .145f, .018f, 0xf4ab4d);
        box3(x + j * .49f, 1.033f, z - .396f, .054f, .105f, .013f, BRONZE);
    }
    // The bead on its nose is the little drop on the middle tile.
    plaque(x, 1.067f, z - .388f, .041f, 0x247589);
    plaque(x - .01f, 1.078f, z - .401f, .017f, MOONLIT);
    box3(x + .289f, 1.16f, z - .357f, .10f, .127f, .009f, PEARL);
    for (int i = 0; i < 3; i++)
        box3(x + .282f, 1.176f + i * .035f, z - .373f, i == 0 ? .036f : .061f, .012f, .006f,
             BRONZE);
    limb((V){x - .3f, 1.273f, z}, (V){x - .198f, 1.521f, z}, .042f, .044f, 5, 0x684239);
    limb((V){x + .3f, 1.273f, z}, (V){x + .198f, 1.521f, z}, .042f, .044f, 5, 0x684239);
    limb((V){x - .2f, 1.521f, z}, (V){x + .2f, 1.521f, z}, .044f, .044f, 5, 0x684239);
}
static void letter(const Game *g) {
    if (!(g->p.skyworks & CATS_EYE))
        return;
    for (int j = -1; j <= 1; j += 2)
        box3(-4 + .065f * j, 1.093f, 4.619f, .026f, .063f, .009f, MOONLIT);
    if (g->p.skyworks & READ_CRADLE) {
        box3(-3.933f, 1.302f, 4.814f, .298f, .342f, .018f, PEARL);
        for (int j = 0; j < 4; j++)
            box3(-4.191f, 1.345f + j * .071f, 4.781f, .016f, .015f, .02f, 0x6f4851);
        rune(RUNE_STAR, (V){-3.856f, 1.518f, 4.793f}, .096f, true, COPPER);
        for (int j = 0; j < 3; j++)
            box3(-4.032f, 1.393f + j * .051f, 4.786f, .089f, .011f, .013f, BRONZE);
    }
}
void skyEngine(const Game *g) {
    float time = g->poseTime * DT;
    switch (g->p.area) {
    case MERIDIAN:
        vesperRoom(g);
        break;
    case HOURWELL:
        lastBells(g);
        break;
    case ORRERY:
        watchSkyEngine(g);
        break;
    case TIDE_GLASS:
        streamOfStars(g, time);
        break;
    case EMBER_RISE:
        foundry(g, time);
        break;
    case POST_LOFT:
        letter(g);
        break;
    }
}
bool instrumentView(const Game *g) {
    if (g->page == CLOCK_FACE)
        return true;
    if (inMeridian(g->p.area))
        return wellView(g);
    switch (g->dialog) {
    case SKY_LOG:
    case TIDE_TABLE: {
        Site s = sites[g->dialog];
        eye = (V){s.x, 2.663f, s.z - .689f};
        yaw = 0;
        pitch = 1.422f;
        return true;
    }
    case LOFT_CRADLE:
        eye = (V){-3.601f, 1.839f, 2.96f};
        yaw = -.215f;
        pitch = .577f;
        return true;
    case SKY_DIAL:
        eye = (V){0, 6.04f, 10.43f};
        yaw = 0;
        pitch = .212f;
        if (g->p.skyworks & FIRED_POST) {
            eye = (V){0, 5.1f, -15.76f};
            pitch = .077f;
        }
        return true;
    case WAVE_STEP:
    case GLASS_STEP:
    case RISE_ANVIL: {
        Site s = sites[g->dialog];
        eye = (V){s.x, 3.41f, s.z - 2.25f};
        yaw = 0;
        pitch = 1.207f;
        return true;
    }
    case RISE_SPARK:
        eye = (V){6, 2.08f, -10.5f};
        yaw = 0;
        pitch = .431f;
        return true;
    case RISE_WICK:
        eye = (V){6, 8.04f, 7.66f};
        yaw = 0;
        pitch = .135f;
        return true;
    default:
        return false;
    }
}
