#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Direct checks exercise both orders, every visitor, the closed door, reload
// and the day boundary. The journey below them uses the controller throughout.
static Game t;
static void start(void) {
    Save p = beenEverywhere();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL | GROWN_UP;
    p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = KIND_BITS;
    p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
    p.peak = PEAK_BITS, p.night = p.loft = p.roost = p.roostRoom = 0;
    p.area = FIELD, p.x = 14.5f, p.z = ROOST_Z, p.yaw = PI / 2;
    p.sunrises = 2, p.tracked = Q_ROOST;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, p);
    assert(valid(&t.p) && roostOpen(&t.p) && !roostBuilt(&t.p));
}
static void backAgain(void) {
    Save before = safeProfile(&t), after;
    assert(valid(&before) && writeSave(0, &before) && load(0, &after) == SLOT_READY);
    assert(after.roost == before.roost && after.roostRoom == before.roostRoom &&
           after.xp == before.xp && after.gold == before.gold && after.area == before.area);
    resume(&t, after);
}
static void legible(const char *s) {
    if (!s || strlen(s) > 157 || strchr(s, '%')) {
        fprintf(stderr, "Dragon House line: %s\n", s ? s : "missing");
        abort();
    }
}
static void doAtHome(int site) {
    assert(roostSiteOpen(&t.p, site));
    const char *line = roostVisit(&t, site);
    if (line)
        legible(line);
    assert(validRoost(&t.p));
}
static void stay(int i) {
    Save *p = &t.p;
    int bed = ROOST_BED + i;
    assert(roostGuest(p) == i && roostTray(p) == EMPTY_PAWS);
    doAtHome(ROOST_BOOK);
    doAtHome(bed);
    assert(!(p->roost & ROOST_READ));
    for (int j = 0; j < 4; j++)
        doAtHome(bed);
    for (int j = 0; j < 4 && roostBed(p, i) != roostFavourite(i); j++)
        doAtHome(bed);
    assert(roostBed(p, i) == roostFavourite(i));
    doAtHome(ROOST_TABLE);
    assert(goal(&t)->site == bed);
    Game pinned = t;
    pinDirection(&pinned, SITE_PIN - ROOST_OUT);
    assert(spotPin(&pinned) == ROOST_OUT && goal(&pinned)->site == ROOST_OUT);
    pinned = t;
    trackQuest(&pinned, Q_BELL);
    assert(goal(&pinned)->site == bed);
    roostVisit(&pinned, bed);
    assert(pinned.p.tracked == Q_BELL && goal(&pinned)->site == ROOST_OUT);
    doAtHome(ROOST_BED + (i + 1) % ROOST_GUESTS);
    assert(roostTray(p) == ROOST_BREAKFAST);
    doAtHome(ROOST_OUT);
    roostMorning(p);
    assert(roostGuest(p) == i && roostTray(p) == ROOST_BREAKFAST);
    backAgain();
    doAtHome(ROOST_DOOR);
    doAtHome(bed);
    assert(p->roost & ROOST_FED);
    doAtHome(ROOST_BOOK);
    doAtHome(bed);
    assert(!(p->roost & ROOST_READ));
    doAtHome(ROOST_BASIN);
    doAtHome(bed);
    doAtHome(ROOST_BOOK);
    backAgain();
    doAtHome(bed);
    assert(roostStays(p) & (1 << i));
    assert(t.household.settling == TUCK_IN_TICKS);
    backAgain();
    assert(!t.household.settling && (p->roost & ROOST_READ));
    // The same guest can leave by the brass bell or by the next sunrise.
    Game sunrise = t;
    enter(&sunrise, HOME, 0, -1.19f);
    interact(&sunrise, BED);
    int next = (i + 1) % ROOST_GUESTS;
    assert(roostGuest(&sunrise.p) == next && valid(&sunrise.p));
    legible(sunrise.msg);
    assert(strstr(sunrise.msg, roostGoodMorning(i)) && strstr(sunrise.msg, roostName(next)));
    assert(sunrise.p.roostRoom == p->roostRoom && roostStays(&sunrise.p) == roostStays(p));
    assert(completed(p, Q_ROOST) && printKnown(p, KEY_PLATE));
    doAtHome(bed);
    for (int s = ROOST_TABLE; s <= ROOST_BOOK; ++s) {
        doAtHome(s);
        assert(goal(&t)->site == s);
    }
    doAtHome(ROOST_GUESTBOOK);
    assert(roostGuest(p) == i);
    doAtHome(ROOST_BOOK);
    roostMorning(p);
    assert(roostGuest(p) == i);
}
// The needle should leave the mill only after Barley hands over the slates.
// Reload before and after the errand, with Nan's jar still missing or in hand.
static void millNeedle(bool fire) {
    start();
    doAtHome(ROOST_DOOR);
    if (fire)
        legible(roostAsk(&t, SCORCH));
    t.p.area = WINDMERE;
    assert(goal(&t)->site == parlorDoor(0));
    enter(&t, MILL_ROOM, 0, -3.0f);
    assert(goal(&t)->site == BARLEY_KEEPER);
    backAgain();
    assert(goal(&t)->site == BARLEY_KEEPER && strstr(mapGoal(&t), "Barley"));
    assert(strstr(hintFor(&t, Q_ROOST), "slates"));
    assert(questStep(&t, Q_LAMP)->site == PARLOR_OUT);
    legible(roostAsk(&t, BARLEY_KEEPER));
    int xp = t.p.xp;
    assert(goal(&t)->site == PARLOR_OUT);
    backAgain();
    assert(goal(&t)->site == PARLOR_OUT && !roostAsk(&t, BARLEY_KEEPER) && t.p.xp == xp);
    assert(roostBuilt(&t.p) == fire);
}
void roostChecks(void) {
    millNeedle(false);
    millNeedle(true);
    start();
    Save *p = &t.p;
    assert(!roostAsk(&t, BARLEY_KEEPER) && !roostAsk(&t, SCORCH));
    assert(!goalOpen(p, GO_ROOST) && !roostSiteOpen(p, ROOST_OUT));
    Save bad = *p;
    bad.area = DRAGON_HOUSE;
    assert(!validRoost(&bad));
    bad = *p;
    bad.flags &= ~DEED;
    assert(!roostOpen(&bad) && completed(&bad, Q_PEAK) && !completed(&bad, Q_BELL));
    assert(laterFirst(&bad, Q_ROOST) == Q_BELL && leadFirst(&bad, Q_ROOST) == Q_BELL);
    bad = *p;
    bad.peak = 0;
    assert(!roostOpen(&bad) && !roostSiteOpen(&bad, ROOST_DOOR));
    bad.loft = FURL_ASKED | FURL_FOUND | FURL_HOME | REEDS_SING | FURL_TOLD;
    assert(completed(&bad, Q_CROSS) && !completed(&bad, Q_PEAK));
    assert(laterFirst(&bad, Q_ROOST) == Q_PEAK && leadFirst(&bad, Q_ROOST) == Q_PEAK);
    bad.roost = ROOST_POSTS;
    assert(!validRoost(&bad));
    for (int first = 0; first < 2; first++) {
        start();
        const int xp = p->xp, gold = p->gold;
        doAtHome(ROOST_DOOR);
        assert(p->roost == ROOST_POSTS && !roostBlock(p, p->x, p->z, .49f));
        assert(roostBlock(p, ROOST_X, ROOST_Z, .32f));
        for (int j = 0; j < 50; ++j)
            moveTraveler(&t, .05f, 0);
        assert(!roostBlock(p, p->x, p->z, .32f));
        legible(roostAsk(&t, first ? BARLEY_KEEPER : SCORCH));
        backAgain();
        if (first) {
            assert(roostChapter(p)->task.site == SCORCH);
            p->sunrises |= 1;
            assert(roostChapter(p)->task.site == KIND_SIT + KIND_NAN);
        }
        legible(roostAsk(&t, first ? KIND_SIT + KIND_NAN : BARLEY_KEEPER));
        assert(!roostAsk(&t, BARLEY_KEEPER) && !roostAsk(&t, SCORCH));
        assert(roostBuilt(p) && goalOpen(p, GO_ROOST) && printKnown(p, SLATE_PLATE));
        bad = *p;
        bad.roost |= 6 * ROOST_VISITOR;
        assert(!validRoost(&bad));
        bad.roost = ROOST_BUILT | ROOST_READ;
        assert(!validRoost(&bad));
        bad = *p;
        bad.roostRoom |= ROOST_ROOM_MASK + 1u;
        assert(!validRoost(&bad));
        doAtHome(ROOST_DOOR);
        for (int j = 0; j < 16; j++) {
            doAtHome(ROOST_SEAT);
            doAtHome(ROOST_LAMP);
            Point pt = roostSeat(p);
            assert(occupied(&t, DRAGON_HOUSE, pt.x, pt.z, .32f));
            assert(!occupied(&t, DRAGON_HOUSE, 0, -6.4f, .32f));
        }
        assert(!p->roostRoom);
        for (int i = 0; i < ROOST_GUESTS; i++) {
            if (i)
                doAtHome(ROOST_GUESTBOOK);
            stay(i);
        }
        assert(p->gold == gold && p->xp == xp + 215 && roostStays(p) == ROOST_STAYS);
        doAtHome(ROOST_OUT);
        roostMorning(p);
        assert(roostGuest(p) == 0 && !(p->roost & ROOST_DAILY));
        backAgain();
        assert(roostStays(p) == ROOST_STAYS && p->xp == xp + 215);
    }
    puts("PASS both building orders, two addresses for Nan, 16 placements, six stays, time away, two prints, one reward");
}

static void visit(int site, const char *frame) {
    strollTo(site);
    if (nearest(&g) != site)
        look(sites[site].x, sites[site].z, .06f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest %d at %.2f %.2f\n", sites[site].name, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == site);
    press(A);
    pauseSteps(42);
    if (frame)
        mark(frame);
    if (g.page == TALK)
        press(B);
}
static void bedTime(int n, const char *last) {
    int bed = ROOST_BED + n;
    assert(g.p.area == DRAGON_HOUSE && roostGuest(&g.p) == n);
    for (int j = 0; j < 4 && roostBed(&g.p, n) != roostFavourite(n); j++)
        visit(bed, NULL);
    visit(ROOST_TABLE, n ? NULL : "parcelPost");
    if (!n) {
        assert(roostTray(&g.p) == ROOST_BREAKFAST);
        resumeTrip();
        assert(g.p.area == DRAGON_HOUSE && roostTray(&g.p) == ROOST_BREAKFAST);
        assert(g.pin || goal(&g)->site == bed);
        visit(ROOST_OUT, "roomToLand");
        assert(g.p.area == FIELD && nearest(&g) == ROOST_DOOR);
        press(A);
        assert(g.p.area == DRAGON_HOUSE && roostTray(&g.p) == ROOST_BREAKFAST);
    }
    visit(bed, n ? NULL : "addressedToHim");
    visit(ROOST_BASIN, NULL);
    visit(bed, n ? NULL : "theLittleBell");
    visit(ROOST_BOOK, NULL);
    visit(bed, last);
    assert(roostStays(&g.p) & 1 << n);
}
void roostWalk(void) {
    assert(roostOpen(&g.p) && !g.p.roost);
    oldRoadHome();
    ringFor(MAP_VALE);
    resumeTrip(); // A real title stop for shorter retests of the new house.
    travelTo(ROOST_DOOR);
    look(ROOST_X, ROOST_Z, .13f);
    pauseSteps(50);
    mark("markedInChalk");
    visit(ROOST_DOOR, "holdThePost");
    assert(g.p.roost == ROOST_POSTS);
    resumeTrip();
    const int door = parlorDoor(0), mill = farStopOf(sites[door].area);
    if (!beenTo(&g.p, mill))
        travelTo(bellSite(mill));
    ringFor(mill);
    strollTo(door);
    press(A);
    if (g.page == TALK)
        press(B), press(A);
    assert(g.p.area == MILL_ROOM);
    assert(questStep(&g, Q_ROOST)->site == BARLEY_KEEPER);
    visit(BARLEY_KEEPER, "blueSlates");
    assert(questStep(&g, Q_ROOST)->site == PARLOR_OUT);
    assert(g.p.roost & ROOST_SLATES);
    visit(PARLOR_OUT, NULL);
    if (kindPlace(&g.p, KIND_NAN) == WARM_ROCK) {
        ringFor(MAP_VALE);
        upHopHill();
        travelTo(OFFICE_DOOR);
        press(A);
        visit(ROAD_DOOR, NULL);
        travelTo(WARM_RIDE);
        press(A);
        travelTo(SCORCH);
        visit(SCORCH, "firstMorning");
        oldRoadHome();
    } else {
        ringFor(MAP_BLACKROOT);
        travelTo(KIND_SIT + KIND_NAN);
        visit(KIND_SIT + KIND_NAN, "firstMorning");
    }
    assert(roostBuilt(&g.p));
    ringFor(MAP_VALE);
    travelTo(ROOST_DOOR);
    look(ROOST_X, ROOST_Z, .12f);
    pauseSteps(65);
    mark("aHighDoor");
    visit(ROOST_DOOR, "sixBeds");
    // Read the map from the doorstep before putting down a tray.
    press(SELECT);
    press(A);
    assert(g.page == MAP && g.p.area == DRAGON_HOUSE && !g.row);
    mark("sixBedMap");
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.area == DRAGON_HOUSE);
    bedTime(0, "noDeliveries");
    resumeTrip();
    visit(ROOST_LAMP, "aLightOutside");
    visit(ROOST_SEAT, NULL);
    visit(ROOST_SEAT, NULL);
    visit(ROOST_GUESTBOOK, "anotherKey");
    bedTime(1, "theSchoolBell");
    visit(ROOST_LAUNCH, "flyingWithNan");
    assert(g.page == WING_PAGE && g.winds.pick == KIND_NAN);
    press(A);
    assert(g.page == ROUND_PAGE);
    for (int j = 0; j < WIND_GOALS && g.winds.goal != GO_ROOST; j++)
        press(RIGHT);
    assert(g.winds.goal == GO_ROOST);
    press(UP);
    pauseSteps(95);
    mark("sixLittleLights");
    for (int j = 0; j < 1500 && g.page == ROUND_PAGE; j++)
        pauseSteps(1);
    assert(g.page == PLAY && g.p.area == FIELD);
    pauseSteps(48);
    mark("homeWithNan");
    assert(!roostBlock(&g.p, g.p.x, g.p.z, .49f));
    assert(valid(&g.p) && completed(&g.p, Q_ROOST) && (roostStays(&g.p) & 3) == 3);
    visit(COTTAGE, NULL);
    assert(g.p.area == HOME);
    visit(BED, "keysInTheMorning");
    assert(roostGuest(&g.p) == KIND_BLUEBELL && strstr(g.msg,"Nan left") && strstr(g.msg,"Bluebell"));
    visit(LEAVE, NULL);
    assert(g.p.area == FIELD);
    resumeTrip();
    puts("PASS A Roost at Home, both errands, a tray on reload, two visitors and six landing lights");
}
