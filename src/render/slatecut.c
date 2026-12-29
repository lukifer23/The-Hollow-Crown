#include "dungeon.h"
#include "pelt.h"
#include "stencils.h"
#include "roadtime.h"

// Three coats to recognise on the far road and at Marn's supper table.
// No simulation or saved position for a passenger in between.
const Guest nightDrivers[NIGHT_CARTS] = {
    {5, 2, 5, 1, 3, SMITH_APRON | SITTING_DOWN},
    {7, 1, 2, 5, 1, WARDEN_SASH | SITTING_DOWN},
    {1, 3, 6, 2, 2, LAMP_CAPE | SITTING_DOWN}
};

enum {
    RED_WOOL = 0xd34739, BUTTER = 0xffd05a, PORRIDGE = 0xffecba, OAK_BEAM = 0x603a3b,
    CHALK_LINE = 0xa8ece2, NIGHT_BLUE = 0x414760, FLINT = 0x606987, OLD_INK = 0x27314a
};

static void porchLight(float x, float y, float z, float size, bool on) {
    taper(x, y, z, size, .86f * size, .5f * size, 6, OAK_BEAM);
    int first = nv;
    taper(x, y + .5f * size, z, .78f * size, size, 1.32f * size, 6, on ? PORRIDGE : NIGHT_BLUE);
    if (on)
        aglow(first);
    taper(x, y + 1.8f * size, z, 1.26f * size, .41f * size, .92f * size, 6, on ? BUTTER : OAK_BEAM);
}

static void soup(const Game *g, float x, float z, float t) {
    unsigned k = g->p.lateCart;
    int home = cartsHome(k);
    float y = surface(FIELD, x, z);
    bool east = dinahVisiting(&g->p);
    // The apron of the table is just wide enough for three bowls.
    box3(x, y + .72f, z, .436f, .127f, .934f, OAK_BEAM);
    box3(x + .98f, y + .397f, z, .276f, .098f, 1.12f, OAK_BEAM);
    for (int i = -1; i <= 1; i += 2) {
        box3(x, y - .29f, z + i * .69f, .263f, 1.02f, .096f, OAK_BEAM);
        box3(x + .98f, y - .29f, z + i * .79f, .19f, .692f, .113f, OAK_BEAM);
    }
    // A hanging light can be seen over the traveller's shoulder, even
    // from the south road. It stays lit when the last cart is home.
    box3(x + .39f, y, z + .855f, .049f, 2.47f, .055f, OAK_BEAM);
    box3(x + .39f, y + 2.354f, z + .5f, .062f, .095f, .51f, OAK_BEAM);
    limb((V){x + .39f, y + 2.32f, z + .19f}, (V){x + .39f, y + 2.05f, z + .19f},
         .019f, .02f, 4, BUTTER);
    porchLight(x + .39f, y + 1.59f, z + .19f, .185f, true);
    // The letter lies under Dinah's spoon until everyone is accounted for.
    if (!(k & AVIS_HOME)) {
        box3(x - .234f, y + .85f, z - .57f, .185f, .018f, .244f, PORRIDGE);
        for (int i = 0; i < 3; i++)
            box3(x - .31f + i * .078f, y + .868f, z - .57f, .011f, .007f, .157f - i * .023f, NIGHT_BLUE);
        taper(x - .361f, y + .868f, z - .754f, .055f, .054f, .018f, 7, RED_WOOL);
    }
    for (int i = 0; i < NIGHT_CARTS; ++i) {
        float u = z + (i - 1) * .571f;
        taper(x, y + .857f, u, .137f, .218f, .156f, 8, (Color[]){RED_WOOL, 0x377696, 0x469273}[i]);
        taper(x, y + .993f, u, .196f, .206f, .025f, 8, i < home ? 0xe89739 : 0x9d6952);
        limb((V){x, y + 1.03f, u}, (V){x - .307f, y + 1.096f, u + .136f}, .034f, .023f, 5, BUTTER);
        porchLight(x + .321f, y + .847f, u, .112f, i < home);
        if (!i && !east && (g->p.roadLamps & LAMP_AGREED)) {
            // Dinah has started a fresh sheet. The row of holes catches
            // the lamplight under her spoon. The offcuts curl over the edge.
            float a = x - .255f;
            box3(a, y + .858f, u, .153f, .019f, .255f, 0x8ba8b1);
            for (int j = 0; j < 4; ++j)
                taper(a + .042f * sinf(j), y + .881f, u + .09f * j - .14f,
                      .026f, .026f, .011f, 5, OLD_INK);
            limb((V){a - .104f, y + .884f, u}, (V){x - .49f, y + .878f, u - .112f}, .046f, .036f, 4, BUTTER);
            limb((V){x - .49f, y + .878f, u - .112f}, (V){x - .54f, y + .781f, u - .12f}, .036f, .035f, 4, BUTTER);
        }
        if (i < home && !(!i && east) && !(i == 1 && (windowSign(g->p.roadLamps, 0) || windowSign(g->p.roadLamps, 1)))) {
            float s = z + (i - 1) * .806f;
            if (dist(x - eye.x, s - eye.z) < 28)
                figure(g, nightDrivers[i], (V){x + .98f, y + .036f, s}, -PI / 2, 0, 7061 + i);
            if (i == 2)
                for (int j = 0; j < 3; j++) {
                    float a = fmodf(t * .66f + .33f * j, 1);
                    taper(x + .055f * sinf(a * 6), y + 1.05f + a * .48f, u, .034f * (1 - a), .013f, .079f, 5, PORRIDGE);
                }
        }
    }
}

static void redWool(float x, float z, bool done, float t) {
    float y = surface(FIELD, x, z);
    // Hang the mitten out towards the road. The pale thumb and cuff
    // make a silhouette even when the wood behind it turns red.
    box3(x, y - .21f, z, .085f, 1.99f, .085f, OAK_BEAM);
    box3(x, y + 1.52f, z, .097f, .093f, .097f, PORRIDGE);
    box3(x - .24f, y + 1.69f, z, .41f, .075f, .073f, OAK_BEAM);
    if (done) {
        float tip = y + 1.43f + .074f * sinf(t * 4);
        tri((V){x - .036f, y + 1.69f, z}, (V){x - .021f, y + 1.212f, z},
            (V){x - .798f, tip, z + .18f}, RED_WOOL);
        return;
    }
    float u = z + .056f * sinf(t * 3);
    limb((V){x - .561f, y + 1.72f, z}, (V){x - .637f, y + 1.34f, u}, .021f, .034f, 5, BUTTER);
    V hand = {x - .451f, y + 1.216f, u};
    limb(hand, (V){x - .462f, y + 1.012f, u + .016f}, .205f, .176f, 8, RED_WOOL);
    taper(x - .462f, y + .922f, u + .016f, .112f, .181f, .104f, 8, RED_WOOL);
    limb((V){x - .638f, y + 1.395f, u}, hand, .083f, .092f, 6, RED_WOOL);
    taper(x - .638f, y + 1.372f, u, .087f, .075f, .069f, 6, PORRIDGE);
    taper(x - .421f, y + 1.188f, u, .174f, .18f, .249f, 7, RED_WOOL);
    taper(x - .421f, y + 1.344f, u, .189f, .2f, .095f, 8, PORRIDGE);
}

static void windowPrint(int tin, float x, float topEdge, float side, float cell, Color glow) {
    if (!tin)
        return;
    for (int i = 0; i < 11; i++)
        for (int j = 0; j < 11;) {
            int start = j++;
            if (punches[tin][i][start] != '#')
                continue;
            while (j < 11 && punches[tin][i][j] == '#')
                ++j;
            // Flat light, flush edges. The recessed tin should not
            // throw a shadow between adjacent rows of one picture.
            float left = x + cell * start - 5.5f * cell, right = x + cell * j - 5.5f * cell;
            float top = topEdge - cell * i, bottom = topEdge - cell * (i + 1);
            quad((V){left, bottom, side}, (V){right, bottom, side},
                 (V){right, top, side}, (V){left, top, side}, glow);
        }
}

// Put the slot on the wall under the shutters. The board in Bellwater
// comes down when Hettie sells. This landmark and its tag stay put.
static void letterBox(const Game *g) {
    const Save *p = &g->p;
    bool east = p->area == BELLWATER;
    const Site *s = sites + (east ? ROADHOUSE_BOX : KETTLE_BOX);
    float x = s->x, z = east ? 6.635f : 1.85f, sign = east ? 1 : -1;
    float d = dist(x - p->x, z - p->z);
    if (d > 40 || !inView(x, z, 3.36f))
        return;
    float y = surface(p->area, x, s->z), face = z + sign * .212f;
    Color enamel = east ? 0x237abc : 0xbf362e;
    box3(x, y + .171f, z, .413f, .827f, .196f, enamel);
    box3(x, y + .946f, z, .454f, .119f, .23f, BUTTER);
    box3(x, y + .765f, face, .263f, .098f, .013f, OLD_INK);
    // The sale board, flower boxes and a traveler's shoulders can all
    // hide a low slot. Hang its matching tin out over the same point.
    box3(x, y + .256f, face, .246f, .454f, .014f, OLD_INK);
    // In Bellwater the eaves stick out over the sale board.
    // Extend the bracket so the tag is visible along the street.
    float top = s->z + (east ? .73f : 0);
    float lintel = y + (east ? .252f : .494f);
    box3(x, lintel + 2.665f, (z + top) * .5f, .062f, .081f, fabsf(top - z) * .5f + .22f, OAK_BEAM);
    box3(x, lintel + 2.43f, top, .048f, .249f, .052f, BUTTER);
    int panel = nv;
    box3(x, lintel + 1.623f, top, .465f, .911f, .075f, enamel);
    box3(x, lintel + 1.701f, top, .352f, .755f, .084f, OLD_INK);
    for (int i = 0; i < 2; ++i)
        box3(x, lintel + 1.61f + .871f * i, top, .499f, .061f, .113f, BUTTER);
    if (d < 22) {
        int start = nv;
        int tin = windowSign(p->roadLamps, east);
        float front = .848f * (eye.z - top) - .53f * (eye.x - x);
        windowPrint(tin, x, lintel + 2.412f, top + (front > 0 ? .094f : -.094f), .061f, PORRIDGE);
        aglow(start);
    }
    // Turn the hanging sign into the approach along the inn wall.
    // The box itself stays flush below the window.
    for (int i = panel; i < nv; ++i) {
        float u = verts[i].x - x, v = verts[i].z - top;
        verts[i].x = x + .848f * u - .53f * v;
        verts[i].z = top + .53f * u + .848f * v;
    }
    if (d < 22) {
        int start = nv;
        windowPrint(windowSign(p->roadLamps, east), x, y + .682f, face + sign * .034f, .036f, PORRIDGE);
        aglow(start);
    }
    if (p->postscript & (east ? CUSHION_DELIVERED : KNOCKER_DELIVERED)) {
        // Folded cream paper in the slot. Even after the morning,
        // the first page comes back with breakfast.
        box3(x, y + .704f, face + sign * .055f, .169f, .115f, .061f, PORRIDGE);
        box3(x, y + .728f, face + sign * .125f, .031f, .062f, .011f, RED_WOOL);
    }
}

// Square lantern with matching tin on both faces. When close enough
// to read, build a single strip per continuous run of light.
static void nightPost(const Game *g) {
    const Save *p = &g->p;
    if ((p->area == FIELD || p->area == BELLWATER) && lettersOpen(p))
        letterBox(g);
    if ((p->area != FIELD && p->area != BELLWATER) || !lightOpen(p))
        return;
    int east = p->area == BELLWATER;
    const Site *site = sites + (east ? BELLWATER_LIGHT : KETTLE_LIGHT);
    float x = site->x, z = site->z, d = dist(eye.x - x, eye.z - z);
    if (d > 43 || !inView(x, z, 3.5f))
        return;
    float y = surface(p->area, x, z);
    int tin = windowSign(p->roadLamps, east);
    bool lit = roadNight(localMinute(p));
    Color enamel = east ? 0x2c7c8d : 0xad5031;
    taper(x, y - .14f, z, .231f, .139f, .447f, 8, NIGHT_BLUE);
    box3(x, y + .27f, z, .094f, 1.16f, .094f, OAK_BEAM);
    for (int i = 0; i < 3; ++i)
        box3(x, y + .72f + .125f * i, z, .102f, .065f, .102f, i == 1 ? BUTTER : enamel);
    box3(x, y + 1.335f, z, .56f, .97f, .153f, OLD_INK);
    for (int i = -1; i <= 1; i += 2) {
        box3(x + .504f * i, y + 1.289f, z, .047f, 1.029f, .206f, BUTTER);
        box3(x, y + 1.769f + i * .54f, z, .611f, .12f, .243f, enamel);
        int mark = nv;
        box3(x + .563f * i, y + 1.407f, z, .021f, .816f, .093f, PORRIDGE);
        if (lit)
            aglow(mark);
    }
    taper(x, y + 2.417f, z, .659f, .159f, .338f, 4, enamel);
    taper(x, y + 2.728f, z, .117f, .014f, .213f, 6, BUTTER);
    if (d < 26 && tin) {
        int first = nv;
        windowPrint(tin, x, y + 2.246f, z + (eye.z >= z ? .161f : -.161f), .078f, lit ? PORRIDGE : BUTTER);
        if (lit)
            aglow(first);
    } else if (!tin) {
        box3(x, y + 1.533f, z, .314f, .563f, .166f, PORRIDGE);
        for (int i = 0; i < 3; ++i)
            box3(x, y + 1.842f + .074f * i, z, .192f, .023f, .175f, OLD_INK);
        box3(x, y + 1.618f, z, .072f, .139f, .18f, RED_WOOL);
        // Tie the letter on with the same wool the drivers followed.
        // From Hettie's road the player sees the thin edge of the tin.
        // The two tails hang beyond it, clear of the glass on both sides.
        box3(x, y + 2.176f, z, .595f, .104f, .228f, RED_WOOL);
        box3(x, y + 2.121f, z, .081f, .203f, .236f, BUTTER);
        for (int i = -1; i <= 1; i += 2) {
            box3(x + i * .637f, y + 1.778f, z, .068f, .51f, .216f, RED_WOOL);
            box3(x + i * .637f, y + 1.844f, z, .073f, .061f, .221f, BUTTER);
        }
    }
    if (lightDriver(p, east) >= 0 && d < 28) {
        float a = x + RUFUS_SEAT, b = surface(p->area, a, z);
        box3(a, b, z, .303f, .459f, .273f, OAK_BEAM);
        box3(a, b + .36f, z, .336f, .135f, .302f, enamel);
        figure(g, nightDrivers[1], (V){a, b, z}, -2.28f, 0, 7062);
        porchLight(a + .337f, b, z - .371f, .174f, lit);
    }
}

void slateRoad(const Game *g) {
    nightPost(g);
    if (g->p.area != FIELD)
        return;
    float t = g->poseTime * DT;
    int n = cartsHome(g->p.lateCart);
    float x = AVIS_CAMP_X + 1.04f, z = AVIS_CAMP_Z;
    if (dist(eye.x - x, eye.z - z) < 40 && inView(x, z, 3))
        soup(g, x, z, t);
    x = AVIS_MITT_X + .66f;
    z = AVIS_MITT_Z;
    if (dist(eye.x - x, eye.z - z) < 33 && inView(x, z, 2))
        redWool(x, z, n > 0, t);
    x = AVIS_GATE_X + .86f;
    z = AVIS_GATE_Z;
    if (dist(eye.x - x, eye.z - z) > 52 || !inView(x, z, 4))
        return;
    float y = surface(FIELD, x, z);
    for (int i = -1; i <= 1; i += 2) {
        float a = z + i * 1.57f;
        float bottom = surface(FIELD, x, a) - .37f;
        box3(x, bottom, a, .234f, y + 3.1f - bottom, .22f, OAK_BEAM);
        for (int j = 0; j < 3; ++j)
            box3(x, y + .38f + j * .29f, a, .239f, .147f, .225f, j < n ? BUTTER : RED_WOOL);
        limb((V){x, y + 2.61f, a + i * .46f}, (V){x, y + 3.65f, z}, .218f, .196f, 6, RED_WOOL);
        porchLight(x, y + 3.12f, a, .175f, n == 3 || i < 0);
    }
    box3(x, y + 2.49f, z, .25f, .29f, 1.89f, RED_WOOL);
    if (n < NIGHT_CARTS) {
        box3(x, y + 1.406f, z + 1.57f, .267f, .963f, .408f, RED_WOOL);
        for (int i = -1; i <= 1; i += 2) {
            box3(x + .27f * i, y + 1.831f, z + 1.57f, .023f, .391f, .057f, PORRIDGE);
            box3(x + .27f * i, y + 1.594f, z + 1.57f, .023f, .127f, .062f, PORRIDGE);
        }
    }
}

// A white causeway overhead and a pair of boots on blue scree below.
// Colour the shared corners rather than putting coplanar ruts on top.
static Color scree(float x, float z) {
    float trail = fabsf(x + 1.32f * sinf(.37f * z));
    if (z < SLATE_LINE)
        trail = fminf(trail, fminf(fabsf(z + 15.5f), fabsf(x + 10.5f) + .5f));
    float fleck = .5f + .285f * sinf(.82f * x + .49f * z) + .19f * cosf(.31f * x - .96f * z);
    Color stone = blend(0x37405a, 0x646e86, fleck);
    return blend(stone, z < SLATE_LINE ? 0xb28663 : 0x858195, clamp((3.14f - trail) * .34f, 0, 1));
}
static void battlement(float x, float z) {
    taper(x, 0, z, SLATE_RADIUS, .83f, .47f, 8, NIGHT_BLUE);
    taper(x, .47f, z, .764f, .587f, 2.45f, 8, FLINT);
    taper(x, 2.92f, z, .79f, .866f, .36f, 8, NIGHT_BLUE);
    taper(x, 3.28f, z, .85f, .576f, .231f, 8, 0x93a6bb);
    for (int row = 0; row < 2; row++)
        taper(x, 1.12f + row * .42f, z, .783f - row * .03f, .774f - row * .03f, .213f, 8, BUTTER);
    for (int i = -1; i <= 1; i += 2) {
        box3(x, 1.053f, z + i * .718f, .048f, .74f, .087f, OAK_BEAM);
        box3(x + .18f, 1.053f, z + i * .71f, .048f, .74f, .086f, OAK_BEAM);
        box3(x - .18f, 1.053f, z + i * .71f, .048f, .74f, .086f, OAK_BEAM);
    }
    dais(x, .021f, z, 1.45f, .134f, 18, 0xd3bf86);
}

#define SLATE_BRIDGE (-23.1f)
#define SLATE_BOARD 3.52f
static void overpass(void) {
    // Road and shutter rail. Leave the gap underneath the span clear
    // of the exit, even for a companion waiting by the steps.
    box3(0, 2.84f, SLATE_BRIDGE, 24, SLATE_BOARD - 2.84f, 1.76f, NIGHT_BLUE);
    box3(0, 3.216f, SLATE_BRIDGE, 24.08f, .19f, 1.83f, 0xb59170);
    for (int i = -1; i <= 1; i += 2) {
        for (int k = 0; k < 4; ++k) {
            float x = i * (2.46f + 4.16f * k);
            box3(x, -.085f, SLATE_BRIDGE, .58f, 2.946f, 1.88f, FLINT);
            for (int j = 0; j < 3; ++j)
                box3(x, 1.87f + j * .31f, SLATE_BRIDGE, .75f + j * .31f, .31f, 1.81f, FLINT);
            box3(x, SLATE_BOARD, SLATE_BRIDGE - 1.52f, .129f, 3.61f, .14f, OAK_BEAM);
            limb((V){x, 5.91f, SLATE_BRIDGE - 1.52f}, (V){x, 7.116f, SLATE_BRIDGE + 1.29f},
                 .129f, .097f, 5, OAK_BEAM);
        }
        // A black tunnel disappears behind the rock on either side.
        float x = i * 17.62f;
        box3(x, -.12f, SLATE_BRIDGE, 2.18f, 7.47f, 2.28f, NIGHT_BLUE);
        box3(x - i * 2.187f, SLATE_BOARD, SLATE_BRIDGE, .012f, 2.97f, 1.42f, OLD_INK);
        box3(i * 1.64f, -.29f, -21.41f, .22f, 3.063f, .273f, OAK_BEAM);
        porchLight(i * 1.64f, 1.54f, -21.045f, .235f, true);
    }
    box3(0, -.46f, -24.76f, 2.54f, 3.32f, .136f, OLD_INK);
    box3(0, 2.515f, -21.386f, 1.91f, .289f, .35f, RED_WOOL);
    box3(0, 6.91f, SLATE_BRIDGE + 1.18f, 15.69f, .174f, .171f, OAK_BEAM);
}

void slateRoom(void) {
    for (int z = -25; z < 23; ++z)
        for (int x = -17; x < 17; ++x)
            quad3((V){x, 0, z}, (V){x + 1, 0, z}, (V){x + 1, 0, z + 1}, (V){x, 0, z + 1},
                  scree(x, z), scree(x + 1, z), scree(x + 1, z + 1), scree(x, z + 1));
    // The cliff closes to the north. Leave headroom for the approach
    // camera behind the traveler, particularly by the southern rack.
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 15; i++) {
            float z = i * 3.14f - 20;
            float peak = 5.54f + (i * 11 % 7);
            boulder(side * 21.4f, -1, z, 4.61f, peak, i & 1 ? NIGHT_BLUE : FLINT, 127 + i);
            if (i % 3 != 2)
                woodBeyond(side * (17.29f + (i % 3)), z, .304f, peak + .318f, i + 23);
        }
        for (int j = 0; j < 6; ++j) {
            float x = side * (1.82f + j * 3.26f);
            boulder(x, -1.2f, 26.2f, 4.916f, 5.8f + .74f * j, FLINT, 94 + j);
            woodBeyond(x + 1.21f, 22.83f, .29f, 3.25f + j, 16 + j);
            boulder(x, -1.23f, -31, 5.977f, 10.39f + 2.9f * sinf(x), NIGHT_BLUE, 103 + j);
        }
        battlement(side * SLATE_POST_X, SLATE_POST_Z);
        box3(0, .021f, SLATE_LINE + .189f * side, 16.19f, .018f, .045f, 0x573327);
    }
    int start = nv;
    box3(0, .016f, SLATE_LINE, 16.1f, .022f, .128f, BUTTER);
    aglow(start);
    overpass();
    box3(3.5f, 0, -11.63f, .098f, 1.62f, .083f, OAK_BEAM);
    box3(3.5f, .757f, -11.63f, .623f, .975f, .119f, RED_WOOL);
    for (int i = -1; i <= 1; i += 2) {
        box3(3.5f, 1.16f, -11.63f + i * .127f, .073f, .407f, .023f, PORRIDGE);
        box3(3.5f, .926f, -11.63f + i * .127f, .071f, .138f, .023f, PORRIDGE);
    }
    woodLamp(4.22f, -17.86f, 2.19f);
    for (int i = 0; i < 3; i++) {
        float x = sites[FIRST_MARKER + i].x, z = i == 2 ? -19.24f : -11.83f;
        box3(x, 0, z, .446f, 1.42f, .314f, OLD_INK);
        box3(x, 1.411f, z, .463f, .098f, .324f, FLINT);
        for (int k = -i; k <= i; k += 2)
            for (int side = -1; side <= 1; side += 2)
                box3(x + k * .127f, .566f, z + .318f * side, .043f, .61f, .022f, PORRIDGE);
    }
    // Three sliding rows of five apertures on the rack.
    box3(-5.5f, 0, -19.38f, 1.11f, 1.79f, .361f, OAK_BEAM);
    box3(-5.5f, .316f, -19.38f, .993f, 1.316f, .382f, OLD_INK);
}

static void wagon(const Game *g, int i, float x) {
    float y = SLATE_BOARD, z = SLATE_BRIDGE, turn = x / .462f;
    float bed = y + .766f + .018f * cosf(2 * turn);
    Color paint = (Color[]){RED_WOOL, 0x3985a7, 0x5aad92}[i];
    box3(x, bed - .19f, z, 1.341f, .18f, .723f, OAK_BEAM);
    box3(x, bed, z, 1.28f, .472f, .703f, paint);
    box3(x, bed + .469f, z, 1.311f, .08f, .729f, BUTTER);
    for (int sign = -1; sign <= 1; sign += 2) {
        for (int side = -1; side <= 1; side += 2) {
            float u = x + sign * .891f, v = z + side * .782f;
            wheel((V){u, y + .462f, v}, .462f, .089f, 12, OAK_BEAM);
            for (int j = 0; j < 3; ++j) {
                float a = turn + j * PI / 3;
                float dx = .408f * sinf(a), dy = .408f * cosf(a);
                limb((V){u + dx, y + .462f + dy, v}, (V){u - dx, y + .462f - dy, v},
                     .054f, .054f, 4, PORRIDGE);
            }
        }
        box3(x - 1.03f, bed + .51f, z + sign * .53f, .056f, 1.41f, .053f, OAK_BEAM);
    }
    // One lamp on Dinah's cart, two on Rufus's. Avis keeps the high one.
    box3(x - .703f, bed + .44f, z, .51f, .721f, .505f, 0x96683f);
    porchLight(x - 1.03f, bed + 1.881f, z + .53f, i == 2 ? .326f : .218f, true);
    if (i == 1)
        porchLight(x - 1.03f, bed + 1.881f, z - .53f, .218f, true);
    figure(g, nightDrivers[i], (V){x + .649f, bed + .115f, z}, PI / 2, 0, 7061 + i);
}

static void cover(const Game *g) {
    const Patrol *t = &g->patrol;
    float z = SLATE_COVER_Z;
    for (int i = 0; i < HORN_BEATS; i++) {
        float x = coverHere(i);
        bool ready = i == t->covered;
        Color hue = ready ? coverReady(g) ? CHALK_LINE : BUTTER : i < t->covered ? 0x498992 : 0x767992;
        dais(x, .039f, z, SLATE_COVER_R, ready ? .18f : .077f, 25, hue);
        if (!ready)
            continue;
        // A shield in chalk even in the absence of music or colour.
        quad((V){x - .68f, .044f, z + .71f}, (V){x + .68f, .044f, z + .71f},
             (V){x + .609f, .044f, z - .157f}, (V){x - .609f, .044f, z - .157f}, hue);
        tri((V){x - .609f, .044f, z - .157f}, (V){x + .609f, .044f, z - .157f},
            (V){x, .044f, z - .82f}, hue);
        if (t->engaged && !t->grace && t->stones < STONE_BEAT) {
            float left = t->stones / (float)STONE_BEAT;
            dais(x, .061f, z, .23f + left * 1.29f, .104f, 19, PORRIDGE);
            for (int j = -1; j <= 1; ++j) {
                float h = left * (2 - left) * 6.49f;
                float u = x + .876f * j + .48f * left;
                taper(u, h, z + j * .47f, .153f, .294f, .26f, 5, OLD_INK);
                taper(u, h + .26f, z + j * .47f, .294f, .11f, .35f, 5, FLINT);
            }
        }
    }
}

static void chord(const Game *g) {
    const Enemy *ram = &g->enemy[RAM_FOE], *bell = &g->enemy[BELL_FOE];
    const Patrol *t = &g->patrol;
    if (t->ringing) {
        float step = windUp(bell), x = bell->x, z = bell->z;
        dais(x, .037f, z, 1.48f - .623f * step, .121f, 22, BUTTER);
        // The transfer follows the support cast. The broken note
        // leaves neither a line nor an invisible barrier behind.
        for (int k = 0; k < 13; k++) {
            float a = (k + fmodf(8 * step, 1)) / 13.f;
            float h = 1.48f - .34f * a + 1.81f * sinf(a * PI);
            taper(x + a * (ram->x - x), h, z + a * (ram->z - z),
                  .058f, .097f, .208f, 4, a < step ? PORRIDGE : BUTTER);
        }
    }
    if (t->wall && !t->cracked) {
        for (int i = 0; i < 9; ++i) {
            float angle = (g->poseTime % 360) * (PI / 180) + i * 2 * PI / 9;
            float x = ram->x + sinf(angle) * 1.18f, z = ram->z + cosf(angle) * 1.18f;
            taper(x, .32f, z, .101f, .026f, .86f, 5, BUTTER);
        }
    }
    if (t->cracked && ram->hp > 0)
        dais(ram->x, .078f, ram->z, 1.24f, .168f, 21, CHALK_LINE);
}

void slateScene(const Game *g) {
    unsigned k = g->p.lateCart;
    int n = cartsHome(k);
    const Patrol *t = &g->patrol;
    lampPool(TOLL_CUT, 4.23f, -17.86f, 1.98f, 131);
    for (int i = 0; i < 3; ++i) {
        float x = sites[FIRST_MARKER + i].x, z = i == 2 ? -19.24f : -11.83f;
        bool copied = k & (AVIS_STONE << i);
        taper(x, 1.511f, z, .25f, .184f, .152f, 6, copied ? CHALK_LINE : BUTTER);
        if (copied)
            dais(x, .013f, z, .854f, .066f, 14, CHALK_LINE);
        porchLight(-6.269f + i * .76f, 1.792f, -19.38f, .158f, n > i);
        if (n == NIGHT_CARTS)
            box3(3.5f + (i - 1) * .28f, .237f, -11.728f, .052f, .39f, .018f, PORRIDGE);
        for (int j = 0; j < 5; j++) {
            bool shifted = g->page == HAUL_PAGE && g->haul.mode == SHELTER_PINS;
            int holes = shelterHoles(n, i, shifted ? g->haul.turn[i] : 0);
            box3(-6.242f + j * .371f, 1.25f - i * .409f, -18.973f, .143f, .292f, .038f,
                 n == NIGHT_CARTS ? CHALK_LINE : holes & (1 << j) ? OLD_INK : 0xce8a46);
        }
        // Each time a sheltered cart passes, its plank stays in place.
        if (passengerRoute(k, i) == VIA_SHELTER)
            box3(0, 7.088f + .031f * i, SLATE_BRIDGE - 1.17f + i * 1.02f, 15.57f, .094f, .502f,
                 i == 1 ? 0x92614e : OAK_BEAM);
    }
    if (t->wheels && n > 0) {
        float x = 35.8f * (.5f - t->wheels / (float)PASS_CART);
        if (inView(x, SLATE_BRIDGE, 3.12f))
            wagon(g, n - 1, x);
    } else if (n == 2)
        cover(g);
    else if (t->engaged)
        chord(g);
}
