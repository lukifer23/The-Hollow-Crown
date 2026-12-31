#include "everywhere.h"
#include "charge.h"
#include "conversations.h"
#include "pilot.h"
#include "dragonroads.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Can everything be found? The world map, the notices that aren't chapters,
// the work from the newest places, and the pretty things on Vico's stall.

Save beenEverywhere(void) {
    return everywhere;
}

// Beside the door, wherever there's floor to stand on, and then through it.
static bool throughDoor(int site) {
    const Site *s = sites + site;
    for (int r = 0; r < 6; r++)
        for (int k = 0; k < 32; k++) {
            float d = .7f + .3f * r, x = s->x + d * sinf(k * PI / 16), z = s->z + d * cosf(k * PI / 16);
            if (solid(s->area, x, z, .32f))
                continue;
            g.p.x = x, g.p.z = z, g.p.yaw = atan2f(s->x - x, s->z - z);
            if (nearest(&g) != site)
                continue;
            cmd((Cmd){.hit = A});
            if (site == DIVER_JETTY) {
                assert(g.page==GREEN_PAGE && g.green.mode==HOOD_PAGE);
                cmd((Cmd){.hit=X});
            }
            for (int n = 0; n < 200 && (g.page != PLAY || g.p.area == s->area); n++)
                cmd((Cmd){.hit = n % 20 == 19 && g.page != PLAY ? A : 0});
            return g.p.area != s->area;
        }
    return false;
}
static void scalesOpen(Save *p, int area) {
    Game guest={.p=*p};
    introduce(&guest,BESS);
    *p=guest.p;
    p->lamps=LAMPS_KEPT;
    p->thirdCup=CASE_BEGUN|(CASE_NOTE*CASE_NOTES)|CUP_PAIRS|FOUND_HOIST;
    if (area==WEIGH_HOUSE)
        p->thirdCup|=WEIGHED_IN;
    assert(validCup(p));
}
// The tender needs both lamps. On the far side of a crossing the
// traveler has already started the story that opened it.
static void ferryVisit(Save *p) {
    p->tallrain = SAILED_EAST | FERRY_SHEET | TALL_CHART | THREE_MUFFLES | NEW_CHANNEL | FERRY_HOME;
    assert(validRain(p));
}
static void gardenVisit(Save *p) {
    ferryVisit(p);
    p->sundrift = FOUND_SANDS | MET_TAVI | TWIN_SHADE | UNDER_SAND |
                  LATCH_FOUR | SPARE_TOOTH | LAMP_GARDEN;
    assert(validSands(p));
}
static void sailingVisit(Save *p, int area) {
    Game guest = {.p = *p};
    introduce(&guest, BESS);
    *p = guest.p;
    p->lamps = LAMPS_KEPT;
    if (aboardShip(area) || area == TALLRAIN || area == TRESTLE || area == FARSTEP || area == SUNDRIFT || area == UNDERGLASS) {
        p->passage = CASE_BEGUN | RIGGED | FED_CREW | ADRIFT | GUESSED_WEIGHT | NEEDLE_TEST |
                     TRUE_NORTH | ROUND_SPIT | FIRST_VOYAGE | IRON_DRAW | KEPT_COURSE | 63u * CASE_NOTE;
        if (area == FARSTEP) {
            gardenVisit(p);
            p->quay = CASE_BEGUN | 63u*CASE_NOTE | QUAY_LINKS | HOUSE_THEORY | RED_THREAD | NAMES_DRY | NAME_PROW;
            p->farstep = FOUND_FARSTEP;
            assert(validQuay(p) && validFarstep(p));
        }
        if (area == TRESTLE) {
            gardenVisit(p);
            p->quay = CASE_BEGUN;
            assert(validQuay(p));
        }
        if (area == TALLRAIN)
            p->tallrain = SAILED_EAST;
        if (area == SUNDRIFT || area == UNDERGLASS) {
            ferryVisit(p);
            p->sundrift = FOUND_SANDS|MET_TAVI|TWIN_SHADE|UNDER_SAND;
        }
    }
    assert(validVoyage(p));
}
// Each real door is opened once, and where it led is remembered.
static void supperVisitFixture(Save *p, int area) {
    sailingVisit(p, FARSTEP);
    p->farstep |= FORK_READY | STRAPS_CUT | HORN_TRAIL;
    p->calls |= 1u << TANGLE;
    p->sleeve = HELD_THE_END | HOME_SLEEVE | TIDE_SLEEVE | SHIP_SLEEVE |
                NETTLE_SAILED | SAILED_TOGETHER;
    if (area == PEAR_YARD)
        p->pearYard = PEAR_GATE;
    assert(validSleeve(p) && validSupper(p));
}

// A label gives the destination, even when a lift is closed. Walk it
// with both jaws balanced and the little lift freed. The shut arch,
// missed breath and locked shortcut have their own tests in bellows.c.
static void greyMapVisit(Save *p) {
    p->ashbank = BREAD_DELIVERED;
    p->bellows = GREY_ARRIVAL | MET_PELLEN | OPENED_PACK | HELD_PACK | SEEN_BELLOWS |
                 MET_NERIS | SEEN_UPPER | 3*LEFT_MASS | RIGHT_MASS | BOTH_HEARTS |
                 SAW_RETURN | SHORT_LIFT;
    assert(validAshbank(p) && validBellows(p));
}

// The service stair is a shortcut. Check the locked version and
// the unassisted long route separately in abbey.c.
static void hearingVisit(Save *p) {
    p->ember |= ENTERED_EMBER;
    p->ashbank = BREAD_DELIVERED;
    p->bellows = GREY_DELIVERED;
    p->debt = CASE_BEGUN | ENTERED_NAVE | UP_TO_PRISM | AT_THE_WELL |
              (3 * ROSE_STEP) | ROSE_UNLATCHED | PRISM_STEP;
    assert(validAshbank(p) && validBellows(p) && validDebt(p));
}
static void furnaceMapVisit(Save *p) {
    hearingVisit(p);
    p->debt = HEARING_SETTLED;
    p->furnace = DAWN_JAWS | SAW_STORE | SAW_BEDS;
    p->audience = INTO_RELAY | SEEN_WALK;
    assert(validDebt(p) && validFurnace(p) && validAudience(p));
}
int leadsTo(int site) {
    static short known[SITES];
    if (!known[site]) {
        Save p = everywhere;
        p.area = sites[site].area;
        if (p.area==NURSERY)
            p.school=ENTERED_GLASS;
        if (p.area==DROWNED_STAGE || site==DIVER_JETTY)
            p.curtain=TOOK_HOOD|REED_SPOOL|LIFELINE|SAW_STAGE;
        if (p.area==WEIGH_HOUSE || site==SALT_HATCH)
            scalesOpen(&p,p.area);
        if (site == SALT_TENDER || aboardShip(p.area) || p.area == TALLRAIN || p.area == TRESTLE || p.area == FARSTEP || p.area == SUNDRIFT || p.area == UNDERGLASS)
            sailingVisit(&p, p.area);
        if (p.area == DRILL_YARD)
            p.trials = YARD_ENTERED;
        if (p.area == WEST_ROOM)
            p.minuteCase = CASE_BEGUN;
        p.x = sites[site].x, p.z = sites[site].z;
        p.riding = 0;
        if (p.area == ASHBANK || p.area == CINDER_CUT)
            p.ashbank = FOUND_ASHBANK | (p.area == CINDER_CUT ? FOUND_CUT : 0);
        if (site == HIGH_MILE || greyWalk(p.area))
            greyMapVisit(&p);
        if (site == KILN_GATE || inAbbey(p.area))
            hearingVisit(&p);
        if (site == IRON_STAIR || site == WASH_LINE || inFurnace(p.area) || inAudience(p.area))
            furnaceMapVisit(&p);
        // Walk each palace connection after its latch has been released.
        if (site == WEST_FLUE || site == BRASS_CRADLE || inPalace(p.area))
            upTheTower(&p);
        if (site == PEAR_DOOR || site == PEAR_OUT)
            supperVisitFixture(&p, p.area);
        if (site == TURN_WAYSIDE || site == TURN_RIVERSIDE || p.area == HARES_TURN)
            postVisitFixture(&p, site == TURN_RIVERSIDE, true);
        if (site == DROVE_SIGN || p.area == TOOTH_GAP)
            p.drove = DROVE_HEARD; // The first A reads the sign. Whistle walks both presses.
        if (site == STEP_HORN) {
            gardenVisit(&p);
            p.quay = CASE_BEGUN | 63u*CASE_NOTE | QUAY_LINKS | HOUSE_THEORY | RED_THREAD | NAMES_DRY | NAME_PROW;
            assert(validQuay(&p));
        }
        if (site == TOWN_FLAG)
            gardenVisit(&p);
        if (site == SAND_CHART)
            ferryVisit(&p);
        if (site == AWNING_STAIR || site == LAMP_STAIR) {
            // The map names the other end even before water lowers the stair.
            assert(validSands(&p) && !(p.sundrift & LATCH_ONE));
            resume(&g, p);
            assert(!throughDoor(site) && g.p.area == p.area && !(g.p.sundrift & LATCH_ONE));
            p.sundrift |= LATCH_ONE;
            assert(validSands(&p));
        }
        known[site] = -1;
        for (int tide = 0; tide < 2 && known[site] < 0; tide++) { // The coast has two ways of being
            p.coast ^= SEA_OUT;
            resume(&g, p);
            if (site == WIND_BOARD) { // It's a bit further than a door. Somebody flies you
                g.p.area = p.area, g.p.x = p.x, g.p.z = p.z, g.page = PLAY;
                interact(&g, site);
                step(&g, (Cmd){.hit = A});
                while (g.page == ROUND_PAGE && g.winds.goal != GO_CUPBOARD)
                    step(&g, (Cmd){.hit = RIGHT});
                for (int n = 0; n < 60 * 60 && g.page == ROUND_PAGE; n++)
                    step(&g, (Cmd){.hit = n ? 0 : UP});
                if (g.page == PLAY && g.p.area != p.area)
                    known[site] = g.p.area + 1;
            } else if (throughDoor(site))
                known[site] = g.p.area + 1;
        }
    }
    return known[site] - 1;
}
// Every place to every other place, one door at a time, by the needle alone.
static void needleWalks(void) {
    int trips = 0, longest = 0;
    for (int from = 0; from < FAR_STOPS; from++)
        for (int to = 0; to < FAR_STOPS; to++) {
            int at = farStops[from].area, goal = farStops[to].area, doors = 0;
            if (from == to)
                continue;
            while (at != goal) {
                const Task *t = areaWay(at, goal);
                if (!t || t->site < 0 || sites[t->site].area != at || ++doors > 24) {
                    fprintf(stderr, "Lost from %s to %s in %s (site %d)\n", places[farStops[from].area].name, places[goal].name, places[at].name, t ? t->site : -9);
                    abort();
                }
                int next = potToward(t->site, goal) >= 0 ? potToward(t->site, goal) : leadsTo(t->site);
                if (next < 0 || next == at) {
                    fprintf(stderr, "No door at site %d, %s, on the way to %s\n", t->site, places[at].name, places[goal].name);
                    abort();
                }
                at = next;
            }
            trips++;
            if (doors > longest)
                longest = doors;
        }
    printf("PASS %d trips by needle, %d doors at most\n", trips, longest);
}
// World and closer views are bookmarks. Even the map of the current
// town can be opened from a different sheet, row, or unfinished flag.
static void returnToPaper(void) {
    resume(&g, everywhere);
    followSpot(&g, BETTANY);
    int pin = g.pin, story = g.p.tracked;
    g.page = MAP;
    g.row = 0;
    press(X);
    press(R);
    assert(g.regionChart && g.chartPan);
    int sheet = g.chartPan;
    for (int view = 0; view < 3; view++) {
        if (view == 1) {
            press(Y);
            press(DOWN);
            assert(g.peopleChart && g.row > 0);
        } else if (view == 2) {
            press(B);
            press(SHOT);
            assert(g.desk.mode == MOVE_CURSOR);
        }
        int mode = g.desk.mode, row = g.row;
        Point cursor = g.desk.cursor;
        press(START);
        assert(g.page == FAR_MAP && g.far.at == MAP_CITY);
        press(X);
        assert(g.page == MAP && g.far.look == KINGS_REST + 1);
        press(DOWN);
        press(L);
        press(R);
        press(B);
        assert(g.page == FAR_MAP);
        press(B);
        assert(g.page == MAP && !g.far.look && g.row == row && g.p.area == FIELD);
        assert(g.regionChart && g.peopleChart == (view == 1) && (view || g.chartPan == sheet));
        assert(g.desk.mode == mode && g.desk.cursor.x == cursor.x && g.desk.cursor.z == cursor.z);
        assert(g.pin == pin && g.p.tracked == story);
    }
    press(START);
    press(A);
    assert(g.page == PLAY && g.pin == pin && spotPin(&g) == BETTANY && !g.desk.mode);
    // Confirming the same town in a preview must also keep the actual person.
    press(START);
    press(L);
    press(X);
    press(A);
    assert(g.page == PLAY && g.pin == pin && g.p.tracked == story);
    resume(&g, everywhere);
    ringWaybell(&g, WAYBELL);
    press(A);
    assert(g.page == FAR_MAP && g.notice && strstr(g.msg, "already"));
    press(R);
    assert(g.far.at == MAP_WINDMERE && !g.notice);
    press(L);
    press(A);
    press(RIGHT);
    assert(g.far.at != MAP_VALE && !g.notice);
    press(B);
    assert(g.page == PLAY && !g.notice);
    assert(!g.far.ring);
    // The frogs also live at the falls. Keep the request through a real
    // journey even though its nearest bank changes on arrival.
    pinDirection(&g, WILD_PIN - PUDDLE_FROG);
    assert(pinnedStop(&g) == MAP_VALE);
    ringWaybell(&g, WAYBELL);
    press(R);
    press(R);
    assert(g.far.at == MAP_BELLWATER);
    press(A);
    assert(g.page == PLAY && g.p.area == BELLWATER && wildPin(&g) == PUDDLE_FROG);
    assert(pinnedStop(&g) == MAP_BELLWATER && wildTask(&g)->site == NEIGHBOR_TARGET);
    openFarMap(&g);
    assert(g.far.at == MAP_BELLWATER);
    press(A);
    assert(g.page == PLAY && wildPin(&g) == PUDDLE_FROG && valid(&g.p));
    puts("PASS preview and back to region, people and flags, precise pins and bell notices");
}

void worldMapChecks(void) {
    Save fresh = {.hp = 100, .z = -27, .tea = 2};
    assert(valid(&everywhere));
    returnToPaper();
    // A first morning: home, and the two roads out of it. Nothing is given away.
    for (int i = 0; i < FAR_STOPS; i++)
        assert(farState(&fresh, i) == (i == MAP_VALE ? PLACE_BEEN : i == MAP_WINDMERE || i == MAP_BELLWATER ? PLACE_NEW : PLACE_HIDDEN));
    for (int i = 0; i < FAR_STOPS; i++) {
        const FarStop *s = farStops + i;
        assert(s->danger == signedDanger(s->area) && s->x > 30 && s->x < 610 && s->y > 60 && s->y < 325);
        assert(s->words && *s->words && (i == MAP_VALE || *s->news) && farStopOf(s->area) == i);
        assert((s->from < 0) == (i == MAP_VALE) && farState(&everywhere, i) != PLACE_HIDDEN);
        for (int j = 0; j < i; j++) // Nothing on top of anything else
            assert(abs(s->x - farStops[j].x) > 28 || abs(s->y - farStops[j].y) > 28);
    }
    // Five places had a page of their own that nobody could open. You got the village's
    static const int lost[] = {OSIER_TOWN, SNOW_FAIR, HOP_HILL, OLD_ROAD, WARM_ROCK, AIRING, REED_LOFT, DRAGON_HOUSE, WEST_ROOM, DRILL_YARD, WEIGH_HOUSE, DROWNED_STAGE, NURSERY, GULLY, GLASS_COAST, KINGS_REST, HIGH_TIDE, BACK_YARD, SHED_ROOM, SHIP_DECK, GALLEY, TALLRAIN, SUNDRIFT, UNDERGLASS};
    for (int i = 0; i < COUNT(lost); i++)
        assert(ownMap(lost[i]));
    assert(!ownMap(FIELD) && !ownMap(HOME) && !ownMap(INN) && !ownMap(WINDMERE) && !ownMap(SPINE) && !ownMap(TRAINING));
    assert(farStopOf(NURSERY)==MAP_OSIER);
    assert(farStopOf(DROWNED_STAGE)==MAP_OSIER);
    assert(farStopOf(SHIP_DECK) == MAP_VALE && farStopOf(GALLEY) == MAP_VALE);
    assert(farStopOf(TALLRAIN) == MAP_VALE);
    assert(farStopOf(FARSTEP) == MAP_VALE);
    assert(farStopOf(TRESTLE) == MAP_VALE);
    assert(farStopOf(SUNDRIFT) == MAP_VALE && farStopOf(UNDERGLASS) == MAP_VALE);
    assert(farStopOf(WEIGH_HOUSE)==MAP_VALE);
    assert(farStopOf(DRILL_YARD) == MAP_OWLHOLD);
    assert(farStopOf(WEST_ROOM) == MAP_CITY);
    assert(farStopOf(TOOTH_GAP) == MAP_VALE);
    assert(leadsTo(DROVE_SIGN) == TOOTH_GAP && leadsTo(DROVE_OUT) == FIELD);
    // Every room belongs somewhere.
    for (int a = OWLHOLD; a < AREAS; a++)
        assert((farStopOf(a) == MAP_VALE) == (houseOf(a) >= 0 || ownRoom(a) || a == SNOW_FAIR || a == SHED_ROOM || a == HOP_HILL || a == SORTING_ROOM || a == OLD_ROAD || a == WARM_ROCK || a == AIRING || a == REED_LOFT || a == DRAGON_HOUSE || a == WEIGH_HOUSE || a == SHIP_DECK || a == GALLEY || a == TALLRAIN || a == SUNDRIFT || a == UNDERGLASS || a == TRESTLE || a == FARSTEP || a == PEAR_YARD || a == TOOTH_GAP || a == TOLL_CUT || a == HARES_TURN || (callOf(a) >= 0 && callTown(callOf(a)) == FIELD)));
    needleWalks();

    // Open it from the pause menu, choose King's Rest, and follow.
    resume(&g, everywhere);
    assert(valid(&g.p));
    press(START);
    assert(g.page == PAUSE);
    press(L);
    assert(g.page == FAR_MAP && g.far.at == MAP_VALE);
    // Already there, so it offers the bell. Not today.
    assert(g.page == FAR_MAP && !g.pin);
    // The d-pad can reach every place that's showing.
    bool found[FAR_STOPS] = {[MAP_VALE] = true};
    for (int again = 1; again;) {
        again = 0;
        for (int i = 0; i < FAR_STOPS; i++)
            for (int k = 0; found[i] && k < 4; k++) {
                g.far.at = i;
                press((unsigned[]){UP, DOWN, LEFT, RIGHT}[k]);
                assert(farState(&g.p, g.far.at) != PLACE_HIDDEN);
                if (!found[g.far.at]) {
                    found[g.far.at] = true;
                    again = 1;
                }
            }
    }
    for (int i = 0; i < FAR_STOPS; i++)
        if (farState(&g.p, i) != PLACE_HIDDEN && !found[i]) {
            fprintf(stderr, "Nobody can point at %s\n", places[farStops[i].area].name);
            abort();
        }
    g.far.at = MAP_CITY;
    press(A);
    assert(g.page == PLAY && areaPin(&g) == KINGS_REST && guidedTravel(&g));
    // It's still there after a save and a night's sleep.
    Save kept = safeProfile(&g), back;
    assert(kept.followArea == KINGS_REST + 1 && valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY);
    resume(&g, back);
    assert(areaPin(&g) == KINGS_REST && !g.p.followArea);
    int doors = 0;
    while (g.p.area != KINGS_REST && doors < 16) {
        int site = goal(&g)->site, was = g.p.area;
        assert(site >= 0 && sites[site].area == was);
        if (site == BEACH_SHELL) {
            unsigned tide = g.p.coast & SEA_OUT;
            assert(!throughDoor(site) && (g.p.coast & SEA_OUT) != tide);
            continue;
        }
        if (!throughDoor(site)) {
            fprintf(stderr, "Stuck at site %d in %s, page %d: %s\n", site, places[was].name, g.page, g.msg);
            abort();
        }
        doors++;
    }
    cmd((Cmd){0});
    assert(g.p.area == KINGS_REST && !g.pin);
    printf("PASS world map, every place in reach of the d-pad, and %d real doors to King's Rest\n", doors);
}

static void openBoard(void) {
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    if (g.bookTab != QUESTS)
        g.bookTab = QUESTS;
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
}
// The marker at a red sign must survive the doorway. A path to the
// right room can still send the traveler straight back out again.
static void insideNotice(Save p, int k) {
    static const int foe[] = {[SIDE_CELLAR] = COPPER_FOE, [SIDE_BRIAR] = OLD_HEDGE_FOE,
                              [SIDE_KING] = KING_FOE, [SIDE_CRYPT] = UNDERTOW,
                              [SIDE_WORKINGS] = COLOSSUS_FOE, [SIDE_UNLIT] = BIG_DIM_FOE,
                              [SIDE_LOOKING] = LOOKING_FOE, [SIDE_ARMORY] = EMPTY_FOE,
                              [SIDE_WINTER] = WINTER_FOE};
    if ((k < SIDE_CELLAR || k > SIDE_WINTER) && k != SIDE_GULLY)
        return;
    if (k == SIDE_BRIAR)
        p.briar = READ_RED_SIGN | ENTERED_BRIAR;
    if (k == SIDE_CRYPT)
        p.crypt = READ_WARNING | ENTERED_CRYPT;
    if (k == SIDE_HUNTS)
        p.wild = READ_HUNTS | ENTERED_WILD;
    if (k == SIDE_KING)
        p.court = ENTERED_COURT;
    if (k == SIDE_GULLY)
        p.gully = READ_GULLY | ENTERED_GULLY;
    p.area = sideArea(&p, k);
    static const int door[] = {[SIDE_CELLAR] = CELLAR_STAIRS, [SIDE_BRIAR] = BRIAR_OUT, [SIDE_HUNTS] = WILD_OUT,
                               [SIDE_KING] = COURT_OUT, [SIDE_CRYPT] = CRYPT_OUT, [SIDE_WORKINGS] = WORKINGS_OUT,
                               [SIDE_UNLIT] = UNLIT_OUT, [SIDE_LOOKING] = LOOK_OUT, [SIDE_ARMORY] = ARMORY_OUT,
                               [SIDE_WINTER] = WINTER_OUT, [SIDE_GULLY] = GULLY_OUT};
    int stairs = door[k];
    const Task *out = areaWay(p.area, FIELD);
    if (!out || out->site != stairs)
        fprintf(stderr, "From %s, exit wanted %d, instead got %d\n", places[p.area].name, stairs, out ? out->site : -1);
    assert(out && out->site == stairs);
    p.x = sites[stairs].x, p.z = sites[stairs].z + 1;
    if (!valid(&p))
        fprintf(stderr, "Check arrival in %s at %d\n", places[p.area].name, stairs);
    assert(valid(&p) && sites[stairs].area == p.area);
    static Game t;
    resume(&t, p);
    followSide(&t, k, false);
    for (int pass = 0; pass < 2; pass++) {
        reachArea(&t);
        const Task *task = goal(&t);
        if (!t.pin || task->site == stairs)
            fprintf(stderr, "At %s the %s notice says %s\n", places[p.area].name, sideNotice(k)->title, task->goal);
        assert(areaPin(&t) == p.area && task->site != stairs && t.p.tracked == p.tracked);
        Point pt;
        assert(destination(&t, &pt) && siteStands(&t, stairs));
        if (k == SIDE_HUNTS)
            assert(task->site >= WILD_SIGN && task->site <= WILD_SIGN_END && siteStands(&t, task->site));
        else if (k == SIDE_GULLY)
            assert(task->site == POCKET && siteStands(&t, POCKET));
        else {
            int n = foe[k];
            assert(hostile(&t, n));
            assert(dist(pt.x - t.enemy[n].x, pt.z - t.enemy[n].z) < .01f);
            t.enemy[n].x += .7f;
            assert(destination(&t, &pt) && fabsf(pt.x - t.enemy[n].x) < .01f);
        }
        if (!pass) {
            Save saved = safeProfile(&t), back;
            assert(valid(&saved) && writeSave(0, &saved) && load(0, &back) == SLOT_READY);
            assert(back.followArea == p.area + 1);
            resume(&t, back);
        }
    }
    pinDirection(&t, 0);
    assert(!t.pin && !safeProfile(&t).followArea && t.p.tracked == p.tracked);
}
// The same door that was marked from town must lead to a real host.
// Do not lose the errand on the half-step between the prompt and pressing A.
void visitNotice(Save p, int side, int call) {
    static const int hosts[FIRST_LAKE] = {
        NETTLE, BRIM, WINKLE, EBB, MADDER, HARK, TWILL,
        POP, PURL, SUDS, NIBBLE, LULL, MUMBLE, DAB, RATCHET, FUDGE,
        BARLEY_KEEPER, TUMBLE, CRUMB_BAKER, FRET, GALOSH, VELLUM, BOSUN_PLUM, TITTER};
    int host = hosts[call], door = callDoor(call);
    Save traveler = everywhere;
    if (side == SIDE_CALLS)
        traveler.calls = p.calls;
    else if (side == SIDE_VISITS)
        traveler.visits = p.visits;
    else
        traveler.parlors = p.parlors, traveler.windows = p.windows;
    p = traveler;
    p.area = callTown(call);
    p.x = sites[door].x;
    p.z = sites[door].z;
    if (!valid(&p))
        fprintf(stderr, "Check the visitor at %s in %s\n", sites[door].name, places[p.area].name);
    assert(valid(&p));
    static Game t;
    resume(&t, p);
    assert(sideOpen(&t.p, side));
    followSide(&t, side, false);
    assert(goal(&t)->site == door && t.p.tracked == p.tracked);
    Save saved = safeProfile(&t), back;
    assert(saved.followArea == callArea(call) + 1 && saved.followNotice == (unsigned)side + 1);
    assert(valid(&saved) && writeSave(0, &saved) && load(0, &back) == SLOT_READY);
    resume(&t, back);
    assert(!t.save && t.page == PLAY && spotPin(&t) == host && goal(&t)->site == door);
    t.target = door;
    reachSpot(&t);
    assert(goal(&t)->site == door);
    interact(&t, door);
    if (call >= FIRST_PARLOR && t.p.area == p.area) {
        assert(t.page == TALK && t.knocked == door && goal(&t)->site == door);
        t.page = PLAY; // Some of these doors have a story before the second knock
        interact(&t, door);
    }
    assert(t.p.area == callArea(call));
    assert(visitHost(call) == host && !occupied(&t, t.p.area, t.p.x, t.p.z, .32f));
    int first = nearest(&t);
    if (first >= 0 && first != host)
        fprintf(stderr, "First button at %s is %s, expected %s\n", places[t.p.area].name, sites[first].name, sites[host].name);
    assert(first < 0 || first == host);
    reachArea(&t);
    reachSpot(&t);
    if (goal(&t)->site != host)
        fprintf(stderr, "Inside %s, %s sent me to %s instead of %s\n", places[t.p.area].name,
                sideNotice(side)->title, goal(&t)->goal, sites[host].name);
    assert(spotPin(&t) == host && goal(&t)->site == host && siteStands(&t, host));
    assert(siteStands(&t, callOut(call)) && t.p.tracked == p.tracked);
    saved = safeProfile(&t);
    assert(saved.followArea == t.p.area + 1 && saved.followNotice == (unsigned)side + 1);
    assert(valid(&saved) && writeSave(0, &saved) && load(0, &back) == SLOT_READY);
    resume(&t, back);
    assert(!t.save && t.p.area == callArea(call) && t.p.tracked == p.tracked);
    assert(spotPin(&t) == host && goal(&t)->site == host);
    Point at;
    assert(destination(&t, &at));
    t.target = host;
    reachSpot(&t);
    assert(!t.pin && goal(&t)->site == host && destination(&t, &at));
    assert(safeProfile(&t).followNotice == (unsigned)side + 1);
    pinDirection(&t, 0);
    assert(!t.arrived && !safeProfile(&t).followNotice && !safeProfile(&t).followArea);
}
// These families used to be tested only after completing every earlier
// invitation in table order. Try each front door first instead.
static void neighborsFirst(void) {
    Save visitor = everywhere;
    visitor.calls = visitor.visits = visitor.parlors = 0;
    visitor.windows = 15;
    for (int i = 0; i < FIRST_LAKE; ++i) {
        int side = i < FIRST_VISIT ? SIDE_CALLS : i < FIRST_PARLOR ? SIDE_VISITS : SIDE_PARLORS;
        const Site *door = &sites[callDoor(i)];
        Save here = visitor;
        here.area = door->area;
        here.x = door->x;
        here.z = door->z;
        int room = sideArea(&here, side);
        if (room != callArea(i))
            fprintf(stderr, "First visit beside %s in %s points to %s instead of %s\n",
                    door->name, places[here.area].name, places[room].name, places[callArea(i)].name);
        assert(room == callArea(i));
        int host = sideSite(&here, side);
        const char *words = noticeAction(&here, side);
        const char *split = strstr(sites[host].name, "  /");
        assert(split && split > sites[host].name);
        size_t len = split - sites[host].name;
        const char *town = door->area == FIELD ? "Saltwake" : door->area == BELLWATER ? "Bellwater" : places[door->area].name;
        assert(len < 24);
        char name[24];
        memcpy(name, sites[host].name, len);
        name[len] = 0;
        assert(strstr(words, name) && !strncmp(words, town, strlen(town)) && words[strlen(town)] == '.');
        // Another door can be closer after a detour. Keep the one
        // actually chosen before saving, even away from this town.
        assert(noticeSite(&visitor, side, room) == host);
        assert(noticeSite(&visitor, side == SIDE_VISITS ? SIDE_CALLS : SIDE_VISITS, room) < 0);
        visitNotice(here, side, i);
        static Game detour;
        resume(&detour, here);
        followSide(&detour, side, false);
        int other = i == TANGLE || i == FIRST_VISIT || i == FIRST_PARLOR ? i + 1 : i - 1;
        const Site *alt = sites + callDoor(other);
        enter(&detour, alt->area, alt->x, alt->z);
        assert(sideArea(&detour.p, side) == callArea(other));
        Save away = safeProfile(&detour), back;
        assert(away.followArea == room + 1 && away.followNotice == (unsigned)side + 1);
        assert(valid(&away) && writeSave(0, &away) && load(0, &back) == SLOT_READY);
        resume(&detour, back);
        assert(!detour.save && detour.p.area == alt->area && detour.p.tracked == here.tracked);
        assert(spotPin(&detour) == host && safeProfile(&detour).followArea == room + 1);
    }
    // Don't restore an obsolete visit from outside the building.
    visitor.windows = 0;
    visitor.calls = 1u << SECOND_BOWL;
    visitor.parlors = SAW_PARLOR | MOUSE_WOKEN;
    assert(!visitAvailable(&visitor, CRUMB_BAKERY) && noticeSite(&visitor, SIDE_PARLORS, CRUMB_ROOM) < 0);
    assert(!visitAvailable(&visitor, SECOND_BOWL) && noticeSite(&visitor, SIDE_CALLS, CHOWDER_HOUSE) < 0);
    assert(!visitAvailable(&visitor, WIND_MILL) && noticeSite(&visitor, SIDE_PARLORS, MILL_ROOM) < 0);
    puts("PASS 24 first visits, the nearest open door and the same host after a detour");
}
void boardChecks(void) {
    neighborsFirst();
    // The next chapter is always the first thing on the board.
    static const int chapters[] = {Q_KEEPER, Q_EMBER, Q_DEEP, Q_COAST, Q_CITY, Q_MEETING};
    for (int i = 0; i < COUNT(chapters); i++) {
        Save p = beforeCrosswinds();
        p.isles = p.teapot = p.wave = p.playtime = p.topsy = p.um = p.skyful = p.post = p.warm = p.kinds = p.winds = p.peak = p.us[0] = p.us[1] = 0;
        if (chapters[i] < Q_MEETING)
            p.table = 0, memset(p.news, 0, sizeof p.news);
        if (chapters[i] < Q_CITY)
            p.city = 0;
        if (chapters[i] < Q_COAST)
            p.coast = 0;
        if (chapters[i] < Q_DEEP)
            p.deep = 0;
        if (chapters[i] < Q_EMBER)
            p.ember = 0;
        resume(&g, p);
        assert(valid(&g.p) && completed(&g.p, chapters[i]));
        openBoard();
        g.index.cursor = 0;
        if (g.index.ids[0] != chapters[i] + 1) {
            fprintf(stderr, "After %s the board starts with %d\n", questTitle(chapters[i]), g.index.ids[0]);
            abort();
        }
        press(X);
        assert(hasLead(&g.p, chapters[i] + 1) && g.p.tracked == chapters[i] + 1 && valid(&g.p));
    }
    // Each side adventure goes up once its door will open, and comes down when it's done.
    int up = 0;
    for (int k = 0; k < SIDE_NOTICES; k++) {
        const SideNotice *n = sideNotice(k);
        Save p = everywhere, fresh = {.hp = 100, .z = -27, .tea = 2};
        assert(n && strlen(n->title) <= 30 && strlen(n->paper) <= 130 && strlen(n->action) <= 58);
        assert(!sideOpen(&fresh, k));
        if (k == SIDE_LIGHTS) {
            p.again = SECOND_DAWN | LAST_SHARED | 1 << JOURNEY_SHIFT;
        } else {
            if (k == SIDE_WALKS) // Nobody lives there, in the others
                p.company |= PARTNER | ALL_READY | MOVED_IN, p.together |= ((1u << TWO_PLACES) - 1) * SAT_AT;
            if (k == SIDE_HEARD) // Nobody's drawn anything yet, in the others
                memset(p.heard, 255, sizeof p.heard), p.heard[2] >>= 96 - HEARD_LAST, p.skyful = DREW_US;
            if (k == SIDE_OUTING)
                p.heard[2] = ((1u << (OUTING + 1)) - 1) << (OUT_BIT - 64), p.skyful = DREW_US;
            if (k == SIDE_ORDERS)
                p.parcels = BOTH_LABELS | NEW_PLATE | BOTH_FITTED | TRADE_SENT;
            if (k == SIDE_LAMP)
                p.arms |= OWL_CARVED * LAMP_STEP;
            assert(sideDone(&p, k) && !sideOpen(&p, k));
            switch (k) {
            case SIDE_INN:
                p.inn = READ_SALE | MET_HETTIE;
                break;
            case SIDE_CELLAR:
                p.inn &= ~(BEAT_COPPER | CELLAR_HOARD);
                break;
            case SIDE_BRIAR:
                p.court = p.wild = p.briar = 0, p.second = p.thanks = 0;
                break;
            case SIDE_HUNTS:
                p.court = p.wild = 0, p.second = p.thanks = 0;
                break;
            case SIDE_KING:
                p.court = 0;
                break;
            case SIDE_CRYPT:
                p.crypt = 0;
                break;
            case SIDE_WORKINGS:
                p.ember &= ~(BEAT_COLOSSUS | WARM_STONE);
                break;
            case SIDE_UNLIT:
                p.deep &= ~(BEAT_BIG_DIM | SPARE_LIGHT);
                break;
            case SIDE_LOOKING:
                p.coast &= ~(BEAT_LOOKING | HAND_MIRROR);
                break;
            case SIDE_ARMORY:
                p.city &= ~(BEAT_ARMOR | SPARE_STRAP);
                break;
            case SIDE_COTTAGE:
                p.cottage &= ~(1u << WORK_PORCH);
                break;
            case SIDE_NEWCOMERS:
                p.company = 0;
                break;
            case SIDE_CLUB:
                p.club = p.patch = p.finds = p.barrow = p.spoor = 0;
                break;
            case SIDE_CALLS:
                p.calls = 1;
                break;
            case SIDE_VISITS:
                p.visits = 1;
                break;
            case SIDE_FRAMES:
                p.frames = 0;
                break;
            case SIDE_FAIR:
                p.made = p.fairBest = 0;
                break;
            case SIDE_MAKING:
                p.made &= ~4095u;
                break;
            case SIDE_OSIER:
                p.lake = 0;
                break;
            case SIDE_WALKS:
                p.together = ALONG;
                break;
            case SIDE_TRICKS:
                p.together = 0;
                break;
            case SIDE_PARLORS:
                p.parlors = 1;
                break;
            case SIDE_THREADS:
                p.threads = 0;
                break;
            case SIDE_YEAR:
                p.year = 0;
                break;
            case SIDE_BAND:
                p.band = 0;
                p.parlors = 0;
                break;
            case SIDE_SECOND:
                p.second = p.thanks = 0;
                break;
            case SIDE_GULLY:
                p.gully = 0;
                break;
            case SIDE_BODKIN:
            case SIDE_HOPSCOTCH:
            case SIDE_COME_BACK:
            case SIDE_NUMBER_NINE:
                p.maul |= k == SIDE_NUMBER_NINE; // Talla makes one, and then the rock's worth a visit
                p.arms &= ~(3u << 2 * (k - SIDE_BODKIN));
                break;
            case SIDE_TREASURES:
                p.oddities = 0;
                break;
            case SIDE_KEEPING:
                p.keeping = 0;
                break;
            case SIDE_SKIES:
                p.skies = 0;
                break;
            case SIDE_TUNES:
                memset(p.heardTunes, 0, sizeof p.heardTunes);
                break;
            case SIDE_FRIENDS:
                p.pets &= ~(7u << BOND);
                p.together = 0;
                break;
            case SIDE_SAGE:
                p.pets &= ~(3u << LESSONS);
                break;
            case SIDE_SHOW:
                p.show = p.showbook = 0;
                break;
            case SIDE_NEWS:
                p.news[0] = p.news[1] = 0;
                break;
            case SIDE_HEARD:
            case SIDE_OUTING:
                memset(p.heard, 0, sizeof p.heard);
                p.isles = LOOKED_UP * 2 - 1, p.teapot = FIFTH_UP * 2 - 1, p.wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, p.playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP;
                p.topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP, p.um = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP, p.skyful = ASKED_SKY | ALL_INVITED | SAW_DARK | HID_WELL | COUNTED_TEN | DREW_US;
                packUs(&p, (const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, 14);
                break;
            case SIDE_LAMP:
                p.arms &= ~(unsigned)LAMP_RECORD;
                break;
            case SIDE_ORDERS:
                p.parcels &= ~TRADE_SENT;
                break;
            case SIDE_LESSONS:
                p = beforeCrosswinds();
                p.hop = p.post = p.warm = p.kinds = p.winds = p.peak = 0;
                break;
            case SIDE_CHAIRS:
                p.news[2] &= TEST_WORD(NEWS_FOLK, 2);
                break;
            case SIDE_BOOK: // Everybody they've met, and every way of telling
                memset(p.folkMet, 0, sizeof p.folkMet);
                memset(p.folkKnown, 0, sizeof p.folkKnown);
                memset(p.conversations, 0, sizeof p.conversations);
                p.news[0] = p.news[1] = 0;
                break;
            case SIDE_SPY:
                p.spied = 0;
                break;
            case SIDE_SNUG:
                p.games = 0;
                break;
            case SIDE_FISH:
                p.tackle = 0;
                memset(p.shoal, 0, sizeof p.shoal);
                break;
            case SIDE_POT:
                p.pot = 0;
                break;
            case SIDE_MONEY:
                p.partnership = p.till = 0;
                p.dispatch = 0;
                p.inn = p.innTill = p.innLarder = 0;
                p.homes &= ~(3u * SHOP_SHARE), p.sweetTill = 0;
                p.calls &= ~(3u * BOWL_SHARE | 3u * BAKERY_SHARE), p.bowlTill = p.bakeryTill = 0;
                p.visits &= ~(3u * TOAST_SHARE | 3u * QUIET_SHARE | 3u * COCOA_SHARE), p.toastTill = p.quietTill = p.cocoaTill = 0;
                break;
            case SIDE_BELLS:
                p.bells = p.moreBells = 0;
                break;
            case SIDE_KITTENS:
                p.homes &= ~(CATS_HOME | 7u * HOUSE_CAT | (unsigned)FOUND_KITTEN << CAT_HOUSE | (unsigned)FOUND_KITTEN << TOR_HOUSE);
                break;
            case SIDE_WINTER:
                p.table &= ~(BEAT_WINTER | LAST_ICICLE);
                break;
            }
        }
        if (!valid(&p)) {
            fprintf(stderr, "Nobody could be like that: %s\n", n->title);
            abort();
        }
        assert(sideOpen(&p, k) && !sideDone(&p, k));
        insideNotice(p, k);
        resume(&g, p);
        openBoard();
        int at = 0;
        while (at < g.index.count && g.index.ids[at] != QUEST_COUNT + k)
            at++;
        assert(at < g.index.count);
        g.index.cursor = at;
        // A shows the place on the world map. The needle's already set.
        press(A);
        int area = sideArea(&g.p, k);
        if (!(g.page == FAR_MAP && (areaPin(&g) == area || area == g.p.area) && g.far.at == farStopOf(area)))
            fprintf(stderr, "%s: page %d, area %d, needle %d, map %d\n", n->title, g.page, area, areaPin(&g), g.far.at);
        assert(g.page == FAR_MAP && (areaPin(&g) == area || area == g.p.area) && g.far.at == farStopOf(area) && farState(&g.p, g.far.at) != PLACE_HIDDEN);
        press(B);
        assert(g.page == PLAY && valid(&g.p));
        up++;
    }
    // Finishing something puts up something new, and says so once.
    Save p = everywhere;
    p.court = p.wild = p.second = p.thanks = 0;
    p.briar = READ_RED_SIGN | ENTERED_BRIAR;
    resume(&g, p);
    g.p.briar = BRIAR_BITS;
    g.save = 1;
    for (int i = 0; i < 400 && !strstr(g.msg, "notice board"); i++)
        cmd((Cmd){0});
    assert(strstr(g.msg, "something new on the notice board") && !g.freshNotice);
    printf("PASS next chapter first after %d chapters, %d side notices up and down, and one word about it\n", COUNT(chapters), up);
}
// Ring here, arrive there: every place to every other place, by the buttons.
static void ringTo(int from, int to) {
    const Site *s = sites + bellSite(from);
    g.p.x = s->x, g.p.z = s->z;
    cmd((Cmd){0});
    assert(nearest(&g) == bellSite(from));
    press(A);
    assert(g.page == FAR_MAP && g.far.ring && g.far.at == from && bellRung(&g.p, from));
    int turns = 0;
    while (g.far.at != to) {
        press(R);
        assert(++turns < FAR_STOPS);
    }
    press(A);
}
static void passTheDelivery(void) {
    // Through two actual waybell screens and a restart while she walks.
    Save p = everywhere;
    int field = farStopOf(FIELD), mill = farStopOf(WINDMERE);
    p.area = WINDMERE;
    p.x = sites[bellSite(mill)].x;
    p.z = sites[bellSite(mill)].z;
    p.tracked = Q_WHEEL;
    p.wheel = MET_JEMIMA | (LIFT_RIM * RIM_UNIT) | ON_AXLE | (23 * CART_UNIT);
    assert(valid(&p));
    resume(&g, p);
    ringTo(mill, field);
    assert(g.p.area == FIELD && cartAge(g.p.wheel) < CART_TICKS);
    assert(goal(&g)->site == BUCKET_STALL && wheelStands(&g, BUCKET_STALL));
    unsigned travel = g.p.wheel;
    int now = g.p.clock;
    resumeTrip();
    // Continuing releases A for one simulation tick.
    assert(g.p.clock == (now + 1) % DAY_TICKS && g.p.wheel == travel + CART_UNIT);
    assert(g.p.tracked == Q_WHEEL && goal(&g)->site == BUCKET_STALL);
    ringTo(field, mill);
    assert(g.p.area == WINDMERE && !wheelStands(&g, JEMIMA_CART) && goal(&g)->site == WIND_BACK);
    passTime(&g.p, CART_TICKS);
    ringTo(mill, field);
    assert(cartAge(g.p.wheel) == CART_TICKS && !(g.p.wheel & GOODS_IN));
    assert(g.p.xp == p.xp && g.p.gold == p.gold && goal(&g)->site == BUCKET_STALL);
    assert(!completed(&g.p, Q_WHEEL) && valid(&g.p));
}

void waybellChecks(void) {
    passTheDelivery();
    assert(WAYBELL_LAST - WAYBELL + 1 == FAR_STOPS && SITES == LAST_SITE + 1);
    for (int i = 0; i < FAR_STOPS; i++) {
        const Site *s = sites + bellSite(i);
        assert(s->area == farStops[i].area && *bellName(i));
        for (int j = 0; j < i; j++)
            assert(strcmp(bellName(i), bellName(j)));
        for (int k = 0; k < WAYBELL; k++) // Its own bit of floor. The prompt is never in doubt.
            if (sites[k].area == s->area)
                assert(dist(sites[k].x - s->x, sites[k].z - s->z) > 2.9f);
    }
    int trips = 0;
    for (int from = 0; from < FAR_STOPS; from++) {
        Save p = everywhere;
        p.area = farStops[from].area;
        p.x = sites[bellSite(from)].x, p.z = sites[bellSite(from)].z;
        if (!valid(&p)) {
            fprintf(stderr, "Nobody can stand by the bell in %s\n", places[p.area].name);
            abort();
        }
        for (int to = 0; to < FAR_STOPS; to++) {
            if (to == from)
                continue;
            resume(&g, p);
            ringTo(from, to);
            if (g.page != PLAY || g.p.area != farStops[to].area || !valid(&g.p) || inDanger(&g.p) || nearest(&g) != bellSite(to) ||
                occupied(&g, g.p.area, g.p.x, g.p.z, .32f)) {
                fprintf(stderr, "Rang in %s for %s: page %d, area %d at %.1f %.1f, valid %d, danger %d, site %d\n", places[p.area].name, places[farStops[to].area].name,
                        g.page, g.p.area, g.p.x, g.p.z, valid(&g.p), inDanger(&g.p), nearest(&g));
                abort();
            }
            // Four seconds of standing still. Nothing walks over and bites.
            int hp = g.p.hp;
            for (int k = 0; k < 240; k++)
                cmd((Cmd){0});
            assert(g.p.hp >= hp && g.p.area == farStops[to].area);
            Save kept = safeProfile(&g), back;
            assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.bells == g.p.bells && back.moreBells == g.p.moreBells && back.area == g.p.area);
            trips++;
        }
    }
    // The same with the tide in. Two of them are under it.
    for (int to = 0; to < FAR_STOPS; to++) {
        Save wet = everywhere, back;
        wet.coast &= ~SEA_OUT;
        if (farStops[to].area == wet.area)
            continue;
        assert(valid(&wet));
        resume(&g, wet);
        if (!rideBell(&g, to))
            continue;
        Save kept = safeProfile(&g);
        assert(g.p.area == farStops[to].area && valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.area == g.p.area);
        trips++;
    }
    // Only to places you've been. A new one gets the needle, and a secret one isn't there at all.
    Save p = {.hp = 100, .tea = 2, .flags = ARMED | HEARD, .weapon = SWORD, .x = sites[WAYBELL].x, .z = sites[WAYBELL].z};
    assert(valid(&p) && farFound(&p) == 1);
    resume(&g, p);
    press(A);
    assert(g.page == FAR_MAP && g.far.ring && strstr(bellWords(&g.p, 0), "somewhere new"));
    press(R);
    assert(farState(&g.p, g.far.at) == PLACE_NEW && !rideBell(&g, g.far.at));
    int wanted = farStops[g.far.at].area;
    press(A);
    assert(g.page == PLAY && g.p.area == FIELD && areaPin(&g) == wanted);
    for (int i = 0; i < FAR_STOPS; i++)
        assert(!rideBell(&g, i));
    // Letting go of the rope is only letting go of the rope. It still rings, three times.
    pauseSteps(60); // The last one is still going
    press(A);
    int rings = g.sound == WAY_RING;
    for (int i = 0; i < 60; i++) {
        pauseSteps(1);
        rings += g.sound == WAY_RING;
    }
    assert(g.page == FAR_MAP && g.far.bell == MAP_VALE && !g.far.peal && rings >= 2 && rings <= 3);
    press(B);
    assert(g.page == PLAY && g.p.area == FIELD);
    // The map in your bag never jumps. It'll show you to the bell, though.
    resume(&g, everywhere);
    press(START), press(L);
    assert(g.page == FAR_MAP && !g.far.ring && g.far.at == MAP_VALE);
    press(A);
    assert(g.page == PLAY && spotPin(&g) == WAYBELL && goal(&g)->site == WAYBELL);
    press(START), press(L), press(R), press(A);
    assert(g.page == PLAY && g.p.area == FIELD);
    // Nobody can write themselves a bell that isn't there.
    p.bells = FIRST_BELLS, p.moreBells = MORE_BELLS;
    assert(valid(&p));
    *(FAR_STOPS < 32 ? &p.bells : &p.moreBells) |= 1u << FAR_STOPS % 32;
    assert(!valid(&p));
    printf("PASS %d journeys by bell, and every one lands somewhere quiet\n", trips);
}
// Finished or not, every side adventure is in the quest list, with a way there.
// The words at the bottom stay for as long as somebody needs them, and go when
// they've been taken up. They never speak over a prompt, and an Explorer is left alone.
static void stand(Game *g, int seconds) {
    for (int i = 0; i < seconds * 60; i++) {
        step(g, (Cmd){0});
    }
}
static bool says(const Game *g, const char *part) {
    const char *words = welcomeWords(g);
    return words && strstr(words, part);
}
// With their back to somebody who never moves, like Fathom, or to anything as
// low, a traveler used to vanish. The lens stopped at
// whatever it was, right inside the traveler's own head.
static void backToBack(void) {
    static Game g;
    init(&g);
    int stood = 0, inside = 0;
    for (int i = 0; i < SITES; i++) {
        if (!outside(sites[i].area))
            continue;
        resume(&g, (Save){.hp = 100, .area = sites[i].area, .flags = ARMED, .clock = 30000 % DAY_TICKS});
        Site s = liveSite(&g, i);
        if (s.area != g.p.area || !siteStands(&g, i))
            continue;
        for (int side = 0; side < 8; side++) {
            float a = side * PI / 4, d = .2f;
            while (d < 1.3f && solid(s.area, s.x + sinf(a) * d, s.z + cosf(a) * d, .32f))
                d += .02f; // Right up against them
            float x = s.x + sinf(a) * d, z = s.z + cosf(a) * d;
            // Only somebody. A wall or a roof behind them is a different matter
            bool open = d < 1.3f;
            for (float k = 0; k < 4.6f && open; k += .2f)
                open = !cameraBlocked(s.area, x - sinf(a) * k, z - cosf(a) * k, 1.96f) && !cameraBlocked(s.area, x - sinf(a) * k, z - cosf(a) * k, 2.4f) &&
                       fabsf(surface(s.area, x - sinf(a) * k, z - cosf(a) * k) - surface(s.area, x, z)) < .4f;
            if (!open)
                continue;
            g.p.x = x, g.p.z = z, g.p.yaw = a;
            updateCamera(&g, true);
            stood++;
            if (g.view.arm < 1.2f)
                inside++, fprintf(stderr, "%s: %.2f from the lens at %.2f %.2f\n", sites[i].name, g.view.arm, x, z);
        }
    }
    assert(stood > 100 && !inside);
    printf("PASS back to back with whoever or whatever is there in %d places, and the traveler's always in the picture\n", stood);
}
static void firstWords(void) {
    static Game g;
    init(&g);
    resume(&g, (Save){.z = -27, .hp = 100, .tea = 2});
    g.opt.guide = 1;
    stand(&g, 60); // A slow reader
    assert(says(&g, "Left stick"));
    g.p.travels[LEDGER_WALKED] = 9;
    stand(&g, 300);
    assert(says(&g, "Start   Ideas"));
    step(&g, (Cmd){.hit = START});
    assert(g.page == PAUSE);
    step(&g, (Cmd){.hit = B});
    assert(g.page == PLAY && !welcomeWords(&g));

    // Back after a while. It waits for "Welcome back" to go, then has its turn
    Save old = {.z = -27, .hp = 100, .flags = ARMED};
    resume(&g, old);
    comeBack(&g);
    note(&g, "Welcome back");
    assert(!welcomeWords(&g));
    while (g.notice)
        stand(&g, 1);
    assert(says(&g, "What was I doing"));
    Game away = g;
    step(&away, (Cmd){.hit = START});
    step(&away, (Cmd){.hit = SHOT});
    assert(away.page == MY_TRIP && !away.welcome.back);
    stand(&g, 12);
    assert(!welcomeWords(&g));

    // Three quiet minutes, one offer, then ten more
    // before another. If a neighbor walks up in the meantime their prompt goes first.
    resume(&g, old);
    int first = 0, last = 0, shown = 0;
    for (int t = 1; t < 770; t++) {
        stand(&g, 1);
        if (says(&g, "Not sure")) {
            first = first ? first : t;
            last = t;
            shown++;
        }
    }
    assert(first >= 178 && first <= 182 && shown >= 9 && last - first <= 11);
    g.p.xp++; // Something happened
    step(&g, (Cmd){0});
    stand(&g, 170);
    assert(!welcomeWords(&g));
    g.p.guideChoice = GUIDE_EXPLORER;
    stand(&g, 900);
    assert(!welcomeWords(&g));

    // A story has just ended and its arrow's gone, so ask sooner. Only once for each one
    resume(&g, old);
    g.p.flags |= BEACON;
    g.p.tracked = Q_LAMP;
    assert(completed(&g.p, Q_LAMP));
    for (int time = 0; time < 2; time++) {
        first = 0;
        for (int t = 1; t < 200 && !first; t++) {
            stand(&g, 1);
            first = says(&g, "Not sure") ? t : 0;
        }
        assert(time ? first >= 178 && first <= 182 : first >= 38 && first <= 42);
        g.p.xp++;
        step(&g, (Cmd){0});
        assert(!welcomeWords(&g));
    }
    puts("PASS first words wait to be read, and the offer comes once in a quiet spell");
}
// The note a story began with is signed, so the page can say who asked
static void whoAsked(void) {
    static Game g;
    init(&g);
    int signedNotes = 0;
    for (int q = 0; q < QUEST_COUNT; q++) {
        const char *paper = leadText(q);
        assert(!paper || strstr(paper, "   - "));
        signedNotes += !!paper;
    }
    assert(signedNotes == QUEST_COUNT - 15);
    Save p = {.z = -31.5f, .hp = 100, .tracked = Q_SHEEP};
    resume(&g, p);
    TripNote n;
    tripNote(&g, true, &n);
    assert(n.began == leadText(Q_SHEEP) && strstr(n.began, "- Len"));
    tripNote(&g, false, &n);
    assert(!n.began || strcmp(n.began, n.body)); // Never the same words twice
}
void asideChecks(void) {
    firstWords();
    backToBack();
    whoAsked();
    Save p = everywhere;
    p.company = 0;
    p.court = 0;
    resume(&g, p);
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    g.bookTab = QUESTS;
    press(SHOT);
    assert(g.page == CONTENTS && !g.index.leads);
    while (g.index.filter != LIST_ASIDE)
        press(RIGHT);
    int open = 0, done = 0;
    for (int i = 0; i < g.index.count; i++) {
        int k = g.index.ids[i] - QUEST_COUNT;
        assert(sideNotice(k) && sideOpen(&g.p, k) != sideDone(&g.p, k) && (sideDone(&g.p, k) || !done));
        open += sideOpen(&g.p, k), done += sideDone(&g.p, k);
    }
    assert(open == 5 && open + done == g.index.totals[LIST_ASIDE] && done == SIDE_NOTICES - 8); // The torn page is still in the log. No labels yet. The little lights haven't begun, there's nobody to walk with, and nobody's been asked about the sky
    int area = sideArea(&g.p, g.index.ids[0] - QUEST_COUNT);
    press(X);
    assert(g.page == PLAY && areaPin(&g) == area);
    printf("PASS %d side adventures to do and %d done, all in the quest list\n", open, done);
}
void lateWorkChecks(void) {
    static const int sets[] = {CAT_SUPPER, FUNNY_GOURDS, PIES_TONIGHT, TWO_LENSES, SOFT_FEET, FLASK_SOUP, CORNER_BUNS, TABLE_FLOWERS};
    Save p = everywhere;
    bool seen[JOB_END] = {0};
    int late = 0, newest = 0, village = 0, asks = 0;
    for (int day = 0; day < 60; day++) {
        p.sunrises = day;
        for (int slot = 0; slot < ESCORT; slot++) {
            int id = offeredJob(&p, slot);
            assert(id && jobOpen(&p, id));
            seen[id] = true;
            asks += !!commissionAt(id);
            late += id >= PIES_TONIGHT && !commissionAt(id);
            newest += id >= TABLE_FLOWERS && !commissionAt(id);
            village += id < PIES_TONIGHT;
        }
    }
    // Two slips in three are from the new places, and everybody's turn comes.
    assert(late == 120 && village + asks == 60 && asks == 30 && newest >= 60);
    for (int i = 0; i < COUNT(sets); i++)
        for (int slot = 0; slot < ESCORT; slot++)
            assert(seen[sets[i] + slot]);
    for (int id = 1; id <= ESCORT * JOB_POOL; id++)
        assert(seen[id]);
    printf("PASS late work, %d slips from new places, %d from the village and %d that ask for more in 60 days\n", late, village, asks);
}

void fineryChecks(void) {
    Save p = {.hp = 100, .z = -27, .gold = 2000};
    int cost = 0;
    for (int i = 0; i < FINERY_COUNT; i++) {
        const Finery *f = finery + i;
        assert((f->price > 0) == (i < HOLLY_CROWN) && (unsigned)f->place < FINERY_PLACES && strlen(f->name) <= 20 && strlen(f->words) <= 80);
        cost += f->price;
        if (!f->price) { // Not for sale, however rich you are
            Save before = p;
            assert(buyFinery(&p, i) && !memcmp(&p, &before, sizeof p));
        }
        // Rowan and the pets have to be friends first. That costs nothing.
        if (f->place != HAT_PLACE) {
            Save before = p;
            assert(buyFinery(&p, i) && !memcmp(&p, &before, sizeof p));
        }
    }
    assert(cost == 1125);
    p = everywhere;
    p.made = p.fairBest = 0;
    p.sunhart |= MET_AMA | FED_ROWAN | COURIER;
    p.apples = 7;
    p.flags |= REED | HATCH;
    p.gold = 19;
    Save before = p;
    assert(buyFinery(&p, RED_BOW) && !memcmp(&p, &before, sizeof p)); // A coin short
    p.gold = 1125;
    for (int i = 0; i < HOLLY_CROWN; i++) {
        int purse = p.gold;
        assert(!buyFinery(&p, i) && ownsFinery(&p, i) && finerOn(&p, finery[i].place) == i && validFinery(&p) && p.gold == purse - finery[i].price);
        before = p;
        assert(buyFinery(&p, i) && !memcmp(&p, &before, sizeof p)); // Never twice
    }
    assert(!p.gold && fineryOwned(&p) == HOLLY_CROWN + 6 && ownsFinery(&p, COZY_HAT) && ownsFinery(&p, BROLLY_HAT) && ownsFinery(&p, PAPER_CROWN) && ownsFinery(&p, HEAD_BOOT) && ownsFinery(&p, PROPELLER_CAP) && ownsFinery(&p, STARRY_CAP) && p.finery == FINERY_BITS);
    // The reader wants its records in order. A bow and a needle used to be written
    // the wrong way round, and then nothing could be saved until the needle was let go.
    for (int bare = 0; bare < 2; bare++)
        for (int area = 0; area <= AREAS; area++) {
            Save q = bare ? (Save){.hp = 100, .z = -27, .finery = 1u << RED_BOW} : p, back;
            q.followFlag = q.followPlace = q.followWork = 0;
            q.followArea = area;
            assert(valid(&q) && writeSave(0, &q) && load(0, &back) > 0 && back.followArea == area && back.finery == q.finery &&
                   back.dressed == q.dressed && back.xp == q.xp);
        }
    // It all comes back from the card, and bad records don't get in.
    resume(&g, p);
    assert(valid(&g.p) && writeSave(g.slot, &g.p) && load(g.slot, &before) == SLOT_READY);
    assert(before.finery == g.p.finery && before.dressed == g.p.dressed);
    Save bad = g.p;
    bad.finery &= ~(1u << finerOn(&bad, HAT_PLACE));
    assert(!valid(&bad)); // On, but never bought
    bad = g.p;
    bad.dressed = CLOUD_BLANKET + 1;
    assert(!valid(&bad)); // A blanket on your head
    bad = g.p;
    bad.finery |= 1u << FINERY_COUNT;
    assert(!valid(&bad));

    // At the stall: the first A asks, the second one pays, B changes your mind.
    p = everywhere;
    p.gold = 100;
    resume(&g, p);
    openFinery(&g, true);
    assert(g.row == RED_BOW);
    press(A);
    assert(g.box.sure && g.p.gold == 100 && !g.p.finery);
    press(B);
    assert(g.page == FINERY_BOX && !g.box.sure && g.p.gold == 100);
    press(A);
    press(A);
    assert(g.p.gold == 80 && ownsFinery(&g.p, RED_BOW) && finerOn(&g.p, HAT_PLACE) == RED_BOW);
    press(A);
    assert(finerOn(&g.p, HAT_PLACE) < 0 && ownsFinery(&g.p, RED_BOW) && g.p.gold == 80); // Off
    press(A);
    assert(finerOn(&g.p, HAT_PLACE) == RED_BOW);
    press(DOWN);
    press(B);
    assert(g.page == SHOP && g.shop == BUY);
    // Away from the stall the box only dresses people.
    openFinery(&g, false);
    g.row = DAISY_CROWN;
    press(A);
    assert(g.p.gold == 80 && !ownsFinery(&g.p, DAISY_CROWN) && g.notice);
    press(B);
    assert(g.page == BOOK && g.bookTab == OUTFITS && valid(&g.p));
    printf("PASS %d pretty things for %d coins, one asking, no paying twice and nothing on that isn't owned\n", FINERY_COUNT, cost);
}

// Named places on the local maps, and the star for the story.
static void stepsAgree(Save p, int *stories) {
    if (!valid(&p)) {
        fprintf(stderr, "That traveler couldn't be: ember %x deep %x coast %x city %x table %x\n", p.ember, p.deep, p.coast, p.city, p.table);
        abort();
    }
    for (int quest = 0; quest < QUEST_COUNT; quest++) {
        int star = -1, at = FIELD;
        resume(&g, p);
        const Task *t = journeysEnd(&g, quest, &star);
        assert(g.p.area == p.area && !t == completed(&p, quest));
        if (!t)
            continue;
        // The same walk, through real doors.
        bool been[AREAS] = {[FIELD] = true};
        for (int doors = 0; doors < 24; doors++) {
            Save there = p;
            there.area = at;
            resume(&g, there);
            const Task *step = questStep(&g, quest);
            // The first task is to unlock the door. Walking through it
            // starts a different chapter. Pin the actual side with the key.
            if (quest == Q_SCHOOL && schoolOpen(&p) && !(p.school & ENTERED_GLASS) &&
                step->site == SEED_DOOR) {
                assert(at == OSIER_TOWN && star == OSIER_TOWN && t->site == SEED_DOOR);
                break;
            }
            if (quest == Q_CURTAIN && curtainOpen(&p) && step->site == DIVER_JETTY &&
                curtainChapter(&p)->task.site == DIVER_JETTY) {
                assert(at == OSIER_TOWN && star == OSIER_TOWN && t->site == DIVER_JETTY);
                break;
            }
            if (quest == Q_TEETH && !(p.drove & DROVE_HEARD)) {
                // The first A is a conversation in the village. Only
                // after it can this door be treated as a passage.
                assert(at == FIELD && star == FIELD && t->site == DROVE_SIGN && step->site == DROVE_SIGN);
                assert(droveVisit(&g, DROVE_SIGN) && g.p.area == FIELD && g.p.drove == DROVE_HEARD);
                assert(questStep(&g, quest)->site == DROVE_SIGN);
                int after = -1;
                const Task *inside = journeysEnd(&g, quest, &after);
                assert(inside && inside->site == WIND_REED && after == TOOTH_GAP);
                break;
            }
            if (quest == Q_ASHBANK && ashOpen(&p) && !p.ashbank && step->site == WHITE_ARCH) {
                assert(at == EMBERFALL && star == EMBERFALL && t->site == WHITE_ARCH);
                assert(wayTo(step->site) == ASHBANK);
                ashVisit(&g, step->site);
                assert(g.p.area == ASHBANK && questStep(&g, quest)->site == WINNOW);
                break;
            }
            if (quest == Q_ASHBANK && ashOpen(&p) && step->site == ASH_ROAD && !(p.ashbank & FOUND_CUT)) {
                assert(at == ASHBANK && star == ASHBANK && t->site == ASH_ROAD);
                assert(wayTo(step->site) == CINDER_CUT);
                ashVisit(&g, step->site);
                assert(g.p.area == CINDER_CUT && questStep(&g, quest)->site == SENNET);
                break;
            }
            if (quest == Q_MINUTE && !p.minuteCase && step->site == WEST_DOOR) {
                assert(at == KINGS_REST && star == KINGS_REST && t->site == WEST_DOOR);
                break;
            }
            if (quest == Q_TRIALS && !p.trials && step->site == YARD_GATE) {
                assert(at == OWLHOLD && star == OWLHOLD && t->site == YARD_GATE);
                break;
            }
            int next = step->site >= 0 && step->site < SITES && sites[step->site].area == at && wayTo(step->site) >= 0 ? leadsTo(step->site) : -1;
            if (quest >= Q_POST && laterStory(quest)->open(&p) &&
                (step->site == COTTAGE || step->site == BIG_DOOR))
                next = leadsTo(step->site);
            if (((quest == Q_WAVE && p.wave) || (quest == Q_PLAY && p.playtime) || (quest == Q_TOPSY && p.topsy) || (quest == Q_UM && p.um) || (quest == Q_SKYFUL && p.skyful) || (quest == Q_POST && p.post) || (quest == Q_WARM && p.warm) || (quest == Q_KINDS && p.kinds) || (quest == Q_WINDS && p.winds) || (quest == Q_PEAK && p.peak) || (quest == Q_CROSS && p.loft) || (quest == Q_ROOST && p.roost) || (quest == Q_NIGHT && p.night) || (quest == Q_CASE && p.riverCase) || (quest == Q_TRIALS && p.trials) || (quest == Q_MINUTE && p.minuteCase)) && next >= 0) {
                int own = (quest == Q_TRIALS ? yardChapter(&p) : quest == Q_MINUTE ? minuteChapter(&p) : quest == Q_CASE ? caseChapter(&p) : quest == Q_NIGHT ? nightChapter(&p) : quest == Q_ROOST ? roostChapter(&p) : quest == Q_CROSS ? crossChapter(&p) : quest == Q_PEAK ? peakChapter(&p) : quest == Q_WINDS ? windChapter(&p) : quest == Q_KINDS ? kindChapter(&p) : quest == Q_WARM ? warmChapter(&p) : quest == Q_POST ? postChapter(&p) : quest == Q_SKYFUL ? skyfulChapter(&p) : quest == Q_UM ? umChapter(&p) : quest == Q_TOPSY ? topsyChapter(&p) : quest == Q_PLAY ? playChapter(&p) : seaChapter(&p))->task.site;
                next = step->site == own ? -1 : potToward(step->site, sites[own].area) >= 0 ? potToward(step->site, sites[own].area) : next;
            }
            if (next < 0 || been[next])
                break;
            been[at = next] = true;
        }
        if (quest == Q_SCHOOL && schoolOpen(&p))
            assert(t->site == schoolChapter(&p)->task.site && star == sites[t->site].area);
        if (quest == Q_SKYFUL && p.skyful && t->site != skyfulChapter(&p)->task.site) {
            fprintf(stderr, "Step %x of the skyful ends at '%s', not '%s'\n", p.skyful, t->goal, skyfulChapter(&p)->task.goal);
            abort();
        }
        if (quest == Q_UM && p.um && t->site != umChapter(&p)->task.site) {
            fprintf(stderr, "Step %x of Um ends at '%s', not '%s'\n", p.um, t->goal, umChapter(&p)->task.goal);
            abort();
        }
        if (quest == Q_TOPSY && p.topsy && t->site != topsyChapter(&p)->task.site) {
            fprintf(stderr, "Step %x of Topsy ends at '%s', not '%s'\n", p.topsy, t->goal, topsyChapter(&p)->task.goal);
            abort();
        }
        if (quest == Q_PLAY && p.playtime && t->site != playChapter(&p)->task.site) {
            fprintf(stderr, "Step %x of playtime ends at '%s', not '%s'\n", p.playtime, t->goal, playChapter(&p)->task.goal);
            abort();
        }
        if (quest == Q_WAVE && p.wave && t->site != seaChapter(&p)->task.site) { // It has to get there, not only agree with itself
            fprintf(stderr, "Step %x of the sea ends at '%s', not '%s'\n", p.wave, t->goal, seaChapter(&p)->task.goal);
            abort();
        }
        if (at != star) {
            fprintf(stderr, "The star for story %d is in %s, but it goes on in %s\n", quest, places[star].name, places[at].name);
            abort();
        }
        ++*stories;
    }
}
// Every chapter, from every place, at every stage of the later story. Wherever
// a traveler happens to be standing, the journal has to know the next step.
static void waysFromEverywhere(Save p, int *asked) {
    int lost = 0;
    for (int area = 0; area < AREAS; area++) {
        if (area == KITE_SEA)
            continue;
        resume(&g, p);
        for (int i = 0; i < SITES; i++) { // Beside anything that's in there
            if (sites[i].area != area || solid(area, sites[i].x + .9f, sites[i].z, .32f))
                continue;
            g.p.x = sites[i].x + .9f, g.p.z = sites[i].z;
            break;
        }
        g.p.area = area;
        g.page = PLAY;
        if (area == TOOTH_GAP) {
            // Crossing the gate requires reading the sign on the village side.
            g.p.drove |= DROVE_HEARD;
            assert(validDrove(&g.p));
        }
        // Nobody's in an old room without having begun the story that opens it.
        // The later ones can be open anywhere.
        for (int quest = outside(area) || area >= OWLHOLD ? 0 : Q_KNOCK; quest < QUEST_COUNT; quest++) {
            trackQuest(&g, quest);
            const Task *t = questStep(&g, quest);
            Point way;
            bool there = t->site < 0 || (t->site < SITES && liveSite(&g, t->site).area == area);
            if (!there || (!waypoint(&g, &way) && !(outside(area) && completed(&g.p, quest)))) {
                fprintf(stderr, "%s, from %s: %s (%d) isn't an answer\n", questTitle(quest), places[area].name, t->goal, t->site);
                lost++;
            }
            ++*asked;
        }
    }
    assert(!lost);
}
// These are rooms whose entrance changes what is visible inside.
// Use the same first-entry state for the list and both door checks.
static Save mapVisit(int area) {
    Save p = everywhere;
    if (area == WEST_ROOM)
        p.minuteCase = CASE_BEGUN;
    if (area==NURSERY)
        p.school=ENTERED_GLASS;
    if (area==DROWNED_STAGE || area==OSIER_TOWN)
        p.curtain=TOOK_HOOD|REED_SPOOL|LIFELINE|SAW_STAGE;
    if (area==FIELD || area==WEIGH_HOUSE)
        scalesOpen(&p,area);
    if (aboardShip(area) || area == TALLRAIN || area == TRESTLE || area == FARSTEP || area == SUNDRIFT || area == UNDERGLASS)
        sailingVisit(&p, area);
    if (area == ASHBANK || area == CINDER_CUT)
        p.ashbank = FOUND_ASHBANK | (area == CINDER_CUT ? FOUND_CUT : 0);
    if (greyWalk(area))
        greyMapVisit(&p);
    if (inAbbey(area))
        hearingVisit(&p);
    if (inFurnace(area) || inAudience(area))
        furnaceMapVisit(&p);
    if (inPalace(area)) {
        keepKey(&p);
        p.palace = INTO_COURT;
        if (area == PLUMB_CELLAR)
            p.palace |= DOWN_PLUMB;
        if (area == LOWER_GEAR || area == UPPER_GEAR || area == WINTER_TABLE)
            p.palace |= FIRES_EVEN | FIRST_GEAR;
        if (area == UPPER_GEAR || area == WINTER_TABLE)
            p.palace |= BY_CREWS * LOW_STEP | LAST_GEAR;
        if (area == WINTER_TABLE)
            p.palace |= BY_CREWS * HIGH_STEP | SEEN_TABLE;
        p.area = area;
        assert(validPalace(&p));
    }
    if (area == PEAR_YARD)
        supperVisitFixture(&p, area);
    if (area == HARES_TURN || area == FIELD || area == BELLWATER)
        postVisitFixture(&p, false, true);
    if (area == TOOTH_GAP)
        p.drove = DROVE_HEARD;
    if (area == DRILL_YARD)
        p.trials = YARD_ENTERED;
    return p;
}

void spotChecks(void) {
    int spots = 0, ways = 0, stories = 0;
    for (int area = 0; area < AREAS; area++) {
        if (area == INN || area == HOME) // Drawn on the village
            continue;
        short ids[SPOTS_MAX];
        Save p = mapVisit(area);
        resume(&g, p);
        g.p.area = area;
        int n = spotList(&g, ids);
        if (n >= SPOTS_MAX || (area >= OWLHOLD && !n)) {
            fprintf(stderr, "%s has %d places on its map\n", places[area].name, n);
            abort();
        }
        for (int i = 0; i < n; i++, spots++) {
            int site = ids[i], to = wayTo(site);
            if (liveSite(&g, site).area != area || !siteStands(&g, site) || strlen(sites[site].name) < 3) {
                fprintf(stderr, "%s is in %s, not %s\n", sites[site].name, places[sites[site].area].name, places[area].name);
                abort();
            }
            for (int k = 0; k < i; k++)
                assert(ids[k] != site);
            if (to >= 0) { // It says where it goes, and that's where it goes
                ways++;
                if (leadsTo(site) != to) {
                    fprintf(stderr, "%s in %s says %s\n", sites[site].name, places[area].name, places[to].name);
                    abort();
                }
                resume(&g, p);
                g.p.area = area;
            }
        }
    }
    assert(wayTo(WEST_DOOR) == WEST_ROOM && wayTo(WEST_OUT) == KINGS_REST);
    assert(wayTo(SEED_DOOR)==NURSERY && wayTo(NURSERY_OUT)==OSIER_TOWN);
    assert(wayTo(DIVER_JETTY)==DROWNED_STAGE && wayTo(STAGE_OUT)==OSIER_TOWN);
    assert(wayTo(SALT_TENDER) == SHIP_DECK && wayTo(SHIP_STERN) == FIELD);
    assert(wayTo(SHIP_STAIR) == GALLEY && wayTo(GALLEY_STAIR) == SHIP_DECK);
    assert(wayTo(SAND_CHART) == SUNDRIFT && wayTo(SAND_PIER) == SHIP_DECK);
    assert(leadsTo(SAND_CHART) == SUNDRIFT);
    const int winter[][2] = {
        {WEST_FLUE, WINTER_COURT}, {BRASS_CRADLE, WINTER_COURT},
        {FLUE_OUT, FIRST_FURNACE}, {CRADLE_OUT, RELAY_ROOM},
        {PLUMB_CHAIN, PLUMB_CELLAR}, {BACK_CHAIN, WINTER_COURT},
        {COURT_RISE, LOWER_GEAR}, {LOWER_OUT, WINTER_COURT},
        {LOWER_RISE, UPPER_GEAR}, {UPPER_OUT, LOWER_GEAR},
        {UPPER_RISE, WINTER_TABLE}, {RING_DESCENT, UPPER_GEAR},
        {PALACE_LIFT, WINTER_TABLE}, {PALACE_DOWN, WINTER_COURT}};
    for (int i = 0; i < COUNT(winter); ++i) {
        int door = winter[i][0], dest = winter[i][1];
        if (wayTo(door) != dest || leadsTo(door) != dest) {
            fprintf(stderr, "%s map %d, through door %d, expected %d\n",
                    sites[door].name, wayTo(door), leadsTo(door), dest);
            abort();
        }
    }
    const int worksDoors[] = {IRON_STAIR, WORKS_STAIR, STORE_LADDER, LADDER_TOP, BED_ARCH, BED_STAIR,
                              RELAY_STEPS, RELAY_BACK, WALK_LIFT, WALK_RETURN};
    const int worksRooms[] = {FIRST_FURNACE, KILN_YARD, SUNK_STORE, FIRST_FURNACE, CROCUS_RUN, FIRST_FURNACE,
                              RELAY_ROOM, FIRST_FURNACE, HIGH_WALK, RELAY_ROOM};
    for (int i = 0; i < COUNT(worksDoors); ++i) {
        assert(wayTo(worksDoors[i]) == worksRooms[i]);
        assert(leadsTo(worksDoors[i]) == worksRooms[i]);
    }
    const int glassDoors[] = {KILN_GATE, YARD_LANE, ABBEY_STAIR, ABBEY_STREET, WINDOW_STAIR,
                              LOFT_RETURN, WET_STAIR, CISTERN_STAIR, ROSE_DOWN, ROSE_UP};
    const int landings[] = {KILN_YARD, ASHBANK, GLASS_ABBEY, KILN_YARD, CHOIR_LOFT,
                            GLASS_ABBEY, SOUNDING_WELL, CHOIR_LOFT, SOUNDING_WELL, GLASS_ABBEY};
    for (int i = 0; i < COUNT(glassDoors); ++i) {
        assert(wayTo(glassDoors[i]) == landings[i]);
        assert(leadsTo(glassDoors[i]) == landings[i]);
    }
    assert(wayTo(HIGH_MILE)==GREY_MILE && leadsTo(HIGH_MILE)==GREY_MILE);
    assert(wayTo(MILE_OUT)==CINDER_CUT && leadsTo(MILE_OUT)==CINDER_CUT);
    assert(wayTo(WOOD_BACK)==GREY_MILE && leadsTo(WOOD_BACK)==GREY_MILE);
    assert(wayTo(CHUTE_HOME)==BELLOWS_HALL && leadsTo(CHUTE_HOME)==BELLOWS_HALL);
    assert(wayTo(LETTER_LIFT)==REED_VAULT && leadsTo(LETTER_LIFT)==REED_VAULT);
    assert(wayTo(WHITE_ARCH) == ASHBANK && leadsTo(WHITE_ARCH) == ASHBANK);
    assert(wayTo(ASH_OUT) == EMBERFALL && leadsTo(ASH_OUT) == EMBERFALL);
    assert(wayTo(ASH_ROAD) == CINDER_CUT && leadsTo(ASH_ROAD) == CINDER_CUT);
    assert(wayTo(CUT_OUT) == ASHBANK && leadsTo(CUT_OUT) == ASHBANK);
    assert(wayTo(DOOR)==INN && wayTo(RETURN)==FIELD);
    assert(leadsTo(DOOR)==INN && leadsTo(RETURN)==FIELD);
    assert(wayTo(PEAR_DOOR)==PEAR_YARD && wayTo(PEAR_OUT)==INN);
    assert(leadsTo(PEAR_DOOR)==PEAR_YARD && leadsTo(PEAR_OUT)==INN);
    assert(wayTo(STEP_HORN) == FARSTEP && wayTo(STEP_LAND) == SHIP_DECK);
    assert(leadsTo(STEP_HORN) == FARSTEP && leadsTo(STEP_LAND) == SHIP_DECK);
    assert(wayTo(TOWN_FLAG) == TRESTLE && wayTo(PILE_PIER) == SHIP_DECK);
    assert(leadsTo(TOWN_FLAG) == TRESTLE && leadsTo(PILE_PIER) == SHIP_DECK);
    assert(leadsTo(AWNING_STAIR) == UNDERGLASS && leadsTo(LAMP_STAIR) == SUNDRIFT);
    assert(wayTo(SHADE_WELL) == UNDERGLASS && wayTo(WELL_LADDER) == SUNDRIFT);
    assert(wayTo(AWNING_STAIR) == UNDERGLASS && wayTo(LAMP_STAIR) == SUNDRIFT);
    assert(wayTo(RAIN_PASSAGE) == TALLRAIN && wayTo(RAIN_JETTY) == SHIP_DECK);
    assert(wayTo(SALT_HATCH)==WEIGH_HOUSE && wayTo(SCALE_OUT)==FIELD);
    assert(wayTo(YARD_GATE) == DRILL_YARD && wayTo(DRILL_OUT) == OWLHOLD);
    assert(wayTo(LOFT_OUT) == HOP_HILL && wayTo(AIRING_OUT) == HOP_HILL);
    assert(wayTo(LOFT_CHUTE) == AIRING && wayTo(CHUTE_BACK) == REED_LOFT);
    // Every place but home has a way out on its own map.
    for (int area = OWLHOLD; area < AREAS; area++) {
        short ids[SPOTS_MAX];
        resume(&g, mapVisit(area));
        g.p.area = area;
        int n = spotList(&g, ids), out = 0;
        for (int i = 0; i < n; i++)
            out += wayTo(ids[i]) >= 0;
        if (!out)
            fprintf(stderr, "No outgoing door on the map of %s\n", places[area].name);
        assert(out > 0);
    }
    // The world map, a closer look at King's Rest, the baker, and off we go.
    Save p = everywhere;
    resume(&g, p);
    press(START), press(L);
    g.far.at = MAP_CITY;
    press(X);
    assert(g.page == MAP && g.far.look == KINGS_REST + 1 && g.p.area == FIELD);
    int row = 0;
    for (int i = 0; i < SPOTS_MAX && row == 0; i++) {
        press(DOWN);
        g.p.area = KINGS_REST;
        if (mapSpot(&g, g.row) == BETTANY)
            row = g.row;
        g.p.area = FIELD;
    }
    assert(row);
    press(B);
    assert(g.page == FAR_MAP && !g.far.look && !g.pin);
    press(X);
    while (g.row != row)
        press(UP);
    press(A);
    assert(g.page == PLAY && !g.far.look && spotPin(&g) == BETTANY && areaPin(&g) == KINGS_REST && g.p.area == FIELD);
    // A night's sleep keeps the place, if not the person.
    Save kept = safeProfile(&g);
    assert(kept.followArea == KINGS_REST + 1 && valid(&kept));
    int doors = 0;
    while (g.p.area != KINGS_REST && doors++ < 20) {
        int site = goal(&g)->site, was = g.p.area;
        assert(site >= 0 && sites[site].area == was);
        throughDoor(site);
    }
    assert(g.p.area == KINGS_REST && spotPin(&g) == BETTANY && goal(&g)->site == BETTANY);
    kept = safeProfile(&g);
    assert(!kept.followArea && valid(&kept));
    for (int k = 0; k < 32 && g.pin; k++) {
        float x = sites[BETTANY].x + 1.3f * sinf(k * PI / 16), z = sites[BETTANY].z + 1.3f * cosf(k * PI / 16);
        if (solid(KINGS_REST, x, z, .32f))
            continue;
        g.p.x = x, g.p.z = z;
        cmd((Cmd){0});
    }
    assert(!g.pin && g.target == BETTANY && goal(&g)->site == BETTANY); // Here she is
    cmd((Cmd){0});
    assert(!g.pin && goal(&g)->site == BETTANY);
    press(A);
    assert(!g.arrived && !g.pin);
    // The same list from the local map, with nobody's row out of reach.
    g.page = MAP, g.row = 0;
    int rows = mapRows(&g);
    for (int i = 1; i <= rows; i++) {
        press(DOWN);
        assert(g.page == MAP && g.row == i % rows && (i == rows) == (mapSpot(&g, g.row) < 0));
    }
    // L and R turn to the next place without anybody moving.
    openFarMap(&g);
    g.far.at = MAP_VALE;
    press(X);
    for (int i = 0; i < FAR_STOPS * 2; i++) {
        press(i < FAR_STOPS ? R : L);
        assert(g.page == MAP && g.far.look == farStops[g.far.at].area + 1 && g.p.area == KINGS_REST);
    }
    press(SELECT);
    assert(g.page == PLAY && !g.far.look);

    // Each story's star, at the start of each of the later chapters.
    int asked = 0;
    stepsAgree((Save){.hp = 100, .z = -27, .tea = 2}, &stories);
    p.again = 0;
    // The star moves indoors on entering, then across regions for the two
    // other teachers. Check every lesson order and each missing catch.
    assert(schoolOpen(&p) && !p.school);
    stepsAgree(p, &stories);
    p.school = ENTERED_GLASS;
    stepsAgree(p, &stories);
    waysFromEverywhere(p, &asked);
    for (int lessons = 0; lessons <= SCHOOL_LESSONS; lessons += TUB_LESSON) {
        p.school = ENTERED_GLASS | MET_CRESS | lessons;
        stepsAgree(p, &stories);
        waysFromEverywhere(p, &asked);
    }
    for (int n = 1; n <= 3; n++) {
        p.school |= OPEN_RUN << (n - 1);
        stepsAgree(p, &stories);
        waysFromEverywhere(p, &asked);
    }
    p.school |= WILLOW_ROOTS;
    stepsAgree(p, &stories);
    waysFromEverywhere(p, &asked);
    p.school = 0;
    static const unsigned gap[] = {STARS_UP * 2 - 1, STARS_UP - 1, (HEARD_COUNT * 2 - 1) | FOUND_SNEEZER | FOUND_HIGH | RAN_OFF, (HEARD_COUNT * 2 - 1) | FOUND_SNEEZER, HEARD_COUNT * 2 - 1, MET_NOUGHT * 2 - 1,
                                   ON_ISLE * 2 - 1, LIT_HOMEWARD * 2 - 1, ASKED_YARA | LAMP_BITS, ASKED_YARA | GOT_RING | GOT_GLASS, ASKED_YARA | GOT_WICK, ASKED_YARA, 0};
    static const unsigned pot[] = {FOUND_FIFTH * 2 - 1, SHEEP_HOME * 2 - 1, MET_MIZZLE * 2 - 1, SAW_HALFWAY * 2 - 1, ABOARD_POT * 2 - 1, KETTLE_ON * 2 - 1, KETTLE_ON - 1,
                                   ASKED_POT | GOT_SPARK | GOT_TEA_LEAF, ASKED_POT | ALL_TEA, ASKED_POT, 0};
    static const unsigned sea[] = {FOUND_SIXTH | (SAW_HIGH_TIDE * 2 - 1), SAW_HIGH_TIDE * 2 - 1, RAIN_TUNE * 2 - 1, HEARD_DRIPS * 2 - 1, GOT_BROLLY * 2 - 1, SAW_DRIP_END * 2 - 1, ASKED_WAVE, 0};
    static const unsigned bells[] = {(IN_LINE * 2 - 1) | FOUND_SEVENTH, (IN_LINE * 2 - 1) | SAW_HEADWIND | HAS_NOTE, IN_LINE * 2 - 1, MET_THIMBLE * 2 - 1, SAW_DAWDLE * 2 - 1, ASKED_BELL, 0};
    static const unsigned over[] = {(SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH, (SAW_TOPSIDE * 2 - 1) | SAW_CHANDELIER | HAS_WALTZ, SAW_TOPSIDE * 2 - 1, SAID_HELLO * 2 - 1, MET_OVERHEAD * 2 - 1, SAW_TOPSY * 2 - 1, ASKED_TOPSY, 0};
    static const unsigned um[] = {(SAW_CUPBOARD * 2 - 1) | FOUND_NINTH, (SAW_CUPBOARD * 2 - 1) | SAW_BUNNY | HAS_LABEL, SAW_CUPBOARD * 2 - 1, CAKES_BACK * 2 - 1, (MET_WHATSERNAME * 2 - 1) | TRAINS_BACK, MET_WHATSERNAME * 2 - 1, SAW_UM * 2 - 1, ASKED_UM, 0};
    p.wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP;
    p.playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP;
    p.topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP;
    static const unsigned skyful[] = {ASKED_SKY | ALL_INVITED | SAW_DARK | HID_WELL | COUNTED_TEN, ASKED_SKY | ALL_INVITED | SAW_DARK | HID_WELL, ASKED_SKY | ALL_INVITED | SAW_DARK | SAW_SHUSH | HAS_WORD, ASKED_SKY | ALL_INVITED | SAW_DARK, ASKED_SKY | ALL_INVITED, ASKED_SKY | 15 * INVITED, ASKED_SKY | 7 * INVITED, ASKED_SKY | 3 * INVITED, ASKED_SKY | INVITED, ASKED_SKY, 0};
    p.um = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP;
    p.us[0] = p.us[1] = 0;
    for (int i = 0; i < COUNT(skyful); i++)
        p.skyful = skyful[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    for (int i = 0; i < COUNT(um); i++)
        p.um = um[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    for (int i = 0; i < COUNT(over); i++)
        p.topsy = over[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    for (int i = 0; i < COUNT(bells); i++)
        p.playtime = bells[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    for (int i = 0; i < COUNT(sea); i++)
        p.wave = sea[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    for (int i = 0; i < COUNT(pot); i++)
        p.teapot = pot[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    for (int i = 0; i < COUNT(gap); i++)
        p.isles = gap[i], stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    p.table = 0, memset(p.news, 0, sizeof p.news), stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    p.city = 0, stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    p.coast = 0, stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    p.deep = 0, stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    p.ember = 0, stepsAgree(p, &stories), waysFromEverywhere(p, &asked);
    printf("PASS %d named places, %d ways that go where they say %d stars and directions asked for %d times\n", spots, ways, stories, asked);
}
