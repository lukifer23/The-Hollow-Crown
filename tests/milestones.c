#include "pilot.h"
#include "charge.h"
#include "country.h"
#include "everywhere.h"
#include <string.h>

// How far do you walk with nothing to stop for? Follow every road in the open
// country and look around every four meters. Then wander off it.
enum { EYES = 26 };
static int seen(float x, float z, int *what) {
    int n = 0;
    float best = EYES;
#define LOOK(kind, X, Z)                                                                                              \
    do {                                                                                                              \
        float d = dist((X) - x, (Z) - z);                                                                             \
        n += d < EYES;                                                                                                \
        if (d < best)                                                                                                 \
            best = d, *what = kind;                                                                                   \
    } while (0)
    *what = -1;
    for (int i = 0; i < SITES; i++)
        if (sites[i].area == FIELD)
            LOOK(0, sites[i].x, sites[i].z);
    for (int i = 0; i < NMARKS; i++)
        LOOK(1, waymarks[i].x, waymarks[i].z);
    for (int i = 0; i < nhouses; i++)
        LOOK(2, houses[i].x, houses[i].z);
    return n;
}
static void offTheRoad(bool before);
float roadsideSurvey(void) {
    float longest[20] = {0}, total[20] = {0}, bare[20] = {0};
    for (int t = 0; t < nlanes; t++) {
        const Track *way = lanes + t;
        float run = 0, startX = 0, startZ = 0;
        for (int j = 1; j < way->count; j++) {
            Point a = way->path[j - 1], b = way->path[j];
            float len = dist(b.x - a.x, b.z - a.z);
            for (float s = 0; s < len; s += 4) {
                float x = a.x + (b.x - a.x) * s / len, z = a.z + (b.z - a.z) * s / len;
                int what, d = districtAt(x, z);
                bool any = seen(x, z, &what);
                total[d] += 4;
                if (any) {
                    if (run > 60)
                        printf("GAP %d %s, %.0f m from %.0f %.0f to %.0f %.0f\n", d, way->name ? way->name : "a path", run, startX, startZ, x, z);
                    run = 0;
                } else {
                    if (!run)
                        startX = x, startZ = z;
                    run += 4, bare[d] += 4;
                    longest[d] = fmaxf(longest[d], run);
                }
            }
        }
        if (run > 60)
            printf("GAP end %s, %.0f m from %.0f %.0f\n", way->name ? way->name : "a path", run, startX, startZ);
    }
    for (int d = 0; d < 17; d++)
        printf("DISTRICT %d, %.0f m of road, %.0f with nothing near, longest %.0f\n", d, total[d], bare[d], longest[d]);
    offTheRoad(true);
    offTheRoad(false);
    float most = 0;
    for (int d = 0; d < 17; d++)
        most = fmaxf(most, longest[d]);
    return most;
}

// Step off the road at right angles, straight, until something new is close
// enough to see. The way on foot has to be walkable. Anything visible from the
// road already doesn't count.
static void offTheRoad(bool before) {
    static Game t;
    static const struct { const char *how; float pace; bool ground; } ways[] =
        {{"on foot", 4.4f, true}, {"riding", 7.8f, true}, {"flying", 12.5f, false}};
    enum { LIMITS = 3 };
    static const float limit[LIMITS] = {10, 20, 30}; // Seconds
    resume(&t, (Save){.hp = 100, .z = -27});
    for (int w = 0; w < COUNT(ways); w++) {
        int tries = 0, found[LIMITS] = {0}, stuck = 0;
        for (int i = 0; i < nlanes; i++)
            for (int j = 1; j < lanes[i].count; j++) {
                Point a = lanes[i].path[j - 1], b = lanes[i].path[j];
                float len = dist(b.x - a.x, b.z - a.z);
                for (float s = 0; s < len; s += 24)
                    for (int side = -1; side < 2; side += 2) {
                        float ux = -(b.z - a.z) / len * side, uz = (b.x - a.x) / len * side;
                        float x0 = a.x + (b.x - a.x) * s / len, z0 = a.z + (b.z - a.z) * s / len;
                        float first = 1e9f, end = ways[w].pace * limit[LIMITS - 1];
                        for (float d = 2; d <= end; d += 2) {
                            float x = x0 + ux * d, z = z0 + uz * d;
                            bool shut = ways[w].ground;
                            for (int e = -6; e <= 6 && shut; e += 3) // Round a tree, not across a river
                                shut = solid(FIELD, x + uz * e, z - ux * e, .4f) || openWater(&t.p, x + uz * e, z - ux * e, .4f);
                            if (shut) {
                                stuck++;
                                break;
                            }
                            bool fresh = false;
#define NEW(X, Z) fresh |= dist((X) - x, (Z) - z) < 8 && dist((X) - x0, (Z) - z0) > EYES
                            for (int k = 0; k < (before ? FIRST_MILE : SITES); k++)
                                if (sites[k].area == FIELD)
                                    NEW(sites[k].x, sites[k].z);
                            for (int k = 0; k < NMARKS; k++)
                                NEW(waymarks[k].x, waymarks[k].z);
#undef NEW
                            if (fresh) {
                                first = d / ways[w].pace;
                                break;
                            }
                        }
                        tries++;
                        for (int k = 0; k < LIMITS; k++)
                            found[k] += first <= limit[k];
                    }
            }
        printf("OFF ROAD %s, %s, %d tries, within 10 s %.0f%%, 20 s %.0f%%, 30 s %.0f%%, turned back %.0f%%\n", before ? "without them" : "with them", ways[w].how, tries,
               100.f * found[0] / tries, 100.f * found[1] / tries, 100.f * found[2] / tries, 100.f * stuck / tries);
    }
}
static void arrive(Game *t, int k, int hour) {
    const Site *at = sites + FIRST_MILE + k;
    const Milestone *m = mileposts + k;
    Save p = everywhere;
    p.area = FIELD, p.hp = 40;
    p.clock = ((hour + 18) % 24) * 60 * MINUTE_TICKS;
    p.x = at->x + 1.1f * sinf(m->yaw), p.z = at->z + 1.1f * cosf(m->yaw), p.yaw = remainderf(m->yaw + PI, 2 * PI);
    *t = (Game){0};
    resume(t, p);
}
// Each one can be reached, read by day and by night and walked away from, and none
// of them is in anybody's way.
void milestoneChecks(void) {
    static Game t;
    int wet = 0;
    assert(milestoneCount() == LAST_MILE - FIRST_MILE + 1 && LAST_SITE == LAST_MILE);
    for (int k = 0; k < milestoneCount(); k++) {
        const Milestone *m = mileposts + k;
        const Site *at = sites + FIRST_MILE + k;
        for (int i = 0; i < SITES; i++) {
            Site s = sites[i];
            if (i != FIRST_MILE + k && s.area == FIELD && dist(s.x - at->x, s.z - at->z) < 7)
                fprintf(stderr, "%s is %.1f m from %s\n", at->name, dist(s.x - at->x, s.z - at->z), s.name);
            assert(i == FIRST_MILE + k || s.area != FIELD || dist(s.x - at->x, s.z - at->z) >= 7);
        }
        for (int i = 0; i < nlanes; i++)
            for (int j = 1; j < lanes[i].count; j++) { // Beside the road, not on it
                Point a = lanes[i].path[j - 1], b = lanes[i].path[j];
                float u = b.x - a.x, v = b.z - a.z, c = clamp(((m->x - a.x) * u + (m->z - a.z) * v) / (u * u + v * v), 0, 1);
                assert(dist(m->x - a.x - c * u, m->z - a.z - c * v) > lanes[i].radius + 2);
            }
        const char *told[2];
        for (int night = 0; night < 2; night++) {
            arrive(&t, k, night ? 23 : 13);
            if (nearest(&t) != FIRST_MILE + k)
                fprintf(stderr, "%d %s, but the nearest is %d\n", k, at->name, nearest(&t));
            assert(nearest(&t) == FIRST_MILE + k && !occupied(&t, FIELD, t.p.x, t.p.z, .3f));
            Save before = t.p;
            interact(&t, FIRST_MILE + k);
            assert(t.page == TALK && t.dialog == FIRST_MILE + k && *t.msg && strlen(t.msg) <= 157);
            told[night] = night ? m->night : milestoneDone(&t.p, k) ? m->after : m->day;
            if (wetOut(&t.p) && !night && (m->kind == LAUNDRY || m->kind == REFUGE))
                told[night] = m->kind == LAUNDRY ? m->night : t.msg, wet++;
            assert(!strcmp(t.msg, told[night]));
            const bool seat = m->kind == REFUGE || m->kind == VIEW_BENCH;
            assert(t.p.hp == (seat ? 100 : 40));
            before.hp = t.p.hp;
            assert(!memcmp(&before, &t.p, sizeof before)); // Nothing to keep
        }
        assert(strcmp(m->day, m->night) && (!m->after || strcmp(m->after, m->day)));
        Save young = {.hp = 100, .x = 500};
        assert(!milestoneDone(&young, k) && milestoneBlocks(&young, FIELD, m->x, m->z, .3f));
        young.x = m->x, young.z = m->z; // Saved here before anybody built it
        assert(!milestoneBlocks(&young, FIELD, m->x + .3f, m->z, .3f));
    }
    // It has to rain some time. Then the washing's in and the shelter earns its keep.
    for (int day = 0; day < 40; day++)
        for (int k = 0; k < milestoneCount(); k++) {
            if (mileposts[k].kind != LAUNDRY && mileposts[k].kind != REFUGE)
                continue;
            arrive(&t, k, 8 + day % 9);
            t.p.sunrises += day;
            t.page = PLAY;
            interact(&t, FIRST_MILE + k);
            const bool in = !strcmp(t.msg, mileposts[k].day);
            assert(in == !wetOut(&t.p));
            wet += !in;
        }
    assert(wet > 0);
    float longest = roadsideSurvey();
    printf("PASS %d places by the road, and %.0f m is the furthest without anything\n", milestoneCount(), longest);
    assert(longest <= 90);
}

// Four of them, one after another, the way anybody would come across them.
static void stopAt(int site, const char *view) {
    const Milestone *m = mileposts + site - FIRST_MILE;
    strollTo(site);
    look(m->x, m->z, .12f);
    mark(view);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == TALK && g.dialog == site && *g.msg);
    pauseSteps(150);
    press(B);
    assert(g.page == PLAY);
}
void waysideWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.page == PLAY && g.p.area == FIELD);
    const int xp = g.p.xp, coins = g.p.gold;
    stopAt(STOP_RICK, "halfARick");
    stopAt(STOP_OAT_REST, "roofAndBench");
    stopAt(STOP_FORD_WALL, "noMortar");
    stopAt(STOP_WIND_SEAT, "seatForTwo");
    resumeTrip();
    assert(g.p.xp == xp && g.p.gold == coins && g.p.hp == 100);
}
