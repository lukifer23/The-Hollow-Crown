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
    float t = g->poseTime * DT;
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
    float t = g->poseTime * DT;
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
            float age = t * (snow ? .24f : 1.65f) + phase;
            age -= floorf(age);
            float y = eye.y + (1 - age) * height - 2.83f;
            float groundY = surface(g->p.area, x, z);
            if (y < groundY + .096f)
                continue;
            float fade = clamp((10 - depth) * .54f, 0, 1) * clamp((depth - 1.2f) * .87f, 0, 1);
            float width = .0019f * depth + .003f;
            if (snow) {
                x += .34f * sinf(t + phase * 13);
                softDot((V){x, y, z}, width * 2.4f, width * 2.4f, 0xffffff, (int)(fade * 230),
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
    float t = g->poseTime * DT;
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
void weatherEffects(const Game *g, Weather w) {
    // Reserve for every lattice point even if the frustum cull accepts
    // them all. A crowded scene can shed weather before it sheds actors.
    int reserve = 121 * 12 + 48 * (nhouses + 4) + 36;
    reserve += w.snow > 0 ? 441 * 12 : 441 * 3 + 63 * 8 * 6;
    if ((g->page != PLAY && g->page != ANGLING) || !outside(g->p.area) ||
        nv + reserve > COUNT(verts))
        return;
    V right = {cosf(yaw), 0, -sinf(yaw)};
    if (g->p.area == FIELD && w.sun < .68f)
        dusk(g, clamp((.68f - w.sun) * 1.72f, 0, 1), right);
    if (w.rain > .03f)
        puddles(g, w.rain);
    if (w.rain > 0 || w.snow > 0)
        drops(g, w, right);
}
