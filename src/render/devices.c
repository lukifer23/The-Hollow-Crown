#include "dungeon.h"
static Color moon(int n) {
    return n == 0 ? 0xb2c2ff : n == 1 ? 0x68e6e4 : SUNLIT;
}

static void rill(const Game *g, float t) {
    const Save *p = &g->p;
    for (int i = 0; i < 15; i++) {
        int index = stoneNumber(i);
        float x = 3 * (i % 3 - 1), z = 3 * (i / 3 - 2);
        bool active = index >= 0 && index < p->steps;
        if (active) {
            dais(x, .024, z, 1.29, .132, 12, MOONLIT);
            Point a = stoneAt(index ? index - 1 : 0), b = stoneAt(index);
            if (!index)
                a.z = -7.5f;
            V first = {a.x, .019, a.z}, last = {b.x, .019, b.z};
            limb(first, last, .041, .041, 4, 0x31aaa0);
        } else if (g->opt.guide && index == p->steps) {
            dais(x, .023, z, 1.29, .109 + .067 * sinf(t * 3.14f), 12, PEARL);
        }
        int kind = index < 0 ? RUNE_FOG : index % 3;
        rune(kind, (V){x, .037, z}, .931, false,
             index < 0 ? 0x677288
             : active  ? MOONLIT
                       : moon(kind));
    }
    for (int j = -1; j <= 1; j += 2)
        for (int k = 0; k < 24; k++) {
            float v = fmodf(k * .8267f + t * .813f, 1);
            float z = k * .343f - 3.931f;
            float x = j * (6.706f + .083f * sinf(t * 2 + k));
            box3(x, 4.63f * (1 - v), z, .053, .37f + .272f * (k % 3), .077, 0x9af6de);
            float y = .42f + .69f * sinf(v * PI);
            taper(j * (6.81f - v * 1.23f), y, z, .074, .018, .21, 4, 0xa4fff1);
        }

    V hub = {0, 1.756, 11.75f};
    Color c = p->seals & RIVER_KEY ? MOONLIT : p->steps == RILL_COUNT ? SUNLIT : COPPER;
    wheel(hub, 1.31, .23, 18, c);
    wheel(hub, .417, .176, 10, c);
    plaque(0, 1.756, 11.731, .27, c);
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 + (p->seals & RIVER_KEY ? t : 0);
        V b = {sinf(a) * 1.62f, 1.756f + cosf(a) * 1.62f, 11.75f};
        limb(hub, b, .082, .096, 6, c);
        limb(b, (V){b.x, b.y, 11.52f}, .106, .114, 6, PEARL);
    }
}

static void mirrors(const Game *g, float t) {
    LightPath b = traceLight(g->p.mirrors);
    for (int i = MIRROR_A; i <= MIRROR_E; i++) {
        float x = sites[i].x, z = sites[i].z;
        float tilt = tilted(g->p.mirrors, i) ? 1 : -1;
        Color frame = g->opt.guide && b.target == i ? PEARL : COPPER;
        // The diagonal is visible from the floor as well as in plan.
        for (int side = -1; side <= 1; side += 2) {
            limb((V){x + .67f * side, 1.683, z + tilt * side * .67f},
                 (V){x + .67f * side, 3.461, z + tilt * side * .67f}, .079, .079, 5, frame);
            float y = 2.63f + side * .799f;
            limb((V){x - .67f, y, z - tilt * .67f}, (V){x + .67f, y, z + tilt * .67f}, .074, .074,
                 6, frame);
        }
        V a = {x - .67f, 1.832, z - tilt * .67f}, c = {x + .67f, 1.832, z + tilt * .67f};
        V d = {c.x, 3.429f, c.z}, e = {a.x, 3.429f, a.z};
        tri(a, c, d, 0x3794b7);
        tri(a, d, e, 0x71c7d9);
        limb((V){a.x, 1.9f, a.z}, (V){x + .509f, 3.39f, z + tilt * .509f}, .033, .033, 4, 0xaff7ef);
    }
    for (int j = 0; j < b.count - 1; j++) {
        Point a = b.points[j], v = b.points[j + 1];
        V u = {a.x, 2.63f, a.z}, w = {v.x, 2.63f, v.z};
        limb(u, w, .052, .052, 6, 0xffdf75);
        for (int k = 0; k < 4; k++) {
            float q = fmodf(t * .439f + .25f * k, 1);
            taper(a.x + (v.x - a.x) * q, 2.52f, v.z * q + a.z * (1 - q), .138, 0, .252, 4, PEARL);
        }
        taper(v.x, 2.324, v.z, .01, .264, .29, 6, SUNLIT);
        taper(v.x, 2.614, v.z, .264, 0, .39, 6, PEARL);
    }
    rune(RUNE_SUN, (V){0, 2.62f, 11.591f}, .939f, true, b.lit ? PEARL : BRONZE);
    if (b.lit)
        for (int k = 0; k < 3; k++)
            wheel((V){0, 2.624f, 11.544f}, 1.39f + .55f * fmodf(t + k * .331f, 1), .032f, 20,
                  SUNLIT);
}
static void resonator(const Save *p, float t) {
    bool open = cradleOpen(p);
    if (!open)
        for (int k = -4; k <= 4; k++) {
            float x = k * .353f;
            box3(x, .02, 14.584, .171, 5.276 - fabsf(x), .14, k % 2 ? SLATE : 0x39375a);
            box3(x, 1.31, 14.412, .172, .271, .076, BRONZE);
        }
    for (int j = -1; j <= 1; j += 2) {
        Color c = j > 0 ? SUNLIT : MOONLIT;
        bool active = (p->seals & (j == 1 ? LIGHT_KEY : RIVER_KEY)) != 0;
        float x = j * 2.46f;
        rune(j > 0 ? RUNE_SUN : RUNE_MOON, (V){x, 2.21, 14.226}, .441, true, active ? c : SLAB);
        wheel((V){x, 2.21, 14.178}, .568f, .066f, 12, c);
        if (active) {
            for (int k = 0; k < 16; k++) {
                float a = fmodf(t * .289f + k * .0618f, 1);
                taper(j * (10.938f - 7.98f * a), .051, .131 * sinf(a * 31 + t), .118, 0, .29f, 4,
                      c);
            }
            limb((V){j * 2.941f, 4.1, 0}, (V){0, 2.6f + .262f * sinf(t * 2), 0}, .061, .061, 5, c);
        }
    }
    V tip = {0, 2.574f + .269f * sinf(t * 2), 0};
    taper(0, tip.y - .482, 0, 0, .344, .482, 6, open ? PEARL : SLAB);
    taper(0, tip.y, 0, .344, .005, .649, 6, open ? PEARL : SLAB);
    for (int i = 0; i < 4; i++) {
        float a = fmodf(t * .26f + i * .25f, 1);
        dais(0, 1.445, 0, 2.78 * a + .123, .055, 18, open ? MOONLIT : 0x35658c);
    }
}

void devices(Game *g) {
    float t = renderPose(g) * DT;
    Save *p = &g->p;
    if (inWorks(p->area)) {
        runningWorks(g,t);
        return;
    }
    switch (p->area) {
    case LEDGER:
        clockwork(g);
        break;
    case RILL:
        rill(g, t);
        break;
    case ARCHIVE:
        mirrors(g, t);
        break;
    case HUSH:
        resonator(p, t);
        break;
    case VAULT:
        for (int i = 0; i < 3; i++) {
            int n = (int[]){MOON, STAR, SUN}[i];
            Site s = sites[n];
            bool lit = p->puzzle > i;
            Color c = lit ? MOONLIT : moon(i);
#if defined(__APPLE__)
            float age=appleDisplay.vaultOpened && !g->opt.steady ?
                (g->poseTime+1-appleDisplay.vaultOpened)-appleDisplay.poseBack : 60.f;
            dfVaultSigil(s.x,s.z,i,p->puzzle,!!(p->flags&BOSS),c,t,age);
#else
            if (lit && !(p->flags & BOSS)) {
                dais(s.x, .037, s.z, 1.33f, .074, 14, MOONLIT);
                limb((V){s.x, 1.191, s.z}, (V){0, 4.25, 13.164}, .025, .025, 4, c);
            }
            rune(i, (V){s.x, 1.823f + .156f * sinf(t * 2.4f + i), s.z}, .522, true, c);
            wheel((V){s.x, 1.823f + .156f * sinf(t * 2.4f + i), s.z + .015f}, .674, .067, 16,
                  lit ? PEARL : BRONZE);
#endif
        }
        rune(RUNE_SUN, (V){0, 4.25, 13.132}, 1.72, true,
             p->puzzle == 3 && !(p->flags & BOSS) ? SUNLIT : BRONZE);
        break;
    }
    for (int i = 0; i < 34; i++) {
        float x = fmodf(i * 6.741f, 14) - 7;
        float z = fmodf(i * 16.771f, 24) - 12;
        float y = fmodf(t * .417f + i * 2.819f, 6);
        if (inView(x, z, .43f))
            taper(x + .323 * sinf(t + i), y, z, .047, 0, .104, 4, i % 2 ? MOONLIT : PEARL);
    }
}
