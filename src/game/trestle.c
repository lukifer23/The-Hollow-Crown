#include "game.h"
#include <stdlib.h>

// Walkways and shops have fixed addresses. The paint shop rides on
// floats. Only turning the watch at the bell changes this local tide.
int loadedSlip(const Save *p) {
    return p->quay & FLOOD_UP ? FLOOD_SLIP : EBB_SLIP;
}
int ribbonSlip(const Save *p) {
    if (p->quay & MARK_DOOR)
        return loadedSlip(p);
    if (p->quay & MARK_RING)
        return p->quay & MARKED_EAST ? FLOOD_SLIP : EBB_SLIP;
    return -1;
}
int ribbonCost(const Save *p) {
    // Madder ties every bun box. Venn keeps a coil for her partners.
    return tradeShare(p, BAKERY_TRADE) ? 0 : 3;
}
static bool changed(const Save *p) {
    return !!(p->quay & MARKED_EAST) != !!(p->quay & FLOOD_UP);
}
static const Chapter sail = {1,
                             {0, TOWN_FLAG, "Two doors down"},
                             "A post runner has lost an entire house. Somewhere inside it are the "
                             "names of everyone who built Trestle's first sea boat.",
                             "Find the blue pennant on the left by the stern of the Long Table. "
                             "Take the tender south of Saltwake to get aboard."};
static const Chapter look[] = {
    {1,
     {0, NETTY, "The post runner"},
     "A boat is waiting for its makers' names. Netty delivered them. Now the whole house has gone.",
     "Ask Netty in the red satchel. Compare what she remembers with a scrap at the fish market."},
    {1,
     {0, VENN, "A shaving"},
     "Who last worked on the house? Venn has been sharpening a plane.",
     "Ask Venn by the pier. Look at the west steps at low water."},
    {1,
     {0, EBB_SLIP, "At the west steps"},
     "I can look under the door now. The steps are out of the water.",
     "At low water look on the left for a shaving still caught under the door."},
    {1,
     {0, FLOOD_SLIP, "At the fish market"},
     "At high water the market is level with the door. Something in the fish's teeth.",
     "Look in the mouth of the brass fish at the right landing."},
    {1,
     {0, PAINT_TIN, "What the painter ordered"},
     "Two addresses. How much paint?",
     "Look behind the fish market for the big blue tin. Compare the order with the rails."},
    {1,
     {0, TIDE_BELL, "The view from the bell"},
     "I can see both landings from the tide bell. There are marks on the rails.",
     "Look down from the bell. Try the painter's order with the marks on the rails."}};
static const Chapter high = {
    1,
    {0, TIDE_BELL, "Wait for high water"},
    "The fish market is too high above the water. The bell keeps the watch.",
    "At the tide bell across the channel, choose A for high water. Then inspect the fish market on "
    "the right."};
static const Chapter low = {1,
                            {0, TIDE_BELL, "Wait for low water"},
                            "The west steps are under water. The bell keeps the watch.",
                            "At the bell choose A for low water. Then try the steps on the left."};
static const Chapter join = {1,
                             {0, NETTY, "Compare the notes"},
                             "I can match two pairs in my casebook. What happened between tides?",
                             "Y here to read the notes. A on one note and then on its mate. Make "
                             "two pairs. X to test an idea."};
static const Chapter thread = {
    1,
    {0, BUNTING, "A bright thread"},
    "An idea is hardly proof. I'll put a mark where it can be seen from either side.",
    "Get a free length from the rag bin behind the steps. Or ask Venn by the pier."};
static const Chapter test[] = {
    {1,
     {0, EBB_SLIP, "Mark the blue door"},
     "At low water the house is at the steps.",
     "Tie the thread to something that moves. Use the tide bell. Look out for the red bow."},
    {1,
     {0, FLOOD_SLIP, "Mark the blue door"},
     "At high water the house is at the market.",
     "Tie the thread to something that moves. Use the tide bell. Look out for the red bow."}};
static const Chapter turn = {
    1,
    {0, TIDE_BELL, "Turn the tide"},
    "The thread is out. What will move when the tide turns?",
    "A at the tide bell. Watch the house, the red bow and the two mooring rings."};
static const Chapter search[] = {
    {1,
     {0, EBB_SLIP, "A bow by the steps"},
     "The red bow is at the west steps. Time to look at what it marks.",
     "Look on the left. If the thread stayed on the ring, take it back. Try the door itself."},
    {1,
     {0, FLOOD_SLIP, "A bow by the market"},
     "The red bow is at the fish market. Time to look at what it marks.",
     "Look on the right. If the thread stayed on the ring, take it back. Try the door itself."}};
static const Chapter sign = {
    1,
    {0, SHIP_NAMES, "Twenty-three names"},
    "The roll was dry on the floor of the floating shop. Twenty-two names in a column. One in the "
    "margin.",
    "Take the roll to the boat beyond the bell. You can put the names on the prow or on the oars."};
static const Chapter launchStory[] = {
    {0,
     {0, -1, "The name on the bow"},
     "It takes nearly a minute to say the name of the boat. I have yet to hear a single sailor "
     "shorten it.",
     "Ask Venn to make a wind tail. Try a line from the boat. Tell Plum and see Netty."},
    {0,
     {0, -1, "A name to each oar"},
     "The crew read their oars before they set off. Now the people of Trestle can tell you exactly "
     "who brought them home.",
     "Ask Venn to make a wind tail. Try a line from the boat. Tell Plum and see Netty."}};
const Chapter *quayChapter(const Save *p) {
    unsigned k = p->quay;
    if (!k)
        return &sail;
    if (!(k & HOUSE_THEORY)) {
        if (quayPairable(p))
            return &join;
        if (!(k & (CASE_NOTE << POST_KNOCK)))
            return &look[POST_KNOCK];
        if (!(k & (CASE_NOTE << FIRST_SHAVING)))
            return &look[FIRST_SHAVING];
        if (!(k & (CASE_NOTE << BENT_NAIL)) && !(k & FLOOD_UP))
            return &look[BENT_NAIL];
        if (!(k & (CASE_NOTE << EAST_PAPER)))
            return k & FLOOD_UP ? &look[EAST_PAPER] : &high;
        return &low;
    }
    if (k & BOAT_NAMED)
        return &launchStory[!!(k & NAME_OARS)];
    if (k & NAMES_DRY)
        return &sign;
    if (!(k & RED_THREAD))
        return &thread;
    if (!(k & TEST_MARK))
        return &test[!!(k & FLOOD_UP)];
    if (!changed(p))
        return &turn;
    return &search[ribbonSlip(p) == FLOOD_SLIP];
}
const Task *quayTask(const Save *p, int quest) {
    if (quest != Q_TRESTLE || !quayOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &quayChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *quayHint(const Save *p, int quest) {
    return quest == Q_TRESTLE && quayOpen(p) ? quayChapter(p)->hint : NULL;
}
static void earn(Game *g, unsigned bit, int xp) {
    if (g->p.quay & bit)
        return;
    g->p.quay |= bit;
    g->save = 1;
    if (xp)
        gainExperience(&g->p, xp);
}
const char *quayAsk(Game *g, int site) {
    unsigned k = g->p.quay;
    if (!(k & BOAT_NAMED))
        return NULL;
    // The rails and the west steps suffice. Someone meeting Netty for the
    // first time after launch should hear her statement before the coda.
    if (site == NETTY && (k & (CASE_NOTE << POST_KNOCK)) && !(k & NETTY_ROUND)) {
        earn(g, NETTY_ROUND, 0);
        return "My new route is half a street shorter. I stand very still at the fish market. Just "
               "before dinner the last house comes to me.";
    }
    if ((site == SHIP_PLUM || site == BOSUN_PLUM) && !(k & PLUM_LOG)) {
        earn(g, PLUM_LOG, 0);
        return k & NAME_OARS
                   ? "A name to each oar? We shall put ours on the benches. All the names of the "
                     "people who have fed us. Brim will have to sit twice."
                   : "I copied the new boat into my log. Takes up four lines. I put the last name "
                     "in twice. Once as large as the rest. Once as large as I could.";
    }
    return NULL;
}
static void openQuay(Game *g, int mode) {
    g->quay = (Quaybook){.mode = mode};
    g->page = QUAY_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
static void closeQuay(Game *g) {
    g->quay = (Quaybook){0};
    g->page = PLAY;
    g->sound = UI;
}
static const char *slipVisit(Game *g, int site) {
    unsigned k = g->p.quay;
    bool here = site == loadedSlip(&g->p);
    if (site == ribbonSlip(&g->p)) {
        if ((k & MARK_DOOR) && changed(&g->p))
            openQuay(g, QUAY_ROLL);
        else
            openQuay(g, QUAY_KNOT);
    } else if (!here) {
        return site == EBB_SLIP ? "Just a ring above the water. Try the bell for low water. The "
                                  "steps will come out."
                                : "An empty landing. A line of chalk on the rail goes down towards "
                                  "the steps. Wait for high water at the bell.";
    } else if ((k & (RED_THREAD | HOUSE_THEORY)) == (RED_THREAD | HOUSE_THEORY) &&
               !(k & (TEST_MARK | NAMES_DRY))) {
        openQuay(g, QUAY_TIE);
    } else {
        quayNote(g, site == EBB_SLIP ? BENT_NAIL : EAST_PAPER);
    }
    return NULL;
}
const char *quayVisit(Game *g, int site) {
    unsigned k = g->p.quay;
    if (!quayOpen(&g->p))
        return NULL;
    switch (site) {
    case TOWN_FLAG:
        openQuay(g, QUAY_OUT);
        break;
    case PILE_PIER:
        openQuay(g, QUAY_HOME);
        break;
    case NETTY:
        if (!(k & (CASE_NOTE << POST_KNOCK)))
            quayNote(g, POST_KNOCK);
        else
            quayFile(g, false);
        break;
    case VENN:
        if (!(k & (CASE_NOTE << FIRST_SHAVING)))
            quayNote(g, FIRST_SHAVING);
        else if (k & BOAT_NAMED)
            openQuay(g, QUAY_SEW);
        else if (!(k & RED_THREAD))
            openQuay(g, QUAY_SHOP);
        else
            quayFile(g, false);
        break;
    case EBB_SLIP:
    case FLOOD_SLIP:
        return slipVisit(g, site);
    case TIDE_BELL:
        openQuay(g, QUAY_WATCH);
        break;
    case PAINT_TIN:
        quayNote(g, BLUE_CHALK);
        break;
    case BUNTING:
        if (k & RED_THREAD)
            return "Plenty left in the bin. Someone else might need a bit.";
        openQuay(g, QUAY_LOFT);
        break;
    case SHIP_NAMES:
        if (k & BOAT_NAMED)
            openQuay(g, QUAY_LAUNCH);
        else if (k & NAMES_DRY)
            openQuay(g, QUAY_CHOOSE);
        else
            return "An empty strip of brass. A little note says, 'She floats as soon as everyone "
                   "who made her has been thanked. Venn.'";
        break;
    }
    return NULL;
}
int rowlock(const Quaybook *s, int ahead) {
    static const int speed[] = {2, 3, 5};
    int phase = ((s->tick + ahead) * speed[s->lane] + 240 * s->lane) % ROW_TICKS;
    return phase < ROW_TICKS / 2 ? phase - 210 : 630 - phase;
}
int sideWind(const Quaybook *s, bool high) {
    static const int wind[] = {0, -PLANK_SPAN, 2 * PLANK_SPAN};
    return high ? -wind[s->lane] : wind[s->lane];
}
// Holding a skiff is free. Only the optional star requires all three
// first throws on moving targets. No consumable, entry fee or repeat XP.
static void heavingLine(Game *g, unsigned h) {
    Quaybook *s = &g->quay;
    if (s->text) {
        if (h & A) {
            if (s->text == 1)
                ++s->lane;
            s->text = s->aim = s->tick = 0;
            g->sound = RUSTLE;
        }
        return;
    }
    if (!s->flight) {
        int d = !!(h & RIGHT) - !!(h & LEFT);
        if (d && abs(s->aim + d) <= MAX_AIM) {
            s->aim += d;
            g->sound = UI;
        }
        if (h & X) {
            s->hold = !s->hold;
            s->practice = true;
            g->sound = RUSTLE;
        } else if (h & A) {
            s->flight = ROPE_FLIGHT;
            g->sound = WOOD_HIGH;
            return;
        }
    }
    if (!s->hold)
        s->tick = (s->tick + 1) % ROW_TICKS;
    if (!s->flight || --s->flight)
        return;
    int delta = s->aim * PLANK_SPAN + sideWind(s, g->p.quay & FLOOD_UP) - rowlock(s, 0);
    int reach = g->p.tallrain & FAST_KNOT ? 58 : 42;
    if (abs(delta) > reach) {
        s->miss = true;
        s->text = delta < 0 ? 2 : 3;
        g->sound = WOOD_HIGH;
    } else if (s->lane < 2) {
        g->sound = CHIME;
        s->text = 1;
    } else {
        earn(g, LINE_HAND, 20);
        if (!s->practice && !s->miss)
            earn(g, LINE_STAR, 0);
        s->mode = QUAY_LANDED;
        g->sound = TRUE_NOTE;
    }
}
void quayInput(Game *g, Cmd c) {
    Quaybook *s = &g->quay;
    Save *p = &g->p;
    unsigned h = c.hit, k = p->quay;
    if (s->age < 36000)
        ++s->age;
    if (s->mode == QUAY_CHANGE) {
        if (s->age >= 120 || ((h & (A | B | SELECT)) && s->age >= 6))
            closeQuay(g);
        return;
    }
    if (h & (B | SELECT)) {
        if (s->mode == QUAY_CHECK)
            s->mode = QUAY_CHOOSE;
        else if (s->mode == QUAY_PAY)
            s->mode = QUAY_SHOP;
        else
            closeQuay(g);
        return;
    }
    if (s->mode == QUAY_CAST) {
        heavingLine(g, h);
        return;
    }
    if ((s->mode == QUAY_TIE || s->mode == QUAY_CHOOSE) && (h & (UP | DOWN | LEFT | RIGHT))) {
        s->row ^= 1;
        g->sound = UI;
        return;
    }
    if (h & X) {
        if (s->mode == QUAY_LAUNCH)
            openQuay(g, QUAY_CAST);
        else if (s->mode == QUAY_WATCH)
            quayNote(g, BRASS_GUIDES);
        else if (s->mode == QUAY_SHOP || s->mode == QUAY_SEW)
            quayNote(g, FIRST_SHAVING);
        else if (s->mode == QUAY_TIE || (s->mode == QUAY_KNOT && ribbonSlip(p) == loadedSlip(p)) ||
                 s->mode == QUAY_ROLL)
            quayNote(g, loadedSlip(p) == EBB_SLIP ? BENT_NAIL : EAST_PAPER);
        return;
    }
    if (!(h & A))
        return;
    switch (s->mode) {
    case QUAY_OUT:
        if (!k) {
            earn(g, CASE_BEGUN, 0);
            leadQuest(g, Q_TRESTLE);
        }
        closeQuay(g);
        enter(g, TRESTLE, 0, -18);
        g->save = 1;
        break;
    case QUAY_HOME:
        closeQuay(g);
        enter(g, SHIP_DECK, -3.2f, -9.7f);
        g->save = 1;
        break;
    case QUAY_WATCH:
        p->quay ^= FLOOD_UP;
        g->save = 1;
        openQuay(g, QUAY_CHANGE);
        g->sound = TRUE_NOTE;
        break;
    case QUAY_SHOP:
        openQuay(g, QUAY_PAY);
        break;
    case QUAY_PAY:
        if (!(k & RED_THREAD) && p->gold >= ribbonCost(p)) {
            int price = ribbonCost(p);
            p->gold -= price;
            earn(g, RED_THREAD | COUNTER_THREAD | (price ? THREAD_PAID : 0), 0);
            closeQuay(g);
            g->sound = CHIME;
        } else
            s->text = 1;
        break;
    case QUAY_LOFT:
        earn(g, RED_THREAD, 0);
        closeQuay(g);
        g->sound = CHIME;
        break;
    case QUAY_TIE:
        if (!(k & (TEST_MARK | NAMES_DRY))) {
            p->quay |= (s->row ? MARK_RING : MARK_DOOR) | (k & FLOOD_UP ? MARKED_EAST : 0);
            g->save = 1;
        }
        closeQuay(g);
        break;
    case QUAY_KNOT:
        p->quay &= ~(unsigned)(TEST_MARK | MARKED_EAST);
        g->save = 1;
        closeQuay(g);
        break;
    case QUAY_ROLL:
        if ((k & MARK_DOOR) && changed(p)) {
            p->quay &= ~(unsigned)(TEST_MARK | MARKED_EAST);
            earn(g, NAMES_DRY, 45);
            closeQuay(g);
            g->sound = CHIME;
        }
        break;
    case QUAY_CHOOSE:
        s->mode = QUAY_CHECK;
        g->sound = UI;
        break;
    case QUAY_CHECK:
        if ((k & NAMES_DRY) && !(k & BOAT_NAMED)) {
            earn(g, s->row ? NAME_OARS : NAME_PROW, 60);
            openQuay(g, QUAY_LAUNCH);
            g->sound = TRUE_NOTE;
        }
        break;
    case QUAY_LANDED:
    case QUAY_LAUNCH:
        closeQuay(g);
        break;
    case QUAY_SEW:
        p->quay = (k | PENNANT_SEWN) ^ PENNANT_ON;
        g->save = 1;
        closeQuay(g);
        g->sound = WOOD_HIGH;
        break;
    }
}
