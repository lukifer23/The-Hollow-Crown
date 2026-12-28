#include "earnings.h"
#include "conversations.h"
#include <stdio.h>
#include <stdlib.h>

const Crop crops[CROPS + 1] = {
    {0},
    [SUNBEAN] = {"Sunbean", "sunbeans", 1, 1, 2, 0, "Sunbeans don't like being in the middle of things.",
                 "Plant them at either end of the row.", "They're still warm. One of them winked."},
    [GOURD] = {"Giggling gourd", "gourds", 2, 1, 3, 0, "Who'd laugh at a joke all on their own?",
               "Give them somebody in the next bed.", "It laughed so hard that it fell off the stalk."},
    [MOON_CABBAGE] = {"Moon cabbage", "moon cabbages", 2, 2, 4, 1, "They've got no use for the sun. Or for early nights.",
                      "Water them after dark.", "Cold, round and silver. It's a very good cabbage."},
    [SHY_CARROT] = {"Shy carrot", "shy carrots", 3, 2, 4, 2, "They only grow when nobody's making a fuss.",
                    "Don't water them at all. Just leave them be.", "It went red when you pulled it. Redder, anyway."},
    [MARROW] = {"Singing marrow", "marrows", 3, 3, 5, 3, "You can't sing a duet by yourself.",
                "Plant two marrows at once.", "It held the last note for ages."},
    [CLOUD_MELON] = {"Cloud melon", "cloud melons", 2, 2, 5, 0, "It's mostly sky. It likes to feel at home.",
                     "Water them while it's raining.", "It's tied to your wrist with string. It keeps tugging."},
    [GRUMPY_SPROUT] = {"Grumpy sprout", "grumpy sprouts", 1, 2, 4, 0, "It isn't a morning person. Try it anyway.",
                       "Water them between five and nine in the morning.", "It says it doesn't want to be picked. It's holding your thumb."}};
const Curio curios[CURIOS] = {
    {"A stone biscuit", "Somebody dropped it in the mud a very long time ago. It's got a bite out of it."},
    {"A snail's front door", "It's got a knocker. It's a very small knocker."},
    {"A king's lost button", "Real gold. Somebody important had a draft, once."},
    {"A bean from before beans", "Nobody's going to plant it. Burdock looks at it a lot, though."},
    {"A windmill's milk tooth", "It fell off the big wheel. A new one grew. That's what the miller says."},
    {"A lump of old thunder", "It still grumbles if you put it down too hard."},
    {"A drop that never fell", "Blue glass from the falls, shaped like water that changed its mind."},
    {"A frog, probably", "It's a stone. It's got a face, though, and it looks patient."},
    {"A dragon's marble", "Too heavy to roll, and too shiny to stop rolling. Rime says finders keepers."},
    {"A snowflake that stayed", "Six points, and hard as glass. It never got the message about spring."},
    {"A root with a ring on", "The tree said yes. Nobody knows who asked."},
    {"A beetle's best armor", "Green and gold. He's got bigger since, and doesn't need it."}};
const Spoor spoorBook[SPOORS] = {
    {"Meadow hare", "Soft tuft", "A dip in the grass, still warm. She's left you a tuft of fluff. She's watching from over there, too. Wave!", MEADOW_HARE, 3, 0},
    {"Barley goose", "Long feather", "One gray feather, stuck straight up in the mud like a flag. You think she did that on purpose.", BARLEY_GOOSE, 4, 0},
    {"Reed fawn", "Shed antler", "A little antler, all by itself. It fell off this morning. They grow new ones. It's the best thing about being a fawn.", WIND_FAWN, 5, 1},
    {"Flint ibex", "Curl of horn", "A curl of horn the size of a biscuit. High up on the ledge, somebody with a beard is pretending not to know you.", FLINT_IBEX, 6, 2},
    {"The Enormous Something", "Enormous bootlace",
     "The feet go round a tree and stop. It's BURDOCK, in the biggest boots in the world. 'I just wanted a turn at being the animal,' they say.", -1, 8, 3}};
static const struct { const char *name, *does; } makes[MAKES] = {
    [COMPOST] = {"Good compost", "Water a bed once and it stays wet until you pick it."},
    [LONG_HAMMER] = {"A longer hammer", "One more knock on every rock."},
    [SOFT_BOOTS] = {"Soft boots", "One wrong turn on a trail doesn't count."}};
static const char *const tradeNames[TRADES] = {"Gardening", "Prospecting", "Tracking"};

const char *tradeName(int k) {
    return tradeNames[k];
}
const char *makeName(int k) {
    return makes[k].name;
}
const char *makeWords(int k) {
    return makes[k].does;
}
int marksIn(const Save *p, int trade) {
    return p->club >> (CLUB_MARKS + 7 * trade) & 127;
}
int tradeRank(const Save *p, int trade) {
    int level = 0, n = marksIn(p, trade);
    while (nextRank(level) && n >= nextRank(level))
        level++;
    return level;
}
bool madeIt(const Save *p, int make) {
    return p->club >> (CLUB_MADE + make) & 1;
}
// The wheelbarrow's word is full, so the two from the show ride with the ribbons
int cropsHeld(const Save *p, int crop) {
    return crop > BARROW_CROPS ? p->show >> (MELONS + 5 * (crop - CLOUD_MELON)) & 31 : p->barrow >> 5 * (crop - 1) & 31;
}
bool knowsLike(const Save *p, int crop) {
    return crop > BARROW_CROPS ? p->showbook >> (SHOW_SECRETS + crop - CLOUD_MELON) & 1 : p->finds >> (KNOWS_LIKE + crop - 1) & 1;
}
static void learnLike(Save *p, int crop) {
    if (crop > BARROW_CROPS)
        p->showbook |= 1u << (SHOW_SECRETS + crop - CLOUD_MELON);
    else
        p->finds |= 1u << (KNOWS_LIKE + crop - 1);
}
int giftsHeld(const Save *p, int trail) {
    return p->spoor >> 5 * trail & 31;
}
static void addCrop(Save *p, int crop, int n) {
    int have = cropsHeld(p, crop);
    n = have + n > MOST ? MOST - have : n;
    if (crop > BARROW_CROPS)
        p->show += (unsigned)n << (MELONS + 5 * (crop - CLOUD_MELON));
    else
        p->barrow += (unsigned)n << 5 * (crop - 1);
}
bool useCrop(Save *p, int crop) {
    if (!cropsHeld(p, crop))
        return false;
    addCrop(p, crop, -1);
    return true;
}
static void addGift(Save *p, int trail) {
    if (giftsHeld(p, trail) < MOST)
        p->spoor += 1u << 5 * trail;
}
int barrowWorth(const Save *p) {
    int coins = 0;
    for (int k = 1; k <= CROPS; k++)
        coins += cropsHeld(p, k) * crops[k].price;
    for (int k = 0; k < SPOORS; k++)
        coins += giftsHeld(p, k) * spoorBook[k].price;
    return coins;
}
int knocksFor(const Save *p) {
    return 5 + tradeRank(p, KNOCKING) / 2 + madeIt(p, LONG_HAMMER);
}
bool fullMember(const Save *p) {
    return tradeRank(p, GROWING) && tradeRank(p, KNOCKING) && tradeRank(p, FOLLOWING);
}
static bool knowsAll(const Save *p) {
    unsigned all = (1u << KNOCKED) - 1;
    return (p->finds & all) == all;
}
// Two curios in each rock. The second takes a bit of practice.
int nextCurio(const Save *p, int vein) {
    for (int k = 2 * vein; k < 2 * vein + 2; k++)
        if (!(p->finds >> k & 1))
            return k % 2 && tradeRank(p, KNOCKING) < 2 ? -1 : k;
    return -1;
}
bool validClub(const Save *p) {
    if (p->club & ~(unsigned)CLUB_BITS || p->patch & ~(unsigned)PATCH_BITS || p->finds & ~(unsigned)FINDS_BITS ||
        p->barrow & ~(unsigned)BARROW_BITS || p->spoor & ~(unsigned)SPOOR_BITS)
        return false;
    if (!(p->club & IN_CLUB))
        return !(p->club | p->patch | p->finds | p->barrow | p->spoor);
    for (int k = 0; k < TRADES; k++)
        if (marksIn(p, k) > FULL_MARKS)
            return false;
    for (int i = 0; i < PLOTS; i++) {
        int bed = bedAt(p->patch, i), crop = bedCrop(bed);
        if (crop > CROPS || (!crop && bed) || (crop && (!cropOpen(p, crop) || bedNights(bed) > crops[crop].nights)))
            return false;
    }
    return !(p->club & PRESIDENT) || knowsAll(p);
}
bool bedReady(const Save *p, int i) {
    int bed = bedAt(p->patch, i), crop = bedCrop(bed);
    return crop && bedNights(bed) >= crops[crop].nights;
}
static void setBed(Save *p, int i, int bed) {
    p->patch = (p->patch & ~(127u << BED_BITS * i)) | (unsigned)bed << BED_BITS * i;
}
// What each of them likes, besides mud
static bool pleased(const Save *p, int i) {
    int crop = bedCrop(bedAt(p->patch, i));
    if (crop == SUNBEAN)
        return !i || i == PLOTS - 1;
    if (crop == GOURD)
        return (i && bedCrop(bedAt(p->patch, i - 1))) || (i < PLOTS - 1 && bedCrop(bedAt(p->patch, i + 1)));
    if (crop == MARROW)
        for (int k = 0; k < PLOTS; k++)
            if (k != i && bedCrop(bedAt(p->patch, k)) == MARROW)
                return true;
    return false;
}
// A wet bed grows a night. Shy carrots only grow if you've left them alone.
void clubMorning(Save *p) {
    if (!(p->club & IN_CLUB))
        return;
    unsigned before = p->patch;
    for (int i = 0; i < PLOTS; i++) {
        int bed = bedAt(before, i), crop = bedCrop(bed);
        if (!crop)
            continue;
        bool wet = bed & WET, shy = crop == SHY_CARROT;
        if (livesWithYou(p) && !shy) // Somebody goes round with a can
            wet = true;
        if (!bedReady(p, i) && wet != shy)
            bed += 8;
        setBed(p, i, bed);
        if (inSeason(p, crop) && !bedReady(p, i) && wet != shy)
            bed += 8; // Once more, because it likes it out here
        if (pleased(p, i))
            bed |= HAPPY;
        if (!madeIt(p, COMPOST) || shy)
            bed &= ~WET;
        setBed(p, i, bed);
    }
    p->finds &= (1u << KNOCKED) - 1;
    p->barrow &= (1u << WALKED) - 1;
}

static void earn(Game *g, int trade, int n) {
    Save *p = &g->p;
    int have = marksIn(p, trade), before = tradeRank(p, trade);
    n = have + n > FULL_MARKS ? FULL_MARKS - have : n;
    p->club += (unsigned)n << (CLUB_MARKS + 7 * trade);
    g->save = 1;
    if (tradeRank(p, trade) == before)
        return;
    char line[60];
    snprintf(line, sizeof line, "%s   Rank %d", tradeNames[trade], tradeRank(p, trade));
    note(g, line);
    g->sound = CHIME;
}
static void pay(Game *g, int coins) {
    giveCoins(g, coins);
}
static void tell(Game *g, const char *line) {
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->notice = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
static void openClub(Game *g, int mode, int row) {
    g->page = MUDDY_KNEES;
    g->club.mode = mode;
    g->club.row = row;
    g->notice = 0;
    g->sound = RUSTLE;
}
void openClubBook(Game *g, int page) {
    openClub(g, CLUB_BOOK, page);
}
bool cropOpen(const Save *p, int crop) {
    return tradeRank(p, GROWING) >= crops[crop].rank && seedsWon(p, crop);
}
bool clubBlocks(const Save *p, int area, float x, float z, float r) {
    (void)p;
    for (int i = 0; i < ROCKS_HERE; i++)
        if (sites[SEAM_ROCK + i].area == area && dist(x - sites[SEAM_ROCK + i].x, z - sites[SEAM_ROCK + i].z) < r + .74f)
            return true;
    if (area != FIELD)
        return false;
    if (dist(x - sites[BURDOCK].x, z - sites[BURDOCK].z) < r + .33f)
        return true;
    return fabsf(x - (sites[BURDOCK].x + 1.9f)) < .95f + r && fabsf(z - (sites[BURDOCK].z - .2f)) < .5f + r;
}
bool clubOpen(const Save *p, int site) {
    if (site >= PLOT && site < PLOT + PLOTS)
        return p->club & IN_CLUB;
    if (site >= SEAM_ROCK && site < SEAM_ROCK + ROCKS_HERE)
        return p->club & IN_CLUB && !(p->finds >> (KNOCKED + site - SEAM_ROCK) & 1);
    if (site >= SPOOR && site < SPOOR + SPOORS)
        return p->club & IN_CLUB && !(p->barrow >> (WALKED + site - SPOOR) & 1) && tradeRank(p, FOLLOWING) >= spoorBook[site - SPOOR].rank;
    return true;
}

// Rocks. The same rock has the same hollow all day, so leaving and coming
// back is no use. The hollow is somewhere else tomorrow.
int hollowAt(const Save *p, int vein) {
    unsigned s = (unsigned)(p->sunrises + 1) * 2654435761u + (unsigned)(vein + 3) * 668265263u;
    s = (s ^ s >> 15) * 2246822519u;
    return (int)((s ^ s >> 13) % (ROCK_WIDE * ROCK_HIGH));
}
static void openRock(Game *g, int vein) {
    openClub(g, CLUB_ROCK, 0);
    g->club.vein = vein;
    g->club.col = ROCK_WIDE / 2;
    g->club.line = ROCK_HIGH / 2;
    g->club.knocks = knocksFor(&g->p);
    g->club.found = false;
    memset(g->club.heard, 0, sizeof g->club.heard);
}
static void knock(Game *g) {
    Club *c = &g->club;
    Save *p = &g->p;
    int at = c->line * ROCK_WIDE + c->col, spot = hollowAt(p, c->vein);
    if (c->heard[at])
        return;
    int far = abs(spot % ROCK_WIDE - c->col) + abs(spot / ROCK_WIDE - c->line);
    c->heard[at] = (signed char)(far + 1);
    c->knocks--;
    g->sound = far > 3 ? WOOD_LOW : far > 1 ? WOOD_HIGH : GLASS_CALL;
    if (far && c->knocks)
        return;
    p->finds |= 1u << (KNOCKED + c->vein);
    if (far) {
        earn(g, KNOCKING, 1);
        tell(g, "That's all the knocking it'll stand for today. You've got a pebble. It's quite a nice pebble. The rock will be ready again in the morning.");
        return;
    }
    int k = nextCurio(p, c->vein);
    char line[160];
    c->found = true;
    if (k >= 0) {
        p->finds |= 1u << k;
        gainExperience(p, 8);
        snprintf(line, sizeof line, "%s! %s", curios[k].name, curios[k].words);
    } else if (stock(p, SKY_GLASS) < 99) {
        changeStock(p, SKY_GLASS, 1);
        snprintf(line, sizeof line, "It opens like an egg, and there's a piece of sky glass inside. Talla can use that.");
    } else {
        pay(g, 2);
        snprintf(line, sizeof line, "Sky glass. Your pack's full of it, so you leave it on the club cart. 2 coins!");
    }
    earn(g, KNOCKING, 5);
    tell(g, line);
    g->sound = BELL;
}

// Feet. One trail at a time. At three of the stops, somebody else's cross them.
// Which of the three prints is the right one. Different every day.
int rightFeet(const Game *g) {
    unsigned s = (unsigned)(g->p.sunrises * 7 + g->club.trail * 5 + g->club.clue * 11 + 1) * 2654435761u;
    return (int)((s >> 20) % FEET);
}
// And whose the others are
int feetAt(const Game *g, int k) {
    int own = g->club.trail - 1, right = rightFeet(g);
    return k == right ? own : (own + 1 + (k + FEET - right) % FEET + g->club.clue % 2) % SPOORS;
}
static void giveUp(Game *g) {
    g->club.trail = g->club.clue = g->club.wrong = 0;
}
static void trailEnd(Game *g) {
    int k = g->club.trail - 1;
    Save *p = &g->p;
    bool heard = g->club.wrong > madeIt(p, SOFT_BOOTS);
    giveUp(g);
    p->barrow |= 1u << (WALKED + k);
    if (heard) {
        earn(g, FOLLOWING, 2);
        tell(g, "Nobody's home. There's a flat patch in the grass, and it's still warm. All that wandering about must have been noisy. Try again tomorrow!");
        return;
    }
    p->finds |= 1u << (KNOWS_FEET + k);
    addGift(p, k);
    gainExperience(p, 8);
    earn(g, FOLLOWING, 7);
    g->club.seen = k + 1;
    tell(g, spoorBook[k].found);
    g->sound = BELL;
}

static const char *burdock(Game *g) {
    Save *p = &g->p;
    if (!(p->club & IN_CLUB)) {
        p->club |= IN_CLUB;
        pay(g, 5);
        g->save = 1;
        g->sound = BELL;
        return "A visitor! This is the Muddy Knees Club. We grow things, knock on rocks and follow feet. You're in! It costs 5 coins to join. No, I pay YOU. I need members.";
    }
    if (knowsAll(p) && !(p->club & PRESIDENT)) {
        p->club |= PRESIDENT;
        pay(g, 60);
        gainExperience(p, 120);
        g->save = 1;
        g->sound = BELL;
        return "Every secret, every stone and every foot! I'm not president any more. YOU are. I voted. It was very close. Here's the club money. All 60 coins!";
    }
    openClub(g, CLUB_CART, 0);
    return NULL;
}
static const char *tendBed(Game *g, int i) {
    Save *p = &g->p;
    int bed = bedAt(p->patch, i), crop = bedCrop(bed);
    static char line[160];
    if (!crop) {
        openClub(g, CLUB_SEEDS, 0);
        g->club.bed = i;
        return NULL;
    }
    if (bedReady(p, i)) {
        if (cropsHeld(p, crop) == MOST)
            return "Your half of the wheelbarrow's full of these. Sell a few to Burdock first.";
        bool happy = bed & HAPPY, news = happy && !knowsLike(p, crop);
        int n = 1 + tradeRank(p, GROWING) / 2 + happy;
        setBed(p, i, 0);
        addCrop(p, crop, n);
        if (happy)
            learnLike(p, crop);
        earn(g, GROWING, 3 + crops[crop].nights);
        g->sound = CHIME;
        if (news)
            snprintf(line, sizeof line, "%d %s! %s And it's HAPPY. That's its secret. It's in the club book.", n, n == 1 ? crops[crop].name : crops[crop].some, crops[crop].pick);
        else
            snprintf(line, sizeof line, "%d %s! %s", n, n == 1 ? crops[crop].name : crops[crop].some, crops[crop].pick);
        return line;
    }
    if (bed & WET) {
        int left = crops[crop].nights - bedNights(bed);
        snprintf(line, sizeof line, "%s It needs %d more %s.", crop == SHY_CARROT ? "It's wet, and it's embarrassed. It won't grow tonight." : "Nice and muddy.",
                 left, left == 1 ? "night" : "nights");
        return line;
    }
    bed |= WET;
    int hour = localMinute(p) / 60;
    if (crop == MOON_CABBAGE && (hour >= 19 || hour < 6))
        bed |= HAPPY;
    if ((crop == CLOUD_MELON && weatherAt(p).rain > .1f) || (crop == GRUMPY_SPROUT && hour >= 5 && hour < 9))
        bed |= HAPPY;
    if (crop == SHY_CARROT)
        bed &= ~HAPPY;
    setBed(p, i, bed);
    g->save = 1;
    g->sound = SPLASH;
    note(g, crop == SHY_CARROT ? "The carrot hides behind its own leaves" : bed & HAPPY && crop == MOON_CABBAGE ? "It shines a bit" : bed & HAPPY && crop == CLOUD_MELON ? "It bobs up and down" : bed & HAPPY && crop == GRUMPY_SPROUT ? "It nearly smiled" : "Watered");
    return NULL;
}
const char *clubVisit(Game *g, int site) {
    if (site == BURDOCK)
        return burdock(g);
    if (site >= PLOT && site < PLOT + PLOTS)
        return tendBed(g, site - PLOT);
    if (site >= SEAM_ROCK && site < SEAM_ROCK + ROCKS_HERE) {
        openRock(g, site - SEAM_ROCK);
        return NULL;
    }
    if (site >= SPOOR && site < SPOOR + SPOORS) {
        int k = site - SPOOR + 1;
        if (g->club.trail != k) {
            giveUp(g);
            g->club.seen = 0;
            g->club.trail = k;
            g->club.clue = 1;
            g->sound = RUSTLE;
            static char line[160];
            snprintf(line, sizeof line, "%s! Fresh ones, too. Follow the prints. When they get mixed up with somebody else's, pick the right feet.",
                     k == SPOORS ? "ENORMOUS feet" : spoorBook[k - 1].name);
            return line;
        }
        if (g->club.clue < CLUES - 1) {
            openClub(g, CLUB_FORK, 0);
            return NULL;
        }
        trailEnd(g);
        return NULL;
    }
    return "Mud. Good mud, too.";
}

static void cartPress(Game *g, int row) {
    Save *p = &g->p;
    if (row == CART_SELL) {
        int coins = barrowWorth(p);
        if (!coins) {
            note(g, "Nothing in the barrow yet");
            return;
        }
        if (!payInFull(g, p, coins))
            return;
        p->barrow &= ~0u << WALKED;
        p->show &= ~(1023u << MELONS);
        p->spoor = 0;
        g->save = 1;
        g->sound = CHIME;
        char line[60];
        snprintf(line, sizeof line, "Sold the lot   +%d coins", coins);
        note(g, line);
        return;
    }
    if (row == CART_NOTES) {
        openClubBook(g, 0);
        return;
    }
    int k = row - CART_MAKE;
    if (madeIt(p, k)) {
        note(g, "You've already got one");
        return;
    }
    if (!canMake(p, k)) {
        note(g, "Not enough bits yet");
        return;
    }
    if (k == COMPOST) {
        addCrop(p, SUNBEAN, -2);
        addCrop(p, GOURD, -2);
    } else if (k == LONG_HAMMER)
        changeStock(p, SKY_GLASS, -3);
    else {
        p->spoor -= 2u;
        p->spoor -= 1u << 5;
    }
    p->club |= 1u << (CLUB_MADE + k);
    g->save = 1;
    g->sound = BELL;
    note(g, makes[k].name);
}
bool canMake(const Save *p, int k) {
    return !madeIt(p, k) && (k == COMPOST  ? cropsHeld(p, SUNBEAN) >= 2 && cropsHeld(p, GOURD) >= 2
                             : k == LONG_HAMMER ? stock(p, SKY_GLASS) >= 3
                                           : giftsHeld(p, 0) >= 2 && giftsHeld(p, 1) >= 1);
}
static void sow(Game *g, int crop) {
    Save *p = &g->p;
    if (!cropOpen(p, crop)) {
        note(g, "Burdock says you're not ready for those");
        return;
    }
    if (p->gold < crops[crop].seed) {
        note(g, "Not enough coins for the seeds");
        return;
    }
    p->gold -= crops[crop].seed;
    setBed(p, g->club.bed, crop | (crop == SHY_CARROT ? HAPPY : 0));
    g->save = 1;
    g->sound = RUSTLE;
    g->page = PLAY;
    note(g, crop == SHY_CARROT ? "Planted. Now look away." : "Planted. Now water it.");
}
void clubInput(Game *g, unsigned h) {
    Club *c = &g->club;
    int rows = c->mode == CLUB_CART ? CART_ROWS : c->mode == CLUB_SEEDS ? CROPS : FEET;
    if (h & (B | START | SELECT)) { // A rock keeps today's hollow, and a trail waits
        if (c->mode == CLUB_ROCK && c->knocks < knocksFor(&g->p)) { // But a knock is a knock
            g->p.finds |= 1u << (KNOCKED + c->vein);
            earn(g, KNOCKING, 1);
        }
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (c->mode == CLUB_ROCK) {
        if (h & (LEFT | RIGHT))
            c->col = (c->col + (h & LEFT ? ROCK_WIDE - 1 : 1)) % ROCK_WIDE;
        if (h & (UP | DOWN))
            c->line = (c->line + (h & UP ? ROCK_HIGH - 1 : 1)) % ROCK_HIGH;
        if (h & A)
            knock(g);
        return;
    }
    if (h & (UP | LEFT | DOWN | RIGHT)) {
        c->row = (c->row + (h & (UP | LEFT) ? rows - 1 : 1)) % rows;
        g->sound = UI;
        return;
    }
    if (!(h & A))
        return;
    if (c->mode == CLUB_CART)
        cartPress(g, c->row);
    else if (c->mode == CLUB_SEEDS)
        sow(g, c->row + 1);
    else if (c->mode == CLUB_BOOK) {
        c->row = (c->row + 1) % TRADES;
        g->sound = RUSTLE;
    } else if (c->row == rightFeet(g)) {
        c->clue++;
        g->page = PLAY;
        g->sound = CHIME;
        note(g, "That's the one. Keep going!");
    } else {
        c->wrong++;
        g->sound = GOOSE_CALL;
        note(g, c->wrong == 1 && madeIt(&g->p, SOFT_BOOTS) ? "Oops. Good thing you're quiet." : "Not those. You trod on a twig.");
    }
}
