#include "rig.h"
#include "render.h"

// These effects share the existing blended contact draw. All particles
// have world-space anchors so rotating the camera won't drag the rain.
Color skyColour(Weather w) {
    float r = w.sun * .87f + .13f, g = w.sun * .82f + .18f, b = w.sun * .61f + .39f;
    float amber = 4 * w.sun * (1 - w.sun) * (1 - w.cloud);
    r = clamp(r + .43f * amber - .18f * w.cloud * w.sun, 0, 1);
    g = g * (1 - .29f * amber - .13f * w.cloud);
    b = b * (1 - .32f * amber - .08f * w.cloud);
    return (int)(r * 255) << 16 | (int)(g * 255) << 8 | (int)(b * 255);
}

static unsigned pattern(int x, int z) {
    unsigned s = (unsigned)x * 374761393u + (unsigned)z * 668265263u;
    s = (s ^ (s >> 13)) * 1274126177u;
    return s ^ (s >> 16);
}

static void softDot(V p, float w, float h, Color c, int alpha, V right) {
    V l = {p.x - w * right.x, p.y, p.z - w * right.z};
    V r = {p.x + w * right.x, p.y, p.z + w * right.z};
    V top = {p.x, p.y + h, p.z}, bottom = {p.x, p.y - h, p.z};
    tri(p, l, top, c);
    tri(p, top, r, c);
    tri(p, r, bottom, c);
    tri(p, bottom, l, c);
    for (int i = nv - 12; i < nv; i += 3) {
        verts[i].a = alpha;
        verts[i + 1].a = verts[i + 2].a = 0;
    }
}

// Small broken wavelets on the two authored river planes. Keep the
// edges faint around the fishing float so the bite stays distinct.
static void puddles(const Game *g, float strength) {
    if (g->p.area != FIELD || greyDepth(eye.x, eye.z) < -16)
        return;
    float t = renderPose(g) * DT;
    int cx = (int)floorf(eye.x * .5f) * 2, cz = (int)floorf(eye.z * .5f) * 2;
    for (int j = cz - 6; j <= cz + 6; j += 2)
        for (int i = cx - 8; i <= cx + 8; i += 2) {
            unsigned seed = pattern(i, j);
            // Change the lattice only when crossing an even grid line.
            float x = i + (seed & 255) * .0065f, z = j + ((seed >> 8) & 255) * .0065f;
            if (!inView(x, z, 1) || greyDepth(x, z) < .38f || (x > 193.5f && x < 200.4f))
                continue;
            float d = dist(x - eye.x, z - eye.z);
            if (d > 7.1f)
                continue;
            float age = t * 1.575f + (seed >> 16) * .0000152587890625f;
            age -= floorf(age);
            float r = .027f + .28f * age;
            int a = (int)(140 * strength * (1 - age) * clamp((7.1f - d) * .73f, 0, 1));
            if (a < 10)
                continue;
            // Octagon corners use a shared unit circle and no per-ring trig.
            static const Point ring[] = {{1, 0},  {.707f, .707f},   {0, 1},  {-.707f, .707f},
                                         {-1, 0}, {-.707f, -.707f}, {0, -1}, {.707f, -.707f}};
            float y = waterline(x) + .025f;
            for (int k = 0; k < 8; k++) {
                if ((seed + k) % 5 == 0)
                    continue;
                Point u = ring[k], v = ring[(k + 1) % 8];
                int start = nv;
                quad((V){x + r * u.x, y, z + r * u.z}, (V){x + r * v.x, y, z + r * v.z},
                     (V){x + (r + .021f) * v.x, y, z + (r + .021f) * v.z},
                     (V){x + (r + .021f) * u.x, y, z + (r + .021f) * u.z}, 0xc1e9ee);
                for (int n = start; n < nv; n++)
                    verts[n].a = a;
            }
        }
}

static void drops(const Game *g, Weather w, V right) {
    float density = w.rain + w.snow;
    if (density < .025f)
        return;
    bool snow = w.snow > 0;
    int cx = (int)floorf(eye.x), cz = (int)floorf(eye.z);
    float t = renderPose(g) * DT;
    for (int j = cz - 10; j <= cz + 10; j++)
        for (int i = cx - 10; i <= cx + 10; i++) {
            unsigned key = pattern(i, j);
            if ((key & 255) > density * 245)
                continue;
            float phase = (key >> 16) * (.0000152587890625f);
            float x = i + ((key >> 8) & 255) * .00391f;
            float z = j + phase;
            float depth = (z - eye.z) * right.x - (x - eye.x) * right.z;
            if (depth < 1.2f || depth > 10 || !inView(x, z, .71f))
                continue;
            float height = snow ? 6.8f : 5.4f;
            float age = t * (snow ? .24f : 1.65f) + phase, gale = clamp(w.wind * 1.8f - .5f, 0, 1);
            age -= floorf(age);
            float y = eye.y + (1 - age) * height - 2.83f;
            float groundY = surface(g->p.area, x, z);
            if (y < groundY + .096f)
                continue;
            float fade = clamp((10 - depth) * .54f, 0, 1) * clamp((depth - 1.2f) * .87f, 0, 1);
            float width = .0019f * depth + .003f;
            if (snow) {
                x += .34f * sinf(t + phase * 13) - 1.6f * gale * (age - .5f);
                softDot((V){x, y, z}, width * 3.3f, width * 3.3f, 0xffffff, (int)(fade * 235),
                        right);
            } else {
                float h = .257f + ((key >> 8) & 7) * .018f;
                x -= age * .98f;
                tri((V){x - width * right.x, y, z - width * right.z},
                    (V){x + width * right.x, y, z + width * right.z}, (V){x + .071f, y + h, z},
                    0xe3faff);
                verts[nv - 3].a = verts[nv - 2].a = (int)(fade * 131);
                verts[nv - 1].a = 0;
            }
        }
}

// Pools follow the ground under doorway sconces and old bell lamps.
static void spill(float x, float z, float r, float strength) {
    if (!inView(x, z, r) || dist(eye.x - x, eye.z - z) > 26)
        return;
    V center = {x, surface(FIELD, x, z) + .031f, z};
    V last = {x, surface(FIELD, x, z + r) + .033f, z + r};
    for (int i = 1; i <= 12; i++) {
        float a = 2 * PI * i / 12, u = x + r * sinf(a), v = z + r * cosf(a);
        V edge = {u, surface(FIELD, u, v) + .033f, v};
        tri(center, last, edge, 0xffad49);
        verts[nv - 3].a = (int)(strength * 116);
        verts[nv - 1].a = verts[nv - 2].a = 0;
        last = edge;
    }
}
static void dusk(const Game *g, float amount, V right) {
    float t = renderPose(g) * DT;
    for (int i = 0; i < nhouses; i++) {
        const House *h = houses + i;
        float x = h->x + 1.08f, z = h->z - h->d - .31f;
        if (!inView(x, z, 3) || dist(x - eye.x, z - eye.z) > 25)
            continue;
        spill(x, z - .81f, 2.75f, amount);
        softDot((V){x, ground(h->x, h->z) + 1.9f, z - .22f}, .5f, .54f, 0xffb84b,
                (int)(102 * amount), right);
    }
    for (int i = -1; i <= 1; i += 2) {
        for (int j = -1; j <= 1; j += 2) {
            V p = {-3 + i * 1.1f, 2.58f, 1 + j * 1.67f};
            if (!inView(p.x, p.z, 2) || dist(eye.x - p.x, eye.z - p.z) > 27)
                continue;
            softDot(p, .83f, .83f, 0xffc14e, (int)(109 * amount), right);
            spill(p.x, p.z + j, 2.36f, amount);
        }
    }
    spill(8.27f, 1.8f, 3.76f, amount);
    // Motes gather in the grass across the river and in Willowwood.
    int u = (int)floorf(eye.x / 3), v = (int)floorf(eye.z / 3);
    for (int j = v - 5; j <= v + 5; j++)
        for (int i = u - 5; i <= u + 5; i++) {
            unsigned key = pattern(i, j);
            float x = i * 3 + (key & 255) * .0117f, z = j * 3 + ((key >> 8) & 255) * .0117f;
            float intensity = amount * clamp((16 - dist(x - eye.x, z - eye.z)) * .177f, 0, 1);
            if (intensity < .05f || !inView(x, z, 1) || (x > -65 && z < 18 && (key % 3) != 1))
                continue;
            float age = (key >> 16) * .001f + t * .847f;
            float glow = clamp(.21f + .87f * sinf(age * 1.98f), 0, 1);
            if (glow < .12f || solid(FIELD, x, z, .11f))
                continue;
            V light = {x + .6f * sinf(age), surface(FIELD, x, z) + .72f + .361f * sinf(age * 1.06f),
                       z + .36f * cosf(age)};
            softDot(light, .082f, .099f, 0xc6ffa4, (int)(250 * glow * intensity), right);
        }
}
enum { BANDS = 6, STEPS = 20, FLECK_REACH = 5 };
// It keeps its distance, as rainbows do, over the hills to the north. It leans
// west in the morning and east after noon. Both feet fade out above the trees.
static void rainbow(const Game *g, float strength) {
    static const Color paint[BANDS] = {0xff5b5b, 0xff9f43, 0xffe45c, 0x6fe07a, 0x55b4ff, 0xa57bf5};
    const float lean = g->p.clock < 6 * 60 * MINUTE_TICKS ? -.42f : .42f, rim = 31, band = 1.1f;
    V mid = {eye.x + 74 * sinf(lean), eye.y - 13, eye.z + 74 * cosf(lean)};
    float u = cosf(lean), v = -sinf(lean);
    for (int k = 0; k < STEPS; k++) {
        float a = PI * k / STEPS, b = PI * (k + 1) / STEPS;
        float ca = cosf(a), cb = cosf(b), sa = sinf(a), sb = sinf(b);
        if (!inView(mid.x + rim * ca * u, mid.z + rim * ca * v, 6) && !inView(mid.x + rim * cb * u, mid.z + rim * cb * v, 6))
            continue;
        int fade[2] = {(int)(150 * strength * clamp(sa * 1.8f - .5f, 0, 1)), (int)(150 * strength * clamp(sb * 1.8f - .5f, 0, 1))};
        if (!fade[0] && !fade[1])
            continue;
        for (int i = 0; i < BANDS; i++) {
            float r = rim - i * band, q = r - band;
            V p[4] = {{mid.x + r * ca * u, mid.y + r * sa, mid.z + r * ca * v}, {mid.x + r * cb * u, mid.y + r * sb, mid.z + r * cb * v},
                      {mid.x + q * cb * u, mid.y + q * sb, mid.z + q * cb * v}, {mid.x + q * ca * u, mid.y + q * sa, mid.z + q * ca * v}};
            // One triangle at a time, so each corner keeps its own fade.
            static const int corner[6] = {0, 1, 2, 0, 2, 3};
            int first = nv;
            tri(p[0], p[1], p[2], paint[i]);
            tri(p[0], p[2], p[3], paint[i]);
            for (int n = 0; n < 6; n++)
                verts[first + n].a = fade[corner[n] == 1 || corner[n] == 2];
        }
    }
}
// Petals in the orchard country, leaves under the amber trees, all going the
// way the wind is going.
static void flecks(const Game *g, float strength) {
    static const Color paints[SEASONS][4] = {{0xffc3d6, 0xe59a45, 0xfff1dc, 0xb7c957}, {0xf0923a, 0xffc24a, 0xd0553e, 0xb8762f}, {0xffffff, 0xe6f4ff, 0xffffff, 0xe6f4ff}, {0xffc3d6, 0xffffff, 0xffafcc, 0xffe3ee}};
    const Color *paint = paints[blooming(g->p.area) ? seasonOf(&g->p) : SUMMER];
    float t = renderPose(g) * DT;
    int cx = (int)floorf(eye.x / 3), cz = (int)floorf(eye.z / 3);
    for (int j = cz - FLECK_REACH; j <= cz + FLECK_REACH; j++)
        for (int i = cx - FLECK_REACH; i <= cx + FLECK_REACH; i++) {
            unsigned key = pattern(i, j);
            if ((key & 255) > strength * 420)
                continue;
            float age = t * .19f + (key >> 16) * .0000152587890625f;
            age -= floorf(age);
            float x = i * 3 + ((key >> 8) & 255) * .0117f - age * 4.2f, z = j * 3 + 1.5f + .5f * sinf(t * .9f + key % 7);
            float d = dist(x - eye.x, z - eye.z);
            if (d < 2 || d > 14 || !inView(x, z, .5f))
                continue;
            float y = surface(g->p.area, x, z) + .2f + 2.7f * (1 - age) + .24f * sinf(t * 2.3f + key % 11);
            // Pointed at both ends and folded down the middle, so it turns over in the light
            float turn = t * 3.1f + key % 5, spin = t * .7f + key % 9, c = cosf(turn), s = sinf(turn);
            V along = {cosf(spin), .35f * s, sinf(spin)}, wide = {-sinf(spin) * c, s, cosf(spin) * c}, up = {sinf(spin) * s, c, -cosf(spin) * s};
            V at = {x, y, z}, root = addV(at, scaleV(along, -.115f)), tip = addV(at, scaleV(along, .13f));
            V left = addV(at, addV(scaleV(wide, .072f), scaleV(up, .038f))), rightSide = addV(at, addV(scaleV(wide, -.072f), scaleV(up, .038f)));
            int first = nv, alpha = (int)(230 * clamp(age * 6, 0, 1) * clamp((1 - age) * 6, 0, 1) * clamp((14 - d) * .3f, 0, 1));
            Color ink = paint[key >> 5 & 3];
            tri(root, left, tip, ink);
            tri(root, tip, rightSide, shade(ink, .8f));
            for (int n = first; n < nv; n++)
                verts[n].a = alpha;
        }
}
// Where you've been. Two small dents at a time, filling in behind you.
static void footprints(const Game *g) {
    const Skies *s = &g->skies;
    int kept = s->steps < STEPS_KEPT ? s->steps : STEPS_KEPT;
    for (int k = 1; k <= kept; k++) {
        int i = (s->steps - k) % STEPS_KEPT;
        float x = s->step[i].x, z = s->step[i].z, d = dist(x - eye.x, z - eye.z);
        if (s->step[i].area != g->p.area || d > 16 || !inView(x, z, .3f))
            continue;
        float a = sinf(s->step[i].yaw), b = cosf(s->step[i].yaw);
        int alpha = (int)(125 * clamp((STEPS_KEPT - k) * .12f, 0, 1) * clamp((16 - d) * .4f, 0, 1)), first = nv;
        V p[6];
        for (int j = 0; j < 6; j++) {
            float m = j * PI / 3, u = .085f * sinf(m), v = .155f * cosf(m);
            p[j] = (V){x + u * b + v * a, 0, z - u * a + v * b};
            p[j].y = surface(g->p.area, p[j].x, p[j].z) + .034f;
        }
        for (int j = 1; j < 5; j++)
            tri(p[0], p[j], p[j + 1], 0x6f8fb8);
        for (int n = first; n < nv; n++)
            verts[n].a = alpha;
    }
}
void weatherEffects(const Game *g, Weather w) {
    // Reserve for every lattice point even if the frustum cull accepts
    // them all. A crowded scene can shed weather before it sheds actors.
    int reserve = 121 * 12 + 121 * 6 + 48 * (nhouses + 4) + 36;
    reserve += STEPS_KEPT * 12;
    reserve += w.bow > .02f ? BANDS * STEPS * 6 : 0;
#if defined(__APPLE__)
    // High and Ultra spend a bounded instance budget on precipitation.
    // Keep capacity for the river rings in the translucent world batch.
    if (appleDisplay.quality >= 2 && (g->page == PLAY || g->page == ANGLING) &&
        outside(g->p.area) && w.rain+w.snow >= .025f) {
        dfFXWeather(g->p.area,g->page == ANGLING,appleRainFloor);
        if (w.rain > .03f) reserve += 63*8*6;
    } else
#endif
    reserve += w.snow > 0 ? 441 * 12 : 441 * 3 + 63 * 8 * 6;
    if ((g->page != PLAY && g->page != ANGLING) || (!outside(g->p.area) && !openAir(g->p.area)) || g->p.area == TRAINING ||
        nv + reserve > COUNT(verts))
        return;
    V right = {cosf(yaw), 0, -sinf(yaw)};
    if (g->p.area == FIELD && w.sun < .68f)
        dusk(g, clamp((.68f - w.sun) * 1.72f, 0, 1), right);
    if (w.bow > .02f)
        rainbow(g, w.bow);
    // Leaves come down all autumn, and petals all spring, whatever the wind's up to.
    if (blooming(g->p.area) && (seasonOf(&g->p) == AUTUMN || seasonOf(&g->p) == SPRING))
        w.wind = fmaxf(w.wind, .52f);
    // The gusts come with the clouds. Rain soaks them out of the air.
    if (g->p.area != SPINE && w.wind > .3f && w.rain < .1f && !w.snow && (w.sun > .4f || g->p.area != FIELD))
        flecks(g, clamp((w.wind - .3f) * 2.2f, 0, 1));
    if (w.rain > .03f)
        puddles(g, w.rain);
#if defined(__APPLE__)
    // On the detailed presets the marks are clipped to the actual depth
    // of the ground after the scene has been drawn.
    if (appleDisplay.quality<2)
#endif
        footprints(g);
#if defined(__APPLE__)
    if (appleDisplay.quality >= 2 && outside(g->p.area)) return;
#endif
    if (w.rain > 0 || w.snow > 0)
        drops(g, w, right);
}
