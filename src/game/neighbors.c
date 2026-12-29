#include "game.h"
#include "roster.h"

// Facing at the resident's original work station. A route can change
// the direction and position for the current activity.
static const float work[] = {
    [KEEPER] = -1.018f, [SMITH] = 0,        [INNKEEPER] = 1.79f, [TRADER] = -1.41f,
    [SHEPHERD] = .61f,  [PIP] = 2.074f,     [SAGE] = -1.94f,     [GUARD] = -.23f,
    [HEALER] = 1.56f,   [STRANGER] = 1.14f, [AMA] = 2.431f,      [ORLA] = 1.9f,
    [NIM] = 2.84f,      [YARA] = 1.1f,      [EDA] = -1.246f,     [JORY] = -2.6f,
    [BESS] = -1.24f,    [KIT] = .43f,       [HOBB] = 2.02f,      [IRIS_WAIN] = 2.52f,
    [TANSY] = -2.27f,   [JOSS] = .68f,      [BROCK] = 1.9f,      [DOT] = -.9f,
    [SEDGE] = -1.35f,   [POLLARD] = .55f};

// Time since the last impact. The rhythm leaves a space for Talla
// to inspect the bar every third tap.
int hammerBeat(int tick) {
    int t = tick % 288;
    return t >= 141 ? t - 141 : t >= 66 ? t - 66 : t;
}

// Keep the right-hand boards clear for Iris. She follows the lamp but
// stops before walking through a player who doubles back.
static void crossFair(Game *g, Neighbor *n, bool place) {
    n->station = "At the Underfair";
    if (place || !(g->p.amber & COAXED))
        return;
    bool home = (g->p.amber & LED_ACROSS) != 0;
    Point a = n->at;
    Point to = {1.12f, clamp(g->caravan.at.z + 1.68f, -4.17f, 7.56f)};
    if (home)
        to = a.z > -3.83f ? (Point){1.12f, -4.18f} : (Point){2.56f, -7.43f};
    float dx = to.x - a.x, dz = to.z - a.z;
    float d = dist(dx, dz);
    if (d > .012f) {
        float advance = fminf(1.f, 2.87f * DT / d);
        Point next = {a.x + dx * advance, a.z + dz * advance};
        float gap = dist(next.x - g->p.x, next.z - g->p.z);
        if (gap > .71f || gap > dist(a.x - g->p.x, a.z - g->p.z)) {
            a = next;
            n->heading = atan2f(dx, dz);
        }
    }
    walkResident(n, IRIS_WAIN, a, false);
}

void updateNeighbors(Game *g, bool place) {
    bustle(g, place);
    if (g->p.area == HARES_TURN)
        walkTheLine(g, place);
    if (g->p.area==WEIGH_HOUSE)
        maudTick(g,place);
    const Save *p = &g->p;
    // Initialize every station at a crossing, even if a visitor has gone
    // home. Only advance people who could be in this scene afterward.
    unsigned locals = place ? (1u << RESIDENTS) - 1 : roster(p->area)->neighbors;
    while (locals) {
        int i = takeFirst(&locals);
        int id = actorSite(i);
        Neighbor *n = g->folk + i;
        if (place)
            n->station = NULL;
        Site location = id == IRIS_WAIN ? amberSite(g, id) : sites[id];
        const Site *s = &location;
        float home = work[id];
        if (place)
            *n = (Neighbor){.facing = home, .at = {s->x, s->z}, .heading = home};
        if (p->area != s->area || (id == DOT && g->nightWalk.active))
            continue;
        if (s->area == FIELD || s->area == BELLBOUGH)
            routine(g, id, n, place, home);
        if (id == IRIS_WAIN && p->area == UNDERFAIR)
            crossFair(g, n, place);
        home = n->heading;
        float x = p->x - n->at.x, z = p->z - n->at.z;
        if (fabsf(x) > 33 || fabsf(z) > 33)
            continue;
        float d = dist(x, z);
        if (n->welcome > 0)
            --n->welcome;
        if (d < 3.7f && !n->nearby) {
            n->nearby = true;
            if (!place)
                n->welcome = 94;
        }
        if (d > 5.6f)
            n->nearby = false;
        float look = clamp((8.68f - d) * .31f, 0, 1);
        float body = clamp((3.72f - d) * .865f, 0, 1);
        // Look at the person who actually arrived, even if they're
        // running late. A traveler who comes up to talk still takes
        // precedence. These two visitors are placed before Ivi.
        if (id == HEALER && d > 3.7f) {
            const Neighbor *guest = g->folk[PIP].activity == OPEN_BOOK ? g->folk + PIP :
                g->folk[TRADER].activity == BRING_ONIONS ? g->folk + TRADER : NULL;
            if (guest && !guest->moving && dist(guest->at.x - n->at.x, guest->at.z - n->at.z) < 2.75f) {
                home = atan2f(guest->at.x - n->at.x, guest->at.z - n->at.z);
                look = 0;
            }
        }
        if (id == TRADER && !n->moving && n->activity == BRING_ONIONS && d > 3.7f)
            look = 0;
        float goal = d < .001f ? n->facing : look > 0 ? atan2f(x, z) : home;
        float turn = body > .316f ? goal : home;
        float k = place ? 1 : clamp(n->attention + .49f, .49f, 1);
        if ((n->moving || (id == SMITH && !n->away)) && !place &&
            (n->attention < .72f || id == IRIS_WAIN))
            turn = home;
        n->attention = place ? body : n->attention + clamp(body - n->attention, -.027f, .035f);
        float change = remainderf(turn - n->facing, 2 * PI);
        n->facing = remainderf(
            n->facing + (place ? change : clamp(change * .214f, -.112f * k, .112f * k)), 2 * PI);
        // A passer-by outside peripheral vision won't snap a reader's neck around.
        float side = remainderf(goal - n->facing, 2 * PI);
        float glance = clamp(side, -.69f, .69f) * look * clamp((2.48f - fabsf(side)) * 1.74f, 0, 1);
        n->glance += place ? glance : clamp(glance - n->glance, -.087f, .087f);
        if (id == SMITH && !n->away && !place && d < 12.6f && g->page == PLAY && !g->sound &&
            n->attention < .055f && fabsf(n->facing) < .035f && !hammerBeat(g->tick))
            g->sound = TONGS;
    }
}
