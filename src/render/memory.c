#include "rig.h"

// Wick's brass-and-glass street map appears just above the central
// clearing. Each of the four tones lifts one quarter out of the water.
enum {
    GLASS = 0x428caa,
    DEEP = 0x153955,
    TIDE = 0x64dfdf,
    BRASS = 0xf3ac56,
    TILE = 0x664172,
    BRICK = 0xc76162,
    TOOTH = 0xffefab,
    PEARL = 0xd5faff
};
static V point(V v, float r, float a, float h) {
    return (V){v.x + cosf(a) * r, v.y + h, v.z + sinf(a) * r};
}
static void ring(V c, float r, float w, int n, float start, float turn, Color col) {
    V a = point(c, r, start, 0), b = point(c, r + w, start, 0);
    for (int i = 1; i <= n; i++) {
        float angle = start + turn * i / n;
        V p = point(c, r, angle, 0), q = point(c, r + w, angle, 0);
        quad(a, b, q, p, col);
        a = p;
        b = q;
    }
}
static void district(V foundation, float a, float size, int variant) {
    V base = point(foundation, 3.24f, a, 0);
    float x = base.x, y = base.y, z = base.z;
    Color paint = variant % 3 ? TILE : BRICK;
    taper(x, y - .17f, z, .486f, .351f, size + .08f, 6, variant % 2 ? GLASS : TIDE);
    taper(x, y + size - .098f, z, .461f, .02f, .572f, 6, paint);
    for (int j = 0; j < 4; j++) {
        V v = point(base, .361f, a + j * PI / 2, size - .223f);
        taper(v.x, v.y - .214f, v.z, .073f, .061f, .179f, 4, TOOTH);
    }
}
static void tower(V c, float a, float height, float age) {
    c = point(c, 5.12f, a, height);
    float x = c.x, y = c.y, z = c.z;
    taper(x, y - 2.19f, z, .82f, .59f, 2.19f, 8, DEEP);
    taper(x, y - .21f, z, .638f, .77f, .27f, 8, BRASS);
    taper(x, y, z, .708f, .589f, .184f, 8, TIDE);
    taper(x, y + .18f, z, .545f, .438f, 1.03f, 8, GLASS);
    taper(x, y + 1.16f, z, .574f, .388f, .206f, 8, BRASS);
    taper(x, y + 1.34f, z, .386f, .386f, .413f, 8, TOOTH);
    taper(x, y + 1.74f, z, .621f, .04f, .91f, 8, TILE);
    taper(x, y + 2.54f, z, .097f, 0, .61f, 5, BRASS);
    for (int k = 0; k < 4; k++) {
        V p = point(c, .37f, a + PI * .5f * k, 1.22f);
        taper(p.x, p.y, p.z, .072f, .073f, .562f, 4, BRICK);
        V b = point(c, .494f, a + PI * .5f * k, .49f);
        taper(b.x, b.y, b.z, .065f, .035f, .366f, 4, PEARL);
    }
    if (age >= 0 && age < 1)
        ring(c, .82f + age * 1.53f, .099f * (1 - age), 24, 0, PI * 2, TOOTH);
}
static float rise(float ticks, float start, float duration) {
    float p = clamp((ticks - start) / duration, 0, 1);
    return p * p * (3 - 2 * p);
}

void streetMap(const Game *g) {
    const LeafRun *r = &g->leaf;
    float tick = renderTravel(r->tick), time = renderPose(g) * DT;
    V core = {0, 24.7f, 26};
    yaw = r->turn + .17f + (g->opt.steady ? 0 : .452f * rise(tick, 0, 170));
    pitch = .624f;
    eye = (V){-sinf(yaw) * 14.15f, core.y + 9.3f, core.z - cosf(yaw) * 14.15f};
    day = .973f;
    float x = core.x, y = core.y, z = core.z;
    taper(x, y - 1.13f, z, 4.61f, 6.35f, .926f, 40, DEEP);
    taper(x, y - .221f, z, 6.37f, 6.561f, .201f, 40, BRASS);
    taper(x, y - .08f, z, 6.466f, 6.466f, .08f, 48, 0x206485);
    ring(point(core, 0, 0, .018f), 6.08f, .053f, 64, 0, 2 * PI, TIDE);
    ring(point(core, 0, 0, .018f), 5.91f, .025f, 64, 0, 2 * PI, TOOTH);
    for (int i = 0; i < 4; i++) {
        float a = (.5f + i) * PI / 2;
        float t = 18 + 20 * i, h = rise(tick, t - 14, 27);
        V pier = point(core, 0, a, .29f * h - .045f);
        if (h > .157f) {
            ring(pier, 2.73f, .982f, 14, a - .632f, 1.264f, DEEP);
            ring(point(pier, 0, 0, .01f), 2.71f, .12f, 14, a - .665f, 1.33f, TIDE);
            ring(pier, 3.76f, .1f, 14, a - .665f, 1.33f, BRASS);
            for (int j = -2; j <= 2; j++) {
                V v = point(pier, 0, a, -1.4f * (1 - h));
                district(v, a + j * .256f, .563f + ((j + 2 + 3 * i) % 3) * .231f, i + j);
            }
            for (int j = 0; j < 2; j++) {
                float angle = a + .7854f;
                V start = point(pier, j ? 2.7f : 1.167f, angle, 0);
                V end = point(pier, j ? 4.91f : 2.69f, angle, 0);
                limb(start, end, .153f, .153f, 4, BRASS);
            }
            tower(core, a, -3.1f + 3.21f * h, (tick - t) * .042f);
        }
        float scroll = fmodf(.167f * time + i * .257f, 1);
        ring(point(core, 0, 0, .031f), 1.61f + 3.1f * scroll, .06f, 14, a - scroll * .54f, 1.02f,
             TIDE);
        for (int j = -6; j <= 6; j++) {
            float angle = a + j * PI / 28;
            V p = point(core, 6.241f, angle, .036f);
            V q = point(core, 6.477f, angle, .036f);
            limb(p, q, .04f, .018f, 3, TOOTH);
        }
    }
    if (roadOpen(&g->p)) {
        // The same three lights now mark a submerged approach to the bell.
        V last = point(core, 6.07f, PI, .37f);
        for (int i = 0; i < BEARINGS; ++i) {
            float lift = rise(tick, 24 + i * 16, 24);
            V lamp = point(core, 5.43f - i * 1.29f, PI, .4f);
            if (lift > 0) {
                limb(last, lamp, .073f, .073f, 5, TIDE);
                taper(lamp.x, y + .29f, lamp.z, .098f, .097f, .56f*lift, 5, BRICK);
                taper(lamp.x, y + .29f + .54f*lift, lamp.z, .21f, .22f, .49f*lift, 6, TOOTH);
                taper(lamp.x, y + .29f + lift, lamp.z, .27f, .032f, .31f*lift, 5, BRASS);
            }
            last = lamp;
        }
    }
    float toll = rise(tick, 77, 28);
    taper(x, y, z, 1.58f, 1.372f, .421f, 16, DEEP);
    taper(x, y + .417f, z, 1.42f, 1.351f, .13f, 16, TIDE);
    for (int i = 0; i < 6; i++) {
        V p = point(core, 1.139f, i * PI / 3, .498f);
        taper(p.x, p.y, p.z, .184f, .064f, 1.201f * toll, 6, TILE);
        taper(p.x, p.y + 1.037f * toll, p.z, .121f, .03f, .568f * toll, 6, BRASS);
    }
    // The missing clapper hangs free of the bell's lip.
    if (toll > 0) {
        float h = y + .61f + toll * (2.09f + .214f * sinf(time * 2.35f));
        taper(x, h - .031f, z, 1.019f, .957f, .112f, 14, TOOTH);
        taper(x, h, z, .976f, .776f, .259f, 14, BRASS);
        taper(x, h + .179f, z, .861f, .592f, .84f, 14, BRASS);
        taper(x, h + .261f, z, .854f, .846f, .069f, 14, BRICK);
        taper(x, h + .431f, z, .794f, .771f, .068f, 14, TOOTH);
        taper(x, h + .97f, z, .62f, .226f, .397f, 14, TOOTH);
        taper(x, h + 1.34f, z, .187f, .135f, .211f, 10, BRASS);
        taper(x, h - .81f, z, .22f, .02f, .774f, 8, TOOTH);
        taper(x, h - .81f, z, .22f, .02f, -.273f, 8, BRASS);
        float k = fmodf(fmaxf(0, tick - 94) / 61, 1);
        if (tick > 94 && tick < 277)
            ring(point(core, 0, 0, 1.667f), 1.19f + 5 * k, .093f * (1 - k), 48, 0, PI * 2, TOOTH);
    }
}
