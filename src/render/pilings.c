#include "trestle.h"

// The front and back streets run across the channel. The landings
// between them have their boards turned along the run of the water.
static void street(float x, float z, float half, float length, int n, bool along) {
    static const Color grain[] = {0xbf805f, 0xc78763, 0xbe7c55, 0xb57854, 0xca9266};
    for (int i = 0; i < n; i++) {
        float v = length * (2.f * i / n - 1), w = length * (2.f * (i + 1) / n - 1);
        Color c = grain[(i * 3 + (i / 7)) % COUNT(grain)];
        if (along)
            quad((V){x + v, 0, z - half}, (V){x + w, 0, z - half}, (V){x + w, 0, z + half},
                 (V){x + v, 0, z + half}, c);
        else
            quad((V){x - half, 0, z + v}, (V){x + half, 0, z + v}, (V){x + half, 0, z + w},
                 (V){x - half, 0, z + w}, c);
        if (i % 4 == 1) {
            float cut = half * ((i * 5 % 7) - 3) * .242f;
            if (along)
                quad((V){x + v, .007f, z + cut}, (V){x + w, .007f, z + cut},
                     (V){x + w, .007f, z + cut + .028f}, (V){x + v, .007f, z + cut + .028f},
                     PILE_SHADE);
            else
                quad((V){x + cut, .007f, z + v}, (V){x + cut + .035f, .007f, z + v},
                     (V){x + cut + .035f, .007f, z + w}, (V){x + cut, .007f, z + w}, PILE_SHADE);
        }
    }
}
// Each painted front stands on two black feet. Roof pitch, wall height,
// attic shutters and hanging loads vary within the same carpentry.
static void loft(Face f, int i) {
    static const Color wall[] = {0xaddaac, 0xed834c, 0xd3412f, 0x238387, 0xeaae43, 0x447996};
    float h = 4.95f + (i * 19 % 6) * .59f, r = 1.46f + .34f * (i % 4);
    Color body = wall[i % COUNT(wall)], roof = i % 3 == 0 ? TILE_RED : 0x26485f;
    for (int j = -1; j <= 1; j += 2) {
        V foot = upon(&f, j * 2.27f, -5, .09f);
        taper(foot.x, -5, foot.z, .28f, .232f, 5.8f, 6, TARRED);
        V top = upon(&f, -j * 2.26f, .7f, .09f);
        limb((V){foot.x, -2.75f, foot.z}, top, .14f, .15f, 4, PILE_BEAM);
    }
    slab(&f, 0, .68f, -2.45f, 3, h, 2.45f, body);
    slab(&f, 0, .49f, -2.324f, 3.14f, .31f, 2.7f, PILE_SHADE);
    for (int j = -1; j <= 1; j += 2) {
        plate(&f, 2.84f * j, .77f, .098f, .11f, h - .079f, PILE_CREAM);
        for (int w = 0; w < 2; w++) {
            float u = 1.59f * j, y = 1.37f + w * (h - 2.61f);
            plate(&f, u, y, .075f, .653f, 1.48f, PILE_SHADE);
            facing(&f, u, y + .105f, .106f, .51f, 1.24f,
                   (i + w + j) % 3 ? LATE_LIGHT : DEEP_ESTUARY);
            facing(&f, u, y + .086f, .119f, .058f, 1.3f, PILE_CREAM);
            facing(&f, u, y + .715f, .12f, .55f, .092f, PILE_CREAM);
            slab(&f, u, y - .082f, .147f, .764f, .17f, .24f, PILE_CREAM);
        }
    }
    float y = h + .68f;
    V peak = upon(&f, 0, y + r, .013f);
    tri(upon(&f, -3, y, .013f), peak, upon(&f, 3, y, .013f), shade(body, .81f));
    for (int s = -1; s <= 1; s += 2) {
        V edge = upon(&f, 3.47f * s, y - .26f, .49f), tip = upon(&f, 0, y + r, .49f);
        quad(edge, tip, upon(&f, 0, y + r, -5.22f), upon(&f, 3.47f * s, y - .26f, -5.22f),
             s > 0 ? roof : shade(roof, .78f));
        linkBeam(edge, tip, .119f, .117f, 4, PILE_CREAM);
    }
    slab(&f, 0, y - .69f, .151f, .42f, .81f, .21f, PILE_SHADE);
    facing(&f, 0, y - .62f, .392f, .29f, .634f, LATE_LIGHT);
    V pot = upon(&f, 1.74f, y - .34f, -2.75f);
    box3(pot.x, pot.y, pot.z, .292f, r + .52f, .33f, 0x8c4136);
    box3(pot.x, y + r + .14f, pot.z, .365f, .24f, .393f, PILE_CREAM);
    if (i % 3 == 1) {
        V p = upon(&f, 0, .753f, .36f);
        taper(p.x, p.y, p.z, .134f, .087f, h + 4.59f, 5, PILE_BEAM);
        p.y = y + 4.3f;
        tri(p, upon(&f, 2.1f, p.y - .36f, .63f), upon(&f, 0, p.y - .98f, .36f), RAG_RED);
    }
}
static void bellFrame(void) {
    float z = 5.74f;
    for (int i = -1; i <= 1; i += 2) {
        taper(i * .58f, -.1f, z, .14f, .104f, 2.52f, 7, PILE_SHADE);
        taper(i * .58f, 2.38f, z, .155f, .039f, .43f, 7, RAIL_GREEN);
        box3(i * .59f, .15f, z, .148f, .11f, .148f, PILE_CREAM);
    }
    box3(0, 2.19f, z, .878f, .19f, .155f, PILE_BEAM);
    taper(0, 1.38f, z, .414f, .25f, .662f, 12, 0xe28229);
    taper(0, 1.37f, z, .456f, .422f, .161f, 12, LATE_LIGHT);
    ball((V){0, 1.334f, z}, .117f, TARRED);
    taper(0, .581f, z, .023f, .032f, .71f, 5, TARRED);
    ball((V){0, .58f, z}, .087f, RAG_RED);
}
static void store(float x, bool blue) {
    float z = 13.12f;
    box3(x, 0, z, 1.12f, .793f, .705f, PILE_BEAM);
    for (int i = -2; i <= 2; i++)
        box3(x + .428f * i, .06f, z - .703f, .189f, .65f, .062f, PIER_HONEY);
    box3(x, .755f, z, 1.174f, .082f, .81f, TARRED);
    for (int i = -1; i <= 1; i += 2)
        taper(x + i * .972f, .72f, z + .532f, .092f, .067f, 2.34f, 6, PILE_SHADE);
    for (int i = -3; i <= 3; i++) {
        float u = x + (i - .5f) * .37f;
        Color c = i % 2 ? PILE_CREAM : blue ? PILOT_BLUE : RAG_RED;
        quad((V){u, 2.62f, z - .82f}, (V){u + .37f, 2.62f, z - .82f},
             (V){u + .37f, 3.11f, z + .74f}, (V){u, 3.11f, z + .74f}, c);
        tri((V){u, 2.62f, z - .82f}, (V){u + .37f, 2.62f, z - .82f}, (V){u + .185f, 2.4f, z - .83f},
            c);
    }
    if (blue) {
        taper(x, .836f, z, .34f, .394f, .656f, 10, PILOT_BLUE);
        taper(x, 1.451f, z, .42f, .42f, .066f, 10, PILE_CREAM);
        taper(x, 1.516f, z, .331f, .336f, .011f, 10, 0x2194ff);
        limb((V){x, 1.46f, z}, (V){x + .35f, 1.956f, z + .15f}, .058f, .051f, 5, PILE_BEAM);
    } else {
        for (int i = -1; i <= 1; i++) {
            float u = x + .526f * i;
            taper(u, .827f, z, .224f, .22f, .157f, 7, PIER_HONEY);
            taper(u, .968f, z, .171f, .166f, .53f, 8, i ? PILE_CREAM : RAG_RED);
            taper(u, 1.489f, z, .224f, .22f, .118f, 7, PIER_HONEY);
        }
    }
}
static void posts(int side) {
    for (int j = -4; j <= 4; j++) {
        float u = j * 2.49f, v = 5.125f * side;
        taper(u, -4, v, .176f, .153f, 4.85f, 7, TARRED);
        taper(u, .692f, v, .174f, .165f, .099f, 7, PIER_HONEY);
        if (j < 4) {
            V a = {u, .604f, v}, b = {u + 1.242f, .416f, v - .045f * side},
              c = {u + 2.49f, .604f, v};
            linkBeam(a, b, .037f, .034f, 4, PILE_CREAM);
            linkBeam(b, c, .034f, .037f, 4, PILE_CREAM);
        }
    }
    for (int j = -4; j <= 4; j++) {
        float u = j * 5.f, v = side * 22.8f;
        taper(u, -4, v, .224f, .168f, 4.93f, 6, PILE_SHADE);
        taper(u, .84f, v, .188f, .19f, .13f, 6, PILE_CREAM);
        if (j < 4 && (side > 0 || j < -1 || j > 0))
            linkBeam((V){u, .67f, v}, (V){u + 5, .67f, v}, .096f, .096f, 4, PILE_BEAM);
        taper(side * 20.85f, -4, u, .236f, .161f, 5.07f, 6, PILE_SHADE);
        if (j < 4)
            linkBeam((V){side * 20.85f, .68f, u}, (V){side * 20.85f, .68f, u + 5}, .086f, .086f, 4,
                     PILE_BEAM);
    }
}
void trestleRoom(void) {
    // Islands in the haze keep a high silhouette between the pilings.
    for (int i = 0; i < 25; i++) {
        float a = 2 * PI * i / 25, r = 67 + (13 * i % 27);
        float x = r * sinf(a), z = r * cosf(a);
        taper(x, -6, z, 19, 5, 11 + (17 * i % 23), 7, i % 2 ? 0x548484 : 0x52778a);
    }
    for (int i = 0; i < 7; i++) {
        loft((Face){(i - 3) * 6.67f, 26.5f + i % 2, 0, -1}, i);
        for (int side = -1; side <= 1; side += 2)
            loft((Face){side * (24.8f + (i * i % 3)), (i - 3) * 6.74f, -side, 0},
                 i + (side > 0 ? 7 : 14));
    }
    for (int side = -1; side <= 1; side += 2) {
        street(0, 14.1f * side, 21, 8.9f, 38, false);
        street(side * 15.7f, 0, 5.2f, 5.3f, 23, true);
        box3(0, -.544f, 5.43f * side, 10.58f, .522f, .224f, PILE_SHADE);
        box3(10.73f * side, -.58f, 0, .224f, .567f, 5.22f, PILE_BEAM);
        posts(side);
        // Sloping guides rise to the fish market. The bright line runs
        // uninterrupted beneath the paint shop.
        V left = {-10.8f, -1.68f, side * 1.552f}, right = {10.8f, .308f, side * 1.552f};
        linkBeam(left, right, .154f, .154f, 6, PIER_HONEY);
        left.y += .148f;
        right.y += .148f;
        linkBeam(left, right, .041f, .041f, 5, 0x3eaeef);
        for (int j = -1; j <= 1; j += 2)
            taper(10.381f * side, -4, 2.425f * j, .253f, .211f, 5.15f, 7, PILE_SHADE);
        // Striped steps and a ring that stays ashore.
        for (int j = 0; j < 4; j++)
            box3(side * (10.5f + .14f * j), .02f * j, 0, .075f, .018f, 1.018f,
                 j % 2      ? PILE_CREAM
                 : side < 0 ? PILOT_BLUE
                            : RAIL_GREEN);
        float u = side * 10.61f;
        taper(u, -.06f, -2.57f, .174f, .14f, .72f, 7, TARRED);
        for (int j = 0; j < 8; j++) {
            float a = j * PI / 4, b = a + PI / 4;
            linkBeam((V){u + .177f * sinf(a), .76f + .177f * cosf(a), -2.57f},
                     (V){u + .177f * sinf(b), .76f + .177f * cosf(b), -2.57f}, .041f, .042f, 5,
                     LATE_LIGHT);
        }
        for (int j = 0; j < 12; j++) {
            float z = -9.04f + 1.926f * j;
            box3(side * 13, .014f, z, .099f, .013f, .819f, side < 0 ? PILOT_BLUE : RAIL_GREEN);
        }
    }
    bellFrame();
    store(-16.5f, false);
    store(16.5f, true);
}
