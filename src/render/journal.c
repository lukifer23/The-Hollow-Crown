#include "level.h"
#include "dungeon.h"
#include "interface.h"
#include "memories.h"
#include "conversations.h"
#include <stdio.h>
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static void disc(int x, int y, int r, Color c);
int questIcon(int id) {
    static const int symbols[] = {
        I_BELL,   I_LAMP,    I_BOOK, I_SHIELD, I_LEAF, I_PAW,   I_SUN,     I_CROWN, I_SPARK,
        I_SHIELD, I_BOOK,    I_BOW,  I_PEOPLE, I_LEAF, I_BLOOM, I_COMPASS, I_BOOK,  I_LAMP,
        I_SUN,    I_BLOOM,   I_PAW,  I_PEOPLE, I_LAMP, I_SPARK, I_TEA,     I_PAW,   I_CROWN,
        I_LAMP,   I_COMPASS, I_SUN,  I_SHIELD, I_LAMP, I_PAW,   I_LEAF,    I_SPARK, I_BELL,
        I_LAMP,   I_BELL,    I_PAW,  I_TEA,    I_HAMMER, I_LAMP, I_COMPASS, I_CROWN, I_SUN, I_SPARK, I_TEA, I_BLOOM, I_BELL, I_FAR, I_BOOK, I_SPARK, I_PAW, I_STOVE, I_BOOK, I_FAR, I_BELL, I_UPDRAFT, I_HOME, I_MOON, I_BOOK, I_HOME, I_SHIELD, I_PAW, I_TEA, I_FISH, I_LEAF, I_HAMMER, I_FISH, I_COMPASS, I_BELL, I_SUN, I_PIN, I_LEAF, I_MEND, I_TEA, I_STOVE, I_PIN, I_BELL, I_STOVE, I_CROWN, I_TEA, I_LAMP, I_MEND, I_TEA, I_SHIELD, I_STOVE, I_PACK, I_PAW, I_SHIELD, I_LAMP, I_COMPASS, I_TEA};
    _Static_assert(COUNT(symbols) == QUEST_COUNT, "One icon per quest");
    return symbols[id];
}

const char *questRegion(int id) {
    static const char *const names[] = {
        "Brindlewick",  "Flood lantern",   "Listening bell", "Old patrol",  "Windmere",
        "Wildlife",     "Bellwater",       "Counting House", "White Spine", "The High Watch",
        "The Kite Sea", "Sunstring Trail", "Pip's quilt",    "Blackroot",   "Letterbox",
        "Old towpath",  "Waterworks",      "Seven sails",    "Willowwood",  "South Relay",
        "Gannet Farm",  "Copper Kettle",   "Bellcut",        "Saltwake",    "Salt pools",
        "Laurel Stair", "Last Watch",      "Pear tree",      "Ox road",     "Sky vault",
        "Noon Cage",    "West Weighhouse", "South wagon",    "Blackroot",   "Sky vault",
        "Bellbough",    "Owlhold",
        "Drowned March", "Lamp road", "Drowned choir", "Emberfall", "Hushwater", "Glass Coast", "King's Rest", "Everywhere", "Starless Isles", "Halfway Rock", "Drip End", "Dawdle", "Topsy", "Um", "Everybody", "Post roads", "Warm Rock", "Six dragons", "Weather Round", "Grumbling Peak", "Reed Loft", "Dragon House", "Night run", "Brindlewick", "King's Rest", "Owlhold", "The fair", "Saltwake", "Osier", "Osier", "West yard", "Three towns", "Saltwake", "Tallrain", "Sundrift", "Trestle", "Farstep", "Saltwake", "Pear yard", "Ashbank", "Grey Mile", "Kiln Yard", "First Furnace", "High Walk", "Winter Court", "Winter gears", "Windmere", "Brindlewick", "Tooth Gate", "West yard", "Two crates", "Willowwood", "Slate Cut", "Two inns", "Hares' Turn", "Two menus"};
    _Static_assert(COUNT(names) == QUEST_COUNT, "One label per quest");
    return names[id];
}

// Marks describe evidence, not a forced order. A record can be read before
// hearing the story. Do not turn a spent ingredient back into an open task.
typedef struct {
    const char *name;
    bool done;
} Entry;

static void milestones(const Entry steps[4]) {
    for (int i = 0; i < 4; ++i) {
        int x = 53 + i * 133;
        bool yes = steps[i].done;
        icon(x, 323, 26, yes ? I_CHECK : I_BOOK, yes ? GOLD : MUTED);
        label(x + 34, 325, 0, yes ? TEAL : MUTED, "%s", steps[i].name);
    }
}

static void quests(Game *g) {
    Save *p = &g->p;
    int slot = journalRow(p, g->row);
    int first = (slot / 2) * 2, count = journalCount(p);
    bool done = completed(p, g->row);
#if defined(__APPLE__)
    if (TOUCH_UI) dfChapters(g,slot,count);
    else
#endif
    {
        for (int j = first; j < first + 2 && j < count; j++) {
            int i = journalId(p, j);
            int x = 48 + (j - first) * 278;
            touchRegion(x, 94, 270, 44, i, 0, 0);
            touchName(questTitle(i));
            bool done = completed(p, i);
            bool hot = g->row == i;
            rect(x, 96, 268, 40, hot ? SELECTED : 0x1c2940, 255);
            icon(x + 10, 102, 28, done ? I_CHECK : questIcon(i), done ? TEAL : GOLD);
            label(x + 46, 104, 0, hot ? GOLD : CREAM, "%s", questRegion(i));
            if (p->tracked == i && !done)
                icon(x + 231, 104, 22, I_PIN, TEAL);
        }
        label(52, 151, 1, GOLD, "%s", questTitle(g->row));
        label(431, 158, 0, MUTED, "Up / Down  %d/%d", slot + 1, count);
        if (done) {
            icon(52, 188, 28, I_CHECK, TEAL);
            label(87, 193, 0, TEAL, "Quest complete");
        } else
            nextDeed(g, g->row, 53, 193, 300);
        if (anyPages(pendingStories(p)))
            label(367, 193, 0, GOLD, "L2  Notices");
        label(506, 193, 0, MUTED, "R2  List");
    }
    paragraph(questStory(g, g->row), 54, 231, 529, CREAM);
    const char *rumor=done && nextQuest(p,g->row)<0 ? loosePage(p) : NULL;
    if (g->hint==2 && rumor) {
        rect(48,306,544,102,0x273849,230);
        label(60,309,0,TEAL,"Tucked inside the back cover");
        paragraph(rumor,59,333,520,GOLD);
    } else if (g->hint) {
        rect(48, 314, 544, 84, 0x273849, 230);
        paragraph(hintFor(g, g->row), 59, 319, 520, GOLD);
    } else if (g->row == Q_WATCHFIRE && (p->watchfire & UPPER_STAMP)) {
        unsigned k = p->watchfire;
        label(55, 315, 0, GOLD, "Stamps   %d / 4      Stars   %d / 4",
              __builtin_popcount(k & FOUR_TRIALS), __builtin_popcount(k & WATCH_HONORS));
        label(55, 343, 0, CREAM, "%s", (k & WINTER_FRAME)
              ? (k & APPLE_SHELTER ? "Rest under the Windmere apple tree." : "Take the frame to Windmere's pip.")
              : "First Furnace   /   Mend the orchard gate.");
        label(55, 370, 0, TEAL, "%s", (k & BELL_KEPT)
              ? "Display tools on a cottage shelf." : "Find a bell in the vault below the court.");
    } else if (g->row == Q_BELLOWS && (p->bellows & GREY_RETURN)) {
        icon(53, 312, 28, I_PIN, GOLD);
        label(90, 316, 0, GOLD, p->bellows & HELD_PACK ? "Kept the fire" : "Two tails by the kettle");
        label(55, 343, 0, CREAM, "%s   /   %s", p->bellows & SHORT_LIFT ? "Little lift open" : "Lift below",
              p->bellows & DRY_SATCHEL ? "White ribbon" : "Try a clean run");
        label(55, 370, 0, TEAL, p->bellows & FAST_BELLOWS ? "Caught the breath" : "Balanced the arms");
    } else if (g->row == Q_ASHBANK && (p->ashbank & BREAD_RISEN)) {
        icon(53, 312, 28, I_HAMMER, GOLD);
        label(90, 316, 0, GOLD, p->ashbank & BAKER_RING ? "Copper ring on" : "Copper ring kept");
        label(55, 343, 0, CREAM, "Sword or maul   /   Longer catch, slower return");
        label(55, 369, 0, TEAL, "Change it for free at the bakery.");
    } else if (g->row == Q_SUNDRIFT && (p->sundrift & MET_TAVI)) {
        icon(53, 312, 28, I_SUN, GOLD);
        label(90, 316, 0, GOLD, "Y   Two shifts     /     %d of 3 catches",
              __builtin_popcount(p->sundrift & (LATCH_ONE | LATCH_TWO | LATCH_FOUR)));
        label(55, 363, 0, TEAL, "%s", p->sundrift & LENS_FITTED ? "Catch lens fitted" :
              p->sundrift & SHORT_POUR ? "Four cups in six pulls" :
              done ? "A minute in the garden" : "Where the hands meet");
    } else if (g->row == Q_TALLRAIN && (p->tallrain & FERRY_SHEET)) {
        icon(53, 312, 28, I_BOOK, GOLD);
        label(90, 316, 0, GOLD, "Y   River chart     /     %d of 3 bends",
              __builtin_popcount(p->tallrain & TALL_CHART));
        label(55, 363, 0, TEAL, "%s", p->tallrain & RINGER_STAR ? "A perfect echo" :
              done ? "Follow the calls home" : "Keep the bells over water ringing");
    } else if ((g->row == Q_CASE && p->riverCase) || (g->row == Q_MINUTE && p->minuteCase) ||
               (g->row == Q_DEBT && p->debt) ||
               (g->row == Q_TRESTLE && p->quay) ||
               (g->row == Q_THIRD && p->thirdCup) || (g->row == Q_VOYAGE && (p->passage & ADRIFT))) {
        unsigned notes = g->row == Q_DEBT ? p->debt : g->row == Q_TRESTLE ? p->quay : g->row == Q_VOYAGE ? p->passage : g->row == Q_CASE ? p->riverCase : g->row == Q_THIRD ? p->thirdCup : p->minuteCase;
        icon(53, 312, 28, I_BOOK, GOLD);
        label(90, 316, 0, GOLD, "Y   Casebook     /     %d of %d notes",
              __builtin_popcount(notes / CASE_NOTE & CASE_NOTES), RIVER_NOTES);
        label(55, 363, 0, TEAL, "%s", done ? (g->row==Q_VOYAGE ? "Read the log again" : g->row==Q_THIRD ? "Read the invitation" : "Read the verdict again") : "Pick two notes and compare them");
    } else if (hasPage(activeLeads(p), g->row)) {
        icon(53, 311, 28, I_BELL, GOLD);
        label(91, 315, 0, GOLD, "Bell board lead      /      Y   Hint");
        label(55, 361, 0, TEAL, "%s", leadAction(p, g->row));
    } else if (g->row == Q_BUTTON) {
        unsigned k = p->picnic;
        milestones((Entry[]){{"Chive", k & 1}, {"Skein", k & 2}, {"Cup", k & 4}, {"Pie", k & 8}});
        label(55, 366, 0, TEAL, "%s", done ? "Tea for five   /   Play again for fun" : "Go west of Willowwood School");
    } else if (g->row == Q_ADDRESS) {
        unsigned k = p->parcels;
        milestones((Entry[]){{"Bees", k & BEE_LABEL}, {"Inn", k & INN_LABEL}, {"Press", k & NEW_PLATE},
                            {"Fitted", (k & BOTH_FITTED) == BOTH_FITTED}});
        label(55, 366, 0, TEAL, "%s", done ? "Orders at the Brindlewick press" :
              k & NEW_PLATE ? "Fit both deliveries   /   A at each crate" : "Two labels   /   Start at either end");
    } else if (g->row == Q_DRIVER) {
        unsigned k = p->convoy;
        int n = watchStop(k);
        milestones((Entry[]){{"Mill", n >= 1}, {"Wash", n >= 2}, {"Gate", n >= 3}, {"Bowl", k & DRIVER_CUP}});
        label(55, 366, 0, TEAL, "%s", done ? "Try the other way at each stop" :
              n == 3 ? "One bowl left   /   Owlhold stove" : "Shelter or guard   /   Both count");
    } else if (g->row == Q_TEETH) {
        unsigned k = p->drove;
        milestones((Entry[]){{"Sign", k & DROVE_HEARD}, {"Whistle", k & (DROVE_REED | DROVE_SILENT)},
                             {"Quiet", k & (DROVE_PIN | DROVE_SILENT)}, {"Flock", k & DROVE_OPEN}});
        label(55, 366, 0, TEAL, "%s", done ? (k & DROVE_LOWER ? "Spring path" : "Ridge path") :
              k & (DROVE_PIN | DROVE_SILENT) ? "Choose a trail at the striped gate" :
              "Safe behind gold   /   Fight optional");
    } else if (g->row == Q_LID) {
        unsigned k = p->lid;
        milestones((Entry[]){{"Plan", k & PIP_DESIGN}, {"Lid", k & EXTRA_LID},
                             {"Handle", k & LID_LEVEL}, {"Supper", k & MARN_FED}});
        label(55, 366, 0, TEAL, "%s",
              done ? "Supper by the inn   /   6.42 to 7.35 pm" :
              k & LID_LEVEL ? "A at the bench to set a time" :
              k & IVI_FELT ? "Ivi lined the duck's bill with felt" :
              k & PIP_DESIGN ? "Optional   /   Ask Ivi about steam" : "Find Pip in Friends");
    } else if (g->row == Q_WHEEL) {
        unsigned k = p->wheel;
        milestones((Entry[]){{"Wheel", rimFrom(k) != NO_RIM}, {"Fitted", k & ON_AXLE},
                             {"Arrived", cartAge(k) == CART_TICKS}, {"Unloaded", k & GOODS_IN}});
        const char *next = k & WATER_MUSIC ? "Hear the rain chain by Vico's stall" :
                           k & TALLA_ORDER ? "Take the hooks back to Jemima" :
                           done ? "Optional   /   Ask Talla at the forge" :
                           cartAge(k) == CART_TICKS ? "Help Jemima unload at the striped stall" :
                           k & ON_AXLE ? "Walk with her or wait by Vico" :
                           rimFrom(k) ? "Take the wheel to Jemima" : "Y   Read a hint";
        label(55, 366, 0, TEAL, "%s", next);
    } else if (g->row == Q_BELL) {
        int f = p->flags;
        milestones((Entry[]){{"Gear", f & ARMED}, {"Tracks", f & PRINTS},
                             {"Hound", f & WOOD}, {"Nest", f & HATCH}});
        const char *status = (f & DEED) ? "Home at last" : (f & PAID) ? "Cottage key"
                           : (f & HEARD) ? "Orrin's news" : "A bell at dawn";
        label(55, 366, 0, MUTED, "%s    /    Y   Read a hint", status);
    } else if (g->row == Q_LAMP) {
        int f = p->flags;
        milestones((Entry[]){{"Len", f & FAVOR}, {"Reed", f & REED},
                             {"2 blooms", p->herbs >= 2 || (f & BEACON)}, {"Lamp", f & BEACON}});
        if (done)
            label(55, 366, 0, MUTED, "The bell heals you    /    Y   Read a hint");
        else
            label(55, 366, 0, MUTED, "Blooms in pack    %d    /    Y   Read a hint", p->herbs);
    } else if (g->row == Q_SCORE) {
        milestones((Entry[]){{"Chart", p->histories & 2}, {"Log", p->histories & 1},
                             {"Una", p->tales & SCORE}, {"Pip", p->tales & PIPES}});
        label(55, 366, 0, MUTED, "%d of %d phrases played    /    Y   Read a hint", p->melody,
              VERSES);
    } else if (g->row == Q_ROAD) {
        milestones((Entry[]){{"Chest", p->flags & FOUND}, {"Veil", p->tales & LETTER},
                             {"Imp", p->cleared & 1}, {"Moth", p->cleared & 2}});
        label(55, 366, 0, MUTED, "%s    /    Y   Read a hint",
              done ? "Long stride learned" : "Veil's lost signals");
    } else if (g->row == Q_LEDGER && (p->mill & COUNTED)) {
        milestones((Entry[]){{"Nim", p->ledger & MET_NIM}, {"Iron", weight(p, 0) == 2},
                             {"Glass", weight(p, 1) == 3}, {"Dial", p->ledger & WEIGHED}});
        label(55, 366, 0, MUTED, "Iron   %d       Glass   %d      /    Y   Read a hint",
              weight(p, 0), weight(p, 1));
    } else if (g->row == Q_PRINTER) {
        milestones((Entry[]){{"Glass", p->printer & BORROWED_GLASS},
                             {"Fish", p->printer & TIDE_PRINT},
                             {"Pot", p->printer & COAL_PRINT},
                             {"Post", p->printer & RIDER_PRINT}});
        label(55, 366, 0, done ? TEAL : MUTED, "%s",
              done ? ((p->flags & DEED) ? "Pocket sky   /   Cottage loom"
                                        : "Pocket sky   /   Kept until you have a home")
                   : "Take two pictures    /    Y   Hint");
    } else if (g->row == Q_LIGHT) {
        milestones((Entry[]){{"Roads", p->hold & LONG_LIT},
                             {"Log", p->hold & READ_LOG},
                             {"Lamp", p->hold & ROAD_OPEN},
                             {"Owl", p->hold & OWL_BADGE}});
        if (done)
            label(55, 366, 0, TEAL, "%s   /   Quiet steps after dark", rankName(p));
        else
            label(55, 366, 0, MUTED, "%d of %d roads lit    /    Y   Read a hint", roadsLit(p), ROADS);
    } else if (g->row == Q_KEEPER) {
        milestones((Entry[]){{"Doors", p->choir & THIRD_LOCK},
                             {"Windows", p->choir & RANG_WINDOWS},
                             {"Pipe", p->choir & HEARD_ORDER},
                             {"Bell", p->choir & BELL_CHOSEN}});
        if (done)
            label(55, 366, 0, TEAL, "%s", p->choir & BELL_HOME ? "Osier's bell is home by the river"
                                                               : "Osier's name is back in stone");
        else
            label(55, 366, 0, MUTED, "%d of 3 rafts set    /    Y   Read a hint",
                  __builtin_popcount(p->choir & (FIRST_LOCK | SECOND_LOCK | THIRD_LOCK)));
    } else if (g->row == Q_EMBER) {
        milestones((Entry[]){{"Forge", p->ember & LIT_FORGE},
                             {"Bridge", p->ember & SET_CARTS},
                             {"Listen", p->ember & HEARD_MOUNTAIN},
                             {"Tooth", p->ember & PULLED_SPLINTER}});
        if (done)
            label(55, 366, 0, TEAL, "Smith's apron   /   A stool from Ondra");
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_UM) {
        const int back = !!(p->um & KITES_BACK) + !!(p->um & BOATS_BACK) + !!(p->um & TRAINS_BACK) + !!(p->um & CAKES_BACK);
        milestones((Entry[]){{"Um", p->um & MET_WHATSERNAME},
                             {"Oh!", back == UM_KINDS},
                             {"Giggle", p->um & FOUND_NINTH},
                             {"Nine", p->um & NINTH_UP}});
        if (done)
            label(55, 366, 0, TEAL, bunnySettled(p) ? "Propeller cap   /   Somebody's favorite, found" : "Propeller cap   /   There's something at the back, too");
        else if (back && back < UM_KINDS)
            label(55, 366, 0, MUTED, "%d of 4 remembered    /    Y   Read a hint", back);
        else
            label(55, 366, 0, MUTED, "Nothing you have to fight    /    Y   Read a hint");
    } else if (g->row == Q_TOPSY) {
        milestones((Entry[]){{"Goodbye", p->topsy & MET_OVERHEAD},
                             {"Hello", p->topsy & SAID_HELLO},
                             {"Over", p->topsy & SAW_TOPSIDE},
                             {"Eight", p->topsy & EIGHTH_UP}});
        if (done)
            label(55, 366, 0, TEAL, chandelierSettled(p) ? "Head boot   /   The Chandelier has been asked to dance" : "Head boot   /   There's a ballroom up there, too");
        else
            label(55, 366, 0, MUTED, "Nothing you have to fight    /    Y   Read a hint");
    } else if (g->row == Q_PLAY) {
        milestones((Entry[]){{"Duty", p->playtime & MET_THIMBLE},
                             {"Line", p->playtime & IN_LINE},
                             {"Ding", p->playtime & FOUND_SEVENTH},
                             {"Seven", p->playtime & SEVENTH_UP}});
        if (done)
            label(55, 366, 0, TEAL, windSettled(p) ? "Paper crown   /   The Headwind has calmed down" : "Paper crown   /   Somebody's still shouting");
        else
            label(55, 366, 0, MUTED, "Nothing you have to fight    /    Y   Read a hint");
    } else if (g->row == Q_WAVE) {
        milestones((Entry[]){{"Brolly", p->wave & GOT_BROLLY},
                             {"Tune", p->wave & RAIN_TUNE},
                             {"Light", p->wave & FOUND_SIXTH},
                             {"Six", p->wave & SIXTH_UP}});
        if (done)
            label(55, 366, 0, TEAL, plugSettled(p) ? "Yellow umbrella   /   The Plug feels much better" : "Yellow umbrella   /   Somebody still has hiccups");
        else
            label(55, 366, 0, MUTED, "Nothing you have to fight    /    Y   Read a hint");
    } else if (g->row == Q_TEAPOT) {
        milestones((Entry[]){{"Kettle", p->teapot & KETTLE_ON},
                             {"Rock", p->teapot & SAW_HALFWAY},
                             {"Sheep", p->teapot & SHEEP_HOME},
                             {"Five", p->teapot & FIFTH_UP}});
        if (done)
            label(55, 366, 0, TEAL, "Small tea cozy   /   Best flight, %d of %d rings", bestRings(p), POT_RINGS);
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_STARS) {
        milestones((Entry[]){{"Lamp", p->isles & LIT_HOMEWARD},
                             {"Isle", p->isles & HEARD_COUNT},
                             {"Found", starsFound(p) == HIDING},
                             {"Stars", p->isles & LOOKED_UP}});
        if (done)
            label(55, 366, 0, TEAL, "Star-finder's cape   /   %d games won", gamesWon(p));
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_MEETING) {
        milestones((Entry[]){{"Chairs", p->table & TABLE_SET},
                             {"King", p->table & KING_UP},
                             {"Dawn", p->table & DAWN_CAME},
                             {"Bell", p->table & RANG_HOME}});
        if (done)
            label(55, 366, 0, TEAL, "Dawn coat   /   Hook for a visitor's coat");
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_CITY) {
        milestones((Entry[]){{"Letter", p->city & GAVE_LETTER},
                             {"Voice", p->city & SAME_COUGH},
                             {"Sun", p->city & LID_OPEN},
                             {"Chair", p->city & SAW_THRONE}});
        if (done)
            label(55, 366, 0, TEAL, "Lamplighter's cape   /   One lit window");
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_COAST) {
        milestones((Entry[]){{"Glass", (p->coast & ALL_PIECES) == ALL_PIECES},
                             {"Window", p->coast & WINDOW_WHOLE},
                             {"Sun", p->coast & TURNED_SUN},
                             {"Chair", p->coast & SAW_PICTURE}});
        if (done)
            label(55, 366, 0, TEAL, "Marram's good coat   /   A wonky green window");
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_DEEP) {
        milestones((Entry[]){{"Pans", p->deep & HUNG_PANS},
                             {"Lake", p->deep & LIT_LAKE},
                             {"Letters", p->deep & READ_LETTERS},
                             {"Song", p->deep & SANG_LOW}});
        if (done)
            label(55, 366, 0, TEAL, "Quilted nightcoat   /   A night light");
        else
            label(55, 366, 0, MUTED, "Nothing to fight    /    Y   Read a hint");
    } else if (g->row == Q_TRACKS) {
        milestones((Entry[]){{"Log", p->tracks & READ_GAP},
                             {"Prints", p->tracks & READ_STAIR},
                             {"Family", p->tracks & FOUND_HOLT},
                             {"Dot", p->tracks & JUNIOR}});
        int prints = __builtin_popcount(p->tracks & (READ_POST | READ_BEND | READ_HALL | READ_ROW |
                                                     READ_STAIR));
        if (done)
            label(55, 366, 0, TEAL, "Warden's sash   /   A print for the wall");
        else
            label(55, 366, 0, MUTED, "%d of %d prints read    /    Y   Read a hint", prints,
                  PRINTS_READ);
    } else if (g->row == Q_WATERBELL) {
        milestones((Entry[]){{"Light", p->march & ANSWERED_BLUE},
                             {"Sedge", p->march & MET_SEDGE},
                             {"Bell", p->march & FOUND_BELL},
                             {"Tansy", p->march & CARRIED_WORD}});
        int stairs = !!(p->march & ROW_SET) + !!(p->march & MARKET_SET) + !!(p->march & STREET_SET);
        if (done)
            label(55, 366, 0, TEAL, "Little blue cup   /   A light after dark");
        else
            label(55, 366, 0, MUTED, "%d of %d stairs set    /    Y   Read a hint", stairs, TIDES);
    } else if (g->row == Q_LISTENER) {
        milestones((Entry[]){{"Song", stagCalled(p)},
                             {"Stag", p->listener & WHITE_SKETCH},
                             {"Band", p->listener & BAND_READ},
                             {"Voice", p->listener & WINTER_WORD}});
        label(55, 366, 0, done ? TEAL : MUTED, "%s",
              done ? "Mosscloak   /   Select, then Outfits" : "Watch the woods    /    Y   Hint");
    } else if (g->row == Q_BASKET) {
        milestones((Entry[]){{"Iris", basketKnown(p)},
                             {"Len", spareWool(p) || linedBasket(p)},
                             {"Bed", linedBasket(p)},
                             {"Penny", done}});
        label(55, 366, 0, done ? TEAL : MUTED, "%s",
              done ? "Beetle lantern   /   Cottage loom"
                   : TOUCH_UI ? "Tap Questions during a talk." : "R1   Questions in a talk    /    Y   Hint");
        if (TOUCH_UI && !done) label(-320,426,0,MUTED,"Y   Hint");
    } else if (g->row == Q_AMBER) {
        milestones((Entry[]){{"Fair", p->amber & SAW_FAIR},
                             {"Bridge", p->amber & FAIR_SPAN},
                             {"Penny", p->amber & LED_ACROSS},
                             {"Home", p->amber & AMBER_RETURN}});
        if (p->amber & AMBER_RETURN)
            label(55,366,0,TEAL,"%s",TOUCH_UI ? "Tap the wagon. See Ledger in Pack." :
                                              "A at the wagon     /     Pack   R2   Ledger");
        else if ((p->amber & (SAW_FAIR | FAIR_SPAN)) == SAW_FAIR)
            label(55, 366, 0, MUTED, "West  %d / 7      East  %d / 10     Y   Hint",
                  panTotal(panGoods(p->amber, 0)), panTotal(panGoods(p->amber, 1)));
        else
            label(55, 366, 0, MUTED, "Follow the amber lamps     /     Y   Read a hint");
    } else if (g->row == Q_VESPER) {
        milestones((Entry[]){{"Moon", unbound(p) >= 1},
                             {"Star", unbound(p) >= 2},
                             {"Sun", unbound(p) == FREE_WINGS},
                             {"Well", p->keeper & HEARD_BOTH}});
        label(55, 366, 0, done ? TEAL : MUTED, "%s",
              done ? p->keeper & RAISED_WING ? "The wing is up     /     Heron Mantle"
                                             : "The horn sounds     /     Heron Mantle"
                   : "Three locks     /     Y   Read a hint");
    } else if (g->row == Q_ORBITS) {
        unsigned w = p->skyworks;
        milestones((Entry[]){{"Glass", w & FIRED_GLASS},
                             {"River", w & FIRED_RIVER},
                             {"Smith", w & FIRED_SMITH},
                             {"Lamp", w & FIRED_LAMP}});
        if (w & FIRED_POST)
            label(55, 366, 0, TEAL, "Dragon post     /     All five fires");
        else
            label(55, 366, 0, MUTED, "One hour for five     /     Y   Read a hint");
    } else if (g->row == Q_CART) {
        milestones((Entry[]){{"Cart", p->carriage},
                             {"Birches", p->carriage >= CART_BIRCHES},
                             {"Farm", p->carriage >= CART_DELIVERED},
                             {"Vico", done}});
        label(55, 366, 0, MUTED, "Clean notes    %d / 6    /    Y   Read a hint",
              __builtin_popcount(p->chimes));
    } else if (g->row == Q_TOR) {
        icon(53, 321, 28, done ? I_CHECK : I_PAW, done ? TEAL : GOLD);
        if (done)
            label(88, 325, 0, TEAL, "In the window    /    %s", kinds[lampKind(p)].name);
        else
            label(88, 325, 0, GOLD, "Drawing ready    /    Y at Ivi's to hang it");
        if (done && hasTorTree(p))
            label(55, 366, 0, MUTED, "Tor's tree    /    Cottage shelves");
        else if (done)
            label(55, 366, 0, GOLD, "R1 at Ivi's    /    Did Tor like the light?");
        else
            label(55, 366, 0, MUTED, "One lamp is enough     /     Y   Read a hint");
    } else if (g->row == Q_SHADOW) {
        milestones((Entry[]){{"Shade", p->watch & WATCH_GLASS},
                             {"Press", p->watch & FIVE_STAMPS},
                             {"Forge", p->watch & MOULD_FREE},
                             {"Hall", p->watch & ORDER_STAYED}});
    } else if (g->row == Q_WINGS) {
        milestones((Entry[]){{"Kid", p->sail & HEARD_KID},
                             {"Drum", p->sail & FOUND_REEL},
                             {"Free", p->sail & CUT_LOOSE},
                             {"Call", p->sail & WING_CALL}});
        label(55, 366, 0, MUTED, "%s    /    Y   Read a hint",
              done ? "Sailback passage" : "A wild dragon in the pass");
    } else if (g->row == Q_POTS) {
        milestones((Entry[]){{"Crab", sketched(p, KETTLE_CRAB)},
                             {"Mug", p->borrowers & POT_TAPPED},
                             {"Kiln", potGlaze(p)},
                             {"Light", p->borrowers & HULL_LIT}});
        label(55, 366, 0, MUTED, "New homes   %d / 3    /    Y   Read a hint", tradedPots(p));
    } else if (g->row == Q_TERN) {
        milestones((Entry[]){{"Tern", p->lamps >= TERN_SENT},
                             {"Reeds", p->lamps >= REEDS_LIT},
                             {"Kites", p->lamps >= KITES_LIT},
                             {"Home", p->lamps >= LOFT_LIT}});
        label(55, 366, 0, MUTED, "%s    /    Y   Read a hint",
              done                   ? "A lamp from Bess"
              : p->lamps == LOFT_LIT ? "Find Bess"
                                     : "A path through the mist");
    } else if (g->row == Q_CABLE) {
        milestones((Entry[]){{"Reeds", (p->line & GLASS_WORDS) == GLASS_WORDS},
                             {"Light", p->line & WIRE_LIGHT},
                             {"Brake", p->line & WIRE_BRAKE},
                             {"Post", p->line & WIRE_LETTER}});
        label(55, 366, 0, MUTED, "%s    /    Y   Read a hint",
              done ? "A letter in the floor" : "The copper line");
    } else if (g->row == Q_TABLE) {
        int steps=tableSteps(p);
        milestones((Entry[]){{"Chime",steps&1},{"Handle",steps&2},{"Bowl",steps&4},{"Seat",steps&8}});
        label(55,366,0,MUTED,"%s    /    Y   Read a hint",
              done ? "A place at breakfast" : "A promise to Marn");
    } else if (g->row == Q_SHEEP) {
        int home = inFold(p);
        milestones((Entry[]){{gannetEwes[0].name,home&1},{gannetEwes[1].name,home&2},
                             {gannetEwes[2].name,home&4},{"Len",p->fold&WOOL_GIFT}});
        label(55,366,0,MUTED,"%d of 3 home    /    Y   Read a hint",
              __builtin_popcount((unsigned)home));
    } else if (g->row == Q_GARLAND) {
        static const char *const steps[]={"Mallow","Map","Tree","Jory"};
        const int progress[]={SEEK_HAWK,SEEK_BEECH,VOWS_ALIGHT,FAMILY_RING};
        for(int i=0;i<4;i++) {
            int x=54+i*135;
            bool hot=p->garland>=progress[i];
            icon(x,324,26,hot?I_CHECK:I_BLOOM,hot?TEAL:GOLD);
            label(x+34,326,0,hot?TEAL:MUTED,"%s",steps[i]);
        }
        label(55,366,0,MUTED,"%d of 12 blooms    /    Y   Read a hint",sprigCount(p));
    } else if (g->row == Q_WINDOW) {
        static const char *const names[] = {"Chalk", "Print", "Light"};
        for (int i=0; i<3; ++i) {
            bool got = p->lark & (1<<i);
            int x = 53 + i*168;
            icon(x,323,27,got ? I_CHECK : I_SUN,got ? GOLD : MUTED);
            label(x+34,325,0,got ? TEAL : MUTED,"%s",names[i]);
        }
        label(56,366,0,MUTED,"%d of 3 rings joined    /    Y   Read a hint",litRings(p));
    } else if (g->row == Q_FLEET) {
        bool filled = afloat(p);
        milestones((Entry[]){{"Book", p->fleet & NELL_PLAN}, {"Glass", filled || p->glass},
                             {"Comb", filled || p->honey}, {"Boats", filled}});
        label(56,366,0,MUTED,"%s   /   Y   Read a hint",filled ? "Seven afloat" : "Use supplies in your pack");
    } else if (g->row == Q_WORKS) {
        milestones((Entry[]){{"Water", p->works & RAIN_RUNNING}, {"Post", p->works & POST_DELIVERED},
                             {"Roll", p->works & ROLL_READ}, {"Flow", p->works & MILL_FLOW}});
        label(56,366,0,MUTED,"%s   /   Y   Read a hint",p->works&PURL_FREE ? "Purl is free" : "Tracks by the lock");
    } else if (g->row == Q_VANISHED) {
        static const char *const clues[] = {"Name","Glass","Water","Tower"};
        int facts = roadClues(p);
        for (int i = 0; i < COUNT(clues); i++) {
            int x = 53 + i * 133;
            bool yes = facts & (1 << i);
            icon(x, 323, 27, yes ? I_CHECK : I_BOOK, yes ? GOLD : MUTED);
            label(x+34,325,0,yes?TEAL:MUTED,"%s",clues[i]);
        }
        label(56, 366, 0, MUTED, "%d of 3 lamps lit     /     Y   Read a hint",
              __builtin_popcount(p->towpath & TOWPATH_LIT));
    } else if (g->row == Q_PETALS || g->row == Q_ROOTS) {
        bool roots = g->row == Q_ROOTS;
        for (int i = 0; i < (roots ? 4 : 3); i++) {
            bool lit = (roots ? p->windows : p->petals) & (1 << i);
            int x = 52 + i * (roots ? 131 : 170);
            bool star = roots && (p->lanterns & (1 << i));
            icon(x, 323, 27,
                 star    ? I_SPARK
                 : lit   ? I_CHECK
                 : roots ? I_LAMP
                         : I_BLOOM,
                 lit ? GOLD : MUTED);
            if (roots)
                label(x + 34, 325, 0, lit ? TEAL : MUTED, "Door %d", i + 1);
            else
                label(x + 32, 325, 0, lit ? TEAL : MUTED, "%s", windFlowers[i].name);
        }
        label(56, 366, 0, MUTED, "Y    Read a hint");
    } else if (g->row == Q_QUILT) {
        icon(54, 330, 29, I_PEOPLE, TEAL);
        label(95, 333, 0, CREAM, "%d of %d voices    /    %d stories", storyCount(heard(p)),
              PATCHES, storyCount(p->nightTales) + storyCount(p->dawnTales));
        label(56, 366, 0, MUTED, "Y    Read a hint");
    } else if (g->row == Q_SIGNALS) {
        for (int i = 0; i < SIGNALS; i++) {
            int x = 51 + 177 * i;
            bool lit = p->signals & signals[i].bit;
            icon(x, 320, 24, lit ? I_CHECK : I_BOW, lit ? TEAL : GOLD);
            label(x + 31, 322, 0, lit ? TEAL : MUTED, "%s",
                  i == 0   ? "West road"
                  : i == 1 ? "Orchard"
                           : "Falls");
        }
        label(56, 366, 0, MUTED, "Y    Read a hint");
    } else if (g->row == Q_RIDE && p->bestLap) {
        icon(54, 339, 25, I_CROWN, GOLD);
        label(89, 340, 0, CREAM, "Best lap    %.2fs     Y    Hint", p->bestLap / 60.f);
    } else {
        icon(54, 339, 25, I_BOOK, MUTED);
        label(89, 340, 0, MUTED, "Y    Read a hint");
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const char *extra = !done ? "Track quest" : rumor ? (g->hint==2 ? "Put away" : "Loose page") :
                            nextQuest(p,g->row)>=0 ? "Next open quest" : "Explore";
        if (g->hint) label(-320,417,0,CREAM,"Y  Hide hint");
        label(-320,417,0,CREAM,"A  Map   X  %s   START  World   B  Close",extra);
        return;
    }
#endif
    label(-320, 417, 0, CREAM, !done ? "A   My map      X   Track quest      B   Close"
                                   : rumor ? (g->hint==2 ? "A   Map        X   Put away        B   Close"
                                                        : "A   Map        X   Loose page        B   Close")
                                   : nextQuest(p, g->row) >= 0
                                       ? "A  Map    X  Next open quest    START  World    B  Close"
                                       : "A   Map        X   Explore        B   Close");
}

static void pack(Game *g) {
    Save *p = &g->p;
    icon(51, 101, 25, I_HEART, RUST);
    label(82, 102, 0, CREAM, "%d / 100", p->hp);
    icon(222, 101, 25, I_CROWN, GOLD);
    label(253, 102, 0, CREAM, "Lv %d    %d XP", travelerLevel(p), p->xp);
    icon(454, 101, 25, I_COIN, GOLD);
    label(486, 102, 0, CREAM, "%d", p->gold);
    rect(49, 139, 542, 1, MUTED, 110);
    icon(295, 178, 50, I_BLADE, GOLD);
    label(-320, 242, 0, CREAM, "Talla keeps spare gear by the forge.");
    rect(49, 324, 542, 1, MUTED, 110);
    icon(52, 342, 25, I_TEA, RUST);
    label(84, 343, 0, CREAM, "Tea   %d", p->tea);
    icon(204, 342, 25, I_BLOOM, TEAL);
    label(236, 343, 0, CREAM, "Blooms   %d", p->herbs);
    icon(399, 342, 25, I_FISH, 0x8bddfc);
    label(431, 343, 0, CREAM, "Trout   %d", p->fish);
    int quick = quickItem(p);
    label(53, 376, 0, MUTED, TOUCH_UI ? "Quick   %s   x%d" : "Down   %s   x%d", item(quick)->name, stock(p, quick));
    label(-320, 417, 0, CREAM, "%s",
          p->amber & AMBER_RETURN ? "Y  Supplies    L2  Money    R2  Ledger    B  Close"
                                  : "Y  Supplies     L2  Money     B  Close");
}

static void skills(Game *g) {
    const Save *p = &g->p;
    // Three trades join the six skills once somebody's been to the club.
    bool club = p->club & IN_CLUB;
    int all = SKILL_COUNT + (club ? TRADES : 0), pitch = club ? 26 : 38, tall = club ? 25 : 34, top = club ? 90 : 93, in = club ? 0 : 5;
    int first = 0, visible = all;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        top = 79;
        visible = dfPanelRows(247,all);
        first = touchList(g->row,all,visible,g->row-visible/2);
        appleDisplay.list.pitch = pitch = 247/visible;
        in = (pitch-24)/2;
        tall = pitch-2;
        dfPanelTrack(602,top,pitch*visible,first,all,visible);
    }
#endif
    for (int i = first; i < first+visible; i++) {
        int y = top + pitch * (i-first), trade = i - SKILL_COUNT;
        touchRegion(48, y, 544, pitch, i, 0, 0);
        touchName(trade < 0 ? disciplines[i].name : tradeName(trade));
        int n = trade < 0 ? training(p, i) : marksIn(p, trade), level = trade < 0 ? rank(p, i) : tradeRank(p, trade);
        int next = nextRank(level);
        if (i == g->row)
            rect(48, y, 544, tall, SELECTED, 255);
        icon(53, y + (TOUCH_UI ? in-2 : club ? 1 : 3), !TOUCH_UI && club ? 23 : 28, trade < 0 ? i : trade == GROWING ? I_LEAF : trade == KNOCKING ? I_HAMMER : I_PAW, GOLD);
        label(91, y + in, 0, CREAM, "%s", trade < 0 ? disciplines[i].name : tradeName(trade));
        if (trade < 0 && bears(p, marks[i].id))
            icon(203, y + in + 1, 22, p->sunMark == marks[i].id ? I_SUN : I_MOON, TEAL);
        label(231, y + in, 0, GOLD, "Rank %d", level);
        for (int j = 0; j < 5; j++)
            rect(319 + j * 27, y + in + 8, 23, 8, j < level ? GOLD : 0x49556a, 255);
        if (next)
            label(472, y + in, 0, TEAL, "%d / %d", n, next);
        else
            label(472, y + in, 0, TEAL, "Master");
    }
    if (g->row >= SKILL_COUNT) {
        static const char *const does[TRADES] = {"Pick more at ranks 2 and 4", "One more knock at ranks 2 and 4", "See prints from further away"};
        static const char *const how[TRADES] = {"Plant, water and pick at the Muddy Knees Club.", "Knock on rocks with a blue seam.", "Follow fresh prints. Pick the right feet."};
        label(54, 336, 0, GOLD, "%s", does[g->row - SKILL_COUNT]);
        label(54, 371, 0, CREAM, "%s", how[g->row - SKILL_COUNT]);
        label(-320, 417, 0, CREAM, "%s", p->school & MET_CRESS ? "A  Club   X  Bestiary   L2  Magic   B  Close" : "A   Club book       X   Bestiary       B   Close");
        return;
    }
    const Discipline *d = disciplines + g->row;
    label(54, 336, 0, GOLD, "%s", d->effect);
    char clasp[64];
    const char *practice = d->practice;
    if (g->row == DEFENSE && (p->court & SENT_WORD))
        practice = "Rose crown   /   A perfect guard heals you a little.";
    else if (g->row == DEFENSE && keepsake(p, RATTLEBRIAR))
        practice = "Boot rattle   /   Dodging costs a third less stamina.";
    else if (g->row == BLADES && keepsake(p, LONG_TOM))
        practice = "Tom's trick   /   Heavy blows land a fifth harder.";
    else if (g->row == SORCERY && keepsake(p, LAMPWICK))
        practice = "Cold wick   /   Frost only costs 9 mana.";
    else if (g->row == DEFENSE && (p->briar & BRAMBLE_STEP))
        practice = "Bramble step   /   A close dodge snags whoever swung.";
    else if (g->row == SORCERY && knowsLull(p) && g->tick / 240 % 2)
        practice = "Dot's song   /   L1 and A, when a foe is tired.";
    else if (g->row == SORCERY && (p->deep & KNOWS_GLOW))
        practice = TOUCH_UI ? (knowsFrost(p) ? "Frost slows a foe. Glow dazzles it." :
                                               "Glow dazzles nearby foes.") :
                   knowsFrost(p) ? "L1 + A   Frost slows a foe      L1 + Y   Glow dazzles it"
                                 : "L1 + Y   Glow dazzles nearby foes.";
    else if (g->row == SORCERY && knowsFrost(p))
        practice = "Frost   /   L1 and A slows a foe. Then hit it hard.";
    else if (g->row == DEFENSE && (p->crypt & TIDE_CLASP)) {
        snprintf(clasp, sizeof clasp, "Tide clasp   /   Block a light hit for %d stamina.", guardCost(p));
        practice = clasp;
    } else if (g->row == DEFENSE && (p->knock & RETURN_WIRE))
        practice = hasBrace(p) ? "Perfect guard +24 stamina    Dodge a hit +15 mana"
                               : "Return wire   /   Dodge a hit for 15 mana.";
    else if (g->row == DEFENSE && hasBrace(p))
        practice = "Kite strap   /   Perfect guard restores 24 stamina.";
    else if (g->row == BLADES)
        practice = rank(p, BLADES) >= 2 ? "Sunwheel   /   Sunsteel + L1 and X"
                                        : "Land sword hits. Rank 2 unlocks Sunwheel.";
    else if (g->row == SORCERY && rank(p, SORCERY) >= 2)
        practice = "Starweave   /   Staff + L1 and X links nearby foes.";
    else if (g->row == ARCHERY && rank(p, ARCHERY) >= 2)
        practice = "Pierce   /   A full Sunstring hits twice in a line.";
    label(54, 371, 0, CREAM, "%s", practice);
    label(-320, 417, 0, CREAM, "%s",
          p->school & MET_CRESS ? (keepsakes(p) ? "A  Marks   X  Book   Y  Keepsakes   L2  Magic   B  Close"
                                               : "A  Sunmarks   X  Bestiary   L2  Magic   B  Close") :
          keepsakes(p) ? "A  Sunmarks    X  Bestiary    Y  Keepsakes    B  Close"
                       : "A   Sunmarks       X   Bestiary       B   Close");
}

static int mx(float x) {
    return 201 + (int)roundf(x * 2.55f);
}
static int my(float z) {
    return 240 - (int)roundf((z - 25) * 2.55f);
}
static int roadX(float x) {
    return 36 + (int)roundf((x + 36) * 330 / 520);
}
static int roadY(float z) {
    return 75 + (int)roundf((196 - z) * 330 / 520);
}
static void roadChart(const Save *p) {
    atlasWindow(36, 75, 330, -36, 196, 520);
    // Ink only the track we've ridden. Keep the whole route in sight,
    // including both ends of the free passage.
    float end = cartStop(p->carriage >= CART_DELIVERED ? CART_LOW
                         : p->carriage >= CART_BIRCHES ? CART_MID
                                                       : CART_HIGH);
    for (int edge = 1; edge >= 0; edge--)
        for (float d = 0; d < end; d += 1.5f) {
            Point a = cartRoad(d);
            int w = 1 + edge;
            rect(roadX(a.x) - w, roadY(a.z) - w, 2 * w + 1, 2 * w + 1, edge ? INK : GOLD, 255);
        }
    for (int i = CART_HIGH; i <= CART_LOW; i++) {
        if (p->carriage <= (unsigned)(i - CART_HIGH))
            break;
        int x = roadX(sites[i].x), y = roadY(sites[i].z);
        disc(x, y, 9, INK);
        icon(x - 8, y - 8, 16, I_BELL, TEAL);
    }
    rect(48, roadY(0) - 39, 135, 27, INK, 196);
    label(56, roadY(0) - 37, 0, CREAM, "Brindlewick");
    rect(228, roadY(-34) - 57, 126, 27, INK, 196);
    label(235, roadY(-34) - 55, 0, CREAM, "Last Watch");
}
static void townBook(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfPeoplePanel(g);
        return;
    }
#endif
    const Save *p=&g->p;
    static const int symbols[] = {I_BELL,I_HAMMER,I_TEA,I_COIN,I_PAW,I_BOOK,I_MOON,I_SHIELD,I_BLOOM,I_COMPASS};
    int minute=localMinute(p);
    panel(20,16,600,448);
    icon(39,34,32,I_PEOPLE,TEAL);
    label(81,27,1,GOLD,"People of Hearthvale");
    label(515,39,0,CREAM,"%02d:%02d",minute/60,minute%60);
    const int count=townSize(p);
    int first = g->row < 12 ? 0 : count - 12;
    if (count > 12)
        label(411, 39, 0, MUTED, "%d / %d", g->row + 1, count);
    for (int i = first; i < count && i < first + 12; i++) {
        int id=residentAt(p,i), k=actorIndex(id);
        int y = 76 + 28 * (i - first);
        touchRegion(37, y, 566, 28, i, 0, 0);
        Site s=liveSite(g,id);
        touchName(s.name);
        bool hot=i==g->row;
        rect(37,y,566,27,hot?SELECTED: i%2?0x202d44:0x1c2940,255);
        icon(42, y + 2, 23,
             id == EDA    ? I_HAMMER
             : id == JORY ? I_FISH
             : id == KIT  ? I_LEAF
             : id == BESS ? I_LAMP
                          : symbols[id],
             hot ? GOLD : TEAL);
        label(76,y+4,0,hot?GOLD:CREAM,"%s",s.name);
        label(304,y+4,0,g->folk[k].moving?GOLD:TEAL,"%s",stationName(g,id));
        label(-565,y+4,0,CREAM,"%.0f m",dist(p->x-s.x,p->z-s.z));
    }
    label(-320,421,0,CREAM,"Up / Down   Choose      A   Find      B   Map");
}

// The Found Places list can now lead outside the Brindlewick inset.
// Always reproject the pins and the player's arrow along with the map.
static int ledgeX(float x) {
    return 201 + (int)roundf((x - 345) * 1.875f);
}
static int ledgeY(float z) {
    return 240 - (int)roundf((z + 52) * 1.875f);
}
static int wardX(float x) {
    return 201 + (int)roundf((x - 440) * 3.3f);
}
static int wardY(float z) {
    return 240 - (int)roundf((z + 34) * 3.3f);
}
static void valleyMap(Game *g) {
    const Save *p = &g->p;
#if defined(__APPLE__)
    if (TOUCH_UI) dfPanelPaper(640);
    else
#endif
    panel(17, 16, 606, 448);
    int area = chartArea(p);
    int total = discovered(p), selected = mapLandmark(p, g->row), spot = mapSpot(g, g->row);
    bool look = g->far.look;
    bool ox = selected >= 0 && landmarks[selected].site >= CART_HIGH &&
              landmarks[selected].site <= CART_LOW;
    bool ward = selected >= 0 && landmarks[selected].site >= HALL_DOOR &&
                landmarks[selected].site <= MESS_DOOR;
    bool pass = selected >= 0 &&
                (landmarks[selected].site == HIGH_CALL || landmarks[selected].site == LOW_CALL);
    label(41, 33, 1, GOLD, "%s",
          ox              ? "Ox road"
          : ward          ? "Last Watch"
          : pass          ? "Laurel Stair"
          : area == FIELD ? "Brindlewick"
                          : places[area].name);
    label(370, 40, 0, TEAL, "%d / %d places found", total, chartSize(area));
    rect(36, 75, 330, 330, 0x283e45, 255);
    if (ox)
        roadChart(p);
    else if (ward) {
        atlasWindow(36, 75, 330, 390, 16, 100);
        for (int i = HALL_DOOR; i <= MESS_DOOR; i++) {
            int x = wardX(sites[i].x), y = wardY(sites[i].z);
            disc(x, y, 11, INK);
            icon(x - 10, y - 10, 20, (int[]){I_SUN, I_BOOK, I_HAMMER, I_TEA}[i - HALL_DOOR], CREAM);
        }
    } else if (pass) {
        atlasWindow(36, 75, 330, 257, 36, 176);
        skyRoadLine(ledgeX, ledgeY);
    } else if (area == FIELD) {
        // This inset and the four waypoint scales use one survey.
        float half = 165 / 2.55f;
        atlasWindow(36, 75, 330, -half, 25 + half, 2 * half);
    } else
        for (int y = -59; y <= 59; y++) {
            int w = (int)sqrtf(59 * 59 - y * y);
            rect(mx(-w), my(y + 25) - 1, 2 * (mx(w) - mx(0)) + 1, 3, 0x41665b, 255);
        }
    for (int j = 0; !ox && !pass && !ward && j < grove(area)->count; j += 3) {
        Tree t = grove(area)->trees[j];
        if (t.kind == 4 || dist(t.x, t.z - 25) > 58)
            continue;
        int x = mx(t.x), y = my(t.z);
        rect(x - 2, y - 3, 4, 6, 0x223f3d, 150);
        rect(x - 1, y - 5, 2, 2, 0x223f3d, 150);
    }
    for (int i = 0; area != FIELD && i < ntrails; i++) {
        const Trail *t = trails + i;
        if (t->area != area)
            continue;
        for (int j = 1; j < t->n; ++j) {
            Point a = t->points[j - 1], b = t->points[j];
            Color paint = area == BLACKROOT ? (streetLit(p, a, b) ? GOLD : 0xa48c90) : 0xf0cc8e;
            int n = 1 + (int)(dist(b.x - a.x, b.z - a.z) * 1.371f);
            for (int k = 0; k <= n; ++k)
                rect(mx(a.x + (b.x - a.x) * k / n) - 2, my(a.z + (b.z - a.z) * k / n) - 2, 4, 4,
                     paint, 255);
        }
    }
    if (area == FIELD) {
        for (int k = 0; k < MAP_FLAGS; k++) {
            MapFlag m = p->flagsOnMap[k];
            int x = ox     ? roadX(m.x)
                    : ward ? wardX(m.x)
                    : pass ? ledgeX(m.x)
                           : mx(m.x),
                y = ox     ? roadY(m.z)
                    : ward ? wardY(m.z)
                    : pass ? ledgeY(m.z)
                           : my(m.z);
            if (m.set && x >= 41 && x < 344 && y >= 94 && y < 399)
                flagSymbol(k, x, y, 8);
        }
        rect(41, 81, 23, 25, INK, 218);
    } else if (area == WINDMERE) {
        for (int k = -18; k <= 18; k++) {
            float w = 28 * sqrtf(1 - k * k / 324.f);
            rect(mx(-10) - w, my(-10) + k, 2 * w + 1, 2, 0x529daa, 255);
        }
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 5; j++)
                rect(mx(15 + 5 * i) - 3, my(20 + j * 6 + (j > 2 ? 3 : 0)) - 3, 6, 6, 0xc6ce64, 255);
        rect(mx(-16) - 9, my(21) - 8, 18, 16, 0xb57549, 255);
        rect(mx(-16) - 7, my(21) - 3, 14, 3, CREAM, 255);
        rect(mx(-16) - 1, my(21) - 7, 3, 13, CREAM, 255);
    } else if (area == BLACKROOT) {
        if (p->secondFire)
            for (int i = 0; i < PETALS; i++) {
                const WindFlower *f = windFlowers + i;
                int x = mx(f->bud.x), y = my(f->bud.z);
                disc(x, y, 8, INK);
                icon(x - 9, y - 9, 18, p->petals & f->bit ? I_CHECK : I_BLOOM, f->ink);
            }
        for (int i = 0; i < nelders; i++) {
            const GreatTree *e = elders + i;
            int x = mx(e->at.x), y = my(e->at.z), r = (int)(e->radius * 2.61f);
            disc(x, y, r, 0x294155);
            disc(x, y, r - 2, e->door == OLD_TREE ? 0x41c1af : 0x2f9980);
            if (e->door >= 0) {
                bool burning = e->door == OLD_TREE ? p->secondFire
                                                   : (p->windows & (1 << (e->door - BAKER))) != 0;
                disc(x, y, r / 2, burning ? GOLD : 0x60435b);
                if (e->door != OLD_TREE)
                    label(-x, y - 10, 0, burning ? INK : CREAM, "%d", 1 + e->door - BAKER);
            }
        }
    } else if (area == SPINE) {
        rect(mx(-14), my(40), 76, 76, 0x5fb9d2, 255);
        for (int i = 0; i < ICE_CELLS; i++)
            if (icePillar(i)) {
                Point h = iceCenter(i);
                rect(mx(h.x) - 3, my(h.z) - 2, 6, 6, 0x334661, 255);
            }
        rect(mx(0) - 11, my(66), 22, 16, 0xdb7055, 255);
        rect(mx(0) - 5, my(63), 10, 5, CREAM, 255);
        rect(mx(-8) - 8, my(-3), 16, 13, 0xdb7055, 255);
        rect(mx(25) - 8, my(6), 16, 13, 0x8ebfd6, 255);
    } else if (area == BELLBOUGH) {
        // Show the walkable banks at both ends of Chime Cut, the bridge
        // and all four open doorways in the trunk. Leave hidden sites out.
        int x = mx(0), y = my(TREE_COURT_Z);
        rect(mx(-28), my(CUT_NORTH), mx(28) - mx(-28), my(CUT_SOUTH) - my(CUT_NORTH), 0x233e55,
             255);
        rect(mx(-24), my(51), mx(24) - mx(-24), my(41) - my(51), 0x457c96, 255);
        for (int i = 0; i < 2; i++)
            rect(x + (i ? 4 : -6), my(56), 2, my(36) - my(56), INK, 230);
        for (int i = 0; i < 13; i++)
            rect(x - 4, my(56) + i * 4, 8, 3, 0xe7b872, 255);
        disc(x, y, 30, 0x372c3b);
        disc(x, y, 27, 0x965754);
        disc(x, y, 23, 0x326b69);
        rect(x - 4, y - 30, 8, 60, 0xf0cc8e, 255);
        rect(x - 30, y - 4, 60, 8, 0xf0cc8e, 255);
    } else if (area == MARCH) {
        // Streets, houses and boats. Stairs show solid once they can be walked.
        rect(mx(-60), my(84), mx(60) - mx(-60), my(-34) - my(84), 0x3f8a97, 255);
        for (float wx = -58; wx < 58; wx += 1.5f)
            for (float wz = -30; wz < 82; wz += 1.5f) {
                int gap = gapAt(wx, wz, 0);
                if (marchStreet(wx, wz) > -.3f && (gap < 0 || (p->march & (ROW_SET << gap))))
                    rect(mx(wx) - 1, my(wz) - 1, 4, 4, gap < 0 ? 0xe2cfa6 : 0xe59d5c, 255);
                else if (gap >= 0 && ((int)(wx + wz) & 3) == 0)
                    rect(mx(wx) - 1, my(wz) - 1, 3, 3, INK, 200);
            }
        for (int i = 0; i < nMarchHouses; i++) {
            const House *h = marchHouses + i;
            rect(mx(h->x - h->w), my(h->z + h->d), mx(h->x + h->w) - mx(h->x - h->w),
                 my(h->z - h->d) - my(h->z + h->d), i % 2 ? 0xa3594a : 0x3d6480, 255);
        }
        if (p->march & FOUND_BELL)
            icon(mx(25) - 10, my(56.6f) - 10, 20, I_BELL, 0x35685f);
    } else if (area == BELLWATER) {
        rect(mx(-4), my(62), 22, 235, 0x4eafc4, 255);
        rect(mx(-6), my(14), 32, 10, 0xf1b55e, 255);
        rect(mx(5), my(32), 21, 23, 0xb36c41, 255);
        rect(mx(5), my(32), 21, 6, 0xc3b08a, 255);
        for (int i = -8; i < 9; i++)
            rect(mx(i * 3) - 3, my(62) - i % 3, 7, 8, 0x738697, 255);
        rect(mx(-4), my(62), 21, 10, 0x91f8ef, 255);
        rect(mx(13.5f), my(6.5f), mx(21.5f) - mx(13.5f), my(.5f) - my(6.5f), 0x4a5876, 255);
        icon((mx(13.5f) + mx(21.5f)) / 2 - 8, (my(6.5f) + my(.5f)) / 2 - 8, 16, I_HOME, p->inn & OWN_INN ? GOLD : CREAM);
    }
    if(selected<0 && spot<0 && !look && outside(p->area)) mapTrail(g,mx,my,true);
    for (int i = 0; i < nlandmarks; i++)
        if (visibleMark(p, i)) {
            const Site *site = sites+landmarks[i].site;
            if (ox || pass || ward || (!landmarks[i].flag && p->area != BLACKROOT))
                continue;
            int x = mx(site->x), y = my(site->z);
            rect(x - 4, y - 4, 9, 9, INK, 255);
            rect(x - 2, y - 2, 5, 5, GOLD, 255);
        }
    if (area == BELLBOUGH && thursdaySite(p, TIN_ECHO) && midwayTown(p) == AT_TWILLS) {
        int x = mx(sites[TIN_ECHO].x), y = my(sites[TIN_ECHO].z);
        icon(x - 10, y - 19, 20, I_FISH, INK);
        icon(x - 8, y - 17, 16, I_FISH, GOLD);
    }
    if (selected < 0 && p->area == BLACKROOT) { // Danger is marked before anybody walks into it.
        int x = mx(sites[BRIAR_GATE].x), y = my(sites[BRIAR_GATE].z);
        rect(x - 9, y - 9, 19, 19, INK, 255);
        rect(x - 7, y - 7, 15, 15, 0xc4473a, 255);
        rect(x - 1, y - 5, 3, 7, CREAM, 255);
        rect(x - 1, y + 4, 3, 2, CREAM, 255);
    }
    // A little light nobody has found yet, or the hill they've all gone to.
    for (int i = 0; i <= LIGHTS && p->again && selected < 0 && !ox && !ward && !pass; i++) {
        const Site *s = sites + DAWN_LIGHT + i;
        if (s->area != p->area || !againOpen(p, DAWN_LIGHT + i))
            continue;
        float dx = s->x, dz = s->z - 25, d = dist(dx, dz);
        if (p->area == FIELD && d > 57) { // Off the paper. Point the way from the edge.
            dx *= 57 / d;
            dz *= 57 / d;
        }
        rect(mx(dx) - 12, my(dz + 25) - 12, 24, 24, INK, 255);
        icon(mx(dx) - 10, my(dz + 25) - 10, 20, I_SUN, GOLD);
    }
    // The nearest thing to a sit down, for anybody who's still counting
    for (int i = 0; i < CHAIRS && selected < 0 && !ox && !ward && !pass; i++) {
        const Site *s = sites + VISITOR_CHAIR + i;
        if (s->area != p->area || !chairOut(p, i) || chairTried(p, i))
            continue;
        float dx = s->x, dz = s->z - 25, d = dist(dx, dz);
        if (p->area == FIELD && d > 57) {
            dx *= 57 / d;
            dz *= 57 / d;
        }
        rect(mx(dx) - 10, my(dz + 25) - 10, 20, 20, INK, 255);
        icon(mx(dx) - 8, my(dz + 25) - 8, 16, I_HOME, GOLD);
    }
    for (int i = 0; i <= OUTING && selected < 0 && !ox && !ward && !pass; i++) { // Whoever's down for the day
        const Site *s = sites + DAY_OUT + i;
        if (s->area != p->area || !siteStands(g, DAY_OUT + i) || (i < OUTING ? outMet(p, i) : supperHad(p)))
            continue;
        float dx = s->x, dz = s->z - 25, d = dist(dx, dz);
        if (p->area == FIELD && d > 57) {
            dx *= 57 / d;
            dz *= 57 / d;
        }
        rect(mx(dx) - 10, my(dz + 25) - 10, 20, 20, INK, 255);
        icon(mx(dx) - 8, my(dz + 25) - 8, 16, I_PEOPLE, GOLD);
    }
    label(47, 82, 0, CREAM, "N");
#if defined(__APPLE__)
    if (TOUCH_UI) dfLocalPoints(g,ox ? roadX : ward ? wardX : pass ? ledgeX : mx,
                                  ox ? roadY : ward ? wardY : pass ? ledgeY : my);
#endif
    if (!look && outside(p->area) &&
        (p->area != FIELD || (ox     ? (p->x > -11 && p->x < 459 && p->z > -299 && p->z < 171)
                              : ward ? (fabsf(p->x - 440) < 45 && fabsf(p->z + 34) < 45)
                              : pass ? dist(p->x - 345, p->z + 52) < 78
                                     : dist(p->x, p->z - 25) < 61))) {
        int x = ox     ? roadX(p->x)
                : ward ? wardX(p->x)
                : pass ? ledgeX(p->x)
                       : mx(p->x),
            y = ox     ? roadY(p->z)
                : ward ? wardY(p->z)
                : pass ? ledgeY(p->z)
                       : my(p->z);
        for (int i = 0; i <= 13; i++)
            rect(x - 1 + sinf(p->yaw) * i, y - 1 - cosf(p->yaw) * i, 3, 3, CREAM, 255);
        rect(x - 5, y - 5, 11, 11, INK, 255);
        rect(x - 3, y - 3, 7, 7, 0xffffff, 255);
        if (!look) touchLocation(x,y,TOUCH_MARK);
    }
    if (spot >= 0) {
        Site s = liveSite(g, spot);
        spotCard(g, spot, mx(s.x), my(s.z), 383, 96);
        return;
    }
    if (selected >= 0) {
        const Landmark *l = landmarks + selected;
        const Site *s = sites+l->site;
        if (ox)
            icon(roadX(s->x) - 14, roadY(s->z) - 34, 28, I_PIN, GOLD);
        else if (ward)
            icon(wardX(s->x) - 14, wardY(s->z) - 35, 28, I_PIN, GOLD);
        else if (pass)
            icon(ledgeX(s->x) - 14, ledgeY(s->z) - 34, 28, I_PIN, GOLD);
        else
            icon(mx(s->x) - 14, my(s->z) - 26, 28, I_PIN, GOLD);
        label(383, 96, 0, GOLD, "%s", l->name);
        const char *detail = l->description;
        if (l->site == BREAD_ROOT && (p->listener & WINTER_WORD))
            detail = "The white stag rests here. Press A by the hollow to hear the voice again.";
        if (ox && p->carriage == CART_OPEN && l->site != CART_MID)
            detail = l->site == CART_LOW ? "At the red cart press X for a free ride to the fort."
                                         : "A to drive. X for a free ride to Gannet Farm.";
#if defined(__APPLE__)
        if (TOUCH_UI) {
            char line[512];
            touchWording(detail,line,sizeof line);
            dfPanelWrap(383,132,222,p->area==FIELD && !look ? 5 : 8,line,CREAM);
            snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s",l->name,line);
            appleDisplay.readingFrame=(DFPrompt){383,96,222,p->area==FIELD && !look ? 167 : 238};
        } else
#endif
        paragraph(detail, 383, 149, 215, CREAM);
    } else if (look) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            const char *name = places[p->area].name, *body = farStops[farStopOf(p->area)].words;
            int y = dfPanelWrap(383,96,222,2,name,GOLD);
            dfPanelWrap(383,y+9,222,7,body,CREAM);
            snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s",name,body);
            appleDisplay.readingFrame=(DFPrompt){383,96,222,245};
            dfLocalActions(g,false);
            return;
        }
#endif
        paragraph(places[p->area].name, 383, 96, 215, GOLD);
        paragraph(farStops[farStopOf(p->area)].words, 383, 136, 215, CREAM);
    } else if (!g->pin && completed(p, p->tracked) && nextStory(p, 0) >= 0) {
        int next = nextStory(p, 0);
        label(383, 96, 0, GOLD, journalRow(p, next) >= 0 ? "In your book" : "On the notice board");
        paragraph(questTitle(next), 383, 136, 215, CREAM);
    } else {
        label(383, 96, 0, GOLD, g->pin ? "Pinned route"
                                          : completed(p,p->tracked) ? "Finished" : "Quest route");
        int bottom = paragraph(mapGoal(g), 383, 136, 215, CREAM);
        Point pt;
        if (outside(p->area) && destination(g,&pt)) {
            if (p->area!=FIELD || dist(pt.x,pt.z-25)<61)
                icon(mx(pt.x) - 14, my(pt.z) - 26, 28, I_PIN, TEAL);
            if (!TOUCH_UI && p->area == FIELD && bottom < 230)
                label(383, 229, 0, GOLD, "L2   Show route");
        }
    }
    if (p->area == FIELD && !look) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            Point at;
            dfMapButtons(g,false,selected>=0,selected<0 && destination(g,&at));
            return;
        }
#endif
        label(383, 260, 0, TEAL, "X   Regions");
        label(383, 288, 0, TEAL, "Y   People");
        label(383, 316, 0, GOLD, "R2   Waypoints");
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (!look) label(383,347,0,MUTED,"%s",outside(p->area) ? "White   You" : "Indoors");
        dfLocalActions(g,selected>=0);
        return;
    }
#endif
    if (p->area != FIELD && !look)
        label(383, 316, 0, MUTED, "%s", !outside(p->area) ? "Indoors" : "White   You");
    label(383, 342, 0, TEAL, "Up / Down   Browse");
    if (p->area == FIELD && !look)
        label(383, 370, 0, GOLD, "Left / Right   Places");
    label(-320, 420, 0, CREAM, "%s",
          look ? (selected >= 0 ? "L1 / R1   Places       A   Pin this spot       B   World"
                                : "L1 / R1   Places       A   Choose area       B   World")
          : selected >= 0 ? "A  Mark this place      B  Journal      START  World"
                        : mapAction(g));
}

static void disc(int x, int y, int r, Color c) {
    for (int i = -r; i <= r; i++) {
        int w = (int)sqrtf((float)(r * r - i * i));
        rect(x - w, y + i, 2 * w + 1, 1, c, 255);
    }
}
static void watchMap(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) dfPanelPaper(640);
    else
#endif
    panel(17, 16, 606, 448);
    label(41, 33, 1, GOLD, "The High Watch");
    label(411, 40, 0, TEAL, "Brindlewick");
    rect(36, 75, 330, 330, 0x283e56, 255);
    disc(201, 240, 146, 0x89757a);
    disc(201, 240, 139, 0x504255);
    disc(201, 219, 70, GOLD);
    disc(201, 219, 66, 0x88543e);
    label(47, 82, 0, CREAM, "N");
    icon(187, 205, 28, I_SHIELD, GOLD);
    icon(187, 356, 28, I_HOME, RUST);
    icon(125, 311, 28, I_SUN, TEAL);
    icon(281, 333, 28, I_CROWN, CREAM);
    int x = 201 + 14 * g->p.x, y = 240 - 14 * g->p.z;
    for (int i = 0; i <= 15; i++)
        rect(x - 1 + sinf(g->p.yaw) * i, y - 1 - cosf(g->p.yaw) * i, 3, 3, CREAM, 255);
    disc(x, y, 6, INK);
    disc(x, y, 4, CREAM);
    for (int i = 0; i < 4; i++) {
        int ids[] = {I_SHIELD, I_SUN, I_HOME, I_CROWN};
        Color c[] = {GOLD, TEAL, RUST, CREAM};
        const char *name[] = {"Captain Clack", "Hourglass", "Stairs", "Tin Parade"};
        icon(380, 91 + i * 42, 28, ids[i], c[i]);
        label(416, 93 + i * 42, 0, c[i], "%s", name[i]);
    }
    label(384, 257, 0, CREAM, "White   You");
    paragraph("Fire your bow outside the gold ring.", 384, 288, 215, MUTED);
    if (g->p.bestBout)
        label(384, 373, 0, TEAL, "Best    %.2f s", g->p.bestBout * DT);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfLocalActions(g,false);
        return;
    }
#endif
    label(-320, 420, 0, CREAM, "%s", g->pin ? mapAction(g) : "A   Continue        B   Journal");
}

static void localMap(Game *g) {
    if (g->p.area == KITE_SEA)
        skyMap(g);
    else if (g->p.area == TRAINING)
        watchMap(g);
    else if (ownMap(g->p.area))
        underMap(g);
    else if (g->far.look)
        valleyMap(g);
    else if (g->p.area == FIELD && g->desk.mode)
        atlasView(g);
    else if (g->p.area==FIELD && g->peopleChart)
        townBook(g);
    else if (g->p.area==FIELD && g->regionChart)
        regionMap(g);
    else
        valleyMap(g);
}
void drawJournal(Game *g) {
    if (g->page == MAP) {
        lookingAt(g, localMap);
        return;
    }
    const char *names[] = {"Journal", "Pack", "Skills", "Outfits", "Friends"};
    const int icons[] = {I_BOOK, I_PACK, I_SPARK, I_SHIELD, I_PAW};
    _Static_assert(COUNT(icons) == BOOK_TABS && COUNT(names) == BOOK_TABS, "All tabs labelled");
#if defined(__APPLE__)
    if (TOUCH_UI) dfBookTabs(g,names,icons);
#endif
    if (outfitView(g)) {
        fittingPanel(g);
        return;
    }
    if (packView(g)) {
        armory(g);
        return;
    }
    if (!TOUCH_UI) {
        panel(25, 19, 590, g->bookTab == FRIENDS ? 62 : 443);
        label(46, 45, 0, GOLD, "<");
        touchCell(27, 28, 37, 54, TOUCH_ACTION, 0, LEFT);
        touchCell(576, 28, 37, 54, TOUCH_ACTION, 0, RIGHT);
        for (int i = 0; i < BOOK_TABS; i++) {
            int x = 68 + i * 102;
            touchCell(x-4, 29, 102, 53, TOUCH_TAB, i, 0);
            touchName(names[i]);
            bool hot = i == g->bookTab;
            Color tint = hot ? GOLD : MUTED;
            icon(x, 43, 23, icons[i], tint);
            label(x + 27, 43, 0, tint, "%s", names[i]);
            if (hot)
                rect(x, 77, 94, 3, GOLD, 255);
        }
        label(580, 45, 0, GOLD, ">");
    }
    if (g->bookTab == FRIENDS) {
        friendPanel(g);
        return;
    }
    rect(49, 407, 542, 1, GOLD, 110);
    switch (g->bookTab) {
    case QUESTS:
        quests(g);
        break;
    case PACK:
        pack(g);
        break;
    case SKILLS:
        skills(g);
        break;
    }
}
