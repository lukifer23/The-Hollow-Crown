#pragma once
// IDs travel in save files. Display order lives in the arrays below.
enum ItemID {
    NO_ITEM = 0,
    SUN_TEA = 1,
    STARBLOOM = 2,
    TROUT = 3,
    COMB = 4,
    SKY_GLASS = 5,
    NECTAR = 6,
    SUPPER = 7,
    HUSHFIN_FISH = 8,
    STAIR_EEL = 9,
    BELL_SOUP = 10
};
typedef struct {
    int id;
    const char *name, *detail;
    int health, energy, mana;
} Item;
typedef struct {
    int item, count;
} Cost;
typedef struct {
    int item, coins, improve, make;
    Cost needs[2];
} Deal;
enum { SECOND_ONLY = -2, BY_HAND = -3, FROM_BROCK = -4 }; // No quest leads to these. A whole journey does, or a pair of scissors.
enum { BUY, SELL, KITCHEN, ANVIL, SOUP_BOAT, SHOP_COUNT };
typedef struct {
    const char *title, *verb;
    const Deal *deals;
    int count;
} Stall;
typedef struct {
    int site, item, bit;
} Forage;
extern const Item goods[];
extern const int ngoods;
// The harbour goods join the lists once somebody has landed a fish in the March.
enum { VALLEY_GOODS = 7, LIST_ROWS = 7, BASE_RECIPES = 3 };
int bagRows(const Save *p);
bool learnedSoup(const Save *p);
int stallRows(const Save *p, int shop);
bool showIngredients(const Save *p, const Deal *d);
int recipeSource(const Game *g, int id);
static inline int listTop(int row) {
    return row < LIST_ROWS ? 0 : row - LIST_ROWS + 1;
}
extern const Stall stalls[SHOP_COUNT];
extern const Deal rackTrade;
bool tradeAtRack(Save *p);
extern const Forage forage[];
extern const int nforage;
const Item *item(int id);
bool edible(int id);
int stock(const Save *p, int id);
bool changeStock(Save *p, int id, int amount);
int quickItem(const Save *p);
int weaponBonus(const Save *p, int id);
int spellCost(const Save *p);
int weaponDelay(const Save *p, int id);
bool improved(const Save *p, int id);
void consume(Game *g, int id);
void openShop(Game *g, int shop);
void trading(Game *g, Cmd c);
void supplies(Game *g, Cmd c);
const char *tradeProblem(const Save *p, int shop, int row);
const Forage *sourceAt(int site);
void collect(Game *g, const Forage *f);

// Outfit IDs are saved. The list is ordered for browsing in the journal.
enum {
    WAYFARER = 0,
    FEATHER_MAIL = 12,
    POST_RIDER = 32,
    GLASSBINDER = 47,
    STORMWEAVE = 65,
    PATCHWORK = 79,
    SUN_HERON = 95,
    MOSSCLOAK = 107,
    WARDEN_SASH = 119,
    FERRY_COAT = 131,
    SMITH_APRON = 143,
    NIGHTCOAT = 155,
    BEACH_COAT = 167,
    LAMP_CAPE = 179,
    DAWN_COAT = 180,
    STORY_COAT = 181,
    STAR_CAPE = 182,
    BERRY_COAT = 183, // Made by hand. See snowfair.h
    BEE_COAT = 184,
    MOTH_COAT = 185,
    WARDEN_PLATE = 186 // From the big chest at Owlhold. See longwatch.h
};
typedef struct {
    int id, quest;
    const char *name, *benefit, *source;
} Outfit;
extern const Outfit outfits[];
extern const int noutfits;
int outfitRow(int id);
bool canWear(const Save *p, int id);
void wardrobe(Game *g, Cmd c);
void earnedOutfit(Game *g, int id);
