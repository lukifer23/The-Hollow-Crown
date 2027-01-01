#include "rig.h"
#if defined(__APPLE__)
#include "DFFigures.h"
#endif
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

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
#ifndef TEKKO
    r->paints |= UINT32_C(1) << index;
#endif
    // Everybody's boots are the same brown. Mix each color once.
    static struct {
        Color tint, shades[16];
        bool mixed;
    } dye[256];
    int k = (tint * 2654435761u) >> 24;
    if (!dye[k].mixed || dye[k].tint != tint) {
        dye[k].tint = tint;
        dye[k].mixed = true;
        for (int v = 0; v < 16; v++)
            dye[k].shades[v] = shade(tint, .63f + v / 22.f);
    }
    memcpy(r->palette[index], dye[k].shades, sizeof dye[k].shades);
}
void paintRig(Rig *r, const Color *palette, int n) {
    assert(n <= MAX_PAINTS);
#if defined(__APPLE__)
    r->finish = NULL;
#endif
#ifndef TEKKO
    _Static_assert(MAX_PAINTS <= 32, "one paint bit per dye");
    r->paints = 0;
#endif
    for (int i = 0; i < n; i++)
        pigment(r, i, palette[i]);
}
void modelVertices(const Rig *r, const Model *m, V *out) {
    assert(m->count <= 1024);
    for (int i = 0; i < m->count; i++) {
        const JointPoint *p = m->points + i;
        assert(p->joint < MAX_JOINTS);
        out[i] = transform(&r->pose[p->joint], (V){p->x / 1024.f, p->y / 1024.f, p->z / 1024.f});
    }
}
// People are most of what moves in a busy view, so this writes its vertices
// in place, four numbers at a time. The bytes are the ones that tri() would
// have written. Faces whose backs can't be seen are left out when they're
// turned away. See backs.c.
typedef float Four __attribute__((vector_size(16)));
typedef uint32_t Bits __attribute__((vector_size(16)));
typedef int16_t Packed __attribute__((vector_size(8)));
static inline Four four(V v) {
    return (Four){v.x, v.y, v.z, 0};
}
#if defined(DF_IOS_PORT)
void drawModel(const Rig *r, const Model *m) {
    drawModelFrom(r, m, eye);
}
void drawModelFrom(const Rig *r, const Model *m, V viewer) {
#else
void drawModel(const Rig *r, const Model *m) {
    const V viewer = eye;
#endif
#if defined(__APPLE__)
    if (dfFigureModel(r,m)) return;
#endif
    _Static_assert(sizeof(Vertex) == 16 && offsetof(Vertex, r) == 12, "three floats and four bytes");
    _Static_assert(sizeof(JointPoint) == 8 && offsetof(JointPoint, z) == 4, "three small numbers and a joint");
    Four out[1024];
    // Left hands are right hands in a mirror, and a mirror turns every face over.
    // The spare lane carries the first joint's handedness to its faces.
    // Subtraction and tests below use only xyz. Color replaces it on output.
    const Facet *faces = m->faces;
    int triangles = m->triangles;
    Four x = {0}, y = {0}, z = {0}, pos = {0};
    assert(m->count <= 1024);
    if (nv + 3 * m->triangles > COUNT(verts))
        abort();
    for (int i = 0, last = -1; i < m->count; i++) {
        const JointPoint *p = m->points + i;
        if (p->joint != last) {
            last = p->joint;
            assert(last < MAX_JOINTS);
            const Joint *j = r->pose + last;
            x = four(j->x), y = four(j->y), z = four(j->z), pos = four(j->pos);
            float det = (j->x.y * j->y.z - j->x.z * j->y.y) * j->z.x +
                        (j->x.z * j->y.x - j->x.x * j->y.z) * j->z.y +
                        (j->x.x * j->y.y - j->x.y * j->y.x) * j->z.z;
            pos[3] = det < 0 ? -1 : 1;
        }
        Packed k;
        memcpy(&k, p, sizeof k);
        Four at = __builtin_convertvector(k, Four) * (1.f / 1024);
        out[i] = pos + (x * __builtin_shufflevector(at, at, 0, 0, 0, 0) +
                        (y * __builtin_shufflevector(at, at, 1, 1, 1, 1) + z * __builtin_shufflevector(at, at, 2, 2, 2, 2)));
    }
    Vertex *to = verts + nv;
    for (int i = 0; i < triangles; i++) {
        const Facet *t = faces + i;
        assert(t->paint < MAX_PAINTS && t->light < 32 && t->a < m->count && t->b < m->count &&
               t->c < m->count);
#ifndef TEKKO
        assert(r->paints & (UINT32_C(1) << t->paint));
#endif
        Four a = out[t->a], b = out[t->b], d = out[t->c];
        if (t->light & BACK_HIDDEN) {
            Four u = b - a, v = d - a;
            float facing = (u[1] * v[2] - u[2] * v[1]) * (viewer.x - a[0]) +
                           (u[2] * v[0] - u[0] * v[2]) * (viewer.y - a[1]) +
                           (u[0] * v[1] - u[1] * v[0]) * (viewer.z - a[2]);
            if (facing * a[3] < 0)
                continue;
        }
        // The color goes where the fourth number was. Red comes first in memory
        uint32_t c = __builtin_bswap32(r->palette[t->paint][t->light & 15]) >> 8 | 0xff000000u;
#if defined(__APPLE__)
        if (r->finish && r->finish[t->paint])
            c = (c & 0xffffffu) | ((uint32_t)r->finish[t->paint] << 24);
#endif
        Bits one = (Bits)a, two = (Bits)b, three = (Bits)d;
        one[3] = two[3] = three[3] = c;
        memcpy(to, &one, 16);
        memcpy(to + 1, &two, 16);
        memcpy(to + 2, &three, 16);
        to += 3;
    }
    nv = to - verts;
}

// Sweep upward through the rest pose. Each facet keeps its neighbours
// until the band of light reaches it, then folds around its own centre.
// A few sparks float on. Their paths are stable at any rendering cadence.
void drawEmbers(const Rig *r, const Model *m, int remaining, float height) {
    int age = STILL_TICKS - remaining;
    if (!remaining || age < 7) {
        drawModel(r, m);
        return;
    }
    V vertices[1024];
    modelVertices(r, m, vertices);
    for (int i = 0; i < m->triangles; i++) {
        Facet f = m->faces[i];
        f.light &= 15;
#ifndef TEKKO
        assert(f.paint < MAX_PAINTS && (r->paints & (UINT32_C(1) << f.paint)));
#endif
        float y = (m->points[f.a].y + m->points[f.b].y + m->points[f.c].y) / (3072.f * height);
        int hash = (i * 67 + f.b * 11) % 101;
        float moved = age - 7 - 8 * clamp(y, 0, 1) - .044f * hash;
        if (moved > 27)
            continue;
        V a = vertices[f.a], b = vertices[f.b], c = vertices[f.c];
        if (moved <= 0) {
            tri(a, b, c, r->palette[f.paint][f.light]);
            continue;
        }
        V center = scaleV(addV(a, addV(b, c)), 1.f / 3);
        Color gold = hash < 43 ? 0xffc351 : hash < 87 ? 0xfff6a6 : 0x6cfdf5;
        if (moved < 12) {
            float k = moved / 12;
            V shift = addV(scaleV(center, k), (V){0, .29f * k * k, 0});
            tri(addV(scaleV(a, 1 - k), shift), addV(scaleV(b, 1 - k), shift),
                addV(scaleV(c, 1 - k), shift), k < .28f ? 0xffffed : gold);
        }
        if (i % 17 || moved < 3)
            continue;
        float u = (moved - 3) / 24, theta = hash * 2.4f + u * 3.06f;
        float d = (.35f + .006f * hash) * u;
        float size = .065f * (1 - u * u);
        V p = addV(center, (V){d * cosf(theta), u * (1.05f + .007f * hash), d * sinf(theta)});
        V l = addV(p, (V){-size, 0, 0}), h = addV(p, (V){size, 0, 0});
        V tip = addV(p, (V){0, 2 * size, 0}), tail = addV(p, (V){0, -size, .68f * size});
        tri(l, h, tip, gold);
        tri(l, tail, tip, 0xffffef);
        tri(h, tail, tip, gold);
        tri(l, h, tail, 0xff8c32);
    }
}
