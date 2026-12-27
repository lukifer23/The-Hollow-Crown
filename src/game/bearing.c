#include "game.h"

// The after bell is the important one. The pot is still on the table
// when the empty tray goes back down and the counterweight rises.
_Static_assert((int)BEARING_NOTES == (int)RIVER_NOTES, "Spread holds six clues");
const CaseNote bearingNotes[BEARING_NOTES] = {
    [WAX_WHEEL] =
        {SHIP_PLUM, "Red wax", "Ask Plum on the deck, opposite the stair.",
         "Plum held the wheel straight. A thread from spoke to rail still has its neat red seal."},
    [TWIN_BEACONS] =
        {LEADING_LIGHTS, "Two lights", "Look over the bow. Find the two lights on the spit.",
         "The tall light is exactly over the short one. They would come apart if we'd turned."},
    [STUCK_PIN] =
        {FIRST_NIP, "Nip's pin", "Look for a big bucket on the right, up towards the bow.",
         "Nip dropped an iron pin in the lift. It went SIDEWAYS and stuck to the black stone."},
    [SPOON_MARKS] = {STUCK_SPOONS, "Bent spoons",
                     "Look under the spoons at the back of the galley.",
                     "Three iron spoons lean towards a black stone. The little wooden one hangs "
                     "quite straight."},
    [MEAL_LOG] =
        {GALLEY_BRIM, "Two bells", "Ask Brim in the galley. When did the needle turn?",
         "First bell, dinner up. Second, empty tray down. The compass spun on the SECOND bell."},
    [SHAFT_RAIL] = {LIFT_RAIL, "The lift", "Look up the rails at the back of the galley.",
                    "The tray goes down. A heavy black stone goes up. At the top it almost touches "
                    "the compass."}};
static const struct {
    int a, b, bit;
    const char *proof;
} comparisons[] = {{WAX_WHEEL, TWIN_BEACONS, KEPT_COURSE,
                    "The wheel hasn't moved and the lights agree. It's the needle that turned. The "
                    "ship went straight."},
                   {STUCK_PIN, SPOON_MARKS, IRON_DRAW,
                    "It pulls iron. A lodestone! What's the one little piece of iron that matters "
                    "most on a ship?"},
                   {MEAL_LOG, SHAFT_RAIL, SUPPER_BELL,
                    "The needle swerved when the empty tray went down. At that very moment the "
                    "stone reached the deck."}};
int bearingMatch(int a, int b) {
    for (int i = 0; i < COUNT(comparisons); i++)
        if ((a == comparisons[i].a && b == comparisons[i].b) ||
            (b == comparisons[i].a && a == comparisons[i].b))
            return comparisons[i].bit;
    return 0;
}
bool bearingReady(const Save *p) {
    return __builtin_popcount(p->passage & WATCH_LINKS) >= 2;
}
bool voyageOpen(const Save *p) {
    return p->lamps == LAMPS_KEPT;
}
bool validVoyage(const Save *p) {
    unsigned k = p->passage;
    if (!k)
        return !aboardShip(p->area);
    if (!voyageOpen(p) || !(k & CASE_BEGUN) || (k & ~(unsigned)PASSAGE_BITS) || shipSupper(p) > 2)
        return false;
    for (int i = 0; i < COUNT(comparisons); i++) {
        unsigned both = (CASE_NOTE << comparisons[i].a) | (CASE_NOTE << comparisons[i].b);
        if ((k & comparisons[i].bit) && (k & both) != both)
            return false;
    }
    const unsigned ready = RIGGED | FED_CREW;
    if ((shipSupper(p) && !(k & FED_CREW)) || ((k & ADRIFT) && (k & ready) != ready))
        return false;
    if ((k & ((CASE_NOTES << 1) | WATCH_LINKS)) && !(k & ADRIFT))
        return false;
    if ((k & GUESSED_WEIGHT) && !bearingReady(p))
        return false;
    if ((k & NEEDLE_TEST) && !(k & GUESSED_WEIGHT))
        return false;
    if ((k & TRUE_NORTH) && !(k & NEEDLE_TEST))
        return false;
    if ((k & (ROUND_SPIT | BOW_COMPASS)) && !(k & TRUE_NORTH))
        return false;
    if ((k & FIRST_VOYAGE) && !(k & ROUND_SPIT))
        return false;
    return !(k & (PLUM_REMEMBERS | BRIM_REMEMBERS | WATCH_STAR | ALL_STORIES_AT_SEA)) ||
           (k & FIRST_VOYAGE);
}
void bearingFile(Game *g, bool fromBook) {
    if (!(g->p.passage & ADRIFT))
        return;
    g->file =
        (FileView){.mode = FILE_NOTES, .kind = BEARING_FILE, .first = -1, .fromBook = fromBook};
    g->page = CASE_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
void takeBearing(Game *g, int row) {
    if (!(g->p.passage & ADRIFT) || (unsigned)row >= BEARING_NOTES)
        return;
    unsigned bit = CASE_NOTE << row;
    bool fresh = !(g->p.passage & bit);
    bearingFile(g, false);
    g->file.row = row;
    if (fresh) {
        g->p.passage |= bit;
        g->save = 1;
        g->sound = CHIME;
    }
}
enum { NOT_RELATED = -1, HOW_TO = 1, TWO_SHORT, TRY_WHEEL, TRY_SOUP, TO_THE_LIFT, THE_FIX };
void bearingInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned h = c.hit;
    if (f->mode == FILE_NOTES || f->mode == FILE_PAIR) {
        unsigned k = g->p.passage;
        if (h & Y)
            f->text = HOW_TO;
        else if (k & TRUE_NORTH)
            f->text = THE_FIX;
        else if (k & GUESSED_WEIGHT)
            f->text = TO_THE_LIFT;
        else if (!bearingReady(&g->p))
            f->text = TWO_SHORT;
        else {
            f->point = 0;
            fileTurn(g, FILE_NAME);
            return;
        }
        fileTurn(g, FILE_SHOW);
    } else if (f->mode == FILE_NAME) {
        int turn = !!(h & (DOWN | RIGHT)) - !!(h & (LEFT | UP));
        f->point = (f->point + turn + 3) % 3;
        if (turn)
            g->sound = RUSTLE;
        if (h & (B | SELECT))
            fileTurn(g, FILE_NOTES);
        else if (h & A) {
            f->text = f->point == 0 ? TRY_WHEEL : f->point == 1 ? TO_THE_LIFT : TRY_SOUP;
            if (f->point == 1) {
                g->p.passage |= GUESSED_WEIGHT;
                g->save = 1;
            }
            fileTurn(g, FILE_SHOW);
            if (f->point == 1)
                g->sound = CHIME;
        }
    } else if (h & (A | B | SELECT)) {
        fileTurn(g, FILE_NOTES);
        f->first = -1;
    }
}
const char *bearingText(const Game *g) {
    const FileView *f = &g->file;
    if (f->mode == FILE_NAME)
        return "Nobody could leave the ship between bells. What made the compass point east?";
    if (f->mode == FILE_PROOF) {
        for (int i = 0; i < COUNT(comparisons); i++)
            if (f->text == comparisons[i].bit)
                return comparisons[i].proof;
    }
    switch (f->text) {
    case NOT_RELATED:
        return "Two true things. Is there a third note that tells the other half of one of them?";
    case TWO_SHORT:
        return "Find two pairs first. Try the view over the bow and what Plum saw. You can make a "
               "third pair if you like.";
    case TRY_WHEEL:
        return "Look along the ship. The two lights on the spit are still in line. Would they be, "
               "if we'd swung round?";
    case TRY_SOUP:
        return "The pot was on the table a whole bell before the needle turned. What moved after "
               "the pot stopped?";
    case TO_THE_LIFT:
        return "A stone that pulls iron could pull a compass needle too. Can you make north move "
               "with an empty tray? Try the lift in the galley.";
    case THE_FIX:
        return g->p.passage & BOW_COMPASS
                   ? "Nip reads north at the bow, well away from the stone. One whistle for port. "
                     "Two for starboard. Three means more soup."
                   : "With a brick in the sling the needle holds steady. The lodestone lives "
                     "ashore now. Brim uses it to find lost teaspoons.";
    default:
        return voyageChapter(&g->p)->hint;
    }
}
