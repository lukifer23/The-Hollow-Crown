#include "visibility.h"
#ifdef __ARM_NEON
#include <arm_neon.h>
typedef float32x4_t Corner;
static inline Corner lower(Corner a, Corner b) { return vminq_f32(a, b); }
static inline Corner upper(Corner a, Corner b) { return vmaxq_f32(a, b); }
#elif defined(__SSE2__)
#include <emmintrin.h>
typedef __m128 Corner;
static inline Corner lower(Corner a, Corner b) { return _mm_min_ps(a, b); }
static inline Corner upper(Corner a, Corner b) { return _mm_max_ps(a, b); }
#endif

#if defined(__ARM_NEON) || defined(__SSE2__)
// Coordinates are finite game metres. Mask off RGBA before the comparison
// so even a white corner cannot inject a signalling NaN.
static inline Corner xyz(const Vertex *v) {
    Corner a;
    _Static_assert(sizeof a == sizeof *v, "one vertex per register");
    memcpy(&a, v, sizeof a);
#ifdef __ARM_NEON
    return vsetq_lane_f32(0, a, 3);
#else
    return _mm_and_ps(a, _mm_castsi128_ps(_mm_set_epi32(0, -1, -1, -1)));
#endif
}
#endif

Bounds measure(const Vertex *data, int count) {
    if (!count)
        return (Bounds){.lo = {1, 1, 1}};
    V lo = {data->x, data->y, data->z}, hi = lo;
    int k = 1;
#if defined(__ARM_NEON) || defined(__SSE2__)
    if (count >= 32) {
        Corner low = xyz(data), high = low;
        for (; k < count; k++) {
            Corner a = xyz(data + k);
            low = lower(low, a);
            high = upper(high, a);
        }
        lo = (V){low[0], low[1], low[2]};
        hi = (V){high[0], high[1], high[2]};
    }
#endif
    for (; k < count; ++k) {
        const Vertex *p = data + k;
        if (p->x < lo.x)
            lo.x = p->x;
        if (p->y < lo.y)
            lo.y = p->y;
        if (p->z < lo.z)
            lo.z = p->z;
        if (p->x > hi.x)
            hi.x = p->x;
        if (p->y > hi.y)
            hi.y = p->y;
        if (p->z > hi.z)
            hi.z = p->z;
    }
    return (Bounds){lo, hi};
}

// Use a smaller rectangle inside the opaque core shared by house()
// and its distant silhouette. Stay beyond the widest lens' near plane.
// A missing wall only submits more triangles.
static void screenWall(Frustum *f, int axis, float delta, float reach, float offset, float width,
                       float bottom, float top) {
    float d = fabsf(delta) - reach + .065f;
    if (d < .78f || d > 29 || f->walls == COUNT(f->wall))
        return;
    float inv = 1.f / d;
    width -= .145f;
    f->wall[f->walls++] =
        (ScreenWall){d + .36f,  (offset - width) * inv,  (offset + width) * inv, bottom * inv,
                     top * inv, delta < 0 ? -axis : axis};
}

static bool screenedByWalls(const Frustum *f, const Bounds *b) {
    float x = b->lo.x - f->eye.x, X = b->hi.x - f->eye.x;
    float z = b->lo.z - f->eye.z, Z = b->hi.z - f->eye.z;
    float y = b->lo.y - f->eye.y, Y = b->hi.y - f->eye.y;
    for (int k = 0; k < f->walls; k++) {
        const ScreenWall *w = f->wall + k;
        bool east = w->axis == 1 || w->axis == -1;
        float a = east ? x : z, bmax = east ? X : Z;
        float near = w->axis > 0 ? a : -bmax, far = w->axis > 0 ? bmax : -a;
        if (near < w->depth)
            continue;
        // Each edge of the rectangle forms a plane through the eye.
        // Require every corner, including eaves and treetops, behind
        // all four. The sign of the slope chooses the limiting corner.
        if ((east ? z : x) < w->left * (w->left > 0 ? far : near) ||
            (east ? Z : X) > w->right * (w->right < 0 ? far : near) ||
            y < w->bottom * (w->bottom > 0 ? far : near) || Y > w->top * (w->top < 0 ? far : near))
            continue;
        return true;
    }
    return false;
}

// Match the unshifted FIELD vertex shader. For each clip plane, take
// the corner farthest inside. If even that corner fails, the whole
// range misses the screen. Include a small margin for edge rounding.
Frustum openLens(float yawRadians, float pitchRadians, float scale, V origin) {
    float s = sinf(yawRadians), c = cosf(yawRadians);
    float down = sinf(pitchRadians), level = cosf(pitchRadians);
    float u = 1.36f * scale / WORLD_WIDE, v = 1.8133f * scale;
    V near = {s * level, -down, c * level};
    Frustum f = {
        .side = {{{near.x, near.y, near.z}, -.27f},
                 {{-near.x, -near.y, -near.z}, 313},
                 {{near.x + u * c, near.y, near.z - u * s}, .04f},
                 {{near.x - u * c, near.y, near.z + u * s}, .04f},
                 {{near.x + v * s * down, near.y + v * level, near.z + v * c * down}, .04f},
                 {{near.x - v * s * down, near.y - v * level, near.z - v * c * down}, .04f}}};
    for (int i = 0; i < 6; ++i) {
        V n = f.side[i].normal;
        f.side[i].offset -= n.x * origin.x + n.y * origin.y + n.z * origin.z;
    }
    f.eye = origin;
    return f;
}

Frustum landscapeLens(float yawRadians, float pitchRadians, float scale, V origin) {
    // Only the main survey can assume Brindlewick's houses screen a view.
    Frustum f = openLens(yawRadians, pitchRadians, scale, origin);
    float s = sinf(yawRadians), c = cosf(yawRadians);
    if (fabsf(origin.x) < 64 && fabsf(origin.z) < 64)
        for (int k = 0; k < nhouses; k++) {
            House h = houses[k];
            float x = h.x - origin.x, z = h.z - origin.z;
            if (x * x + z * z > 34 * 34 || x * s + z * c < -6)
                continue;
            float y = ground(h.x, h.z) - origin.y;
            screenWall(&f, 1, x, h.w, z, h.d, y - .86f, y + h.h - .135f);
            screenWall(&f, 2, z, h.d, x, h.w, y - .86f, y + h.h - .135f);
        }
    { // Iris's wagon, from the boards to the top of its cloth roof
        float x = WAGON_X - origin.x, z = WAGON_Z - origin.z, y = ground(WAGON_X, WAGON_Z) - origin.y;
        if (x * x + z * z < 34 * 34 && x * s + z * c > -6)
            screenWall(&f, 2, z, .02f, x, 2.12f, y + .67f, y + 3.2f);
    }
    // Both Saltwake LODs keep the continuous limewashed wall under
    // the roof. Leave off the foundation lip, grates and awnings.
    if (origin.z < -514 && origin.z > -675 && origin.x > -8)
        for (int k = 0; k < nTideHouses; ++k) {
            const TideHouse *h = tideHouses + k;
            float x = h->x - origin.x, z = h->z - origin.z;
            if (x * x + z * z > 34 * 34 || x * s + z * c < -6)
                continue;
            float y = ground(h->x, h->z) - origin.y;
            screenWall(&f, 1, x, h->w, z, h->d, y - 1.57f, y + .61f * h->h - .21f);
            screenWall(&f, 2, z, h->d, x, h->w, y - 1.57f, y + .61f * h->h - .21f);
        }
    const int halls[] = {BARLEY, SPLIT_MILL, SHAREHOUSE, SUN_REST, LAMP_HOUSE};
    for (int k = 0; k < COUNT(halls); k++) {
        const Waymark *m = waymarks + halls[k];
        float x = m->x - origin.x, z = m->z - origin.z;
        if (x * x + z * z > 34 * 34 || x * s + z * c < -6)
            continue;
        float y = ground(m->x, m->z) - origin.y, top = y + eaveHeight(m->kind) - .17f;
        screenWall(&f, 1, x, m->w, z, m->d, y - 1.65f, top);
        screenWall(&f, 2, z, m->d, x, m->w, y - 1.65f, top);
    }
    return f;
}

bool inFrustum(const Frustum *f, const Bounds *b) {
    if (b->lo.x > b->hi.x)
        return false;
    for (int i = 0; i < 6; ++i) {
        V n = f->side[i].normal;
        float x = n.x < 0 ? b->lo.x : b->hi.x;
        float y = n.y < 0 ? b->lo.y : b->hi.y;
        float z = n.z < 0 ? b->lo.z : b->hi.z;
        if (n.x * x + n.y * y + n.z * z + f->side[i].offset < 0)
            return false;
    }
    if (f->walls && screenedByWalls(f, b)) {
        stats.wallCuts++;
        return false;
    }
    if (behindRidge(f, b)) {
        stats.ridgeCuts++;
        return false;
    }
    return true;
}
