#include "roadtime.h"
#include "palace_work.h"

bool furnaceOpen(const Save *p) {
    return (p->debt & BILL_STRUCK) != 0;
}
int chosenRepair(const Save *p) {
    return (int)((p->furnace & WHEEL_BITS) / WHEEL_STEP);
}
int driftAt(unsigned bits) {
    return DRIFT_HOME - (int)((bits & DRIFT_BITS) / DRIFT_STEP);
}
bool repairReady(unsigned k, int n) {
    return n == NEW_JAWS    ? (k & TWIN_JAWS) != 0
           : n == OLD_FLOAT ? driftAt(k) == 0
                            : n == OPEN_SEAM && (k & CHANNEL_CUT);
}
// Each stop is either a post or a wall. The drift crane has no brake.
// Use this same grid to draw the pool and to test every reachable stop.
bool driftPost(int n) {
    return n == 2 || n == 3 || n == 6 || n == 17;
}
bool craneMove(int at, int dx, int dz, int *dest) {
    if (at <= 0 || at > DRIFT_HOME || driftPost(at) ||
        !((!dx && (dz == -1 || dz == 1)) || (!dz && (dx == -1 || dx == 1))))
        return false;
    int x = at % 5, z = at / 5;
    while ((unsigned)(x + dx) < 5 && (unsigned)(z + dz) < 4 && !driftPost(x + dx + 5 * (z + dz))) {
        x += dx;
        z += dz;
    }
    *dest = x + 5 * z;
    return at != *dest;
}
// The reachable stops double as a guide to the hook. The crane test
// walks the whole graph and follows these directions from every stop.
int driftHint(int at) {
    static const int next[DRIFT_HOME + 1] = {[4] = UP,    [7] = UP,    [8] = LEFT,  [9] = LEFT,
                                             [10] = DOWN, [11] = LEFT, [12] = LEFT, [14] = LEFT,
                                             [15] = DOWN, [16] = LEFT, [18] = DOWN, [19] = LEFT};
    return (unsigned)at <= DRIFT_HOME ? next[at] : 0;
}
// A long cut in the west stone reaches the east bed. Only the short
// cut there clears the return pipe. The third outlet feeds the idle bath.
int petalFlow(unsigned k) {
    if (!(k & FOUND_SEAM))
        return 0;
    if ((k / WEST_CUT & 3) != 2)
        return 1;
    return (k / EAST_CUT & 3) == 1 ? 3 : 2;
}
bool validFurnace(const Save *p) {
    unsigned k = p->furnace;
    if (k & ~FURNACE_BITS)
        return false;
    if (!k)
        return !inFurnace(p->area);
    if (!furnaceOpen(p) || !(k & TO_THE_WORKS))
        return false;
    if ((k & TWO_WARM) && !(k & THREE_COLD))
        return false;
    if ((k & LOAD_CLEAR) == LOAD_CLEAR || ((k & LOAD_CLEAR) && !(k & TWO_WARM)) ||
        ((k & TRUE_TEMPER) && !(k & LOAD_STRUCK)))
        return false;
    if ((k & (FIRST_JAW | TWIN_JAWS)) && !(k & LOAD_CLEAR))
        return false;
    if ((k & TWIN_JAWS) && !(k & FIRST_JAW))
        return false;
    if (((k & (MET_RUSK | DRIFT_BITS)) || p->area == SUNK_STORE) && !(k & SAW_STORE))
        return false;
    if ((driftAt(k) && !driftHint(driftAt(k))) || ((k & DRIFT_BITS) && !(k & LOAD_CLEAR)))
        return false;
    if (((k & (FOUND_SEAM | 3u * WEST_CUT | 3u * EAST_CUT | CHANNEL_CUT)) ||
         p->area == CROCUS_RUN) &&
        !(k & SAW_BEDS))
        return false;
    if ((k / WEST_CUT & 3) > 2 || (k / EAST_CUT & 3) > 2)
        return false;
    if ((k & (3u * WEST_CUT | 3u * EAST_CUT | CHANNEL_CUT)) &&
        (!(k & LOAD_CLEAR) || !(k & FOUND_SEAM)))
        return false;
    if ((k & CHANNEL_CUT) && petalFlow(k) != 3)
        return false;
    return !(k & WHEEL_BITS) || repairReady(k, chosenRepair(p));
}

// The bakery keeps its own hours. This extra heat goes to a drying
// room in Kiln Yard. Nobody loses access to any part of the story.
ShiftHours dryingShift(const Save *p) {
    static const ShiftHours heat[] = {
        [NEW_JAWS] = {6 * 60, 12 * 60},
        [OLD_FLOAT] = {18 * 60, 6 * 60},
        [OPEN_SEAM] = {12 * 60, 18 * 60},
    };
    _Static_assert(WHEEL_BITS / WHEEL_STEP + 1 == COUNT(heat), "a shift for each repair");
    return heat[chosenRepair(p)];
}
int tenderHours(const Save *p) {
    return onShift(localMinute(p), dryingShift(p));
}
enum WorkLead {
    DOOR_IRON,
    FIND_ENGINEER,
    SMALL_HOMES,
    KEEP_TWO,
    HOLD_LOAD,
    THREE_WAYS,
    IN_STORE,
    IN_GARDEN,
    LONG_CUT,
    SHORT_CUT,
    AT_ROOT,
    AT_WHEEL,
    DONE_JAWS,
    DONE_FLOAT,
    DONE_SEAM
};
static const Chapter firstFire[] = {
    {1,
     {0, IRON_STAIR, "The iron stair"},
     "The clerk left a stair open under the yard. I can hear a hammer.",
     "Return to Kiln Yard by the blue door in Ashbank. Try the iron stair in the left wall."},
    {1,
     {0, MALKA, "The engineer"},
     "Someone has been warming a street of little wooden houses.",
     "Talk to Malka on the left as you come down the iron stair, or try the stove yourself."},
    {1,
     {0, THREE_HOUSES, "Three little houses"},
     "Malka says if I open every valve, the whole street will go cold.",
     "At the little stove on the right, open all three taps. Test with X. Nobody lives in the "
     "model."},
    {1,
     {0, THREE_HOUSES, "Six little coals"},
     "One fire takes three coals. The stove has six. How many houses can I warm?",
     "Close just one tap with A. Test again with X. Notice which room loses its light."},
    {1,
     {0, LOAD_TABLE, "Share the load"},
     "I need the weight off the wheel. There's a table on the left and a guard on the right.",
     "Split ten weights five each at the blue table. Or try the red rail and break the guard's "
     "rhythm."},
    {1,
     {0, FIRE_JIG, "Three ways to mend"},
     "Forge two jaws here, lift a float from the store or let heat through under the crocuses.",
     "Try the anvil in the middle. Or take the left ladder for the float or right arch for the "
     "seam. I can try all three."},
    {1,
     {0, FLOAT_CRANE, "Salvage the float"},
     "The old brass float is still in the store. So is rather a lot of water.",
     "Steer it to the bottom left with the crane. It drifts until it hits a post or wall. X starts "
     "over."},
    {1,
     {0, DEEP_SEAM, "Look for warm rock"},
     "The flowers are out above us in the middle of winter. There must be heat here.",
     "Look for the steam inside the arch. Follow the old watercourse under the crocuses."},
    {1,
     {0, WEST_PETAL, "A long way across"},
     "The seam runs west. A white root goes straight across the bed.",
     "Set the west stone to the long cut. The white crocuses should open all the way across."},
    {1,
     {0, EAST_PETAL, "A short way back"},
     "The nearest root on the east side has purple flowers. It runs to the cold pipe.",
     "Use the short cut on the east stone. Look for purple flowers by the cold root."},
    {1,
     {0, COOL_ROOT, "Lift the root"},
     "A thread of steam runs up under the cold root.",
     "Go to the root at the far end. Lift the stone while both lines of flowers are open."},
    {1,
     {0, TENDER_WHEEL, "The east wheel"},
     "The wheel takes just one repair. I can try the others before I choose.",
     "Go to the far end of the works. Read the hours for each repair. I can leave before setting "
     "the wheel."},
    {0,
     {0, -1, "The early shift"},
     "New jaws on the east wheel. The drying room is warm from six to noon.",
     "Look for a turning pair of arms and clothes drying in Kiln Yard in the morning."},
    {0,
     {0, -1, "The late shift"},
     "The old float rocks in its tank. People can dry their blankets all night.",
     "Look for a brass float and blankets drying in Kiln Yard between six at night and six in the "
     "morning."},
    {0,
     {0, -1, "The flower shift"},
     "A seam of hot rock warms Kiln Yard from noon to six. The crocuses came too.",
     "Visit Kiln Yard in the afternoon. Look for the flowers along the drying room."}};
const Chapter *furnaceChapter(const Save *p) {
    unsigned k = p->furnace;
    if (!(k & TO_THE_WORKS))
        return firstFire + DOOR_IRON;
    if (k & WHEEL_BITS)
        return firstFire + DONE_JAWS + chosenRepair(p) - 1;
    if (!(k & (MET_MALKA | THREE_COLD)))
        return firstFire + FIND_ENGINEER;
    if (!(k & TWO_WARM))
        return firstFire + (k & THREE_COLD ? KEEP_TWO : SMALL_HOMES);
    if (!(k & LOAD_CLEAR))
        return firstFire + HOLD_LOAD;
    if (p->area == SUNK_STORE && driftAt(k))
        return firstFire + IN_STORE;
    if (p->area == CROCUS_RUN && !(k & CHANNEL_CUT))
        return firstFire + IN_GARDEN + petalFlow(k);
    if ((k & (TWIN_JAWS | CHANNEL_CUT)) || !driftAt(k))
        return firstFire + AT_WHEEL;
    return firstFire + THREE_WAYS;
}
const Task *furnaceTask(const Save *p, int q) {
    if (q != Q_FURNACE || !furnaceOpen(p) || completed(p, q))
        return NULL;
    const Task *t = &furnaceChapter(p)->task;
    int dest = sites[t->site].area;
    return p->area == dest ? t : roadTo(p->area, dest);
}
const char *furnaceHint(const Save *p, int q) {
    return q == Q_FURNACE && furnaceOpen(p) ? furnaceChapter(p)->hint : NULL;
}

const char *furnaceAsk(Game *g, int i) {
    // Lint's first morning at the oven always comes first.
    if (i != LINT || !(g->p.ashbank & FIRST_CRUST))
        return NULL;
    switch (chosenRepair(&g->p)) {
    case NEW_JAWS:
        return "The drying room does a good trade in socks. I take four in the morning and come "
               "home with five. Every time.";
    case OLD_FLOAT:
        return "We lie in bed and listen to it knocking under the floor. The big blankets make it "
               "knock much slower.";
    case OPEN_SEAM:
        return "I took a sheet in at noon. It came back smelling of the garden. I've asked if "
               "they'll do a pillow.";
    default:
        return NULL;
    }
}
static const char *lineHour(Game *g) {
    int n = chosenRepair(&g->p);
    if (!n)
        return "Two little stockings, hard with ice. The clothes pegs here are made of iron.";
    if (!tenderHours(&g->p))
        return n == NEW_JAWS
                   ? "A pair of brass jaws. 'Early wash. Six to noon. Call in for a hot towel.'"
               : n == OLD_FLOAT
                   ? "A brass float in a bucket. 'Night wash. Six to six. Warm blankets to borrow.'"
                   : "Two purple flowers. 'Afternoon wash. Noon to six. Hot linen for sore feet.'";
    if (g->p.hp < 100) {
        g->p.hp = 100;
        g->save = 1;
        note(g, "Warm again   /   All health back");
    }
    return n == NEW_JAWS ? "A hot towel for me. The jaws clack twice. Two more rows of socks come "
                           "rattling up out of the cellar."
           : n == OLD_FLOAT ? "A warm blanket round my shoulders. The float just clears the rim "
                              "with every breath."
                            : "Hot linen round my feet. A little yellow dust comes off on my "
                              "socks. It smells of honey.";
}
static void remember(Game *g, unsigned flags, int n) {
    if ((g->p.furnace & flags) == flags)
        return;
    g->p.furnace |= flags;
    if (n)
        gainExperience(&g->p, n);
    g->save = 1;
}
static void showFire(Game *g, int site, int mode) {
    g->furnace = (Furnace){.mode = mode, .site = site};
    g->notice = 0;
    g->page = FURNACE_PAGE;
    g->sound = UI;
}
static const char *engineer(Game *g) {
    Save *p = &g->p;
    unsigned k = p->furnace;
    remember(g, MET_MALKA, 0);
    if (k & WHEEL_BITS)
        return chosenRepair(p) == NEW_JAWS ? "I measured your jaws. Half a hair out. I should file "
                                             "them down. But I like the way the little one nods."
               : chosenRepair(p) == OLD_FLOAT
                   ? "I knew that knock before I could walk. We used to fall asleep to it. My "
                     "mother told me it was the sea."
                   : "I have drawn that bed on twenty-seven plans. Each time, a little cross and "
                     "the word WASTE. I have a lot of rubbing out to do.";
    if (!(k & THREE_COLD))
        return p->debt & ALL_THE_NAMES
                   ? "I heard you read the list. I know those names. Open every tap on the little "
                     "stove. Show me where I went wrong."
                   : "You settled a bill. Now I need to keep the place warm. Try the little stove. "
                     "Give all three houses everything they ask for.";
    if (!(k & TWO_WARM))
        return "She had me do it too. The Queen. Three cold houses. Shut off just one. Go on. "
               "Nobody lives in those.";
    if (!(k & LOAD_CLEAR))
        return "The wheel's still carrying ten tons. Split them at the table, five and five. Or "
               "stop the triphammer at the rail. Mind the delay.";
    return k & LOAD_STRUCK ? "I heard him miss. Did you see the mark inside his sleeve? We used to "
                             "send him down to break the ice."
                           : "Ten tons on four little pipes. The hammer can rest. See what you can "
                             "do with the east wheel.";
}
static void backFrom(Game *g, float x) {
    enter(g, FIRST_FURNACE, x, 4.42f);
    g->face = g->p.yaw = PI;
}
const char *furnaceVisit(Game *g, int i) {
    Save *p = &g->p;
    unsigned k = p->furnace;
    if (i < IRON_STAIR || i > COOL_ROOT || sites[i].area != p->area)
        return NULL;
    if (i == WASH_LINE)
        return lineHour(g);
    if (!furnaceOpen(p))
        return i == IRON_STAIR ? "Locked from below. A voice calls up. 'Tell me when they've "
                                 "settled that account.'"
                               : NULL;
    int repair = chosenRepair(p);
    Furnace *w = &g->furnace;
    switch (i) {
    case IRON_STAIR:
        enter(g, FIRST_FURNACE, 0, -12.88f);
        remember(g, TO_THE_WORKS, 0);
        if (!k)
            leadQuest(g, Q_FURNACE);
        note(g, repair ? "The First Furnace" : "The First Furnace   /   Try the little stove");
        break;
    case WORKS_STAIR:
        enter(g, KILN_YARD, -6.29f, -.39f);
        p->yaw = g->face = PI * .5f;
        break;
    case MALKA:
        if (malkaOath(g))
            break;
        return engineer(g);
    case THREE_HOUSES:
        showFire(g, i, STOVE_TRY);
        w->value = k & THREE_COLD ? 7 : 1;
        w->row = k & THREE_COLD ? 0 : 1;
        break;
    case HAMMER_RAIL:
    case LOAD_TABLE:
        if (k & LOAD_CLEAR)
            return k & LOAD_STRUCK
                       ? "Three cotters on the floor. The guard is hanging up his hammers, one at "
                         "a time."
                       : "Both needles at five. The hammer waits for a load that never comes.";
        if (!(k & TWO_WARM))
            return "The key is in a little stove with three chimneys. Try the taps first.";
        showFire(g, i, i == HAMMER_RAIL ? RAM_SIGN : DIVIDE_TRY);
        break;
    case FIRE_JIG:
        if (repair && (p->watchfire & UPPER_STAMP)) {
            palaceShow(g, i, FRAME_BENCH);
            break;
        }
        if (repair)
            return repair == NEW_JAWS
                       ? "Two bright marks on the anvil. The smith has drawn a face between them."
                       : "The smith has put the irons away for the next street.";
        if (!(k & LOAD_CLEAR))
            return "Two jaws in a bed of coals. Take the load off the wheel before you hammer them "
                   "into shape.";
        if (k & TWIN_JAWS)
            return "Both jaws fit the wheel now. I can choose them at the far end of the works.";
        showFire(g, i, JIG_HEAT);
        break;
    case STORE_LADDER:
        enter(g, SUNK_STORE, 0, -7.95f);
        remember(g, SAW_STORE, 0);
        break;
    case LADDER_TOP:
        backFrom(g, -6.68f);
        break;
    case RUSK_PORTER:
        remember(g, MET_RUSK, 0);
        if (repair)
            return repair == OLD_FLOAT ? "Twenty-seven years in the wet. First night back, it does "
                                         "a whole shift. Wouldn't get me doing that."
                                       : "I can still hear the water upstairs. I put a glass to "
                                         "the wall. Then I remembered I live down here.";
        if (!driftAt(k))
            return "Shake it. Hear the rattle? That's a little brass pea. When the tank gets low "
                   "it sings. Try the east wheel.";
        return "That's the old float in the far corner. Give it a push. It'll go clear across the "
               "pool unless a post stops it. My hook's down on the left.";
    case OLD_RULE:
        return "One brass float. One hook. Twenty-seven years' rent on a room full of water. In "
               "the margin, a very large question mark.";
    case FLOAT_CRANE:
        if (repair || !driftAt(k))
            return repair == OLD_FLOAT
                       ? "An empty hook above the water. Something is knocking outside."
                   : !driftAt(k) ? "A light brass ball in a very large net. It fits the wheel."
                                 : "A float put by for another winter.";
        if (!(k & LOAD_CLEAR))
            return "The crane takes its weight from the east wheel. Unload it first at the blue "
                   "table or the red rail.";
        showFire(g, i, DRIFT_PANEL);
        w->prev = driftAt(k);
        break;
    case BED_ARCH:
        enter(g, CROCUS_RUN, 0, -8.83f);
        remember(g, SAW_BEDS, 0);
        break;
    case BED_STAIR:
        backFrom(g, 6.68f);
        break;
    case DEEP_SEAM:
        remember(g, FOUND_SEAM, 0);
        return repair == OPEN_SEAM
                   ? "The whole run is warm. The water carries pollen out to the drying room."
                   : "Waste heat from the hot rock. A white root goes west, bends and reaches all "
                     "the way across to the east.";
    case WEST_PETAL:
    case EAST_PETAL:
        if (repair || (k & CHANNEL_CUT))
            return k & CHANNEL_CUT ? "Steam catches on the petals. I can feel it coming through "
                                     "the little pipe."
                                   : "The water runs back under the hill. The root is safe here.";
        if (!(k & FOUND_SEAM))
            return "Find the warm seam by the stairs. Which way does the water run?";
        if (!(k & LOAD_CLEAR))
            return "The stone won't turn until the weight comes off the east wheel. Try the blue "
                   "table or the red rail.";
        showFire(g, i, PETAL_DIAL);
        w->row = (int)((k / (i == WEST_PETAL ? WEST_CUT : EAST_CUT)) & 3);
        break;
    case COOL_ROOT:
        if (repair)
            return repair == OPEN_SEAM
                       ? "A little heat for each house. A little left over for the flowers."
                       : "A new bud right at the tip.";
        if (k & CHANNEL_CUT)
            return "The pipe is open. I can send this heat into the drying room at the east wheel.";
        if (petalFlow(k) < 3)
            return "A cold pipe under a living root. One long white root across. One short purple "
                   "root up to the pipe.";
        remember(g, CHANNEL_CUT, 0);
        showFire(g, i, SEAM_OPEN);
        g->sound = CHIME;
        break;
    case SHIFT_ROTA:
        showFire(g, i, WORK_ROTA);
        w->row = repair ? repair - 1 : 0;
        break;
    case TENDER_WHEEL:
        if (repair) {
            showFire(g, i, WHEEL_DONE);
            w->row = repair - 1;
        } else if (!(k & LOAD_CLEAR))
            return "Under ten tons of iron. A table on the left, a red rail on the right. Either "
                   "will do.";
        else {
            showFire(g, i, WHEEL_PICK);
            for (int n = 1; n <= 3; n++)
                if (repairReady(k, n)) {
                    w->row = n - 1;
                    break;
                }
        }
        break;
    }
    return NULL;
}

int furnaceLoad(unsigned bits) {
    int n = 0;
    for (int i = 0; i < 4; ++i)
        if (bits & (1u << i))
            n += i + 1;
    return n;
}
static void nextHeat(Game *g, int mode) {
    int site = g->furnace.site;
    showFire(g, site, mode);
}
void loadClear(Game *g, bool fought) {
    unsigned k = g->p.furnace;
    if (!(k & TWO_WARM) || (k & LOAD_CLEAR))
        return;
    bool clean = fought && !g->furnace.ram.spoiled;
    remember(g, (fought ? LOAD_STRUCK : LOAD_DIVERTED) | (clean ? TRUE_TEMPER : 0), 35);
    nextHeat(g, fought ? RAM_CLEAR : DIVIDE_DONE);
    g->sound = DEEP_BELL;
}
static void model(Game *g, unsigned h) {
    Furnace *w = &g->furnace;
    if (h & A) {
        w->value ^= 1 << w->row;
        w->answer = false;
        g->sound = RUSTLE;
    } else if (h & X) {
        int on = __builtin_popcount((unsigned)w->value);
        if (on == 3) {
            remember(g, THREE_COLD, 0);
            w->mode = STOVE_COLD;
            w->age = 0;
            g->sound = WOOD_LOW;
        } else if (on == 2 && (g->p.furnace & THREE_COLD)) {
            remember(g, TWO_WARM, 25);
            w->mode = STOVE_DONE;
            w->age = 0;
            g->sound = CHIME;
        } else {
            w->answer = true;
            g->sound = WOOD_HIGH;
        }
    }
}
static void share(Game *g, unsigned h) {
    Furnace *w = &g->furnace;
    if (h & A) {
        w->value ^= 1 << w->row;
        w->answer = false;
        g->sound = STEEL;
    } else if (h & X) {
        if (furnaceLoad((unsigned)w->value) == 5)
            loadClear(g, false);
        else {
            w->answer = true;
            g->sound = WOOD_LOW;
        }
    }
}
// One round trip takes four seconds. Hold X to reduce the stroke speed.
// The second jaw is a mirror. Frost holds a hot band for one strike.
int forgePosition(int tick) {
    return tick < 120 ? tick : 240 - tick;
}
int forgeBand(const Save *p) {
    return p->furnace & FIRST_JAW ? 78 : 42;
}
static void forge(Game *g, Cmd c) {
    Furnace *w = &g->furnace;
    if (c.hit & (START | SELECT)) {
        hammerRest(g);
        return;
    }
    if (c.hit & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    int gap = forgePosition(w->tick) - forgeBand(&g->p);
    bool hot = gap >= -14 && gap <= 14;
    if (c.hit & A) {
        if (hot) {
            if (g->p.furnace & FIRST_JAW) {
                remember(g, TWIN_JAWS, 0);
                nextHeat(g, JIG_READY);
                g->sound = CHIME;
            } else {
                remember(g, FIRST_JAW, 0);
                w->tick = w->value = w->age = 0;
                w->answer = false;
                g->sound = STEEL;
            }
            return;
        }
        w->answer = true;
        w->prev = gap < 0 ? -1 : 1;
        g->sound = WOOD_LOW;
    }
    if ((c.hit & Y) && handLearned(g->p.school, ICE_HAND)) {
        if (w->value)
            w->value = 0;
        else {
            w->value = hot ? 2 : 1;
            g->sound = FROST_SOUND;
        }
    }
    if (w->value == 1 && hot)
        w->value = 2;
    w->slow = !w->slow;
    if (w->value != 2 && (!(c.held & X) || w->slow))
        w->tick = (w->tick + 1) % 240;
}
static void drift(Game *g, unsigned h) {
    Furnace *w = &g->furnace;
    unsigned k = g->p.furnace;
    int at = driftAt(k), dest = DRIFT_HOME;
    if (!at || (k & WHEEL_BITS))
        return;
    if (!(h & X)) {
        int dx = !!(h & RIGHT) - !!(h & LEFT), dz = !!(h & UP) - !!(h & DOWN);
        if (!dx && !dz)
            return;
        if (!craneMove(at, dx, dz, &dest)) {
            w->answer = true;
            g->sound = WOOD_LOW;
            return;
        }
    }
    if (at == dest)
        return;
    w->answer = false;
    w->prev = at;
    w->tick = dest == DRIFT_HOME && (h & X) ? 0 : 16;
    g->p.furnace = (k & ~DRIFT_BITS) | DRIFT_STEP * (unsigned)(DRIFT_HOME - dest);
    g->save = 1;
    g->sound = dest ? WOOD_HIGH : CHIME;
    if (!dest) {
        w->mode = DRIFT_DONE;
        w->age = 0;
    }
}
static void runWater(Game *g) {
    Furnace *w = &g->furnace;
    unsigned k = g->p.furnace;
    unsigned step = w->site == WEST_PETAL ? WEST_CUT : EAST_CUT;
    unsigned change = (k & ~(3u * step)) | (unsigned)w->row * step;
    if (k != change) {
        g->p.furnace = change;
        g->save = 1;
    }
    g->page = PLAY;
    g->sound = petalFlow(change) > petalFlow(k) ? CHIME : RUSTLE;
    int flow = petalFlow(change);
    note(g, flow == 3   ? "Purple flowers by the root"
            : flow == 2 ? "A line of white to the east"
                        : "Steam at the west stone");
}
void hammerRest(Game *g) {
    Furnace *w = &g->furnace;
    if (w->mode == RAM_RUN)
        w->mode = RAM_PAUSE;
    else if (w->mode == JIG_HEAT)
        w->mode = JIG_PAUSE;
}
void furnaceInput(Game *g, Cmd c) {
    Furnace *w = &g->furnace;
    unsigned h = c.hit, k = g->p.furnace;
    if (w->mode == RAM_RUN) {
        hammerStep(g, c);
        return;
    }
    if (w->mode == JIG_HEAT) {
        forge(g, c);
        return;
    }
    if (h & (B | SELECT)) {
        if ((h & B) && w->mode == WHEEL_CONFIRM)
            w->mode = WHEEL_PICK;
        else
            g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (w->mode == RAM_PAUSE && (h & Y)) {
        w->advice = !w->advice;
        g->sound = RUSTLE;
        return;
    }
    if (w->mode == RAM_PAUSE || w->mode == JIG_PAUSE) {
        if (h & (START | A))
            w->mode = w->mode == RAM_PAUSE ? RAM_RUN : JIG_HEAT;
        return;
    }
    if (w->age < 3600)
        ++w->age;
    if (w->tick > 0)
        --w->tick;
    if (h & Y) {
        w->advice = !w->advice;
        g->sound = RUSTLE;
        return;
    }
    if (w->mode == DRIFT_PANEL) {
        drift(g, h);
        return;
    }
    int step = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    int n = w->mode == DIVIDE_TRY ? 4
            : w->mode == STOVE_TRY || w->mode == WHEEL_PICK || w->mode == PETAL_DIAL ||
                    w->mode == WORK_ROTA
                ? 3
                : 1;
    if (step && n > 1) {
        w->row = (w->row + n + step) % n;
        w->advice = w->answer = false;
        g->sound = RUSTLE;
        return;
    }
    if (w->mode == STOVE_TRY) {
        model(g, h);
        return;
    }
    if (w->mode == DIVIDE_TRY) {
        share(g, h);
        return;
    }
    if (w->mode == PETAL_DIAL && (h & X) && handLearned(g->p.school, GREEN_HAND)) {
        w->row = w->site == WEST_PETAL ? 2 : 1;
        w->answer = true;
        g->sound = CHIME;
        return;
    }
    if (!(h & A))
        return;
    w->advice = false;
    switch (w->mode) {
    case STOVE_COLD:
        w->mode = STOVE_TRY;
        w->answer = false;
        g->sound = UI;
        break;
    case RAM_SIGN:
    case RAM_LOST:
        hammerStart(g);
        break;
    case PETAL_DIAL:
        runWater(g);
        break;
    case WHEEL_PICK:
        if (repairReady(k, w->row + 1) && !(k & WHEEL_BITS)) {
            w->mode = WHEEL_CONFIRM;
            g->sound = WOOD_HIGH;
        } else {
            w->answer = true;
            g->sound = WOOD_LOW;
        }
        break;
    case WHEEL_CONFIRM:
        if (!(k & WHEEL_BITS) && repairReady(k, w->row + 1)) {
            remember(g, (unsigned)(w->row + 1) * WHEEL_STEP, 75);
            w->mode = WHEEL_DONE;
            w->answer = true;
            w->age = 0;
            g->sound = TRUE_NOTE;
        }
        break;
    default:
        g->page = PLAY;
        g->sound = UI;
        break;
    }
}
