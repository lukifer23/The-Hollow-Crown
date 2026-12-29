#include "pilot.h"
#include <stdlib.h>
static float walked;
static int changes;
void pauseSteps(int n) {
    while (n-- > 0)
        cmd((Cmd){0});
}

// Ease the camera along a real walking line. Movement is expressed in
// the same camera-relative axes as a physical stick, including the turn
// applied at the beginning of this tick.
static bool tryStroll(float x, float z, unsigned held) {
    assert(g.page == PLAY);
    float start = dist(x - g.p.x, z - g.p.z);
    int budget = 180 + (int)(start * 24);
    for (int n = 0; n < budget; n++) {
        float u = g.p.x, v = g.p.z, dx = x - u, dz = z - v, r = dist(dx, dz);
        if (r < .14f)
            return true;
        float lookAhead = fminf(r, 8.f);
        float rise = surface(g.p.area, u + dx * lookAhead / r, v + dz * lookAhead / r) -
                     surface(g.p.area, u, v);
        float want = clamp(.195f - .56f * atan2f(rise, lookAhead), -.105f, .48f);
        float speed = .016f + .006f * g.opt.speed;
        float turn = clamp(remainderf(atan2f(dx, dz) - g.p.yaw, 2 * PI) * 3.7f, -.62f, .62f);
        float bearing = g.p.yaw + turn * speed;
        float s = sinf(bearing), c = cosf(bearing);
        float pace = g.p.riding ? fminf(1, r * 1.23f) : 1;
        cmd((Cmd){.x = (dx * c - dz * s) * pace / r,
                  .z = (dx * s + dz * c) * pace / r,
                  .turn = turn,
                  .tilt = clamp((want - g.pitch) * 1.628f, -.29f, .29f),
                  .held = held});
        walked += dist(g.p.x - u, g.p.z - v);
        changes += blockX(g.p.x) != blockX(u) || blockZ(g.p.z) != blockZ(v);
        assert(isfinite(g.p.x) && isfinite(g.p.z) && g.page == PLAY && g.p.hp > 0);
    }
    return false;
}

void stroll(float x, float z, unsigned held) {
    if (tryStroll(x, z, held))
        return;
    fprintf(stderr, "Obstruction at %.3f %.3f walking to %.2f %.2f\n", g.p.x, g.p.z, x, z);
    abort();
}
void inspectMark(int id, const char *frame) {
    if (nearbyPlace(&g) != id) {
        fprintf(stderr, "At %.3f %.3f expected %d got %d\n", g.p.x, g.p.z, id, nearbyPlace(&g));
        abort();
    }
    int xp = g.p.xp;
    bool newPlace = !seenPlace(&g.p, id);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == id && seenPlace(&g.p, id));
    assert(g.p.xp == xp + 3 * newPlace);
    if (frame) {
        mark(frame);
        pauseSteps(198);
    }
    press(B);
    assert(g.page == PLAY);
}
static void walk(float x, float z) {
    stroll(x, z, 0);
}
// Talking distance stops a walker, even if we keep walking into them.
// Accept only actual contact with the expected resident, give them room,
// wait for the crossing and still reach the original mark at full precision.
static bool crossRoad(int id, float x, float z) {
    if (tryStroll(x, z, 0))
        return false;
    int i = actorIndex(id);
    Site here = liveSite(&g, id);
    assert(i >= 0 && here.area == FIELD && g.p.area == FIELD && !g.p.riding);
    const Neighbor *n = &g.folk[i];
    // On South Lane we can meet head-on several steps before the mark.
    float dx = here.x - g.p.x, dz = here.z - g.p.z;
    assert(!n->moving && dx * (x - g.p.x) + dz * (z - g.p.z) > 0);
    assert(dist(dx, dz) >= .649f && dist(dx, dz) <= .651f);
    int start = n->moment;
    // Stay on this side of the walker. The market stalls are close by.
    float side = dx > 0 ? -1 : 1;
    walk(x + side * (z == -6 ? 2.85f : 3.5f), g.p.z);
    assert(dist(g.p.x - here.x, g.p.z - here.z) > TALK_RANGE);
    int tick;
    for (tick = 0; tick < 240; tick++) {
        // Talla stops just outside the inn. Pip continues along the lane.
        if (n->moment != start && (id == SMITH ? !n->moving && dist(n->at.x - x, n->at.z - z) > 1
                                               : fabsf(n->at.z - z) >= 3.4f))
            break;
        pauseSteps(1);
    }
    assert(tick < 240);
    walk(x, z);
    assert(dist(g.p.x - x, g.p.z - z) < .14f);
    return true;
}

void loomCrossingChecks(void) {
    // Reproduce the South Lane, forge and supper stops from the 72-lap replays.
    resume(&g, (Save){.hp = 100, .z = -24.3f, .yaw = PI, .sunrises = 7, .clock = 19320});
    assert(crossRoad(PIP, 0, -27));
    assert(g.p.hp == 100 && g.page == PLAY);
    resume(&g, (Save){.hp = 100, .z = -8.1f, .sunrises = 11, .clock = 11408});
    assert(crossRoad(PIP, 0, -6));
    assert(g.p.hp == 100 && g.page == PLAY);
    resume(&g, (Save){.hp = 100, .x = -5, .z = -5.5f, .sunrises = 11, .clock = 30259});
    assert(crossRoad(PIP, -4, -4));
    assert(g.p.hp == 100 && g.page == PLAY);
    resume(&g, (Save){.hp = 100, .z = -30.8f, .yaw = PI, .sunrises = 13, .clock = 19084});
    assert(crossRoad(PIP, 0, -36));
    assert(g.p.hp == 100 && g.page == PLAY);
    resume(&g, (Save){.hp = 100, .x = -4.95f, .z = -3, .sunrises = 16, .clock = 26978});
    assert(crossRoad(SMITH, -6, -2.3f));
    assert(g.p.hp == 100 && g.page == PLAY);
    puts("PASS leave room for Pip and Talla and return to all five marks");
}
static void panorama(float x, float z, float pitch, const char *frame) {
    look(x, z, pitch);
    mark(frame);
    pauseSteps(49);
}
static void beginWalk(void) {
    init(&g);
    pauseSteps(40);
    press(A);
    press(LEFT);
    press(DOWN);
    press(RIGHT);
    press(RIGHT);
    press(A);
}

static void valleyCircuit(void) {
    walked = 0;
    changes = 0;
    walk(0, -18);
    panorama(48, 177, -.114f, "skyline");
    crossRoad(PIP, 0, -27);
    crossRoad(PIP, 0, -36);
    walk(8, -42);
    panorama(80, -58, .054f, "toGannet");
    walk(21, -48);
    inspectMark(FIRST_STONE, "stone");
    walk(23, -48);
    walk(42, -54);
    mark("oats");
    walk(54, -57);
    panorama(80, -66, -.094f, "farm");
    walk(69, -63);
    panorama(80, -58, -.222f, "windmill");
    walk(80, -68);
    walk(80, -63.7f);
    panorama(80, -57, -.212f, "sails");
    inspectMark(GOLDEN_MILL, "gannet");
    walk(80, -68);
    walk(91, -54);
    walk(94, -44);
    walk(99, -48);
    walk(101, -47);
    panorama(101, -44, .22f, "camp");
    inspectMark(OLD_SURVEY, "brass");
    walk(99, -48);
    walk(94, -44);
    walk(98, -32);
    walk(108, -18);
    panorama(128, -18, .214f, "bridge");
    walk(128, -18);
    panorama(128, 24, .263f, "oldBed");
    inspectMark(DRY_SPAN, "reeds");
    walk(141, -18);
    walk(149, -18);
    walk(167, -5);
    walk(164, 12);
    walk(154, 24);
    panorama(146, 46, .096f, "splitMill");
    walk(154, 36);
    panorama(194, 56, -.042f, "greywater");
    walk(154, 46);
    walk(152, 46);
    inspectMark(SPLIT_MILL, "wheel");
    walk(155, 54);
    walk(145, 54);
    walk(168, 72);
    walk(183, 69);
    walk(184, 64);
    walk(186, 61);
    panorama(196, 58, -.17f, "veil");
    walk(185, 64);
    walk(192, 63);
    walk(193.6f, 61);
    panorama(196, 56, -.217f, "behind");
    inspectMark(FOUNTAIN_HEAD, "spray");
    walk(192, 63);
    walk(183, 69);
    walk(168, 72);
    walk(145, 54);
    walk(134, 65);
    walk(141, 84);
    walk(126, 102);
    panorama(48, 177, -.17f, "winding");
    walk(102, 110);
    walk(77, 117);
    walk(66, 128);
    walk(85, 139);
    walk(91, 150);
    walk(75, 158);
    panorama(44, 177, -.241f, "meridian");
    walk(60, 157);
    panorama(48, 177, -.248f, "reached");
    walk(48, 171);
    panorama(48, 177, -.226f, "summit");
    walk(48, 172.66f);
    inspectMark(SUN_RING, "bellNotch");
    walk(48, 171);
    walk(45, 165);
    walk(43, 159);
    panorama(-20, -2, .415f, "overlook");
    press(SELECT);
    press(A);
    assert(g.page == MAP && g.regionChart);
    press(UP);
    press(UP);
    mark("valley");
    pauseSteps(148);
    press(B);
    press(B);
    assert(g.page == PLAY);
    walk(41, 165);
    walk(13, 158);
    walk(-10, 137);
    walk(-29, 125);
    panorama(0, 0, .33f, "descent");
    walk(-58, 130);
    walk(-85, 104);
    walk(-107, 95);
    panorama(-124, 89, .098f, "woods");
    walk(-122, 77);
    walk(-122, 54);
    mark("firTrail");
    walk(-105, 43);
    walk(-90, 25);
    walk(-90, 18);
    panorama(-166, 12, .139f, "westBank");
    walk(-90, 0);
    walk(-94, -24);
    walk(-75, -28);
    walk(-58, -43);
    walk(-38, -51);
    walk(-18, -45);
    crossRoad(PIP, 0, -36);
    panorama(0, 1, .113f, "homeward");
    crossRoad(PIP, 0, -27);
    assert(walked > 860 && changes >= 30 && __builtin_popcount((unsigned)g.p.placesRead) == 7);
    assert(g.p.xp == 21 && g.p.exploration >= 21);
    press(START);
    for (int i = 0; i < 3; i++) // Save now
        press(DOWN);
    press(A);
    if (g.page == PAUSE)
        press(B);
    assert(g.page == PLAY);
    Save p;
    assert(load(0, &p) == SLOT_READY && p.placesRead == g.p.placesRead && dist(p.x, p.z + 27) < 1);
    pauseSteps(54);
    mark("return");
}

void longWalk(void) {
    beginWalk();
    valleyCircuit();
    printf("PASS Long Road %.1f m, %d cell crossings, seven places recorded\n", walked, changes);
}

void enduranceWalk(void) {
    float total = 0;
    int crossed = 0, clock = 0, steps = 0;
    beginWalk();
    int laps = 12;
    const char *value = getenv("LAPS");
    if (value) {
        char *end;
        long count = strtol(value, &end, 10);
        assert(*value && !*end && count >= 12 && count <= 72);
        laps = (int)count;
    }
    for (int lap = 1; lap <= laps; lap++) {
        recordLap(lap);
        valleyCircuit();
        total += walked;
        crossed += changes;
        crossRoad(PIP, 0, -6);
        crossRoad(PIP, -4, -4);
        walk(-7, -1);
        walk(-11, .45f);
        use(DOOR);
        assert(g.p.area == INN);
        go(0, 1.6f);
        look(0, 3.5f, .042f);
        pauseSteps(30);
        resumeTrip();
        go(0, -3.6f);
        use(RETURN);
        assert(g.p.area == FIELD);
        crossRoad(SMITH, -6, -2.3f);
        crossRoad(PIP, 0, -6);
        if (crossRoad(PIP, 0, -27))
            printf("Pip crossed on lap %d\n", lap);
        resumeTrip();
        assert(g.p.xp == 21 && g.p.hp == 100);
        steps += (51840 + g.p.clock - clock) % 51840;
        clock = g.p.clock;
        mark("end");
    }
    assert(total > 13000 && crossed >= 500 && steps > 3 * 51840);
    printf("PASS Endurance %.1f m, %d crossings, %d clock ticks, %d save and continue pairs\n",
           total, crossed, steps, 2 * laps);
}
