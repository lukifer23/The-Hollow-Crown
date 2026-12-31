#include "game.h"
#include "earnings.h"
#include "conversations.h"

const Item goods[] = {
    {SUN_TEA, "Sun tea", "Restores health. Crafting skill makes each cup stronger.", 50, 0, 0},
    {NECTAR, "Honey cordial", "Fills mana and restores 30 stamina. Handy for a long fight.", 0, 30,
     100},
    {SUPPER, "Trout supper", "Restores 65 health and fills your stamina.", 65, 100, 0},
    {STARBLOOM, "Starbloom", "A cool blue flower. Use it in the inn kitchen or plant it at home.",
     0, 0, 0},
    {TROUT, "River trout",
     "Silver scales catch the sunlight. Cook one at the inn or sell it to Vico.", 0, 0, 0},
    {COMB, "Honeycomb", "Look for wild hives near the orchards. Needed for cordial and supper.", 0,
     0, 0},
    {SKY_GLASS, "Sky glass",
     "Blue glass from the hills. Take two and a honeycomb to Talla for a maul.", 0, 0, 0},
    {BELL_SOUP, "Bell soup", "Hold on to the bowl. Fills health and stamina, and half your mana.",
     100, 100, 50},
    {HUSHFIN_FISH, "Hushfin", "A small gray fish that hides from the bell. Pollard puts one in "
     "every pot.", 0, 0, 0},
    {STAIR_EEL, "Stair eel", "Long, polite and slippery. Pollard cooks them. Vico says he'd "
     "rather not hold it.", 0, 0, 0}};
const int ngoods = COUNT(goods);
int bagRows(const Save *p) {
    return p->marchCatch[0] || p->marchCatch[1] ? ngoods : VALLEY_GOODS;
}
bool learnedSoup(const Save *p) {
    return (p->march & MET_POLLARD) && p->marchCatch[0] && p->marchCatch[1];
}
int stallRows(const Save *p, int shop) {
    int n = stalls[shop].count;
    if (shop == KITCHEN)
        return BASE_RECIPES + wornDepth(p, CRAFT);
    // The last row depends on Jemima's delivery. Tippet has a separate supply.
    if (shop == BUY && (!(p->wheel & GOODS_IN) || p->area != FIELD || canTradeOutside(p)))
        return n - 1;
    return shop == SELL && bagRows(p) == VALLEY_GOODS ? n - 2 : n;
}
const Item *item(int id) {
    for (int i = 0; i < ngoods; i++)
        if (goods[i].id == id)
            return goods + i;
    return NULL;
}
bool edible(int id) {
    const Item *it = item(id);
    return it && (it->health || it->energy || it->mana);
}
// This is the only conversion between item identifiers and persistent counters.
#define INVENTORY(F)                                                                               \
    F(SUN_TEA, tea)                                                                                \
    F(STARBLOOM, herbs)                                                                            \
    F(TROUT, fish) F(COMB, honey) F(SKY_GLASS, glass) F(NECTAR, cordial) F(SUPPER, supper)         \
    F(HUSHFIN_FISH, hushfins) F(STAIR_EEL, eels) F(BELL_SOUP, soup)
int stock(const Save *p, int id) {
    switch (id) {
#define GET(tag, n)                                                                                \
    case tag:                                                                                      \
        return p->n;
        INVENTORY(GET)
#undef GET
    default:
        return 0;
    }
}
bool changeStock(Save *p, int id, int amount) {
    int before = stock(p, id);
    if (amount < -before || amount > 99 - before)
        return false;
    switch (id) {
#define SET(tag, n)                                                                                \
    case tag:                                                                                      \
        p->n = before + amount;                                                                    \
        return true;
        INVENTORY(SET)
#undef SET
    default:
        return false;
    }
}

const char *packFind(Save *p, int coins, int item, int count, const char *full) {
    // Check the purse first. changeStock performs its own capacity check
    // before touching the pack, so no speculative copy of Save is needed.
    if (!fitsPurse(p, coins))
        return "Make room in your purse first. Everything will wait here.";
    if (!changeStock(p, item, count))
        return full;
    p->gold += coins;
    return NULL;
}

const char *takeHoard(Game *g, unsigned *facts, unsigned bit, int coins, int item, int count,
                      const char *line, const char *empty) {
    if (*facts & bit)
        return empty;
    const char *wait = packFind(&g->p, coins, item, count,
                                "There's something good in here, but your bag is full. It'll keep.");
    if (wait)
        return wait;
    *facts |= bit;
    g->save = 1;
    g->sound = CHIME;
    return line;
}

const Forage forage[] = {{HIVE1, COMB, 1},          {HIVE2, COMB, 2},
                         {GLASS1, SKY_GLASS, 4},    {GLASS2, SKY_GLASS, 8},
                         {HONEY_ORCHARD, COMB, 16}, {GLASS_BANK, SKY_GLASS, 32},
                         {DRY_FORD, SKY_GLASS, 64}};
const int nforage = COUNT(forage);
const Forage *sourceAt(int site) {
    for (int i = 0; i < nforage; i++)
        if (forage[i].site == site)
            return forage + i;
    return NULL;
}
void collect(Game *g, const Forage *f) {
    if (g->p.harvest & f->bit)
        return;
    if (!changeStock(&g->p, f->item, 1)) {
        note(g, "No room in your pack");
        return;
    }
    g->p.harvest |= f->bit;
    char message[70];
    snprintf(message, sizeof message, "%s   +1", item(f->item)->name);
    note(g, message);
    g->sound = CHIME;
    g->save = 1;
}

int quickItem(const Save *p) {
    return p->quick ? p->quick : SUN_TEA;
}
void consume(Game *g, int id) {
    Save *p = &g->p;
    const Item *it = item(id);
    if (!it || !edible(id))
        return;
    if (!stock(p, id)) {
        if (inPantry(p, id)) {
            char hint[70];
            const char *where = recipeSource(g, id) == CLASS_PANTRY ? "at school" : "in your pantry";
            snprintf(hint, sizeof hint, "%s %s   x %d", it->name, where, inPantry(p, id));
            note(g, hint);
        } else
            note(g, id == BELL_SOUP ? "Bell soup? See Pollard in the Drowned March." :
                                      "None packed. Try the inn kitchen.");
        return;
    }
    int health = id == SUN_TEA ? teaHealing(p) : it->health;
    int h = clamp(p->hp + health, 0, 100);
    float mana = clamp(g->mana + it->mana, 0, 100);
    float energy = clamp(g->energy + it->energy, 0, 100);
    bool quilt = id == SUN_TEA && p->outfit == PATCHWORK;
    if (quilt)
        mana = energy = 100;
    if (h == p->hp && mana - g->mana < 1 && energy - g->energy < 1) {
        note(g, "Already full");
        return;
    }
    if (!changeStock(p, id, -1))
        return;
    char message[90], healing[24] = "";
    if (h > p->hp)
        snprintf(healing, sizeof healing, "  +%d health", h - p->hp);
    const char *rest = energy <= g->energy ? "" : energy >= 100 ? "  Stamina full" : "  +30 stamina";
    const char *spell = mana <= g->mana ? "" : mana >= 100 ? "  Mana full" : "  +50 mana";
    snprintf(message, sizeof message, "%s%s%s%s", it->name, healing, rest, spell);
    note(g, message);
    p->hp = h;
    g->energy = energy;
    g->mana = mana;
    g->sound = CHIME;
}

bool improved(const Save *p, int id) {
    if (id == SWORD)
        return (p->flags & FORGED) != 0;
    return (p->upgrades & (id == BOW ? 1 : id == STAFF ? 2 : 0)) != 0;
}
int weaponBonus(const Save *p, int id) {
    if (!improved(p, id))
        return 0;
    return id == SWORD ? 9 : id == BOW ? 6 : 4;
}
int spellCost(const Save *p) {
    return (improved(p, STAFF) ? 15 : 20) - (p->outfit == GLASSBINDER ? 4 : 0);
}
static int plainDelay(const Save *p, int id) {
    if (holds(p, id) && (id == SWORD || id == MAUL)) // Bodkin's in a hurry. So is Number Nine, for a pan.
        return id == SWORD ? 18 : 37;
    return id == MAUL ? 40 : id == SWORD ? yardDelay(swordGrip(p)) : id == BOW && improved(p, id) ? 30 : 37;
}

int weaponDelay(const Save *p, int id) {
    return plainDelay(p,id) + (ovenRing(p,id) ? 7 : 0) + (id == SWORD && longReady(p) ? 6 : 0);
}

// A positive price is paid to the traveler. A zero is a recipe.
static const Deal buying[] = {{.item = SUN_TEA, .coins = -9},
                              {.item = STARBLOOM, .coins = -3},
                              {.item = COMB, .coins = -5},
                              {.item = SKY_GLASS, .coins = -11},
                              {.item = NECTAR, .coins = -12}};
static const Deal selling[] = {{.item = TROUT, .coins = 4},  {.item = SUPPER, .coins = 8},
                               {.item = COMB, .coins = 2},   {.item = SKY_GLASS, .coins = 6},
                               {.item = NECTAR, .coins = 5}, {.item = SUN_TEA, .coins = 4},
                               {.item = HUSHFIN_FISH, .coins = 5}, {.item = STAIR_EEL, .coins = 6}};
static const Deal cooking[] = {{.item = SUN_TEA, .needs = {{STARBLOOM, 2}}},
                               {.item = NECTAR, .needs = {{STARBLOOM, 1}, {COMB, 1}}},
                               {.item = SUPPER, .needs = {{TROUT, 1}, {COMB, 1}}},
                               // Pocket Stove. Pan-fry a pair or boil down flower nectar.
                               {.item = SUPPER, .needs = {{TROUT, 2}}},
                               {.item = NECTAR, .needs = {{STARBLOOM, 3}}},
                               {.item = BELL_SOUP, .needs = {{HUSHFIN_FISH, 1}, {STAIR_EEL, 1}}}};
_Static_assert(COUNT(cooking) == BASE_RECIPES + MARK_STEPS, "One stove recipe per step");
static const Deal forge[] = {{.coins = -15, .improve = SWORD},
                             {.coins = -12, .improve = BOW, .needs = {{SKY_GLASS, 1}}},
                             {.coins = -17, .improve = STAFF, .needs = {{SKY_GLASS, 1}}},
                             {.make = MAUL, .needs = {{SKY_GLASS, 2}, {COMB, 1}}}};
const Stall stalls[] = {[BUY] = {"Vico's market", "Buy", buying, COUNT(buying)},
                        [SELL] = {"Vico's market", "Sell", selling, COUNT(selling)},
                        [KITCHEN] = {"Copper Kettle", "Cook", cooking, COUNT(cooking)},
                        [ANVIL] = {"Talla's forge", "Upgrade", forge, COUNT(forge)},
                        [SOUP_BOAT] = {"Pollard's pot", "Cook", &cooking[COUNT(cooking) - 1], 1}};

// Work on a copy. A failed exchange has no effect on money, skills or stock.
static const char *exchangeOffer(Save *next, const Deal *d, bool sellingToShop) {
    if (d->make) {
        if (!next->weapon || !(next->flags & ARMED))
            return "Ask Talla for equipment";
        if (next->maul)
            return "Bell maul already in your pack";
        next->maul = 1;
        next->weapon = d->make;
    }
    if (d->improve) {
        if (!next->weapon || !weapon(d->improve))
            return "Ask Talla for equipment";
        if (improved(next, d->improve))
            return "Already upgraded";
        if (d->improve == SWORD)
            next->flags |= FORGED;
        else
            next->upgrades |= d->improve == BOW ? 1 : 2;
    }
    if (next->gold < -d->coins)
        return "Need more coins";
    if (next->gold > MAX_COINS - d->coins)
        return "Purse full";
    next->gold += d->coins;
    for (int i = 0; i < COUNT(d->needs); i++) {
        Cost cost = d->needs[i];
        if (cost.count && !changeStock(next, cost.item, -cost.count))
            return "Missing ingredients";
    }
    if (d->item && !changeStock(next, d->item, sellingToShop ? -1 : 1))
        return sellingToShop ? "None in your pack" : "Pack full";
    return NULL;
}

// One offer per load. Even bought from Vico, the two combs cost
// more than he pays for the bottle. No money or quest flag changes.
const Deal rackTrade = {.item = NECTAR, .needs = {{COMB, 2}}};
bool tradeAtRack(Save *p) {
    Save next = *p;
    if (!(p->wheel & GOODS_IN) || exchangeOffer(&next, &rackTrade, false))
        return false;
    *p = next;
    return true;
}

static const char *exchange(Save *next, int shop, int row) {
    if ((unsigned)shop >= SHOP_COUNT || (unsigned)row >= (unsigned)stallRows(next, shop))
        return "Unknown offer";
    return exchangeOffer(next, stalls[shop].deals + row, shop == SELL);
}

const char *buyCargo(Save *p, int row) {
    if ((unsigned)row >= RUNS || row >= p->partnership || !(p->amber & AMBER_RETURN))
        return "That route isn't open";
    Save next = *p;
    Deal sale = runs[row].offer;
    sale.coins = -unitCost(p, row);
    const char *why = exchangeOffer(&next, &sale, false);
    if (!why)
        *p = next;
    return why;
}

const char *tradeProblem(const Save *p, int shop, int row) {
    Save copy = *p;
    return exchange(&copy, shop, row);
}
bool showIngredients(const Save *p, const Deal *d) {
    return d->needs[0].count && !improved(p, d->improve) && !(d->make && p->maul);
}

// The counter cannot spend pantry goods. Offer to fetch a stored item
// before marking an unpicked supply, or Vico if our valley is picked clean.
int recipeSource(const Game *g, int id) {
    const Save *p = &g->p;
    if (inPantry(p, id)) {
        if ((p->lark & EIGHTH_LIGHT) && (!(p->flags & DEED) || p->area == SCHOOLROOM) &&
            siteStands(g, CLASS_PANTRY))
            return CLASS_PANTRY;
        if ((p->flags & DEED) && siteStands(g, STORE))
            return STORE;
    }
    if (id == TROUT || id == HUSHFIN_FISH || id == STAIR_EEL) {
        int water = id == TROUT ? FISH : id == HUSHFIN_FISH ? QUAY_LINE : STEP_LINE;
        return siteStands(g, water) ? water : -1;
    }
    if (id == STARBLOOM) {
        for (int i = HERB1; i <= HERB4; i++)
            if (siteStands(g, i))
                return i;
    } else if (id == COMB || id == SKY_GLASS) {
        for (int i = 0; i < nforage; i++)
            if (forage[i].item == id && sites[forage[i].site].area == FIELD && siteStands(g, forage[i].site))
                return forage[i].site;
    } else
        return -1;
    return siteStands(g, TRADER) ? TRADER : -1;
}
static void readRecipe(Game *g, unsigned h) {
    const Stall *s = stalls + g->shop;
    if ((h & (B | X | START | SELECT)) || (unsigned)g->row >= (unsigned)stallRows(&g->p, g->shop)) {
        g->shopNeeds = 0;
        g->notice = 0;
        return;
    }
    const Deal *d = s->deals + g->row;
    if (h & (UP | DOWN)) {
        if (d->needs[1].count) {
            g->shopNeeds = 3 - g->shopNeeds;
            g->sound = UI;
        }
        return;
    }
    if (!(h & A))
        return;
    Cost c = d->needs[g->shopNeeds - 1];
    int target = recipeSource(g, c.item);
    if (target < 0 || stock(&g->p, c.item) >= c.count)
        return;
    followSpot(g, target);
    g->page = PLAY;
    g->shopNeeds = 0;
    g->row = 0;
    g->campKitchen = false;
    g->sound = CHIME;
    note(g, target == STORE ? "Pick it up from the pantry." :
            target == CLASS_PANTRY ? "Use the parcel cupboard at Willowwood School." :
            target == TRADER ? "Find Vico at the market." : "Follow the needle for supplies.");
}
void openShop(Game *g, int shop) {
    g->shopNeeds = 0;
    g->page = SHOP;
    g->campKitchen = false;
    g->shop = shop;
    g->notice = 0;
    g->row = 0;
}
void trading(Game *g, Cmd c) {
    int h = c.hit;
    if (g->shopNeeds) {
        readRecipe(g, h);
        return;
    }
    if ((h & X) && !(h & (B | START | SELECT)) && (unsigned)g->shop < SHOP_COUNT &&
        g->shop != BUY && g->shop != SELL && (unsigned)g->row < (unsigned)stallRows(&g->p, g->shop)) {
        const Deal *d = stalls[g->shop].deals + g->row;
        if (showIngredients(&g->p, d)) {
            // A combined press must never buy or pin anything.
            g->shopNeeds = d->needs[1].count && stock(&g->p, d->needs[0].item) >= d->needs[0].count ? 2 : 1;
            g->notice = 0;
            g->sound = RUSTLE;
        }
        return;
    }
    if (h & B) {
        g->page = g->campKitchen ? SUPPLIES : PLAY;
        g->row = g->campKitchen ? g->oldRow : 0;
        g->campKitchen = false;
        g->notice = 0;
        return;
    }
    if (g->shop == ANVIL && (h & Y) && (g->p.flags & ARMED)) {
        visitBench(g, BENCH_CARD);
        return;
    }
    if (g->shop == ANVIL && (h & R) && canDiscuss(&g->p, SMITH)) {
        askAround(g, SMITH);
        return;
    }
    if ((h & (LEFT | RIGHT | L | R)) && (g->shop == BUY || g->shop == SELL)) {
        openShop(g, g->shop == BUY ? SELL : BUY);
        return;
    }
    if ((h & Y) && (g->shop == BUY || g->shop == SELL)) {
        openFinery(g, true);
        return;
    }
    if ((h & Y) && g->shop == KITCHEN) {
        openPot(g);
        return;
    }
    const Stall *station = stalls + g->shop;
    int d = !!(h & DOWN) - !!(h & UP);
    int rows = stallRows(&g->p, g->shop);
    if ((unsigned)g->row >= (unsigned)rows) {
        g->row = 0; // A vanished listing must never buy the first thing instead.
        return;
    }
    g->row = (g->row + rows + d) % rows;
    if (d)
        g->notice = 0;
    if (!(h & A))
        return;
    Save next = g->p;
    const char *issue = exchange(&next, g->shop, g->row);
    if (issue) {
        note(g, issue);
        return;
    }
    g->p = next;
    const Deal *deal = station->deals + g->row;
    if (g->shop == KITCHEN || g->shop == ANVIL || g->shop == SOUP_BOAT)
        train(g, CRAFT, 5);
    const char *verb[] = {"Bought", "Sold", "Prepared", "Upgraded", "Prepared"};
    char message[92];
    if (deal->make)
        snprintf(message, sizeof message, "%s ready! Tap X or hold for a slam.",
                 weapon(deal->make)->name);
    else
        snprintf(message, sizeof message, "%s   %s", verb[g->shop],
                 deal->improve ? weapon(deal->improve)->name : item(deal->item)->name);
    g->sound = deal->make ? BELL : deal->improve ? STEEL : CHIME;
    note(g, message);
    g->save = 1;
}

void supplies(Game *g, Cmd c) {
    int h = c.hit;
    bool stove = bears(&g->p, POCKET_STOVE);
    if ((h & Y) && !(h & (SELECT | B)) && (stove || panInHand(&g->p))) {
        if (!outside(g->p.area) || g->p.riding || g->y || g->dodge)
            note(g, "Stand outdoors on foot to cook");
        else if (g->attack || g->fight.conflict)
            note(g, "Wait until the fighting stops");
        else if (!stove) {
            // The stove can still experiment and take orders. The pan can
            // only make a meal you've already learned, for yourself.
            openPot(g);
        } else {
            g->oldRow = g->row;
            openShop(g, KITCHEN);
            g->campKitchen = true;
        }
        return;
    }
    if (h & (B | Y | SELECT)) {
        g->page = h & SELECT ? PLAY : BOOK;
        g->row = 0;
        g->notice = 0;
        return;
    }
    int d = !!(h & DOWN) - !!(h & UP);
    int rows = bagRows(&g->p);
    g->row = (g->row + rows + d) % rows;
    if (d)
        g->notice = 0;
    int id = goods[g->row].id;
    if (!edible(id))
        return;
    if (h & X) {
        g->p.quick = id;
        note(g, "Ready on Down");
        g->sound = CHIME;
    } else if (h & A)
        consume(g, id);
}
