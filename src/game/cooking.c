#include "game.h"

enum { L_BLOOM = 1, L_COMB, L_TROUT, L_HUSHFIN, L_EEL, L_BEAN, L_GOURD, L_CABBAGE, L_CARROT, L_MARROW };
static const int packed[LARDER + 1] = {0, STARBLOOM, COMB, TROUT, HUSHFIN_FISH, STAIR_EEL};
static const char *const grown[BARROW_CROPS + 1] = {0, "Sunbean", "Giggling gourd", "Moon cabbage", "Shy carrot", "Singing marrow"};
const Dish dishes[DISHES + 1] = {
    {{0}, 0, "", "", "", ""},
    [STAR_JAM] = {{L_BLOOM, L_BLOOM, L_COMB}, 16, "Star jam", "Your mana fills up faster.", "Two blue flowers, and something sticky.",
                  "It twinkles all the way down. Your ears feel clever."},
    [BLUE_TROUT] = {{L_BLOOM, L_TROUT}, 14, "Blue trout", "Wild animals let you come closer.", "A fish that wanted to be a flower.",
                    "Your tongue's gone blue. A sparrow thinks you look very nice."},
    [BEANS_ON_TROUT] = {{L_TROUT, L_BEAN}, 18, "Beans on trout", "Your stamina comes back faster.", "Like beans on toast. There isn't any toast.",
                        "It's sunny in your tummy. One of the beans winks on its way in."},
    [GIGGLE_PIE] = {{L_COMB, L_GOURD}, 18, "Giggle pie", "You can jump higher.", "Something that laughs, and something sweet.",
                    "Hee! Hee hee! It goes straight to your knees. They're ever so bouncy."},
    [MOON_SOUP] = {{L_BLOOM, L_CABBAGE}, 20, "Moon soup", "After dark, a soft light goes with you.", "Both of them glow a bit, if you wait for night.",
                   "It's cold, and then it's warm, and then so are you. You're very slightly shiny."},
    [BLUSHING_CAKE] = {{L_COMB, L_CARROT}, 20, "Blushing cake", "You walk and run a bit faster.", "Something shy, and something to cheer it up.",
                       "You tell the cake it's lovely. It goes red. Your feet can't keep still."},
    [MARROW_BOAT] = {{L_TROUT, L_MARROW}, 22, "Marrow boat", "Your health comes back, a little at a time.", "Somebody who sings, with a fish for a crew.",
                     "It hums a sea song while you eat the sails. You feel looked after."},
    [LONG_NOODLES] = {{L_EEL, L_BEAN}, 24, "Long noodles", "Running costs less stamina.", "Something long and polite, and something sunny.",
                      "It's all one noodle. You find the other end about an hour later."},
    [HUSH_PIE] = {{L_HUSHFIN, L_CABBAGE}, 24, "Hush pie", "Dodging costs less stamina.", "A fish that hides, and a cabbage that likes the dark.",
                  "It doesn't make a crunch. You're on tiptoe, and you don't know why."},
    [RAINBOW_STEW] = {{L_BEAN, L_GOURD, L_CARROT}, 30, "Rainbow stew", "It does what all the others do.", "Yellow, green and orange, all out of one garden.",
                      "Every spoonful's a different color. So are you, for a moment. You feel TERRIFIC."}};
_Static_assert(DISHES == 10 && KNOWS_DISH << DISHES < MEAL, "The record holds ten dishes");
const char *const hungry[HUNGRY] = {"Marn", "Pip", "Talla", "Vico", "Ivi", "Dilly", "Tibb", "Cobb"};
const char *const sludges[SLUDGES] = {
    "It's gray. It's looking at you. You fish everything out again and say sorry to it.",
    "BLORP, it says. Nobody asked it. Everything comes out again, only a bit slimy.",
    "It's stuck to the spoon. The spoon's stuck to you. You get it all back in the end.",
    "It has made a small, rude noise. You take everything out and open a window.",
    "It bounces! That isn't what soup does. You pick your things out of it and put it down.",
    "It smells of socks and birthdays. You rinse everything off and don't talk about it.",
    "It's eaten the lid. It gives the rest back when you ask it nicely.",
    "It's the wrong kind of green. It knows. You get your things back, and it waves."};

const char *larderName(int k) {
    return k > L_EEL ? grown[k - L_EEL] : item(packed[k])->name;
}
int larderHas(const Save *p, int k) {
    return k > L_EEL ? cropsHeld(p, k - L_EEL) : stock(p, packed[k]);
}
bool homePot(const Save *p) {
    return p->area == BIG_ROOM && (p->flags & DEED);
}
int shelfHas(const Save *p, int k) {
    return homePot(p) && k >= L_BLOOM && k <= L_EEL ? inPantry(p, packed[k]) : 0;
}
bool panInHand(const Save *p) {
    return p->weapon == MAUL && ownsArm(p, NUMBER_NINE) && holds(p, MAUL);
}
// The kitchen (including Pocket Stove) comes via the shop. Only a hot
// pan opens the book directly from Supplies. No new inventory or flags.
bool panBook(const Game *g) {
    return g->stew.from == SUPPLIES;
}
bool knowsDish(const Save *p, int dish) {
    return p->pot >> dish & 1;
}
int dishesKnown(const Save *p) {
    return __builtin_popcount(p->pot >> 1 & ((1u << DISHES) - 1));
}
int mealToday(const Save *p) {
    return p->pot / MEAL & 15;
}
bool fedOn(const Save *p, int dish) {
    int had = mealToday(p);
    return had && (had == dish || had == RAINBOW_STEW);
}
int ordersSent(const Save *p) {
    return p->pot / ORDERS & 31;
}
const char *cookTitle(const Save *p) {
    int n = dishesKnown(p);
    return n >= DISHES ? "Head Cook of Everywhere" : n >= 8 ? "A very good cook" : n >= ENOUGH_DISHES ? "A proper cook" : n >= 3 ? "Chief stirrer" : n ? "Somebody with a spoon" : "Hungry";
}
bool validPot(const Save *p) {
    unsigned k = p->pot;
    if (k & ~(unsigned)SUPPER_BITS || mealToday(p) > DISHES || (mealToday(p) && !knowsDish(p, mealToday(p))))
        return false;
    return (!(k & ORDER_SENT) || ordersSent(p)) && (!ordersSent(p) || dishesKnown(p));
}
void potMorning(Save *p) {
    p->pot &= ~(15u * MEAL | ORDER_SENT);
}
// Could they find everything for it, as things stand? Nobody's sent to look for
// a moon cabbage before they've met anybody who grows one.
bool dishPossible(const Save *p, int dish) {
    for (int i = 0; i < IN_THE_POT; i++) {
        int k = dishes[dish].needs[i];
        if ((k > L_EEL && (!(p->club & IN_CLUB) || crops[k - L_EEL].rank > tradeRank(p, GROWING))) || (k == L_HUSHFIN && !p->marchCatch[0]) ||
            (k == L_EEL && !p->marchCatch[1]))
            return false;
    }
    return true;
}
// Somebody in the village would like something. It's somebody else tomorrow.
int orderToday(const Save *p, int *who) {
    int can[DISHES], n = 0;
    for (int d = 1; d <= DISHES; d++)
        if (dishPossible(p, d))
            can[n++] = d;
    if (who)
        *who = p->sunrises * 5 % HUNGRY;
    return can[p->sunrises * 7 % n];
}

// Put them in any way round. It's a pot.
static bool matches(const int in[], int count, const int needs[]) {
    int tally[LARDER + 1] = {0}, n = 0;
    for (int i = 0; i < IN_THE_POT; i++)
        if (needs[i])
            tally[needs[i]]++, n++;
    if (n != count)
        return false;
    for (int i = 0; i < count; i++)
        if (--tally[in[i]] < 0)
            return false;
    return true;
}
// The three that everybody's been making since the first morning
static const struct { int needs[IN_THE_POT], makes; } plain[] = {
    {{L_BLOOM, L_BLOOM}, SUN_TEA}, {{L_BLOOM, L_COMB}, NECTAR}, {{L_TROUT, L_COMB}, SUPPER}};
int stirIt(const int in[], int count, int *which) {
    for (int d = 1; d <= DISHES; d++)
        if (matches(in, count, dishes[d].needs)) {
            *which = d;
            return A_DISH;
        }
    for (int i = 0; i < COUNT(plain); i++)
        if (matches(in, count, plain[i].needs)) {
            *which = plain[i].makes;
            return AN_OLD_FRIEND;
        }
    int sum = 0;
    for (int i = 0; i < count; i++)
        sum += in[i] * in[i];
    *which = (sum + count) % SLUDGES;
    return SLUDGE;
}
static int remaining(const Save *p, const CookingPot *c, int k, bool shelf) {
    int n = shelf ? shelfHas(p, k) : larderHas(p, k);
    for (int i = 0; i < c->count; i++)
        if (c->in[i] == k && !!(c->pantry & (1u << i)) == shelf)
            n--;
    return n;
}
int leftToStir(const Game *g, int k, bool pantry) {
    return remaining(&g->p, &g->stew, k, pantry);
}
static void spoon(CookingPot *c, int k, bool shelf) {
    if (shelf)
        c->pantry |= 1u << c->count;
    c->in[c->count++] = k;
}
static bool useUp(Save *p, const CookingPot *c) {
    Save next = *p;
    for (int i = 0; i < c->count; i++) {
        int k = c->in[i];
        if (c->pantry & (1u << i)) {
            if (k < L_BLOOM || k > L_EEL || !spendFromShelf(&next, packed[k]))
                return false;
            continue;
        }
        if (!larderHas(&next, k) || (k <= L_EEL && !changeStock(&next, packed[k], -1)))
            return false;
        if (k > L_EEL)
            next.barrow -= 1u << 5 * (k - L_EEL - 1);
    }
    *p = next;
    return true;
}
// For the Muddy Show, where somebody else does the tasting
bool dishUp(Save *p, int dish) {
    CookingPot c = {0};
    for (int i = 0; i < IN_THE_POT; i++)
        if (dishes[dish].needs[i])
            c.in[c.count++] = dishes[dish].needs[i];
    return useUp(p, &c);
}
bool dishReady(const Save *p, int dish) {
    Save copy = *p;
    return dishUp(&copy, dish);
}
static void emptied(CookingPot *c) {
    c->count = c->came = c->which = c->stirred = 0;
    c->pantry = 0;
}
void openPot(Game *g) {
    CookingPot *c = &g->stew;
    *c = (CookingPot){.from = g->page, .row = g->row};
    if (panBook(g)) {
        c->page = 1;
        g->campKitchen = false;
    }
    g->page = STEWPOT;
    g->row = 0;
    if (panBook(g) && dishesKnown(&g->p))
        while (!knowsDish(&g->p, g->row + 1))
            g->row++;
    g->notice = 0;
    g->sound = UI;
}
static void done(Game *g, const char *words) {
    emptied(&g->stew);
    note(g, words);
    g->sound = CHIME;
    g->save = 1;
}
static void eat(Game *g) {
    Save *p = &g->p;
    int d = g->stew.which;
    if (!useUp(p, &g->stew)) {
        note(g, "Check your ingredients. B puts it back.");
        return;
    }
    p->pot = (p->pot & ~(15u * MEAL)) | (unsigned)d * MEAL;
    p->hp = 100;
    g->energy = g->mana = 100;
    done(g, "Yum! That'll last until sunrise.");
}
static void sendIt(Game *g) {
    Save *p = &g->p;
    int who, d = orderToday(p, &who), coins = dishes[d].coins;
    if (p->gold > MAX_COINS - coins) {
        note(g, "Make room in your purse first");
        return;
    }
    if (!useUp(p, &g->stew)) {
        note(g, "Check your ingredients. B puts it back.");
        return;
    }
    p->gold += coins;
    p->pot |= ORDER_SENT;
    if (ordersSent(p) < 31)
        p->pot += ORDERS;
    char line[64];
    snprintf(line, sizeof line, "%s licked the plate!   +%d coins", hungry[who], coins);
    done(g, line);
}
bool wantedNow(const Save *p, int dish) {
    return !(p->pot & ORDER_SENT) && orderToday(p, NULL) == dish;
}
static void stir(Game *g) {
    CookingPot *c = &g->stew;
    Save *p = &g->p;
    if (c->count < 2) {
        note(g, c->count ? "It's a bit lonely in there. Add another." : "Put something in first");
        return;
    }
    c->came = stirIt(c->in, c->count, &c->which);
    c->stirred = 0;
    g->notice = 0;
    g->sound = c->came == SLUDGE ? BLORP : BELL;
    if (c->came == SLUDGE && !(p->pot & MADE_SLUDGE)) {
        p->pot |= MADE_SLUDGE;
        g->save = 1;
    }
    if (c->came == A_DISH && !knowsDish(p, c->which)) {
        p->pot |= (unsigned)KNOWS_DISH << c->which;
        gainExperience(p, 10);
        train(g, CRAFT, 5);
        g->save = 1;
        note(g, dishesKnown(p) == DISHES ? "A new dish! That's all ten of them." : "A new dish! It's in your cookbook now.");
    }
}
static void served(Game *g, unsigned h) {
    CookingPot *c = &g->stew;
    if (c->came == SLUDGE) {
        emptied(c);
        return;
    }
    if (c->came == AN_OLD_FRIEND) {
        if (h & B)
            emptied(c);
        else if (h & A) {
            if (stock(&g->p, c->which) >= 99) {
                note(g, "Pack full. B puts it all back.");
                return;
            }
            if (!useUp(&g->p, c)) {
                note(g, "Check your ingredients. B puts it back.");
                return;
            }
            changeStock(&g->p, c->which, 1);
            train(g, CRAFT, 5);
            done(g, "Into your pack it goes");
        }
        return;
    }
    if (h & A)
        eat(g);
    else if ((h & X) && wantedNow(&g->p, c->which))
        sendIt(g);
    else if (h & B) // You've still got everything, and now you know how
        emptied(c);
}
// Turn to a dish you know and the things for it jump in by themselves.
static void fillFrom(Game *g, int dish, bool useShelf) {
    CookingPot *c = &g->stew;
    if (!knowsDish(&g->p, dish)) {
        note(g, "You'll have to find that one out");
        return;
    }
    // A failed look through the book must leave a half-prepared pot alone.
    CookingPot plan = *c;
    emptied(&plan);
    for (int i = 0; i < IN_THE_POT; i++) {
        int k = dishes[dish].needs[i];
        if (!k)
            continue;
        bool shelf = remaining(&g->p, &plan, k, false) <= 0;
        if (shelf && (!useShelf || remaining(&g->p, &plan, k, true) <= 0)) {
            char line[64];
            if (!useShelf && shelfHas(&g->p, k))
                snprintf(line, sizeof line, "Try L2 for %s from the pantry.", larderName(k));
            else
                snprintf(line, sizeof line, "You need another %s", larderName(k));
            note(g, line);
            return;
        }
        spoon(&plan, k, shelf);
    }
    *c = plan;
    if (panBook(g)) {
        // Stay on the recipe so cancel, a missed ingredient and the
        // next meal all keep their place. Only eat() spends anything.
        c->came = A_DISH;
        c->which = dish;
    } else {
        c->page = 0;
        g->row = 0;
    }
    g->notice = 0;
    g->sound = RUSTLE;
}
void stewInput(Game *g, unsigned h) {
    CookingPot *c = &g->stew;
    c->stirred++;
    if (h & (START | SELECT)) {
        g->page = PLAY;
        g->row = 0;
        g->notice = 0;
        return;
    }
    if (!h)
        return;
    bool pan = panBook(g);
    if (c->came) {
        if (!pan)
            served(g, h);
        else if (h & B) {
            emptied(c);
            g->notice = 0;
        } else if (h == A)
            eat(g);
        return;
    }
    if (!pan && (h & (L | R))) {
        c->page = !c->page;
        g->row = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (pan && (h & B)) {
        g->page = c->from;
        g->row = c->row;
        g->notice = 0;
        return;
    }
    if (h & (UP | DOWN)) {
        int rows = c->page ? DISHES : LARDER;
        g->row = (g->row + (h & UP ? rows - 1 : 1)) % rows;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (h & B) {
        if (c->page)
            c->page = g->row = 0;
        else {
            g->page = c->from;
            g->row = c->row;
        }
        g->notice = 0;
        return;
    }
    bool shelf = !(h & A) && (h & SPRINT) && homePot(&g->p);
    if (c->page) {
        if ((h & A) || shelf)
            fillFrom(g, g->row + 1, shelf);
        return;
    }
    if (h & Y) {
        stir(g);
        return;
    }
    if ((h & X) && c->count) {
        c->count--;
        c->pantry &= ~(1u << c->count);
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (!(h & A) && !shelf)
        return;
    int k = g->row + 1;
    if (c->count == IN_THE_POT)
        note(g, "It's full to the brim. Give it a stir.");
    else if (leftToStir(g, k, shelf) <= 0) {
        if (k > L_EEL)
            note(g, shelf ? "Use A for crops from the barrow." : "They grow at the Muddy Knees Club");
        else if (shelf)
            note(g, "None left in the pantry");
        else
            note(g, leftToStir(g, k, true) ? "L2 takes one from the pantry." :
                    larderHas(&g->p, k) ? "That's all you've got" : "You haven't got any");
    } else {
        spoon(c, k, shelf);
        g->notice = 0;
        g->sound = PLOP;
    }
}
