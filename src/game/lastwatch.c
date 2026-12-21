#include "game.h"

bool validWatch(const Save *p) {
    unsigned w = p->watch;
    if (!w)
        return !inCitadel(p->area) && (p->tracked != Q_SHADOW || hasLead(p, Q_SHADOW));
    if (w & ~WATCH_RECORDS || !(w & WATCH_GLASS))
        return false;
    if ((w & FIVE_STAMPS) && !(w & PRESS_OPEN))
        return false;
    unsigned both = FIVE_STAMPS | MOULD_FREE | SAW_DAIS;
    return !(w & ORDER_STAYED) || (w & both) == both;
}

const Chapter *hallChapter(const Save *p) {
    static const Chapter arrive = {WATCH_GLASS,
                                   {0, HALL_DOOR, "Enter the Last Watch"},
                                   "An empty watch stands between the valley and the old kingdom. "
                                   "What did the guards expect to come over that wall?",
                                   "Climb the Laurel Stair or follow the cart ruts. Inside the "
                                   "court, try any big door with a brass ring."};
    static const Chapter press = {FIVE_STAMPS,
                                  {0, STAMP_BLOCK, "Examine the five seals"},
                                  "Light hangs in the glass like smoke. In this place my shadow "
                                  "can stand where I leave it. Could I work a press meant for two?",
                                  "Writing House. Stand in one ring and tap R1. Cross to the other "
                                  "and let both screws turn. Read under the press."};
    static const Chapter signedPage = {FIVE_STAMPS,
                                       {0, STAMP_BLOCK, "Read the hidden sheet"},
                                       "The two pens have lifted the lid of the press. There's a "
                                       "thin sheet inside. Why did someone hide it?",
                                       "Walk up to the press between the pillars in the Writing "
                                       "House. Press A at the end of the blue carpet."};
    static const Chapter iron = {MOULD_FREE,
                                 {0, TRIP_HAMMER, "Free the broken die"},
                                 "A glass hammer. Three dies to choose from. One of them has a "
                                 "piece missing. The rim has a clean edge.",
                                 "In the forge, put your shadow on the die with a bite missing. "
                                 "Then pull the hammer at the back. Watch the smith."};
    static const Chapter listen = {
        SAW_DAIS,
        {0, SUN_DAIS, "Hear the old command"},
        "Five approvals in the same hand. And a hammer that could strike out a sun. Did the guards "
        "have orders to fight their king?",
        "In the great hall go up the eastern steps. Look for the tall sun beyond the chairs. Press "
        "A at its foot."};
    static const Chapter refuse = {ORDER_STAYED,
                                   {0, WEST_MAT, "Give the guest a voice"},
                                   "The king says every house agreed. But the Watch kept a place "
                                   "by the door. Who could they be waiting for?",
                                   "Leave your shadow on the guest mat. Climb back to the sun. Ask "
                                   "the king to count the room again."};
    static const Chapter stayed = {
        0,
        {0, -1, "One voice stopped the order"},
        "A guest could refuse a king. The last one here could barely reach the bell. Someone has "
        "kept their answer safe below the hall.",
        "Under the sun, a stair. If you want to know about the child, look under a bed in the mess "
        "across the court."};
    unsigned w = p->watch;
    if (!w)
        return &arrive;
    if (w & ORDER_STAYED)
        return &stayed;
    if (!(w & MOULD_FREE) && p->area == SHIELD_FORGE)
        return &iron;
    if (!(w & FIVE_STAMPS))
        return (w & PRESS_OPEN) ? &signedPage : &press;
    if (!(w & MOULD_FREE))
        return &iron;
    return w & SAW_DAIS ? &refuse : &listen;
}

const Task *hallGoal(const Game *g, int quest) {
    static const Task outsideDoors[] = {{0, HALL_DOOR, "The tall door in the east"},
                                        {0, INK_DOOR, "Find the Writing House"},
                                        {0, SHIELD_DOOR, "Enter the Shield Forge"}};
    static const Task court[] = {{0, HALL_OUT, "West to the court"},
                                 {0, INK_OUT, "South to the court"},
                                 {0, SHIELD_OUT, "North to the court"},
                                 {0, MESS_OUT, "South to the court"}};
    static const Task pages = {0, HALL_NORTH, "Take the north stair"};
    static const Task hall = {0, INK_EAST, "Go east to the hall"};
    static const Task stacks = {0, MESS_EAST, "East to the scribes"};
    static const Task pen = {0, PEN_PLATE, "Leave a shadow on a ring"};
    static const Task wax = {0, WAX_PLATE, "Step into the other ring"};
    static const Task otherPen = {0, PEN_PLATE, "Step into the other ring"};
    static const Task count = {0, SUN_DAIS, "Ask the king to count"};
    const Save *p = &g->p;
    if (outside(p->area) && p->area != FIELD)
        return roadTo(p->area, FIELD);
    bool active = quest == Q_SHADOW && !(p->watch & ORDER_STAYED);
    const Chapter *c = hallChapter(p);
    int dest = c->task.site;
    if (p->area == FIELD)
        return outsideDoors + (dest == STAMP_BLOCK ? 1 : dest == TRIP_HAMMER ? 2 : 0);
    if (active) {
        if (dest == STAMP_BLOCK) {
            if (p->area == GREAT_HALL)
                return &pages;
            if (p->area == WATCH_MESS)
                return &stacks;
            if (p->area == SCRIPTORIUM && !(p->watch & PRESS_OPEN)) {
                int stamp = shadowSeat(g);
                return stamp == WAX_PAD ? &otherPen : stamp == QUILL_PAD ? &wax : &pen;
            }
        }
        if (dest == WEST_MAT && p->area == GREAT_HALL && shadowSeat(g) == GUEST_PAD)
            return &count;
        if (dest >= 0 && sites[dest].area == p->area)
            return &c->task;
        if (p->area == SCRIPTORIUM && (dest == SUN_DAIS || dest == WEST_MAT))
            return &hall;
    }
    return court + (p->area - GREAT_HALL);
}
const char *hallHint(const Game *g, int quest) {
    int id = hallGoal(g, quest)->site;
    switch (id) {
    case HALL_NORTH:
        return "The narrow door in the north wall has a pen over it. The stairs go all the way to "
               "the Writing House.";
    case INK_EAST:
        return "Follow the big sun over the east stairs. The arch opens into the great hall.";
    case MESS_EAST:
        return "The cooks passed food to the scribes through this short tunnel. Go east, between "
               "the beds.";
    case HALL_OUT:
    case SHIELD_OUT:
    case INK_OUT:
    case MESS_OUT:
        return "Look for a pair of gold rings on the door. It opens onto the same court you walked "
               "in from.";
    case INK_DOOR:
        return "The two buildings on the north side have red roofs. Try the door nearest the great "
               "hall.";
    case SHIELD_DOOR:
        return "In the court, turn south. The forge has narrow windows the color of a hot coal.";
    case HALL_DOOR:
        return "The tallest door is on the east side of the court, beneath the hollow sun.";
    case TRIP_HAMMER:
        return "Stand on the chipped sun on the east side of the forge. Tap R1 once. Walk to the "
               "hammer. Press A.";
    default:
        return hallChapter(&g->p)->hint;
    }
}

// Door orientation is the direction in which a traveler arrives.
// The court doors are independently reachable, even before the first bell.
typedef struct {
    int far;
    float dx, dz, gap;
} Portal;
static const Portal threshold[] = {[HALL_DOOR - HALL_DOOR] = {HALL_OUT, -1, 0, 3.24f},
                                   [INK_DOOR - HALL_DOOR] = {INK_OUT, 0, -1, 3.25f},
                                   [SHIELD_DOOR - HALL_DOOR] = {SHIELD_OUT, 0, 1, 3.32f},
                                   [MESS_DOOR - HALL_DOOR] = {MESS_OUT, 0, -1, 3.12f},
                                   [HALL_OUT - HALL_DOOR] = {HALL_DOOR, 1, 0, 2.84f},
                                   [INK_OUT - HALL_DOOR] = {INK_DOOR, 0, 1, 2.88f},
                                   [SHIELD_OUT - HALL_DOOR] = {SHIELD_DOOR, 0, -1, 2.88f},
                                   [MESS_OUT - HALL_DOOR] = {MESS_DOOR, 0, 1, 2.88f},
                                   [HALL_NORTH - HALL_DOOR] = {INK_EAST, 0, -1, 2.9f},
                                   [INK_EAST - HALL_DOOR] = {HALL_NORTH, -1, 0, 2.88f},
                                   [INK_WEST - HALL_DOOR] = {MESS_EAST, 1, 0, 2.88f},
                                   [MESS_EAST - HALL_DOOR] = {INK_WEST, -1, 0, 2.83f}};

bool offerWatch(const Game *g) {
    return inCitadel(g->p.area) && g->dialog >= HALL_DOOR && g->dialog <= TINY_BOOTS &&
           (g->p.tracked != Q_SHADOW || g->pin) && !completed(&g->p, Q_SHADOW);
}
static void thresholdStep(Game *g, int id) {
    int arrival = threshold[id - HALL_DOOR].far;
    const Portal *t = threshold + (arrival - HALL_DOOR);
    const Site *s = sites + arrival;
    bool first = !g->p.watch;
    leadQuest(g, Q_SHADOW);
    g->p.watch |= WATCH_GLASS;
    enter(g, s->area, s->x + t->dx * t->gap, s->z + t->dz * t->gap);
    g->face = g->p.yaw = atan2f(t->dx, t->dz);
    if (s->area == GREAT_HALL)
        g->pitch = .09f;
    if (first) {
        g->page = TALK;
        g->dialog = id;
        g->stories.mode = 0;
        g->speaking = 0;
        snprintf(g->msg, sizeof g->msg,
                 "The glass in the door keeps my handprint. A line runs round the frame. 'Working "
                 "alone? Tap R1 to leave a shadow. It can take your place.'");
    } else
        note(g, s->area == FIELD ? "Court of the Last Watch" : places[s->area].name);
}
static void learn(Game *g, int bit, int xp) {
    if (g->p.watch & bit)
        return;
    g->p.watch |= bit;
    if (xp) {
        gainExperience(&g->p, xp);
        train(g, SORCERY, 8);
    }
    g->save = 1;
    g->sound = TRUE_NOTE;
}
const char *watchDoor(Game *g, int id) {
    if (id <= MESS_EAST) {
        thresholdStep(g, id);
        return NULL;
    }
    unsigned w = g->p.watch;
    Afterlight *a = &g->shade;
    leadQuest(g, Q_SHADOW);
    switch (id) {
    case PEN_PLATE:
    case WAX_PLATE:
        if (w & PRESS_OPEN)
            return "The two screws have drawn the paper tight. A thinner sheet hangs underneath.";
        return "Two rings. A quill for the writer. Wax for the witness. Tap R1 on one ring. Leave "
               "your shadow there and stand on the other.";
    case STAMP_BLOCK:
        if (!(w & PRESS_OPEN))
            return "A corner of a letter sticks out. Both screws need turning at once. A shadow "
                   "could work one of them.";
        learn(g, FIVE_STAMPS, 12);
        return "Five slips. 'Yes. Yes. Yes. Yes. Yes.' Every Y has a little hook. A sixth slip "
               "reads 'By order of the throne, one hand may sign for all.'";
    case TRIP_HAMMER: {
        if (w & MOULD_FREE)
            return "An old smith wrote on the handle. 'Took a bite out of my seal. Now even my cup "
                   "leaves a mark the king can't copy.'";
        int die = shadowSeat(g);
        if (die < STAR_DIE || die > SUN_DIE)
            return "Three dies. One handle. Only one mark throws a broken shadow. Tap R1 on a die "
                   "to hold it down. Come back and pull.";
        a->die = die;
        a->blow = 48;
        g->sound = TONGS;
        if (die != SUN_DIE) {
            note(g, "A perfect stamp. The catch stays shut.");
            return NULL;
        }
        learn(g, MOULD_FREE, 12);
        return "A crescent drops through the die. Inside, a smith's note. 'Took a bite out of my "
               "seal. Now even my cup leaves a mark the king can't copy.'";
    }
    case LAST_BOWL:
        learn(g, SPARE_PLATE, 0);
        return "Soup crusted on the rim. A cook has counted twelve beds, thirty guests and "
               "forty-two dinners. Below that, 'Add one more. He's tiny.'";
    case TINY_BOOTS:
        learn(g, TWELVE_BEDS, 0);
        return "In a boot, a scrap of blanket. 'We leave by the little gate. The Watch will pull "
               "the carts themselves. Don't wake my brother. I'll carry him.'";
    case WEST_MAT:
        return "Carved low, where children can reach. 'One guest by the door may refuse an hour. "
               "No name or seal required.' A chair has worn holes in the mat.";
    case SUN_DAIS:
        learn(g, SAW_DAIS, 0);
        if (w & ORDER_STAYED)
            return "The great seal hangs open. Someone with very small hands wrote NO across the "
                   "order. The ink is still wet.";
        g->sound = KING_CALL;
        if (!(w & FIVE_STAMPS) || !(w & MOULD_FREE)) {
            return w & FIVE_STAMPS
                       ? "'My people are cold. I must have the hour.' The king's voice catches. "
                         "There's a piece missing from the smith's seal."
                       : "'My people are cold. I must have the hour. All five consent.' A strip of "
                         "paper runs into the wall toward the Writing House.";
        }
        if (shadowSeat(g) != GUEST_PAD)
            return "'My people are cold. I must have the hour. All five consent.' The floor lights "
                   "up. One bright line runs all the way back to the door.";
        learn(g, ORDER_STAYED, 36);
        g->sound = GUEST_CALL;
        a->ray = 210;
        return "'All five consent. All five con...' A much smaller voice cuts in. 'I don't.' "
               "Beneath the hollow sun, a stair begins to move.";
    }
    return "";
}
