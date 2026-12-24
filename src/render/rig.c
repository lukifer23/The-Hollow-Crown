#include "rig.h"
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
#ifndef TEKKO
    _Static_assert(MAX_PAINTS <= 32, "one paint bit per dye");
    r->paints = 0;
#endif
    for (int i = 0; i < n; i++)
        pigment(r, i, palette[i]);
}
static void modelVertices(const Rig *r, const Model *m, V *out) {
    assert(m->count <= 1024);
    for (int i = 0; i < m->count; i++) {
        const JointPoint *p = m->points + i;
        assert(p->joint < MAX_JOINTS);
        out[i] = transform(&r->pose[p->joint], (V){p->x / 1024.f, p->y / 1024.f, p->z / 1024.f});
    }
}
// People are most of what moves in a busy view, so this writes its vertices
// in place. The bytes are the ones that tri() would have written. Faces whose
// backs can't be seen are left out when they're turned away. See backs.c.
void drawModel(const Rig *r, const Model *m) {
    _Static_assert(sizeof(Vertex) == 16 && offsetof(Vertex, r) == 12, "three floats and four bytes");
    V out[1024];
    modelVertices(r, m, out);
    if (nv + 3 * m->triangles > COUNT(verts))
        abort();
    // Left hands are right hands in a mirror, and a mirror turns every face over.
    float turned[MAX_JOINTS];
    for (int i = 0; i < m->count; i++) {
        int k = m->points[i].joint;
        if (i && k == m->points[i - 1].joint)
            continue;
        const Joint *j = r->pose + k;
        turned[k] = (j->x.y * j->y.z - j->x.z * j->y.y) * j->z.x + (j->x.z * j->y.x - j->x.x * j->y.z) * j->z.y +
                            (j->x.x * j->y.y - j->x.y * j->y.x) * j->z.z < 0
                        ? -1
                        : 1;
    }
    Vertex *to = verts + nv;
    for (int i = 0; i < m->triangles; i++) {
        const Facet *t = m->faces + i;
        assert(t->paint < MAX_PAINTS && t->light < 32 && t->a < m->count && t->b < m->count &&
               t->c < m->count);
#ifndef TEKKO
        assert(r->paints & (UINT32_C(1) << t->paint));
#endif
        const V *a = out + t->a, *b = out + t->b, *d = out + t->c;
        if (t->light & BACK_HIDDEN) {
            float ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
            float vx = d->x - a->x, vy = d->y - a->y, vz = d->z - a->z;
            if (((uy * vz - uz * vy) * (eye.x - a->x) + (uz * vx - ux * vz) * (eye.y - a->y) + (ux * vy - uy * vx) * (eye.z - a->z)) * turned[m->points[t->a].joint] < 0)
                continue;
        }
        Color c = r->palette[t->paint][t->light & 15];
        unsigned char red = c >> 16, green = c >> 8, blue = c;
        to[0] = (Vertex){a->x, a->y, a->z, red, green, blue, 255};
        to[1] = (Vertex){b->x, b->y, b->z, red, green, blue, 255};
        to[2] = (Vertex){d->x, d->y, d->z, red, green, blue, 255};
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
