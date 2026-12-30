#include "conversations.h"
#include <stdio.h>
#include <string.h>

const char *const kittenNames[KITTENS] = {"Humbug", "Crumb", "Shadow", "Upstairs", "Button", "Cuckoo"};
const Sweet sweets[SWEETS] = {
    {"Stripy humbug", "Black and white. It lasts from here to the river, if you don't talk.",
     "You put it in and forget about it. Much later, there it is! Hello again.", 1},
    {"Sherbet cloud", "It looks like a cloud. It behaves like one too.", "It fizzes right up your nose. You float, very slightly. Nobody sees.", 2},
    {"Toffee dragon", "The wings snap off. The tail takes a while.", "You save the head till last. It has a kind face. You eat the kind face.", 3},
    {"Gobstopper", "It changes color five times. You'll want a mirror.", "Red. Blue. Green. A color you haven't met. Then blue again.", 2}};
const ShopPart shopParts[SHOP_PARTS] = {
    {"A share in the shop", "Dilly buys more sugar. You get some of what comes back.", "You own a bit of a sweet shop! Which bit? Dilly says the good bit.", 60, 6},
    {"A toffee machine", "It pulls the toffee so that Dilly's arms can have a rest.", "It goes stretch, flop, stretch, flop. You could watch it all day.", 90, 12},
    {"A big front window", "So that people stop, and look, and come in.", "There are already four noses on it. One is a goat's.", 120, 20}};

static bool sawHouse(const Save *p, int house) {
    return p->homes >> house & 1;
}
bool hasKitten(const Save *p, int k) {
    return p->homes & (unsigned)FOUND_KITTEN << k;
}
int kittensFound(const Save *p) {
    int n = 0;
    for (int k = 0; k < KITTENS; k++)
        n += hasKitten(p, k);
    return n;
}
int houseCat(const Save *p) {
    return (int)(p->homes / HOUSE_CAT & 7) - 1;
}
int carrying(const Save *p) {
    return (int)(p->homes / CARRIED & 3) - 1;
}
int shopShare(const Save *p) {
    return p->homes / SHOP_SHARE & 3;
}
int shopRate(const Save *p) {
    int n = shopShare(p);
    return n ? shopParts[n - 1].rate : 0;
}
static int shopLimit(void) {
    return shopParts[SHOP_PARTS - 1].rate * SHOP_DAYS * DAY_TICKS;
}
bool validHomes(const Save *p) {
    unsigned k = p->homes;
    if (k & ~(unsigned)HOMES_BITS)
        return false;
    int here = houseOf(p->area), cat = houseCat(p), held = carrying(p);
    if (here >= 0 && !sawHouse(p, here))
        return false;
    for (int i = 0; i < KITTENS; i++)
        if (hasKitten(p, i) && !sawHouse(p, i))
            return false;
    // The last one was never lost at all, so it can only be found last.
    if (hasKitten(p, CAT_HOUSE) && (k & ALL_KITTENS) != ALL_KITTENS)
        return false;
    if (((k & MET_TIBB) && !sawHouse(p, CAT_HOUSE)) || ((k & CATS_HOME) && (!(k & MET_TIBB) || (k & ALL_KITTENS) != ALL_KITTENS)))
        return false;
    if (cat >= KITTENS || (cat >= 0 && !(k & CATS_HOME)))
        return false;
    if (((k & SHADES_DONE) && !sawHouse(p, TOR_HOUSE)) || ((k & CLOCKS_DONE) && !sawHouse(p, CLOCK_HOUSE)) ||
        ((k & TOAST_DONE) && !sawHouse(p, TALLA_HOUSE)) || ((k & TOAST_TODAY) && !(k & TOAST_DONE)))
        return false;
    if (((k & ALL_RETURNED) || held >= 0) && !sawHouse(p, LOST_HOUSE))
        return false;
    if (held >= 0 && (k & (unsigned)RETURNED << held))
        return false;
    if (shopShare(p) && !sawHouse(p, SWEET_HOUSE))
        return false;
    return p->sweetTill >= 0 && p->sweetTill <= shopLimit() && (shopShare(p) || !p->sweetTill);
}
void mindShop(Game *g) {
    Save *p = &g->p;
    for (int k = 0; k < TRADES_OPEN; k++) {
        int *till = tradeTill(p, k), before = *till, cap = tradeLimit(k);
        if (!tradeRate(p, k) || before >= cap)
            continue;
        *till = before + tradeRate(p, k) > cap ? cap : before + tradeRate(p, k);
        if (before / DAY_TICKS != *till / DAY_TICKS)
            g->save = 1;
    }
}
void homesMorning(Save *p) {
    p->homes &= ~(unsigned)TOAST_TODAY;
}

bool homesOpen(const Save *p, int site) {
    if (site >= KITTEN && site < KITTEN + KITTENS) {
        int k = site - KITTEN;
        return !hasKitten(p, k) && (k != CAT_HOUSE || kittensFound(p) == KITTENS - 1);
    }
    if (site >= LOST_THING && site < LOST_THING + LOST_THINGS) {
        int k = site - LOST_THING;
        return carrying(p) != k && !(p->homes & (unsigned)RETURNED << k);
    }
    if (site == CAT_BASKETS)
        return p->homes & CATS_HOME;
    return true;
}
static void reward(Game *g, int coins, int xp) {
    Save *p = &g->p;
    giveCoins(g, coins);
    gainExperience(p, xp);
    g->save = 1;
    g->sound = CHIME;
}
// Go round to whichever clock it is and it moves by its own idea of an hour.
static const int startHour[CLOCKS] = {1, 6, 9}, stride[CLOCKS] = {1, -1, 2};
enum { TEA_TIME = 3 };
// Nobody has touched it while it says zero, whether you walked in or woke up here.
int clockHour(const Game *g, int k) {
    return g->p.homes & CLOCKS_DONE ? TEA_TIME : g->household.hour[k] ? g->household.hour[k] : startHour[k];
}
static void goIn(Game *g, int house) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    bool first = !sawHouse(&g->p, house);
    g->p.homes |= 1u << house;
    g->page = PLAY;
    enter(g, SWEET_SHOP + house, 0, -2.2f);
    g->p.yaw = g->face = 0;
    g->pitch = .05f;
    g->pin = pin;
    g->save |= first;
    g->household = (Household){0};
    note(g, places[g->p.area].name);
}
static void goOut(Game *g, int house) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    const Site *s = sites + HOUSE_DOOR + house;
    g->page = PLAY;
    enter(g, FIELD, s->x, s->z - 1.1f);
    g->p.yaw = g->face = PI;
    g->pin = pin;
    note(g, "Brindlewick");
}

static const char *findKitten(Game *g, int k) {
    static const char *const words[KITTENS] = {
        "A stripy kitten, asleep in the humbug jar. You very nearly bought it. Into your coat it goes.",
        "A kitten in the bread bin. It has eaten its way in and is waiting to be able to get out. Into your coat it goes.",
        "One of the shadows on the wall has whiskers. It isn't a shadow. Tor laughs so much the bed squeaks. Into your coat it goes.",
        "On top of the wardrobe, looking down at you. It has been there the whole time. It wasn't lost. It was busy.",
        "A kitten in a hat box, with a label on. 'KITTEN. FOUND TUESDAY.' Into your coat it goes.",
        "The little door opens and a kitten looks out. It's three o'clock. Or it's a kitten. Into your coat it goes."};
    g->p.homes |= (unsigned)FOUND_KITTEN << k;
    g->save = 1;
    g->sound = CHIME;
    char line[64];
    int n = kittensFound(&g->p);
    if (n < KITTENS)
        snprintf(line, sizeof line, "%s   /   %d of %d kittens", kittenNames[k], n, KITTENS);
    else
        snprintf(line, sizeof line, "%s   /   That's all six! Tell Tibb", kittenNames[k]);
    note(g, line);
    return words[k];
}
static const char *tibb(Game *g) {
    static char line[158];
    Save *p = &g->p;
    g->sound = CHIME;
    if (!(p->homes & MET_TIBB)) {
        p->homes |= MET_TIBB;
        g->save = 1;
        if ((p->homes & ALL_KITTENS) != ALL_KITTENS)
            return "Shh, they're asleep. This is a hotel for cats! Six kittens checked in on Monday. I can count to none of them. They do love other people's houses.";
    }
    if (p->homes & CATS_HOME)
        return houseCat(p) < 0 ? "All asleep! One of them keeps looking at you, though. Go to the baskets and see. There's always room by a fire for one more."
                               : "They came back for a visit yesterday and told the others all about you. I think it was good. There was purring.";
    int n = kittensFound(p);
    if (n == KITTENS) {
        p->homes |= CATS_HOME;
        reward(g, 40, 30);
        return "All six! And one of them was on my own wardrobe? Don't tell anybody. Here's 40 coins. Now go and look in the baskets. I think you've been picked.";
    }
    if (n == KITTENS - 1)
        return p->homes & (FOUND_KITTEN << 3) // The one on the wardrobe
                   ? "Five! There's one more, and I've looked everywhere in here. It'll be in somebody else's house, then. Somewhere warm, with a lid."
                   : "Five! There's one more, and I've looked everywhere. I've looked under everything. I haven't looked on TOP of anything.";
    snprintf(line, sizeof line, "%s They get into the houses round the square. Warm places. Jars. Bins. Anywhere with a lid.",
             n ? n == 1 ? "One! Only five to go." : n == 2 ? "Two! They've missed you already." : n == 3 ? "Three! That's half a set." : "Four! I can hear myself think."
               : "Still six gone.");
    return line;
}
static const char *baskets(Game *g) {
    static char line[158];
    Save *p = &g->p;
    int k = (houseCat(p) + 1) % KITTENS;
    static const char *const ways[KITTENS] = {"purrs like a small cart", "smells of toast", "is a bit see-through in the evenings",
                                              "will want the highest shelf", "likes being in boxes", "wakes up exactly on the hour"};
    p->homes = (p->homes & ~(7u * HOUSE_CAT)) | (unsigned)(k + 1) * HOUSE_CAT;
    g->save = 1;
    g->sound = CHIME;
    snprintf(line, sizeof line, "%s climbs out and sits on your foot. %s %s. %s", kittenNames[k], kittenNames[k], ways[k],
             p->flags & DEED ? "They'll be on the rug when you get home. Ask again to take somebody else."
                             : "They'll be on the rug, as soon as you have a cottage. Ask again to swap.");
    return line;
}

static const char *tor(Game *g) {
    Save *p = &g->p;
    static const char *const riddles[SHADES] = {"First one! It has a very long neck, it's cross about bread, and it goes HONK. Which paper?",
                                               "Now one with long ears that can't sit still. I know how it feels. Well, I do in my head.",
                                               "Last one. Trees grow on its head. Nobody has told it."};
    g->sound = CHIME;
    if (p->homes & SHADES_DONE)
        return p->sunrises & 1 ? "I'm drawing everybody who comes in. You're on page one. I did your nose twice, because it was good the first time."
                               : "I counted eleven clouds today. One was you. You waved, so I put that in.";
    if (g->household.shade == 0)
        return livesWithYou(p) // He came to the party
                   ? "It's you! I'm still telling everybody about the party. Let's play shadows. It goes HONK and it's cross about bread. Fetch me that paper!"
                   : "You're the one who goes OUTSIDE! I'm Tor. I can't, just now. Let's play shadows. It goes HONK and it's cross about bread. Fetch me that paper!";
    return riddles[g->household.shade];
}
static const char *shade(Game *g, int k) {
    Save *p = &g->p;
    static const char *const seen[SHADES] = {"A paper goose. Its shadow on the wall is about to complain.", "A paper hare. The shadow is still wobbling from the last jump.",
                                             "A paper stag. Its shadow needs the whole wall, and a bit of the ceiling."};
    if (p->homes & SHADES_DONE)
        return seen[k];
    if (k != g->household.shade) {
        g->sound = RUSTLE;
        return k == 0 ? "Tor holds up the goose. The goose shadow looks round the room for a mistake. 'No, not that one!' You both laugh."
             : k == 1 ? "Tor holds up the hare. It bounces off the wall and has to be caught. 'No! But do it again!'"
                      : "Tor holds up the stag. It gets stuck in the curtains. 'No! It's too big for that one!'";
    }
    if (++g->household.shade < SHADES) {
        g->sound = CHIME;
        return k == 0 ? "HONK! The shadow stretches right over the ceiling. Now find one with long ears that can't sit still."
                      : "It hops from the wall to the door and back. Now the last one. Trees grow on its head, and nobody has told it.";
    }
    p->homes |= SHADES_DONE;
    reward(g, 0, 25);
    g->sound = TRUE_NOTE;
    return "The stag stands up, all the way to the ceiling. It's very quiet. 'That's what it's like outside,' says Tor. 'Isn't it?' It is. It's just like that.";
}

static const char *lever(Game *g, int k) {
    Save *p = &g->p;
    static const char *const wrong[LEVERS] = {"The egg wakes up, looks at the empty plate, and goes back to bed. Start again!",
                                              "The toast jumps before anybody's ready. It's on the ceiling now, with the others. Start again!",
                                              "Butter first! It lands on the cat's chair. There isn't a cat. There is now a buttery chair. Start again!"};
    if (p->homes & TOAST_DONE) {
        if (p->homes & TOAST_TODAY)
            return "One breakfast each day, or it gets overexcited. There's a spring in it from a mattress.";
        p->homes |= TOAST_TODAY;
        p->hp = 100;
        g->energy = g->mana = 100;
        g->save = 1;
        g->sound = CHIME;
        return "Clonk. Boing. Splat. Egg on toast, with butter, still warm. You feel ready for anything. Even washing up.";
    }
    if (k != g->household.lever) {
        g->household.lever = 0;
        g->sound = TONE_LOW;
        return wrong[k];
    }
    if (++g->household.lever < LEVERS) {
        g->sound = UI;
        return k == 0 ? "The egg rolls down its little stair and lands sitting up. So far, so good." : "Boing! The toast jumps, turns over twice, and lands under the egg. It bowed.";
    }
    p->homes |= TOAST_DONE | TOAST_TODAY;
    p->hp = 100;
    g->energy = g->mana = 100;
    reward(g, 10, 20);
    return "Splat. Perfect. Somebody outside shouts 'IT WORKED?' That's Pip. There are 10 coins under the plate for whoever got it going. It'll make breakfast every day.";
}

static bool agree(const Game *g) {
    for (int i = 0; i < CLOCKS; i++)
        if (clockHour(g, i) != TEA_TIME)
            return false;
    return true;
}
static const char *windClock(Game *g, int k) {
    Save *p = &g->p;
    static const char *const names[CLOCKS] = {"The tall clock", "The round clock", "The cuckoo clock"};
    if (p->homes & CLOCKS_DONE)
        return k == 2 ? "Three o'clock. The cuckoo comes out, sees everything is fine, and goes back in. It seems a bit disappointed."
                      : "Three o'clock, like all the others. It's always tea time in here now. Nobody has complained.";
    Household *h = &g->household;
    h->hour[k] = (clockHour(g, k) + stride[k] + 11) % 12 + 1;
    g->sound = UI;
    if (agree(g)) {
        p->homes |= CLOCKS_DONE;
        reward(g, 20, 25);
        g->sound = BELL;
        return "BONG. DING. CUCKOO. All together! Cobb takes off their hat. 'Forty years,' they say. 'I'd stopped hoping.' You get 20 coins, and tea.";
    }
    char line[64];
    snprintf(line, sizeof line, "%s   /   %d o'clock%s", names[k], h->hour[k], h->hour[k] == TEA_TIME ? "   Yes!" : "");
    note(g, line);
    return NULL;
}
static const char *cobb(Game *g) {
    g->sound = CHIME;
    if (g->p.homes & CLOCKS_DONE)
        return "Shh. Listen. Tick. Tick. Tick. They're all saying the same thing! I've brought a chair in, just to sit in the middle of it.";
    return "I'm Cobb. I make clocks. They won't agree! I only want three o'clock. The tall one goes on, the round one goes BACK, and the cuckoo skips one.";
}

// Who a thing belongs to is somewhere on the thing.
static const int owners[LOST_THINGS] = {SHEPHERD, GUARD, TRADER};
static const char *lostThing(Game *g, int k) {
    static const char *const clues[LOST_THINGS] = {
        "One enormous sock, green. It has wool in it, but on the outside. Somebody has sewn a small sheep on the toe. You'll look for the owner.",
        "A tin whistle on a string. It says 'HALT!' on one side and 'please' on the other. You'll look for the owner.",
        "A tiny book. 'Things I have paid too much for.' It's full. The last page says 'this book.' You'll look for the owner."};
    if (carrying(&g->p) >= 0)
        return "One thing at a time, says Mabel. That's how all of this got lost in the first place.";
    g->p.homes |= (unsigned)(k + 1) * CARRIED;
    g->save = 1;
    g->sound = RUSTLE;
    note(g, k == 0 ? "You have the sock" : k == 1 ? "You have the whistle" : "You have the tiny book");
    return clues[k];
}
// Said before anything else they had to say. They'll still say that afterwards.
const char *handOver(Game *g, int site) {
    static const char *const thanks[LOST_THINGS] = {
        "My sock! The ram's sock, I mean. He only wears the one. He's been leaning to the left all week. Here, have 12 coins.",
        "My whistle! I've been shouting 'halt, please' for days. It's not the same. My throat says thank you. So do I. 12 coins.",
        "Shh! Give me that. Did you read it? You read it. It's a very serious book about business. 12 coins, and we never speak of the hat."};
    int k = carrying(&g->p);
    if (k < 0 || site != owners[k])
        return NULL;
    g->p.homes = (g->p.homes & ~(3u * CARRIED)) | (unsigned)RETURNED << k;
    reward(g, 12, 10);
    return thanks[k];
}
static const char *mabel(Game *g) {
    Save *p = &g->p;
    static const char *const held[LOST_THINGS] = {"You've still got the sock. Who do we know with wool on them, and a soft spot for sheep?",
                                                  "You've still got the whistle. Who stands about on the road telling people to halt?",
                                                  "You've still got the tiny book. Who's always buying things, and always a bit sorry?"};
    g->sound = CHIME;
    if (carrying(p) >= 0)
        return held[carrying(p)];
    if ((p->homes & ALL_RETURNED) == ALL_RETURNED)
        return "All gone home! I don't know what to do with my hands. Oh, wait. Somebody has just left an entire boat.";
    if (p->homes & ALL_RETURNED)
        return "One less! Take another, if you like. I had a system once. I put it down somewhere.";
    return "Lost Property. I'm Mabel. Everything ends up here in the end, even me. Pick something off the table and see if you can work out whose it is.";
}

void openCounter(Game *g, int trade) {
    g->page = SWEET_COUNTER;
    g->household.trade = trade;
    g->household.eaten = 0;
    g->row = 0;
    g->household.sure = false;
    g->notice = 0;
    g->sound = UI;
}
// The footer promises the next action. Only a confirmed offer can
// charge for an improvement. A finished shop still has news to share.
const char *counterPrompt(const Game *g, int waiting) {
    int trade = g->household.trade;
    if (g->household.sure)
        return "A  Yes, pay     B  No, wait";
    if (g->row < SWEETS)
        return "A  Buy and eat     B  Back";
    int n = tradeShare(&g->p, trade);
    if (g->row == SWEETS) {
        if (n == SHOP_PARTS)
            return "A  Ask     B  Back";
        if (g->p.gold >= counters[trade].parts[n].price)
            return "A  Review cost     B  Back";
    } else if (n && canCollect(&g->p, waiting))
        return "A  Collect     B  Back";
    return "A  Check     B  Back";
}

void sweetInput(Game *g, unsigned h) {
    Save *p = &g->p;
    bool *sure = &g->household.sure;
    int trade = g->household.trade;
    const Counter *shop = counters + trade;
    if (h & (B | START | SELECT)) {
        if (*sure && (h & B)) {
            *sure = false;
            return;
        }
        g->page = PLAY;
        g->row = 0;
        g->notice = 0;
        return;
    }
    if (h & (UP | DOWN)) {
        g->row = (g->row + (h & UP ? SWEET_ROWS - 1 : 1)) % SWEET_ROWS;
        g->notice = 0;
        *sure = false;
        g->sound = UI;
        return;
    }
    if (!(h & A))
        return;
    if (g->row < SWEETS) {
        const Sweet *s = shop->goods + g->row;
        if (p->gold < s->price) {
            note(g, "Not enough coins yet");
            return;
        }
        p->gold -= s->price;
        p->hp = 100;
        g->energy = g->mana = 100;
        g->save = 1;
        g->sound = CHIME;
        note(g, "Yum!");
        g->household.eaten = g->row + 1;
        return;
    }
    if (g->row == SWEETS) {
        int n = tradeShare(p, trade);
        if (n == SHOP_PARTS) {
            note(g, shop->full);
            return;
        }
        if (p->gold < shop->parts[n].price) {
            note(g, "Not enough coins yet. It'll wait.");
            return;
        }
        if (!*sure) {
            *sure = true;
            return;
        }
        *sure = false;
        p->gold -= shop->parts[n].price;
        buyShare(p, trade);
        g->save = 1;
        g->sound = BELL;
        note(g, n ? "Paid! Come round the counter and look" : "You're partners!");
        return;
    }
    int *till = tradeTill(p, trade), coins = *till / DAY_TICKS;
    if (!tradeShare(p, trade) || !coins) {
        note(g, tradeShare(p, trade) ? "No whole coins in your jar yet" : "Buy a share, and there'll be a jar for you");
        return;
    }
    coins = canCollect(p, coins);
    if (!coins) {
        note(g, "Purse full. The jar will wait.");
        return;
    }
    *till -= coins * DAY_TICKS;
    p->gold += coins;
    char line[64];
    if (*till >= DAY_TICKS)
        snprintf(line, sizeof line, "Took %d   /   %d in the jar", coins, *till / DAY_TICKS);
    else
        snprintf(line, sizeof line, "%d coin%s from your jar", coins, coins == 1 ? "" : "s");
    note(g, line);
    g->save = 1;
    g->sound = CHIME;
}

// One more thing to do in each house. None of it is any use, except for being
// fed, and being fed is quite a lot of use.
static const char *homely(Game *g, int house) {
    Save *p = &g->p;
    Household *h = &g->household;
    enum { TURNS = 4 };
    static const char *const words[HOUSEHOLDS][TURNS] = {
        {"Three pink, two green, and a blue one that was looking at you. Dilly weighs the bag, winks, and says samples are free. You feel terrific.",
         "All yellow. Every one. Lemon, banana, custard, and one that's just called Tuesday. Your teeth are singing. You feel terrific.",
         "You shut your eyes and dip a hand in. Mint! Mint! Toffee! Button! Dilly wondered where that button went. You feel terrific.",
         "One of everything. The bag's as big as your head. You say it's to share. It gets as far as the door. You feel terrific."},
        {"Carrots, barley, and something Pip put in when nobody was looking. It's a dumpling. It's the best bit. You feel ready for anything.",
         "Talla says it needs salt. Pip says it needs jam. You have a second spoonful, to be fair to everyone. You feel ready for anything.",
         "It's been on since Thursday and gets better every day. By next week it'll be able to run the shop. You feel ready for anything.",
         "Hot! Hot! Hot! Good! Hot! Good! You feel ready for anything, as soon as you can feel your tongue."},
        {"It's all here. The bell, the bridge, Talla's chimney. There's a paper you by the square, with one arm up. Tor says you're waving.",
         "There's a new paper goose on the well. Tor makes one for every goose that gets out. He's nearly out of paper.",
         "You blow, very gently. All the little trees lean over, and then stand up again. 'That's WIND,' says Tor. 'I've read about it.'",
         "One tiny house has a tiny window with a tiny bed in it. You look up. Tor is looking back at you. He's grinning."},
        {"", "", "", ""},
        {"A straw one with cherries. You look like a pudding. Mabel says it suits you, and then has to go and stand behind a shelf.",
         "An admiral's hat. It comes down to your chin. From inside, everything smells of sea and peppermint. 'Ahoy,' you say.",
         "This one's a tea cozy. You wear it anyway. The mirror doesn't say anything. It's a very polite mirror.",
         "The tallest hat in the shop. There's a smaller hat inside it. And inside that one there's a biscuit. Finders keepers."},
        {"Three o'clock exactly. Tea for two, and a slice with the number six on it. The whole room ticks. You feel completely mended.",
         "Cobb pours. It takes twelve seconds. It always takes twelve seconds. You have the slice with the seven. You feel completely mended.",
         "'One lump or two?' says Cobb. 'Tick,' says the clock. 'Two,' says the other clock. You feel completely mended.",
         "It's still three o'clock. So it's still time for tea! This is the best house in the village. You feel completely mended."}};
    int turn = (h->again++ + (int)p->sunrises) % TURNS;
    if (house == CAT_HOUSE) {
        h->feather = 420;
        g->sound = p->homes & CATS_HOME ? CHIME : RUSTLE;
        note(g, p->homes & CATS_HOME ? turn % 2 ? "Pounce! Pounce! Missed. Pounce!" : "Everybody is awake now" : "Nobody. Somewhere in the village, six tails twitch");
        return NULL;
    }
    if (house == CLOCK_HOUSE && !(p->homes & CLOCKS_DONE)) {
        g->sound = UI;
        return "Tea is at three. One clock says it was hours ago and another says it isn't yet. Cobb won't pour until they agree. The cake looks very good.";
    }
    if (house == SWEET_HOUSE || house == TALLA_HOUSE || house == CLOCK_HOUSE) {
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = CHIME;
    } else
        g->sound = RUSTLE;
    return words[house][turn];
}
const char *homesVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= HOUSE_DOOR && site < HOUSE_DOOR + HOUSEHOLDS) {
        goIn(g, site - HOUSE_DOOR);
        return NULL;
    }
    if (site >= HOUSE_OUT && site < HOUSE_OUT + HOUSEHOLDS) {
        goOut(g, site - HOUSE_OUT);
        return NULL;
    }
    if (site >= HOMELY && site < HOMELY + HOUSEHOLDS)
        return homely(g, site - HOMELY);
    if (site >= KITTEN && site < KITTEN + KITTENS)
        return findKitten(g, site - KITTEN);
    if (site >= EGG_LEVER && site < EGG_LEVER + LEVERS)
        return lever(g, site - EGG_LEVER);
    if (site >= PAPER_SHADE && site < PAPER_SHADE + SHADES)
        return shade(g, site - PAPER_SHADE);
    if (site >= LOST_THING && site < LOST_THING + LOST_THINGS)
        return lostThing(g, site - LOST_THING);
    if (site >= CLOCK_DIAL && site < CLOCK_DIAL + CLOCKS)
        return windClock(g, site - CLOCK_DIAL);
    switch (site) {
    case DILLY:
        openCounter(g, SWEET_TRADE);
        return NULL;
    case TOFFEE_PULL:
        g->sound = UI;
        return shopShare(p) >= 2 ? shopParts[1].done : "A hook on the wall, for pulling toffee. Dilly does it by hand. She has arms like a blacksmith's. Talla has said so.";
    case PIPS_NOTE:
        g->sound = RUSTLE;
        return p->homes & TOAST_DONE ? "Pip has written 'IT WORKS' and underlined it nine times. The ninth one goes off the paper and across the table."
                                     : "BREAKFAST MACHINE, by Pip. The egg has to wake up first. Then the toast jumps. Butter is last, because it's shy. DO NOT do it in another order. We did.";
    case SMITHS_PEGS:
        g->sound = UI;
        return "Six hooks. Five have hammers. The last one has a very small pink apron, with burn marks. It says BOSS on it. It's Talla's size.";
    case TOR_SITE:
        return tor(g);
    case TOR_WINDOW:
        g->sound = RUSTLE;
        return completed(p, Q_TOR) ? "One pear tree, and the lamp you brought, looking out. Tor has drawn a line round it on the glass, so it can't leave."
                       : "One pear tree. Every leaf has a name, written on the wall. The bird is called Bird. Tor says it wouldn't answer to anything else.";
    case TIBB:
        return tibb(g);
    case CAT_BASKETS:
        return baskets(g);
    case GUEST_BOOK:
        g->sound = RUSTLE;
        return "The guest book. Every page is paw prints. One says 'Fish was good. Bed was round.' It's Tibb's writing. Tibb says it was dictated.";
    case MABEL:
        return mabel(g);
    case LOST_SHELF:
        g->sound = UI;
        return "Nine left gloves. A door. Half a trumpet. A jar of 'last Thursday'. A sign saying PLEASE DO NOT LOSE THIS SIGN.";
    case COBB:
        return cobb(g);
    default:
        g->sound = UI;
        return "Hundreds of tiny drawers. Springs. Smaller springs. One drawer says 'the smallest spring'. It's empty. Or it isn't. It's hard to say.";
    }
}
// One line for the map and the notice board.
void kittenLine(const Save *p, char *out, int size) {
    if (p->homes & CATS_HOME)
        snprintf(out, size, "All six kittens are back at the Sleepy Paw.");
    else if (kittensFound(p) == KITTENS)
        snprintf(out, size, "All six kittens. Tell Tibb at the Sleepy Paw.");
    else
        snprintf(out, size, "%d of %d kittens found. One in each house.", kittensFound(p), KITTENS);
}
