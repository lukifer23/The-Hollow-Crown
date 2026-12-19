#include "rig.h"
#include <assert.h>

void rootJoint(Joint *j, V base, float yaw, float scale) {
    float s = sinf(yaw) * scale, c = cosf(yaw) * scale;
    *j = (Joint){base, {c, 0, -s}, {0, scale, 0}, {s, 0, c}};
}

// Rotate around the bind-space pivot in the parent's frame. Use rectangular
// bases so every vertex costs just one affine transform, independent of depth.
void rotateJoint(Joint *j, const Joint *parent, V hinge, float bend, float twist, float roll) {
    Joint k = *parent;
    V pivot = transform(parent, hinge);
    if (twist != 0) {
        float c = cosf(twist), s = sinf(twist);
        V old = k.x;
        k.x = addV(scaleV(k.x, c), scaleV(k.z, -s));
        k.z = addV(scaleV(k.z, c), scaleV(old, s));
    }
    if (bend != 0) {
        float c = cosf(bend), s = sinf(bend);
        V old = k.y;
        k.y = addV(scaleV(k.y, c), scaleV(k.z, s));
        k.z = addV(scaleV(k.z, c), scaleV(old, -s));
    }
    if (roll != 0) {
        float c = cosf(roll), s = sinf(roll);
        V old = k.x;
        k.x = addV(scaleV(k.x, c), scaleV(k.y, s));
        k.y = addV(scaleV(k.y, c), scaleV(old, -s));
    }
    k.pos = addV(pivot, scaleV(vector(&k, hinge), -1));
    *j = k;
}
void pigment(Rig *r, int index, Color tint) {
    assert(index >= 0 && index < MAX_PAINTS);
    for (int v = 0; v < 16; v++)
        r->palette[index][v] = shade(tint, .63f + v / 22.f);
}
void paintRig(Rig *r, const Color *palette, int n) {
    assert(n <= MAX_PAINTS);
    for (int i = 0; i < n; i++)
        pigment(r, i, palette[i]);
}
void drawModel(const Rig *r, const Model *m) {
    V out[1024];
    assert(m->count <= COUNT(out));
    for (int i = 0; i < m->count; i++) {
        JointPoint p = m->points[i];
        assert(p.joint < MAX_JOINTS);
        out[i] = transform(&r->pose[p.joint], (V){p.x / 1024.f, p.y / 1024.f, p.z / 1024.f});
    }
    for (int i = 0; i < m->triangles; i++) {
        Facet t = m->faces[i];
        assert(t.paint < MAX_PAINTS && t.light < 16 && t.a < m->count && t.b < m->count &&
               t.c < m->count);
        tri(out[t.a], out[t.b], out[t.c], r->palette[t.paint][t.light]);
    }
}
