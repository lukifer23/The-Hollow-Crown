#include "game.h"
#include "roster.h"

// Each jump is chosen on the beat, so moving behind cover before it
// sounds breaks that link. A defeated foe can still pass on the light.
static int findTarget(const Game *g, Point from, bool first, float angle, Foes visited) {
    const Save *p = &g->p;
    float range = first ? weapon(STAFF)->reach : 8.f;
    float best = 1e5f;
    int choice = -1;
    float s = sinf(angle), c = cosf(angle);
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if (!hostile(g, i) || (visited & (foe(i))))
            continue;
        const Enemy *e = &g->enemy[i];
        float dx = e->x - from.x, dz = e->z - from.z, d = dist(dx, dz);
        if (d > range)
            continue;
        float score = d;
        if (first) {
            float across = fabsf(dx * c - dz * s), depth = dx * s + dz * c;
            float extent = species[encounters[i].kind].radius + .191f;
            if (depth <= 0 || across > extent)
                continue;
            score = depth + .04f * across;
        }
        if (score < best && missileLine(p->area, from.x, from.z, e->x, e->z)) {
            choice = i;
            best = score;
        }
    }
    return choice;
}

// A forecast from the current positions only. The gameplay path is
// independently tested on the three contact ticks.
int previewWeave(const Game *g, int targets[LINKS]) {
    const Save *p = &g->p;
    if (!g->shield || p->weapon != STAFF || rank(p, SORCERY) < 2 || g->cool ||
        g->fight.action.counter || g->mana < spellCost(p) + WEAVE_EXTRA || g->dodge || g->y ||
        p->riding || g->wild.progress)
        return 0;
    int n = assistedTarget(g, STAFF);
    float angle = p->yaw;
    if (n >= 0)
        angle = atan2f(g->enemy[n].x - p->x, g->enemy[n].z - p->z);
    Point from = {p->x, p->z};
    Foes used = 0;
    for (int i = 0; i < LINKS; i++) {
        int k = findTarget(g, from, i == 0, angle, used);
        if (k < 0)
            return i;
        targets[i] = k;
        used |= foe(k);
        from = (Point){g->enemy[k].x, g->enemy[k].z};
    }
    return LINKS;
}

static RayEnd missed(const Game *g) {
    const Save *p = &g->p;
    float s = sinf(g->face), c = cosf(g->face);
    float x = p->x, z = p->z;
    for (int k = 1; k <= 48; k++) {
        float u = p->x + s * (k * .25f), v = p->z + c * (k * .25f);
        if (!missileLine(p->area, x, z, u, v))
            break;
        x = u;
        z = v;
    }
    return (RayEnd){x, surface(p->area, x, z) + 1.24f, z};
}

void weaveSpell(Game *g, int age) {
    if (age < WEAVE_CAST || age > WEAVE_LAST || (age - WEAVE_CAST) % LINK_BEATS)
        return;
    int link = (age - WEAVE_CAST) / LINK_BEATS;
    Sequence *a = &g->fight.action;
    StarPath *path = &a->stars;
    if (path->count != link || (link && !a->struck))
        return;
    Point from = {g->p.x, g->p.z};
    if (link) {
        RayEnd tip = path->end[link - 1];
        from = (Point){tip.x, tip.z};
    }
    int n = findTarget(g, from, !link, g->face, a->struck);
    if (n < 0) {
        if (!link) {
            RayEnd tip = missed(g);
            path->end[path->count++] = tip;
            impact(g, tip.x, tip.z, 1.24f, 0x9776ff, 1);
            g->sound = MAGIC;
        }
        return;
    }
    Enemy *e = &g->enemy[n];
    float height = targetHeight(encounters[n].kind);
    path->end[path->count++] = (RayEnd){e->x, surface(g->p.area, e->x, e->z) + height, e->z};
    a->struck |= foe(n);
    // Power is fixed at cast time. A mid-cast rank up helps the next one.
    int damage = (path->power * (100 - 15 * link) + 50) / 100;
    strike(g, n, STAFF, damage);
    impact(g, e->x, e->z, height, 0xfbd4ff, 2);
    g->fight.lastForm = STARWEAVE;
    if (g->sound != CHIME || (n >= BOLT && n <= ROOK))
        g->sound = THREAD_ONE + link;
}
