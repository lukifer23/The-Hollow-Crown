#include "game.h"
#include "earnings.h"

// Every repair can be paid for with a few coins or with things that anybody
// can pick, catch or be given on a walk. The order never matters.
const Repair repairs[REPAIRS] = {
    [MEND_HEARTH] = {MEND_HEARTH_SITE, 16, {SKY_GLASS, 2}, "The hearth", "Rebuild the hearth",
                     "A jackdaw has been posting sticks down this chimney since the spring. Under them is a very good fireplace.",
                     "The fire takes on the first match. Everybody in the room moves half a step closer. Health, stamina and mana restored."},
    [MEND_KITCHEN] = {MEND_KITCHEN_SITE, 18, {TROUT, 3}, "The kitchen", "Mend the kitchen",
                      "One tap, no handle. The stove has a bird's nest in it, with a label saying 'Finished, thank you'.",
                      "Something is always warm on this stove. The shelf has one of everything, and two of the good spoon."},
    [MEND_ROOMS] = {MEND_ROOMS_SITE, 16, {COMB, 2}, "The guest beds", "Mend the guest beds",
                    "Two beds. One has three legs and the other has five. Somebody was nearly very clever.",
                    "Clean sheets and a hot brick at the bottom. You close your eyes for one moment. It's morning."},
    [MEND_STABLE] = {MEND_STABLE_SITE, 14, {NECTAR, 1}, "The stable", "Mend the stable",
                     "The door's off, and there's a pony standing in the gap anyway. 'He came with the place,' says a note.",
                     "Biscuit the pony puts his whole chin on your shoulder. He's heavier than he looks. He knows."},
    [MEND_GARDEN] = {MEND_GARDEN_SITE, 12, {STARBLOOM, 3}, "The kitchen garden", "Dig the garden",
                     "Nettles, mostly. Under the nettles there are rows. Somebody loved this once.",
                     "Beans, mint, and a row of starblooms that nobody remembers planting."}};
_Static_assert(REPAIRS == 5, "The record holds five repairs");
const char *const signboards[SIGNBOARDS] = {"The Long Rest",    "The Sleepy Heron", "The Blue Door",  "The Warm Boot",
                                            "Lantern House",    "The Odd Spoon",    "Skimmer House", "The Last Biscuit"};
const Color shutterPaints[HOUSE_PAINTS] = {0x2f7fa8, 0xc0473f, 0x4f8f5a, 0xe0a63a};
const int larderGoods[LARDER_GOODS] = {TROUT, COMB, STARBLOOM};

bool mended(const Save *p, int repair) {
    return p->inn & ((unsigned)MENDED << repair);
}
int mendedCount(const Save *p) {
    return __builtin_popcount(p->inn & (((1u << REPAIRS) - 1) * MENDED));
}
int innName(const Save *p) {
    return p->inn / INN_NAME & (SIGNBOARDS - 1);
}
int innPaint(const Save *p) {
    return p->inn / INN_PAINT & (HOUSE_PAINTS - 1);
}
int innShelf(const Save *p) {
    return p->inn / INN_SHELF & (SHELF_THINGS - 1);
}
const char *innTitle(const Save *p) {
    return p->inn & OWN_INN ? signboards[innName(p)] : "Hettie's old inn";
}
// Souvenirs of things already done. Hettie's ladle came with the house.
bool shelfOpen(const Save *p, int thing) {
    switch (thing) {
    case 0:
    case 1:
        return true;
    case 2:
        return p->hold & OWL_BADGE;
    case 3:
        return p->choir & BELL_CHOSEN;
    case 4:
        return p->crypt & EAST_HOARD;
    case 5:
        return p->wild & (PAID_QUARRY << RATTLEBRIAR);
    case 6:
        return p->court & SENT_WORD;
    case 7:
        return p->inn & BEAT_COPPER;
    default:
        return false;
    }
}
const char *shelfName(int thing) {
    static const char *const names[SHELF_THINGS] = {"Nothing yet",  "Hettie's ladle", "An owl lamp",   "A river bell",
                                                    "The tin crab", "Three spoons",   "A pressed rose", "The copper lid"};
    return names[thing & (SHELF_THINGS - 1)];
}

// Guests pay two coins for a bed, and one more when there's a proper supper.
// Two people are paid two coins each. The sum can't come out below nothing.
int innGuests(const Save *p) {
    if (!(p->inn & INN_OPENED))
        return 0;
    return mendedCount(p) + (p->inn & HIRED_FIG ? GUESTS_LIKE_FIG : 0) + !!(p->inn & BEAT_COPPER);
}
int innWages(const Save *p) {
    return WAGE * (!!(p->inn & HIRED_BRAM) + !!(p->inn & HIRED_FIG));
}
bool suppers(const Save *p) {
    return (p->inn & HIRED_BRAM) && p->innLarder > 0;
}
int innRate(const Save *p) {
    int take = innGuests(p) * (BED_PRICE + suppers(p)) - innWages(p);
    return take > 0 ? take : 0;
}
enum { MOST_GUESTS = REPAIRS + GUESTS_LIKE_FIG + 1, MOST_COINS = (BED_PRICE + 1) * MOST_GUESTS - 2 * WAGE };
_Static_assert((MOST_COINS * TILL_DAYS + 1) * DAY_TICKS < (1 << 24), "The till must fit its record");
int innTillLimit(const Save *p) {
    (void)p;
    return MOST_COINS * TILL_DAYS;
}
bool validInn(const Save *p) {
    unsigned k = p->inn;
    if (k & ~(unsigned)INN_BITS)
        return false;
    if ((p->area == ROADHOUSE && !(k & SAW_INN)) || (p->area == INN_CELLAR && !(k & ENTERED_CELLAR)))
        return false;
    if (!(k & OWN_INN) && ((k & ~(unsigned)(READ_SALE | MET_HETTIE | SAW_INN)) || p->innTill || p->innLarder))
        return false;
    if ((k & OWN_INN) && (k & (READ_SALE | MET_HETTIE | SAW_INN)) != (READ_SALE | MET_HETTIE | SAW_INN))
        return false;
    if (!!(k & INN_OPENED) != (mendedCount(p) >= OPENING))
        return false;
    if (((k & (HIRED_BRAM | TEA_TODAY)) && !mended(p, MEND_KITCHEN)) || ((k & HIRED_FIG) && !mended(p, MEND_HEARTH)) ||
        ((k & BLOOM_TODAY) && !mended(p, MEND_GARDEN)))
        return false;
    if ((k & ENTERED_CELLAR) && !(k & READ_CELLAR))
        return false;
    if ((k & (SAW_POTLING | SAW_SKILLET | SAW_COPPER | BEAT_POTLING | BEAT_SKILLET | BEAT_COPPER | CELLAR_HOARD)) &&
        !(k & ENTERED_CELLAR))
        return false;
    if (((k & BEAT_POTLING) && !(k & SAW_POTLING)) || ((k & BEAT_SKILLET) && !(k & SAW_SKILLET)) ||
        ((k & BEAT_COPPER) && !(k & SAW_COPPER)))
        return false;
    if (!shelfOpen(p, innShelf(p)))
        return false;
    if (p->innTill < 0 || p->innTill > innTillLimit(p) * DAY_TICKS || p->innLarder < 0 ||
        p->innLarder > LARDER_DAYS * DAY_TICKS)
        return false;
    return (k & INN_OPENED) || !p->innTill;
}

// The same day as the trading ledger. It moves while somebody is out and
// about, and waits with them when they sleep, read or put the game down.
void welcomeGuests(Game *g) {
    Save *p = &g->p;
    int rate = innRate(p), cap = innTillLimit(p) * DAY_TICKS, before = p->innTill;
    if (!(p->inn & INN_OPENED) || before >= cap)
        return;
    p->innTill += rate;
    if (p->innTill > cap)
        p->innTill = cap;
    if (p->innLarder && (p->inn & HIRED_BRAM) && !--p->innLarder)
        g->save = 1;
    if (before / DAY_TICKS != p->innTill / DAY_TICKS)
        g->save = 1;
}
void innMorning(Save *p) {
    p->inn &= ~(unsigned)(TEA_TODAY | BLOOM_TODAY);
}

bool innOpen(const Save *p, int site) {
    switch (site) {
    case SALE_BOARD:
        return !(p->inn & OWN_INN);
    case MEND_GARDEN_SITE:
    case INN_DESK:
    case INN_HATCH:
        return p->inn & OWN_INN;
    case BRAM:
        return mended(p, MEND_KITCHEN);
    case FIG:
        return mended(p, MEND_HEARTH);
    case FIRST_GUEST:
    case FIRST_GUEST + 1:
    case FIRST_GUEST + 2:
        return innVisitor(p, site - FIRST_GUEST) >= 0;
    default:
        return true;
    }
}

// Friends who might come for supper. Each has to be met on the road first, and
// they take turns, so that there's a reason to look in again tomorrow.
const InnFriend innFriends[INN_FRIENDS] = {
    {"Tansy", "A roof that doesn't move! I mended a rope on the way here, to calm down.",
     "I counted nine knots in your curtain cord. They're good knots. I'd have used eight."},
    {"Joss", "I rowed. It's uphill, the river. Nobody tells you that.", "I've asked Fig if they know any songs with oars in. They know one. It's long."},
    {"Dot", "I checked all your lamps. One was sleepy. I had a word with it.", "I'm allowed to stay up till the second biscuit. Brock said."},
    {"The River Warden", "Dry land. Goodness. It doesn't rock you to sleep at all, does it?", "I brought my own cup. It's small. It's the right size."},
    {"Thistle", "I got here before you. I just want that written down.", "I had two suppers. I'm not sorry. The second one was research."},
    {"Yara", "It's so warm! I've taken off two of my coats. There are three more.", "Down here your snow just falls in the river. What a way to travel."},
    [INN_DINAH] = {"Dinah", "I cut the tin and kept the holes. Look. Six brass moons for Hettie's good coat.",
                   "Hettie gave me the window seat. She says my hammer keeps time better than the kitchen clock."}};
static bool befriended(const Save *p, int who) {
    switch (who) {
    case 0:
        return p->knock & MET_TANSY;
    case 1:
        return p->knock & MET_JOSS;
    case 2:
        return p->hold & MET_DOT;
    case 3:
        return p->choir & MET_WARDEN;
    case 4:
        return p->wild & MET_THISTLE;
    case 5:
        return p->snow & MET_YARA;
    default:
        return who == INN_DINAH && (p->roadLamps & NIGHT_RUN);
    }
}
int innVisitor(const Save *p, int chair) {
    int known[INN_FRIENDS], n = 0;
    if (!(p->inn & INN_OPENED) || (unsigned)chair >= INN_GUESTS)
        return -1;
    for (int i = 0; i < INN_FRIENDS; i++)
        if (befriended(p, i))
            known[n++] = i;
    return chair < n ? known[(p->sunrises + chair) % n] : -1;
}
// The same three chairs decide whether Dinah can still be seen by
// the bowls. No extra payments, saved guest or running travel clock.
bool dinahVisiting(const Save *p) {
    if ((p->roadLamps & NIGHT_RUN) && (p->inn & INN_OPENED))
        for (int i = 0; i < INN_GUESTS; ++i)
            if (innVisitor(p, i) == INN_DINAH)
                return true;
    return false;
}


const Task *innTask(const Save *p) {
    static const Task board = {0, SALE_BOARD, "Read the board outside"};
    static const Task out = {0, INN_EXIT, "Out to Bellwater"};
    static const Task stairs = {0, CELLAR_STAIRS, "Up the cellar stairs"};
    static Task job;
    if (p->area == INN_CELLAR)
        return &stairs;
    if (!(p->inn & OWN_INN))
        return p->area == ROADHOUSE ? &out : &board;
    for (int i = 0; i < REPAIRS; i++)
        if (!mended(p, i) && sites[repairs[i].site].area == p->area) {
            job = (Task){0, repairs[i].site, repairs[i].job};
            return &job;
        }
    if (p->area == ROADHOUSE)
        return &out;
    return NULL;
}

const char *innProblem(const Game *g, int action) {
    const Save *p = &g->p;
    if (action == INN_BUY) {
        if (p->inn & OWN_INN)
            return "It's yours already";
        if (!(p->inn & MET_HETTIE))
            return "Say hello to Hettie first";
        if (!(p->inn & SAW_INN))
            return "Go in and look round first. It's free.";
        return p->gold < INN_PRICE ? "Not enough coins yet. It'll wait." : NULL;
    }
    if (!(p->inn & OWN_INN))
        return "This isn't yours yet";
    if (action == INN_MEND) {
        const Repair *r = repairs + g->lodge.repair;
        if (mended(p, g->lodge.repair))
            return "That's mended already";
        if (g->lodge.barter)
            return stock(p, r->goods.item) < r->goods.count ? "Not enough in your pack yet" : NULL;
        return p->gold < r->coins ? "Not enough coins yet" : NULL;
    }
    if (action == INN_HIRE) {
        bool cook = g->lodge.repair == 0;
        if (p->inn & (cook ? HIRED_BRAM : HIRED_FIG))
            return "Already working here";
        if (!mended(p, cook ? MEND_KITCHEN : MEND_HEARTH))
            return cook ? "Bram needs a kitchen first" : "Fig needs a fire to sit by first";
    }
    return NULL;
}
static void openInn(Game *g, int tab, int review) {
    g->page = INN_BOOK;
    g->row = 0;
    g->lodge = (Lodge){.tab = tab, .review = review, .repair = g->lodge.repair};
    g->notice = 0;
    g->sound = UI;
}
// Pay first on a copy, and only then hand over the whole result.
static void agree(Game *g) {
    Save next = g->p;
    int action = g->lodge.review, i = g->lodge.repair;
    const char *why = innProblem(g, action), *done = NULL;
    if (why) {
        note(g, why);
        return;
    }
    bool opened = next.inn & INN_OPENED;
    if (action == INN_BUY) {
        next.gold -= INN_PRICE;
        next.inn |= OWN_INN | (unsigned)INN_SHELF;
        done = "It's yours! Hettie gives you the key, and a hug.";
    } else if (action == INN_MEND) {
        const Repair *r = repairs + i;
        if (g->lodge.barter ? !changeStock(&next, r->goods.item, -r->goods.count) : false)
            return;
        if (!g->lodge.barter)
            next.gold -= r->coins;
        next.inn |= (unsigned)MENDED << i;
        if (mendedCount(&next) >= OPENING)
            next.inn |= INN_OPENED;
        done = !opened && (next.inn & INN_OPENED) ? "The inn is open! The first guests are on the road."
               : mendedCount(&next) == REPAIRS    ? "All five mended. Look at it!"
                                                  : "Mended!";
    } else {
        next.inn |= i ? HIRED_FIG : HIRED_BRAM;
        done = i ? "Fig starts tonight. Fig started already." : "Bram has found the good spoon.";
    }
    if (!valid(&next)) {
        note(g, "That can't be done just now");
        return;
    }
    g->p = next;
    g->save = 1;
    g->page = PLAY;
    if (action != INN_MEND) {
        g->page = INN_BOOK;
        g->lodge = (Lodge){.tab = action == INN_BUY ? INN_LOOKS : INN_WORK};
        g->row = 0;
    }
    note(g, done);
    g->sound = action == INN_BUY || (!opened && (next.inn & INN_OPENED)) ? DEEP_BELL : CHIME;
}
static void emptyTill(Game *g) {
    Save *p = &g->p;
    int n = p->innTill / DAY_TICKS;
    if (!n) {
        note(g, p->inn & INN_OPENED ? "No whole coins in the till yet" : "Mend any three things to open");
        return;
    }
    if (p->gold == MAX_COINS) {
        note(g, "Purse full. The till will wait.");
        return;
    }
    n = canCollect(p, n);
    p->innTill -= n * DAY_TICKS;
    p->gold += n;
    char text[64];
    if (p->innTill >= DAY_TICKS)
        snprintf(text, sizeof text, "Took %d   /   %d in the till", n, p->innTill / DAY_TICKS);
    else
        snprintf(text, sizeof text, "%d coin%s from the till", n, n == 1 ? "" : "s");
    note(g, text);
    g->save = 1;
    g->sound = CHIME;
}
static void fillLarder(Game *g, int row) {
    Save next = g->p;
    if (!(next.inn & HIRED_BRAM)) {
        note(g, "Bram looks after the larder. Hire a cook first.");
        return;
    }
    // Room for a whole day is checked first. Nothing is ever half eaten.
    if (next.innLarder > (LARDER_DAYS - 1) * DAY_TICKS) {
        note(g, "The larder is full");
        return;
    }
    if (!changeStock(&next, larderGoods[row], -1)) {
        note(g, "None of those in your pack");
        return;
    }
    next.innLarder += DAY_TICKS;
    g->p = next;
    g->save = 1;
    g->sound = CHIME;
    note(g, "That's another night of suppers");
}
static void decorate(Game *g, int row, int step) {
    Save *p = &g->p;
    if (row == 0) {
        int k = (innName(p) + step + SIGNBOARDS) % SIGNBOARDS;
        p->inn = (p->inn & ~((SIGNBOARDS - 1u) * INN_NAME)) | (unsigned)k * INN_NAME;
    } else if (row == 1) {
        int k = (innPaint(p) + step + HOUSE_PAINTS) % HOUSE_PAINTS;
        p->inn = (p->inn & ~((HOUSE_PAINTS - 1u) * INN_PAINT)) | (unsigned)k * INN_PAINT;
    } else {
        int k = innShelf(p);
        do
            k = (k + step + SHELF_THINGS) % SHELF_THINGS;
        while (!shelfOpen(p, k));
        p->inn = (p->inn & ~((SHELF_THINGS - 1u) * INN_SHELF)) | (unsigned)k * INN_SHELF;
    }
    g->save = 1;
    g->sound = UI;
}
int innRows(int tab) {
    return tab == INN_ACCOUNT ? 1 + LARDER_GOODS : tab == INN_WORK ? REPAIRS + 2 : 3;
}
void innInput(Game *g, unsigned h) {
    if (!h)
        return;
    Lodge *k = &g->lodge;
    if (k->review) {
        if ((h & B) || ((h & A) && !k->agree)) {
            bool desk = k->fromDesk;
            int tab = k->tab, row = k->review == INN_HIRE ? REPAIRS + k->repair : k->repair;
            g->page = PLAY;
            if (desk) {
                openInn(g, tab, INN_BROWSE);
                g->row = row;
            }
            g->notice = 0;
            return;
        }
        if ((h & X) && k->review == INN_MEND) {
            k->barter = !k->barter;
            g->notice = 0;
            g->sound = UI;
            return;
        }
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            k->agree = !k->agree;
            g->notice = 0;
            return;
        }
        if (h & A)
            agree(g);
        return;
    }
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->row = 0;
        g->notice = 0;
        return;
    }
    if (h & (L | R)) {
        k->tab = (k->tab + INN_TABS + (h & L ? -1 : 1)) % INN_TABS;
        g->row = 0;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (h & (UP | DOWN)) {
        int n = innRows(k->tab);
        g->row = (g->row + (h & UP ? n - 1 : 1)) % n;
        g->notice = 0;
        return;
    }
    if (k->tab == INN_LOOKS) {
        if (h & (LEFT | RIGHT | A))
            decorate(g, g->row, h & LEFT ? -1 : 1);
        return;
    }
    if (!(h & A))
        return;
    if (k->tab == INN_ACCOUNT) {
        if (g->row)
            fillLarder(g, g->row - 1);
        else
            emptyTill(g);
        return;
    }
    int row = g->row;
    bool hire = row >= REPAIRS;
    if (hire ? (g->p.inn & (row == REPAIRS ? HIRED_BRAM : HIRED_FIG)) != 0 : mended(&g->p, row)) {
        note(g, hire ? "Already working here" : "That's mended already");
        return;
    }
    k->repair = hire ? row - REPAIRS : row;
    openInn(g, INN_WORK, hire ? INN_HIRE : INN_MEND);
    g->lodge.fromDesk = true;
}

static const char *hettie(Game *g) {
    Save *p = &g->p;
    bool first = !(p->inn & MET_HETTIE);
    g->sound = CHIME;
    if (first) {
        p->inn |= MET_HETTIE;
        g->save = 1;
        // The picnic doesn't count as an inspection or an offer.
        // It can be the first time the traveler actually meets her.
        if (p->postscript & SHARED_MORNING)
            return "Larch. I never did tell you my other name at breakfast. Come in and look round. Looking's free. Mind the third board.";
        if (p->tracked == Q_POSTSCRIPT && (p->postscript & GOOSE_BAG) && !(p->postscript & CUSHION_DELIVERED))
            return "Hettie Larch. Go in and look round. Looking's free. Post for me? See the blue box and the sign, just past my sale board?";
        return "Hettie Larch. Forty years I've kept this inn, and my knees have kept count. Go in and look round. Looking's free. Mind the third board.";
    }
    if ((p->parcels & (TRADE_SENT << INN_TRADE)) && !(p->inn & SAW_INN))
        return "That trout fed two drivers and a cat who swore he was a driver. Go on in. Looking's free.";
    if ((p->parcels & GUEST_BELL) && !(p->inn & SAW_INN))
        return "First time I rang your bells, all the bees came in for supper. Go in and see. Mind the third board.";
    if (!(p->inn & SAW_INN))
        return "Go on in, the door sticks but it's friendly. I'm not selling to anybody who hasn't sat in the chairs.";
    if (!(p->inn & OWN_INN))
        return "A man offered me twice as much last week. He wanted to know how many people would fit. You looked at the fireplace. It's 120 to you.";
    if (!(p->inn & INN_OPENED))
        return "I'm retired. I'm only sitting here to see what you do with it. Three things mended and folk will start coming, you watch.";
    if (dinahVisiting(p))
        return "Dinah came up on the night cart. Hear that tapping? She's inside, cutting me a set of buttons.";
    if (p->inn & BEAT_COPPER)
        return "So the big copper's back in the kitchen! I shut the hatch on that pot nine years ago and never told a soul.";
    if (mendedCount(p) == REPAIRS)
        return "Listen to that. That's what an inn sounds like. I'd forgotten it does that.";
    return "There were boots on the step this morning. Four pairs! I didn't touch a thing. I just counted them.";
}
static const char *bram(Game *g) {
    Save *p = &g->p;
    g->sound = CHIME;
    if (!(p->inn & HIRED_BRAM))
        return "Bram Oddy. I smelled a stove. I can do soup, I can do pie, and I can do soup in a pie. Two coins a night. It's in the ledger, on the desk.";
    if (p->inn & BEAT_COPPER)
        return "That copper sings when it boils. I do the low part. We've had requests.";
    if (!p->innLarder)
        return "Bread and cheese tonight! If you've a trout, some comb or a starbloom to spare, put it in the larder. I'll do the rest.";
    return "Pie's in. Don't ask me what sort. I like to see their faces.";
}
static const char *fig(Game *g) {
    Save *p = &g->p;
    g->sound = TONE_MIDDLE;
    if (!(p->inn & HIRED_FIG))
        return "I'm Fig. I play this. It's got four strings and one of them's string. Two coins a night and I'll stop when people ask.";
    if (p->court & SENT_WORD)
        return "Somebody told me about the king who could stop. I've put it in a song. It has a very long rest in the middle. That's the best part.";
    return p->sunrises & 1 ? "Tonight it's the slow one about a boat. Then the fast one about the same boat."
                           : "I wrote one for the pony. He left halfway through. He's a tough crowd, is Biscuit.";
}
static const char *workAt(Game *g, int i) {
    Save *p = &g->p;
    if (!(p->inn & OWN_INN))
        return repairs[i].before;
    if (!mended(p, i)) {
        g->lodge.repair = i;
        openInn(g, INN_WORK, INN_MEND);
        return NULL;
    }
    Save next = *p;
    switch (i) {
    case MEND_HEARTH:
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = RUSTLE;
        break;
    case MEND_KITCHEN:
        if (p->inn & TEA_TODAY)
            break;
        if (stock(p, SUN_TEA)) // One at a time, or a very sleepy person could open a tea shop.
            return "You still have a flask of sun tea. Bram says drink that one first, it's lonely.";
        if (!changeStock(&next, SUN_TEA, 1))
            return "There's a flask here with your name on, but your bag is full. It'll keep.";
        next.inn |= TEA_TODAY;
        *p = next;
        g->save = 1;
        g->sound = CHIME;
        return "A flask of sun tea with your name on it. There'll be another tomorrow. There's always another tomorrow.";
    case MEND_ROOMS:
        passTime(p, DAY_TICKS - p->clock);
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = CHIME;
        break;
    case MEND_STABLE:
        g->sound = RUSTLE;
        if (p->sunrises & 1)
            return "Biscuit has eaten a hat. It isn't your hat. He looks at you as if it might have been.";
        break;
    default:
        if (p->inn & BLOOM_TODAY)
            break;
        if (stock(p, STARBLOOM) >= GARDEN_KEEPS)
            return "A starbloom is out by the mint. You have plenty with you, so it can stay up a bit longer.";
        if (!changeStock(&next, STARBLOOM, 1))
            return "A starbloom is out by the mint, but your bag is full. It'll keep.";
        next.inn |= BLOOM_TODAY;
        *p = next;
        g->sound = CHIME;
        g->save = 1;
        return "One starbloom is ready, right by the mint. You leave the small ones to get on with it.";
    }
    g->save = 1;
    return repairs[i].after;
}
const char *innVisit(Game *g, int site) {
    Save *p = &g->p;
    for (int i = 0; i < REPAIRS; i++)
        if (repairs[i].site == site)
            return workAt(g, i);
    switch (site) {
    case SALE_BOARD:
        if (!(p->inn & READ_SALE)) {
            p->inn |= READ_SALE;
            g->save = 1;
        }
        openInn(g, INN_ACCOUNT, INN_BUY);
        return NULL;
    case HETTIE:
        return hettie(g);
    case BRAM:
        return bram(g);
    case FIG:
        return fig(g);
    case INN_DOOR: {
        int pin = guidedTravel(g) ? g->pin : 0;
        p->inn |= SAW_INN;
        vaultArrival(g, INN_EXIT, 0, 1);
        g->pin = pin;
        g->pitch = .06f;
        note(g, innTitle(p));
        return NULL;
    }
    case INN_EXIT: {
        int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
        vaultArrival(g, INN_DOOR, 0, 1);
        g->pin = pin;
        note(g, "Bellwater Falls");
        return NULL;
    }
    case INN_DESK:
        openInn(g, INN_ACCOUNT, INN_BROWSE);
        return NULL;
    case INN_HATCH:
        if (!(p->inn & READ_CELLAR)) {
            p->inn |= READ_CELLAR;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. The pots have gone funny. They bite. You never need to come down here, the inn does very well without. Hettie.";
        }
        p->inn |= ENTERED_CELLAR;
        vaultArrival(g, CELLAR_STAIRS, 0, 1);
        wakeCellar(g);
        g->pitch = .06f;
        note(g, "The cellar   /   Danger past the gold line");
        return NULL;
    case CELLAR_STAIRS:
        vaultArrival(g, INN_HATCH, 0, -1);
        wakeCellar(g);
        note(g, innTitle(p));
        return NULL;
    case CELLAR_CASK: {
        if (p->inn & CELLAR_HOARD)
            return "An empty cask. It smells of apples, all the way to the back.";
        const char *wait = packFind(p, 30, NECTAR, 1,
                                    "There's something good in here, but your bag is full. It'll keep.");
        if (wait)
            return wait;
        p->inn |= CELLAR_HOARD;
        g->save = 1;
        g->sound = CHIME;
        return "30 coins in a sock and a bottle of cordial. A label says 'For a rainy day. H.' It rained and rained, and Hettie never came down.";
    }
    default:
        break;
    }
    if (site >= FIRST_GUEST && site < FIRST_GUEST + INN_GUESTS) {
        int who = innVisitor(p, site - FIRST_GUEST);
        if (who < 0)
            return NULL;
        g->sound = CHIME;
        if (who == INN_DINAH && ((p->clock / (DAY_TICKS / 2)) & 1))
            return passengerRoute(p->lateCart, 0) == VIA_SHELTER
                ? "You slid that beam so quietly for me. Hettie hates a slam too. I've put a little brass spring on her door."
                : "Hettie asked me where I got the tin. 'Off a shield,' I said. 'Remind me to make you a much better one.'";
        // Keep the original six friends' greetings on their old days.
        int cycle = who == INN_DINAH ? INN_FRIENDS : INN_DINAH;
        return (p->sunrises / cycle + p->clock / (DAY_TICKS / 2)) & 1 ? innFriends[who].later : innFriends[who].hello;
    }
    return NULL;
}

// Down below. The big copper keeps its lid on, and nothing gets through that.
// It also loves to throw it. The moment to be brave is while the lid is away.
bool cellarFoe(int n) {
    return n >= CELLAR_FOES && n < CELLAR_END;
}
void wakeCellar(Game *g) {
    for (int n = CELLAR_FOES; n < CELLAR_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != INN_CELLAR || (n == COPPER_FOE && (g->p.inn & BEAT_COPPER));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
int cellarBlow(Game *g, int n, int amount) {
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (n != COPPER_FOE || g->enemy[n].toy || g->enemy[n].stun)
        return amount;
    if (!g->notice)
        note(g, "Clang! The lid is on   /   Wait for the throw");
    return amount > 7 ? amount / 4 : 1;
}
void cellarWon(Game *g, int n) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    char line[72];
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->save = 1;
    if (n == COPPER_FOE) {
        p->inn |= SAW_COPPER | BEAT_COPPER;
        bookmark(g, LEAF_COPPER);
        for (int k = CELLAR_FOES; k < COPPER_FOE; k++) {
            g->enemy[k].fading = g->enemy[k].hp > 0 ? STILL_TICKS : 0;
            g->enemy[k].hp = 0;
        }
        for (int i = 0; i < PROJECTILES; i++)
            if (g->fight.shots[i].owner >= 0)
                g->fight.shots[i].left = 0;
        gainExperience(p, 50);
        giveCoins(g, 40);
        g->sound = DEEP_BELL;
        snprintf(line, sizeof line, "Best pot on the road");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    } else {
        bool pan = encounters[n].kind == SKILLET;
        p->inn |= pan ? SAW_SKILLET | BEAT_SKILLET : SAW_POTLING | BEAT_POTLING;
        bookmark(g, pan ? LEAF_SKILLET : LEAF_POTLING);
        gainExperience(p, 3);
        giveCoins(g, 1);
        g->sound = CHIME;
        snprintf(line, sizeof line, "%s goes back on its hook", encounters[n].name);
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// Lid, ladle, lid, and then a great puff of steam.
void copperMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 4;
    e->pulse = turn == 3 && d < 6;
    e->move = !e->pulse && (turn % 2 == 0 || d > 3.4f) ? LID_TOSS : 0;
}
void throwLid(Game *g, int n) {
    Enemy *e = g->enemy + n;
    float away = 0;
    // It lands where the way is clear, never inside a cask.
    for (float r = .5f; r <= 9; r += .5f) {
        if (solid(INN_CELLAR, e->x + r * sinf(e->aim), e->z + r * cosf(e->aim), .3f))
            break;
        away = r;
    }
    e->path = (Point){e->x + away * sinf(e->aim), e->z + away * cosf(e->aim)};
    e->toy = LID_AWAY;
    e->wait = LID_AWAY - 20;
    e->replan = 0;
    fire(g, n, 0, e->x, e->z, e->aim, away > 1 ? away : 1, species[BIG_COPPER].damage * 3 / 4);
}
void cellarTick(Game *g) {
    Save *p = &g->p;
    if (p->area != INN_CELLAR || g->page != PLAY)
        return;
    Enemy *e = g->enemy + COPPER_FOE;
    if (e->toy && e->hp > 0) {
        --e->toy;
        float x = e->x - e->path.x, z = e->z - e->path.z, d = dist(x, z);
        if (e->toy == LID_BACK + 34)
            note(g, "The lid's coming back   /   Step aside");
        // Home again along the same line, from behind anybody who stood still.
        if (e->toy == LID_BACK && d > 1)
            fire(g, COPPER_FOE, 0, e->path.x, e->path.z, atan2f(x, z), d, species[BIG_COPPER].damage / 2);
    }
    for (int n = CELLAR_FOES; n < CELLAR_END; n++) {
        int kind = encounters[n].kind;
        unsigned saw = kind == BIG_COPPER ? SAW_COPPER : kind == SKILLET ? SAW_SKILLET : SAW_POTLING;
        const Enemy *f = g->enemy + n;
        float x = f->x - p->x, z = f->z - p->z, d = dist(x, z);
        if ((p->inn & saw) || !hostile(g, n) || d > 12 || x * sinf(p->yaw) + z * cosf(p->yaw) < .8f * d ||
            !clear(INN_CELLAR, p->x, p->z, f->x, f->z))
            continue;
        p->inn |= saw;
        bookmark(g, kind == BIG_COPPER ? LEAF_COPPER : kind == SKILLET ? LEAF_SKILLET : LEAF_POTLING);
        g->save = 1;
    }
}
