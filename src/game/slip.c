#include "game.h"

// Both witnesses have the right address. The brass rails cut across the
// tide, taking one front door from the steps to the fish market.
_Static_assert((int)SLIP_NOTES == (int)RIVER_NOTES, "Six spots on the sheet");
const CaseNote slipNotes[SLIP_NOTES] = {
    [POST_KNOCK] = {NETTY, "Two knocks", "Ask Netty by the pier, in the red satchel.",
                    "Two knocks on a blue door at high water. Netty slid the roll in. A brass fish "
                    "bit a piece out of her receipt."},
    [FIRST_SHAVING] = {VENN, "A curl", "Ask Venn. Look for an apron near the pier.",
                       "At low water Venn planed a curl off the foot of a blue door at the west "
                       "steps. The door had a brass fish for a knocker."},
    [BENT_NAIL] =
        {EBB_SLIP, "West steps",
         "At LOW water, look on the steps on the left. Change the tide at the bell.",
         "A curl of blue wood. One end is still caught on a nail at the bottom of the door."},
    [EAST_PAPER] = {FLOOD_SLIP, "Fish market",
                    "At HIGH water, look in the market on the right. Change the tide at the bell.",
                    "A scrap of paper in the brass fish's mouth. It says 'Received from Net'. The "
                    "bite goes right through the second T."},
    [BLUE_CHALK] = {PAINT_TIN, "Blue dust", "Open the painter's tin behind the market.",
                    "Only one door on the order. 'Sky blue. Grease BOTH runners. Mind my "
                    "knuckles.' Inside, two blue chalks worn flat."},
    [BRASS_GUIDES] = {TIDE_BELL, "Twin lines", "Look down from the tide bell across the water.",
                      "Two bright rails run from the steps to the market. A line of blue chalk "
                      "down each. High at the market, low at the steps."}};
static const struct {
    int a, b, bit;
    const char *finding;
} links[] = {{POST_KNOCK, EAST_PAPER, EAST_PRINT,
              "The scrap and Netty's receipt are two halves of the same bite. The door was at the "
              "fish market when she delivered the roll."},
             {FIRST_SHAVING, BENT_NAIL, WEST_PRINT,
              "Venn took the plane to that very door. It scraped on the WEST steps at low water."},
             {BLUE_CHALK, BRASS_GUIDES, SHOE_PRINT,
              "The runners ride on brass rails, a chalk in each to show how far they've gone. The "
              "lines run all the way across."}};
int quayMatch(int a, int b) {
    for (int i = 0; i < COUNT(links); ++i)
        if ((a == links[i].a && b == links[i].b) || (a == links[i].b && b == links[i].a))
            return links[i].bit;
    return 0;
}
// What can already be matched and what has actually been matched
// are different things when choosing the next journal hint.
static unsigned available(unsigned k) {
    unsigned bits = 0;
    for (int i = 0; i < COUNT(links); ++i) {
        unsigned notes = (CASE_NOTE << links[i].a) | (CASE_NOTE << links[i].b);
        if ((k & notes) == notes)
            bits |= links[i].bit;
    }
    return bits;
}
bool quayPairable(const Save *p) {
    return __builtin_popcount(available(p->quay)) >= 2;
}
bool quayReady(const Save *p) {
    return __builtin_popcount(p->quay & QUAY_LINKS) >= 2;
}
bool quayOpen(const Save *p) {
    return (p->sundrift & GARDEN_FLOW) != 0;
}
bool validQuay(const Save *p) {
    unsigned k = p->quay;
    if (!k)
        return p->area != TRESTLE;
    if (!(k & CASE_BEGUN) || !quayOpen(p) || (k & ~(unsigned)QUAY_BITS))
        return false;
    if ((k & QUAY_LINKS) & ~available(k))
        return false;
    if ((k & HOUSE_THEORY) && !quayReady(p))
        return false;
    if ((k & COUNTER_THREAD) && !(k & RED_THREAD))
        return false;
    if ((k & THREAD_PAID) && !(k & COUNTER_THREAD))
        return false;
    if ((k & TEST_MARK) == TEST_MARK || ((k & MARKED_EAST) && !(k & TEST_MARK)))
        return false;
    if ((k & (TEST_MARK | NAMES_DRY)) &&
        (k & (RED_THREAD | HOUSE_THEORY)) != (RED_THREAD | HOUSE_THEORY))
        return false;
    if ((k & NAMES_DRY) && (k & TEST_MARK))
        return false;
    if ((k & BOAT_NAMED) == BOAT_NAMED || ((k & BOAT_NAMED) && !(k & NAMES_DRY)))
        return false;
    if (!(k & BOAT_NAMED) && (k & (NETTY_ROUND | PLUM_LOG | PENNANT_SEWN)))
        return false;
    if ((k & LINE_STAR) && !(k & LINE_HAND))
        return false;
    if ((k & LINE_HAND) && !(k & BOAT_NAMED))
        return false;
    if ((k & PENNANT_ON) && !(k & PENNANT_SEWN))
        return false;
    return true;
}
void quayFile(Game *g, bool book) {
    if (!(g->p.quay & CASE_BEGUN))
        return;
    g->file = (FileView){.mode = FILE_NOTES, .kind = SLIP_FILE, .first = -1, .fromBook = book};
    g->page = CASE_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
void quayNote(Game *g, int row) {
    if (!(g->p.quay & CASE_BEGUN) || (unsigned)row >= SLIP_NOTES)
        return;
    quayFile(g, false);
    g->file.row = row;
    unsigned bit = CASE_NOTE << row;
    if (!(g->p.quay & bit)) {
        g->p.quay |= bit;
        g->save = 1;
        g->sound = CHIME;
    }
}
enum { NOT_A_PAIR = -1, HELP_LINK, NEED_LINK, CHECK_MARK, TWO_DOORS, QUICK_POST, LAST_ROLL };
void slipInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned h = c.hit, k = g->p.quay;
    if (f->mode == FILE_NOTES || f->mode == FILE_PAIR) {
        if (h & Y)
            f->text = HELP_LINK;
        else if (k & NAMES_DRY)
            f->text = LAST_ROLL;
        else if (k & HOUSE_THEORY)
            f->text = CHECK_MARK;
        else if (!quayReady(&g->p))
            f->text = NEED_LINK;
        else {
            f->point = 0;
            fileTurn(g, FILE_NAME);
            return;
        }
        fileTurn(g, FILE_SHOW);
    } else if (f->mode == FILE_NAME) {
        int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
        f->point = (f->point + 3 + d) % 3;
        if (d)
            g->sound = RUSTLE;
        if (h & (B | SELECT))
            fileTurn(g, FILE_NOTES);
        else if (h & A) {
            f->text = f->point == 0 ? TWO_DOORS : f->point == 1 ? QUICK_POST : CHECK_MARK;
            fileTurn(g, FILE_SHOW);
            if (f->point == 2 && !(k & HOUSE_THEORY)) {
                g->p.quay |= HOUSE_THEORY;
                g->save = 1;
                g->sound = CHIME;
            }
        }
    } else if (h & (A | B | SELECT)) {
        fileTurn(g, FILE_NOTES);
        f->first = -1;
    }
}
const char *slipText(const Game *g) {
    const FileView *f = &g->file;
    if (f->mode == FILE_NAME)
        return "A blue door at the market when the tide is high. One at the steps when it's low. "
               "How did the roll get away?";
    if (f->mode == FILE_PROOF)
        for (int i = 0; i < COUNT(links); ++i)
            if (f->text == links[i].bit)
                return links[i].finding;
    switch (f->text) {
    case HELP_LINK:
        return "A pins a note. A on another tests the pair. A on a blank follows the clue. Try "
               "matching what someone remembers to something you can hold.";
    case NEED_LINK:
        return "Find two pairs. Try the people and the landings. The bell lets you watch the tide "
               "turn as often as you like.";
    case TWO_DOORS:
        return "Only one door on the paint order. And I've never seen both doors at once. Where "
               "would the other one be?";
    case QUICK_POST:
        return "A runner might shift the roll. But the DOOR went missing too. Could a runner carry "
               "that?";
    case CHECK_MARK:
        return "The whole house might be afloat. Get red thread at the rag bin or from Venn. Mark "
               "the door. Turn the tide at the bell. Where did the thread go?";
    case LAST_ROLL:
        return "The paint shop rides the rails on a pair of floats. The roll lay just inside the "
               "door. Twenty-three names. Even the one written with a toe.";
    default:
        return "These don't quite meet. Can I match this note with something at the same end of "
               "the rails?";
    }
}
