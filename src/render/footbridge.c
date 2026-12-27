#include "farwood.h"

// The sapling hears two voices. The near root wears one wide band,
// the far one wears two. Both can turn round halfway through a call.
static float across(const Footpath *f, int i, float raw) {
    if (!f->move || f->tip == NEW_ROOT)
        return rootTrack(f->beat[i]);
    int phase = f->previous[i];
    int delta = (f->beat[i] - phase + 8) % 8;
    if (delta == 7)
        delta = -1;
    if (!delta)
        return rootTrack(phase);
    if (delta == 2 && raw > .5f) {
        phase++;
        raw = raw * 2 - 1;
        delta = 1;
    } else if (delta == 2) {
        raw *= 2;
        delta = 1;
    }
    int lo = rootTrack(phase), hi = rootTrack(phase + delta);
    return lo + (hi - lo) * easy(0, 1, raw);
}
static float trackX(float track) {
    return (track - 2) * 2.86f;
}
static float laneZ(int place) {
    return (place - 1.5f) * 2.937f + 3.08f;
}
static void chalk(float x, float z, float r, float y, Color color) {
    tri((V){x - r, y, z}, (V){x, y, z + .58f * r}, (V){x, y, z - .58f * r}, color);
    tri((V){x + r, y, z}, (V){x, y, z + .58f * r}, (V){x, y, z - .58f * r}, shade(color, .78f));
}
static void outcrop(float x, float z, int lane) {
    taper(x, .038f, z, 1.391f, 1.177f, .576f, 8, 0x494554);
    taper(x, .604f, z, 1.211f, 1.07f, .164f, 8, lane ? 0xaac377 : 0xc3a169);
    for (int i = -1; i <= 1; i++) {
        float a = i * 2.09f;
        V p = {x + 1.09f * sinf(a), .38f, z + 1.09f * cosf(a)};
        limb(p, add(p, (V){.24f * sinf(a), -.336f, .22f * cosf(a)}, 1), .21f, .351f, 5, STEP_SLATE);
    }
    if (lane)
        farstepTracks((V){x, .798f, z - .51f}, .97f, STEP_CREAM);
}
static void footpad(float x, float z, int who, float turn, int dir) {
    float side = who ? 1 : -1;
    Color col = who ? 0x35bfe5 : STEP_WAX;
    V heel = {x, .327f, z};
    // The ankle bends as the heel changes tracks.
    V joint = {7.4f * side + .167f * x, .43f + .341f * turn, z + .491f * side};
    V base = {side * 11.85f, .193f, z + side * 2.715f};
    limb(base, joint, .444f, .346f, 7, STEP_BARK);
    limb(joint, heel, .344f, .462f, 7, 0x8b4026);
    for (int i = 0; i < 3; i++) {
        V a = between3(heel, joint, .296f + .164f * i);
        limb(a, add(a, (V){side * .153f, 0, 0}, 1), .446f, .423f, 7, i == 1 ? col : 0xc68458);
    }
    for (int toe = -1; toe <= 1; toe++)
        limb(heel, (V){x + toe * .815f, .246f, z + .974f - fabsf((float)toe) * .22f}, .336f, .152f,
             6, 0xa15830);
    taper(x, .199f, z, 1.148f, 1.177f, .426f, 10, 0xaf6b39);
    taper(x, .611f, z, 1.148f, 1.092f, .157f, 10, col);
    taper(x, .741f, z, .901f, .905f, .05f, 10, 0x75412f);
    for (int j = 0; j <= who; j++)
        box3(x + (j - who * .5f) * .353f, .791f, z, .101f, .033f, .637f, col);
    // An arrow turned towards the next track, even at the end stop.
    V tip = {x + dir * 1.623f, .834f, z};
    tri(tip, (V){x + dir * .91f, .834f, z - .319f}, (V){x + dir * .91f, .834f, z + .319f},
        STEP_CREAM);
}
void marchView(const Game *g) {
    eye = (V){0, 16.56f, -6.112f};
    pitch = 1.1f;
    yaw = 0;
    day = .846f;
    lensScale = 1.019f;
    setSightline();
    const Footpath *f = &g->foot;
    float u = (24 - f->move) / 24.f;
    V step[4];
    for (int row = 0; row < 4; row++) {
        float place = row == 1 || row == 2 ? across(f, row - 1, u) : footTrack(f, row);
        step[row] = (V){trackX(place), .834f, laneZ(row)};
    }
    for (int i = 0; i < FIVE_TRACKS; i++) {
        float x = trackX(i);
        for (int j = 0; j < 15; j++)
            chalk(x, laneZ(0) + j * .631f, .139f, .074f, j % 2 ? 0xd4af76 : 0xdec696);
    }
    outcrop(step[0].x, step[0].z, 0);
    outcrop(step[3].x, step[3].z, 1);
    for (int i = 0; i < 2; i++) {
        int phase = f->beat[i];
        int dir = rootTrack(phase + 1) > rootTrack(phase) ? 1 : -1;
        footpad(step[1 + i].x, step[1 + i].z, i, f->move && f->tip != NEW_ROOT ? sinf(u * PI) : 0,
                dir);
    }
    bool cross = f->move && f->tip == NEW_ROOT;
    for (int j = 0; j < 3; j++) {
        if (footTrack(f, j) != footTrack(f, j + 1))
            continue;
        if (f->move && !cross)
            continue;
        float x = step[j].x, z = step[j].z + 1.47f;
        for (int i = -1; i <= 1; i++)
            box3(x + i * .33f, .566f, z, .149f, .195f, .747f, 0x89d97a);
        chalk(x, z, .351f, .807f, STEP_CREAM);
    }
    V foot = step[f->place];
    if (cross) {
        foot = between3(step[f->place - 1], foot, easy(0, 1, u));
        foot.y += .137f * sinf(u * PI);
    }
    V small = add(foot, (V){.526f, 0, .057f}, 1);
    foot.x -= .366f;
    traveler(g, foot, 0);
    farstepTwig(small, .774f, cross ? 2 * PI * u : g->poseTime * DT * 1.72f, cross, false, true);
}
