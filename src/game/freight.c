#include "game.h"

// Permanent order (also the job bits). Supply demand at a stop is a
// once-only commission. Its reward cannot be farmed with the free cart.
const Contract runs[RUNS] = {
    {12,
     3,
     109,
     -1,
     24,
     {-88.44f, -27.86f},
     {.item = SUN_TEA, .coins = -6},
     {{{TROUT, 2}, 12}, {{STARBLOOM, 3}, 12}},
     "Iron tyres",
     "Three woods",
     "Find the muddy boots west of town.",
     "Steel on the rims. I can mend a rope on the road, but a wheel needs a fire."},
    {24,
     6,
     103,
     GOLDEN_MILL,
     29,
     {79.66f, -67.71f},
     {.item = COMB, .coins = -4},
     {{{SUPPER, 2}, 24}, {{SKY_GLASS, 2}, 24}},
     "Market awning",
     "Gannet turn",
     "Visit the windmill at Gannet Farm.",
     "A stall for the farmers. Mum used to say you can tell a good market by the smell of bread."},
    {42,
     10,
     106,
     SPLIT_MILL,
     45,
     {144.12f, 55.12f},
     {.item = SKY_GLASS, .coins = -8},
     {{{NECTAR, 3}, 26}, {{COMB, 4}, 23}},
     "The rope shop",
     "Greywater rise",
     "Visit the split wheel in Greywater.",
     "A roof over the bench at last. I'll make a sling for every jar the mill can fill."},
    {68,
     16,
     108,
     WATCH_SEAL,
     72,
     {262.48f, 12.25f},
     {.item = SUPPER, .coins = -10},
     {{{SUPPER, 3}, 39}, {{SKY_GLASS, 4}, 40}},
     "Two teams",
     "Drover's notch",
     "Reach the gate of the Last Watch.",
     "We'll run two teams. The one coming downhill can help haul the other up the pass."},
    {104,
     24,
     115,
     TIDE_COURT,
     138,
     {28.14f, -543.16f},
     {.item = NECTAR, .coins = -7},
     {{{NECTAR, 5}, 48}, {{SUN_TEA, 6}, 48}},
     "Six Feet Trading",
     "Copper bend",
     "Visit the tide court in Saltwake.",
     "A line all the way to the sea. Dad wanted to call it Hobb and Daughter. Penny had a word."}};
_Static_assert(RUNS == 5, "Migrate the two work masks before adding lines");
_Static_assert(29 * RESERVE_DAYS * DAY_TICKS < (1 << 24), "Credit must fit the agreement record");

int delivered(const Save *p, int row) {
    if ((unsigned)row >= RUNS)
        return 0;
    if (p->dispatch & (1u << row))
        return 1;
    if (p->dispatch & (1u << (row + RUNS)))
        return 2;
    return 0;
}
int unitCost(const Save *p, int row) {
    return (unsigned)row >= RUNS ? 0 : -runs[row].offer.coins - (delivered(p, row) == 1);
}
int spendToDate(int tier) {
    int sum = 0;
    for (int i = 0; i < tier && i < RUNS; i++)
        sum += runs[i].cost;
    return sum;
}
int freightRate(const Save *p, int tier) {
    if (tier < 1 || tier > RUNS)
        return 0;
    return runs[tier - 1].rate + __builtin_popcount((p->dispatch >> RUNS) & ((1u << tier) - 1));
}
int tillLimit(const Save *p) {
    return freightRate(p, p->partnership) * RESERVE_DAYS;
}
// Everything you own except the wagon, and what's in the jars there
int otherJars(const Save *p, int *coins) {
    int n = 0, sum = 0;
    for (int k = 0; k < BUSINESSES; k++)
        if (k != WAGON_TRADE && business(p, k).owned) {
            n++;
            sum += business(p, k).waiting;
        }
    if (coins)
        *coins = sum;
    return n;
}
// Only once every line is yours. Before that the coins are better in a wheel.
bool roundOffered(const Save *p) {
    return p->partnership == RUNS && !(p->dispatch & PENNY_ROUND) && otherJars(p, NULL) >= ROUND_JARS;
}
bool validFreight(const Save *p) {
    unsigned d = p->dispatch, w = p->amber;
    if ((unsigned)p->partnership > RUNS || (d & ~DISPATCH_MASK))
        return false;
    if (p->partnership && !(w & AMBER_RETURN))
        return false;
    if ((d & PENNY_ROUND) && p->partnership != RUNS)
        return false;
    if ((unsigned)p->till > (unsigned)(tillLimit(p) * DAY_TICKS))
        return false;
    if ((d & EARLY_HOBB) && (!(w & MET_HOBB) || (d & LATE_HOBB)))
        return false;
    if ((d & LATE_HOBB) && !(w & AMBER_RETURN))
        return false;
    if ((d & FIRST_BARGE) && (!(w & HATCH_FREE) || (d & FIRST_WEIGHHOUSE)))
        return false;
    if ((d & (FIRST_WEIGHHOUSE | FIRST_BARGE)) && !(w & SAW_FAIR))
        return false;
    for (int i = 0; i < RUNS; i++) {
        if ((d & (1u << i)) && (d & (1u << (i + RUNS))))
            return false;
        if (delivered(p, i) && !openForBusiness(p, i))
            return false;
    }
    return true;
}

// A day of trade has the same length as a day of walking. Skips never
// pass through here. Give the player ten seconds to look around after
// taking a step. Idling, opening the book and loading can't renew that.
void serveCustomers(Game *g, bool traveling) {
    Save *p = &g->p;
    // Even without a business, a ticket can be earning its next stamp.
    // Standing still, the ten-second grace and skipping to dawn do not count.
    if (traveling && p->ferryWalk)
        --p->ferryWalk;
    if (!inBusiness(p))
        return;
    if (traveling)
        g->deskBook.working = 600;
    else if (!g->deskBook.working)
        return;
    else
        --g->deskBook.working;
    settleJars(g);
    welcomeGuests(g);
    mindShop(g);
    if (!p->partnership)
        return;
    int rate = freightRate(p, p->partnership);
    int cap = rate * RESERVE_DAYS * DAY_TICKS;
    if (p->till >= cap)
        return;
    int before = p->till;
    p->till += rate;
    if (p->till > cap)
        p->till = cap;
    if (before < DAY_TICKS && p->till >= DAY_TICKS && !g->notice && !g->fight.conflict)
        note(g, "A coin at the wagon! Pack   /   R2   Ledger");
    if (before / DAY_TICKS != p->till / DAY_TICKS)
        g->save = 1;
}

int coachStop(int row) {
    if ((unsigned)row < RUNS)
        for (int j = 0; j < nsigns; j++)
            if (signs[j].key == runs[row].key)
                return j;
    return -1;
}
bool lineVisited(const Save *p, int row) {
    return (unsigned)row < RUNS &&
           (row == 0 ? (p->amber & BOOT_MARK) != 0 : visitedPlace(p, runs[row].destination));
}
bool openForBusiness(const Save *p, int row) {
    return row < p->partnership && lineVisited(p, row);
}
int returnRun(const Save *p, int sign) {
    if ((unsigned)sign < (unsigned)nsigns)
        for (int i = 0; i < p->partnership && i < RUNS; i++)
            if (runs[i].key == signs[sign].key && lineVisited(p, i))
                return i;
    return -1;
}

static const char *journeyProblem(const Game *g, int row, bool home) {
    if (!openForBusiness(&g->p, row))
        return "Visit on foot before booking a seat";
    if (g->fight.conflict || g->attack || g->dodge)
        return "Wait until the road is clear";
    if (g->p.area != FIELD || g->y > .01f || g->gait.over || g->gait.gliding || g->cart.active ||
        g->line.active || g->parade.active || runningCourse(g->p.riding))
        return "Come back on firm ground";
    if (home && nearbySign(g) != coachStop(row))
        return "Stand by the sign";
    return NULL;
}

// Check the arrival after the time change, including the residents at
// their new positions. Roll back the whole trip if a future house overlaps.
static bool ride(Game *g, int row, bool home) {
    Point pt = home ? (Point){-9.02f, -22.66f} : runs[row].stop;
    int sign = coachStop(row);
    if (sign < 0 || solid(FIELD, pt.x, pt.z, .4f))
        return false;
    Game next = *g;
    passTime(&next.p, runs[row].minutes * MINUTE_TICKS);
    dismount(&next);
    int pin = next.pin;
    enter(&next, FIELD, pt.x, pt.z);
    next.pin = pin;
    next.viaSign = 0;
    next.guide = (GuidePath){0};
    next.party = (Party){.area = -1};
    next.p.yaw = next.face = home ? 0 : atan2f(signs[sign].x - pt.x, signs[sign].z - pt.z);
    next.page = PLAY;
    next.row = 0;
    next.deskBook.working = 0;
    next.fight.hand = (Handling){.id = next.p.weapon, .length = UNFOLDED};
    next.moving = 0;
    next.target = nearest(&next);
    if (occupied(&next, FIELD, pt.x, pt.z, .37f) || (!home && nearbySign(&next) != sign))
        return false;
    tendTern(&next, true);
    follow(&next);
    updateCamera(&next, true);
    Save resting = safeProfile(&next);
    if (!valid(&resting))
        return false;
    *g = next;
    note(g, home ? "Back at the Amber Caravan" : "A at the sign, then Y for the wagon");
    return true;
}

static void review(Game *g, int action) {
    g->deskBook.review = action;
    g->deskBook.agree = false;
    g->notice = 0;
    g->sound = UI;
}
void openFreight(Game *g) {
    g->page = WAYBILL;
    g->row = 0;
    g->deskBook.tab = ACCOUNTS;
    g->deskBook.copy = false;
    review(g, BROWSING);
}
void readFreight(Game *g) {
    g->deskBook.bookmark = g->row;
    openFreight(g);
    g->deskBook.copy = true;
}
bool offerPassage(Game *g) {
    int row = returnRun(&g->p, g->inspected);
    if (row < 0)
        return false;
    openFreight(g);
    g->row = row;
    review(g, HOMEWARD);
    return true;
}

const char *freightProblem(const Game *g, int action) {
    const Save *p = &g->p;
    int k = p->partnership, row = g->row;
    if (g->deskBook.copy || !(p->amber & AMBER_RETURN))
        return "Visit the wagon in Brindlewick";
    if (action == BACK_RUN) {
        if ((unsigned)k >= RUNS)
            return "All routes funded";
        return p->gold < runs[k].cost ? "Need more coins" : NULL;
    }
    if (action == HIRE_ROUND)
        return !roundOffered(p) ? "Penny's already on it" : p->gold < ROUND_PRICE ? "Need more coins" : NULL;
    if ((unsigned)row >= RUNS || row >= k)
        return "Fund this run at the wagon";
    if (action == BUY_GOODS) {
        Save tmp = *p;
        return buyCargo(&tmp, row);
    }
    if (action == OUTBOUND || action == HOMEWARD)
        return journeyProblem(g, row, action == HOMEWARD);
    if (action != LOAD_MEAL && action != LOAD_TOOLS)
        return "No such order";
    if (!openForBusiness(p, row) || nearbySign(g) != coachStop(row))
        return "Take the goods to the sign";
    if (delivered(p, row))
        return "This post is already supplied";
    const Request *order = &runs[row].request[action == LOAD_TOOLS];
    if (p->gold > MAX_COINS - order->price)
        return "Make room in your purse first";
    if (stock(p, order->cargo.item) < order->cargo.count)
        return "Bring the goods in your pack";
    return NULL;
}

static void paid(Game *g, const char *message) {
    review(g, BROWSING);
    note(g, message);
    g->sound = CHIME;
    g->save = 1;
}
// The wagon's own till first, then each jar in the order Money lists them.
// What won't fit in the purse stays in the jar it came from.
static void collectRound(Game *g) {
    Save *p = &g->p;
    int got = 0, left = 0;
    for (int k = 0; k < BUSINESSES; k++) {
        int waiting = business(p, k).waiting, n = canCollect(p, waiting);
        int *till = k == WAGON_TRADE ? &p->till : k == INN_TRADE ? &p->innTill : tradeTill(p, k - FIRST_SHOP);
        *till -= n * DAY_TICKS;
        p->gold += n;
        got += n;
        left += waiting - n;
    }
    if (!got) {
        note(g, left ? "Purse full. Penny will hang on to it." : "No whole coins to collect yet");
        return;
    }
    char text[96];
    snprintf(text, sizeof text, left ? "Penny brought %d   /   %d still here" : "Penny brought %d. Not one bite mark.", got, left);
    paid(g, text);
}
static void collectShare(Game *g) {
    Save *p = &g->p;
    if (p->dispatch & PENNY_ROUND) {
        collectRound(g);
        return;
    }
    int n = p->till / DAY_TICKS;
    if (!n) {
        note(g, "No whole coins to collect yet");
        return;
    }
    if (p->gold == MAX_COINS) {
        note(g, "Purse full. Your share stays here.");
        return;
    }
    n = canCollect(p, n);
    p->till -= n * DAY_TICKS;
    p->gold += n;
    char text[96];
    snprintf(text, sizeof text, "Collected %d   /   %d still here", n, p->till / DAY_TICKS);
    paid(g, text);
}
static void confirm(Game *g, int action) {
    Save *p = &g->p;
    int i = g->row;
    const char *why = freightProblem(g, action);
    if (why) {
        note(g, why);
        return;
    }
    if (action == BACK_RUN) {
        p->gold -= runs[p->partnership].cost;
        ++p->partnership;
        paid(g, "The new run is yours. Try Stock and Routes.");
    } else if (action == HIRE_ROUND) {
        p->gold -= ROUND_PRICE;
        p->dispatch |= PENNY_ROUND;
        paid(g, "Penny has her own basket. She's off!");
    } else if (action == BUY_GOODS) {
        const char *issue = buyCargo(p, i);
        if (issue)
            note(g, issue);
        else
            paid(g, "Packed for the road");
    } else if (action == HOMEWARD || action == OUTBOUND) {
        if (!ride(g, i, action == HOMEWARD))
            note(g, "That stop is busy. Try again later.");
    } else {
        bool trade = action == LOAD_TOOLS;
        const Request *order = &runs[i].request[trade];
        Save next = *p;
        if (!changeStock(&next, order->cargo.item, -order->cargo.count))
            return;
        next.dispatch |= 1u << (i + (trade ? RUNS : 0));
        next.gold += order->price;
        *p = next;
        paid(g, trade ? "Tools delivered. One more coin a day."
                      : "Supplied! One coin off this line's stock.");
        g->row = i;
        g->deskBook.review = HOMEWARD;
    }
}

void freightInput(Game *g, unsigned h) {
    if (!h)
        return;
    int tab = g->deskBook.tab, action = g->deskBook.review;
    int k = g->p.partnership;
    if (action) {
        bool atPost = action >= HOMEWARD;
        if ((h & B) || ((h & A) && !g->deskBook.agree)) {
            if (atPost && action == HOMEWARD) {
                g->page = SIGNPOST;
                g->row = 0;
                g->notice = 0;
            } else
                review(g, atPost ? HOMEWARD : BROWSING);
            return;
        }
        if (action == HOMEWARD && (h & X) && !delivered(&g->p, g->row)) {
            review(g, LOAD_MEAL);
            return;
        }
        if (action >= LOAD_MEAL && (h & X)) {
            review(g, action == LOAD_MEAL ? LOAD_TOOLS : LOAD_MEAL);
            return;
        }
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            g->deskBook.agree = !g->deskBook.agree;
            g->notice = 0;
            return;
        }
        if (h & A)
            confirm(g, action);
        return;
    }
    if (h & (B | START | SELECT)) {
        g->page = g->deskBook.copy ? BOOK : PLAY;
        g->row = g->deskBook.copy ? g->deskBook.bookmark : 0;
        g->notice = 0;
        return;
    }
    if (h & (L | R | LEFT | RIGHT)) {
        int step = (h & (L | LEFT)) ? -1 : 1;
        g->deskBook.tab = (tab + DESK_TABS + step) % DESK_TABS;
        g->row = 0;
        g->notice = 0;
        return;
    }
    if (tab == ACCOUNTS) {
        if (g->deskBook.copy && (h & X)) {
            pinDirection(g, nlandmarks + 1 + IRIS_WAIN);
            g->page = PLAY;
            g->row = 0;
            g->sound = CHIME;
            note(g, "Iris   /   The Amber Caravan");
            return;
        }
        if (!g->deskBook.copy) {
            if ((h & X) && k < RUNS)
                review(g, BACK_RUN);
            else if ((h & X) && roundOffered(&g->p))
                review(g, HIRE_ROUND);
            else if ((h & A) && k)
                collectShare(g);
        }
        return;
    }
    if (h & (UP | DOWN)) {
        g->row = (g->row + ((h & UP) ? -1 : 1) + RUNS) % RUNS;
        g->notice = 0;
        return;
    }
    if (g->deskBook.copy)
        return;
    if ((h & A) && g->row < k) {
        if (tab == STOCKROOM)
            review(g, BUY_GOODS);
        else if (lineVisited(&g->p, g->row))
            review(g, OUTBOUND);
        else
            note(g, runs[g->row].visit);
    }
}
