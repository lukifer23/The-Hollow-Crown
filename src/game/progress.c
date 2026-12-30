#include "game.h"
#include "level.h"
#include "earnings.h"
#include <stddef.h>

const Discipline disciplines[SKILL_COUNT] = {
    [BLADES] = {"Blades", "Land sword strikes.", "+2 sword damage per rank"},
    [ARCHERY] = {"Archery", "Hit your mark with a bow.", "+2 arrow damage per rank"},
    [SORCERY] = {"Magic", "Land spark spells.", "+2 spell damage per rank"},
    [DEFENSE] = {"Defense", "Block, dodge or jump a shock wave.", "Spend less stamina blocking"},
    [EXPLORING] = {"Exploration", "Find new places in Hearthvale.", "Run longer on a full bar"},
    [CRAFT] = {"Crafting", "Cook, garden, forge and swing a maul.",
               "+5 tea healing and +2 maul damage"}};

// Runtime addresses are independent of the explicit IDs used on disk.
static const size_t statsOffset[SKILL_COUNT] = {
    [BLADES] = offsetof(Save, blades),         [ARCHERY] = offsetof(Save, archery),
    [SORCERY] = offsetof(Save, magic),         [DEFENSE] = offsetof(Save, defense),
    [EXPLORING] = offsetof(Save, exploration), [CRAFT] = offsetof(Save, crafting)};
static const int threshold[] = {5, 15, 35, 60, 100};

int training(const Save *p, int skill) {
    if ((unsigned)skill >= SKILL_COUNT)
        return 0;
    return *(const int *)((const unsigned char *)p + statsOffset[skill]);
}
int rank(const Save *p, int skill) {
    int n = training(p, skill), level = 0;
    while (level < COUNT(threshold) && n >= threshold[level])
        level++;
    return level;
}
int nextRank(int level) {
    return (unsigned)level < COUNT(threshold) ? threshold[level] : 0;
}
void train(Game *g, int skill, int amount) {
    if ((unsigned)skill >= SKILL_COUNT || amount <= 0)
        return;
    Save *p = &g->p;
    int *points = (int *)((unsigned char *)p + statsOffset[skill]);
    int before = rank(p, skill);
    *points += amount > 100 - *points ? 100 - *points : amount;
    if (before != rank(p, skill)) {
        g->skillUp = skill;
        int lv = travelerLevel(p), r = rank(p, skill);
        int step = markDepth(p, skill);
        // Keep the original first mark, move and field lessons.
        g->growthNotice = r > 3 && step > unlockedSteps(lv, before);
        g->skillTimer = 156;
        g->sound = CHIME;
        g->save = 1;
    }
}
int discipline(int id) {
    return id == SWORD   ? BLADES
           : id == BOW   ? ARCHERY
           : id == STAFF ? SORCERY
           : id == MAUL  ? CRAFT
                         : -1;
}
int mastery(const Save *p, int id) {
    return 2 * rank(p, discipline(id));
}
int teaHealing(const Save *p) {
    return 50 + 5 * rank(p, CRAFT) + (treasured(p, LAST_SUMMER) ? 10 : 0);
}
void gainExperience(Save *p, int xp) {
    if (xp > 0)
        p->xp += xp > MAX_XP - p->xp ? MAX_XP - p->xp : xp;
}

int gainCoins(Save *p, int amount) {
    if (amount <= 0 || p->gold >= MAX_COINS)
        return 0;
    int room = MAX_COINS - p->gold;
    int paid = amount < room ? amount : room;
    p->gold += paid;
    return paid;
}

// The King's Shopping List adds one coin per defeat, even if there is
// no bounty. Pay it inside the same before/after interval as any bounty.
void payListCoin(Game *g) {
    if (g->receipt.listCoin) {
        g->receipt.listCoin = false;
        gainCoins(&g->p, 1);
    }
}

// Keep a gift from holding up its story. Sales and finds check for room
// before transferring anything and never enter this path.
void giveCoins(Game *g, int coins) {
    payListCoin(g);
    int paid = gainCoins(&g->p, coins);
    if (paid < coins)
        g->receipt.purseFull = true;
}

// The unlock and the purse share one saved state. No second payout
// for leaving and returning, even if only part of the prize fits.
void setAside(Game *g, unsigned *held, int coins) {
    *held += coins - gainCoins(&g->p, coins);
    g->save = 1;
}
int collectPrize(Game *g, unsigned *held) {
    int paid = gainCoins(&g->p, *held);
    if (paid) {
        *held -= paid;
        g->save = 1;
        g->sound = CHIME;
    }
    return paid;
}

void coinNotice(Game *g, int coins, const char *what) {
    char text[sizeof g->msg];
    int before = g->p.gold;
    giveCoins(g, coins);
    int paid = g->p.gold - before;
    if (paid && paid < coins)
        snprintf(text, sizeof text, "%s   +%d/%d  Purse full", what, paid, coins);
    else if (paid)
        snprintf(text, sizeof text, "%s    +%d coin%s", what, paid, paid == 1 ? "" : "s");
    else
        snprintf(text, sizeof text, "%s    Purse full", what);
    note(g, text);
}

bool payInFull(Game *g, Save *recipient, int coins) {
    if (coins <= 0)
        return false;
    if (!fitsPurse(recipient, coins)) {
        char line[64];
        snprintf(line, sizeof line, "Make room for %d coin%s in your purse",
                 coins, coins == 1 ? "" : "s");
        note(g, line);
        return false;
    }
    recipient->gold += coins;
    return true;
}

void appendEarnings(char *text, size_t capacity, int xp, int coins) {
    size_t n = strlen(text);
    if (n >= capacity)
        return;
    if (xp > 0)
        snprintf(text + n, capacity - n, "    +%d XP", xp);
    else
        snprintf(text + n, capacity - n, "    XP full");
    n = strlen(text);
    if (coins > 0)
        snprintf(text + n, capacity - n, "    +%d coin%s", coins, coins == 1 ? "" : "s");
}
void earningsNote(Game *g, const char *what, int beforeXP, int beforeGold) {
    char text[sizeof g->msg];
    snprintf(text, sizeof text, "%s", what);
    appendEarnings(text, sizeof text, g->p.xp - beforeXP, g->p.gold - beforeGold);
    note(g, text);
}

// Flags stay fixed when the order on a map changes.
const Landmark landmarks[] = {
    {1, KEEPER, "Brindlewick", "The empty bronze bell rang by itself on the morning the sun came back."},
    {2, SMITH, "Talla's forge", "The village smith tempers sunsteel for fifteen coins."},
    {4, DOOR, "Copper Kettle", "Brew two starblooms into a cup of healing sun tea."},
    {8, TRADER, "Market cross", "Vico follows the old roads and pays for river trout."},
    {16, FISH, "Minnow bend", "Cast from the grassy bank on the west of the bridge."},
    {32, SHEPHERD, "The fold", "Len keeps lambs here. They wear tiny bells like Orrin's."},
    {64, LANTERN, "Flood lantern", "The old lamps shared their warmth with the village."},
    {128, TRACK, "Glass ford", "Glass hoofprints, from the watchtower to the west road and beyond."},
    {256, STRANGER, "Veil's hollow", "Ask the stranger why the old kings needed a crown."},
    {512, CHEST, "A hidden cache", "Somebody left their travel money here in a hurry."},
    {1024, TOWER, "The watchtower", "A blue light still shines over the old imperial road."},
    {2048, COTTAGE, "Hillside cottage", "A garden, a pantry and a warm bed for a traveler."},
    {4096, HEALER, "Pear tree yard", "Ivi tends to wounded travelers for free."},
    {8192, SAGE, "Clockmaker hill", "Una reads the signs on the imperial clocks."},
    {16384, WEST_ROAD, "Western arch", "The west road runs through the wheat fields of Windmere."},
    {32768, EAST_ROAD, "Eastern arch",
     "The east road leads to Bellwater and a river of blue glass."},
    {1, WIND_BACK, "Lantern gate", "The way back to Brindlewick. Follow the broad path east."},
    {2, WHITE_MILL, "White windmill",
     "Farmers have kept this mill turning for three hundred years."},
    {4, HONEY_ORCHARD, "Bramble orchard", "The hives fill with sweet apple honey every morning."},
    {8, WISH_POOL, "Wishing pool", "A quiet place to fish beneath the lavender hill."},
    {16, HERON_RISE, "Heron rise", "A carved bird watches from the northern ridge."},
    {32, ROWAN, "Sunhart meadow",
     "Eight gates wind through the hills. Find Ama east of the meadow."},
    {1, FALLS_BACK, "Western gate", "Cross the bridge and walk west to get home."},
    {2, PADDLE_HOUSE, "Paddle house", "The ancient wheel that once turned backwards."},
    {4, GLASS_BANK, "Glitter bank", "Mineral veins follow the eastern bank."},
    {8, FOAM_SHELF, "Foam shelf", "At the foot of the falls the stone itself speaks."},
    {16, DRY_FORD, "Dry ford", "Blue glass glitters in the last bed of the old river."},
    {32, WEST_CISTERN, "West cistern", "The copper pipes carry water from the old well."},
    {64, EAST_CISTERN, "East cistern", "A double outlet sends water under the mill."},
    {64, NORTH_ARCH, "The snow road",
     "The road north over Heron Rise runs to the dragon sanctuary."},
    {1, SOUTH_ARCH, "Ski pass", "Follow the trail downhill and south to Windmere."},
    {2, YARA, "Knotted ropes", "Yara makes harnesses for the wind dragons."},
    {4, SKATES, "Mirror lake", "The blue ice carries you until you reach a stone."},
    {8, RIME, "A dragon's bed", "A little snow brings out the stars in a dragon's scales."},
    {16, AERIE, "Wind sanctuary", "High above the clouds, the keepers of winter watched the dawn."},
    {32, GONG, "Storm gong", "A brass gong on the west ridge. Rime knows its voice."},
    {64, WIND_SHELTER, "Post shelter", "Light a fire by the blue door and rest your feet."},
    {128, FOREST_ROAD, "Fern gate", "Follow the last bend east to the houses of Blackroot."},
    {1, MOSS_ARCH, "The moss arch", "Go west to the falls. Cross the river to reach Brindlewick."},
    {2, WICK, "Wick's lamp", "A lamplighter so small he needs a ladder to see his own work."},
    {4, OLD_TREE, "The Oldest Tree", "Ride a leaf from the high boughs to take fire home."},
    {8, BAKER, "Crumb Bakery", "The smell of warm cinnamon drifts through the round windows."},
    {16, LUTE, "The Lute Maker", "All the songs of the night grow in these branches."},
    {32, DYER, "Raincoat Row", "The weavers of the wood make cloth from falling rain."},
    {64, BINDERY, "The Bookbinder", "A house with a tall roof for very long stories."},
    {128, NIGHT_WELL, "Sky well", "Climb the eastern hill to drink a little rain."},
    {256, FOX_PERCH, "Fox's letterbox",
     "Look for two red ears. The roots carry letters across the years."},
    {0, HALL_DOOR, "Great hall",
     "The tallest door in the court faces west. Bring your own shadow."},
    {0, INK_DOOR, "Writing House", "The scribes lived by the north wall, just west of the hall."},
    {0, SHIELD_DOOR, "Shield Forge", "Look for the color of hot iron south of the courtyard."},
    {0, MESS_DOOR, "The Twelve Beds",
     "Guards slept in the mess. It's the first door north of the big gate."},
    {0, CART_HIGH, "Ox road", "The red cart south of the fort. Drive downhill here."},
    {0, CART_MID, "The birches", "Take the lower ox road to Gannet. The brakes sing."},
    {0, CART_LOW, "Gannet stand",
     "The field below the mill. Bring the blanket to Vico in Brindlewick."},
    {0, LOW_CALL, "The low perch",
     "Whistle by the gold quills. Ride the sailback to the Last Watch."},
    {0, HIGH_CALL, "The high perch",
     "On the shelf below the west gate. Whistle for a flight to the birches."},
    {0, COURT_LIFT, "The well lift",
     "Southeast of the court sun. Go straight down to the two bells."},
    {0, TOLL_STAIR, "West Weighhouse",
     "Go down the steps below the scales. The bridge crosses the market canal."},
    {0, BARGE_STAIR, "Barge hatch",
     "By the old barge. The hatch opens straight into the Underfair."},
    {0, BASS_ROOT, "Singing roots", "Broad and low, small and high. The moths know their song."},
    {0, COPPER_BAND, "Copper band", "A split pipe carries a request for light and the answer."},
    {0, BREAD_ROOT, "Listening hollow",
     "Two deep grooves in the wood. Follow the split prints back to the singing roots."},
    {512, LARCH_GATE, "The copper arch", "Press A under the arch to visit Bellbough."},
    {1, BOUGH_GATE, "Leaf arch", "West to Wick and the road to Bellwater."},
    {2, TANSY, "The Common Tree", "Four doors open into a whole village in one trunk."},
    {4, COPY_BELL, "Glass drum", "The old repair shop above the western end of the cut."},
    {8, REED_BELL, "Reed pipe", "A split copper line climbs the slope east of the tree."},
    {16, HIGH_RELAY, "High exchange", "A rack of old switches looks down on the rope bridge."},
    {32, JOSS, "The dry dock", "A ferryman is building a very small boat on a very dry hill."},
    {64, FERRY_SIGN, "Flood steps", "The old way to the March used to run down these steps."},
    {128, FIRST_SPLICE, "Splice shrine", "Generations of line menders have left their mark here."},
    {256, SOUNDING_POST, "Chime Cut", "The long bridge dips as it crosses the gorge."},
    {512, RAIN_GAUGE, "Rain garden", "A gardener kept a record of every downpour."},
    {1024, HOLD_DOOR, "Owlhold", "An old road fort. Someone left one lamp in the window."},
    {1, MARCH_OUT, "The east doors", "The lit road ends here. Go through for Owlhold and its soup."},
    {2, POLLARD, "Water market", "Follow the smell of onions. Mind the washing."},
    {4, SEDGE, "Sedge's landing", "A mended boat with a blue light at the bow."},
    {8, MARCH_BELL, "The ropewalk", "Fat ropes run down into the water. Something hums."},
    {16, CUP_HOOKS, "Cup house", "Nineteen cups, tied on with bootlaces."},
    {32, OLD_YOKES, "Old slipway", "Oxen pulled something down here in the dark."},
    {64, RED_STEPS, "Red steps", "Joss used to tie his ferry here."}};
const int nlandmarks = COUNT(landmarks);
int chartArea(const Save *p) {
    return outside(p->area) ? p->area : FIELD;
}
int chartSize(int area) {
    int total = 0;
    for (int i = 0; i < nlandmarks; ++i)
        total += sites[landmarks[i].site].area == area;
    return total;
}
bool visibleMark(const Save *p, int id) {
    int area = chartArea(p);
    if (sites[landmarks[id].site].area != area)
        return false;
    // A single whistle reveals both ends. The 16-bit village survey
    // stays intact, with no parallel flags to get out of step on load.
    if (!landmarks[id].flag) {
        int who = landmarks[id].site;
        if (who >= BASS_ROOT && who <= BREAD_ROOT)
            return p->listener & (who == BASS_ROOT     ? DRUM_TAPPED
                                  : who == COPPER_BAND ? BAND_READ
                                                       : ROOT_FOUND);
        if (who == TOLL_STAIR)
            return (p->amber & SAW_FAIR) != 0;
        if (who == BARGE_STAIR)
            return (p->amber & HATCH_FREE) != 0;
        if (who == COURT_LIFT)
            return (p->keeper & LIFT_OPEN) != 0;
        if (who >= CART_HIGH && who <= CART_LOW)
            return p->carriage > (unsigned)(who - CART_HIGH);
        if (who >= HALL_DOOR && who <= MESS_DOOR)
            return (p->watch & WATCH_GLASS) != 0;
        return (p->sail & WING_CALL) != 0;
    }
    switch (area) {
#define KNOWN(place, image, size, flags)                                                           \
    case place:                                                                                    \
        return p->flags & landmarks[id].flag;
        LANDSCAPES(KNOWN)
#undef KNOWN
    default:
        return false;
    }
}
void chart(Game *g) {
    Save *p = &g->p;
    if (!outside(p->area) || g->tick % 6 || g->y>2.1f)
        return;
    int *known = NULL;
    switch (p->area) {
#define KNOW(place, image, size, flags)                                                            \
    case place:                                                                                    \
        known = &p->flags;                                                                         \
        break;
        LANDSCAPES(KNOW)
#undef KNOW
    default:
        return;
    }
    for (int i = 0; i < nlandmarks; i++) {
        const Landmark *l = landmarks + i;
        const Site *site = sites+l->site;
        if (!l->flag || site->area != p->area || (*known & l->flag))
            continue;
        if (dist(site->x - p->x, site->z - p->z) > 3.1f || !visibleSite(NULL,p->x, p->z, l->site))
            continue;
        *known |= l->flag;
        g->found = i;
        g->foundTimer = 144;
        train(g, EXPLORING, 5);
        break;
    }
}
