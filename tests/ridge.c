#include "pilot.h"

void resumeTrip(void) {
    Save expected = safeProfile(&g);
    assert(valid(&expected));
    press(START);
    press(UP);
    press(A);
    if (g.page != TITLE)
        fprintf(stderr, "Not at the title: page %d row %d card %d save %d area %d\n", g.page, g.row, g.card, g.save, g.p.area);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == expected.area && valid(&g.p));
    assert(g.p.x == expected.x && g.p.z == expected.z && g.p.riding == expected.riding);
    assert(safeProfile(&g).followPlace == expected.followPlace && g.viaSign == expected.viaSign);
    assert(!memcmp(g.p.roads, expected.roads, sizeof(g.p.roads)));
    assert(!memcmp(g.p.visited, expected.visited, sizeof(g.p.visited)));
    assert(g.p.placesRead == expected.placesRead && g.p.cutRead == expected.cutRead &&
           g.p.shore == expected.shore && g.p.passRead == expected.passRead &&
           g.p.keeper == expected.keeper && g.p.skyworks == expected.skyworks &&
           g.p.printer == expected.printer && g.p.watch == expected.watch &&
           g.p.sail == expected.sail && g.p.flags == expected.flags &&
           g.p.riverCase == expected.riverCase && g.p.weapon == expected.weapon && g.p.secondFire == expected.secondFire);
    assert(g.p.boughSites == expected.boughSites && g.p.knock == expected.knock &&
           !memcmp(g.p.valves, expected.valves, sizeof g.p.valves));
    assert(g.p.thursday == expected.thursday);
    assert(g.p.passage == expected.passage);
    assert(g.p.school == expected.school);
    assert(g.p.ashbank == expected.ashbank && g.p.bellows == expected.bellows && g.p.debt == expected.debt);
    assert(g.p.furnace == expected.furnace && g.p.audience == expected.audience);
    assert(g.p.palace == expected.palace && g.p.watchfire == expected.watchfire);
    assert(g.p.whiteTrip == expected.whiteTrip && g.p.lastTrip == expected.lastTrip);
    assert(g.p.guideChoice == expected.guideChoice);
    assert(g.p.hammer == expected.hammer && g.p.spare == expected.spare);
    assert(g.p.carriage == expected.carriage && g.p.chimes == expected.chimes && !g.cart.active);
    assert(!g.y && !g.gait.gliding && !g.gait.over && !g.gait.diving);
}

void climbEast(unsigned held) {
    const Point path[] = {{47, 12},   {62, 12},  {82, 8},   {94, 16},    {94, 46},
                          {102, 56},  {120, 64}, {134, 65}, {141, 84},   {126, 102},
                          {102, 110}, {77, 117}, {66, 128}, {85, 139},   {91, 150},
                          {75, 158},  {60, 157}, {48, 171}, {48, 172.8f}};
    for (int i = 0; i < COUNT(path); ++i) {
        stroll(path[i].x, path[i].z, held);
        if (i == 5)
            mark("ford");
        if (i == 11)
            mark("stepsEast");
        if (i == 15)
            mark("spur");
        assert(g.p.area == FIELD && valid(&g.p));
    }
    assert(nearbyPlace(&g) == SUN_RING);
    inspectMark(SUN_RING, NULL);
    stroll(48, 171, 0);
    stroll(45, 165, 0);
    stroll(43, 159, 0);
    assert(surface(FIELD, g.p.x, g.p.z) > 50);
}
void ridgeWalk(void) {
    forestWalk();
    toSmith();
    go(0, 2);
    go(0, 12);
    climbEast(SPRINT);
    look(-28, -142, .445f);
    pauseSteps(45);
    mark("ridgeTakeoff");
    Point start = {g.p.x, g.p.z};
    float peak = 0, fall = 0, error = 0;
    int n = 0, over = 0;
    bool riverSave = false;
    Cmd c = {.held = Y, .z = 1, .hit = Y};
    do {
        float before = surface(FIELD, g.p.x, g.p.z) + g.y;
        bool airborne = g.gait.gliding;
        cmd(c);
        c.hit = 0;
        n++;
        float after = surface(FIELD, g.p.x, g.p.z) + g.y;
        if (airborne && g.gait.gliding)
            error = fmaxf(error, fabsf(after - before - g.vy * DT));
        if (g.gait.over)
            ++over;
        if (g.y > 5)
            assert(frameOpponent(&g) < 0 && !g.fight.conflict);
        Save safe = safeProfile(&g);
        assert(valid(&safe) && g.page == PLAY && isfinite(g.view.y) && n < 4100);
        if (!riverSave && g.gait.over && fabsf(g.p.z - 28) < 1) {
            assert(g.gait.gliding && g.y > 12 && !valid(&g.p));
            Point at = {g.p.x, g.p.z};
            float y = g.y;
            press(START);
            for (int i = 0; i < 3; i++) // Save now
                press(DOWN);
            press(A);
            Save bank;
            assert(g.page == PAUSE && g.saved && !g.notice && g.gait.gliding && g.y == y && g.p.x == at.x && g.p.z == at.z);
            assert(load(g.slot, &bank) == SLOT_READY && bank.x == safe.x && bank.z == safe.z);
            assert(bank.z > 31 && (bank.placesRead & (1 << SUN_RING)));
            cmd((Cmd){.hit = B, .held = B});
            riverSave = true;
        }
        assert(g.view.y + .01f >= surface(FIELD, g.view.x, g.view.z));
        peak = fmaxf(peak, g.y);
        fall = fmaxf(fall, before - after);
        if (n == 139)
            markHeld("ledge", c);
        if (n == 409)
            markHeld("lookDown", c);
        if (n == 628)
            markHeld("overTower", c);
        if (n == 929)
            markHeld("overBridge", c);
        if (n == 1150)
            markHeld("overRoofs", c);
        if (n == 1452)
            markHeld("southward", c);
        if (n == 1832)
            markHeld("beside", c);
    } while (g.y > 0);
    float meters = dist(g.p.x - start.x, g.p.z - start.z);
    printf("Ridge %.1f m on one glide, %.1f m clearance, %d ticks over blocked terrain, delta %.3f "
           "%.3f at %.1f %.1f\n",
           meters, peak, over, error, fall, g.p.x, g.p.z);
    assert(!g.gait.gliding && !g.gait.over && !g.y && valid(&g.p));
    assert(riverSave && error < .00005f && fall < .04f);
    assert(meters > 208 && peak > 26 && g.p.z < -45 && over > 12);
    pauseSteps(29);
    mark("landfall");
    resumeTrip();
    pauseSteps(11);
    mark("southRoad");
}
