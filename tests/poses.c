#ifdef NDEBUG
#undef NDEBUG
#endif
#include "rig.h"
#include <assert.h>
#include <float.h>

static int peak, poseIndex;
static void creatureBounds(void) {
    assert(nv > 600 && nv % 3 == 0 && nv < 6144);
    for (int j = 0; j < nv; j++) {
        Vertex v = verts[j];
        assert(isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
        assert(fabsf(v.x) < 3 && fabsf(v.z) < 3 && v.y > -.07f && v.y < 3.33f);
    }
}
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
    for (int i = 0; i < RESIDENTS; i++)
        for (int n = 0; n < 2; n++) {
            nv = 0;
            villager(&g, actorSite(i), (V){0}, .36f, n ? 20 : 2);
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
    printf("PASS %d villager and 432 traveler poses, peak %d triangles\n", 2 * RESIDENTS, peak / 3);
    for (int i = 0; i < 120; i++) {
        float t = i * .1123f;
        nv = 0;
        drake((V){0}, t, t, 1, i % 2, (i % 3) / 2.f);
        creatureBounds();
        nv = 0;
        hare((V){0}, t, t, 1, t, (i % 5) / 4.f);
        creatureBounds();
    }
    puts("PASS 240 companion poses");
    for (int k = 0; k < KINDS; k++) {
        for (int i = 0; i < 96; i++) {
            float t = i * .061f;
            nv = 0;
            wildModel(k, (V){0}, t, t, t, i / 95.f, 1, (Point){0});
            assert(nv > 390 && nv < 5800);
            for (int j = 0; j < nv; j++)
                assert(fabsf(verts[j].x) < 2.3f && fabsf(verts[j].z) < 2.3f &&
                       verts[j].y > (k == SKIMMER ? -1.12f : -.071f) && verts[j].y < 3.13f);
        }
    }
    puts("PASS 384 field guide poses");
    for (int i = 0; i < 180; i++) {
        float t = i * .104f;
        nv = 0;
        sunhart((V){0}, t, t, t, i / 179.f, 1, true, .6f, (Point){0});
        creatureBounds();
        g.p.riding = 1;
        g.walk = t;
        nv = 0;
        traveler(&g, (V){0}, t);
        for (int j = 0; j < nv; j++)
            assert(isfinite(verts[j].y) && verts[j].y > .48f && verts[j].y < 3.5f);
    }
    puts("PASS 180 post runs and seated poses");
    for (int i = 0; i < 48; i++) {
        float angle = i * .131f;
        Point grade = {.33f * cosf(angle), .41f * sinf(angle)};
        nv = 0;
        sunhart((V){0}, 0, .271f, .014f, 0, 1, false, 0, grade);
        float feet[4] = {9, 9, 9, 9};
        for (int j = 0; j < nv; j++) {
            Vertex v = verts[j];
            int k = (v.x > 0) + 2 * (v.z > 0);
            feet[k] = fminf(feet[k], v.y - v.x * grade.x - v.z * grade.z);
        }
        for (int k = 0; k < 4; k++)
            assert(feet[k] > -.111f && feet[k] < .122f);
    }
    puts("PASS grade changes under all four hooves");
    for (int kind = 0; kind < SPECIES; ++kind) {
        float low = 10, high = -10;
        int most = 0;
        for (int i = 0; i < 180; ++i) {
            float t = i * .164f;
            const Species *s = species + kind;
            Enemy foe = {.state = i < 72    ? CHASE
                                  : i < 156 ? WARNING
                                            : RECOVER,
                         .walk = t,
                         .speed = i < 72 ? s->speed : 0,
                         .yaw = t * .35f,
                         .pulse = kind == WARDEN && i % 2,
                         .wind = (i >= 72 && i < 156) ? 156 - i : 0,
                         .stun = i > 172,
                         .flash = i % 32 < 9 ? i % 32 : 0,
                         .wait = i >= 156 ? s->rest + 156 - i : 0};
            nv = 0;
            opponent(&foe, kind, (V){0}, t);
            assert(nv > 300 && nv % 3 == 0 && nv < 8400);
            if (nv > most)
                most = nv;
            for (int j = 0; j < nv; j++) {
                Vertex v = verts[j];
                assert(isfinite(v.y) && fabsf(v.x) < 3 && fabsf(v.z) < 3);
                low = fminf(low, v.y);
                high = fmaxf(high, v.y);
            }
        }
        printf("Opponent %d height %.3f..%.3f peak %d triangles\n", kind, low, high, most / 3);
        fflush(stdout);
        assert(low > -.08f && high < 4.7f);
    }
    printf("PASS %d opponent poses\n", SPECIES * 180);
}
