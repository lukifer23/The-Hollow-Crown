#include "compass.h"
#include "memories.h"
#include "challenges.h"
#include "friends.h"
#include "conversations.h"
static const Task steps[][4] = {{{FAVOR, SHEPHERD, "Bring a bloom to Len"},
                                 {REED, BURROW, "Reed, west of the fishing spot"},
                                 {BEACON, LANTERN, "Relight the flood lantern"},
                                 {0, -1, "Rest near the bell to heal"}}};
const Task arc[] = {
    {HEARD, KEEPER, "Find Orrin by the bell"}, {ARMED, SMITH, "Ask Talla for weapons"},
    {PRINTS, TRACK, "Study the glass tracks"}, {WOOD, -2, "Face the stone hound"},
    {OPEN, TOWER, "Enter the watchtower"},     {BOSS, TOWER, "Return to the brass keeper"},
    {HATCH, TOWER, "Find the nest below"},     {PAID, KEEPER, "Bring the news to Orrin"},
    {DEED, COTTAGE, "Claim your cottage"},     {0, -1, "Explore Hearthvale"}};
const char *questTitle(int i) {
    static const char *const titles[QUEST_COUNT] = {
        [Q_BELL] = "The Bell That Rang at Dawn", [Q_LAMP] = "The Lamp and the Hare",
        [Q_SCORE] = "A Song for the Mountain",   [Q_ROAD] = "The Last Patrol",
        [Q_RIDE] = "A Shadow for Rowan",         [Q_WILD] = "Four Pages for Ivi",
        [Q_RIVER] = "When the River Climbs",     [Q_LEDGER] = "Five Hours of Dawn",
        [Q_FEN] = "The Feather Guard",           [Q_RIME] = "Three Little Suns",
        [Q_SKY] = "Letters from the Night",      [Q_SIGNALS] = "The Sunstring Trail",
        [Q_QUILT] = "A Quilt of Voices",         [Q_ROOTS] = "A Light at Every Door",
        [Q_PETALS] = "A Letter to Yesterday",    [Q_VANISHED] = "The Road That Vanished",
        [Q_WORKS] = "The Forgotten Waterworks",  [Q_FLEET] = "Seven Sails for Nell",
        [Q_WINDOW] = "The Eighth Window",        [Q_GARLAND] = "The Twelfth Ring",
        [Q_SHEEP] = "A Hill of Pink Sheep",      [Q_TABLE] = "A Place at the Table",
        [Q_CABLE] = "When the Wire Sang",        [Q_TERN] = "A Light to Follow",
        [Q_POTS] = "A House with Legs",          [Q_WINGS] = "The Shadow Shepherd",
        [Q_SHADOW] = "The Right to Refuse",      [Q_TOR] = "Tor's Window",
        [Q_VESPER] = "The Hour They Kept",       [Q_ORBITS] = "A Sky to Share",
        [Q_CART] = "Wake Me at the Barley",      [Q_AMBER] = "The Amber Caravan",
        [Q_BASKET] = "A Bed for Six Feet",       [Q_LISTENER] = "An Ear to the Ground",
        [Q_PRINTER] = "A Pocketful of Sky",      [Q_KNOCK] = "The Second Knock",
        [Q_LIGHT] = "Leave a Light On",      [Q_WATERBELL] = "The Bell in the Water",
        [Q_TRACKS] = "Nobody Trod on Anybody", [Q_KEEPER] = "The Keeper Under the Water",
        [Q_EMBER] = "A Splinter in the Mountain",
        [Q_DEEP] = "Somebody Singing Low",
        [Q_COAST] = "Whose Chair Is It?",
        [Q_CITY] = "Letter Forty-Two",
        [Q_MEETING] = "Room for One More",
        [Q_STARS] = "Ready or Not",
        [Q_TEAPOT] = "The Flying Teapot",
        [Q_WAVE] = "The Sea That Fell Up",
        [Q_PLAY] = "The Longest Playtime",
        [Q_TOPSY] = "The Other Way Up",
        [Q_UM] = "On the Tip of My Tongue",
        [Q_SKYFUL] = "Here I Come",
        [Q_POST] = "The Old Post Roads",
        [Q_WARM] = "Warm Rock",
        [Q_KINDS] = "Six Kinds of Dragon",
        [Q_WINDS] = "Wings and Weather",
        [Q_AUDIENCE] = "The Audience",
        [Q_WHEEL] = "The Wheel That Went Ahead",
        [Q_TEETH] = "The Tooth Gate",
        [Q_DRIVER] = "The Driver's Supper",
        [Q_ADDRESS] = "What the Bees Ordered",
        [Q_TURN] = "The Long Way Home",
        [Q_POSTSCRIPT] = "All Roads Lead Somewhere",
        [Q_RUFUS] = "A Light for Rufus",
        [Q_LAST_CART] = "The Last Cart",
        [Q_BUTTON] = "The Button Ferry",
        [Q_LID] = "One More Setting",
        [Q_WATCHFIRE] = "The Last Watchfire",
        [Q_WINTER] = "The House of Winter",
        [Q_FURNACE] = "The First Furnace",
        [Q_DEBT] = "The debt of bells",
        [Q_BELLOWS] = "The road that breathes",
        [Q_ASHBANK] = "The bread that wouldn't rise",
        [Q_SUPPER] = "Home by supper",
        [Q_SLEEVE] = "Threads together",
        [Q_FARSTEP] = "One tree behind",
        [Q_TRESTLE] = "Two doors down",
        [Q_SUNDRIFT] = "The minute garden",
        [Q_TALLRAIN] = "The map that rang",
        [Q_VOYAGE] = "A ship with a kitchen",
        [Q_THURSDAY] = "The traveling fair",
        [Q_HAMMER] = "The second hammer",
        [Q_SCHOOL] = "Three Schools of Magic",
        [Q_CURTAIN] = "The last seat",
        [Q_THIRD] = "The third cup",
        [Q_POCKETS] = "Pockets, come home",
        [Q_TRIALS] = "The other end",
        [Q_MINUTE] = "Five to Midnight",
        [Q_CASE] = "The River in a Box",
        [Q_NIGHT] = "All the Post Delivered",
        [Q_ROOST] = "A Roost at Home",
        [Q_CROSS] = "Crosswinds",
        [Q_PEAK] = "The Grumbling Peak"};
    return titles[i];
}

static const Task tieBoat = {0, ROW_BOAT, "Tie up by the boards"};

static const Task retreat = {0, EXIT, "Climb to daylight"};

static const Task *throughTurn(const Game *g, int quest) {
    const Save *p = &g->p;
    const Task *local = quest == Q_POSTSCRIPT ? letterTask(p, quest) : turnTask(p, quest);
    if (local)
        return local;
    // One exit until signed. Afterwards, a different active story
    // takes the gate on its way. Leave the selected story alone.
    int area;
    if ((p->turn & PUBLIC_WAY) && quest != Q_TURN && journeysEnd(g, quest, &area) && area != HARES_TURN)
        return roadTo(HARES_TURN, area);
    return postRoadBack(p);
}

const Task *valleyStep(const Save *p, int quest) {
    const Task *t = quest ? steps[0] : arc;
    while (t->flag && (p->flags & t->flag))
        t++;
    return t;
}

static const Task *storyStep(const Game *g, int quest) {

    static const Task stones[] = {{0, MOON, "Read the three stones"},
                                  {0, STAR, "Find the next light"},
                                  {0, SUN, "Find the last light"}};
    static const Task keeper = {0, -7, "Defeat the brass keeper"};
    static const Task hatch = {HATCH, NEST, "Listen to the nest"};
    static const Task doors[] = {{0, RETURN, "Leave the inn"}, {0, LEAVE, "Leave your cottage"}};
    static const Task bloom = {0, -3, "Gather a starbloom"};
    const Save *p = &g->p;
    // Off the lane, keep other stories on the way back to town. Only an
    // unfinished local errand may lead to a pipe or a gate in the pasture.
    if (p->area == HARES_TURN)
        return throughTurn(g, quest);
    if (p->area == TOLL_CUT) {
        const Task *here = slateTask(p, quest);
        return here ? here : roadTo(TOLL_CUT, FIELD);
    }
    if (p->area == TOOTH_GAP) {
        const Task *local = droveTask(p, quest);
        return local ? local : roadTo(TOOTH_GAP, FIELD);
    }
    if (quest >= Q_POST)
        quest = laterFirst(p, quest);
    // A finished chapter can still describe a repeat visit. Its old
    // destination is no longer a job, even when viewed from another region.
    if (quest == Q_SKYFUL && skyfulNow(g)) // Shh
        return &skyfulNow(g)->task;
    if (quest == Q_UM && umNow(g)) // The next card, or the next box
        return umNow(g);
    if (quest == Q_PLAY && playNow(g))
        return playNow(g);
    if (quest == Q_TOPSY && topsyNow(g)) // The next course, or the next lantern
        return topsyNow(g);
    static const Task finished = {0, -1, "Quest complete"};
    if (outside(p->area) && completed(p, quest))
        return &finished;
    if (p->area == BRIAR) // No story lives in there. The way out is always the answer.
        return roadTo(BRIAR, FIELD);
    if (p->area == THORNWILD)
        return huntTask(p);
    // A local errand starts at either fire. Its thread unwinds on
    // departure. The letter, once caught, survives the walk to Pellen.
    if (quest == Q_WATCHFIRE && p->area == GREY_MILE) {
        static const Task post[] = {{0, GHOST_KETTLE, "Catch it at the kettle"},
                                    {0, BRAZIER, "Catch it at the fire"},
                                    {0, PELLEN, "Tell Pellen"}};
        if (g->grey.thread)
            return post + (g->grey.spool == GHOST_KETTLE);
        if ((p->watchfire & LETTER_LANDED) && !(p->watchfire & SOCKS_SENT))
            return post + 2;
    }
    if (quest == Q_WATCHFIRE && practiceOpen(p) && !completed(p, quest) &&
        (inPalace(p->area) || inAudience(p->area) || inFurnace(p->area) || inAbbey(p->area) ||
         p->area == ASHBANK))
        return practiceTask(p, quest);
    if ((inPalace(p->area) || inAudience(p->area) || inFurnace(p->area) || inAbbey(p->area) ||
         p->area == ASHBANK) && quest == Q_WINTER && palaceOpen(p) && !completed(p, quest))
        return palaceTask(p, quest);
    if (inPalace(p->area))
        return roadTo(p->area, FIELD);
    if ((inAudience(p->area) || inFurnace(p->area) || inAbbey(p->area) || p->area == ASHBANK) &&
        quest == Q_AUDIENCE && audienceOpen(p) && !completed(p, quest))
        return audienceTask(p, quest);
    if (inAudience(p->area))
        return roadTo(p->area, FIELD);
    if ((inFurnace(p->area) || inAbbey(p->area) || p->area == ASHBANK) &&
        quest == Q_FURNACE && furnaceOpen(p) && !completed(p, quest))
        return furnaceTask(p, quest);
    if (inFurnace(p->area))
        return roadTo(p->area, FIELD);
    if ((inAbbey(p->area) || p->area == ASHBANK) && quest == Q_DEBT &&
        debtOpen(p) && !completed(p, quest))
        return debtTask(p, quest);
    if (inAbbey(p->area))
        return roadTo(p->area, FIELD);
    if ((greyWalk(p->area) || p->area == ASHBANK || p->area == CINDER_CUT) &&
        quest == Q_BELLOWS && greyOpen(p) && !completed(p, quest))
        return greyTask(p, quest);
    if (greyWalk(p->area))
        return roadTo(p->area, FIELD);
    // In older rooms localTask lets the room choose its own way out.
    if ((p->area == ASHBANK || p->area == CINDER_CUT) &&
        quest == Q_ASHBANK && ashOpen(p) && !completed(p, quest))
        return ashTask(p, quest);
    if (p->area == ASHBANK || p->area == CINDER_CUT)
        return roadTo(p->area, FIELD);
    if (quest == Q_SUPPER && supperOpen(p) && !completed(p, quest))
        return supperTask(p, quest);
    if (p->area == PEAR_YARD)
        return roadTo(p->area, FIELD);
    if (quest == Q_SLEEVE && sleeveOpen(p) && !completed(p, quest))
        return sleeveTask(p, quest);
    if (quest == Q_FARSTEP && farstepOpen(p) && !completed(p, quest))
        return farstepTask(p, quest);
    if (p->area == FARSTEP)
        return roadTo(p->area, FIELD);
    if (quest == Q_TRESTLE && quayOpen(p) && !completed(p, quest))
        return quayTask(p, quest);
    if (p->area == TRESTLE)
        return roadTo(p->area, FIELD);
    if (quest == Q_SUNDRIFT && sandOpen(p) && !completed(p, quest))
        return sandTask(p, quest);
    if (p->area == SUNDRIFT || p->area == UNDERGLASS)
        return roadTo(p->area, FIELD);
    if (p->area == TALLRAIN || (aboardShip(p->area) && quest == Q_TALLRAIN && rainOpen(p))) {
        if (quest == Q_TALLRAIN && !completed(p, quest))
            return rainTask(p,quest);
        return roadTo(p->area,FIELD);
    }
    if (aboardShip(p->area)) {
        if (quest == Q_VOYAGE && !completed(p, quest))
            return voyageTask(p, quest);
        return roadTo(p->area, FIELD);
    }
    if (rowing(g))
        return &tieBoat;
    if (p->area == NURSERY || (quest == Q_SCHOOL && p->area == OSIER_TOWN)) {
        if (quest == Q_SCHOOL && !completed(p, quest))
            return schoolTask(p, quest);
        return roadTo(p->area, FIELD);
    }
    if (p->area == OSIER_TOWN || p->area == DROWNED_STAGE) {
        if (quest == Q_CURTAIN && !completed(p, quest))
            return curtainTask(p, quest);
        return roadTo(p->area, p->area == OSIER_TOWN ? FIELD : OSIER_TOWN);
    }
    if (p->area == HOP_HILL && (quest < Q_POST || !laterStory(quest)->task(p, quest)))
        return hillTask(p) ? hillTask(p) : roadTo(HOP_HILL, HOME);
    if (p->area == SNOW_FAIR || p->area == SHED_ROOM) {
        if (quest == Q_POCKETS && !completed(p, quest))
            return braidTask(p, quest);
        return roadTo(p->area, HOME);
    }
    if (p->area == WEIGH_HOUSE) {
        if (quest == Q_THIRD && !completed(p, quest))
            return thirdTask(p, quest);
        return roadTo(WEIGH_HOUSE, FIELD);
    }
    if (p->area == DRILL_YARD) {
        if (quest == Q_HAMMER && !completed(p, quest))
            return hammerTask(p, quest);
        if (quest == Q_DRIVER && !completed(p, quest))
            return driverTask(p, quest);
        if (quest == Q_TRIALS && !completed(p, quest))
            return yardTask(p, quest);
        return roadTo(DRILL_YARD, OWLHOLD);
    }
    if (p->area == WEST_ROOM) {
        if (quest == Q_MINUTE && !completed(p, quest))
            return minuteTask(p, quest);
        return roadTo(WEST_ROOM, KINGS_REST);
    }
    if (p->area == DRAGON_HOUSE) {
        if (quest == Q_ROOST && !completed(p, quest))
            return roostTask(p, quest);
        return roadTo(DRAGON_HOUSE, FIELD);
    }
    if (p->area == REED_LOFT) {
        if (quest == Q_CROSS && !completed(p, quest))
            return crossTask(p, quest);
        return roadTo(REED_LOFT, FIELD);
    }
    if (p->area == AIRING && (quest < Q_WINDS || !laterStory(quest)->task(p, quest))) // Down first, whatever it is
        return roadTo(AIRING, FIELD);
    if (p->area == GULLY)
        return gullyTask(p);
    if (hollowOf(p->area) >= 0)
        return hollowTask(p);
    // The hunts led here. The order can be read without crossing
    // the gold line. A deliberate challenge still follows the opponent.
    if (p->area == THORN_COURT)
        return p->court & (READ_KEEP_ORDER | SAW_KING) ? kingDirection(g) : courtTask(p);
    if (p->area == ROADHOUSE || p->area == INN_CELLAR)
        return innTask(p);
    // The cottage is also a route. Follow the story through the big room
    // and the yard before falling back to the ordinary way outdoors.
    if ((p->area == BIG_ROOM || p->area == BACK_YARD) && quest >= Q_POST) {
        const Task *step = laterStory(quest)->task(p, quest);
        if (step)
            return step;
    }
    if (p->area == NET_LOFT && quest == Q_THURSDAY && !(p->calls & KNOT_DONE)) {
        // The next rope depends on this visit. Leaving lays them down again.
        static const Task pull[] = {{0, NET_ROPE + 2, "The top rope"}, {0, NET_ROPE, "The next rope"},
                                    {0, NET_ROPE + 1, "The last rope"}};
        return pull + ((unsigned)g->call.step < COUNT(pull) ? g->call.step : 0);
    }
    // Barley has an errand in his own parlor as well as the mill puzzle.
    if (p->area == MILL_ROOM && quest == Q_ROOST && roostOpen(p) && !completed(p, quest))
        return roostTask(p, quest);
    if (houseOf(p->area) >= 0 || callOf(p->area) >= 0 || ownRoom(p->area))
        return roadTo(p->area, FIELD);
    const Task *local = localTask(g, quest);
    if (local)
        return local;
    if (outside(p->area) && p->area != FIELD)
        return roadTo(p->area, FIELD);
    if (p->area >= HUSH && p->area <= ARCHIVE)
        return hushGoal(g, quest);
    if (p->area == INN || p->area == HOME)
        return &doors[p->area - INN];
    if (p->area == VAULT) {
        if (quest || p->flags & HATCH || (!p->weapon && !(p->flags & BOSS)))
            return &retreat;
        if (p->puzzle < 3)
            return &stones[p->puzzle];
        return p->flags & BOSS ? &hatch : &keeper;
    }
    const Task *t = valleyStep(p, quest);
    if (t->flag == BOSS && cradleOpen(p) && p->puzzle < 3) {
        static const Task hall = {BOSS, TOWER, "Wind the old clock"};
        return &hall;
    }
    if (t->flag == BOSS && !cradleOpen(p)) {
        static const Task locks[] = {{BOSS, TOWER, "Open the two locks"},
                                     {BOSS, TOWER, "Open the light lock"},
                                     {BOSS, TOWER, "Open the water lock"}};
        return &locks[p->seals];
    }
    if (quest == Q_LAMP && ((t->flag == FAVOR && !p->herbs) ||
                            (t->flag == BEACON && p->herbs < 2))) {
        static const Task wait = {0, INNKEEPER, "Wait for dawn with Marn"};
        return p->picked == 15 ? &wait : &bloom;
    }
    return t;
}

// The band plays for a few seconds. Preserve the original errand while
// its speaker is busy, whether it came from a story, job or visit.
static const Task *performing(const Game *g, const Task *next) {
    if (!next || !onStage(g, next->site))
        return next;
    static const Task band[] = {{0, BANDSTAND, "Wait for Orrin to finish"},
                                {0, BANDSTAND, "Wait for Marn to finish"},
                                {0, BANDSTAND, "Wait for Talla to finish"},
                                {0, BANDSTAND, "Wait for Len to finish"}};
    return band + (next->site == KEEPER ? 0 : next->site == INNKEEPER ? 1 : next->site == SMITH ? 2 : 3);
}

const Task *questStep(const Game *g, int quest) {
    const Task *next = performing(g, storyStep(g, quest));
    // A new traveler can leave town without ever speaking to Orrin.
    // Name whose errand this is, so the arch doesn't read as a turn-back
    // order. A pin, delivery or visit can still use the same road.
    if (quest == Q_BELL && !(g->p.flags & HEARD) && next) {
        static const Task east = {0, WIND_BACK, "For Orrin, east to Brindlewick"};
        static const Task west = {0, FALLS_BACK, "For Orrin, west to Brindlewick"};
        if (next->site == WIND_BACK)
            return &east;
        if (next->site == FALLS_BACK)
            return &west;
    }
    return next;
}

void trackQuest(Game *g, int id) {
    g->p.tracked = id;
    pinDirection(g, 0);
}
// Walking under an arch or catching a petal can reveal a story without
// agreeing to follow it. Even a return to Orrin is a real destination.
void suggestQuest(Game *g, int id) {
    if (!g->pin && completed(&g->p, g->p.tracked) && !completed(&g->p, id))
        trackQuest(g, id);
}

// Talking to someone is an invitation during the unstarted introduction.
// Once a story is underway, changing the book is the player's choice.
// Explicit modes (a race, taking flight) still show their own goals.
void leadQuest(Game *g, int id) {
    const Save *p = &g->p;
    if (p->tracked == id || g->pin)
        return;
    if (p->tracked == Q_BELL && !(p->flags & HEARD) && !completed(p, id))
        trackQuest(g, id);
    else
        suggestQuest(g, id);
}

int nextQuest(const Save *p, int current) {
    StoryPages book = bookPages(p);
    int n = pageCount(book), row = pageRow(book, current);
    for (int i = 1; i <= n; i++) {
        int id = pageAtRow(book, (row + i) % n);
        if (!completed(p, id))
            return id;
    }
    return -1;
}
// Work slips, visitors and world pins can request the far gate.
// Until the map is signed, leave by the gate we came through.
static const Task *openGate(const Save *p, const Task *task) {
    if (p->area == HARES_TURN && !(p->turn & PUBLIC_WAY) &&
        (task->site == TURN_HOME || task->site == TURN_FALLS))
        return postRoadBack(p);
    // Over boats that haven't come down. What brings them down is the next thing to do there.
    if (p->area == MARCH && (p->march & ENTERED_MARCH) && task->site >= 0 && sites[task->site].area == MARCH && beyondBoats(p, sites[task->site].x, sites[task->site].z))
        return &marchChapter(p)->task;
    // Nor over the water in the Underfair, until the two baskets have let the bridge down
    if (p->area == UNDERFAIR && (p->amber & HEARD_IRIS) && !(p->amber & FAIR_SPAN) && task->site >= 0 && sites[task->site].area == UNDERFAIR && sites[task->site].z > -3.6f)
        return &amberChapter(p)->task;
    return task;
}

const Task *workTask(const Game *g, int slot) {
    if (g->p.area == TRAINING && heldJob(&g->p, slot) == ROOK_CALL) {
        static const Task out = {0, WATCH_EXIT, "Leave the Watch for the bell"};
        return jobReady(&g->p, slot) ? &out : jobTask(g, slot);
    }
    const Task *way = areaWay(g->p.area, workArea(g, slot));
    return way ? openGate(&g->p, way) : jobTask(g, slot);
}

static const Task *errand(const Game *g) {
    static const Task pinned = {0, -4, "Reach the marked place"};
    if (runningCourse(g->p.riding))
        return localTask(g, Q_RIDE);
    if (arrivedPlace(g) >= 0)
        return &pinned;
    int here = g->p.area;
    bool network = routed(here) || here == HOME || here == INN;
    if (workSlot(g) >= 0 && (network || (here == TRAINING && heldJob(&g->p, workSlot(g)) == ROOK_CALL)))
        return workTask(g, workSlot(g));
    // Somebody in one of the old rooms under the vale. Their way down is a
    // story's, not a road, and a visit already knows it.
    int who = spotPin(g);
    if (!(g->p.flags & DEED) && areaPin(g) == TREASURE_HALL)
        return questStep(g, Q_BELL);
    if (who >= 0 && actorIndex(who) >= 0 && sites[who].area != HOME && sites[who].area != INN && !routed(sites[who].area))
        return visitGoal(&g->p, who);
    const Task *challenge = challengeDirection(g);
    if (challenge)
        return challenge;
    const Task *spot = spotTask(g);
    if (spot)
        return spot;
    if (wildPin(g) >= 0)
        return wildTask(g);
    // Never borrow a different story's errand on the way out of a room.
    // The earlier chambers have their own return to the Brindlewick bell,
    // including the option of leaving the Vault with its puzzle unfinished.
    if (guidedTravel(g)) {
        if (!network && here != KITE_SEA)
            return here == VAULT ? &retreat : questStep(g, Q_BELL);
        int area = areaPin(g);
        if (network && area >= 0 && here != area)
            return areaWay(here, area);
        if (network && area < 0)
            return here == FIELD ? &pinned : areaWay(here, FIELD);
    }
    if (g->p.riding && !g->pin && g->p.area == FIELD &&
        ((g->p.tracked == Q_TOR && !g->p.hillside) ||
         (g->p.tracked == Q_POTS && chapter(&g->p, Q_POTS)->task.site == CRAB_TARGET))) {
        bool goose = g->p.tracked == Q_TOR;
        Point at = animalTrail(g, goose ? BARLEY_GOOSE : KETTLE_CRAB);
        static const Task halt[] = {{0, CRAB_TARGET, "B   Dismount to sketch"},
                                    {0, GOOSE_TARGET, "B   Dismount to sketch"}};
        if (dist(at.x - g->p.x, at.z - g->p.z) < 10)
            return halt + goose;
    }
    int trail=fieldPin(g);
    if (g->p.riding && (trail >= 0 || (!g->pin && g->p.tracked == Q_WILD))) {
        int k = trail >= 0 ? trail : unseenKind(&g->p);
        if ((trail >= 0 || k < IVI_PAGES) && !sketched(&g->p, k) &&
            closestDen(&g->p, k) >= 0) {
            Point at = animalLead(g);
            static const Task dismount = {0, WILD_TARGET, "B   Dismount to sketch"};
            if (dist(at.x - g->p.x, at.z - g->p.z) < 10)
                return &dismount;
        }
    }
    if (trail>=0 && outside(g->p.area))
        return fieldVisit(g,trail);
    int visit=visitingSite(g);
    if(visit>=0) return visitGoal(&g->p,visit);
    if (g->pin && outside(g->p.area))
        return &pinned;
    // Carrying something to a guest is a local errand, even on a
    // return visit. Keep an explicit pin and the tracked story intact.
    if (!g->pin && g->p.area == DRAGON_HOUSE && roostTray(&g->p)) {
        static const Task bed[] = {
            {0, ROOST_BED + KIND_PARCEL, "Back to Parcel"},
            {0, ROOST_BED + KIND_NAN, "Back to Nan Scorch"},
            {0, ROOST_BED + KIND_BLUEBELL, "Back to Bluebell"},
            {0, ROOST_BED + KIND_RUSTY, "Back to Rusty"},
            {0, ROOST_BED + KIND_FIZZ, "Back to Fizz"},
            {0, ROOST_BED + KIND_SLEET, "Back to Sleet"}
        };
        static const Task shelf[] = {
            {0, ROOST_TABLE, "Put the tray back"},
            {0, ROOST_BASIN, "Put the brush back"},
            {0, ROOST_BOOK, "Put the book back"}
        };
        _Static_assert(COUNT(bed) == ROOST_GUESTS, "a direction to each bed");
        if (g->p.roost & ROOST_READ)
            return shelf + roostTray(&g->p) - ROOST_BREAKFAST;
        return bed + roostGuest(&g->p);
    }
    return questStep(g, g->p.tracked);
}
const Task *goal(const Game *g) {
    const Task *task = openGate(&g->p, performing(g, errand(g)));
    if (rowing(g) && !lakeWithin(g, task->site))
        return &tieBoat;
    return overWater(&g->p, task);
}
// Some rooms answer every story with the job that's waiting in there. Then
// the hint has to be about that job too, whichever page is open.
static const char *roomHint(const Game *g, const Task *t, int quest) {
    const Save *p = &g->p;
    const Chapter *own = chapter(p, quest);
    if (t->site < 0 || (own && own->task.site == t->site))
        return NULL;
    for (int id = 0; id < QUEST_COUNT; id++) {
        const Chapter *c = id == quest || completed(p, id) ? NULL : chapter(p, id);
        if (c && c->task.site == t->site && !strcmp(c->task.goal, t->goal))
            return hintFor(g, id);
    }
    return NULL;
}
// Which end it's at, and only call it a door if there's a wall round it
static const char *wayOut(const Save *p, const Task *t) {
    if (t->site >= 0 && t->site < SITES && sites[t->site].z > 0)
        return "The way on is at the north end. Look for the gold glint.";
    switch (p->area) {
    case INN: case HOME: case DRAGON_HOUSE: case AIRING: case REED_LOFT:
    case SORTING_ROOM: case WEIGH_HOUSE: case WEST_ROOM: case KILN_YARD:
        return "Walk to the door on the south wall. Look for the gold glint.";
    default:
        return "The way out is at the south end. Look for the gold glint.";
    }
}
const char *hintFor(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == HARES_TURN && quest == Q_POSTSCRIPT && letterTask(p, quest))
        return letterHint(p, quest);
    if (p->area == HARES_TURN)
        return turnTask(p, quest) ? turnHint(p, quest) :
               throughTurn(g, quest)->site == TURN_FALLS ? "At the east gate, press A for Bellwater." :
                                                           "At the west gate, press A for Brindlewick.";
    if (p->area == TOLL_CUT)
        return slateTask(p, quest) ? slateHint(p, quest) :
            "Behind the gold line, press A under the arch for Brindlewick.";
    if (p->area == TOOTH_GAP)
        return droveTask(p, quest) ? droveHint(p, quest) :
            "Take the arch with the bell behind the lamp. Press A to return to Brindlewick.";
    if (quest == Q_RIDE && runningCourse(p->riding))
        return !g->timed && (p->sunhart & COURIER)
                   ? "Carry on from the next gold gate. This ride won't change your best time. "
                     "Race again from the meadow to start the clock."
               : g->timed ? "Follow the gold flags. You can take a missed gate from either side. "
                          "Press B to leave the run."
                        : "Carry on from the next gold gate. There's no clock after a break. "
                          "You can still finish and earn the post coat.";
    if (quest == Q_LEDGER && (p->ledger & KEYSTONE) && outside(p->area))
        return "You have the crown. Open Skills and press Y to see its five windows.";
    if (completed(p, quest) && outside(p->area)) {
        if (quest == Q_AMBER && basketKnown(p) && !completed(p, Q_BASKET))
            return basketChapter(p)->hint;
        const Chapter *last = chapter(p, quest);
        return last ? last->hint : "This story is complete. Explore freely or pick another quest.";
    }
    const Task *q = questStep(g, quest);
    if (quest == Q_WATCHFIRE && p->area == GREY_MILE) {
        if (q->site == PELLEN)
            return "Tell Pellen about the letter. She's at the foot of the road, by the postbag.";
        if (g->grey.thread)
            return "Follow the silver line to the other end. Press A there to catch the letter.";
    }
    if (q->site == BANDSTAND && g->band.concert)
        return "They're playing on the bandstand. Close the book. After the last note the needle will find them again.";
    const Gate *gate = gateAt(q->site);
    if (gate)
        return gate->hint;
    const char *room = roomHint(g, q, quest);
    if (room)
        return room;
    if (rowing(g))
        return "Row up to a boardwalk or the bank. Press A at Tie up. Your boat floats back to the jetty.";
    if (p->area == BRIAR)
        return p->briar & BEAT_OLD_HEDGE ? "The gate back to Blackroot is behind the lamp post at the south end."
                                          : "Old Hedge is past the gold line to the north. The south gate behind the lamp is safe.";
    if (ownRoom(p->area))
        return p->area == SUNROOM ? "This is your sunroom. The pots like water once a day. The door's at the south end."
               : p->area == BIG_ROOM  ? "This is your big room. Stellum and Claude live here. The cottage is to the west, and the yard's to the east."
               : p->area == SNUG ? "This is the Snug. Lay a fire, sit down, and play something at the table. The way out is at the south end."
               : p->area == BACK_YARD ? "This is your back yard. Sasha looks after it. The way in is at the south end."
               : p->area == TREASURE_HALL ? "This is under your rug. Everything that you find goes on show by itself. The stairs are at the south end."
                                          : "This is your loft. The ladder's at the south end.";
    if (p->area == NET_LOFT && quest == Q_THURSDAY)
        return p->calls & KNOT_DONE ? "Knot is free. The door out is at the south end."
                                    : "Look at the crossings. Start with the one on top. Pull all three in one visit.";
    if (q->site == BARLEY_KEEPER && p->area == MILL_ROOM)
        return "Ask Barley for the roof slates. He's by the big stone in the middle of the mill.";
    if (houseOf(p->area) >= 0 || callOf(p->area) >= 0)
        return "You're in somebody's house. Have a good look round. The door out is at the south end.";
    if (p->area == INN_CELLAR)
        return p->inn & BEAT_COPPER ? "It's only a cellar again. The stairs are at the south end."
                                    : "Its lid keeps everything out, and it can't help throwing it. Hit it while the lid is "
                                      "away. The stairs are safe, and going back up is allowed.";
    if (p->area == ROADHOUSE)
        return !(p->inn & OWN_INN)     ? "Have a good look round. The board outside has the price on it, and looking is free."
               : !(p->inn & INN_OPENED) ? "Mend any three things and the inn opens. Coins will do, or something from your pack."
                                        : "The ledger on the desk has the till, the larder, the work and the paint. It never "
                                          "runs into debt, and it never minds if you're away.";
    if (p->area == THORN_COURT) {
        if (p->court & SENT_WORD)
            return p->court & PAID_KING ? "He's asleep under the roses. The way back to the Thornwild is by the lamp."
                                        : "The king is asleep. Leave by the lamp. Write the last page in the hunt book at Owlhold.";
        if (!(p->court & SAW_KING)) {
            if (!(p->court & READ_KEEP_ORDER) && areaPin(g) != THORN_COURT)
                return "Stay on the safe side of the gold line. Press A by the root west of the door. "
                       "The lamp is to the east.";
            return "Danger past the gold line. Cut the three cords to fight the king, or leave by the lamp.";
        }
        return p->court & BEAT_KING ? "He's listening. Press A by the throne to talk to him."
                                    : "Three old cords hold him up. Cut one and he wobbles. The lamp by the way in is "
                                      "safe, and going home is allowed.";
    }
    if (hollowOf(p->area) >= 0) {
        static const char *const how[HOLLOWS] = {
            "It can't turn corners. Stand in front of some hay and step aside. Don't stand where it's just been, because things come up.",
            "The water closes up again behind your sword. Lead it over one of the drains, or freeze it, and then it's only a pump.",
            "You can't hit a draught. Get it to follow you to one of the three doors, and shut the door.",
            "Jump the notes. One peg in four is shining. Turn that one, three times over, and it'll be too tangled to play."};
        return settledIt(p, hollowOf(p->area)) ? "It's settled, and it isn't cross any more. Dot will want it for her book." : how[hollowOf(p->area)];
    }
    if ((p->area == SNOW_FAIR || p->area == SHED_ROOM) && quest == Q_POCKETS && braidOpen(p))
        return braidHint(p, quest);
    if (p->area == SHED_ROOM)
        return "Choose something at the bench, and press A when the needle's over the mark. There's no such thing as a wrong stitch.";
    if (p->area == HOP_HILL && (quest < Q_POST || !laterStory(quest)->hint(p, quest)))
        return hillHint(p);
    if (p->area == SNOW_FAIR)
        return p->made & FEASTED ? "The fair's staying as long as the snow does. Every game's free, and you can ring for supper whenever you like."
                                 : "Three lanterns to win, and three to make in the shed. Hang all six on the great tree, put five things on the table, and ring for supper.";
    if (quest == Q_WATCHFIRE && practiceOpen(p))
        return practiceHint(p, quest);
    if (quest == Q_WINTER && palaceOpen(p))
        return palaceHint(p, quest);
    if (quest == Q_AUDIENCE && audienceOpen(p))
        return audienceHint(p, quest);
    if (quest == Q_FURNACE && furnaceOpen(p))
        return furnaceHint(p, quest);
    if (quest == Q_DEBT && debtOpen(p))
        return debtHint(p, quest);
    if (quest == Q_BELLOWS && greyOpen(p))
        return greyHint(p, quest);
    if (quest == Q_ASHBANK && ashOpen(p))
        return ashHint(p, quest);
    if (quest == Q_SUPPER && supperOpen(p))
        return supperHint(p, quest);
    if (quest == Q_SLEEVE && sleeveOpen(p))
        return sleeveHint(p, quest);
    if (quest == Q_FARSTEP && farstepOpen(p))
        return farstepHint(p, quest);
    if (quest == Q_TRESTLE && quayOpen(p))
        return quayHint(p, quest);
    if (quest == Q_SUNDRIFT && sandOpen(p))
        return sandHint(p, quest);
    if (quest == Q_TALLRAIN && rainOpen(p))
        return rainHint(p, quest);
    if (quest == Q_VOYAGE && voyageOpen(p))
        return voyageHint(p,quest);
    if (quest == Q_THURSDAY && thursdayOpen(p))
        return thursdayHint(p, quest);
    if (quest == Q_HAMMER && yardOpen(p))
        return hammerHint(p, quest);
    if (quest == Q_SCHOOL && schoolOpen(p))
        return schoolHint(p, quest);
    if (quest == Q_CURTAIN && curtainOpen(p))
        return curtainHint(p, quest);
    if (p->area == OSIER_TOWN)
        return p->lake & ALL_HOME ? "Everybody's home. Your boat's at the jetty, and the roofs can be any color you like."
                                  : "The board on the square has seven wishes on it, and says where to start. Each house has a sign outside with a price. Nobody can fall in.";
    if (p->area == GULLY)
        return gullyDone(p)       ? "Everything's gone home. Ma has the pan on. The stones in the side yards are still cross."
               : gullySettled(p) ? "The heap is behind Ma's tub. Send each thing back to whoever it belongs to."
                                 : "Nothing crosses the gold line. Pocket is by the lamp, and would love a hot supper. "
                                   "If you'd rather not go in, that's fine too.";
    if (p->area == THORNWILD) {
        if (huntsPaid(p) == QUARRIES) {
            if (p->court & SENT_WORD)
                return p->court & PAID_KING ? "The camp is safe. Head south past the lamp to leave the wood." :
                        "Head south past the lamp. Write the last page in the hunt book at Owlhold.";
            return p->court & BEAT_KING ? "Go north to the crowned door. The king is waiting at the throne." :
                    "The crowned door is at the north end. Danger on the way. The camp to the south is safe.";
        }
        return "The camp is at the south end, and nothing crosses the gold line. The hunt book at Owlhold says what "
               "to look for. Read three signs and then look around.";
    }
    for (int id = QUEST_COUNT - 1; id >= Q_POST; id--) {
        const Later *l = laterStory(id);
        if (l->task(p, quest) && l->hint(p, quest))
            return l->hint(p, quest);
    }
    if ((skyfulTask(p, quest) || skyfulNow(g)) && skyfulHint(g, quest))
        return skyfulHint(g, quest);
    if (umTask(p, quest) && umHint(g, quest))
        return umHint(g, quest);
    if (topsyTask(p, quest) && topsyHint(g, quest))
        return topsyHint(g, quest);
    if (playTask(p, quest) && playHint(g, quest))
        return playHint(g, quest);
    if (seaTask(p, quest) && seaHint(g, quest))
        return seaHint(g, quest);
    if (teapotTask(p, quest) && teapotHint(g, quest))
        return teapotHint(g, quest);
    if (islesTask(p, quest) && islesHint(g, quest))
        return islesHint(g, quest);
    if (tableTask(p, quest))
        return tableHint(g, quest);
    if (cityTask(p, quest))
        return cityHint(g, quest);
    if (coastTask(p, quest))
        return coastHint(g, quest);
    if (deepTask(p, quest))
        return deepHint(g, quest);
    if (emberTask(p, quest))
        return emberHint(g, quest);
    if (choirTask(p, quest))
        return choirHint(g, quest);
    if (quest == Q_TRACKS && trackTask(p, quest))
        return trackHint(g, quest);
    if (p->area == MARCH ||
        (quest == Q_WATERBELL && (p->area == OWLHOLD || p->area == BELLBOUGH)))
        return marchHint(g, quest);
    if (p->area == OWLHOLD || (quest == Q_LIGHT && p->area == BELLBOUGH))
        return holdHint(g, quest);
    if (quest == Q_KNOCK && p->area == BELLBOUGH)
        return knockChapter(p)->hint;
    if (p->area == UNDERFAIR || (quest == Q_AMBER && p->area == FIELD))
        return fairHint(g, quest);
    if (p->area == NIGHT_ROOM && quest != Q_PRINTER)
        return wayOut(p, q);
    if (p->area == NIGHT_ROOM ||
        (quest == Q_PRINTER && (p->area == FIELD || inSkyworks(p->area) || inCitadel(p->area))))
        return printerHint(g);
    if (inSkyworks(p->area) ||
        ((quest == Q_ORBITS || quest == Q_VESPER) && (inCitadel(p->area) || p->area == FIELD)))
        return skyHint(g, quest);
    if (inCitadel(p->area) || (quest == Q_SHADOW && p->area == FIELD))
        return hallHint(g, quest);
    if (p->area == SCHOOLROOM || (p->area == FIELD && quest == Q_WINDOW))
        return classHint(p,quest);
    if (inWorks(p->area) || (p->area == FIELD && quest == Q_WORKS))
        return worksHint(p,quest);
    if (quest == Q_LISTENER && p->area == (p->listener & WINTER_WORD ? FIELD : BLACKROOT))
        return listenerChapter(p)->hint;
    if (quest == Q_WINGS && p->area == FIELD)
        return herdHint(g);
    if ((quest == Q_TERN || quest == Q_CABLE || quest == Q_POTS || quest == Q_TOR ||
         quest == Q_CART || quest == Q_BASKET) &&
        p->area == FIELD)
        return chapter(p, quest)->hint;
    if (quest == Q_TABLE && (p->area == FIELD || (p->area == INN && q->site == BLUE_JUG)))
        return chapter(p,quest)->hint;
    if(p->area==FIELD) {
        int id = q->site;
        if(!onDuty(g,id)) {
            if (id == INNKEEPER && quest == Q_LAMP)
                return "Follow Marn's arrow. Talk with A. Press Y to wait for sunrise for free.";
            if (id == PIP && quest == Q_SCORE)
                return "Follow Pip on the People map. Give Pip the notes with A. Try the hooks at the bell.";
            if (quest == Q_QUILT)
                return canWeave(p) ? "Follow Pip's arrow or use the People page. Hold L1 and tap A, then pick the third line to sew the coat."
                                   : "Follow the moving arrow or use the People page. Hold L1 and tap A to ask for a story.";
            if (!strcmp(stationName(g,id), "On the move"))
                return "They're walking. Follow the arrow or choose People on the map. Walk up close and they'll stop to talk.";
            return stationName(g,id);
        }
    }
    if (p->area == KITE_SEA)
        return quest == Q_SKY ? skyChapter(p)->hint
                              : "Hold Down for one second to take Rime back to the White Spine.";
    // The high mail route shares this stretch with Three Little Suns.
    // After even one glide, north may point straight into the bank.
    if (p->area == SPINE && (quest == Q_RIME || quest == Q_SKY) &&
        (p->iceStop || p->suns) && winterChapter(p)->task.site == SKATES)
        return "Go back to the pier on the south bank. Press A to skate again. Y shows a glide "
               "from where you stopped. X takes you to the start. You keep the suns.";
    if (p->area == SPINE && quest == Q_SKY)
        return p->snow & RANG_GONG ? skyChapter(p)->hint : winterChapter(p)->hint;
    if (p->area == TRAINING && quest != Q_FEN)
        return "Use the stairs under the twin red banners on the south rim.";
    if (quest == Q_FEN && p->area == FIELD && p->weapon)
        return "Head east along the old road between the houses. At the red roof with two flags, "
               "look for a door facing south.";
    if (quest == Q_FEN && (p->area == TRAINING || p->area == FIELD))
        return watchChapter(p)->hint;
    if (p->area == LEDGER) {
        if (q->site == IRON_DOCK || q->site == GLASS_DOCK || q->site == SKY_DOCK)
            return "Press A by the ferry on this landing to ride back to the central square.";
        if (q->site == TIDE_STAIR)
            return "Take the south walkway up to Bellwater.";
        if (q->site == WEST_BELL)
            return "You are on the iron landing. Press A by the bell to add a weight. After four "
                   "it goes back to one. You need two.";
        if (q->site == EAST_BELL)
            return "You are on the glass landing. Press A by the bell until it has three weights.";
        if (q->site == DIADEM)
            return "Walk north from the ferry. Look for a band of gold in the tower.";
        return ledgerChapter(p)->hint;
    }
    if (quest == Q_PETALS && p->area == BLACKROOT && p->secondFire) {
        if (p->riding && q->site == PETAL_TARGET)
            return "Ride to the open lily and press B to get down. Stand on the flower. "
                   "Face the petal and hold Y as you move forward.";
        return petalChapter(p)->hint;
    }
    if ((quest == Q_ROOTS || quest == Q_PETALS) && p->area == BLACKROOT) {
        // The bakery is west of Wick, the bindery east. Either door can
        // be the last stop, even for someone who has lit all four lamps.
        if (q->site == WICK) {
            const Site *s = &sites[WICK];
            if (p->x < s->x - 2)
                return "Take the wide road east, away from the Bellwater gate. "
                       "Stop at the tall striped tail.";
            if (p->x > s->x + 2)
                return "Follow the wide road west toward Crumb Bakery. "
                       "Stop at the tall striped tail.";
            return "Look for the striped tail on the wide road by Crumb Bakery. "
                   "Stand beside the lamplighter and press A.";
        }
        return forestChapter(p)->hint;
    }
    if (quest == Q_SIGNALS && outside(p->area))
        return signalChapter(p)->hint;
    if (quest == Q_RIME && p->area == SPINE)
        return winterChapter(p)->hint;
    if (quest == Q_LEDGER && p->area == BELLWATER) {
        if (q->site == TIDE_DOOR)
            return "Go upstream to the falls. Walk out onto the landing and press A at the "
                   "Counting House door to reach Nim and the ferries.";
        return ledgerChapter(p)->hint;
    }
    if (quest == Q_RIVER && p->area == BELLWATER)
        return riverChapter(p)->hint;
    if (quest == Q_WILD && outside(p->area)) {
        if (p->riding && unseenKind(p) < IVI_PAGES)
            return "Ride to the habitat, then press B to dismount. Stand still facing the animal "
                   "and hold L1 to draw.";
        return pages(p)->hint;
    }
    if (quest == Q_RIDE && p->area == WINDMERE) {
        if (q->site == -10) {
            int id = nextApple(p);
            if (id == APPLE_RED)
                return "Look under the southern tree beyond Ama. Press A by the red apple.";
            if (id == APPLE_GOLD)
                return "The gold apple lies under the tree farthest east. Look for a gold glint.";
            if (id == APPLE_GREEN)
                return "Walk north up the orchard path. Look beneath the last tree for a green glint.";
        }
        return chapter(p, quest)->hint;
    }
    if (quest == Q_SCORE && p->area >= HUSH && p->area <= ARCHIVE) {
        if (q->site == TALLY)
            return "Cross the stones to the far bank. Look left of the wheel for the height marks. "
                   "You can read them even when the wheel is dry.";
        if (q->site == MEMORY)
            return "The log is near the south door, east of the entrance. You can read the last "
                   "page without turning a mirror.";
        if (p->histories != 3)
            return p->histories & 2
                       ? "At the well take the east door to the Lantern Archive. The log is near "
                         "the entrance."
                       : "At the well take the west door to Singing Rill. The height marks are "
                         "on the far bank.";
    }
    const Chapter *c = chapter(p, quest);
    if (quest < Q_POST && (p->area == SORTING_ROOM || p->area == OLD_ROAD || p->area == WARM_ROCK))
        return wayOut(p, q); // Nothing of theirs in here
    if (c && localTask(g, quest)) {
        if (quest != Q_QUILT && q->site == SMITH)
            return "Ask Talla at the forge for a sword, a bow and a staff. Look for the red coat.";
        return c->hint;
    }
    if (p->area >= HUSH && p->area <= ARCHIVE) {
        if (quest || p->flags & HATCH)
            return "Return to the well and take the south door up to Hearthvale.";
        return hushHint(g);
    }
    if (p->area == VAULT) {
        if (q->site == EXIT && !p->weapon && !(p->flags & BOSS))
            return "The stones will remember. Use the south stairs. Ask Talla in Brindlewick for weapons, then come back.";
        if (q->site == EXIT)
            return "Leave by the gold light at the south end of the hall.";
        if (p->puzzle < 3)
            return p->puzzle == 2 ? "The moon and star are lit. Touch the sun to the east. Be ready to guard."
                   : p->puzzle == 1 ? "The moon is lit. Touch the star in the middle, then the sun to the east."
                                    : "Touch the west moon, the central star, then the east sun. A lit stone remembers its note.";
        if (!(p->flags & BOSS))
            return "Attack while it rests. Jump when the orange ring reaches you or guard with L1.";
        return "Listen at the egg beyond the guardian. Both choices let you keep exploring.";
    }
    if (p->area != FIELD)
        return wayOut(p, q);
    if (quest) {
        if (p->flags & BEACON)
            return "The lamp feeds warmth to the bell. You can recover in Brindlewick for free.";
        if (q->site == INNKEEPER)
            return "All four flowers have gone. Find Marn in People. Press Y to wait until sunrise for free.";
        if (q->site == -3)
            return "The arrow leads to an unpicked blue flower. Look for the light in the grass and press A.";
        if (!(p->flags & FAVOR))
            return lenWithBloom(g);
        if (!(p->flags & REED))
            return "Walk west from the fishing spot. Look for the rabbit with the brass collar.";
        return "Bring two starblooms. Follow the south bank west from the burrow to the lamp.";
    }
    switch (q->flag) {
    case HEARD:
        return "Find the bell in Brindlewick. Orrin wears a blue hat. On the People page of the village map you can follow him.";
    case ARMED:
        return "Walk east from the bell to the anvil. Talla wears a brick-red coat.";
    case PRINTS:
        return "Use the bridge north of Brindlewick. Inspect the blue hoofprints on the far side.";
    case WOOD:
        return "Follow the woodland road. Keep moving when the hound turns red. R1 casts a spark.";
    case BOSS:
        if (!cradleOpen(p))
            return p->seals == RIVER_KEY ? "Under the watchtower, take the east door by the well. Use the mirrors to open the light lock."
                 : p->seals == LIGHT_KEY ? "Under the watchtower, take the west door by the well. Wake the water wheel to open the blue lock."
                                         : "Under the watchtower, try both doors beside the well. Each wing opens one lock on Cradle Hall.";
        return p->puzzle == 3 ? "Under the watchtower, go north past the well. The brass keeper still guards the nest."
                              : "Under the watchtower, go north past the well. Read the three stones in Cradle Hall.";
    case OPEN:
    case HATCH:
        return "The tower door faces south. Look for a gold glint between the blue lights.";
    case PAID:
        return "Take the news back to Brindlewick. Orrin wears the blue hat beside the village bell.";
    case DEED:
        return "The cottage has a blue roof south of Talla's anvil. Try the door on the garden "
               "side.";
    default:
        return "Follow the river west. An old cache lies among the trees north of the water.";
    }
}

const char *questStory(const Game *g, int quest) {
    const Save *p = &g->p;
    if (quest == Q_SKYFUL && skyfulNow(g))
        return skyfulNow(g)->story;
    if (hasLead(p, quest) && hasPage(activeLeads(p), quest))
        return leadText(quest);
    const Chapter *c = chapter(p, quest);
    if (quest == Q_SKY && p->area == SPINE && !(p->snow & RANG_GONG))
        return winterChapter(p)->story;
    if (quest == Q_SKY && p->firstFire && p->secondFire)
        return "The dragon post and the oldest tree kept two pieces of the sun safe for three hundred years. When the "
               "snowflake touched the leaf, both began to sing.";
    if (quest == Q_RIDE && (p->sunhart & COURIER) && (p->flags & PRINTS))
        return rowansChain(p)
            ? "Rowan is carrying letters again. The link in his hoofprint came from the keeper's chain. "
              "Two cuts, just like the ones under the tower."
            : "Rowan is carrying letters again. His tracks cross the bridge in Brindlewick. "
              "How did a broken link get into one of them?";
    if (quest == Q_PETALS && p->skyInk)
        return foxAnswer(p->skyInk);
    if (quest == Q_PETALS && p->area == BLACKROOT && !p->secondFire)
        return forestChapter(p)->story;
    if (c)
        return c->story;
    if (quest) {
        if (p->flags & BEACON)
            return "Reed taught the flood lantern to shine again. The bell sends its warmth to "
                   "anyone nearby.";
        if (p->flags & REED)
            return p->herbs >= 2
                       ? "You have both starblooms. Reed's map shows a lamp on the bank west of her burrow in Hearthvale."
                   : p->herbs
                       ? "Reed's map shows a lamp on the riverbank in Hearthvale. You have one starbloom. The lamp needs two."
                       : "A tiny map in Reed's collar shows a lamp on the riverbank in Hearthvale. It needs two starblooms.";
        if (p->flags & FAVOR)
            return "Len's lambs are safe. In Hearthvale, walk west along the bank from the fishing spot. "
                   "Look for long ears and a little brass collar.";
        return "Three lambs wandered into the hills at dawn. All came back trembling. The shepherd "
               "needs a starbloom to settle them.";
    }
    if ((p->flags & PAID) && !(p->flags & DEED))
        return p->flags & COMPANION
                   ? "Cinder chose the road. Orrin left a key for us in the blue-roofed cottage. "
                     "One step through that door and we're home."
                   : "Cinder chose the belfry. Orrin left me a key in the blue-roofed cottage. "
                     "I'll hear them sing from my own doorstep.";
    if (p->flags & PAID)
        return p->flags & COMPANION ? "Cinder chose the road. Every time the hatchling sings, the "
                                      "bell in Brindlewick answers."
                                    : "Cinder chose the belfry. When a cold wind comes down from "
                                      "the mountains, the chimneys glow.";
    if (p->flags & HATCH && !(p->flags & HEARD))
        return "Cinder has hatched. Orrin may know why the village bell rang just as a little dragon was waking.";
    if (p->flags & HATCH && !(p->flags & PRINTS))
        return "Cinder is awake. What left the glass tracks across the "
               "north bridge?";
    if (p->flags & HATCH && !(p->flags & WOOD))
        return "Cinder is awake. The stone hound still guards the woodland road. I'll make "
               "the path safe for the village.";
    if (p->flags & HATCH)
        return "The pulse in the egg matched the sound from the hill. There is another note, far "
               "deeper than the first.";
    if (p->area == RILL && (p->seals & RIVER_KEY))
        return "The wheel is turning. I can hear the well singing all the way across the water.";
    if (p->area == ARCHIVE && (p->seals & LIGHT_KEY))
        return "The light in the amber lens has a pulse. Somewhere beyond the well, another light answers.";
    if (p->area == RILL)
        return "Moon, star, sun. Nine stones remember this tune. Each note sends a ripple through "
               "the water.";
    if (p->area == ARCHIVE)
        return "A beam of morning light spills from the wall. The mirrors can bend its path to the "
               "amber lens.";
    if (p->area == HUSH && cradleOpen(p))
        return p->flags & BOSS ? "The great clock is quiet. A smaller voice is calling from beyond it."
             : !p->weapon ? "The northern door stands open. Beyond it, a brass giant sleeps. I need Talla's help."
                          : "The way to Cradle Hall is open. Beyond the well I hear the tick of a great clock.";
    if (p->area == HUSH && p->seals == RIVER_KEY)
        return "The tide wheel has opened the water lock. A little glass sun is still dark.";
    if (p->area == HUSH && p->seals == LIGHT_KEY)
        return "The amber lock is open. On the other side of the door a blue wave waits for water.";
    if (p->area == HUSH)
        return "Two locks guard the northern door. Water comes from the west. Light comes from the "
               "east.";
    if (p->area == VAULT && (p->flags & BOSS))
        return "The keeper has let go. Two little cuts in each link of the chain. The nest is singing the same note as the bell.";
    if (p->area == VAULT && p->puzzle == 3)
        return "Three notes woke the keeper. The whole floor rings when it puts its foot down.";
    if (p->area == VAULT && p->puzzle == 2)
        return "The moon and the last star still shine. The keeper has one hand on the chain around the nest.";
    if (p->area == VAULT)
        return "An old clock is carved under the dust. It starts in darkness. A last star hangs in "
               "the sky, waiting for morning.";
    if (p->flags & BOSS)
        return "The brass keeper opened its hand. Something in the nest is calling out in the voice of Brindlewick's bell.";
    if (p->flags & OPEN && cradleOpen(p))
        return p->puzzle == 3
                   ? "Three notes woke the brass keeper under the watchtower. What is it guarding so fiercely?"
                   : "Both locks are open. The old clock in Cradle Hall is waiting for its next note.";
    if (p->flags & OPEN && p->seals)
        return p->seals == RIVER_KEY
                   ? "The wheel is turning under the watchtower. The other lock at the well needs light."
                   : "The mirrors brought light to the well. The other lock under the tower needs water.";
    if (p->flags & WOOD && !(p->flags & PRINTS))
        return "The hound is gone. A glittering trail still crosses the road at the far end of the village bridge.";
    if (p->flags & PRINTS)
        return (p->sunhart & FED_ROWAN)
                   ? "Rowan ran from the watchtower. He left a broken link in the glass by the bridge."
                   : "Warm hoofprints lead from the watchtower across the bridge. A brass link is caught in the glass.";
    if (p->flags & HEARD)
        return "Orrin buried the clapper himself. What rang the bell? Someone saw blue lights on "
               "the far side of the river.";
    if (p->sunrises)
        return "For three hundred years nobody saw the sun. On the morning it rose, Brindlewick's bell rang all by itself.";
    return "For three hundred years nobody saw the sun. This morning it rose. The village bell "
           "rang all by itself.";
}

static bool locate(const Game *g, Point *to, bool crossing, const Task *task, bool preview) {
    const Save *p = &g->p;
    if (p->area == KITE_SEA) {
        SkyPoint at = perches[g->flight.goal].sky;
        *to = (Point){at.x, at.z};
        return true;
    }
    int id = task->site;
    // The children have left the starting spot. It remains possible to
    // whisper there, but the active game has no destination.
    if (hidingSeconds(g, task))
        return false;
    if (id == WALK_MATE && p->riding) {
        *to = (Point){p->x, p->z};
        return true;
    }
    if (id == JOB_TARGET) {
        if (p->area != workArea(g, workSlot(g)) || !jobPoint(g, workSlot(g), to))
            return false;
        if (crossing && p->area == FIELD) guideCrossing(p, to);
        return true;
    }
    if (id <= FOE_TARGET && id > FOE_TARGET - ENCOUNTERS) {
        int n = FOE_TARGET - id;
        if (encounters[n].area != p->area)
            return false;
        *to = hostile(g, n) ? (Point){g->enemy[n].x, g->enemy[n].z}
                            : (Point){encounters[n].x, encounters[n].z};
        return true;
    }
    if (id == SPY_TARGET) {
        int k = spyPin(g);
        if (k < 0 || outings[k].area != p->area)
            return false;
        *to = spyLead(g, k);
        if (crossing && p->area == FIELD)
            guideCrossing(p, to);
        return true;
    }
    if (id == NEIGHBOR_TARGET) {
        *to = wildLead(g, wildPin(g));
        if (crossing && p->area == FIELD)
            guideCrossing(p, to);
        return true;
    }
    if (id == FOLD_TARGET && p->area == FIELD) {
        *to = flockGoal(p);
        if (crossing) guideCrossing(p, to);
        return true;
    }
    if (id == HART_TARGET && p->area == FIELD) {
        *to = garlandGoal(p);
        if (crossing) guideCrossing(p,to);
        return true;
    }
    if ((id == CRAB_TARGET || id == GOOSE_TARGET) && p->area == FIELD) {
        *to = animalTrail(g, id == CRAB_TARGET ? KETTLE_CRAB : BARLEY_GOOSE);
        if (crossing)
            guideCrossing(p, to);
        return true;
    }
    if ((id == LINE_TARGET || id == POT_TARGET) && p->area == FIELD) {
        const Waymark *m = waymarks + (id == LINE_TARGET ? lineLead(p) : potteryLead(p));
        *to = (Point){m->x, m->z};
        if (crossing)
            guideCrossing(p, to);
        return true;
    }
    if (id == CLASS_TARGET && p->area == FIELD) {
        int mark = classLead(p);
        const Waymark *m = waymarks + mark;
        *to = (Point){m->x, mark == SHAREHOUSE ? m->z - 4.45f : m->z - 2.46f};
        if (crossing) guideCrossing(p, to);
        return true;
    }
    if (id == WORKS_TARGET && p->area == FIELD) {
        *to=(Point){152,46};
        if(crossing) guideCrossing(p,to);
        return true;
    }
    if (id == -4 && arrivedPlace(g) >= 0) {
        const Waymark *m = waymarks + arrivedPlace(g);
        *to = (Point){m->x, m->z};
        return true;
    }
    if (id == -4 && flagIndex(g) >= 0 && p->area == FIELD) {
        *to = flagPoint(p, flagIndex(g));
        if (crossing)
            guideCrossing(p, to);
        return true;
    }
    if (id == -4 && (g->pin == 0 || g->pin > nlandmarks || g->pin < -NMARKS ||
                     (g->pin < 0 && p->area != FIELD)))
        return false;
    if ((id == ROAD_TARGET || (id == -4 && g->pin<0)) && p->area==FIELD) {
        const Waymark *m=waymarks+(id==ROAD_TARGET ? roadLead(p) : -g->pin-1);
        *to=(Point){m->x,m->z};
        if(crossing) guideCrossing(p,to);
        return true;
    }
    if (id == STAG_TARGET) {
        if (p->area != BLACKROOT || !stagCalled(p))
            return false;
        *to = g->stag.active ? g->stag.at : whiteTrail[stagBend(p)];
        return true;
    }
    if (id == PETAL_TARGET) {
        const WindFlower *f = nextLily(p);
        if (!f)
            return false;
        *to = onLily(p) == f || g->y > 0 ? f->petal : f->bud;
        return true;
    }
    if (id == SIGNAL_TARGET) {
        const Signal *s = signalAt(p->area);
        if (!s)
            return false;
        *to = onDisk(p) ? s->vane : s->disk;
        return true;
    }
    if (id == WILD_TARGET) {
        if (preview && unseenKind(p) >= IVI_PAGES)
            return false;
        *to = preview ? animalTrail(g, unseenKind(p)) : animalLead(g);
        return true;
    }
    if (id == -10)
        id = nextApple(p);
    if (id == -11) {
        *to = circuit[p->riding - 2];
        return true;
    }
    if (id == -1)
        return false;
    if (id == -5)
        *to = stoneAt(p->steps);
    else if (id == -6) {
        int k = traceLight(p->mirrors).target;
        *to = (Point){sites[k].x, sites[k].z};
    } else if (id == COACH_TARGET) {
        *to = (Point){g->enemy[CAPTAIN].x, g->enemy[CAPTAIN].z};
    } else if (id == -2 || id == -7 || id == -8 || id == -9) {
        const Enemy *foe = g->enemy + (id == -2   ? ROAD_HOUND
                                       : id == -7 ? BRASS_KEEPER
                                       : id == -8 ? CACHE_STONE
                                                  : WOOD_MOTH);
        *to = (Point){foe->x, foe->z};
    } else {
        if (id == -4)
            id = landmarks[g->pin - 1].site;
        if (id == -3) {
            float best = 1e6;
            for (int i = HERB1; i <= HERB4; i++) {
                if (p->picked & (1 << (i - HERB1)))
                    continue;
                float d = dist(p->x - sites[i].x, p->z - sites[i].z);
                if (d < best) {
                    best = d;
                    id = i;
                }
            }
        }
        if ((unsigned)id >= SITES)
            return false;
        Site site=task->site==-4 ? sites[id] : liveSite(g,id);
        *to = (Point){site.x,site.z};
    }
    if (!crossing) return true;
    if (p->area == SPINE)
        byTheLake(p, to);
    if (p->area == FIELD) {
        if (fabsf(p->x)>58 || fabsf(to->x)>58)
            guideCrossing(p,to);
        else if (p->z < 23 && to->z > 31)
            *to = (Point){0, 23};
        else if (p->z > 33 && to->z < 25)
            *to = (Point){0, 33};
        else if (p->z >= 23 && p->z <= 33 && (p->z - 28) * (to->z - 28) <= 0) {
            bool approach = fabsf(p->x) > 1.55f;
            *to = (Point){0, ((to->z > 28) != approach) ? 33 : 23};
        } else if (p->z > 24 && p->z < 32)
            *to = (Point){0, to->z > 28 ? 33 : 23};
    } else if (p->area == BELLWATER && id == TIDE_DOOR && p->x <= 1.56f && p->z > 50) {
        if (fabsf(p->z - 58.28f) > 1)
            *to = (Point){-6.28f, 58.28f};
    } else if (p->area == BELLWATER && p->z > 56.8f && p->x >= -4.91f && p->x < 1.61f) {
        *to = (Point){-6.28f, 58.28f};
    } else if (p->area == BELLWATER && p->x * (id == TIDE_DOOR ? -1 : to->x) <= 0) {
        if (fabsf(p->z - 12) > 1.7f)
            *to = (Point){p->x < 0 ? -7 : 7, 12};
        else if (fabsf(p->x) < 5 || fabsf(to->z - 12) > 1.7f)
            *to = (Point){to->x < 0 || id == TIDE_DOOR ? -7 : 7, 12};
    } else if (p->area == HUSH && id != WELL && !clear(HUSH, p->x, p->z, to->x, to->z)) {
        // Pass the central well on its nearest open side.
        if (fabsf(to->z) > 10)
            *to = (Point){p->x < 0 ? -4.56f : 4.56f, 0};
        else
            *to = (Point){0, p->z > 0 ? 4.56f : -4.56f};
    }
    return true;
}

// Keep the simple crossing hints for special traversal and as a fallback
// if there is no walking route from the player's current position.
bool waypoint(const Game *g,Point *to) { return locate(g,to,true,goal(g),false); }
bool destination(const Game *g,Point *to) { return locate(g,to,false,goal(g),false); }

// In the contents the player can compare stories before making a choice.
// Bypass any active pin, avoid crossing an arch, and leave route state alone.
int questMetres(const Game *g, int id) {
    const Save *p = &g->p;
    if (!outside(p->area) || completed(p,id))
        return -1;
    const Task *task = questStep(g,id);
    Point to;
    if (gateAt(task->site) || !locate(g,&to,false,task,true))
        return -1;
    return (int)roundf(dist(to.x-p->x,to.z-p->z));
}

int discovered(const Save *p) {
    int count = 0;
    for (int i = 0; i < nlandmarks; i++)
        count += visibleMark(p, i);
    return count;
}
int mapLandmark(const Save *p, int row) {
    if (row <= 0)
        return -1;
    for (int i = 0; i < nlandmarks; i++)
        if (visibleMark(p, i) && !--row)
            return i;
    return -1;
}
// The local map belongs to the traveler. The page is just a bookmark,
// even if the story is unfinished or names a different part of the world.
static void chapterMap(Game *g) {
    g->mapChapter = g->row + 1;
    g->page = MAP;
    g->desk.mode = ATLAS_CLOSED;
    g->peopleChart = false;
    g->chartPan = 0;
    g->regionChart = g->p.area == FIELD && dist(g->p.x, g->p.z - 25) > 58;
    g->row = g->p.area == KITE_SEA ? g->flight.goal : 0;
}

// Only an explicit choice in the book, the notices or the ideas can
// replace the active pin. pinDirection also records a saved detour ending.
void followChapter(Game *g, bool map) {
    int id = g->row;
    if (completed(&g->p, id))
        return;
    bool changed = g->p.tracked != id;
    trackQuest(g, id);
    if (changed)
        g->save = 1;
    if (map) {
        chapterMap(g);
        showJourney(g);
    } else {
        g->page = PLAY;
        note(g, runningCourse(g->p.riding) && id != Q_RIDE
                    ? "Following after Rowan's run" : "Following this quest");
    }
}

void backToChapter(Game *g) {
    g->page = BOOK;
    g->bookTab = QUESTS;
    g->row = g->mapChapter ? g->mapChapter - 1 : g->p.tracked;
    g->mapChapter = 0;
}

void journalTab(Game *g, int tab) {
    if ((unsigned)tab >= BOOK_TABS || g->page != BOOK || tab == g->bookTab) return;
    g->bookTab = tab;
    g->respond = 0;
    g->hint = 0;
    if (g->bookTab == OUTFITS) {
        g->row = g->outfitTimer ? g->newOutfit : outfitRow(g->p.outfit);
        g->outfitTimer = 0;
        g->spin = 0;
        g->closeUp = false;
        g->notice = 0;
        return;
    }
    g->row = g->bookTab == QUESTS
                 ? g->p.tracked
                 : (g->bookTab == FRIENDS && !adopted(&g->p, HARE) && adopted(&g->p, BELLWING)
                        ? BELLWING
                        : 0);
    g->notice = 0;
}

void journalInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (g->page == MAP && g->far.look) {
        lookInput(g, h);
        return;
    }
    if (h & SELECT) {
        g->desk.mode = ATLAS_CLOSED;
        g->page = PLAY;
        return;
    }
    if ((h & START) && (g->page == MAP || (g->page == BOOK && g->bookTab == QUESTS))) {
        openFarMap(g);
        return;
    }
    if (g->page == BOOK && g->bookTab == SKILLS && (g->p.school & MET_CRESS) &&
        (h & SPRINT) && !(h & (B | START | SELECT))) {
        g->mill = (Millrace){0};
        millPage(g, MILL_NOTES);
        return;
    }
    if (g->page == BOOK && g->bookTab == FRIENDS && g->hint && (h & B)) {
        g->hint = g->respond = 0;
        g->sound = RUSTLE;
        return;
    }
    if (g->page == BOOK && g->bookTab == FRIENDS && g->p.braid && (h & SPRINT) && !(h & B)) {
        g->hint = g->respond = 0;
        openFinders(g);
        return;
    }
    if (g->page == BOOK && g->bookTab == PACK && (h & SHOT) && !(h & B) &&
        (g->p.amber & AMBER_RETURN)) {
        readFreight(g);
        return;
    }
    if (g->page == BOOK && g->bookTab == PACK && (h & SPRINT) && !(h & B)) {
        openMoney(g);
        return;
    }
    if (g->page == BOOK && g->bookTab == QUESTS && (h & SPRINT) && !(h & B)) {
        openContents(g);
        showLeads(g);
        return;
    }
    if (g->page == BOOK && g->bookTab == QUESTS && (h & SHOT) && !(h & B)) {
        openContents(g);
        return;
    }
    int d = !!(h & DOWN) - !!(h & UP);
    if (g->page == MAP) {
        if (g->p.area == FIELD && g->desk.mode) {
            atlasInput(g, c);
            return;
        }
        if (!g->row && (h & SPRINT) && !(h & B) && showJourney(g))
            return;
        if (g->p.area == FIELD && !g->peopleChart && (h & SHOT) && !(h & B)) {
            atlasOpen(g);
            return;
        }
        if (g->p.area == KITE_SEA) {
            g->row = (g->row + d + PERCHES) % PERCHES;
            if (h & B) {
                backToChapter(g);
            } else if (h & A) {
                g->flight.goal = g->row;
                g->flight.looking = 0;
                g->flight.steer = true;
                g->page = PLAY;
            }
            return;
        }
        if (ownMap(g->p.area) || g->p.area == TRAINING) {
            if (h & B) {
                backToChapter(g);
                return;
            }
            int rows = mapRows(g);
            g->row = (g->row + rows + d) % rows;
            if (h & A) {
                if (!g->row) {
                    if (g->pin)
                        pinDirection(g, 0);
                } else {
                    int i = mapSpot(g, g->row);
                    if (i >= 0)
                        markSpot(g, i);
                }
                g->page = PLAY;
            }
            return;
        }
        if (g->p.area==FIELD && (h&Y)) {
            g->peopleChart=!g->peopleChart;
            g->chartPan=0;
            g->row=g->peopleChart && g->pin>nlandmarks ? residentRow(&g->p,g->pin-nlandmarks-1) : 0;
            return;
        }
        if (g->p.area==FIELD && g->peopleChart) {
            int count=townSize(&g->p);
            g->row=(g->row+count+d)%count;
            if (h&B) {
                g->peopleChart=false;
                g->row=0;
            } else if (h&A) {
                int id=residentAt(&g->p,g->row);
                pinDirection(g, nlandmarks + 1 + id);
                g->page=PLAY;
                note(g,findResident(id)->goal);
            }
            return;
        }
        if (g->p.area == FIELD && (h & (LEFT | RIGHT)) && !(h & B)) {
            listStops(g);
            return;
        }
        if (g->p.area==FIELD && (h & X)) {
            g->regionChart=!g->regionChart;
            g->chartPan=0;
            g->row=0;
            return;
        }
        if (g->p.area==FIELD && g->regionChart) {
            int n = 1 + (readCount(&g->p) ? readCount(&g->p) : visitCount(&g->p));
            if (d) g->chartPan=0;
            else if (h & (L | R)) {
                int mark=markedPlace(&g->p,g->row);
                float z=mark<0 ? g->p.z:waymarks[mark].z;
                float x = mark < 0 ? g->p.x : waymarks[mark].x;
                int sheet = g->chartPan ? (g->chartPan < 0 ? 0 : g->chartPan)
                                        : surveyAt(blockX(x), blockZ(z));
                if (!g->chartPan && x > 238)
                    sheet = PASS_SHEET;
                sheet = (sheet + (h & L ? SURVEY_COUNT - 1 : 1)) % SURVEY_COUNT;
                g->chartPan=sheet?sheet:-1;
                g->row=0;
                return;
            }
            g->row=(g->row+n+d)%n;
            if(h & B) {
                backToChapter(g);
            } else if(h&A) {
                pinDirection(g, -1 - markedPlace(&g->p, g->row));
                g->page=PLAY;
            }
            return;
        }
        if (h & B) {
            backToChapter(g);
            return;
        }
        int n = mapRows(g);
        g->row = (g->row + n + d) % n;
        if (h & A) {
            int i = mapSpot(g, g->row);
            if (i >= 0)
                markSpot(g, i);
            else
                pinDirection(g, mapLandmark(&g->p, g->row) + 1);
            g->page = PLAY;
        }
        return;
    }
    if (h & B) {
        g->page = PLAY;
        return;
    }
    int tab = !!(h & (RIGHT | R)) - !!(h & (LEFT | L));
    if (tab) {
        journalTab(g, (g->bookTab + BOOK_TABS + tab) % BOOK_TABS);
        return;
    }
    if (g->bookTab == OUTFITS) {
        wardrobe(g, c);
        return;
    }
    if (g->bookTab == FRIENDS) {
        handleFriends(g, c);
        return;
    }
    if (g->bookTab == QUESTS) {
        StoryPages book = bookPages(&g->p);
        int row = pageRow(book, g->row), n = pageCount(book);
        g->row = pageAtRow(book, row < 0 ? 0 : (row + d + n) % n);
    } else {
        int n = g->bookTab == SKILLS ? SKILL_COUNT + (g->p.club & IN_CLUB ? TRADES : 0)
                                     : weaponCount(&g->p);
        g->row = (g->row + d + n) % n;
    }
    if (d)
        g->hint = 0;
    if (g->bookTab == QUESTS) {
        if ((h & Y) && g->row == Q_DEBT && (g->p.debt & CASE_BEGUN)) {
            debtFile(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_TRESTLE && (g->p.quay & CASE_BEGUN)) {
            quayFile(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_SUNDRIFT && (g->p.sundrift & MET_TAVI)) {
            readSands(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_TALLRAIN && (g->p.tallrain & FERRY_SHEET)) {
            readRain(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_VOYAGE && (g->p.passage & ADRIFT)) {
            bearingFile(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_THIRD && g->p.thirdCup) {
            cupFile(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_MINUTE && g->p.minuteCase) {
            minuteFile(g, true);
            return;
        }
        if ((h & Y) && g->row == Q_CASE && g->p.riverCase) {
            riverFile(g, true);
            return;
        }
        if (h & Y)
            g->hint = !g->hint;
        // Reading wins a simultaneous A/X press. The board has its own
        // explicit "Map + follow" action, so it never needs a chord.
        if (h & A) {
            chapterMap(g);
            return;
        }
        if ((h & X) && completed(&g->p, g->row)) {
            int next = nextQuest(&g->p, g->row);
            if (next >= 0) {
                g->row = next;
                g->hint = false;
                g->sound = RUSTLE;
            } else if (loosePage(&g->p)) {
                g->hint = g->hint == 2 ? 0 : 2;
                g->sound = RUSTLE;
            } else {
                g->page = PLAY;
                note(g, "All quests complete. The road is yours!");
            }
            return;
        }
        if (h & X)
            followChapter(g, false);
    } else if (g->bookTab == SKILLS && (h & Y) && keepsakes(&g->p)) {
        openKeepsakes(g);
    } else if (g->bookTab == SKILLS && (h & A) && g->row >= SKILL_COUNT) {
        openClubBook(g, g->row - SKILL_COUNT);
    } else if (g->bookTab == SKILLS && (h & A)) {
        g->page = SUNMARKS;
        g->markLesson = g->markGrowth = false;
        g->notice = 0;
        g->markSlot = g->p.moonMark == marks[g->row].id ||
                      (g->p.sunMark && !g->p.moonMark && g->p.sunMark != marks[g->row].id);
    } else if (g->bookTab == SKILLS && (h & X)) {
        g->wild.binding = false;
        g->page = FIELD_GUIDE;
        indexBook(g, false);
        g->folioView = LEAF_PAGE;
        g->row = 0;
    } else if (g->bookTab == PACK && (h & X) && g->p.weapon) {
        int id = gear[g->row].id;
        g->lesson.form = id == MAUL    ? SWING_BELL
                         : id == SWORD ? SWEEP_OUT
                         : id == BOW   ? DRAW_BOW
                                       : KINDLE;
        g->lesson.time = 0;
        g->spin = 0;
        g->page = MOVES;
    } else if (g->bookTab == PACK && (h & Y)) {
        g->page = SUPPLIES;
        g->row = 0;
        g->notice = 0;
    } else if (g->bookTab == PACK && (h & A) && g->p.weapon) {
        int id = gear[g->row].id;
#if defined(__APPLE__)
        // The named choices are absolute. Walk the same earned set as
        // the original pack and commit just the selected weapon once.
        unsigned choice = h & PACK_VARIANT;
        if (choice) {
            Save next = g->p;
            for (int i = 0; i < 2 && equipArm(&next, id, true); ++i) {
                unsigned option = id == SWORD && longReady(&next) ? PACK_LONGWATCH :
                                  holds(&next, id) ? PACK_TREASURE : PACK_ORIGINAL;
                if (option == choice && next.arms != g->p.arms) {
                    g->p = next;
                    g->save = 1;
                    g->sound = STEEL;
                    return;
                }
            }
            return;
        }
#endif
        bool again = g->p.weapon == id;
        if (equipArm(&g->p, id, again) && again)
            g->save = 1;
        g->sound = STEEL;
    }
}
