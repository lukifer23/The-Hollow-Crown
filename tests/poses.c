#ifdef NDEBUG
#undef NDEBUG
#endif
#include "rig.h"
#include <assert.h>
#include <float.h>

static int peak, poseIndex;
static void bounds(void) {
    assert(nv > 300 && nv % 3 == 0 && nv < 6000);
    if (nv > peak)
        peak = nv;
    float low = FLT_MAX, high = -FLT_MAX;
    for (int i = 0; i < nv; i++) {
        Vertex v = verts[i];
        assert(fabsf(v.x) < 3 && fabsf(v.z) < 3 && fabsf(v.y) < 4);
        low = fminf(low, v.y);
        high = fmaxf(high, v.y);
    }
    if (low <= -.08f || low >= .42f || high <= 1.28f || high >= 3.6f)
        fprintf(stderr, "bad pose %d y %.3f .. %.3f\n", poseIndex, low, high);
    assert(low > -.08f && low < .42f && high > 1.28f && high < 3.6f);
    poseIndex++;
}
int main(void) {
    Joint base, elbow;
    V hinge = {.24f, .99f, .04f};
    rootJoint(&base, (V){6, 3, 4}, .85f, 1.05f);
    rotateJoint(&elbow, &base, hinge, .64f, .314f, 1.2f);
    V a = transform(&base, hinge), b = transform(&elbow, hinge);
    assert(dist(a.x - b.x, a.y - b.y) + fabsf(a.z - b.z) < .0001f);
    Game g = {.page = PLAY};
    for (int i = 0; i < TRACK; i++)
        for (int n = 0; n < 2; n++) {
            nv = 0;
            villager(&g, i, (V){0}, .36f, n ? 20 : 2);
            bounds();
        }
    for (int w = 0; w < COUNT(gear); w++)
        for (int i = 0; i < 144; i++) {
            g.p.coat = i % 3;
            g.p.style = (i / 3) % 3;
            g.p.hair = i % 5;
            g.p.skin = (i / 5) % 5;
            g.p.weapon = gear[w].id;
            g.attackId = g.p.weapon;
            g.attack = i < 72 ? i % 16 : 0;
            g.dodge = i >= 72 && i < 88 ? i % 16 : 0;
            g.shield = i > 115;
            g.stride = 1.19f;
            g.walk = i * PI / 24;
            nv = 0;
            traveler(&g, (V){0}, i * .45f);
            bounds();
        }
    printf("PASS 20 villager and 432 traveler poses, peak %d triangles\n", peak / 3);
}
