#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Eight neighbors in eight places. First a long walk to say hello to all of
// them, by the bells, and back to Ivi's frames. Then the rules: where they
// live, when they sleep, whose boots are too loud and what's kept.
static bool spotBy(const Game *g_, int spot, float d, Point *out) {
    const Haunt *h = haunts + spot;
    for (int k = 0; k < 24; k++) { // In front first, then further round each side
        float a = h->yaw + (k % 2 ? 1 : -1) * (k + 1) / 2 * PI / 12;
        Point p = {h->at.x + d * sinf(a), h->at.z + d * cosf(a)};
        // From where somebody has already walked to, if they have
        bool near = g_->page == PLAY && g_->p.area == h->area && dist(g_->p.x - h->at.x, g_->p.z - h->at.z) < 11;
        if (!solid(h->area, p.x, p.z, .36f) && !occupied(g_, h->area, p.x, p.z, .34f) && clear(h->area, p.x, p.z, h->at.x, h->at.z) &&
            (!near || walkableLine(h->area, (Point){g_->p.x, g_->p.z}, p, .32f))) {
            *out = p;
            return true;
        }
    }
    return false;
}
static float keepBack(int kind) {
    static const float d[WILD_KINDS] = {5.6f, 4.2f, 6.8f, 5.3f, 5.1f, 3.9f, 4.4f, 4.3f};
    return d[kind];
}
void ringFor(int stop) {
    int from = farStopOf(g.p.area);
    if (from == stop)
        return;
    travelTo(bellSite(from));
    assert(nearest(&g) == bellSite(from));
    press(A);
    assert(g.page == FAR_MAP && g.far.ring);
    for (int n = 0; n < FAR_STOPS && g.far.at != stop; n++)
        press(R);
    assert(g.far.at == stop);
    press(A);
    assert(g.page == PLAY && farStopOf(g.p.area) == stop && valid(&g.p));
    pauseSteps(30);
}
// Whichever of them the needle picks, and then a careful last few steps.
static int trackDown(int kind) {
    int best = -1;
    float near = 1e9f;
    assert(wildPin(&g) == kind);
    approach(NEIGHBOR_TARGET, keepBack(kind) + 2.5f, NULL);
    for (int k = 0; k < HAUNTS; k++) {
        float d = dist(haunts[k].at.x - g.p.x, haunts[k].at.z - g.p.z);
        if (haunts[k].area == g.p.area && haunts[k].kind == kind && d < near)
            near = d, best = k;
    }
    assert(best >= 0 && near < 12);
    return best;
}
static void watch(int spot, const char *frame, const char *closer) {
    const Haunt *h = haunts + spot;
    Point p;
    assert(spotBy(&g, spot, keepBack(h->kind), &p));
    trailTo(p.x, p.z);
    look(h->at.x, h->at.z, .08f);
    int had = wildCount(&g.p), xp = g.p.xp;
    assert(!wildNoted(&g.p, h->kind));
    for (int i = 0; i < 400 && !wildNoted(&g.p, h->kind); i++) {
        cmd((Cmd){.held = g.wild.still > 40 ? L : 0});
        if (g.wild.still >= 34 && frame)
            markHeld(frame, (Cmd){0}), frame = NULL;
        if (g.wild.still >= 104 && closer)
            markHeld(closer, (Cmd){.held = L}), closer = NULL;
    }
    if (!wildNoted(&g.p, h->kind))
        fprintf(stderr, "%s wouldn't come out: still %d, shy %.2f, subject %d, looking %d, at %.1f %.1f\n", folio[LEAF_BADGER + h->kind].name, g.wild.still,
                g.neighbors.shy[spot], g.wild.subject, g.neighbors.looking, g.p.x, g.p.z);
    assert(wildNoted(&g.p, h->kind) && wildCount(&g.p) == had + 1 && g.p.xp > xp && research(&g.p, LEAF_BADGER + h->kind) == FIELD_NOTE && valid(&g.p));
    pauseSteps(20);
}
void neighborsWalk(void) {
    assert(!wildCount(&g.p));
    watch(29, "crownPigeons", "pigeonBow");
    assert(sideOpen(&g.p, SIDE_FRAMES) && framesOpen(&g.p));
    ringFor(MAP_COAST);
    watch(23, "sandSeals", "sealWave");
    ringFor(MAP_EMBER);
    watch(20, "mouseQueue", "warmBrick");
    ringFor(MAP_SPINE);
    watch(8, "mittenFox", "foxPounce");
    ringFor(MAP_BELLBOUGH);
    watch(16, "buttonSquirrels", "buttonFound");
    ringFor(MAP_BLACKROOT);
    watch(12, "trufflePigs", "lastPiglet");
    ringFor(MAP_VALE);
    travelTo(bellSite(MAP_VALE)); // Round the front of the houses
    travelTo(IVI_FRAMES);
    look(sites[IVI_FRAMES].x, sites[IVI_FRAMES].z + 1, .06f);
    use(IVI_FRAMES);
    pauseSteps(20);
    mark("sixFrames");
    // Only two empty ones. The needle goes to each in turn.
    use(IVI_FRAMES);
    assert(g.page == PLAY && wildCount(&g.p) == 6);
    int spot = trackDown(BROOM_BADGER);
    if (!upAndAbout(&g.p, BROOM_BADGER)) { // A nose and a snore. Then a wait for the dark.
        Point p;
        assert(spotBy(&g, spot, keepBack(BROOM_BADGER), &p));
        trailTo(p.x, p.z);
        look(haunts[spot].at.x, haunts[spot].at.z, .08f);
        for (int i = 0; i < 60; i++)
            cmd((Cmd){.held = L});
        assert(g.p.wildLife[BROOM_BADGER] && !wildNoted(&g.p, BROOM_BADGER));
        markHeld("badgerAsleep", (Cmd){.held = L});
        for (int i = 0; i < DAY_TICKS && !upAndAbout(&g.p, BROOM_BADGER); i++)
            cmd((Cmd){0});
    }
    watch(spot, "broomBadger", "sweptStep");
    travelTo(bellSite(MAP_VALE)); // Round the front of the houses
    travelTo(IVI_FRAMES);
    use(IVI_FRAMES);
    watch(trackDown(PUDDLE_FROG), "leapfrog", "overTheTop");
    assert(wildCount(&g.p) == WILD_KINDS && framesNext(&g.p) < 0);
    int gold = g.p.gold;
    // Home by the needle: the world map, and A on where you are
    press(START);
    press(L);
    assert(g.page == FAR_MAP && g.far.at == MAP_VALE);
    press(A);
    assert(g.page == PLAY && spotPin(&g) == bellSite(MAP_VALE));
    approach(bellSite(MAP_VALE), 3, NULL);
    travelTo(IVI_FRAMES);
    look(sites[IVI_FRAMES].x, sites[IVI_FRAMES].z + 1, .06f);
    use(IVI_FRAMES);
    assert(wildFriend(&g.p) && g.p.gold == gold + 120 && sideDone(&g.p, SIDE_FRAMES));
    pauseSteps(40);
    mark("fullFrames");
    puts("PASS eight neighbors watched from a polite distance, and no empty frames");
}

static Save beside(int spot, int clock) {
    const Haunt *h = haunts + spot;
    Save p = {.hp = 100, .area = h->area, .gold = 50, .clock = clock, .flags = PRINTS | BOSS | HATCH, .puzzle = 3, .xp = 900, .knock = ENTERED_BOUGH,
              .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME,
              .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS, .frames = READ_FRAMES};
    static Game look_;
    look_.p = p;
    Point at;
    if (!spotBy(&look_, spot, keepBack(h->kind), &at)) {
        fprintf(stderr, "There's nowhere to watch %d from in %s\n", spot, places[h->area].name);
        abort();
    }
    p.x = at.x, p.z = at.z, p.yaw = atan2f(h->at.x - at.x, h->at.z - at.z);
    return p;
}
static void stand(int n, unsigned held) {
    for (int i = 0; i < n; i++)
        step(&g, (Cmd){.held = held});
}
static void refuse(int kind, unsigned note, unsigned frames, const Save *full) {
    Save p = full ? *full : (Save){.hp = 100, .z = -27};
    p.wildLife[kind] = (uint16_t)note;
    p.frames = frames;
    if (validWilds(&p))
        fprintf(stderr, "Kind %d with %x and frames %u should not be possible\n", kind, note, frames);
    assert(!validWilds(&p) && !valid(&p));
}
void neighborsChecks(void) {
    enum { NOON = DAY_TICKS / 4, LATE = DAY_TICKS * 5 / 8 }; // The clock starts at six in the morning
    // Wherever they wander they stay on open floor, and there's always somewhere to watch from.
    int each[WILD_KINDS] = {0}, steps = 0;
    for (int s = 0; s < HAUNTS; s++) {
        const Haunt *h = haunts + s;
        each[h->kind]++;
        assert(h->count > 0 && h->count <= HERD && h->area == wildArea(h->kind) + (h->kind == PUDDLE_FROG && h->area != FIELD ? h->area : 0));
        assert(!signedDanger(h->area) && !inDanger(&(Save){.area = h->area, .z = h->at.z}));
        for (int i = 0; i < SITES; i++) // Never in front of a door
            if (sites[i].area == h->area && dist(sites[i].x - h->at.x, sites[i].z - h->at.z) < 1.6f) {
                fprintf(stderr, "%s is sitting on '%s'\n", folio[LEAF_BADGER + h->kind].name, sites[i].name);
                abort();
            }
        resume(&g, beside(s, h->kind == BROOM_BADGER ? LATE : NOON));
        assert(valid(&g.p));
        for (int t = 0; t < 3600; t += 7)
            for (int i = 0; i < h->count; i++) {
                g.tick = t;
                Beast b = beastAt(&g, s, i);
                if (solid(h->area, b.at.x, b.at.z, .1f) || dist(b.at.x - h->at.x, b.at.z - h->at.z) > 3) {
                    fprintf(stderr, "%s %d walks into something at %.1f %.1f\n", folio[LEAF_BADGER + h->kind].name, s, b.at.x, b.at.z);
                    abort();
                }
                steps++;
            }
        // Two seconds of standing still for each.
        resume(&g, beside(s, h->kind == BROOM_BADGER ? LATE : NOON));
        for (int i = 0; i < 260 && !wildNoted(&g.p, h->kind); i++)
            stand(1, i > 60 ? L : 0);
        if (!wildNoted(&g.p, h->kind))
            fprintf(stderr, "Haunt %d in %s: still %d looking %d subject %d shy %.2f\n", s, places[h->area].name, g.wild.still, g.neighbors.looking, g.wild.subject,
                    g.neighbors.shy[s]);
        assert(wildNoted(&g.p, h->kind) && wildCount(&g.p) == 1 && valid(&g.p) && (g.p.wildLife[h->kind] & LOCALE_BITS) == h->district);
        assert(research(&g.p, LEAF_BADGER + h->kind) == FIELD_NOTE && g.p.latestNote == LEAF_BADGER + h->kind + 1);
    }
    for (int k = 0; k < WILD_KINDS; k++) {
        assert(each[k] >= 3 && strlen(wildHint(k)) <= 157 && *wildHint(k));
        assert(places[wildArea(k)].name && farStopOf(wildArea(k)) >= 0);
    }
    // By day a badger is a nose. It can be sketched, and not studied, however long you wait. It wakes up on its own.
    resume(&g, beside(0, NOON));
    stand(500, L);
    assert(g.p.wildLife[BROOM_BADGER] && !wildNoted(&g.p, BROOM_BADGER) && research(&g.p, LEAF_BADGER) == PICTURE);
    g.p.clock = LATE;
    stand(140, L);
    assert(wildNoted(&g.p, BROOM_BADGER));
    // Boots send them off, and quiet brings them back. L1 is tiptoes.
    for (int way = 0; way < 3; way++) {
        resume(&g, beside(12, NOON));
        if (way == 2) { // Not once they're friends
            for (int k = 0; k < WILD_KINDS; k++)
                for (int s = 0; s < HAUNTS; s++)
                    if (haunts[s].kind == k)
                        g.p.wildLife[k] = haunts[s].district | ACTION_NOTED;
            g.p.frames = FRAMES_BITS;
            assert(valid(&g.p) && wildFriend(&g.p));
        }
        float most = 0;
        for (int i = 0; i < 240; i++) {
            step(&g, (Cmd){.z = i < 70 ? 1 : 0, .held = way == 1 ? L : 0});
            most = fmaxf(most, g.neighbors.shy[12]);
        }
        float away = dist(g.p.x - haunts[12].at.x, g.p.z - haunts[12].at.z);
        assert(way ? most <= g.neighbors.shy[12] + .9f : most > .5f);
        if (way == 0) {
            assert(away < 4.5f);
            for (int s = 0; s < 40; s++)
                step(&g, (Cmd){.z = -1});
            stand(300, 0);
            assert(g.neighbors.shy[12] < .05f);
        }
    }
    // The frames: once to read, a hint each time after, and paid once.
    Save p = {.hp = 100, .z = -27, .gold = 9950};
    assert(!sideOpen(&p, SIDE_FRAMES));
    p.flags = ARMED | BOSS | HATCH | PAID | DEED, p.puzzle = 3, p.weapon = SWORD;
    assert(sideOpen(&p, SIDE_FRAMES) && framesOpen(&p) && framesNext(&p) < 0);
    resume(&g, p);
    assert(strstr(framesVisit(&g), "Eight empty") && g.p.frames == READ_FRAMES);
    for (int k = 0; k < WILD_KINDS; k++) {
        int next = nextNeighbor(&g.p);
        const char *line = framesVisit(&g);
        assert(line == wildHint(next) || !strcmp(line, wildHint(next)));
        assert(wildPin(&g) == next && wildTask(&g) && *wildTask(&g)->goal && framesNext(&g.p) == next && sideArea(&g.p, SIDE_FRAMES) == wildArea(next));
        assert(farState(&g.p, farStopOf(wildArea(next))) != PLACE_HIDDEN);
        // The map opened from the frames should point to the same haunt as the needle.
        followSide(&g, SIDE_FRAMES, true);
        assert(g.page == FAR_MAP && g.far.at == farStopOf(wildArea(next)));
        farMapInput(&g, B);
        assert(g.page == PLAY && wildPin(&g) == next);
        if (next == PUDDLE_FROG) {
            // The first haunt in the list is in the vale. There's a nearer one.
            int home = g.p.area;
            g.p.area = BELLWATER;
            assert(sideArea(&g.p, SIDE_FRAMES) == BELLWATER);
            openFarMap(&g);
            assert(g.far.at == MAP_BELLWATER && wildTask(&g)->site == NEIGHBOR_TARGET);
            farMapInput(&g, B);
            g.p.area = home;
        }
        for (int s = 0; s < HAUNTS; s++)
            if (haunts[s].kind == next)
                g.p.wildLife[next] = haunts[s].district | ACTION_NOTED;
        assert(valid(&g.p) && wildCount(&g.p) == k + 1);
        g.pin = 0;
    }
    assert(sideOpen(&g.p, SIDE_FRAMES) && sideArea(&g.p, SIDE_FRAMES) == FIELD && strstr(framesVisit(&g), "All eight"));
    assert(g.p.gold == 9999 && wildFriend(&g.p) && sideDone(&g.p, SIDE_FRAMES) && valid(&g.p));
    g.p.gold = 10;
    assert(strstr(framesVisit(&g), "HELLO") && g.p.gold == 10);
    // It all comes back from the card, and things that can't have happened don't.
    Save full = g.p, back;
    assert(writeSave(0, &full) && load(0, &back) == SLOT_READY && !memcmp(back.wildLife, full.wildLife, sizeof full.wildLife) && back.frames == full.frames);
    refuse(0, 0, 4, NULL);
    refuse(0, 0, FRAMES_FULL, NULL);
    refuse(0, 0, FRAMES_BITS, NULL);
    refuse(3, ROOT_EDGE, FRAMES_BITS, &full); // Seen, and never studied
    for (int k = 0; k < WILD_KINDS; k++) {
        refuse(k, 0x8000 | full.wildLife[k], 0, NULL);
        refuse(k, haunts[k < 4 ? 32 : 0].district == (full.wildLife[k] & LOCALE_BITS) ? GREYWATER | ACTION_NOTED : haunts[k < 4 ? 32 : 0].district, 0, NULL);
        refuse(k, ACTION_NOTED, 0, NULL); // Nowhere at all
    }
    refuse(CINDER_MOUSE, EMBER_TOWN | RAIN_NOTED, 0, NULL);
    printf("PASS %d places to watch eight neighbors, %d steps on open ground, one long nap and eight frames\n", HAUNTS, steps);
}
