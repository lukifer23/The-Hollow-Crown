#include "farwood.h"
#include <stdlib.h>

// Marn's pear yard. The old espalier bends over one empty place.
// The four kitchens around Pip's canal are in the same order as the voyage.
enum {
    CIDER = 0xdb863a,
    CROCK = 0x227e83,
    MEDLAR = 0x863f3c,
    PLUM = 0x4c2c3b,
    APRON = 0xffefbd,
    QUINCE_GOLD = 0xffcd50,
    NEW_LEAF = 0xaec340,
    DARK_LEAF = 0x276558,
    LIGHT_LEAF = 0x549543
};

static float cookX(int i) {
    return i < 2 ? -6.38f : 6.38f;
}
static float cookZ(int i) {
    return i == 0 || i == 3 ? -3.52f : 4.42f;
}

static void pear(V root, float s, Color c) {
    taper(root.x, root.y, root.z, s * .46f, s, s * .76f, 6, c);
    taper(root.x, root.y + s * .76f, root.z, s, s * .38f, s * 1.41f, 6, shade(c, 1.12f));
    V a = {root.x, root.y + 2 * s, root.z};
    limb(a, add(a, (V){.43f, 1.02f, .09f}, s), s * .15f, s * .08f, 4, PLUM);
    limb(add(a, (V){.11f, .36f, 0}, s), add(a, (V){-.92f, .8f, .12f}, s), s * .37f, .002f, 4,
         LIGHT_LEAF);
}

static void greenDoor(float x, float z) {
    Face f = {x, z, 0, 1};
    doorway(&f, 0, .79f, 1.82f, 0xb16a42, 0x279256, PLUM);
    ball((V){x + .48f, 1.07f, z + .135f}, .087f, QUINCE_GOLD);
    pear((V){x, 1.76f, z + .16f}, .196f, QUINCE_GOLD);
}
void pearDoor(void) {
    greenDoor(-3.12f, -4.77f);
}

// The fruit hangs from spreading, crooked limbs, with the amber undersides
// below the canopy bright enough to see even after the inn has closed.
static void espalier(float x, float z, float h, float inward) {
    V fork = {x + .33f * inward, h * .57f, z};
    limb((V){x, 0, z}, fork, .57f, .321f, 7, PLUM);
    for (int k = -1; k <= 1; k++) {
        V tip = add(fork, (V){inward * (1.29f + .61f * k), .86f, k * 1.82f}, h * .27f);
        V crook = add(fork, (V){inward * .61f, .23f, k * .74f}, h * .27f);
        limb(fork, crook, .253f, .184f, 5, 0x683632);
        limb(crook, tip, .182f, .093f, 5, MEDLAR);
        float r = 2.04f + .362f * k;
        Color leaf = k < 0 ? DARK_LEAF : k > 0 ? 0x438749 : 0x346e46;
        taper(tip.x, tip.y - .28f, tip.z, r * .48f, r, .88f, 7, leaf);
        taper(tip.x, tip.y + .6f, tip.z, r, .59f, 1.316f, 7, shade(leaf, 1.36f));
        taper(tip.x + .314f, tip.y + .688f, tip.z + .426f, r * .82f, .34f, 1.69f, 6, LIGHT_LEAF);
        for (int j = 0; j < 3; j++)
            pear(add(tip,
                     (V){inward * (.52f + (k + j + 2) % 3 * .385f), -.85f + .188f * j,
                         (j - 1) * .77f},
                     1),
                 .21f - .023f * j, j == 1 ? NEW_LEAF : 0xf7ae21);
    }
}

// The inn grows nasturtiums in old stair treads. The flowers sit on
// the fence itself, out of the walkable path round the bench.
static void stairBox(float x, float z, int side, int seed) {
    box3(x, .847f, z, side ? .173f : .827f, .281f, side ? .827f : .173f, PLUM);
    box3(x, 1.023f, z, side ? .202f : .875f, .084f, side ? .875f : .202f, CIDER);
    for (int i = 0; i < 5; ++i) {
        float off = (i - 2) * .331f;
        float h = .379f + .217f * sinf(i * 2.34f + seed);
        V a = {x + (side ? 0 : off), 1.093f, z + (side ? off : 0)};
        V top = add(a, (V){-.183f * side, h, side ? 0 : -.154f}, 1);
        limb(a, top, .138f, .063f, 4, i % 2 ? LIGHT_LEAF : DARK_LEAF);
        limb(a, add(a, (V){side * -.37f, -.23f, side ? 0 : -.393f}, 1), .136f, .032f, 4, NEW_LEAF);
        taper(top.x, top.y - .077f, top.z, .084f, .149f, .142f, 5, i % 2 ? QUINCE_GOLD : 0xe44026);
        taper(top.x, top.y + .057f, top.z, .08f, .041f, .062f, 5, APRON);
    }
}

static void arbor(void) {
    box3(0, -.172f, 0, 10.56f, .151f, 11.55f, 0x677d3e);
    // The old brick path fans out around the table.
    for (int k = -7; k <= 7; k++) {
        float z = 1.418f * k;
        for (int j = -4; j <= 4; j++) {
            if ((j == 0 && abs(k) <= 2) || (abs(k) > 4 && abs(j) > 1) ||
                (abs(k) == 0 && abs(j) > 2))
                continue;
            float x = 1.664f * j + (abs(k) % 2) * .534f;
            Color c = (j > 2 || j < -2) ? 0x9b704d : 0xbf8055;
            box3(x, -.074f, z, .787f, .074f, .656f,
                 shade(c, .86f + .04f * ((3 * k + 2 * j + 31) % 6)));
        }
    }
    box3(0, -.09f, -11.36f, 10.47f, 5.57f, .41f, 0xde9359);
    box3(0, 5.36f, -12.11f, 11.68f, 1.16f, 1.94f, PLUM);
    for (int j = -2; j <= 2; j++)
        box3(j * 4, 2.90f, -10.88f, .16f, 2.6f, .18f, MEDLAR);
    box3(0, 2.97f, -10.86f, 10.51f, .114f, .183f, MEDLAR);
    greenDoor(0, -10.89f);
    for (int j = -1; j <= 1; j += 2) {
        for (int n = 0; n < 4; n++) {
            float x = (2.14f + 2 * n) * j, y = (n % 2) ? 1.71f : 4.04f;
            box3(x, y - .841f, -10.887f, .792f, 1.682f, .097f, PLUM);
            for (int v = -1; v <= 1; v += 2)
                for (int w = -1; w <= 1; w += 2)
                    box3(x + v * .341f, y + .358f * w - .306f, -10.772f, .283f, .612f, .05f,
                         w > 0 ? QUINCE_GOLD : APRON);
            box3(x, y - .83f, -10.66f, .937f, .092f, .217f, MEDLAR);
        }
        box3(j * 10.32f, -.08f, 0, .29f, 1.796f, 11.11f, 0x914e3d);
        box3(j * 10.27f, 1.72f, 0, .35f, .098f, 11.07f, 0x673a42);
        for (int k = -5; k <= 5; k++) {
            box3(j * 10.11f, -.12f, k * 1.99f, .186f, 2.04f, .241f, 0xb46846);
            taper(9.97f * j, 1.83f, k * 1.99f, .638f, .267f, .592f + .343f * sinf(k * 4.12f + j), 6,
                  DARK_LEAF);
        }
        stairBox(9.856f * j, .11f, j, 3);
        stairBox(9.856f * j, 7.363f, j, 5);
        stairBox(9.856f * j, -7.096f, j, 6);
        for (int k = 1; k <= 3; k++)
            stairBox(2.674f * j * k, 10.935f, 0, k);
        espalier(10.37f * j, 5.27f, 5.32f + .26f * j, -j);
        espalier(10.41f * j, -4.116f, 5.68f - .31f * j, -j);
        espalier(2.097f * j, 11.11f, 4.807f + .24f * j, -j);
        for (int k = 0; k < 4; k++) {
            float x = j * (4.87f + 2.03f * k);
            farstepFir((V){x, -.3f, 12.57f}, 5.34f + 1.26f * sinf(k * 2.13f + j), 1.71f, 3, 6,
                       DARK_LEAF);
        }
    }
    box3(0, -.1f, 11.28f, 10.36f, 2.14f, .26f, MEDLAR);
    for (int k = -4; k <= 4; k++) {
        box3(k * 2.45f, -.09f, 11.036f, .126f, 2.27f, .124f, 0xae633f);
        box3(k * 2.45f, 1.883f, 11.021f, .194f, .231f, .15f, CIDER);
    }
    box3(0, .089f, 11.04f, 10.38f, .191f, .128f, 0x512841);
    box3(0, 2.01f, 11.28f, 10.38f, .18f, .365f, 0x512841);
    for (int k = -9; k <= 9; k++) {
        float y = 2.19f + .24f * cosf(k * 2.31f);
        taper(k, 1.969f, 11.15f, .73f, .55f, y - 1.39f, 6, k % 2 ? 0x308265 : 0x29664c);
    }
}

static void garland(float z, float h) {
    V a = {-10.23f, h + 1, z};
    for (int j = -6; j <= 6; j++) {
        V b = {j * 1.56f, h + .025f * j * j, z};
        limb(a, b, .022f, .022f, 3, PLUM);
        a = b;
        if (j % 2) {
            taper(b.x, b.y - .55f, z, .164f, .236f, .48f, 6, APRON);
            taper(b.x, b.y - .14f, z, .305f, .074f, .15f, 6, MEDLAR);
            taper(b.x, b.y - .635f, z, .116f, .214f, .117f, 6, QUINCE_GOLD);
        } else {
            quad((V){b.x - .39f, b.y, z}, (V){b.x + .39f, b.y, z},
                 (V){b.x + .247f, b.y - .452f, z + .07f}, (V){b.x - .082f, b.y - .687f, z + .126f},
                 j % 4 ? CROCK : 0xcf3839);
        }
    }
    limb(a, (V){10.23f, h + 1, z}, .022f, .022f, 3, PLUM);
}

static void placeSetting(float x, float z, bool hot) {
    taper(x, .923f, z, .285f, .354f, .049f, 10, APRON);
    taper(x, .973f, z, .307f, .278f, .019f, 10, CROCK);
    if (hot) {
        taper(x, .994f, z, .168f, .229f, .148f, 9, 0xf4b45d);
        taper(x, 1.144f, z, .204f, .19f, .009f, 9, 0xbe4928);
        for (int k = 0; k < 3; k++)
            taper(x + .083f * sinf(k * 2.1f), 1.152f, z + .082f * cosf(k * 2.1f), .053f, .031f,
                  .04f, 4, k == 1 ? NEW_LEAF : APRON);
    }
    box3(x, .945f, z + .445f, .171f, .012f, .031f, QUINCE_GOLD);
    taper(x - .19f, .926f, z + .445f, .064f, .073f, .041f, 7, QUINCE_GOLD);
}

// Blue enamel in a routed trough. Each berth has a pair of yellow cleats.
static void canal(void) {
    box3(0, .6f, .2f, 2.11f, .266f, 3.62f, PLUM);
    box3(0, .847f, .2f, 2.134f, .069f, 3.634f, 0xb85238);
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            taper(j * 1.746f, 0, k * 3.04f + .2f, .153f, .103f, .697f, 6, MEDLAR);
            taper(j * 1.746f, .082f, k * 3.04f + .2f, .185f, .15f, .073f, 6, CIDER);
        }
        box3(j * 2.126f, .77f, .2f, .021f, .047f, 3.67f, QUINCE_GOLD);
        box3(j * 1.624f, .915f, .2f, .488f, .014f, 3.642f, 0xffe39d);
        box3(j * 1.632f, .568f, .2f, .079f, .079f, 3.51f, MEDLAR);
    }
    box3(0, .912f, .2f, 1.45f, .075f, 3.36f, 0x163d55);
    box3(0, .982f, .2f, 1.416f, .018f, 3.28f, 0x319caa);
    box3(0, .987f, .2f, .625f, .044f, 2.511f, 0xf4bf6d);
    box3(0, 1.024f, .2f, .578f, .028f, 2.471f, 0x762d3b);
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            box3(j * 1.432f, .974f, .2f + k * 1.911f, .068f, .115f, .056f, QUINCE_GOLD);
            box3(j * 1.431f, .974f, .2f + k * 1.261f, .068f, .115f, .056f, QUINCE_GOLD);
        }
        box3(0, .958f, .2f + j * 3.324f, .35f, .051f, .076f, CIDER);
        taper(0, 1.053f, .2f + j * .621f, .182f, .094f, .22f, 7, QUINCE_GOLD);
        taper(0, 1.264f, .2f + j * .621f, .098f, .093f, .181f, 6, APRON);
        taper(0, 1.439f, .2f + j * .621f, .064f, .007f, .127f, 4, QUINCE_GOLD);
    }
    // A chain of painted links runs from Nettle's end to the last place.
    for (int k = -5; k <= 5; k++) {
        float z = .2f + .414f * k;
        if (k && abs(k) <= 2)
            continue;
        taper(0, 1.056f, z, .158f, .158f, .012f, 6, k % 2 ? APRON : QUINCE_GOLD);
        taper(0, 1.069f, z, .078f, .078f, .008f, 6, MEDLAR);
    }
    // A place for whoever is last in.
    box3(0, .46f, 6.86f, 1.43f, .102f, .40f, CIDER);
    box3(0, .719f, 7.166f, 1.42f, .124f, .061f, MEDLAR);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 1.19f, -.056f, 6.86f, .103f, .539f, .317f, PLUM);
        box3(j * 1.274f, .445f, 7.18f, .07f, .449f, .079f, PLUM);
    }
}

static void kitchen(int i) {
    int side = i < 2 ? -1 : 1;
    float x = cookX(i) + side * 2.376f, z = cookZ(i);
    // A painted high shelf against the wall, at the end of each path.
    box3(x, -.07f, z, .23f, 4.398f, .212f, MEDLAR);
    box3(x, 3.43f, z, .176f, .118f, 1.421f, PLUM);
    if (i == 0) {
        for (int k = -1; k <= 1; k += 2) {
            taper(x, 2.34f + .14f * k, z + k * .733f, .526f, .204f, .859f, 8, QUINCE_GOLD);
            taper(x, 2.3f + .14f * k, z + k * .733f, .552f, .512f, .136f, 8, CIDER);
            taper(x, 3.165f, z + k * .733f, .057f, .057f, .307f, 5, PLUM);
            ball((V){x, 2.214f + k * .14f, z + k * .733f}, .143f, PLUM);
        }
    } else if (i == 1) {
        V m = {x + .28f, 2.396f, z};
        limb(m, add(m, (V){1, 0, 0}, .224f), 1.033f, .976f, 12, PLUM);
        m.x += .236f;
        limb(m, add(m, (V){1, 0, 0}, .062f), .868f, .854f, 12, APRON);
        for (int k = 0; k < 12; k++) {
            float a = k * PI / 6;
            box3(m.x + .08f, m.y + .717f * sinf(a), m.z + .717f * cosf(a), .03f, .053f, .053f,
                 CIDER);
        }
        box3(m.x + .121f, m.y - .217f, z, .042f, .248f, .055f, PLUM);
        box3(m.x + .125f, m.y, z - .307f, .046f, .057f, .347f, PLUM);
    } else if (i == 2) {
        for (int k = -1; k <= 1; k++) {
            float y = 2.374f + k * .516f, s = k ? 1 : -1;
            box3(x - .27f, y - .193f, z, .093f, .386f, .864f, k ? CROCK : 0xcf442e);
            tri((V){x - .38f, y, z + 1.34f * s}, (V){x - .38f, y + .329f, z + .816f * s},
                (V){x - .38f, y - .329f, z + .816f * s}, APRON);
            for (int j = -1; j <= 1; j++)
                box3(x - .384f, y, z + j * .339f, .031f, .049f, .119f, QUINCE_GOLD);
        }
    } else {
        box3(x - .45f, .944f, z, .52f, .103f, 1.22f, CROCK);
        box3(x - .41f, -.025f, z, .33f, .99f, .981f, PLUM);
    }
}

void pearRoom(void) {
    arbor();
    for (int j = -1; j <= 1; j += 2) {
        float z = j * 7.97f;
        for (int k = -1; k <= 1; k += 2)
            taper(k * 10.218f, 1.45f, z, .139f, .092f, 4.11f, 6, PLUM);
        garland(z, 4.36f);
    }
    for (int i = 0; i < 4; i++)
        kitchen(i);
    canal();
}

// The small boat uses the very same berth as the little map on the cloth.
static void sailboat(int berth, float t, bool passenger) {
    static const float x[] = {0, -1, -1, -1, 0, 1, 1, 1},
                       z[] = {-2.88f, -1.57f, 0, 1.57f, 2.88f, 1.57f, 0, -1.57f};
    float a = x[berth], b = z[berth] + .2f, h = 1.018f + .016f * sinf(t * 2.73f);
    if (passenger) {
        // The last dumpling borrowed Netty's oar. It wobbles as the
        // boat comes in, and the little parsley knot stays on top.
        V root = {a - .149f, h + .31f, b - .155f};
        V finish = add(root, (V){-.281f, .367f + .064f * sinf(2 * t), .11f}, 1);
        limb(root, finish, .014f, .02f, 5, PLUM);
        limb(finish, add(finish, (V){-.071f, .12f, .027f}, 1), .049f, .063f, 5, CIDER);
        taper(root.x, root.y - .058f, root.z, .073f, .137f, .133f, 8, 0xf6c674);
        taper(root.x, root.y + .075f, root.z, .137f, .043f, .136f, 8, APRON);
        limb(add(root, (V){0, .182f, 0}, 1), add(root, (V){-.064f, .316f, -.037f}, 1), .055f, .004f,
             4, LIGHT_LEAF);
        for (int s = -1; s <= 1; s += 2)
            taper(root.x + s * .051f, root.y + .037f, root.z - .11f, .018f, .017f, .046f, 5, PLUM);
    }
    taper(a, h, b, .177f, .279f, .204f, 7, MEDLAR);
    taper(a, h + .2f, b, .28f, .292f, .053f, 7, QUINCE_GOLD);
    taper(a, h + .245f, b, .21f, .195f, .031f, 7, PLUM);
    limb((V){a, h + .245f, b}, (V){a, h + 1.036f, b}, .025f, .019f, 5, PLUM);
    V top = {a, h + .909f, b}, corner = {a + .288f, h + .327f, b - .045f};
    V foot = {a + .017f, h + .332f, b},
      billow = {a + .088f, h + .561f, b - .092f - .024f * sinf(t * 3)};
    tri(foot, top, billow, 0xffd785);
    tri(billow, top, corner, APRON);
    tri(foot, billow, corner, 0xffe2a3);
    tri(top, (V){a - .214f, h + .324f, b - .081f}, (V){a - .03f, h + .321f, b + .015f}, 0xea552c);
    tri((V){a, h + 1.029f, b}, (V){a - .263f, h + .973f, b + .063f * sinf(t * 4)}, top, NEW_LEAF);
    for (int i = -1; i <= 1; i += 2) {
        float j = .24f + .038f * cosf(t * 2.73f);
        box3(a + j * i, 1.007f, b - .061f, .047f, .006f, .018f, APRON);
        box3(a + j * i, 1.009f, b + .034f, .077f, .006f, .014f, 0x89f6c7);
    }
}

static void pearFriends(const Game *g, bool eating) {
    static const Guest cook[] = {{0, 3, 4, 2, 3, FERRY_COAT},
                                 {2, 4, 2, 0, 1, SMITH_APRON},
                                 {3, 3, 2, 1, 4, POST_RIDER},
                                 {4, 3, 5, 3, 4, MOSSCLOAK}};
    static const int seed[] = {PINDA, TAVI, NETTY, HESTER};
    for (int i = 0; i < 4; i++) {
        int side = i < 2 ? -1 : 1;
        float z = i == 0 || i == 3 ? -1.396f : 1.796f;
        bool talk = g->page == SUPPER_PAGE && g->meal.mode == AT_THE_HEAD && g->meal.guest == i;
        Guest who = cook[i];
        V at = {cookX(i), 0, cookZ(i)};
        float face = atan2f(-at.x, -at.z);
        if (eating) {
            who.outfit |= SITTING_DOWN;
            at = (V){2.523f * side, 0, z};
            face = -side * PI * .5f;
            stool(at.x, z, .402f, MEDLAR);
        }
        figure(g, who, at, face, talk || eating ? 0 : 4, seed[i]);
        if (g->p.pearYard & (GUEST_PINDA << i))
            placeSetting(1.771f * side, z, g->p.pearYard & STEW_ASHORE);
    }
    if (eating) {
        stool(0, -3.866f, .402f, MEDLAR);
        traveler(g, (V){0, 0, -3.866f}, 0);
    }
}

void pearLife(const Game *g) {
    bool open = g->page == SUPPER_PAGE;
    float t = (g->poseTime + (open ? g->meal.age : 0)) * DT;
    contact(PEAR_YARD, 0, .2f, 2.61f, 4.24f, 156);
    contact(PEAR_YARD, 0, 6.86f, 1.63f, .59f, 136);
    for (int k = -1; k <= 1; k += 2) {
        lampPool(PEAR_YARD, k * 4.3f, 7.971f, 2.68f, 67);
        lampPool(PEAR_YARD, k * 4.3f, -7.971f, 2.68f, 64);
    }
    bool passenger = open && (g->meal.mode == AT_SUPPER ||
                              (g->meal.mode == SERVED && g->meal.boat.want == STEW_PORTS));
    int berth = open && g->meal.mode == ABOARD_FERRY ? g->meal.boat.place[g->meal.boat.steps] : 0;
    sailboat(berth, t, passenger);
    // Little waves run down opposite sides, always within the blue enamel.
    for (int j = -1; j <= 1; j += 2) {
        for (int k = 0; k < 5; k++) {
            float a = t * 1.7f + k * 1.25f, z = .2f + j * (k - 2) * .92f;
            box3(j * (.982f + .128f * sinf(a)), 1.009f, z + .138f * cosf(a),
                 .121f + .038f * cosf(a), .006f, .021f, 0x9ce9c1);
        }
    }
    if (inView(8.177f, -3.52f, 1.52f))
        farstepTwig((V){8.177f, 1.058f, -3.52f}, .87f, t * 1.82f, 0, true, false);
    unsigned k = g->p.pearYard;
    if (k & LATE_TRAY) {
        box3(0, .554f, 6.824f, .634f, .064f, .336f, PLUM);
        taper(0, .62f, 6.824f, .204f, .258f, .19f, 10, CROCK);
        taper(0, .819f, 6.824f, .29f, .085f, .122f, 10, APRON);
        ball((V){0, .959f, 6.824f}, .068f, QUINCE_GOLD);
    } else if (k & EXTRA_CHAIR) {
        // A borrowed cushion and a folded shawl on the spare seat.
        box3(0, .551f, 6.809f, .675f, .145f, .317f, CROCK);
        box3(.853f, .555f, 6.741f, .26f, .154f, .375f, APRON);
        box3(.853f, .284f, 6.373f, .26f, .425f, .028f, 0xde382c);
        box3(.852f, .327f, 6.338f, .265f, .021f, .015f, QUINCE_GOLD);
    } else
        pear((V){-.84f, .571f, 6.781f}, .19f, QUINCE_GOLD);
    pearFriends(g, open && g->meal.mode == AT_SUPPER);
}

// A panel is a change of viewpoint. Leave the player's feet and the
// follow camera exactly where they were on entry, including on a replay.
static void angleOn(V from, V to) {
    eye = from;
    yaw = atan2f(to.x - eye.x, to.z - eye.z);
    pitch = atan2f(eye.y - to.y, dist(to.x - eye.x, to.z - eye.z));
    setSightline();
}

bool supperCamera(const Game *g) {
    if (g->page != SUPPER_PAGE)
        return false;
    const Supper *m = &g->meal;
    float ease = fminf(m->age / 180.f, 1);
    switch (m->mode) {
    case AT_THE_HEAD: {
        int i = m->guest;
        V foot = {cookX(i), 0, cookZ(i)};
        float x = i < 2 ? 1 : -1, z = cookZ(i) < 0 ? 1 : -1;
        angleOn(add(foot, (V){x * (2.265f - .097f * ease), 1.523f, z * 1.466f}, 1),
                add(foot, (V){-.189f * x, 1.201f, -.129f * z}, 1));
        break;
    }
    case ABOARD_FERRY:
        angleOn((V){0, 8.063f, -4.78f}, (V){0, 1, .218f});
        break;
    case SERVED:
        angleOn((V){-1.634f, 1.933f, -4.822f}, (V){0, 1.168f, -2.642f});
        break;
    case LAST_PLACE:
    case OLD_SEAT:
        angleOn((V){1.435f, 1.461f, 4.027f}, (V){0, .331f, 6.98f});
        break;
    case AT_SUPPER:
        if (m->story == 1)
            angleOn((V){1.76f, 2.138f, .014f}, (V){-2.384f, .623f, .211f});
        else if (m->story == 2)
            angleOn((V){-1.75f, 2.115f, .237f}, (V){2.472f, .642f, .172f});
        else if (m->story == 3)
            angleOn((V){1.91f, 1.678f, 4.035f}, (V){0, .285f, 6.99f});
        else
            angleOn((V){-4.147f, 3.158f, -6.563f + ease * .257f}, (V){0, .086f, -1.134f});
        break;
    default:
        angleOn((V){.84f, 2.644f, -7.12f + ease * .39f}, (V){0, .123f, -2.11f});
    }
    pearLife(g);
    return true;
}
