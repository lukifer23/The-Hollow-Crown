#include "fireworks.h"

// The high walk stops outside the black tower. Its windows are tally
// marks. The warm square in the rope loft is always a separate light.
enum {
    BLUE_ASH = 0x343454,
    FROST_EDGE = 0xb8bcd9,
    COLD_SLATE = 0x27233d,
    COPPER_WIRE = 0xb96042,
    FIERY_WAX = 0xb93536,
    UPPER_BRASS = 0xe4ac61,
    PAPER_CREAM = 0xfaddac,
    SLEEPING = 0x52608d
};
static void archWire(Face f, Color c) {
    lancet(&f, 0, 0, .211f, 1.08f, 2.24f, true, COLD_SLATE);
    archBand(&f, 0, 2.23f, .261f, 1.09f, .164f, true, c);
    for (int side = -1; side <= 1; side += 2) {
        slab(&f, side * 1.161f, 0, .3f, .094f, 2.31f, .133f, c);
        slab(&f, side * 1.161f, 1.526f, .36f, .148f, .119f, .213f, PAPER_CREAM);
    }
    for (int i = 0; i < 3; i++)
        slab(&f, 0, .01f + .055f * i, .55f - .08f * i, 1.12f, .055f, .39f - .12f * i,
             i == 2 ? c : BLUE_ASH);
}
static void markerLamp(float x, float z) {
#if defined(__APPLE__)
    dfInteriorFixture(x,1.46f,z,3.85f,HONEYED,.96f,.38f);
#endif
    box3(x, .012f, z, .167f, 1.34f, .174f, BLUE_ASH);
    box3(x, 1.14f, z, .198f, .087f, .209f, UPPER_BRASS);
    box3(x, 1.34f, z, .112f, .268f, .112f, HONEYED);
    limb((V){x, 1.61f, z}, (V){x, 1.848f, z}, .221f, .026f, 5, COLD_SLATE);
}
static void district(void) {
    // One skyline, drawn only in this room. The roofs recede behind
    // the gallery rail. Never use the resident model for a lit window.
    for (int i = -6; i <= 6; i++) {
        float x = i * 4.62f, z = 29.8f + (i & 1) * 2.14f;
        float high = 1.45f + ((31 + i) * 17 % 7) * .57f;
        Color tint = i % 2 ? 0x4b405e : 0x574063;
        box3(x, -2, z, 2.32f, high + 2, 1.37f, tint);
        Face f = {x, z - 1.397f, 0, -1};
        gable(&f, 0, high, 2.253f, 1.126f, 2.84f, tint, 0x767a9d, BLUE_ASH);
        box3(x - 1.31f, high, z, .236f, 2.249f, .342f, COLD_SLATE);
        box3(x - 1.31f, high + 2.23f, z, .332f, .14f, .423f, FROST_EDGE);
        for (int n = -1; n <= 1; n++)
            plate(&f, 1.166f * n, high - 1.12f, .016f, .239f, .63f,
                  (n + 3 * i) % 4 ? SLEEPING : 0xea9d63);
    }
    // The tower stands above the farther bank.
    box3(5.67f, 0, 38, 3.06f, 17.61f, 3.24f, 0x211b35);
    for (int j = -1; j <= 1; j += 2) {
        float x = 5.67f + j * 3.05f;
        box3(x, 0, 34.86f, .466f, 18.89f, .512f, COLD_SLATE);
        box3(x, 18.81f, 34.86f, .591f, .33f, .654f, FROST_EDGE);
        limb((V){x, 19, 34.86f}, (V){x, 23.4f, 34.86f}, .916f, .055f, 5, 0x251931);
    }
    // Snow catches on four projecting sills. Count them even when
    // the shutoff is dark and the only light is from the loft.
    for (int i = 0; i < 4; i++) {
        float y = 6.02f + 2.78f * i;
        lancet(&(Face){5.67f, 34.75f, 0, -1}, 0, y, .023f, .638f, 1.01f, true, 0x080c1e);
        box3(5.67f, y - .223f, 34.523f, 1.03f, .182f, .26f, 0x504164);
        box3(5.67f, y - .049f, 34.49f, 1.043f, .061f, .276f, FROST_EDGE);
        for (int j = -1; j <= 1; j += 2) {
            float x = 5.67f + j * 3.05f;
            box3(x, y - .372f, 34.76f, .591f, .38f, .592f, 0x504164);
            box3(x, y, 34.76f, .603f, .083f, .628f, FROST_EDGE);
            box3(x, y + .084f, 34.321f, .119f, 2.32f, .103f, 0x5e506a);
        }
    }
    // The smaller roof is the only one with a pulley on its gable.
    Face loft = {-4.91f, 17.41f, 0, -1};
    slab(&loft, 0, -1, -1.2f, 2.79f, 5.8f, 1.18f, 0x74414e);
    gable(&loft, 0, 4.72f, 2.83f, 1.922f, 2.71f, 0x66384a, FROST_EDGE, COLD_SLATE);
    for (int s = -1; s <= 1; s += 2) {
        slab(&loft, 2.5f * s, -1, .032f, .155f, 5.77f, .131f, 0x372339);
        slab(&loft, 1.303f * s, 2.52f, .061f, .354f, 1.826f, .155f, 0x944233);
        slab(&loft, 1.303f * s, 2.697f, .213f, .368f, .102f, .043f, UPPER_BRASS);
    }
    slab(&loft, 0, 2.354f, .085f, .987f, 2.048f, .121f, COLD_SLATE);
    slab(&loft, 0, 2.257f, .228f, 1.19f, .182f, .187f, FROST_EDGE);
    slab(&loft, 0, 5.47f, .431f, .107f, .17f, .511f, UPPER_BRASS);
    linkBeam((V){-4.92f, 5.38f, 16.629f}, (V){-4.92f, 5.38f, 16.324f}, .282f, .282f, 9, 0xb67139);
    for (int s = -1; s <= 1; s += 2)
        box3(-4.92f + s * .212f, 1.81f, 16.49f, .027f, 3.623f, .032f, 0xf0bc7f);
}
static void highWalk(void) {
    // A ring of fabric sky above the snow wall, with the last light of day at its foot.
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, 42, 48);
        float width = side < 2 ? 48 : 42;
        slab(&f, 0, -12, 0, width, 63, .07f, 0x242443);
        for (int i = 0; i < 6; i++) {
            const Color layers[] = {0xad666f, 0x8e5267, 0x704664, 0x53395b, 0x42325c, 0x352c51};
            plate(&f, 0, 2.87f * i, .086f, width, 2.89f, layers[i]);
        }
        for (int n = 0; n < 14; n++) {
            float u = (n - 6.5f) * .14f * width;
            float h = (n * 17 + 7 * side) % 8 + 2;
            tri(upon(&f, u - 5, 0, .32f), upon(&f, u + 4, 0, .32f), upon(&f, u + .8f, h, .32f),
                0x393252);
            plate(&f, u, 13 + (n * 11 + 5 * side) % 17, .16f, .064f, .126f, FROST_EDGE);
        }
    }
    box3(0, 50, 0, 43, 1, 49, 0x242443);
    district();
    box3(0, -.501f, 0, 9, .5f, 14, 0x58516a);
    flagstones(9, 14, 1.889f, 0x665065, 73, 99, 99);
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, 9, 14);
        float w = side < 2 ? 14 : 9;
        slab(&f, 0, -.24f, 0, w, .62f, .232f, COLD_SLATE);
        slab(&f, 0, 1.008f, 0, w, .114f, .22f, UPPER_BRASS);
        for (int i = -9; i <= 9; i++)
            slab(&f, i * w / 9, .24f, 0, .064f, .82f, .062f, BLUE_ASH);
        for (int j = -1; j <= 1; j += 2) {
            V v = upon(&f, j * w * .66f, 0, .113f);
            markerLamp(v.x, v.z);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 5.36f;
        box3(x, 0, 1.63f, .71f, 1.147f, .369f, 0x594053);
        box3(x, 1.11f, 1.63f, 1.04f, .131f, .51f, UPPER_BRASS);
        box3(x, 1.24f, 1.63f, .69f, .038f, .403f, s < 0 ? FROST_EDGE : PAPER_CREAM);
        if (s < 0)
            furnaceRing((V){x, 1.577f, 1.59f}, .379f, .01f, COPPER_WIRE, 8);
        else
            for (int j = 0; j < 4; j++)
                box3(x + (j - 1.5f) * .289f, 1.276f, 1.51f, .075f, .097f + j * .116f, .105f,
                     COLD_SLATE);
        box3(1.646f * s, .028f, -2.2f, .042f, .016f, 8.32f, UPPER_BRASS);
        box3(1.793f * s, .028f, -2.2f, .082f, .016f, 8.32f, 0x9a4344);
        box3(s * 4.8f, 0, -7.41f, .266f, 5.748f, .286f, BLUE_ASH);
        for (int j = 0; j < 3; j++)
            box3(s * 4.8f, .8f + j * 2.18f, -7.41f, .298f, .143f, .311f, UPPER_BRASS);
        linkBeam((V){s * 4.8f, 5.72f, -7.41f}, (V){0, 8.411f, -7.41f}, .321f, .21f, 6, BLUE_ASH);
    }
    box3(0, 0, -13.962f, 2.79f, 5.09f, .413f, BLUE_ASH);
    archWire((Face){0, -13.6f, 0, 1}, UPPER_BRASS);
}
static void relayDown(void) {
    box3(0, -.49f, 0, 10, .462f, 13, 0x684a4d);
    flagstones(10, 13, 1.75f, 0x724f4a, 318, 99, 99);
    barrelVault(10, 13, 5.53f, 3.45f, 5, COLD_SLATE, 0x754453, false);
    const Lining wall = {0x63404c, 0x452e43, 0xad604b, UPPER_BRASS};
    for (int i = 0; i < 4; i++) {
        Face f = inside(i, 10, 13);
        linedWall(&f, i < 2 ? 13 : 10, 5.72f, 6, 0, &wall);
        if (i < 2)
            for (int j = -2; j <= 2; j++) {
                float x = j * 4.99f;
                slab(&f, x, 0, .288f, .263f, 5.601f, .218f, PIPE_DARK);
                for (int b = 0; b < 4; b++)
                    slab(&f, x, .853f + 1.123f * b, .333f, .316f, .126f, .263f, UPPER_BRASS);
                if (j < 2) {
                    lancet(&f, x + 2.47f, 1.365f, .202f, .788f, 1.668f, true, 0xf99e59);
#if defined(__APPLE__)
                    V at=upon(&f,x+2.47f,1.365f,.212f);
                    dfInteriorWindow(at.x,at.y,at.z,f.nx,f.nz,.788f,1.668f,DFPointed,0xf99e59);
#endif
                    plate(&f, x + 2.47f, 1.864f, .296f, .81f, .073f, 0x674649);
                    plate(&f, x + 2.47f, 1.364f, .329f, .048f, 2.42f, 0x674649);
                }
            }
    }
    archWire(inside(SOUTH_WALL, 10, 13), 0x8fbed6);
    archWire(inside(NORTH_WALL, 10, 13), UPPER_BRASS);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * 5.756f;
        box3(x, 0, -6.21f, 1.017f, .922f, .53f, 0x432936);
        box3(x, .892f, -6.21f, 1.229f, .15f, .749f, 0xb5714b);
        box3(side * 2.455f, .012f, 0, .093f, .017f, 10.694f, side < 0 ? 0xb75743 : UPPER_BRASS);
        for (int j = 0; j < 4; j++) {
            float z = -9.84f + 6.57f * j;
            box3(side * 2.455f, .033f, z, .156f, .024f, .27f, FROST_EDGE);
        }
        box3(side * 1.41f, 0, 12.203f, .097f, 5.887f, .12f, COPPER_WIRE);
    }
    box3(-5.77f, 1.03f, -6.07f, .82f, .086f, .29f, 0x773a38);
    box3(-5.77f, 1.337f, -6.06f, .497f, .598f, .052f, PAPER_CREAM);
    // The folded corners and the copy stay on the board after the letter goes up.
    for (int s = -1; s <= 1; s += 2)
        linkBeam((V){-5.77f + s * .46f, 1.908f, -6.118f}, (V){-5.77f, 1.561f, -6.118f}, .011f,
                 .009f, 5, 0xb77d5e);
    for (int s = -1; s <= 1; s += 2)
        linkBeam((V){-5.77f, 1.91f, -6.023f}, (V){-5.77f + s * 4.17f, 5.526f, -6.023f}, .033f,
                 .046f, 5, UPPER_BRASS);
    for (int i = 0; i < 6; i++)
        box3(5.344f + (i % 3) * .428f, 1.041f + (i / 3) * .219f, -6.344f, .19f, .196f, .382f,
             i == 2 ? HOT_EDGE : 0xad5041);
    box3(-5.82f, 0, 7, 1.202f, 2.31f, .347f, COLD_SLATE);
    box3(-5.82f, 2.305f, 7, 1.391f, .187f, .421f, UPPER_BRASS);
    for (int side = -1; side <= 1; side += 2) {
        float x = -5.82f + side * .527f;
        box3(x, 1.927f, 6.519f, .073f, .093f, .172f, UPPER_BRASS);
        box3(x, .499f, 6.644f, .381f, .227f, .048f, PAPER_CREAM);
    }
    box3(0, 0, .12f, 1.479f, .956f, .753f, COLD_SLATE);
    box3(0, .907f, .12f, 1.654f, .111f, .842f, UPPER_BRASS);
    for (int i = 0; i < 4; i++) {
        float x = (i - 1.5f) * .766f;
        box3(x, 1.014f, .311f, .309f, .604f, .33f, 0x753a42);
        if (i != 3) {
            Face f = {x, -.017f, 0, -1};
            // Including both eaves the model has to fit one .766 m bay.
            gable(&f, 0, 1.631f, .116f, .261f, .7f, 0x763f32, 0x542739, 0xd59b5a);
            box3(x + .206f, 1.625f, .394f, .031f, .348f, .048f, UPPER_BRASS);
        } else {
            box3(x, 1.581f, .194f, .324f, .075f, .351f, UPPER_BRASS);
            box3(x, 1.037f, .194f, .056f, .58f, .371f, UPPER_BRASS);
        }
    }
}
void relayRoom(int area) {
    if (area == HIGH_WALK)
        highWalk();
    else
        relayDown();
}
static void windowOfSivren(const Game *g) {
    unsigned k = g->p.audience;
    bool close = g->page == AUDIENCE_PAGE && g->audience.mode == VESKA_LIGHTS;
    int t = close ? g->audience.age - POINT_TO_LOFT : 100;
    bool lit =
        ((k & LIT_LOFT) || veskaAnswer(k) == SEALED_REPLY) && t >= LOFT_CATCHES - POINT_TO_LOFT;
    for (int i = 0; i < 4; i++) {
        float y = 6.008f + 2.78f * i;
        bool open = g->p.palace & FAMILY_FIRE ? (i < 2 && (g->p.palace & WATCHED_FIRE))
                                               : close ? t < 9 + 4 * i : !lit;
        lancet(&(Face){5.67f, 34.65f, 0, -1}, 0, y, .066f, .53f, .914f, true,
               open ? 0xffad5b : 0x313551);
    }
    // From the walk the cable tells the story without the caption.
    // Coiled on the old cleats, or taut beside each of the two locks.
    bool divided = g->p.palace & STREET_FIRES;
    for (int j = -1; j <= 1; j += 2) {
        float x = 5.67f + j * 1.87f;
        box3(x, 12.19f, 34.39f, .464f, .154f, .384f, UPPER_BRASS);
        if (!divided) {
            box3(x, 3.94f, 34.11f, .057f, 12.74f, .055f, 0xb98b67);
            if (g->p.palace & WATCHED_FIRE) {
                float y = j < 0 ? 6.25f : 9.03f;
                box3(x, y, 34.07f, .294f, .71f, .178f, UPPER_BRASS);
                box3(x, y + .246f, 33.861f, .061f, .239f, .036f, BLUE_ASH);
            }
        } else {
            for (int n = 0; n < 2; n++) {
                float u = x + n * .115f, y = 10.28f - n * 1.08f;
                for (int s = -1; s <= 1; s += 2)
                    box3(u + s * .244f, y, 34.09f - n * .1f, .056f, 12.4f - y, .051f, 0xd39564);
                box3(u, y, 34.09f - n * .1f, .252f, .091f, .05f, 0xd39564);
            }
        }
    }
    Face loft = {-4.91f, 17.41f, 0, -1};
    Color glow = lit ? (t < 30 ? 0xffedb6 : 0xffb550) : SLEEPING;
    for (int s = -1; s <= 1; s += 2) {
        slab(&loft, s * .9f, 2.531f, .267f, .083f, 1.72f, .084f, lit ? 0xdf6b32 : BLUE_ASH);
        for (int j = 0; j < 2; j++)
            plate(&loft, .412f * s, 2.592f + j * .782f, .222f, .341f, .691f, glow);
    }
    if (g->p.palace & STREET_FIRES) {
        // A Face only has four cardinal directions. Turn each whole
        // panel (including its crossbars) on the outer edge of the jamb.
        slab(&loft, 0, 2.497f, .294f, .038f, 1.654f, .046f, 0xffefc7);
        for (int s = -1; s <= 1; s += 2) {
            float x = loft.x + s * .964f, z = loft.z - .37f;
            int first = nv;
            box3(x + s * .364f, 2.552f, z, .37f, 1.61f, .041f, 0x49969a);
            for (int j = 0; j < 2; j++)
                box3(x + s * .364f, 2.773f + j * 1.066f, z - .053f, .362f, .083f, .026f, 0x244358);
            float c = s < 0 ? .96f : .8f, sn = s < 0 ? -.28f : .6f;
            for (int i = first; i < nv; i++) {
                float dx = verts[i].x - x, dz = verts[i].z - z;
                verts[i].x = x + c * dx + sn * dz;
                verts[i].z = z - sn * dx + c * dz;
            }
        }
    }
    if (lit) {
        // A boy at the sill. It matters which house the Keeper means.
        float rise = clamp((t - 20) / 24.f, 0, 1);
        slab(&loft, .395f, 2.461f, .356f, .169f, .563f * rise + .012f, .066f, 0x492c40);
        ball((V){-5.304f, 2.473f + .72f * rise, 17.026f}, .214f, 0x462837);
        if (rise > .4f)
            linkBeam((V){-5.44f, 2.47f + .434f * rise, 17.01f},
                     (V){-5.57f, 2.51f + .682f * rise, 17.028f}, .06f, .052f, 5, 0x402641);
    }
}
static void keyBlank(float x, Color c) {
    float z = 6.459f;
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4, b = a + PI / 4;
        linkBeam((V){x + .21f * sinf(a), 1.748f + .215f * cosf(a), z},
                 (V){x + .21f * sinf(b), 1.748f + .215f * cosf(b), z}, .046f, .045f, 5, c);
    }
    box3(x, .898f, z, .048f, .68f, .044f, c);
    for (int i = 0; i < 2; i++)
        box3(x + .085f, .92f + i * .146f, z, .129f, .071f, .049f, c);
}
static void relayTells(const Game *g) {
    unsigned k = g->p.audience;
    if (veskaAnswer(k)) {
        for (int i = 0; i < 4; i++)
            box3(-5.85f, 1.382f + .071f * i, -6.119f, .24f - (i % 2) * .063f, .022f, .005f,
                 BLUE_ASH);
        box3(-5.403f, 1.45f, -6.119f, .041f, .109f, .005f, FIERY_WAX);
    } else {
        box3(-5.77f, 1.34f, -6.142f, .079f, .59f, .012f, FIERY_WAX);
        limb((V){-5.77f, 1.605f, -6.13f}, (V){-5.77f, 1.605f, -6.228f}, .151f, .132f, 9, 0xad2d37);
        box3(-5.77f, 1.546f, -6.235f, .055f, .089f, .005f, UPPER_BRASS);
        for (int i = -1; i <= 1; i++)
            box3(-5.77f + i * .041f, 1.621f, -6.235f, .014f, .055f, .005f, UPPER_BRASS);
    }
    keyBlank(-6.347f, UPPER_BRASS);
    if (k & ON_THE_STREET)
        keyBlank(-5.293f, FROTH);
    else if (k & OATH_MADE)
        for (int i = 0; i < 2; i++) {
            box3(-5.293f, 1.284f + i * .269f, 6.418f, .39f, .232f, .024f, PAPER_CREAM);
            box3(-5.292f, 1.36f + i * .269f, 6.389f, .298f, .04f, .012f, BLUE_ASH);
        }
    int turns = relayMove(k);
    bool board = g->page == AUDIENCE_PAGE && g->audience.mode == RELAY_BOARD;
    unsigned hold = heldEmbers(&g->p, turns) | (bankedBrick(k) ? BANK_COAL : 0);
    for (int i = 0; i < 4; i++) {
        int bit = 1 << i;
        float x = (i - 1.5f) * .766f;
        bool on = (hold & bit) || (turns == 4 && i != 3);
        bool seen = board && (g->audience.marks & bit);
        box3(x, 1.109f, -.044f, .182f, .368f, .037f, on ? HONEYED : BLUE_ASH);
        box3(x, 1.028f, -.251f, .221f, .044f, .186f, seen ? HOT_EDGE : 0x664452);
        if (seen)
            box3(x, 1.076f, -.253f, .133f, .108f, .134f, PAPER_CREAM);
    }
    float tick = g->poseTime * DT;
    for (int i = 0; i < 4; i++) {
        float x = (i - 1.5f) * .593f;
        box3(x, 3.624f, 12.53f, .087f, .458f, .11f, i < turns ? HONEYED : 0x603355);
    }
    for (int i = 0; i < 3; i++) {
        float t = fmodf(tick * .47f + i * .317f, 1);
        ball((V){5.61f + .38f * sinf(6 * t + i), 1.279f + 1.441f * t, -6.38f}, .062f - .04f * t,
             0xffc371);
    }
}
void relayLife(const Game *g) {
    if (g->p.area == RELAY_ROOM) {
        relayTells(g);
        if (palaceOpen(&g->p))
            palaceLife(g);
        return;
    }
    windowOfSivren(g);
    if (veskaAnswer(g->p.audience) != SEALED_REPLY || (g->p.audience & OATH_MADE)) {
        bool near = g->page == AUDIENCE_PAGE || (g->page == TALK && g->dialog == VESKA);
        figure(g, (Guest){4, 3, 4, 2, 3, NIGHTCOAT}, (V){0, 0, 4.88f}, PI + .095f, near ? 0 : 4.7f,
               VESKA);
    }
    // The snow blows towards the tower. The room itself is sheltered.
    float t = g->poseTime * DT;
    for (int i = 0; i < 35; i++) {
        float x = (i * 37 % 31) - 15, y = fmodf(111 + i * 2.37f + .64f * t, 10);
        float z = 15.29f + (i * 11 % 21) * .43f;
        x += .59f * sinf(t * .59f + i);
        tri((V){x, 10 - y, z}, (V){x + .057f, 10 - y, z}, (V){x + .026f, 10.092f - y, z},
            FROST_EDGE);
    }
}
static void frameEye(V from, V at) {
    eye = from;
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(eye.y - at.y, dist(at.x - eye.x, at.z - eye.z));
    setSightline();
}
bool audienceCamera(const Game *g) {
    bool view = g->page == AUDIENCE_PAGE;
    if (!view && g->page != TALK)
        return false;
    int a = g->p.area, mode = g->audience.mode;
    if (a == FIRST_FURNACE) {
        if (!view)
            return false;
        frameEye((V){-3.91f, 1.52f, -12.37f}, (V){-4.45f, 1.091f, -10.2f});
        furnaceLife(g);
        return true;
    }
    if (a == HIGH_WALK) {
        if ((view && mode == VESKA_LIGHTS && g->audience.age >= POINT_TO_LOFT) ||
            (!view && g->dialog == LOFT_LIGHT)) {
            frameEye((V){-3.741f, 3.601f, 10.439f}, (V){-4.09f, 2.145f, 17.2f});
        } else if (!view && g->dialog == STEAM_RULE) {
            frameEye((V){5.34f, 5.34f, 18.72f}, (V){5.67f, 7.61f, 35});
        } else {
            // This camera returns before the ordinary portrait pass.
            // Keep her eyes above the last row of answers.
            heartToHeart = true;
            frameEye((V){-.282f, 1.536f, 2.81f}, (V){0, 1.116f, 4.878f});
        }
        relayLife(g);
        return true;
    }
    if (a != RELAY_ROOM)
        return false;
    if (view && (mode == RELAY_BOARD || mode == RELAY_HELD))
        frameEye((V){.009f, 2.131f, -2.716f}, (V){0, .832f, .12f});
    else if (!view && g->dialog == TWO_KEYS)
        frameEye((V){-5.82f, 1.922f, 4.136f}, (V){-5.82f, 1.078f, 6.545f});
    else if (!view && g->dialog == STORED_BRICK)
        frameEye((V){6.207f, 1.832f, -8.638f}, (V){5.74f, .801f, -6.23f});
    else
        frameEye((V){-5.909f, 1.672f, -8.181f}, (V){-5.77f, 1.19f, -6.131f});
    relayLife(g);
    return true;
}
