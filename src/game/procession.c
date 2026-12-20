#include "game.h"
#include "hoofbeat.h"

typedef struct {
    Point at;
    int distance;
} Hoofprint;
typedef struct {
    const Hoofprint *points;
    int count;
    float length;
} Bridleway;
#include "procession.inc"

_Static_assert(DAY_TICKS % MAIL_PERIOD == 0, "Post must meet itself at dawn");
_Static_assert(16 * 1024 == SOUTH_FRACTION, "Keep old progress within the leg");

float mailDistance(int leg) {
    return legs[leg].length;
}

// Normalized distance survives changes to the number of road vertices.
// The simulation owns the position. The renderer only animates the gait.
Point mailPoint(int leg, int progress) {
    const Bridleway *road = legs + leg;
    int end = 1;
    while (end < road->count - 1 && road->points[end].distance < progress)
        ++end;
    const Hoofprint *a = road->points + end - 1, *b = a + 1;
    float t = clamp((progress - a->distance) / (float)(b->distance - a->distance), 0, 1);
    return (Point){a->at.x + t * (b->at.x - a->at.x), a->at.z + t * (b->at.z - a->at.z)};
}

bool followsLane(const Save *p) {
    return p->garland == SEEK_HAWK || p->garland == SEEK_BEECH;
}

// Finish a circuit every six game hours. Stop for bees, the hawk and
// the wedding tree. No idle pathfinding, even across a night at the inn.
static int position(const Save *p, int *leg, bool *back) {
    *leg = p->garland >= SEEK_BEECH;
    *back = false;
    if (p->garland < VOWS_ALIGHT)
        return followsLane(p) ? p->hoof : p->garland == HONEY_REST ? 0 : SOUTH_FRACTION;
    int tick = (p->clock + MAIL_PERIOD - p->hoof) % MAIL_PERIOD;
    *back = tick < MAIL_PERIOD / 2;
    if (*back)
        tick = MAIL_PERIOD / 2 - tick;
    else
        tick -= MAIL_PERIOD / 2;
    *leg = tick >= 3430;
    return (int)(SOUTH_FRACTION *
                 clamp(*leg ? (tick - 3810) / 1650.f : (tick - 940) / 2000.f, 0, 1));
}

void placeHart(const Save *p, Procession *walk) {
    int leg;
    bool back;
    int at = position(p, &leg, &back);
    Point u = mailPoint(leg, at - 202), v = mailPoint(leg, at + 202);
    walk->at = mailPoint(leg, at);
    walk->yaw = atan2f(v.x - u.x, v.z - u.z) + (back ? PI : 0);
}

static void growRing(Game *g) {
    Save *p = &g->p;
    const Waymark *tree = waymarks + LONELY_BEECH;
    float x = p->x - tree->x, z = p->z - tree->z;
    bool away = dist(x, z) > 6.6f;
    // A rider can open several flowers in one second. Combine those
    // saves, but checkpoint every partial arc on a rest or on leaving.
    int *pending = &g->hart.checkpoint;
    if (*pending && (away || --*pending == 0)) {
        *pending = 0;
        g->save = 1;
    }
    if (g->y > .4f || g->gait.gliding || g->gait.over || away)
        return;
    int section = (int)roundf(atan2f(x, z) * SPRIGS / (2 * PI));
    section = (section + SPRIGS) % SPRIGS;
    if (p->wreath & (1 << section))
        return;
    p->wreath |= 1 << section;
    g->sound = THREAD_ONE + section % 3;
    if (p->wreath == FULL_WREATH) {
        p->garland = VOWS_ALIGHT;
        p->hoof = p->clock % MAIL_PERIOD;
        g->sound = BELL;
        note(g, "Two names! Take the news to Jory");
        g->save = 1;
        *pending = 0;
    } else
        *pending = 72;
}

static void lead(Game *g) {
    Save *p = &g->p;
    Procession *w = &g->hart;
    float gap = dist(p->x - w->at.x, p->z - w->at.z);
    if (gap > 16 || g->gait.gliding)
        return;
    bool second = p->garland == SEEK_BEECH;
    int leg = second ? 1 : 0;
    float ahead = (p->x - w->at.x) * sinf(w->yaw) + (p->z - w->at.z) * cosf(w->yaw);
    // Leave room to look around. A rider coming up alongside can lead.
    Point tangent = mailPoint(leg, p->hoof + 230), now = mailPoint(leg, p->hoof);
    if (fabsf(remainderf(atan2f(tangent.x - now.x, tangent.z - now.z) - w->yaw, 2 * PI)) > 1.35f)
        return;
    float pace = fmaxf(p->riding ? 7.8f : 4.4f, g->gait.speed);
    float speed = clamp(pace + (ahead + (p->riding ? 5.5f : 4.5f)) * .83f, 1.2f,
                        p->riding ? GALLOP_SPEED + 1.4f : 9.75f);
    speed *= clamp((10.5f - gap) * .64f, 0, 1);
    if (speed < .16f)
        return;
    int was = p->hoof;
    p->hoof += (int)roundf(speed * SOUTH_FRACTION * DT / legs[leg].length);
    if (p->hoof >= SOUTH_FRACTION) {
        p->hoof = 0;
        p->garland = second ? BEECH_REST : HAWK_REST;
        g->save = 1;
        g->sound = TRUE_NOTE;
        note(g, second ? "Mallow waits by the wedding tree" : "A map in the stone hawk's wing");
    } else if (was / (SOUTH_FRACTION / 4) != p->hoof / (SOUTH_FRACTION / 4))
        g->save = 1;
}

void walkHart(Game *g, bool entering) {
    Save *p = &g->p;
    Procession *w = &g->hart;
    if (p->area != FIELD)
        return;
    if (entering) {
        *w = (Procession){0};
        placeHart(p, w);
        return;
    }
    if (p->garland == HONEY_REST)
        return;
    if (followsLane(p))
        lead(g);
    else if (p->garland == WAKING_WOOD)
        growRing(g);
    Procession next = {0};
    placeHart(p, &next);
    float delta = dist(next.at.x - w->at.x, next.at.z - w->at.z);
    if (delta > 1.1f) {
        *w = next;
        return;
    }
    float turn = remainderf(next.yaw - w->yaw, 2 * PI);
    w->yaw = remainderf(w->yaw + clamp(turn, -.098f, .098f), 2 * PI);
    w->at = next.at;
    w->pace += .23f * (clamp(delta * 60.f / 5.1f, 0, 1) - w->pace);
    w->step = nextStride(w->step, delta, MALLOW_SCALE, w->pace * MALLOW_EFFORT);
}
