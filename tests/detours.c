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
    return (outside(g->p.area) ? otherOccupants : occupied)(g, g->p.area, p.x, p.z, r);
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
    // The end of the ravine wall used to leave room to slide in behind the rock
    assert(solid(CINDER_CUT, -10.35f, 13.67f, .28f) && !solid(CINDER_CUT, -8, 12.6f, .32f));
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
