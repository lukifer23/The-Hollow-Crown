#include "rig.h"

// Bunting hangs off the back of the real stable. No freestanding posts
// or rails in the herding space for a sheep or rider to run into.
static void flags(const Game *g, float t) {
    const Waymark *b = waymarks + BARLEY;
    float z = b->z - b->d - .84f, y = ground(b->x, b->z);
    float sway = .22f + .2f * weatherAt(&g->p).wind;
    V ends[2];
    for (int i = 0; i < 2; i++) {
        float x = b->x + (i ? 4.3f : -4.3f);
        ends[i] = (V){x, y + 3.94f, z};
        limb((V){x, y + 1.37f, z}, ends[i], .096f, .069f, 5, 0x663744);
        taper(x, y + 3.92f, z, .167f, 0, .39f, 5, 0xffce64);
    }
    V start = ends[0];
    for (int i = 0; i < 9; i++) {
        float u = (i + 1) / 9.f;
        V v = {start.x + 8.6f / 9, y + 3.94f - 0.5f * sinf(PI * u), z};
        limb(start, v, .027f, .026f, 4, 0x5c3745);
        int k = i / 3;
        V tip = {(start.x + v.x) * .5f, v.y - (i % 3 == 1 ? 1.24f : .655f),
                 z - .33f + sway * sinf(t * 3.3f + .77f * i)};
        Color c = i % 3 == 1 ? gannetEwes[k].ribbon : 0xffe8b3;
        tri(start, v, tip, c);
        if (i % 3 == 1 && (inFold(&g->p) & (1 << k)))
            taper(tip.x, tip.y - .21f, tip.z, .154f, .061f, .27f, 6, 0xf7c44b);
        start = v;
    }
}

static void patch(Point q, float t, float d) {
    // A low carpet broken up into scallops. Only nearby seed heads sway.
    for (int i = 0; i < (d > 25 ? 11 : 22); i++) {
        float u = i * 2.39996f, r = .71f + sqrtf(i) * .578f;
        float x = q.x + cosf(u) * r, z = q.z + sinf(u) * r;
        float y = ground(x, z);
        Color bud = i % 3 == 0 ? 0xffc198 : i % 3 == 1 ? 0xf57584 : 0xc44666;
        if (d < 19) {
            V at = {x, y - .02f, z};
            V top = {x + .082f * sinf(t * 2.55f + x), y + .27f + .058f * sinf(i), z};
            tri((V){x - .09f, y - .07f, z}, (V){x + .05f, y - .07f, z}, top, 0x316557);
            tri(at, (V){x + .25f, y + .18f, z + .12f}, (V){x, y + .14f, z}, 0x70ac65);
            taper(top.x, top.y - .04f, z, .161f, .054f, .187f, 5, bud);
        } else
            taper(x, y + .094f, z, .27f, .082f, .16f, 4, bud);
    }
}

void gannetFlock(const Game *g) {
    const Flock *f = &g->flock;
    if (!f->near || g->p.area != FIELD || g->page <= CREATE)
        return;
    float t = g->poseTime * DT;
    if (inView(68, -81, 7) && dist(eye.x - 68, eye.z + 81) < 56)
        flags(g, t);
    for (int i = 0; i < EWES; i++) {
        const Ewe *e = f->ewes + i;
        const Yearling *h = gannetEwes + i;
        for (int k = 0; k < 2; k++) {
            Point q = k ? h->grazing : h->clover;
            float d = dist(eye.x - q.x, eye.z - q.z);
            if (d < 37 && inView(q.x, q.z, 4.6f))
                patch(q, t, d);
        }
        float x = e->at.x, z = e->at.z, d = dist(eye.x - x, eye.z - z);
        if (d >= 38 || !inView(x, z, 1.65f))
            continue;
        float y = ground(x, z);
        if (d < 4 && blocksView(g, (V){x, y + 1, z}, .55f))
            continue;
        // The wool catches pollen again on the daily climb. Coming back
        // through the flags brushes it white.
        float pink = clamp((-z - 88) * .078f, .62f, 1);
        if (inFold(&g->p) & (1 << i))
            pink = clamp((-z - 89) * .055f, 0, 1);
        hillSheep((V){x, y, z}, e->yaw, t + i * 2.47f, e->phase, e->pace, h->size,
                  footing(FIELD, x, z, e->yaw, h->size), i, pink, 1);
        if (d < 26)
            contact(FIELD, x, z, .5f, .62f, 136);
        ++stats.actors;
    }
}
