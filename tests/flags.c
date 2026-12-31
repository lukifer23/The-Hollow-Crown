#include "pilot.h"
#include "standing.h"
#include "footpaths.h"
#include <stdlib.h>
#include <time.h>

// Keep the camera on the direction of travel. Ask the real compass for
// the next turn. No teleports, chosen waypoints or straight-line fallback.
static void useNeedle(int slot) {
    Point start = {g.p.x, g.p.z}, last = start;
    int stalled = 0;
    bool south = slot != HOME_BELL, spotted = false, close = false;
    assert(flagIndex(&g) == slot);
    for (int tick = 0; tick < 17600 && flagIndex(&g) == slot; tick++) {
        Point pt;
        float d;
        if (!guideTurn(&g, &pt, &d) || !g.guide.found || !isfinite(d) || stalled > 96) {
            fprintf(stderr, "Flag %d lost at %.2f, %.2f bent %d/%d nodes %d no progress %d\n", slot,
                    g.p.x, g.p.z, g.guide.next, g.guide.count, g.guide.explored, stalled);
            assert(0);
        }
        if (!spotted && (south ? g.p.z < -290 : g.p.z > -387)) {
            mark(south ? "followRed" : "findBell");
            spotted = true;
        }
        if (!close && (south ? g.p.z < -565 : g.p.z > -56)) {
            mark(south ? "lastStreet" : "lastTurn");
            close = true;
        }
        float u = pt.x - g.p.x, v = pt.z - g.p.z, r = dist(u, v);
        assert(r > .0001f);
        float speed = .016f + .006f * g.opt.speed;
        float turn = clamp(remainderf(atan2f(u, v) - g.p.yaw, 2 * PI) * 3.7f, -.74f, .74f);
        float a = g.p.yaw + turn * speed;
        cmd((Cmd){.x = (u * cosf(a) - v * sinf(a)) / r,
                  .z = (u * sinf(a) + v * cosf(a)) / r,
                  .turn = turn,
                  .held = SPRINT});
        if (dist(last.x - g.p.x, last.z - g.p.z) > .43f) {
            stalled = 0;
            last = (Point){g.p.x, g.p.z};
        } else
            ++stalled;
        assert(g.page == PLAY && g.p.hp > 0 && valid(&g.p));
    }
    Point goal = flagPoint(&g.p, slot);
    assert(!g.pin && dist(g.p.x - goal.x, g.p.z - goal.z) < 2.4f &&
           dist(g.p.x - start.x, g.p.z - start.z) > 500);
}
static void flagDesk(void) {
    press(SELECT);
    press(A);
    assert(g.page == MAP && !g.desk.mode);
    press(SHOT);
    assert(g.desk.mode == MOVE_CURSOR && g.desk.zoom == 1);
}

static void cursor(int x, int z) {
    assert(g.desk.mode == MOVE_CURSOR);
    for (int i = 0; i < 1100; ++i) {
        int dx = x - roundf(g.desk.cursor.x), dz = z - roundf(g.desk.cursor.z);
        if (!dx && !dz)
            return;
        if (abs(dx) < 7 && abs(dz) < 7) {
            if (dx)
                press(dx > 0 ? RIGHT : LEFT);
            else
                press(dz > 0 ? UP : DOWN);
        } else {
            float m = dist(dx, dz);
            cmd((Cmd){.x = dx / m, .z = dz / m});
        }
    }
    fprintf(stderr, "cursor missed %d %d at %.4f %.4f mode %d steps %d page %d\n", x, z,
            g.desk.cursor.x, g.desk.cursor.z, g.desk.mode, g.desk.steps, g.page);
    assert(0);
}
static void still(const char *shot) {
    mark(shot);
    pauseSteps(72);
}
static void restore(int active) {
    resumeTrip();
    assert(flagIndex(&g) == active);
}
static void readWay(int stops, const char *start, const char *middle, const char *end) {
    int mode = g.desk.mode, zoom = g.desk.zoom, clock = g.p.clock, pin = g.pin;
    Point cursor = g.desk.cursor, aim = g.desk.proposed;
    int at = g.desk.slot;
    assert(canTrace(&g));
    press(SPRINT);
    assert(g.page == MAP && g.desk.mode == TRACE_PATH &&
           g.desk.lastStop == 1 + (int)(g.desk.distance / 64) && g.desk.lastStop >= stops &&
           g.desk.stop == 0);
    int n = g.desk.lastStop;
    Point a = tracePoint(&g, 0);
    assert(a.x == g.p.x && a.z == g.p.z);
    press(LEFT);
    assert(!g.desk.stop && !canTrace(&g));
    if (start)
        still(start);
    for (int i = 1; i <= n; i++) {
        press(RIGHT);
        Point b = tracePoint(&g, i);
        assert(g.desk.stop == i && dist(a.x - b.x, a.z - b.z) < 64.01f);
        assert(!solid(FIELD, b.x, b.z, .3f));
        a = b;
        if (i == n / 2 && middle) {
            press(R);
            assert(g.desk.zoom == 3);
            still(middle);
            press(L);
        }
    }
    assert(a.x == g.desk.trial.bends[g.desk.trial.count - 1].x &&
           a.z == g.desk.trial.bends[g.desk.trial.count - 1].z);
    press(RIGHT);
    assert(g.desk.stop == n);
    if (end)
        still(end);
    press(UP);
    assert(g.desk.stop == 0);
    press(DOWN);
    assert(g.desk.stop == n);
    press(LEFT);
    assert(g.desk.stop == n - 1);
    press(A);
    press(Y);
    press(X);
    assert(g.desk.mode == TRACE_PATH);
    press(B);
    assert(g.desk.slot == at && g.desk.mode == mode && g.desk.zoom == zoom && g.p.clock == clock &&
           g.pin == pin && g.desk.cursor.x == cursor.x && g.desk.cursor.z == cursor.z &&
           g.desk.proposed.x == aim.x && g.desk.proposed.z == aim.z);
}
// Choose a point by hand, use exactly the previewed route and stop
// when the game clears the flag. Suitable for out-of-order discoveries.
void hikeTo(int x, int z) {
    flagDesk();
    press(L);
    cursor(x, z);
    assert(g.desk.clear);
    press(A);
    assert(g.desk.trial.found);
    if (g.desk.mode == LIST_FLAGS)
        assert(g.p.flagsOnMap[g.desk.slot].set && g.p.flagsOnMap[g.desk.slot].x == x &&
               g.p.flagsOnMap[g.desk.slot].z == z);
    else
        assert(g.desk.mode == SET_FLAG);
    press(A);
    if (g.page == MAP && g.desk.mode == REPLACE_FLAG) {
        assert(g.p.flagsOnMap[g.desk.slot].set);
        press(A);
    }
    assert(g.page == PLAY && flagIndex(&g) >= 0);
    seek(-4, NULL);
    go(x, z);
}
void eastFlag(void) {
    int tracked = g.p.tracked;
    flagDesk();
    press(L);
    cursor(425, -34);
    assert(g.desk.clear && !g.desk.zoom);
    press(A);
    assert(g.desk.mode == SET_FLAG && g.desk.trial.found);
    still("watchMap");
    readWay(7, "westStart", "splitRoad", "citadelFlag");
    press(A);
    assert(g.p.flagsOnMap[0].set && g.p.flagsOnMap[0].x == 425 && g.p.tracked == tracked);
    restore(0);
}
void flagsWalk(void) {
    init(&g);
    pauseSteps(25);
    press(A);
    press(RIGHT);
    press(A);
    int tracked = g.p.tracked;
    press(SELECT);
    press(A);
    assert(g.page == MAP && !g.desk.mode && !g.regionChart);
    still("villagePaper");
    press(SHOT);
    assert(g.desk.mode == MOVE_CURSOR);
    still("hereNow");
    press(L);
    assert(!g.desk.zoom);
    still("tallMap");
    cursor(0, -619);
    assert(!g.desk.clear);
    press(A);
    assert(g.desk.mode == MOVE_CURSOR && !g.pin);
    press(R);
    press(R);
    still("noWater");
    cursor(45, -592);
    press(R);
    assert(g.desk.zoom == 3);
    assert(g.desk.clear);
    still("byLoft");
    press(A);
    assert(g.desk.mode == SET_FLAG && g.desk.trial.found && g.desk.distance > 560);
    press(L);
    press(L);
    press(L);
    still("walkPreview");
    readWay(8, "trailOut", "trailCut", "trailEnd");
    assert(!g.pin && !g.p.flagsOnMap[0].set);
    press(B);
    press(X);
    assert(!g.p.flagsOnMap[0].set && !g.pin &&
           dist(g.desk.cursor.x - g.p.x, g.desk.cursor.z - g.p.z) < .01f);
    cursor(45, -592);
    press(A);
    press(A);
    assert(g.p.flagsOnMap[0].set && g.p.flagsOnMap[0].z == -592);
    restore(0);
    still("redRecalled");
    press(SELECT);
    press(A);
    press(X);
    assert(g.regionChart && !g.desk.mode);
    still("southBeyond");
    press(SHOT);
    press(L);
    assert(g.guide.found && g.guide.pin == g.pin);
    still("wholeJourney");
    readWay(8, NULL, "trackedRoad", NULL);
    press(SHOT);
    assert(g.desk.mode == LIST_FLAGS && g.desk.slot == 0);
    readWay(8, NULL, NULL, NULL);
    press(B);
    press(SELECT);
    useNeedle(0);
    still("redArrival");
    restore(-1);
    flagDesk();
    press(SHOT);
    assert(g.desk.mode == LIST_FLAGS && g.desk.slot == 0);
    still("remembered");
    press(Y);
    assert(g.desk.mode == ERASE_FLAG);
    still("eraseAsk");
    press(B);
    assert(g.p.flagsOnMap[0].set);
    press(X);
    cursor(60, -605);
    press(B);
    assert(g.p.flagsOnMap[0].z == -592 && g.desk.mode == LIST_FLAGS);
    press(DOWN);
    press(A);
    cursor(2, -702);
    press(A);
    press(A);
    assert(g.p.flagsOnMap[1].set);
    restore(1);
    flagDesk();
    press(SHOT);
    press(X);
    cursor(11, -665);
    press(A);
    press(A);
    assert(g.p.flagsOnMap[1].z == -665 && flagIndex(&g) == 1);
    flagDesk();
    press(SHOT);
    press(Y);
    press(A);
    assert(!g.pin && !g.p.flagsOnMap[1].set && g.p.flagsOnMap[0].set);
    press(B);
    press(X);
    press(Y);
    assert(g.desk.mode == BELL_ROUTE && g.desk.trial.found);
    press(L);
    still("homewardCompass");
    readWay(8, "trailHead", "trailBack", "trailBell");
    press(A);
    restore(HOME_BELL);
    useNeedle(HOME_BELL);
    still("welcomeBell");
    restore(-1);
    assert(g.p.flagsOnMap[0].set && g.p.flagsOnMap[0].z == -592 && !g.p.flagsOnMap[1].set);
    assert(!g.p.flags && g.p.tracked == tracked && !g.p.xp);
    puts("PASS trace a proposed flag, active journey, saved flag and return to the bell without "
         "edits");
    printf("PASS four map scales, preview, wet ground, move, undo, remove, remembered flags, both "
           "journeys by the needle\n");
}

void otherSide(void) {
    init(&g);
    press(A);
    press(LEFT);
    press(A);
    flagDesk();
    cursor(54, -57);
    press(A);
    press(A);
    assert(flagIndex(&g) == 0);
    go(0, 12);
    go(-47, 12);
    use(WEST_ROAD);
    assert(g.p.area == WINDMERE && flagIndex(&g) == 0 && goal(&g)->site == WIND_BACK);
    restore(0);
    assert(goal(&g)->site == WIND_BACK);
    go(47, 12);
    use(WIND_BACK);
    assert(g.p.area == FIELD && flagIndex(&g) == 0);
    Point q;
    assert(destination(&g, &q) && q.x == 54 && q.z == -57);
    press(SELECT);
    press(A);
    press(B);
    press(X);
    assert(!g.pin && g.p.flagsOnMap[0].set);
    restore(-1);
    assert(g.p.flagsOnMap[0].set);
    printf("PASS personal flag survives both sides of an arch and a reload, then yields to X\n");
}

void flagHistory(bool after) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    // Compare the migrated bytes on the continue tick. A second play
    // tick would advance time before the comparison.
    cmd((Cmd){.held = A, .hit = A});
    assert(g.page == PLAY && !g.pin && g.p.shore == 511 && g.p.z < -510 && g.p.xp == 27);
    if (!after) {
        assert(writeSave(0, &g.p));
        return;
    }
    int z[] = {-27, 12, -592, -707};
    int x[] = {0, -37, 45, 6};
    for (int i = 0; i < MAP_FLAGS; i++) {
        flagDesk();
        press(L);
        cursor(x[i], z[i]);
        press(A);
        assert(g.desk.mode == SET_FLAG && g.desk.slot == i);
        press(A);
        restore(i);
        for (int k = 0; k <= i; k++) {
            MapFlag m = g.p.flagsOnMap[k];
            assert(m.set && m.x == x[k] && m.z == z[k]);
        }
    }
    flagDesk();
    cursor(-60, -597);
    press(A);
    press(A);
    assert(g.desk.mode == REPLACE_FLAG && g.p.flagsOnMap[0].z == -27);
    press(B);
    press(B);
    press(B);
    press(SELECT);
    restore(3);
    assert(g.p.flagsOnMap[0].z == -27);
    flagDesk();
    cursor(-60, -597);
    press(A);
    press(A);
    press(A);
    restore(0);
    assert(g.p.flagsOnMap[0].z == -597 && g.p.shore == 511);
    flagDesk();
    press(SHOT);
    press(X);
    cursor(x[1], z[1]);
    press(A);
    assert(g.desk.mode == MOVE_CURSOR && g.p.flagsOnMap[0].z == -597);
    press(SELECT);
    assert(valid(&g.p) && g.page == PLAY && flagIndex(&g) == 0);
    Save copy = safeProfile(&g);
    assert(valid(&copy) && copy.followFlag == 1);
    copy.flagsOnMap[1] = copy.flagsOnMap[0];
    assert(!valid(&copy));
    copy = safeProfile(&g);
    copy.followFlag = MAP_FLAGS + 2;
    assert(!valid(&copy));
    printf("PASS 0.56 west pass round trip, full flag book, refused overlap, cancelled and "
           "confirmed replacement\n");
}

static void rideToFlag(Point from, Point to) {
    static Game rider;
    init(&rider);
    resume(&rider, (Save){.hp = 100, .x = from.x, .z = from.z, .riding = 1, .sunhart = MET_AMA | FED_ROWAN | COURIER,
                          .flagsOnMap = {{to.x, to.z, true}}});
    pinDirection(&rider, PERSONAL);
    for (int n = 0; n < 60 * 60 && flagIndex(&rider) == 0; n++) {
        Point q;
        float remaining;
        assert(guideTurn(&rider, &q, &remaining));
        float x = q.x - rider.p.x, z = q.z - rider.p.z, d = fmaxf(1, dist(x, z));
        float sn = sinf(rider.p.yaw), cs = cosf(rider.p.yaw);
        step(&rider, (Cmd){.x = (x * cs - z * sn) / d, .z = (z * cs + x * sn) / d});
        rider.p.hp = 100;
    }
    if (flagIndex(&rider) == 0)
        fprintf(stderr, "Never arrived at %.0f %.0f, stopped at %.2f %.2f\n", to.x, to.z, rider.p.x, rider.p.z);
    assert(flagIndex(&rider) < 0);
}

// Probe the same graph the cursor uses. This is a geometric stress test,
// separate from flagsWalk, which drives the traveller with commands.
static float sample(unsigned *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return (*seed >> 8) / 16777216.f;
}
void mapSurvey(bool wide) {
    static const Point ledges[][2] = {
        {{246, 2}, {-88, -403}},    {{134, 196}, {106, -358}}, {{-21, -682}, {-88, -403}},
        {{30, 223}, {114, -359}},   {{204, 30}, {102, -291}},  {{106, -358}, {-88, -403}},
        {{-63, -401}, {-88, -403}}, {{31, -681}, {154, -169}},
    };
    static Point candidates[2048 + 512];
    unsigned seed = wide ? 177005u : 45822u;
    int n = wide ? 2048 : 32, pairs = wide ? 65536 : 96,
        special = wide ? 0 : sizeof ledges / sizeof ledges[0];
    int side = wide ? 512 : 16, extra = wide ? 32768 : 96;
    Game probe = {0};
    resume(&probe,
           (Save){.hp = 100, .z = -27, .riding = 1, .sunhart = MET_AMA | FED_ROWAN | COURIER});
    for (int i = 0; i < n; i++) {
        Point q;
        int tries = 0;
        do {
            q.x = sample(&seed) * 504 - 252;
            q.z = sample(&seed) * 1010 - 734;
            assert(++tries < 100);
        } while (!flagLanding(q, &candidates[i]));
    }
    // Keep the first 65,536 trips reproducible. Use an independent seed
    // for the new diagonal and lateral crossings in both directions.
    unsigned lateral = 915882u;
    for (int i = 0; i < side; i++) {
        Point q;
        int tries = 0;
        do {
            q.x = 256 + sample(&lateral) * 249;
            q.z = -154 + sample(&lateral) * 218;
            assert(++tries < 100);
        } while (!flagLanding(q, &candidates[n + i]));
    }
    GuidePath line = {0};
    int peak = 0, turns = 0, shorts = 0, besides = 0;
    static Point beside[16];
    const char *path = wide ? getenv("MAP_REPORT") : NULL;
    FILE *log = path ? fopen(path, "wx") : NULL;
    assert(!path || log);
    if (log)
        fputs("x,z,target_x,target_z,meters,bends,peak_nodes,plan_us\n", log);
    double sum = 0;
    for (int i = -special; i < pairs + extra; i++) {
        Point a, b;
        if (i < 0) {
            a = ledges[i + special][0];
            b = ledges[i + special][1];
        } else if (i >= pairs) {
            Point east = candidates[n + ((i - pairs) / 2) % side];
            Point home = i - pairs < side * 2 ? flagPoint(&probe.p, HOME_BELL)
                                              : candidates[(int)(sample(&lateral) * (n + side))];
            a = i % 2 ? home : east;
            b = i % 2 ? east : home;
        } else {
            a = candidates[i % n];
            b = i < n ? flagPoint(&probe.p, HOME_BELL) : candidates[(int)(sample(&seed) * n)];
        }
        probe.p.x = a.x;
        probe.p.z = a.z;
        clock_t start = log ? clock() : 0;
        previewTrail(&probe, &line, b);
        clock_t cost = log ? clock() - start : 0;
        float meters = 0;
        if (!line.found)
            fprintf(stderr, "No mounted route %.0f %.0f to %.0f %.0f, %d searched, %d turns\n", a.x,
                    a.z, b.x, b.z, line.explored, line.count);
        assert(line.found);
        if (line.explored > peak)
            peak = line.explored;
        if (line.count > turns)
            turns = line.count;
        for (int j = 0; j < line.count; j++) {
            assert(footLine(FIELD, a, line.bends[j], .49f));
            meters += dist(a.x - line.bends[j].x, a.z - line.bends[j].z);
            a = line.bends[j];
        }
        // Something of somebody's can stand right beside a landing. The route
        // stops a step short, so ride those and see that they still count.
        if (dist(a.x - b.x, a.z - b.z) >= .01f) {
            assert(dist(a.x - b.x, a.z - b.z) < 1.01f && otherOccupants(&probe, FIELD, b.x, b.z, .53f));
            int back = line.count > 4 ? line.count - 4 : 0;
            bool rode = false;
            for (int k = 0; k < besides; k++)
                rode |= beside[k].x == b.x && beside[k].z == b.z;
            if (!rode) {
                assert(besides < COUNT(beside));
                beside[besides++] = b;
                rideToFlag(line.bends[back], b);
            }
            shorts++;
        }
        sum += meters;
        if (log)
            fprintf(log, "%.0f,%.0f,%.0f,%.0f,%.3f,%d,%d,%.1f\n", probe.p.x, probe.p.z, b.x, b.z,
                    meters, line.count, line.explored, 1e6 * cost / CLOCKS_PER_SEC);
    }
    if (log)
        assert(!ferror(log) && !fclose(log));
    printf("Mean trip %.2fm\n", sum / (pairs + extra + special));
    if (shorts)
        printf("PASS %d trips stop a step short of %d landings with something beside them, and a rider still arrives\n", shorts, besides);
    printf("PASS flag navigation sample, %d trips, %d search high water, %d most turns\n",
           pairs + extra + special, peak, turns);
}

void followHome(void) {
    flagDesk();
    press(Y);
    press(A);
    useNeedle(HOME_BELL);
    go(0, -16);
    go(8.56f, -16);
    use(COTTAGE);
    assert(g.p.area == HOME);
}

void kilnHistory(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_MOVED);
    press(A);
    assert(g.page == PLAY && g.p.area == FIELD && valid(&g.p));
    MapFlag original = g.p.flagsOnMap[0];
    assert(original.set && original.x == -78 && original.z == -662);
    assert(solid(FIELD, original.x, original.z, .31f));
    float moved = dist(g.p.x - original.x, g.p.z - original.z);
    assert(moved > 0 && moved <= 4 && nearbyPlace(&g) == SHELL_KILN);
    Point landing = flagPoint(&g.p, 0);
    assert(!solid(FIELD, landing.x, landing.z, .49f) &&
           dist(landing.x - original.x, landing.z - original.z) <= 4);
    resumeTrip();
    flagDesk();
    press(SHOT);
    assert(g.desk.mode == LIST_FLAGS && g.desk.slot == 0 && g.desk.trial.found);
    press(A);
    for (int n = 0; n < 200 && flagIndex(&g) == 0; n++) {
        Point q;
        float remaining;
        assert(guideTurn(&g, &q, &remaining) && g.guide.found);
        float x = q.x - g.p.x, z = q.z - g.p.z;
        float sn = sinf(g.p.yaw), cs = cosf(g.p.yaw);
        float d = fmaxf(1, dist(x, z));
        cmd((Cmd){.x = (x * cs - z * sn) / d, .z = (z * cs + x * sn) / d});
    }
    assert(!g.pin && !g.p.xp && nearbyPlace(&g) == SHELL_KILN);
    resumeTrip();
    assert(g.p.flagsOnMap[0].x == original.x && g.p.flagsOnMap[0].z == original.z && valid(&g.p));
    printf("PASS 0.59 rest beneath the kiln moved %.2f m, original flag retained with an "
           "accessible approach\n",
           moved);
}
