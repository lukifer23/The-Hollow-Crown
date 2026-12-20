#include "visibility.h"

Bounds measure(const Vertex *data, int count) {
    if (!count)
        return (Bounds){.lo = {1, 1, 1}};
    V lo = {data->x, data->y, data->z}, hi = lo;
    for (int k = 1; k < count; ++k) {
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

// Match the unshifted FIELD vertex shader. For each clip plane, take
// the corner farthest inside. If even that corner fails, the whole
// range misses the screen. Include a small margin for edge rounding.
Frustum landscapeLens(float yawRadians, float pitchRadians, float scale, V origin) {
    float s = sinf(yawRadians), c = cosf(yawRadians);
    float down = sinf(pitchRadians), level = cosf(pitchRadians);
    float u = 1.36f * scale, v = 1.8133f * scale;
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
    return true;
}
