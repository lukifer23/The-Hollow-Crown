// The needle plans on a map that was drawn when nothing had been built. Ask it
// for the way between a great many pairs of places, in a yard with everything
// in it and in the rooms where things move, and look at every step of every
// leg: nobody should be sent through a pond, a fence or a chair.
#include "pilot.h"
#include "standing.h"
#include <stdlib.h>
#include <string.h>

Save beenEverywhere(void);
static unsigned luck = 1;
static float between(float a, float b) {
    luck = luck * 1664525u + 1013904223u;
    return a + (b - a) * (float)((luck >> 9) & 0xffff) / 65536;
}
static bool blockedAt(const Game *g, Point p, float r) { // People too, where they stay put
    return boatsStop(&g->p, p.x, p.z, 0) || (outside(g->p.area) ? otherOccupants : occupied)(g, g->p.area, p.x, p.z, r);
}
static bool empty(const Game *g, Point p, float r) {
    return !solid(g->p.area, p.x, p.z, r) && !blockedAt(g, p, r);
}
static bool somewhere(const Game *g, const float *box, Point *p) {
    for (int i = 0; i < 200; i++) {
        *p = (Point){between(box[0], box[1]), between(box[2], box[3])};
        if (empty(g, *p, .62f))
            return true;
    }
    return false;
}
static int through, planned, unplanned, worst;

static void tryOut(const char *name, Game *g, const float *box, int pairs) {
    int bad = 0, none = 0;
    for (int i = 0; i < pairs; i++) {
        Point from, to;
        if (!somewhere(g, box, &from) || !somewhere(g, box, &to))
            continue;
        g->p.x = from.x, g->p.z = from.z;
        static GuidePath t;
        t = (GuidePath){0};
        previewTrail(g, &t, to);
        if (!t.found) {
            none++;
            continue;
        }
        planned++;
        if (t.explored > worst)
            worst = t.explored;
        Point at = from;
        bool hit = false;
        for (int k = 0; k < t.count && !hit; k++) {
            float d = dist(t.bends[k].x - at.x, t.bends[k].z - at.z);
            for (float s = 0; s < d && !hit; s += .1f) {
                Point p = {at.x + (t.bends[k].x - at.x) * s / d, at.z + (t.bends[k].z - at.z) * s / d};
                hit = blockedAt(g, p, g->p.riding ? .47f : .3f);
                if (hit && getenv("DETOURS"))
                    printf("  %s: %.1f %.1f to %.1f %.1f, through something at %.2f %.2f\n", name, from.x, from.z, to.x, to.z, p.x, p.z);
            }
            at = t.bends[k];
        }
        bad += hit;
    }
    through += bad, unplanned += none;
    printf("%-28s %4d pairs, %d through something, %d with no way\n", name, pairs, bad, none);
}
// Stand right up against something and ask the way. There's no first step that's
// clear of it, and finding that out one slope at a time froze a Tekko for a
// fifth of a second. Count the metres of hillside it tries, not the time.
static void upAgainst(const char *name, Game *g, const float *box, int pairs) {
    int stood = 0;
    float most = 0;
    for (int i = 0; i < pairs * 4000 && stood < pairs; i++) {
        Point from = {between(box[0], box[1]), between(box[2], box[3])}, to;
        const float foot = g->p.riding ? .47f : .3f;
        if (!empty(g, from, foot) || !blockedAt(g, from, .485f) || !somewhere(g, box, &to))
            continue;
        g->p.x = from.x, g->p.z = from.z;
        static GuidePath t;
        t = (GuidePath){0};
        previewTrail(g, &t, to);
        stood++;
        if (t.found && t.felt > most)
            most = t.felt;
    }
    printf("%-28s %4d up against something, %.0f m of slope tried at most\n", name, stood, most);
    assert(stood == pairs && most < 400);
}
// Follow the needle, and only the needle, to everything there is. Somebody who
// starts in a corner behind the furniture that nobody could be in doesn't count.
static void everything(Save p, int tries) {
    static Game g;
    int walks = 0, never = 0, things = 0;
    for (int a = 0; a < AREAS; a++) {
        // Three places where the way is a jump, a boat or a raft
        if (a == STARLESS || a == KITE_SEA || a == TRAINING || a == LEDGER || a == GLASS_COAST)
            continue;
        const bool open = a == FIELD;
        for (int i = 0; i <= LAST_SITE; i++) {
            if (!couldBeIn(i, a))
                continue;
            p.area = a, p.riding = 0;
            p.x = sites[i].x, p.z = sites[i].z;
            resume(&g, p);
            g.p = p;
            g.page = PLAY;
            g.pin = 0;
            if (!siteStands(&g, i))
                continue;
            followSpot(&g, i);
            Site s = liveSite(&g, i);
            if (goal(&g)->site != i || s.area != a)
                continue;
            things++;
            for (int k = 0; k < tries; k++) {
                const float w = places[a].width, d = places[a].depth;
                const float box[] = {open ? s.x - 40 : -w, open ? s.x + 40 : w, open ? s.z - 40 : -d, open ? s.z + 40 : d};
                Point from, to;
                float left;
                if (!somewhere(&g, box, &from) || (open && !inCountry(from.x, from.z, 0)))
                    continue;
                g.p.x = from.x, g.p.z = from.z;
                g.guide = (GuidePath){0};
                int step = 0, most = open ? 30000 : (int)((w + d) * 80);
                for (; step < most && g.p.area == a && nearest(&g) != i; step++) {
                    if (!guideTurn(&g, &to, &left) || (!step && !g.guide.found))
                        break;
                    float far = dist(to.x - g.p.x, to.z - g.p.z);
                    if (far < .001f)
                        break;
                    g.p.yaw = atan2f(to.x - g.p.x, to.z - g.p.z);
                    moveTraveler(&g, (to.x - g.p.x) * .06f / far, (to.z - g.p.z) * .06f / far);
                    g.tick++;
                }
                if (!step && nearest(&g) != i)
                    continue;
                walks++;
                int first = nearest(&g); // Somebody can be standing nearer, and they're offered first
                bool beside = first >= 0 && actorIndex(first) >= 0 && dist(g.p.x - s.x, g.p.z - s.z) < TALK_RANGE;
                if (first != i && !beside && g.p.area == a) {
                    never++;
                    printf("  Never got to %s in %s, from %.2f %.2f. Stopped at %.2f %.2f, sent to %.2f %.2f\n", s.name, places[a].name, from.x, from.z, g.p.x, g.p.z, to.x, to.z);
                }
            }
        }
    }
    printf("%d walks to %d things, %d never arrived\n", walks, things, never);
    fflush(stdout);
    assert(things > 900 && walks > things * tries / 2 && !never);
}
void detourChecks(void) {
    static Game g;
    const Save full = beenEverywhere();
    static const float yard[] = {-24, 30, -34, 24}, valley[] = {-60, 60, -36, 84}, gap[] = {-9, 9, -13, 12}, den[] = {-6, 6, -6, 6};
    for (int k = 0; k < 2; k++) { // On foot, and on Rowan
        Save p = full;
        p.area = FIELD, p.riding = k;
        p.cottage = ~0u, p.roost |= ROOST_POSTS;
        p.x = 0, p.z = -27;
        resume(&g, p);
        tryOut(k ? "The yard, on Rowan" : "The yard, all built", &g, yard, 1500);
        tryOut(k ? "The valley, on Rowan" : "The valley", &g, valley, 1500);
        upAgainst(k ? "The yard, on Rowan" : "The yard", &g, yard, 200);
    }
    for (int k = 0; k < 3; k++) {
        Save p = full;
        p.area = TOOTH_GAP, p.riding = 0, p.x = 0, p.z = 0;
        p.drove = (p.drove & ~(unsigned)(DROVE_OPEN | DROVE_LOWER)) | (k ? DROVE_OPEN : 0) | (k == 2 ? DROVE_LOWER : 0);
        resume(&g, p);
        tryOut(k == 0 ? "The Tooth Gate, both down" : k == 1 ? "The Tooth Gate, one up" : "The Tooth Gate, the other", &g, gap, 500);
    }
    for (int k = 0; k < 4; k++) {
        Save p = full;
        p.area = DRAGON_HOUSE, p.riding = 0, p.x = 0, p.z = 0;
        p.roost |= ROOST_POSTS;
        p.roostRoom = (p.roostRoom & ~(3u * ROOST_CHAIR)) | (unsigned)k * ROOST_CHAIR;
        resume(&g, p);
        tryOut("The dragon house", &g, den, 300);
    }
    // And every other room there is, with its people in it
    static const char *names[AREAS];
    for (int area = 1; area < AREAS; area++) {
        float box[4] = {99, -99, 99, -99};
        for (int i = 0; i <= LAST_SITE; i++)
            if (sites[i].area == area)
                box[0] = fminf(box[0], sites[i].x - 2), box[1] = fmaxf(box[1], sites[i].x + 2), box[2] = fminf(box[2], sites[i].z - 2), box[3] = fmaxf(box[3], sites[i].z + 2);
        if (box[0] > box[1] || area == TOOTH_GAP || area == DRAGON_HOUSE)
            continue;
        names[area] = places[area].name;
        Save p = full;
        p.area = area, p.riding = 0;
        p.x = (box[0] + box[1]) / 2, p.z = (box[2] + box[3]) / 2;
        resume(&g, p);
        tryOut(names[area], &g, box, 60);
    }
    Save across = full;
    across.amber |= FAIR_SPAN; // The rest of what they've done doesn't include the bridge
    everything(across, getenv("DETOURS") ? 40 : 5);
    // The end of the ravine wall used to leave room to slide in behind the rock
    assert(solid(CINDER_CUT, -10.35f, 13.67f, .28f) && !solid(CINDER_CUT, -8, 12.6f, .32f));
    // Wherever Claude's asleep, somebody can walk up and stroke him. On top of
    // the climber he used to be out of sight of the whole floor
    Save home = {.hp = 100, .flags = HEARD | ARMED, .weapon = SWORD, .area = BIG_ROOM, .z = -3};
    home.hold = full.hold;
    resume(&g, home);
    g.p = home;
    for (int k = 0; k < CLAUDE_SPOTS; k++) {
        const PetSpot *c = claudeSpots + k;
        g.pets.area = BIG_ROOM;
        g.pets.seed = 1;
        g.pets.cat.x = c->x, g.pets.cat.y = c->y, g.pets.cat.z = c->z;
        int open = 0, seen = 0;
        for (int a = 0; a < 64; a++) {
            float x = c->x + 1.2f * sinf(a * PI / 32), z = c->z + 1.2f * cosf(a * PI / 32);
            if (!solid(BIG_ROOM, x, z, .32f))
                open++, seen += visibleSite(&g, x, z, CLAUDE);
        }
        assert(open > 8 && seen == open);
    }
    // Past the end of the table to the cottage's back door, from anywhere, and never turned round
    for (int k = 0; k < 400; k++) {
        Save in = {.hp = 100, .flags = HEARD | ARMED, .weapon = SWORD, .area = HOME};
        in.hold = full.hold;
        const float inside[] = {-3, 4.5f, -3, 3.6f};
        resume(&g, in);
        g.p = in;
        Point from, turn;
        if (!somewhere(&g, inside, &from))
            continue;
        g.p.x = from.x, g.p.z = from.z;
        g.guide = (GuidePath){0};
        followSpot(&g, BIG_DOOR);
        int steps = 0;
        float left = 9;
        for (; steps < 400 && dist(g.p.x - sites[BIG_DOOR].x, g.p.z - sites[BIG_DOOR].z) > .9f; steps++) {
            assert(guideTurn(&g, &turn, &left));
            float d = dist(turn.x - g.p.x, turn.z - g.p.z);
            assert(d > .01f);
            moveTraveler(&g, (turn.x - g.p.x) * .06f / d, (turn.z - g.p.z) * .06f / d);
            g.tick++;
        }
        assert(steps < 400);
    }
    // Round the desk in the Counting House, not through it
    Save desk = {.hp = 100, .flags = HEARD | ARMED, .weapon = SWORD, .area = LEDGER, .z = -2.6f};
    desk.hold = full.hold;
    resume(&g, desk);
    g.p = desk;
    g.p.x = -3.5f, g.p.z = .5f;
    followSpot(&g, EAST_DOCK);
    Point next;
    float left;
    assert(guideTurn(&g, &next, &left) && g.guide.found && walkableLine(LEDGER, (Point){g.p.x, g.p.z}, next, .3f));
    // Nobody's sent across boats that are still down on the water
    Save early = {.hp = 100, .flags = HEARD | ARMED, .weapon = SWORD, .area = MARCH, .x = -40, .z = 17, .march = ENTERED_MARCH};
    early.hold = full.hold;
    resume(&g, early);
    g.p = early;
    assert(beyondBoats(&g.p, sites[POLLARD].x, sites[POLLARD].z) && !beyondBoats(&g.p, sites[ROW_ROPES].x, sites[ROW_ROPES].z));
    followSpot(&g, POLLARD);
    assert(goal(&g)->site == ROW_ROPES);
    g.p.march |= ROW_SET;
    assert(goal(&g)->site == POLLARD);
    printf("%d planned, %d through something, %d with no way, %d looked at most\n", planned, through, unplanned, worst);
    assert(!through && planned > 5000);
    puts("PASS detours");
}
