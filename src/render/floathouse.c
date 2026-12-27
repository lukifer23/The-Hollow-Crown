#include "trestle.h"

// Two open loops and a pair of separate tails. Even at dusk the silhouette
// gives away whether it is the mooring or the door that has moved.
void tiedStrand(V p, float r, float t) {
    for (int j = -1; j <= 1; j += 2) {
        V top = {p.x + j * .53f * r, p.y + .42f * r, p.z - .16f * r};
        V out = {p.x + j * .62f * r, p.y + .04f * r, p.z - .114f * r};
        V tail = {p.x + j * .39f * r + .124f * r * sinf(t * 4), p.y - .53f * r, p.z - .12f * r};
        linkBeam(p, top, .085f * r, .091f * r, 5, RAG_RED);
        linkBeam(top, out, .095f * r, .103f * r, 5, RAG_RED);
        linkBeam(out, p, .111f * r, .081f * r, 5, RAG_RED);
        V a = p, b = tail;
        a.x += j * .13f * r;
        b.x += j * .18f * r;
        quad(a, p, tail, b, RAG_RED);
    }
    ball(p, .164f * r, 0xff8362);
}
void paintShop(float x, float y, bool tied, float t) {
    Face face = {x, -1.29f, 0, -1};
    // Tapered floats under a sprung floor. The shop stays upright even
    // though the runners climb at an angle.
    for (int j = -1; j <= 1; j += 2) {
        float z = j * 1.12f;
        limb((V){x - 2.15f, y - .224f, z}, (V){x + 2.15f, y - .224f, z}, .32f, .321f, 7, TARRED);
        for (int side = -1; side <= 1; side += 2) {
            limb((V){x + side * 2.13f, y - .224f, z}, (V){x + side * 2.55f, y + .13f, z}, .307f,
                 .068f, 7, TARRED);
            box3(x + side * 1.52f, y - .31f, j * 1.55f, .176f, .45f, .195f, PILE_LAMP);
        }
    }
    box3(x, y - .025f, 0, 2.135f, .228f, 1.84f, PIER_HONEY);
    box3(x, y + .2f, 0, 1.79f, 2.82f, 1.29f, 0xf3bd52);
    for (int j = -1; j <= 1; j += 2) {
        float a = x + 1.76f * j;
        box3(a, y + .18f, -1.29f, .098f, 2.92f, .09f, TILE_RED);
        plate(&face, 1.263f * j, y + 1.12f, .081f, .326f, 1.18f, PILE_SHADE);
        facing(&face, 1.263f * j, y + 1.21f, .099f, .245f, .98f, PILE_CREAM);
        facing(&face, 1.263f * j, y + 1.76f, .123f, .288f, .067f, PILE_SHADE);
        Face end = {a + j * .034f, 0, j, 0};
        plate(&end, .03f, y + .87f, .086f, .652f, 1.641f, 0x23787e);
        facing(&end, .03f, y + 1, .104f, .509f, 1.374f, PILE_CREAM);
        facing(&end, .03f, y + 1.8f, .123f, .577f, .082f, PILE_SHADE);
        facing(&end, .03f, y + 1, .115f, .044f, 1.4f, PILE_SHADE);
    }
    for (int j = -1; j <= 1; j += 2)
        tri((V){x - 1.79f, y + 3.01f, 1.29f * j}, (V){x, y + 4.36f, 1.29f * j},
            (V){x + 1.79f, y + 3.01f, 1.29f * j}, 0xd44936);
    for (int j = -1; j <= 1; j += 2) {
        V a = {x + j * 2.072f, y + 2.92f, -1.727f}, b = {x, y + 4.484f, -1.727f};
        quad(a, b, (V){b.x, b.y, 1.67f}, (V){a.x, a.y, 1.67f}, j < 0 ? 0x1a7875 : 0x16515c);
        linkBeam(a, b, .106f, .113f, 4, PILE_CREAM);
        box3(a.x, y + 2.88f, 0, .108f, .159f, 1.76f, PILE_SHADE);
    }
    plate(&face, 0, y + .206f, .112f, .82f, 2.554f, PILE_CREAM);
    plate(&face, 0, y + .189f, .174f, .681f, 2.401f, PILOT_BLUE);
    facing(&face, 0, y + .382f, .19f, .513f, 1.982f, 0x147ac2);
    facing(&face, 0, y + .689f, .197f, .352f, .096f, TARRED);
    // The brass fish is both the knocker and a receipt clip.
    V fish = {x - .062f, y + 1.736f, -1.56f};
    limb(fish, (V){x + .26f, fish.y + .033f, -1.564f}, .184f, .033f, 7, LATE_LIGHT);
    ball((V){x - .1f, fish.y, -1.554f}, .16f, PILE_LAMP);
    tri((V){x + .174f, fish.y, -1.551f}, (V){x + .407f, fish.y + .183f, -1.569f},
        (V){x + .402f, fish.y - .212f, -1.569f}, LATE_LIGHT);
    ball((V){x - .135f, fish.y + .04f, -1.71f}, .036f, TARRED);
    tri((V){x - .237f, fish.y, -1.633f}, (V){x - .357f, fish.y - .16f, -1.662f},
        (V){x - .185f, fish.y - .122f, -1.662f}, PILE_CREAM);
    if (tied)
        tiedStrand((V){x, y + 1.47f, -1.906f}, 1.33f, t);
    taper(x + 1.17f, y + 3.34f, .62f, .209f, .174f, 1.36f, 6, 0x903835);
    taper(x + 1.17f, y + 4.63f, .62f, .266f, .236f, .24f, 6, PILE_CREAM);
}
static V planking(int rib, int j, float at) {
    float bow = fabsf((float)rib) * .2f, u = rib * .89f;
    float flare = (1.27f - .92f * bow * bow) * (.61f + .39f * at);
    return (V){u, .477f + at * 1.1f + .534f * bow * bow, 20.49f + j * flare};
}
static void boatOar(V handle, V end, V fin, int side, unsigned k) {
    linkBeam(handle, end, .044f, .037f, 5, PIER_HONEY);
    // Flare the named blades around the brass stamp. Leave a rim of
    // red on both sides, even on the far bank of oars at launch.
    if (k & NAME_OARS) {
        linkBeam(end, fin, .112f, .169f, 4, RAG_RED);
        ball((V){fin.x, fin.y - .077f, fin.z + .088f * side}, .094f, LATE_LIGHT);
    } else
        linkBeam(end, fin, .101f, .143f, 4, RAIL_GREEN);
}

void namedBoat(unsigned k, float t) {
    // Ribs widen amidships. A name on the prow or a stamp at the end
    // of each oar stays visible whenever the traveler comes back.
    for (int j = -1; j <= 1; j += 2) {
        for (int r = -5; r < 5; r++) {
            V a = planking(r, j, 0), b = planking(r + 1, j, 0);
            V c = planking(r + 1, j, 1), d = planking(r, j, 1);
            quad(a, b, c, d, j < 0 ? FISH_BACK : DEEP_ESTUARY);
            linkBeam(c, d, .094f, .103f, 5, PIER_HONEY);
            V u = planking(r, j, .78f), v = planking(r + 1, j, .78f);
            linkBeam(u, v, .04f, .038f, 4, PILE_CREAM);
            if (j < 0 && r > -5) {
                linkBeam(a, d, .043f, .054f, 4, PILE_SHADE);
                linkBeam(a, planking(r, 1, 0), .103f, .083f, 4, PILE_SHADE);
            }
        }
        V end = planking(5 * j, -1, .9f);
        linkBeam(planking(5 * j, -1, 0), planking(5 * j, 1, 0), .15f, .151f, 5, TARRED);
        quad(planking(5 * j, -1, 0), planking(5 * j, -1, 1), planking(5 * j, 1, 1),
             planking(5 * j, 1, 0), PILE_BEAM);
        taper(end.x, .1f, 20.48f, .139f, .1f, 2.33f, 6, PILE_BEAM);
        box3(j * 2.72f, .014f, 20.48f, .265f, .803f, 1.381f, TARRED);
        ball((V){end.x, 2.53f, 20.48f}, .188f, LATE_LIGHT);
    }
    // Eleven benches with paired sweeps, then one long steering oar.
    // Each of the twenty-three shipwrights gets a mark in either ending.
    for (int i = -5; i <= 5; i++) {
        float u = i * .509f;
        box3(u, 1.24f, 20.49f, .203f, .091f, 1.086f - .013f * i * i, PIER_BOARD);
        for (int side = -1; side <= 1; side += 2) {
            V handle = {u + .325f, 1.41f, 20.49f + .11f * side};
            V tip = {u - .284f, 2.86f + .12f * side, 20.49f + .988f * side};
            V fin = {tip.x - .153f, tip.y + .396f, tip.z + .237f * side};
            boatOar(handle, tip, fin, side, k);
        }
    }
    boatOar((V){3.229f, 1.66f, 20.39f}, (V){3.673f, 3.138f, 19.27f}, (V){3.802f, 3.662f, 18.89f},
            -1, k);
    box3(0, .776f, 19.132f, 2.018f, .522f, .056f, PILE_SHADE);
    box3(0, .822f, 19.068f, 1.958f, .433f, .034f, k & NAME_PROW ? 0xda9327 : 0x596d74);
    if (k & NAME_PROW)
        for (int i = 0; i < 23; i++)
            box3(-1.773f + .16f * i, .882f, 19.028f, .038f, .13f + .065f * (i % 4), .01f, TARRED);
    taper(-3.32f, 1.346f, 20.462f, .092f, .067f, 3.77f, 7, PILE_SHADE);
    if (k & BOAT_NAMED) {
        float z = 20.48f + .35f * sinf(t * 3);
        tri((V){-3.32f, 5.016f, 20.48f}, (V){-1.33f, 4.612f, z}, (V){-3.32f, 4.221f, 20.48f},
            RAG_RED);
    }
}
