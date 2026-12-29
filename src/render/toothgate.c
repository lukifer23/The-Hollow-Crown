#include <stdlib.h>
#include "dungeon.h"
#include "pelt.h"

// The ewe track is a horseshoe of flattened grass. At its open end
// the watch keeps station in front of two old gate stones.
enum { WHEAT = 0xe0ac59, DARK_WHEAT = 0xab6c3c, MARL = 0x5e5b64, SAP = 0x724432,
       MARK = 0xd43e35, LINEN = 0xffefd2, BRASS_BELL = 0xf7bd43, REED_GREEN = 0x428771 };
static void spike(float x, float y, float z, float h, float turn, Color tint) {
    V b = {x + .11f, y + h * .78f, z - .06f};
    tri((V){x - .075f, y, z + turn}, (V){x + .075f, y, z - turn}, b, tint);
    V top = {b.x + .14f, y + h, b.z};
    tri((V){b.x - .065f, b.y, b.z - .055f}, (V){b.x + .075f, b.y, b.z + .075f}, top, WHEAT);
}
static void crossbar(float x, float y, float z, int side) {
    box3(x, y, z, .113f, 2.62f, .118f, SAP);
    box3(x, y + 1.65f, z, .144f, .35f, .146f, MARK);
    box3(x, y + 1.89f, z, .15f, .052f, .154f, LINEN);
    limb((V){x, y + 2.54f, z}, (V){x - 1.46f * side, y + 2.98f, z}, .153f, .113f, 6, SAP);
    taper(x, y + 2.58f, z, .153f, .04f, .34f, 4, LINEN);
}
static void bell(float x, float y, float z) {
    taper(x, y - .06f, z, .064f, .074f, .146f, 6, MARL);
    taper(x, y, z, .24f, .132f, .31f, 7, BRASS_BELL);
    taper(x, y + .3f, z, .142f, .02f, .074f, 7, WHEAT);
}
static void board(float x, float y, float z) {
    box3(x, y, z, .07f, 1.6f, .07f, SAP);
    box3(x, y + .86f, z, .465f, .94f, .084f, LINEN);
    box3(x, y + .92f, z, .403f, .82f, .096f, MARK);
    for (int side = -1; side <= 1; side += 2) {
        float face = z + .105f * side;
        limb((V){x, y + 1.24f, face}, (V){x, y + 1.61f, face}, .043f, .089f, 5, LINEN);
        taper(x, y + 1.04f, face, .073f, .073f, .107f, 5, LINEN);
    }
}
// Sample a single colour at each shared corner. Both trails lead round
// the stones. The cross path leads from the little pipes to the board.
static Color eweTrack(float x, float z) {
    float bend = clamp((z + 8.5f) * .77f, 0, 11.5f);
    float deep = fabsf(fabsf(x + .53f * sinf(z * .61f)) - bend);
    float track = fminf(deep, fabsf(z + 11.75f + .34f * sinf(x * .84f)) + fmaxf(0, fabsf(x) - 7));
    float tuft = .5f + .28f * sinf(.58f * x + .33f * z) + .22f * cosf(.83f * z - .26f * x);
    Color soil = blend(0x747e46, 0xbca353, tuft);
    return shade(blend(soil, 0xcb9864, clamp(1.91f - track, 0, 1)), .97f + .045f * sinf(z * 2.4f + x));
}

void droveRoom(void) {
    // Geometry is independent of day, wind, combat and the final path.
    for (int z = -22; z < 22; ++z)
        for (int x = -17; x < 17; ++x) {
            float path = fabsf(fabsf(x + .5f) - clamp((z + 9.2f) * .7f, 0, 12));
            bool trail = path < 1.3f || abs(z + 12) < 1.4f;
            quad3((V){x, 0, z}, (V){x + 1, 0, z}, (V){x + 1, 0, z + 1}, (V){x, 0, z + 1},
                  eweTrack(x, z), eweTrack(x + 1, z), eweTrack(x + 1, z + 1), eweTrack(x, z + 1));
            if (trail || abs(x) > 14 || abs(z) > 18 || (abs(x) < 8 && abs(z) < 10))
                continue;
            for (int i = 0; i < 2; ++i) {
                float a = sinf(x * 4.4f + z * 5.23f + i * 3.18f), h = .33f + a * .12f;
                if (abs(x) >= 12 || z > 14)
                    h += .54f;
                spike(x + .29f + .42f * i, 0, z + .5f + .4f * a, h, .11f * a, i ? DARK_WHEAT : 0x97a852);
            }
        }
    for (int i = 0; i < 25; i++) {
        float angle = i * 2 * PI / 25;
        boulder(31 * sinf(angle), -2, 36 * cosf(angle), 9 + i % 4, 7 + (5 * i % 13), i & 1 ? 0x876b78 : 0x937575, 27 + i);
    }
    for (int sign = -1; sign <= 1; sign += 2) {
        crossbar(sign * 1.45f, 0, -17.36f, sign);
        for (int i = 0; i < 14; ++i) {
            float z = -18 + i * 2.8f;
            boulder(sign * 15.4f, -.51f, z, 1.76f, 1.91f + .61f * sinf(i), MARL, i + 9);
            if (i % 2)
                woodTrunk(sign * (16 + i % 3), z, .36f, 4.7f + i * .13f, 10 + i);
        }
        for (int i = 0; i < 7; ++i) {
            float x = sign * (2.6f + 2.3f * i);
            boulder(x, -.58f, -19.43f, 1.55f, 1.8f, MARL, 38 + i);
            woodBeyond(x, 20, .51f, 4.1f + 2 * cosf(i), 5 + i);
            woodBeyond(x, 23.4f, .33f, 6.2f + 1.66f * sinf(i), 26 + i);
        }
        float x = DROVE_STONE_X * sign;
        box3(x, 0, DROVE_STONE_Z, .8f, 2.24f, 1.21f, MARL);
        box3(x, 2.18f, DROVE_STONE_Z, .855f, .166f, 1.27f, 0x9b876e);
        for (int i = 0; i < 3; ++i)
            box3(x + .372f * (i - 1), 1.53f, DROVE_STONE_Z - 1.215f, .072f, .45f, .02f, WHEAT);
        box3(0, .011f, DROVE_LINE + sign * .123f, 14, .011f, .039f, 0x63382c);
        board(sign * 12.27f, 0, DROVE_LINE);
        // Higher grass and a soft verge where the track reaches the water.
        for (int j = 0; j < 7; ++j) {
            float a = j * .81f;
            spike(sign * (11.1f + 2.7f * cosf(a)), 0, 10.35f + 2.77f * sinf(a),
                  .53f + .35f * sinf(a * 4), .084f * sinf(a), REED_GREEN);
        }
        // The striped hinge posts leave a broad, clear way between them.
        x = sign * 1.88f;
        box3(x, 0, -10.35f, .13f, 1.63f, .14f, SAP);
        for (int j = 0; j < 5; j++)
            box3(x, .65f + .195f * j, -10.35f, .152f, .186f, .155f, j & 1 ? SAP : LINEN);
        taper(x, 1.6f, -10.35f, .24f, 0, .33f, 5, MARK);
    }
    box3(0, .022f, DROVE_LINE, 14, .014f, .092f, BRASS_BELL);
    woodLamp(4.28f, -15.1f, 1.8f);
    board(6.6f, 0, -10.6f);
    // Wind chest. The short pipe points at the open mouth of the bell.
    box3(-5.2f, 0, -10.86f, .71f, .93f, .33f, SAP);
    for (int i = 0; i < 4; ++i) {
        float x = -5.62f + i * .273f, y = 1.55f + sinf(1.6f * i) * .31f;
        taper(x, .72f, -11.14f, .109f, .11f, y - .72f, 6, REED_GREEN);
        taper(x, y, -11.14f, .116f, .13f, .1f, 6, BRASS_BELL);
    }
    bell(-4.59f, 1.07f, -11.15f);
    // A short, shady throat to the drovers' lane. The lambs come
    // through this opening, one at a time, from behind the bank.
    box3(0, -.05f, -20.76f, 1.7f, 3.03f, .2f, 0x382d38);
    for (int k = -1; k <= 1; k += 2)
        box3(k * 1.49f, 0, -19.23f, .23f, 2.46f, 1.68f, 0x583735);
    box3(0, 2.49f, -19.23f, 1.72f, .32f, 1.72f, SAP);
    bell(0, 2.57f, -17.4f);
    // Spring on one side, a chalk ridge on the other.
    for (int i = 0; i < 3; ++i)
        boulder(-12 + i * .67f, -.43f, 10.5f + 2 * i, 1.32f, 2.08f + .48f * i, 0xcbac79, 24 + i);
    taper(11.4f, -.08f, 10.5f, 2.7f, 2.64f, .105f, 14, 0x5695a6);
}

// A red warning until the watch is quiet. The brass bar says the
// striped gate still needs opening. Then leave a picture of the path
// that Len's flock took. All three can be read without their colors.
static void gateSign(float x, float y, float z, unsigned state) {
    bool quiet = state & (DROVE_SILENT | DROVE_PIN);
    bool water = state & DROVE_LOWER;
    Color board = !quiet ? MARK : !(state & DROVE_OPEN) ? SAP : water ? 0x235883 : REED_GREEN;
    box3(x, y, z, .183f, .88f, .39f, board);
    float face = x + .205f;
    if (!quiet) {
        box3(x + .19f, y + .37f, z, .025f, .377f, .061f, LINEN);
        box3(x + .202f, y + .17f, z, .026f, .121f, .059f, LINEN);
    } else if (!(state & DROVE_OPEN)) {
        for (int i = -1; i <= 1; ++i)
            box3(face, y + .17f, z + .20f * i, .026f, .53f, .06f, i ? LINEN : MARK);
        box3(face + .022f, y + .35f, z, .021f, .14f, .34f, BRASS_BELL);
    } else if (water) {
        for (int i = 0; i < 2; i++) {
            float a = y + .25f + .26f * i;
            for (int k = -2; k < 2; k++)
                limb((V){face, a + (k % 2 ? .10f : 0), z + k * .15f},
                     (V){face, a + (k % 2 ? 0 : .10f), z + (k + 1) * .15f}, .057f, .057f, 4, LINEN);
        }
    } else {
        for (int i = -1; i <= 1; i += 2)
            limb((V){face, y + .21f, z + .30f * i}, (V){face, y + .69f, z},
                 .061f, .06f, 5, LINEN);
        box3(face, y + .245f, z, .04f, .12f, .084f, WHEAT);
    }
}

void droveArch(const Game *g) {
    if (g->p.area != FIELD || dist(eye.x - DROVE_GATE_X, eye.z - DROVE_GATE_Z) > 48 ||
        !inView(DROVE_GATE_X, DROVE_GATE_Z, 4))
        return;
    float x = DROVE_GATE_X - .64f, z = DROVE_GATE_Z, y = surface(FIELD, x, z);
    Stand q = {{x, y, z}, 1, 0, 1, 1};
    for (int sign = -1; sign <= 1; sign += 2) {
        float a = sign * 1.43f;
        part(&q, (V){a, fminf(-.16f, surface(FIELD, x, z - a) - y - .16f), 0}, (V){a, 2.49f, 0}, .156f, .134f, 6, SAP);
        for (int i = 0; i < 3; i++)
            part(&q, (V){a, 1.04f + i * .28f, 0}, (V){a, 1.25f + i * .28f, 0}, .162f, .168f, 6, LINEN);
        part(&q, (V){a, 2.39f, 0}, (V){0, 2.95f, 0}, .15f, .12f, 6, MARK);
    }
    bell(x, y + 2.51f, z);
    gateSign(x, y + 1.41f, z - 1.45f, g->p.drove);
    if (g->p.drove & DROVE_OPEN) {
        ++stats.actors;
        contact(FIELD, x - 1.48f, z + .77f, .44f, .51f, 132);
        float t = g->poseTime * DT;
        droveSheep((V){x - 1.48f, surface(FIELD, x - 1.48f, z + .77f), z + .77f}, 1.14f,
                   t, .04f * sinf(t), true, 1);
    }
}

static float signalHeight(int n) {
    return n == HOOK_FOE ? 1.66f : n == SOWER_FOE ? 2.78f : 2.43f;
}

static void whistle(const Game *g, float t) {
    const Watch *w = &g->reedWatch;
    if (!inDanger(&g->p) || !w->alerted || !watchFoe(w->next) || !hostile(g, w->next))
        return;
    const Enemy *e = g->enemy + w->next;
    float y = signalHeight(w->next);
    float s = sinf(g->p.yaw), c = cosf(g->p.yaw);
    // The landing ring stays over the receiver throughout the pass.
    // Send a short brass shuttle to it only while both are still there.
    bool passing = w->breath && w->breath <= PASS_TICKS;
    if (passing && watchFoe(w->previous) && w->previous != w->next && hostile(g, w->previous)) {
        const Enemy *f = g->enemy + w->previous;
        float u = 1 - w->breath / (float)PASS_TICKS;
        float b = 1 - u;
        float x = f->x * b + e->x * u, z = f->z * b + e->z * u;
        float h = signalHeight(w->previous) * b + y * u + 3.5f * u * b;
        int from = nv;
        limb((V){x - c * .14f, h, z + s * .14f}, (V){x + c * .14f, h, z - s * .14f},
             .08f, .104f, 5, BRASS_BELL);
        limb((V){x, h, z}, (V){x - (e->x - f->x) * .074f, h + .026f, z - (e->z - f->z) * .074f},
             .058f, .012f, 4, LINEN);
        aglow(from);
    }
    float scale = passing ? .28f + .05f * sinf(11 * t) : .177f;
    float h = y + .123f * sinf(t * 6);
    int first = nv;
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4, b = a + PI / 4;
        V u = {e->x + scale * c * cosf(a), h + scale * sinf(a), e->z - scale * s * cosf(a)};
        V v = {e->x + scale * c * cosf(b), h + scale * sinf(b), e->z - scale * s * cosf(b)};
        limb(u, v, .042f, .042f, 4, passing ? BRASS_BELL : LINEN);
    }
    aglow(first);
}

// The stripes rotate up with the bar, leaving the opposite arm down.
// Both leaves have to be visible before the player chooses a path.
static void liftArm(float side, float angle) {
    float c = side * cosf(angle), s = sinf(angle), x = side * 1.88f;
    for (int j = -1; j <= 1; j += 2) {
        float a = x - side * s * j * .24f, y = .88f + c * side * j * .24f;
        limb((V){a, y, -10.35f}, (V){a + 2.27f * c, y + 2.27f * s, -10.35f},
             .07f, .065f, 6, SAP);
    }
    for (int i = 1; i <= 8; ++i) {
        float a = x + c * i * .282f, b = .88f + s * i * .282f;
        float dx = side * s * .395f, dy = side * c * .395f;
        limb((V){a - dx, b + dy, -10.35f}, (V){a + dx, b - dy, -10.35f},
             .061f, .056f, 5, i & 1 ? LINEN : MARK);
    }
    if (side < 0) {
        // Willow woven into the left leaf. Both selvages turn with the
        // hinge. The pale knots trail off toward the mouth of the pipe.
        for (int j = 0; j < 5; j++) {
            float h = .14f * (j - 2);
            V start = {x - side * s * h, .88f + c * side * h, -10.32f};
            for (int i = 1; i <= 8; i++) {
                float length = .282f * i;
                V end = {x - side * s * h + c * length, .88f + c * side * h + s * length,
                         (i + j) & 1 ? -10.426f : -10.274f};
                limb(start, end, .054f, .052f, 3, j & 1 ? WHEAT : DARK_WHEAT);
                start = end;
            }
        }
    }
}

static const Point resting[] = {
    {7.02f, 14.8f}, {8.43f, 13.4f}, {6.61f, 11.8f}, {8.27f, 10.2f},
    {6.5f, 8.9f}, {9.18f, 8.1f}, {11.32f, 7.4f}, {7.12f, 6.8f},
    {8.55f, 5.29f}, {11.f, 5.5f}, {10.1f, 3.8f}
};

// The route through the arch, the raised hurdle and around the OUTSIDE
// of the cover stones. Keep the last position for a subsequent visit.
static Point lambAt(int i, float tick) {
    float spread = .36f * sinf(i * 2.4f);
    Point end = resting[i];
    float bend = 3.f + spread, flank = 7.62f + spread;
    if (tick < 48)
        return (Point){.22f * spread, -21.f + tick * .09f};
    if (tick < 112) {
        float u = (tick - 48) / 64;
        return (Point){.22f * spread * (1 - u) + bend * u, -16.68f + u * 4.36f};
    }
    if (tick < 141)
        return (Point){bend, -12.32f + (tick - 112) * .08f};
    if (tick < 238) {
        float u = (tick - 141) / 97;
        return (Point){bend + (flank - bend) * u, -10.f + u * 6.73f};
    }
    float u = clamp((tick - 238) / ((end.z + 3.27f) * 11.88f), 0, 1);
    return (Point){flank + (end.x - flank) * u, -3.27f + (end.z + 3.27f) * u};
}

static void bringFlock(const Game *g, float side, int left, float t) {
    bool back = left < -FLOCK_TICKS;
    int elapsed = left < 0 ? abs(FLOCK_TICKS + left) : FLOCK_TICKS - left;
    for (int i = 0; i < COUNT(resting); ++i) {
        float tick = elapsed - i * 23;
        if (tick < 0)
            continue;
        Point p = lambAt(i, tick);
        p.x *= side;
        if (!inView(p.x, p.z, 1.3f))
            continue;
        Point a = lambAt(i, tick - 7), b = lambAt(i, tick + 7);
        float vx = side * (b.x - a.x), vz = b.z - a.z;
        bool still = vz < .002f;
        float yaw = still ? side * (1.2f + sinf(i * 5.3f) + .23f * sinf(t + i)) :
                    atan2f(vx, vz) + (back ? PI : 0);
        // Leave a little room for the person at the gate.
        float dx = p.x - g->p.x, dz = p.z - g->p.z, d = dist(dx, dz);
        if (d < 1 && p.z > -16.4f) {
            float k = (1 - d) / fmaxf(.05f, d);
            p.x += dx * k;
            p.z += dz * k;
        }
        if (dist(eye.x - p.x, eye.z - p.z) < 4 && blocksView(g, (V){p.x, .82f, p.z}, .51f))
            continue;
        contact(TOOTH_GAP, p.x, p.z, .46f, .52f, 147);
        droveSheep((V){p.x, 0, p.z}, yaw, t + .79f * i,
                   still ? .045f * sinf(3 * t + i) : (back ? -tick : tick) * .276f, still, i);
        ++stats.actors;
    }
}

// A low rustle rolls through the ears when someone runs through.
// Before Hook catches the whistle a taller wave bends in from that side.
// Root positions never move, including in a paused or repeated draw.
static void sheaves(const Game *g, float t) {
    int bend = hookBend(g);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * BARLEY_X;
        if (!inView(x, BARLEY_Z, 2))
            continue;
        int left = side * g->reedWatch.rustle;
        float step = left > 0 ? clamp((left - RUSTLE_TICKS + 51) / 45.f, 0, 1) : 0;
        for (int i = 0; i < 18; i++) {
            float a = 2.4f * i, r = .19f + .053f * i;
            float dx = r * cosf(a), dz = r * sinf(a);
            float wind = sinf(4 * t - dz + x);
            float wave = bend == side ? .75f + .25f * sinf(t * 13 + side * dx * 2.5f) : 0;
            float sway = .09f * wind - side * wave * .63f + step * dx * .57f;
            float h = (.54f + .11f * sinf(19 * i + x)) * (1 - .54f * step);
            V root = {x + dx, 0, BARLEY_Z + dz};
            V stem = {root.x + sway * .36f, h, root.z + .07f * wind};
            V ear = {root.x + sway, h + .21f - .11f * wave, stem.z + .04f};
            tri((V){root.x - .05f, 0, root.z}, (V){root.x + .05f, 0, root.z}, stem, 0x838c3a);
            tri((V){root.x, 0, root.z - .06f}, (V){root.x, 0, root.z + .06f}, stem, 0xb9a441);
            limb(stem, ear, .048f, .023f, 3, wave ? 0xfff4bb : i % 3 ? 0xf4be59 : 0xd3892d);
        }
    }
}

// Tied to the hinge. The wind catches the two loose ends a beat apart.
static void willowKnots(float t) {
    for (int i = 0; i < 2; i++) {
        V knot = {-1.94f, 1.31f - .26f * i, -10.54f};
        for (int j = 0; j < 6; j++) {
            float wave = sinf(t * 4 - .91f * j + 1.37f * i);
            V tip = {knot.x - .193f, knot.y + wave * .045f, knot.z - .02f + .02f * wave};
            float h = .078f - j * .009f;
            quad((V){knot.x, knot.y - h, knot.z}, (V){knot.x, knot.y + h, knot.z},
                 (V){tip.x, tip.y + h - .009f, tip.z}, (V){tip.x, tip.y - h + .009f, tip.z}, i ? LINEN : 0x60ddd4);
            knot = tip;
        }
    }
}
void droveScene(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.drove;
    int left = g->reedWatch.sheep;
    bool open = k & DROVE_OPEN;
    float side = k & DROVE_LOWER ? 1 : -1;
    int first = nv;
    taper(4.78f, 1.23f, -15.1f, .172f, .159f, .43f, 7, 0xffdf78);
    aglow(first);
    lampPool(TOOTH_GAP, 4.76f, -15.1f, 3.3f, 114);
    // Small rings break the edge of the spring. Keep the water still
    // enough to read the silhouettes of the last lambs through.
    if (inView(11.4f, 10.5f, 3.f))
        for (int i = 0; i < 3; ++i) {
            float beat = fmodf(t * .57f + .36f * i, 1.f);
            float x = 11.3f + .97f * cosf(2 * i), z = 10.4f + sinf(2 * i);
            for (int j = 0; j < 8; ++j) {
                float a = .58f * j + t * .43f;
                V p = {x + beat * cosf(a), .045f, z + beat * sinf(a)};
                V q = {x + beat * cosf(a + .56f), .045f, z + beat * sinf(a + .56f)};
                tri(p, q, (V){q.x + .072f * cosf(a), q.y, q.z + .072f * sinf(a)},
                    blend(0x5695a6, 0xb6efe2, sinf(PI * beat)));
            }
        }
    whistle(g, t);
    sheaves(g, t);
    for (int i = 0; i < 14; ++i) {
        float x = i & 1 ? 9 : -9, z = -8 + i * 1.57f;
        if (inView(x, z, 1.1f)) {
            float sway = .26f * sinf(3 * t + z * .5f);
            for (int j = 0; j < 5; ++j) {
                float a = x + j * .27f;
                limb((V){a, 0, z}, (V){a + sway + .12f, .71f + .12f * sinf(j), z + .1f},
                     .035f, .016f, 3, WHEAT);
            }
        }
    }
    float angle = open ? 1.52f * clamp((FLOCK_TICKS - left) / 42.f, 0, 1) : 0;
    if (inView(-2.54f, -10.56f, 1.8f))
        willowKnots(t);
    liftArm(-side, 0);
    liftArm(side, angle);
    if (open)
        bringFlock(g, side, left, t);
}
