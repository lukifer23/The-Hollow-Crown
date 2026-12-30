#include "pilot.h"

// Walk the production tracks in both directions, including their hairpins.
// A stall, invisible barrier or misplaced dwelling fails inside stroll().
void followLane(const char *name, int a, int b) {
    int i = 0;
    while (i < nlanes && strcmp(name, lanes[i].name))
        ++i;
    assert(i < nlanes);
    const Track *road = lanes + i;
    for (int k = a;; k += a > b ? -1 : 1) {
        assert(k >= 0 && k < road->count);
        stroll(road->path[k].x, road->path[k].z, SPRINT);
        assert(valid(&g.p));
        if (k == b)
            break;
    }
}
static void view(float x, float z, float tilt, const char *name) {
    look(x, z, tilt);
    mark(name);
    pauseSteps(61);
}

void crossSaltPass(void) {
    leaveVillage();
    stroll(-54, -157, SPRINT);
    stroll(-45, -181, SPRINT);
    stroll(-18, -197, SPRINT);
    followLane("salt_run", 0, 13);
    followLane("lamp_steps", 1, 4);
    assert(beforeSaltwake(g.p.x, g.p.z, 0));
    followLane("lamp_steps", 5, 5);
    assert(!beforeSaltwake(g.p.x, g.p.z, 0));
}
void walkToPass(void) {
    crossSaltPass();
    assert(!beforeSaltwake(g.p.x, g.p.z, 0) && !g.p.shore);
}
static void leavePass(void) {
    walkToPass();
    resumeTrip();
    view(-14, -495, .084f, "firstToll");
    stroll(-10.5f, -495, 0);
    inspectMark(PASS_BOWL, "thumbprint");
    followLane("lamp_steps", 6, 7);
    view(21, -602, .15f, "firstBrine");
    followLane("lamp_steps", 8, 9);
    view(44, -591, .085f, "lanternRoad");
    followLane("kite_sands", 1, 3);
    view(79, -575, -.243f, "fishKite");
    followLane("kite_sands", 4, 4);
    stroll(75, -577, 0);
    inspectMark(WIND_CUP, "rungs");
    stroll(69, -580, 0);
    stroll(59, -581, 0);
    followLane("lamp_steps", 11, 11);
    view(46, -584, -.081f, "hall");
    stroll(51, -582, 0);
    inspectMark(TIDE_COURT, "west");
    stroll(53, -579, 0);
    followLane("swing_lane", 1, 1);
    view(69, -603, .064f, "saltPans");
    stroll(63, -602, 0);
    inspectMark(SUN_HOUSE, "sunDried");
    stroll(61, -592, 0);
    stroll(53, -601, 0);
    view(43, -605, -.105f, "windows");
    stroll(48.5f, -604, 0);
    inspectMark(LAMP_LOFT, "addresses");
    stroll(53, -601, 0);
}

void saltwalk(void) {
    init(&g);
    pauseSteps(25);
    press(A);
    press(RIGHT);
    press(A);
    leavePass();
    resumeTrip();
    followLane("lamp_steps", 13, 15);
    view(2, -713, -.092f, "farPrism");
    followLane("lamp_steps", 16, 18);
    view(2, -713, -.235f, "turnGlass");
    followLane("lamp_steps", 19, 19);
    inspectMark(DAYMARK, "theOldLamp");
    view(30, -582, .142f, "twoTides");
    followLane("lamp_steps", 18, 16);
    followLane("gulls_back", 15, 13);
    followLane("gulls_back", 12, 12);
    view(-49, -622, .47f, "twoMugs");
    stroll(-54, -623, 0);
    inspectMark(HALF_HULL, "mended");
    stroll(-61, -625, 0);
    followLane("gulls_back", 11, 11);
    followLane("salt_stitch", 1, 3);
    view(34, -589, .124f, "causeway");
    followLane("salt_stitch", 4, 4);
    stroll(-5, -581, 0);
    inspectMark(SALT_STITCH, "twoBells");
    followLane("salt_stitch", 4, 0);
    followLane("gulls_back", 10, 8);
    view(42, -598, .492f, "westernRim");
    stroll(-68, -571.5f, 0);
    inspectMark(GULL_BACK, "theSeat");
    assert(g.p.shore == 511 && readCount(&g.p) == 9);
    press(SELECT);
    press(A);
    assert(g.page == MAP && g.regionChart);
    mark("wholeCoast");
    pauseSteps(90);
    press(L);
    assert(g.chartPan == 1);
    mark("theCut");
    press(L);
    assert(g.chartPan < 0);
    mark("theNorth");
    press(R);
    press(R);
    assert(g.chartPan == 2);
    press(UP);
    assert(!g.chartPan && markedPlace(&g.p, g.row) == DAYMARK);
    mark("dayPin");
    press(A);
    assert(g.pin == -1 - DAYMARK);
    Point aim;
    float length;
    assert(guideTurn(&g, &aim, &length) && g.guide.found && length > 150);
    press(SELECT);
    press(A);
    press(A);
    assert(!g.pin);
    inspectMark(GULL_BACK, NULL);
    assert(g.p.xp == 27 && !g.p.flags && !g.p.cutRead && !g.p.placesRead);
    followLane("gulls_back", 8, 6);
    view(45, -579, .443f, "wingsBelow");
    followLane("gulls_back", 5, 0);
    resumeTrip();
    assert(g.p.shore == 511 && g.p.xp == 27);
    printf("PASS Saltwake from a fresh arrival, empty shore reload, nine notes, three charts, both "
           "passes\n");
}

void acrossTheSalt(void) {
    followLane("salt_stitch", 8, 0);
    followLane("gulls_back", 12, 12);
    view(-49, -622, .36f, "aCupOfSalt");
    stroll(-54, -623, 0);
    assert(nearbyPlace(&g) == HALF_HULL);
}
