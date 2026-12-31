#include "conversations.h"
#include "challenges.h"
#include "room.h"
#include <string.h>

// Everything on a local map that has a name: the ways out, the people, and then
// the things. They're the same sites, with the same names, as the A prompt.

// The rooms the route finder knows. The small ones under Hearthvale have one
// way out each, and their own stories to point at it.
bool routed(int area) {
    return outside(area) || area >= OWLHOLD;
}
// What stands there today, whether or not anybody is near it.
bool siteStands(const Game *g, int i) {
    if (i == EAST_BARRICADE || i == STANDING_BLADE)
        return true;
    if (i == BEST_CAP || i == ENSIGN_TICK)
        return rivalReady(&g->p) && !g->parade.active;
    if (i >= FIRST_MILE)
        return !rowing(g);
    if (i == POND_LINE)
        return cottageOpen(&g->p, i) && !rowing(g);
    if (i >= GOOSE_TABLE && i <= ROADHOUSE_BOX)
        return lettersOpen(&g->p) && !rowing(g);
    if (i >= TURN_WAYSIDE && i <= TURN_BARROW)
        return turnStops(&g->p, i) && !rowing(g);
    if (i == KETTLE_LIGHT || i == BELLWATER_LIGHT)
        return lightOpen(&g->p) && !rowing(g);
    if (i == SOUP_CART)
        return yardOpen(&g->p);
    if (i >= DROVE_SIGN)
        return i < SITES && !rowing(g);
    if (i >= DUCK_PRESS)
        return !rowing(g) && lidStands(&g->p, i);
    if (i >= JEMIMA_CART)
        return !rowing(g) && wheelStands(g, i);
    const Save *p = &g->p;
    if ((i == NIGHT_SHUTTER && !(p->keeper & COURT_SIGNAL)) ||
        (i >= WATER_SIGHT && i <= POST_SIGHT && !(p->printer & BORROWED_GLASS)) ||
        (i == COURT_LIFT && !(p->keeper & LIFT_OPEN)) || (i >= MOON_SOCKET && i <= SUN_SOCKET) ||
        (i == WELL_GATE && unbound(p) < FREE_WINGS) || (i == BLUE_JUG && !invitedInside(p)) ||
        (i >= APPLE_RED && i <= APPLE_GREEN && (p->apples & (1 << (i - APPLE_RED)))) ||
        (i == CHEST && (p->flags & FOUND)) || (i >= SUN && i <= STAR && p->puzzle == 3) ||
        (i >= HERB1 && i <= HERB4 && (p->picked & (1 << (i - HERB1)))))
        return false;
    if (isSalvage(i) && (!findReady(p, i) || findEmpty(p, i)))
        return false;
    if (i >= CRYPT_DOOR && i <= CLASP_STAND && !cryptOpen(p, i))
        return false;
    if (i >= FROST_TUB && !(frostOpen(p, i) && briarOpen(p, i) && wildOpen(p, i) && courtOpen(p, i) && innOpen(p, i) && emberOpen(p, i) &&
                            deepOpen(p, i) && coastOpen(p, i) && cityOpen(p, i) && tableOpen(p, i) && againOpen(p, i) && homesOpen(p, i) && cottageOpen(p, i) && companyOpen(p, i) && clubOpen(p, i)))
        return false;
    if (i == IVI_FRAMES && !framesOpen(p))
        return false;
    if (i >= BIG_DOOR && i < STIR_POT && !petsOpen(p, i))
        return false;
    if (i >= FATHOM && i < SHOW_JUDGE && !tackleOpen(p, i))
        return false;
    if (i >= IZZY_BARR && i < BIG_DOOR && !skyOpen(p, i))
        return false;
    if (i >= ODD_PLACE && i < IZZY_BARR && !troveOpen(p, i))
        return false;
    if (i >= SNUG_DOOR && i <= SNUG_GUEST)
        return snugOpen(p, i);
    if (i >= SECOND_BOOK && i <= HOLLOW_LAST)
        return hollowOpen(p, i);
    if (i == BOTTOM_DRAWER || i == DADS_HAT)
        return threadsOpen(p, i);
    if (onStage(g, i)) // Not in the middle of a song
        return false;
    if (i >= YEAR_WHEEL && i <= YEAR_LAST)
        return yearOpen(g, i);
    if (i == BOOK_STAND_SITE)
        return placedAt(p, BOOK_STAND);
    if (i >= OSIER_STEPS && i <= NELLS_WINDOW)
        return osierOpen(p, i) && lakeWithin(g, i);
    if (i >= TEA_BALL && i <= HALF_HUT)
        return teapotOpen(p, i);
    if (i >= SEA_POT && i <= PLUG_CHEST)
        return seaOpen(p, i);
    if (i >= PLAY_POT && i <= LOST_CHEST)
        return playSiteOpen(p, i);
    if (i >= TOPSY_POT && i <= CLOAK_BOX)
        return topsySiteOpen(p, i);
    if (i >= UM_POT && i <= BUTTON_TIN)
        return umSiteOpen(p, i);
    if (i >= DARK_GAP && i <= HUSH_JAR)
        return skyfulSiteOpen(p, i);
    if (i >= DAY_OUT && i <= SUPPER_GUEST)
        return heardSiteOpen(p, i);
    if (i >= WEST_FLUE)
        return !rowing(g) && palaceOpen(p) && (i != BREAD_STOOL || (p->palace & FAMILY_FIRE));
    if (i >= RELAY_STEPS)
        return !rowing(g) && audienceOpen(p) &&
               (i != VESKA || veskaAnswer(p->audience) != SEALED_REPLY || (p->audience & OATH_MADE));
    if (i >= IRON_STAIR)
        return !rowing(g) && (i <= WASH_LINE ? debtOpen(p) : furnaceOpen(p));
    if (i >= KILN_GATE)
        return !rowing(g) && (i == KILN_GATE ? ashOpen(p) : debtOpen(p));
    if (i > HIGH_MILE)
        return !rowing(g) && greyOpen(p);
    if (i >= WHITE_ARCH)
        return !rowing(g) && ashOpen(p);
    if (i >= PEAR_DOOR)
        return !rowing(g) && supperOpen(p);
    if (i >= THREAD_TIN)
        return !rowing(g) && sleeveOpen(p);
    if (i >= STEP_HORN)
        return !rowing(g) && farstepOpen(p);
    if (i >= TOWN_FLAG)
        return !rowing(g) && quayOpen(p);
    if (i >= SAND_CHART)
        return !rowing(g) && sandOpen(p);
    if (i >= RAIN_PASSAGE)
        return !rowing(g) && rainOpen(p);
    if (i >= SALT_TENDER && i <= BUILDERS)
        return !rowing(g) && voyageOpen(p);
    if (i >= TIN_SALT && i <= TIN_ECHO)
        return !rowing(g) && thursdaySite(p, i);
    if (i == HAMMER_TREAD)
        return hammerOpen(p);
    if (i >= SEED_DOOR)
        return !rowing(g) && schoolSite(p, i);
    if (i >= DIVER_JETTY)
        return !rowing(g) && curtainSite(p, i);
    if (i >= COLD_CUP)
        return thirdSite(p, i);
    if (i >= BRAID_RACK)
        return braidSite(p, i);
    if (i >= YARD_GATE)
        return i <= YARD_CARVING && yardOpen(p);
    if (i >= WEST_DOOR)
        return minuteSite(p, i);
    if (i >= RIVER_CASE)
        return riverSite(p, i);
    if (i >= ROOST_DOOR)
        return roostSiteOpen(p, i);
    if (i >= LOFT_OUT)
        return loftSiteOpen(p, i);
    if (i >= WIND_BOARD && i <= WIND_END)
        return windSiteOpen(p, i);
    if (i >= KIND_SIT && i <= KIND_END)
        return kindSiteOpen(p, i);
    if (i >= WARM_RIDE && i <= WARM_END)
        return warmSiteOpen(p, i);
    if (i >= OFFICE_DOOR && i <= POST_END)
        return postSiteOpen(p, i);
    if (i >= HILL_STILE && i <= HILL_END)
        return hillSiteOpen(p, i);
    if (i == LANE_GATE)
        return p->flags & DEED;
    if (i >= VISITOR_CHAIR && !chairOut(p, i - VISITOR_CHAIR))
        return false;
    if (i >= HOMEWARD_LAMP && i < VISITOR_CHAIR && !islesOpen(p, i))
        return false;
    if (i >= GULLY_GATE && i < ODD_PLACE && !gullyOpen(p, i))
        return false;
    if (i >= CHOIR_STEPS && i <= OAR_RACK && !choirOpen(p, i))
        return false;
    if (i >= DOTS_LOG && i <= STEP_LINE && !trackSiteOpen(p, i))
        return false;
    const Forage *f = sourceAt(i);
    return !(f && (p->harvest & f->bit));
}

static int firstDoor(int from, int to) {
    if (from == to)
        return -1;
    const Task *t = areaWay(from, to);
    return t && (unsigned)t->site < SITES && sites[t->site].area == from ? t->site : -1;
}
// The next area through a door. Of everywhere that door is on the way to, it's
// the one that nowhere else has to go back through.
int wayTo(int site) {
    if (site == TURN_WAYSIDE || site == TURN_RIVERSIDE)
        return HARES_TURN;
    if (site == TURN_HOME || site == TURN_FALLS)
        return site == TURN_HOME ? FIELD : BELLWATER;
    if (site == SLATE_ARCH || site == SLATE_EXIT)
        return site == SLATE_ARCH ? TOLL_CUT : FIELD;
    if (site == DROVE_SIGN || site == DROVE_OUT)
        return site == DROVE_SIGN ? TOOTH_GAP : FIELD;
    static short led[SITES]; // Two more than the answer
    if ((unsigned)site >= SITES || site == COTTAGE) // Your own front door is just your own front door
        return -1;
    // The cable opens from above. The normal route takes the stairs,
    // so neither landing can be inferred from its first step.
    if (site == PALACE_LIFT || site == PALACE_DOWN)
        return site == PALACE_LIFT ? WINTER_TABLE : WINTER_COURT;
    if (site == ROSE_UP)
        return GLASS_ABBEY;
    if (site == ROSE_DOWN)
        return SOUNDING_WELL;
    // An upper stair and two moving hatches share the same landing.
    // The lift only runs after the first descent through the lower works.
    if (site == VALVE_WEST || site == VALVE_EAST || site == REED_UP || site == WOOD_STAIR)
        return BIRCH_LOFT;
    if (site == HATCH_WEST || site == HATCH_EAST || site == CHUTE_HOME || site == WOOD_DOWN ||
        site == MILE_HATCH)
        return BELLOWS_HALL;
    if (site == REED_DROP || site == LETTER_LIFT)
        return REED_VAULT;
    // The village and inn share a map. The inn itself isn't a routed
    // destination, so looking through it would label its front door
    // as the yard. Each of these doors leads exactly one room away.
    if (site == DOOR || site == PEAR_OUT)
        return INN;
    if (site == RETURN || site == PEAR_DOOR)
        return site == RETURN ? FIELD : PEAR_YARD;
    // Two cloud rooms share the same ride up. The reverse path no
    // longer identifies either door uniquely. The chute is a shortcut.
    if (site == AIRING_OUT || site == LOFT_OUT)
        return HOP_HILL;
    if (site == AWNING_STAIR || site == LAMP_STAIR)
        return site == AWNING_STAIR ? UNDERGLASS : SUNDRIFT;
    if (site == LOFT_CHUTE || site == CHUTE_BACK)
        return site == LOFT_CHUTE ? AIRING : REED_LOFT;
    if (site == ATTIC_DOWN || site == CELLAR_OUT) // The needle goes on outside. The ladder doesn't.
        return HOME;
    if (site == HALF_POT || site == POT_WHEEL) // It goes over the top of the room it's in
        return site == HALF_POT ? STARLESS : HALFWAY;
    if (site == SEA_POT || site == PLAY_POT || site == TOPSY_POT || site == UM_POT)
        return STARLESS;
    if (site == DARK_GAP || site == DARK_OUT)
        return site == DARK_GAP ? DARK_BIT : STARLESS;
    if (site == CUPBOARD_DOOR || site == CUPBOARD_OUT)
        return site == CUPBOARD_DOOR ? BACK_CUPBOARD : UM;
    if (site == TURN_OVER || site == TURN_BACK)
        return site == TURN_OVER ? TOPSIDE : TOPSY;
    if (site == SCHOOL_DOOR || site == HALLWAY_OUT)
        return site == SCHOOL_DOOR ? LONG_HALLWAY : DAWDLE;
    if (site == WATERSPOUT || site == SPOUT_DOWN)
        return site == WATERSPOUT ? HIGH_TIDE : DRIP_END;
    if (led[site])
        return led[site] - 2;
    int from = sites[site].area, found = -1;
    const Gate *arch = gateAt(site);
    if (arch)
        found = sites[arch->other].area;
    // A workshop, a teacher and a door in the same room have the
    // same routes out. Compute the first step to each destination
    // once for this origin. These are static roads, never availability.
    static int origin = -1;
    static int doors[AREAS];
    bool inspect = found < 0 && routed(from);
    if (inspect && origin != from) {
        for (int a = 0; a < AREAS; ++a)
            doors[a] = routed(a) ? firstDoor(from, a) : -1;
        origin = from;
    }
    for (int a = 0; inspect && a < AREAS && found < 0; a++) {
        if (doors[a] != site)
            continue;
        int home = firstDoor(a, from);
        bool nearest = home >= 0;
        for (int b = 0; b < AREAS && nearest; b++)
            if (b != a && doors[b] == site)
                nearest = firstDoor(a, b) != home;
        if (nearest)
            found = a;
    }
    led[site] = found + 2;
    return found;
}

static int kindOf(int site) {
    if (site >= JEMIMA_CART)
        return site == JEMIMA_CART || site == BUCKET_STALL ? SPOT_PERSON : SPOT_THING;
    if (site >= IRON_STAIR && site <= COOL_ROOT)
        return site == MALKA || site == RUSK_PORTER ? SPOT_PERSON : wayTo(site) >= 0 ? SPOT_WAY : SPOT_THING;
    if (site >= KILN_GATE && site <= ROSE_UP)
        return site == SIVREN || site == MINCE ? SPOT_PERSON : wayTo(site) >= 0 ? SPOT_WAY : SPOT_THING;
    if (site >= HIGH_MILE && site <= CHUTE_HOME)
        return site == PELLEN || site == NERIS ? SPOT_PERSON :
               site == MARTEN_GATE || wayTo(site) >= 0 ? SPOT_WAY : SPOT_THING;
    return wayTo(site) >= 0 || strstr(sites[site].name, "Danger") ? SPOT_WAY : strstr(sites[site].name, "  /  ") ? SPOT_PERSON : SPOT_THING;
}
// A landscape keeps its own list of discoveries, and says nothing about the
// ones nobody has made yet. Only its roads and its people are added to that.
static int paperOf(const Save *p) { // The inn and the cottage are drawn on the village
    return p->area == INN || p->area == HOME ? FIELD : p->area;
}
int spotList(const Game *g, short *ids) {
    int area = paperOf(&g->p), n = 0;
    if (area == KITE_SEA || area == TRAINING)
        return 0;
    // The first visit must not classify every door in the world.
    // localSites keeps the old order, including possible visitors.
    // Position, story gates and harvests still come from this traveler.
    int count;
    const uint16_t *here = localSites(area, &count);
    // The village puts its newest neighbors first and keeps the ways out last.
    for (int turn = SPOT_WAY; turn <= SPOT_THING; turn++)
        for (int j = 0; j < count && n < SPOTS_MAX; j++) {
            int i = here[j];
            if (!*sites[i].name || liveSite(g, i).area != area)
                continue;
            int kind = area == FIELD && turn < SPOT_THING ? SPOT_PERSON - turn : turn;
            // The bell is as good as a neighbor.
            int is = area == FIELD && i >= WAYBELL && i <= WAYBELL_LAST ? SPOT_PERSON : kindOf(i);
            if (is != kind || !siteStands(g, i) ||
                (area == FIELD && (wayTo(i) < 0 || kind != SPOT_WAY) && !(i >= JUNIPER && kind == SPOT_PERSON) && (i < WAYBELL || i > WAYBELL_LAST)) || (outside(area) && kind == SPOT_THING && i < WAYBELL))
                continue;
            bool listed = false;
            for (int k = 0; k < nlandmarks && outside(area); k++)
                listed |= landmarks[k].site == i && visibleMark(&g->p, k);
            if (!listed)
                ids[n++] = i;
        }
    return n;
}
static int marksHere(const Game *g) {
    return outside(paperOf(&g->p)) ? discovered(&g->p) : 0;
}
int mapRows(const Game *g) {
    short ids[SPOTS_MAX];
    return 1 + marksHere(g) + spotList(g, ids);
}
// Rows after the landscape's own discoveries. Row 0 is always the traveler.
int mapSpot(const Game *g, int row) {
    short ids[SPOTS_MAX];
    int k = row - 1 - marksHere(g);
    return k >= 0 && k < spotList(g, ids) ? ids[k] : -1;
}
const char *spotKind(int site) {
    if (strstr(sites[site].name, "Danger"))
        return "Only if you want to";
    if (site == WIND_BOARD)
        return "Dragon flights";
    int to = wayTo(site);
    return to >= 0 ? places[to].name : "";
}

int spotArea(const Game *g) {
    int spy = spyPin(g);
    if (spy >= 0)
        return outings[spy].area;
    int site = spotPin(g);
    return site == WALK_MATE ? mateArea(&g->p, site) : liveSite(g, site).area;
}
void followSpot(Game *g, int site) {
    pinDirection(g, SITE_PIN - site);
}
// An on-foot errand can still be marked from the water and vice versa.
// Keep the destination through the move to or from the nearest jetty.
static bool changeBoat(const Game *g, int site) {
    return g->p.area == OSIER_TOWN && site != ROW_BOAT &&
           rowing(g) != (site >= SWAN_FEATHER && site < SUNK_ROOF + SUNK_ROOFS);
}
const Task *spotTask(const Game *g) {
    static Task there;
    int spy = spyPin(g);
    if (spy >= 0)
        return g->p.area == outings[spy].area ? spyTask(g, spy) : NULL;
    int site = spotPin(g);
    if (!g->pin && g->arrived && g->arrived == g->target + 1)
        site = g->target;
    if (site < 0)
        return NULL;
    Site here = liveSite(g, site);
    if (site == WALK_MATE && g->p.riding) {
        there = (Task){0, site, "B   Dismount to talk"};
        return &there;
    }
    if (here.area != g->p.area)
        return NULL;
    if (changeBoat(g, site)) {
        site = ROW_BOAT;
        here = liveSite(g, site);
    }
    there = (Task){0, site, here.name};
    return &there;
}
void reachSpot(Game *g) {
    if (spyPin(g) >= 0)
        return; // bustle knows when we've seen it
    int site = spotPin(g);
    if (site < 0 || liveSite(g, site).area != g->p.area)
        return;
    if (site == WALK_MATE && g->p.riding)
        return;
    // Keep her name over the rock until the first hello. A finished
    // coast story otherwise points back through the gap as she comes into reach.
    if (onStage(g, site) || (site == ANDARNA && !metPet(&g->p, ANDARNA_PET)))
        return;
    if ((site == HUNT_BOOK && (huntBookDue(&g->p) || g->p.huntPay)) ||
        (site == HEAP && gullySettled(&g->p) && !gullyDone(&g->p)))
        return;
    if (changeBoat(g, site) && osierOpen(&g->p, site))
        return;
    // The marker is spent. Keep its name while the A prompt is up,
    // instead of sending someone who paused to read straight back out.
    if (!siteStands(g, site))
        g->pin = 0;
    else if (g->target == site) {
        g->arrived = site + 1;
        g->pin = 0;
    }
}

// Where a story carries on, however many doors away that is. Each step asks
// the story what to do next, as though the traveler had got that far.
const Task *journeysEnd(const Game *g, int quest, int *area) {
    if (completed(&g->p, quest))
        return NULL;
    Game *walker = (Game *)g;
    int home = g->p.area, at = FIELD;
    const Task *t = NULL;
    bool seen[AREAS] = {[FIELD] = true}; // A story nobody has begun can point back the way it came
    for (int doors = 0; doors < AREAS; doors++) {
        walker->p.area = at;
        t = questStep(g, quest);
        int next = t && (unsigned)t->site < SITES && sites[t->site].area == at ? wayTo(t->site) : -1;
        // The local village map ends at the front door. A story can go
        // through the cottage to the yard, the hill and the post road.
        if (t && quest >= Q_POST && laterStory(quest)->open(&g->p)) {
            const Task *job = &laterStory(quest)->chapter(&g->p)->task;
            if (t->site == job->site)
                break;
            if (at == FIELD && t->site == COTTAGE)
                next = HOME;
            if (at == HOME && t->site == BIG_DOOR)
                next = BIG_ROOM;
            // The same flight board serves both cloud rooms.
            if (at == HOP_HILL && t->site == WIND_BOARD && (unsigned)job->site < SITES) {
                int dest = sites[job->site].area;
                if (dest == REED_LOFT || dest == AIRING)
                    next = dest;
            }
        }
        if ((quest == Q_WAVE || quest == Q_PLAY || quest == Q_TOPSY || quest == Q_UM || quest == Q_SKYFUL) && next >= 0) { // A spoon goes wherever it's asked, and the waterspout can be the whole point
            const Task *own = quest == Q_SKYFUL ? &skyfulChapter(&g->p)->task : quest == Q_UM ? &umChapter(&g->p)->task : quest == Q_TOPSY ? &topsyChapter(&g->p)->task : quest == Q_PLAY ? &playChapter(&g->p)->task : &seaChapter(&g->p)->task;
            if (t->site == own->site)
                break;
            int spoon = potToward(t->site, sites[own->site].area);
            next = spoon >= 0 ? spoon : next;
        }
        if (next < 0 || seen[next])
            break;
        seen[at = next] = true;
    }
    walker->p.area = home;
    *area = at;
    return t;
}

void markSpot(Game *g, int site) {
    followSpot(g, site);
    g->sound = CHIME;
    note(g, "The needle knows the way");
}
// A place's own map, read from the world map without going there.
void lookCloser(Game *g, int area) {
    g->far.look = area + 1;
    g->page = MAP;
    g->row = 0;
    g->notice = 0;
    // This page temporarily covers the local sheet, people or atlas.
    // Keep the original position, zoom, list and unplaced flag until A.
    g->sound = RUSTLE;
}
static int spotThere(Game *g, int row) {
    int id = mapLandmark(&g->p, row);
    return id >= 0 ? landmarks[id].site : mapSpot(g, row);
}
void lookInput(Game *g, unsigned h) {
    int home = g->p.area, there = g->far.look - 1;
    if (h & (B | START | SELECT)) {
        g->far.look = 0;
        g->page = h & SELECT ? PLAY : FAR_MAP;
        if (g->page == PLAY)
            g->desk.mode = ATLAS_CLOSED;
        g->sound = RUSTLE;
        return;
    }
    if (h & (L | R)) { // The next place anybody has been
        do
            g->far.at = (g->far.at + (h & L ? FAR_STOPS - 1 : 1)) % FAR_STOPS;
        while (farState(&g->p, g->far.at) != PLACE_BEEN);
        lookCloser(g, farStops[g->far.at].area);
        return;
    }
    int d = !!(h & DOWN) - !!(h & UP);
    g->p.area = there;
    int rows = mapRows(g);
    g->row = (g->row + rows + d) % rows;
    int site = spotThere(g, g->row);
    g->p.area = home;
    if (!(h & A))
        return;
    g->far.look = 0;
    g->page = PLAY;
    g->desk.mode = ATLAS_CLOSED;
    if (site >= 0)
        markSpot(g, site);
    else if (pinnedStop(g) == g->far.at)
        note(g, "Following your pin");
    else if (farStopOf(home) == g->far.at)
        note(g, "You're already here");
    else {
        followArea(g, there);
        g->sound = CHIME;
        note(g, "The needle knows the way");
    }
}
