#include "conversations.h"
#include "roadtime.h"
#include <stdio.h>

static const Sweet bowls[SWEETS] = {
    {"Chowder", "Potatoes, corn and something from the sea that didn't mind.", "Hot, thick and salty. The spoon stands up by itself and takes a bow.", 2},
    {"The second bowl", "It's the same as the first bowl. It's just better. Nobody knows why.", "Oh! It IS better. You check the first bowl. It was fine. This one's better.", 2},
    {"Bread boat", "A loaf with a sail. It floats, for a bit.", "You eat the sail first, and then the captain. The captain was a pea.", 3},
    {"Sea foam", "Whipped egg white and honey. No sea in it at all.", "You have a white moustache now. Brim salutes it.", 1}};
static const Sweet buns[SWEETS] = {
    {"Upside-down bun", "The currants are underneath. So is the top.", "You turn it over. Now it's a normal bun, and it looks at you sadly.", 2},
    {"Acorn loaf", "Nutty. It was a squirrel's idea. She gets a slice.", "It crunches, and then it's soft, and then a squirrel is looking at you.", 2},
    {"Ceiling cake", "It fell up. It took two people and a broom to get it back.", "It's so light you hold on to it with both hands, to be on the safe side.", 3},
    {"Doughnut middle", "The bit from the hole. Somebody has to look after them.", "It's tiny and round and perfect. Where does the hole go? Don't ask.", 1}};
static const Sweet toasts[SWEETS] = {
    {"Toast", "Hot, gold and dripping. It's the only thing Pop makes. Pop makes it well.", "Crunch. Butter goes down your chin. You're not sorry at all.", 2},
    {"Toast on toast", "A toast sandwich. The filling is toast.", "It's toast all the way through! You check. Yes. All the way through.", 3},
    {"Toast soldier", "He stands guard over an egg. He salutes, and then he's dipped.", "In he goes, without a word. Brave to the last crumb.", 2},
    {"The crust", "Nobody else wanted it. It says so on the card.", "It's the best bit! Everybody was wrong! You tell the crust so.", 1}};
static const Sweet quiets[SWEETS] = {
    {"Quiet biscuit", "Baked in a sock, so that it doesn't crunch.", "Mff. You bite it. Nothing happens, very deliciously.", 2},
    {"Soup with no slurp", "It comes with a straw, and a cushion for the straw.", "It slips down like a secret. Somewhere, a spoon isn't clinking.", 3},
    {"A hush puppy", "It isn't a dog. People do ask. They ask in whispers.", "Warm, round and golden. It would never bark. It only thinks about it.", 2},
    {"Popcorn, already popped", "All the noise was done outside, on a Tuesday, a mile away.", "Soft as a cloud. You feel somebody should thank the person with the pan.", 1}};
static const Sweet cocoas[SWEETS] = {
    {"A cup of chocolate", "It comes straight out of the pipe. It's been over most of the city.", "It goes all the way down to your toes, and then it waves at you.", 2},
    {"With a raft", "One marshmallow, with a flag on it. The flag's a leaf.", "Captain Marshmallow goes down with his ship. So does the ship.", 3},
    {"With a duck", "The duck's made of sugar. She's in charge of the cup.", "She looks at you all the way to the bottom. You leave her the last sip.", 3},
    {"Just the foam", "For people who only want the moustache.", "It's a very good one! It curls up at the ends. Fudge salutes it.", 1}};
static const ShopPart toastParts[SHOP_PARTS] = {
    {"A share in the toast", "Pop buys more bread. Pop has never bought anything else.", "You're a partner in toast! You get a small, hot badge.", 90, 8},
    {"A second slot", "So that two people can have toast at the same time.", "Two at once! They race. Everybody in the shop picks a slice.", 130, 16},
    {"A butter machine", "It butters both sides. Nobody has asked it to.", "Now you hold the toast with a fork, and the fork with a cloth.", 170, 25}};
static const ShopPart quietParts[SHOP_PARTS] = {
    {"A share in the hush", "Nibble buys more flour, and more socks.", "Nibble shakes your hand for a long time. It doesn't make a sound.", 100, 8},
    {"Felt for the pans", "Then nobody would wake up when they're washed.", "Every pan has slippers on. One has a bobble hat.", 140, 17},
    {"A little window hatch", "For newts, who'd like supper but don't like doors.", "There's a queue already. It's a very low queue. It's all newts.", 180, 27}};
static const ShopPart cocoaParts[SHOP_PARTS] = {
    {"A share in the tap", "Fudge buys more chocolate, and a bigger spanner.", "You own part of a pipe! It gurgles when it sees you.", 120, 10},
    {"A pipe up the hill", "So that people at the top can have some while it's hot.", "Everybody up the hill has a tap now. They've all got moustaches.", 160, 21},
    {"Forty warm mugs", "They hang on the pipe, so your hands get warm as well.", "Forty mugs, all different. One of them has your name on it.", 220, 34}};
static const ShopPart bowlParts[SHOP_PARTS] = {
    {"A share in the pot", "Brim buys more potatoes. You get some of what comes back.", "You own part of a pot! It's the part with the handle.", 70, 6},
    {"A second pot", "One for first bowls, and one for second bowls.", "Now there are two queues. Everybody joins the wrong one, and then the other.", 100, 13},
    {"A bench outside", "So that people can eat and look at the water.", "There are three gulls on it. They say they're waiting for a friend.", 130, 21}};
static const ShopPart bakeryParts[SHOP_PARTS] = {
    {"A share in the bakery", "Madder buys flour that hasn't been on the ceiling.", "You're a partner! Your name is over the door, upside down.", 80, 7},
    {"A taller ladder", "She can reach the oven without being thrown.", "Nobody has been thrown since Tuesday. Madder says she quite misses it.", 110, 14},
    {"A bun basket on a rope", "It goes down to the square, and the coins come up.", "Up go the coins, down go the buns. Once, up came a very surprised goose.", 140, 22}};
const Counter counters[TRADES_OPEN] = {
    [SWEET_TRADE] = {"The Sugar Mouse", "Dilly", "sweets", "Dilly keeps an empty jar here. It's for a partner, if one ever turns up.", "Dilly has everything she needs", sweets, shopParts},
    [BOWL_TRADE] = {"The Second Bowl", "Brim", "chowder", "There's an empty jar by the ladle. Brim says it's for a partner. It has a fish on it.", "Brim has everything the pot needs", bowls, bowlParts},
    [BAKERY_TRADE] = {"The Upside-Down Bakery", "Madder", "buns", "An empty jar, glued to the underside of a shelf. It's for a partner.", "Madder has everything she needs", buns, bakeryParts},
    [TOAST_TRADE] = {"The Toast Works", "Pop", "toast", "There's an empty toast rack here. Pop says it's for a partner's coins.", "Pop has everything a toaster needs", toasts, toastParts},
    [QUIET_TRADE] = {"The Midnight Kitchen", "Nibble", "being quiet", "An empty jar, in a sock. It's for a partner. Coins do clink so.", "Nibble has everything, and it's all in felt", quiets, quietParts},
    [COCOA_TRADE] = {"The Chocolate Tap", "Fudge", "chocolate", "There's one mug with nothing in it. It's for a partner, if anybody ever comes.", "Fudge has all the pipe in the city", cocoas, cocoaParts}};
// Where each shop writes down who owns it, and where it keeps the coins.
static const struct { bool visit; unsigned one; } books[TRADES_OPEN] = {
    [BOWL_TRADE] = {false, BOWL_SHARE}, [BAKERY_TRADE] = {false, BAKERY_SHARE},
    [TOAST_TRADE] = {true, TOAST_SHARE}, [QUIET_TRADE] = {true, QUIET_SHARE}, [COCOA_TRADE] = {true, COCOA_SHARE}};

// Which way somebody faces on the way out. The tree's doors look in at the square.
float callFacing(int call) {
    // The last nine are houses that were there already, so they face wherever they always have.
    static const float doors[FAR_CALLS] = {0, 0, -PI / 2, -.745f, -1.808f, 1.4916f, PI / 2, -PI / 2, -PI / 2};
    static const float mills[PARLORS] = {PI, PI, 0, 0, 0, 0, PI / 2, -PI / 2};
    if (call >= FIRST_LAKE)
        return call == TIN_HOUSE ? PI / 2 : call == BOAT_HOUSE ? -PI / 2 : PI;
    if (call >= FIRST_PARLOR)
        return mills[call - FIRST_PARLOR];
    if (call >= FIRST_VISIT)
        return doors[call - FIRST_VISIT];
    if (call < SALT_CALLS)
        return sites[CALL_DOOR + call].x > 50 ? -PI / 2 : PI / 2;
    return atan2f(-sites[CALL_DOOR + call].x, TREE_COURT_Z - sites[CALL_DOOR + call].z);
}
bool sawCall(const Save *p, int call) {
    if (call >= FIRST_LAKE)
        return sawLake(p, call - FIRST_LAKE);
    if (call >= FIRST_PARLOR)
        return sawParlor(p, call - FIRST_PARLOR);
    return call < FIRST_VISIT ? p->calls >> call & 1 : p->visits >> (call - FIRST_VISIT) & 1;
}
int callsSeen(const Save *p) {
    return __builtin_popcount(p->calls & ((SAW_CALL << CALLS) - 1));
}
int visitHost(int call) {
    static const int hosts[FIRST_PARLOR] = {NETTLE, BRIM, WINKLE, EBB, MADDER, HARK, TWILL,
                                             POP, PURL, SUDS, NIBBLE, LULL, MUMBLE, DAB, RATCHET, FUDGE};
    if ((unsigned)call >= FIRST_LAKE)
        return -1;
    return call < FIRST_PARLOR ? hosts[call] : BARLEY_KEEPER + call - FIRST_PARLOR;
}

static bool stillToDo(const Save *p, int call) {
    static const unsigned done[CALLS] = {KNOT_DONE, 0, CRABS_DONE, TIDE_DONE, 0, ECHOES_DONE, TUNE_DONE};
    if (call < FIRST_VISIT)
        return !sawCall(p, call) || (done[call] & ~p->calls);
    if (call < FIRST_PARLOR)
        return farVisitDue(p, call);
    int k = call - FIRST_PARLOR;
    return parlorOpen(p, k) && !parlorDone(p, k);
}

static bool reachedTown(const Save *p, int call) {
    int town = callTown(call);
    return town == FIELD || beenTo(p, farStopOf(town));
}

bool visitAvailable(const Save *p, int call) {
    return (unsigned)call < FIRST_LAKE && stillToDo(p, call) && reachedTown(p, call);
}

// Pick a new invitation only on request. Honor the room the traveler
// entered, then the nearest open door within the local approach. Saltwake
// shares an area with Brindlewick, several minutes' walk away. Beyond this
// block keep the original order among the towns the traveler has reached.
static int suggestedVisit(const Save *p, int begin, int end) {
    int here = callOf(p->area);
    if (here >= begin && here < end && visitAvailable(p, here))
        return here;
    int first = -1, nearby = -1;
    float best = 24 * 24;
    for (int i = begin; i < end; ++i) {
        const Site *s = sites + callDoor(i);
        if (s->area != p->area && first >= 0)
            continue;
        if (!visitAvailable(p, i))
            continue;
        if (first < 0)
            first = i;
        if (s->area == p->area) {
            float dx = s->x - p->x, dz = s->z - p->z;
            float range = dx * dx + dz * dz;
            if (range < best) {
                best = range;
                nearby = i;
            }
        }
    }
    return nearby >= 0 ? nearby : first;
}

int nextCall(const Save *p) {
    int call = suggestedVisit(p, 0, FIRST_VISIT);
    return call < 0 ? SALT_CALLS : call;
}
int nextVisit(const Save *p) {
    int call = suggestedVisit(p, FIRST_VISIT, FIRST_PARLOR);
    if (call >= 0)
        return call;
    // The board hides this card until the next town is known.
    for (int i = FIRST_VISIT; i < FIRST_PARLOR; ++i)
        if (farVisitDue(p, i))
            return i;
    return FIRST_VISIT;
}
int nextParlor(const Save *p) {
    int call = suggestedVisit(p, FIRST_PARLOR, FIRST_LAKE);
    return call < 0 ? -1 : call - FIRST_PARLOR;
}
bool callsAllDone(const Save *p) {
    enum { DONE = KNOT_DONE | CRABS_DONE | TIDE_DONE | ECHOES_DONE | TUNE_DONE };
    return callsSeen(p) == CALLS && (p->calls & DONE) == DONE;
}

const int shopCall[TRADES_OPEN] = {-1, SECOND_BOWL, UPSIDE_BAKERY, TOAST_WORKS, QUIET_KITCHEN, COCOA_HOUSE};

// Shares. The sweet shop kept its own records before there were any others.
int tradeShare(const Save *p, int trade) {
    return trade == SWEET_TRADE ? shopShare(p) : (int)((books[trade].visit ? p->visits : p->calls) / books[trade].one & 3);
}

// No new visit, payout or order flag. Either job can come first and
// the same people will have helped on a traveler returning years later.
const ShopWork *shopWork(const Save *p, int trade) {
    static const ShopWork nets[] = {
        {"Knot and I hung a net under Brim's bench. Brim dropped a spoon to try it. Then another. Then I asked for my spoons back.",
         "Nettle's net under our bench catches spoons. Go on, drop one.", false},
        {"Three spoons in Brim's net by sundown. I take two back. Knot likes to see his face in the other one.",
         "Nettle took the spoons in. See that last one? Knot's mirror.", true}};
    static const ShopWork rope[] = {
        {"Madder wanted a bell for the bun basket. I gave her my best one. Now, every trip down, half the tree thinks it's supper.",
         "Twill tied a bell to our basket. I should've asked how loud.", false},
        {"At six I put a sock over the clapper on Madder's basket. Anyone wanting a bun at midnight can keep it to themselves.",
         "Twill's put the bell to bed. The basket's still working.", true}};
    static const ShopWork nursery[] = {
        {"Shh. All three asleep. I took the spare wool round to Nibble's hatch. Feel that draught under the sill? Neither do I.",
         "Lull tucked wool under our sill. I can put my toes down now.", false},
        {"Those three are tucked up. The big newts go out for supper. I knit them scarves, in case there's a queue at Nibble's.",
         "See those scarves at the hatch? Lull knits by ear, in the dark.", true}};
    if ((unsigned)trade >= TRADES_OPEN || tradeShare(p, trade) != SHOP_PARTS)
        return NULL;
    int night = roadNight(localMinute(p));
    switch (trade) {
    case BOWL_TRADE: return p->calls & KNOT_DONE ? nets + night : NULL;
    case BAKERY_TRADE: return p->calls & TUNE_DONE ? rope + night : NULL;
    case QUIET_TRADE: return p->visits & NEWTS_TUCKED ? nursery + night : NULL;
    default: return NULL;
    }
}

int tradeRate(const Save *p, int trade) {
    int n = tradeShare(p, trade);
    return n ? counters[trade].parts[n - 1].rate : 0;
}
int *tradeTill(Save *p, int trade) {
    int *const tills[TRADES_OPEN] = {&p->sweetTill, &p->bowlTill, &p->bakeryTill, &p->toastTill, &p->quietTill, &p->cocoaTill};
    return tills[trade];
}
int tradeLimit(int trade) {
    return counters[trade].parts[SHOP_PARTS - 1].rate * SHOP_DAYS * DAY_TICKS;
}
void buyShare(Save *p, int trade) {
    p->pot |= BOOKS_RIGHT; // Nobody's owed anything for a share that has always paid
    if (trade == SWEET_TRADE)
        p->homes += SHOP_SHARE;
    else
        *(books[trade].visit ? &p->visits : &p->calls) += books[trade].one;
}
bool validCalls(const Save *p) {
    unsigned k = p->calls;
    static const struct { unsigned done; int call; } needs[] = {
        {KNOT_DONE, TANGLE}, {CRABS_DONE, RIGHT_SHELL}, {TIDE_DONE, DRY_ROOM}, {ECHOES_DONE, ECHO_OFFICE}, {TUNE_DONE, TWILLS_ROPES},
        {3u * BOWL_SHARE, SECOND_BOWL}, {3u * BAKERY_SHARE, UPSIDE_BAKERY}};
    if (k & ~(unsigned)CALLS_BITS)
        return false;
    int here = callOf(p->area);
    if (here >= 0 && here < CALLS && !sawCall(p, here))
        return false;
    for (int i = 0; i < (int)(sizeof needs / sizeof *needs); i++)
        if ((k & needs[i].done) && !sawCall(p, needs[i].call))
            return false;
    const int tills[] = {p->bowlTill, p->bakeryTill};
    for (int i = 0; i < 2; i++)
        if (tills[i] < 0 || tills[i] > tradeLimit(BOWL_TRADE + i) || (tills[i] && !tradeShare(p, BOWL_TRADE + i)))
            return false;
    return true;
}

void callReward(Game *g, unsigned *word, unsigned done, int coins, int xp) {
    Save *p = &g->p;
    *word |= done;
    giveCoins(g, coins);
    gainExperience(p, xp);
    g->save = 1;
    g->sound = TRUE_NOTE;
}
// Keep the ending even if only part of the gift fits. The
// conversation receipt shows the actual gain and any shortfall.
static const char *reward(Game *g, unsigned done, const char *ending, const char *gift,
                          const char *shortfall) {
    static char line[158];
    callReward(g, &g->p.calls, done, 20, 25);
    snprintf(line, sizeof line, "%s%s", ending, g->receipt.purseFull ? shortfall : gift);
    return line;
}
void feedCaller(Game *g) {
    g->p.hp = 100;
    g->energy = g->mana = 100;
    g->sound = CHIME;
}
void goInside(Game *g, int call) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    bool first = !sawCall(&g->p, call);
    if (call < FIRST_VISIT)
        g->p.calls |= 1u << call;
    else if (call >= FIRST_LAKE)
        g->p.lake |= (unsigned)SAW_LAKE << (call - FIRST_LAKE);
    else if (call >= FIRST_PARLOR)
        g->p.parlors |= SAW_PARLOR << (call - FIRST_PARLOR);
    else
        g->p.visits |= 1u << (call - FIRST_VISIT);
    g->page = PLAY;
    // Step clear of the exit and leave a sight line to the host. The
    // counters face the door. At a side bench, turn with the room.
    float x = 0, z = -2.2f, turn = 0;
    int host = visitHost(call);
    if (host >= 0) {
        const Site *at = &sites[host];
        x = fabsf(at->x) < 1 ? -1.19f : copysignf(1.46f, at->x);
        z = -1.30f;
        // The traveler's head is left of center. Look a little past
        // a host on the left. Leave floor space before the first toy.
        if (at->x > 1)
            turn = .40f;
        else if (at->x < -1)
            turn = -.08f;
        switch (call) {
        case CHIMNEY_HATS: x = -.62f; break;
        case NEWT_NURSERY:
        case TOY_HOUSE: x = .62f; break;
        case CRUMB_BAKERY:
        case THREE_BUCKETS: z = -1.45f; break;
        case BOOK_BINDER: x = 2.24f; z = -1.97f; turn = -.14f; break;
        case PAINT_HOUSE:
        case COAT_SHOP: turn = -.46f; break;
        case SOCK_MILL: x = -1.86f; z = -.83f; turn = -.48f; break;
        }
    }
    enter(g, callArea(call), x, z);
    g->p.yaw = g->face = turn;
    g->pitch = .05f;
    g->pin = pin;
    g->save |= first;
    g->call = (Call){0};
    note(g, places[g->p.area].name);
}
void goOutside(Game *g, int call) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    const Site *s = sites + callDoor(call);
    // Straight out from the wall, whichever way the wall faces.
    float turn = callFacing(call);
    g->page = PLAY;
    enter(g, callTown(call), s->x + 1.1f * sinf(turn), s->z + 1.1f * cosf(turn));
    g->p.yaw = g->face = turn;
    g->pin = pin;
    note(g, callTown(call) == FIELD ? "Saltwake" : places[callTown(call)].name);
}

// The Tangle. Green lies on top of red, and red lies on top of blue.
static const char *rope(Game *g, int k) {
    static const int order[NET_ROPES] = {1, 2, 0}; // When red, blue and green will come
    static const char *const stuck[NET_ROPES] = {"You pull the red one. It creaks. The green one is lying right across it.",
                                             "You pull the blue one. Nothing. The red one is sitting on it.", "The green one's free already. It's having a rest."};
    static const char *const comes[NET_ROPES] = {"Swoosh! The green one slides off the top. Now you can see the red one, and one small claw.",
                                             "Out comes the red one, all in one go. The claw waves. Only the blue one is left.", ""};
    if (g->p.calls & KNOT_DONE)
        return "All three ropes, in three neat coils. Nettle has labelled them NOT TO BE TANGLED. Somebody small has nibbled the label.";
    int at = g->call.step;
    if (order[k] != at) {
        g->sound = RUSTLE;
        return order[k] < at ? "That one's free already. It's in a neat coil, and proud of it." : stuck[k];
    }
    g->call.step++;
    if (g->call.step < NET_ROPES) {
        g->sound = CHIME;
        return comes[at];
    }
    return reward(g, KNOT_DONE,
                  "The knot falls open, and there's a crab in it with a cup of tea. 'I was having some peace and quiet,' it says.",
                  " You get 20 coins. The crab gets a biscuit.", " The crab gets a biscuit.");
}
static const char *nettle(Game *g) {
    g->sound = CHIME;
    const ShopWork *work = shopWork(&g->p, BOWL_TRADE);
    if (work)
        return work->neighbor;
    if (g->p.calls & KNOT_DONE)
        return "The crab's called Knot. It lives in the button tin now. It's better at mending than I am, but it only does one side.";
    return "I'm Nettle. I mend nets. This one's beaten me. Three ropes, and each one's lying on another. Pull whichever's on TOP. It keeps waving at me.";
}

// The Right Shell. A lid for the shy one, a view for the nosy one, two rooms for the twins.
static const char *winkle(Game *g) {
    static const char *const wants[CRABS] = {"This is Gerald. He's shy. He'd like a house with a LID, please, so he can shut it when people sing.",
                                             "This is Duchess. She's nosy. She wants to see EVERYTHING, from indoors, in her slippers.",
                                             "These are Bib and Bob. They're twins. They want one big room and one little one, and they'll fight about it."};
    g->sound = CHIME;
    if (g->p.calls & CRABS_DONE)
        return "Every crab housed! Gerald had a party. He put the lid on and nobody could get in. He says it was the best party he's ever been to.";
    return g->call.step == 0 ? "Winkle's Houses for Crabs! I've three fussy ones today. This is Gerald. He's shy. He wants a house with a LID. Which one?" : wants[g->call.step];
}
static const char *shell(Game *g, int k) {
    static const char *const about[CRABS] = {"A brown teapot, with a lid. There's a small brass plate on it that says GERALD.",
                                             "A jam jar by the window. Duchess is in it, in slippers, watching you watch her.",
                                             "A mitten. One big room, one little one. There's a line drawn down the middle in chalk."};
    static const char *const wrong[CRABS] = {"Clink. 'It's dark in here, and it smells of Tuesday,' says a small voice. That isn't the one.",
                                             "Everybody can see in! There's a great deal of scuttling. That isn't the one.",
                                             "It's very cozy, and very woolly, and it isn't the one. Winkle picks fluff off somebody."};
    static const char *const right[CRABS] = {"In he goes. Clink goes the lid. A tiny voice says 'perfect,' and then 'go away.' Next is Duchess. She's nosy. She wants a view.",
                                             "She walks once round the inside, and waves like a queen. Next, Bib and Bob. They're twins. One big room, one little one!", ""};
    if (g->p.calls & CRABS_DONE)
        return about[k];
    if (k != g->call.step) {
        g->sound = RUSTLE;
        return k < g->call.step ? "That one's taken. Somebody knocks on the inside, crossly." : wrong[k];
    }
    if (++g->call.step < CRABS) {
        g->sound = CHIME;
        return right[k];
    }
    return reward(g, CRABS_DONE,
                  "Bib takes the big room. Bob takes the thumb. Then they swap. Then they swap back.",
                  " Winkle gives you 20 coins and a very small rent book.", " Winkle gives you a very small rent book.");
}

// The Dry Room. Chair on the table, cushion on the chair, cat on the cushion.
static const char *ebb(Game *g) {
    g->sound = CHIME;
    if (g->p.calls & TIDE_DONE)
        return "Look at that. Dry cat! First time in nine years. I sit on the stairs now, and we watch the tide come in together. She has opinions.";
    return "I'm Ebb. The tide comes in at four. In HERE. Chair on the table, cushion on the chair, cat on the cushion! In that order. The cat's very firm.";
}
static const char *lift(Game *g, int k) {
    static const char *const early[LIFTS] = {"", "You put the cushion on the table. It slides off. It needs something to sit on, same as anybody.",
                                             "You pick up the cat. She looks at the table. She looks at you. She goes back and sits down. Not without a cushion."};
    static const char *const done[LIFTS] = {"Up goes the chair, onto the table. It looks surprised, and a bit grand.",
                                            "The cushion goes on the chair. The cat has stood up. She's pretending not to look.", ""};
    if (g->p.calls & TIDE_DONE)
        return k == 0 ? "The chair's on the table, for good. Ebb says it's called a throne now." : k == 1 ? "It's a very good cushion. You aren't allowed on it."
                                                                                                      : "She's asleep, up out of the wet. One paw hangs down. She'd like you to know that you may go.";
    if (k != g->call.step) {
        g->sound = RUSTLE;
        return k < g->call.step ? "That's up already, and dry." : early[k];
    }
    if (++g->call.step < LIFTS) {
        g->sound = CHIME;
        return done[k];
    }
    return reward(g, TIDE_DONE,
                  "The cat walks up the whole thing like a stair, turns round twice and sits. Four o'clock. In comes the tide, and it can't reach. Ebb cries a bit.",
                  " 20 coins.", "");
}

// The Echo Office. Listen to a jar, and take it to where it was shouted.
static const char *const heard[ECHOES] = {"'Moo.' And then, further off, 'moo.' And then somebody saying 'not in the HAY, Daisy.' You've got the first jar.",
                                          "'Hello-o-o. Hel...' PLOP. 'Was that my hat?' It sounds very round and wet in there. You've got the second jar.",
                                          "'YODEL-AY-EE...' Then a rumble. Then a lot of rumble. Then 'sorry!' You've got the last jar."};
static const char *echoJar(Game *g, int k) {
    if (g->p.calls & ECHOES_DONE)
        return "An empty jar, very clean. If you put your ear to it you can hear yourself putting your ear to it.";
    g->call.jar = k + 1;
    g->sound = k == 0 ? TONE_LOW : k == 1 ? RUSTLE : CHIME;
    return heard[k];
}
static const char *echoHole(Game *g, int k) {
    static const char *const names[ECHOES] = {"THE BARN", "THE WELL", "THE MOUNTAIN"};
    static char line[158];
    int jar = g->call.jar - 1;
    if (g->p.calls & ECHOES_DONE) {
        snprintf(line, sizeof line, "%s. It's quiet in there. Then, a long way off, something says thank you. Thank you. Thank you.", names[k]);
        return line;
    }
    if (g->call.filed >> k & 1)
        return "That echo's gone home already. You can just hear it, being pleased.";
    if (jar < 0) {
        snprintf(line, sizeof line, "A brass hole in the wall, marked %s. Echoes go in here. Pick up a jar and listen to it first.", names[k]);
        return line;
    }
    if (jar != k) {
        g->sound = TONE_LOW;
        snprintf(line, sizeof line, "You hold it up to %s. The echo says 'no-o-o-o.' It's very polite about it. Listen to the jar again.", names[k]);
        return line;
    }
    g->call.filed |= 1u << k;
    g->call.jar = 0;
    if (g->call.filed != (1u << ECHOES) - 1) {
        g->sound = CHIME;
        return k == 0 ? "'Mooooo!' Off it goes down the pipe. Somewhere, a cow looks up." : k == 1 ? "Plop! Off it goes. A moment later a hat comes OUT. Hark puts it on."
                                                                                                    : "Off it goes, rumbling. Hark holds on to the shelf until it's finished.";
    }
    return reward(g, ECHOES_DONE,
                  "The last one goes home. It's quite quiet. 'Thank you,' says Hark. 'Thank you,' says the room. 'That one's mine,' says Hark. 'It can stay.'",
                  " 20 coins.", "");
}
static const char *hark(Game *g) {
    g->sound = CHIME;
    if (g->p.calls & ECHOES_DONE)
        return "Nobody's lost an echo all day. All day. All day. Oh, stop it. It gets lonely, so it copies me. Copies me.";
    return "Shh. I'm Hark. This is where echoes come when nobody waits for them. Listen to a jar, then find the hole it belongs in. They do so want to go home.";
}

// Twill's Ropes. Four small bells, and a tune with five notes in it.
static const int tune[SUPPER_NOTES] = {0, 1, 2, 1, 3};
static const int notes[SMALL_BELLS] = {TONE_LOW, TONE_MIDDLE, TONE_HIGH, TONE_TOP};

void basketBell(Game *g) {
    const Save *p = &g->p;
    if (g->sound || g->page != PLAY || p->area != BELLBOUGH || g->fight.conflict ||
        g->poseTime % BASKET_TICKS != BASKET_LOW)
        return;
    const ShopWork *work = shopWork(p, BAKERY_TRADE);
    const Site *door = sites + callDoor(UPSIDE_BAKERY);
    if (work && !work->night && dist(p->x - door->x, p->z - door->z) < 6)
        g->sound = notes[1];
}
int tuneNote(int at) {
    return (unsigned)at < SUPPER_NOTES ? tune[at] : -1;
}
static const char *twill(Game *g) {
    g->sound = CHIME;
    g->call.step = 0;
    const ShopWork *work = shopWork(&g->p, BAKERY_TRADE);
    if (work)
        return work->neighbor;
    if (g->p.calls & TUNE_DONE)
        return "They all come up when you play it now! Even the one with the bad knee. Play what you like. The ropes don't mind.";
    return "I'm Twill. I sell ropes, and every rope needs a bell on it. Play my tune and the whole tree comes for supper! Red, gold, green, gold, blue.";
}
static const char *smallBell(Game *g, int k) {
    static const char *const names[SMALL_BELLS] = {"Red", "Gold", "Green", "Blue"};
    char line[64];
    g->sound = notes[k];
    g->call.played = k + 1;
    if (!(g->p.calls & TUNE_DONE)) {
        g->call.step = k == tune[g->call.step] ? g->call.step + 1 : k == tune[0];
        if (g->call.step == SUPPER_NOTES) {
            return reward(g, TUNE_DONE,
                          "Ding, dong, ding, dong, DING! Doors bang all the way up the tree. Forty people arrive with spoons. Twill hasn't made any supper.",
                          " 20 coins, quick!", "");
        }
        snprintf(line, sizeof line, "%s   /   %d of %d", names[k], g->call.step, SUPPER_NOTES);
    } else
        snprintf(line, sizeof line, "%s", names[k]);
    note(g, line);
    return NULL;
}

// And one thing in each that can be done again tomorrow.
static const char *again(Game *g, int call) {
    enum { TURNS = 3 };
    static const char *const words[CALLS][TURNS] = {
        {"You have a go at mending. Over, under, through. It's a very good net for catching one enormous fish, slowly.",
         "Over, under, through. You've mended your sleeve to it. Nettle cuts you out and says it happens to everybody.",
         "Over, under, through, and it holds! Nettle hangs it up by the door, where the good ones go."},
        {"You taste the pot. Needs salt. Brim puts salt in. You taste it again. Needs potato. This goes on for some time. You feel ready for anything.",
         "You taste the pot. It tastes of Thursday, but a good one. You feel ready for anything.",
         "You taste the pot. There's a bay leaf in it, and a wooden spoon, and a small note that says HELLO. You feel ready for anything."},
        {"You look in the smallest house. It has a smallest bed, and a smallest book. The book's called 'Legs'.",
         "There's a queue of crabs on the shelf. They all have tiny suitcases. One has a tiny hat stand.",
         "FOR RENT, says a card. ONE SOCK. HAS CHARACTER. You sniff it. It has a lot of character."},
        {"You look at the marks on the wall. MONDAY, knees. TUESDAY, knees. WEDNESDAY, hat. Something happened on Wednesday.",
         "There's a fish drawn on the wall, quite high up. Next to it Ebb has written 'he was very polite about it'.",
         "You stand by the wall and mark your own height, in chalk. The tide has been taller than you nine times."},
        {"You shut your eyes and take a bun from the ceiling. It's still warm. You feel ready for anything.",
         "You knead some dough. It climbs up your arm. Madder says that's how you know it likes you. You feel ready for anything.",
         "You bounce on the flour sacks and very nearly touch the floor. The ceiling. You have a bun to get over it. You feel ready for anything."},
        {"You shout 'HELLO' into the big brass horn. It says 'who is it?' That's new.",
         "You whisper into the horn. It whispers back, a bit cleverer than you did.",
         "You sing one note into the horn. It comes back as a chord, with a drum on the end."},
        {"You tie a knot. Twill looks at it for a long time. 'That's a new one,' says Twill. 'How does it come out?' It doesn't.",
         "You swing on the longest rope, right across the room and back. Nobody sees. Then everybody claps, from the window.",
         "You try to jump rope with a rope as thick as your arm. The whole tree wobbles. You stop at one."}};
    int turn = (g->call.again++ + (int)g->p.sunrises) % TURNS;
    if (call == SECOND_BOWL || call == UPSIDE_BAKERY)
        feedCaller(g);
    else
        g->sound = call == ECHO_OFFICE ? TRUE_NOTE : RUSTLE;
    return words[call][turn];
}
const char *callsVisit(Game *g, int site) {
#define AMONG(FIRST, N) (site >= (FIRST) && site < (FIRST) + (N))
    if (AMONG(CALL_DOOR, CALLS)) {
        goInside(g, site - CALL_DOOR);
        return NULL;
    }
    if (AMONG(VISIT_DOOR, FAR_CALLS)) {
        goInside(g, FIRST_VISIT + site - VISIT_DOOR);
        return NULL;
    }
    if (AMONG(VISIT_OUT, FAR_CALLS)) {
        goOutside(g, FIRST_VISIT + site - VISIT_OUT);
        return NULL;
    }
    if (site >= VISIT_AGAIN)
        return visitsVisit(g, site);
    if (AMONG(CALL_OUT, CALLS)) {
        goOutside(g, site - CALL_OUT);
        return NULL;
    }
    if (AMONG(CALL_AGAIN, CALLS))
        return again(g, site - CALL_AGAIN);
    if (AMONG(NET_ROPE, NET_ROPES))
        return rope(g, site - NET_ROPE);
    if (AMONG(CRAB_HOUSE, CRABS))
        return shell(g, site - CRAB_HOUSE);
    if (AMONG(TIDE_LIFT, LIFTS))
        return lift(g, site - TIDE_LIFT);
    if (AMONG(ECHO_JAR, ECHOES))
        return echoJar(g, site - ECHO_JAR);
    if (AMONG(ECHO_HOLE, ECHOES))
        return echoHole(g, site - ECHO_HOLE);
    if (AMONG(SMALL_BELL, SMALL_BELLS))
        return smallBell(g, site - SMALL_BELL);
#undef AMONG
    switch (site) {
    case NETTLE:
        return nettle(g);
    case BRIM:
        openCounter(g, BOWL_TRADE);
        return NULL;
    case WINKLE:
        return winkle(g);
    case EBB:
        return ebb(g);
    case MADDER:
        openCounter(g, BAKERY_TRADE);
        return NULL;
    case HARK:
        return hark(g);
    default:
        return twill(g);
    }
}
