#include "game.h"

// The clerk is counting something real. The charge, and the arrow
// somebody has painted on the pipe, are the two things in dispute.
_Static_assert((int)BELL_LEAVES == (int)RIVER_NOTES, "Six leaves in the casebook");
const CaseNote debtNotes[BELL_LEAVES] = {
    [LEVY_LEAF] = {ACCOUNT_BOOK, "The bill", "The big book on the left past the bench.",
                   "Eleven fires at the kiln. One bell each. Pay by next frost. One share to every "
                   "name in the yard. Even the little ones."},
    [KEEPER_LEAF] = {SIVREN, "A knot", "Look for a man winding rope in Kiln Yard.",
                     "Sivren tied up the bell tongue for eleven nights. His boy was ill. 'I slept "
                     "on the rope. I'd know if it so much as twitched.'"},
    [SEAL_LEAF] = {SEALED_KILN, "Soft wax",
                   "By the kiln mouth on the right. Look at the gap between the bricks.",
                   "A pat of beeswax across the kiln door. Last winter's date. The print of a "
                   "thumb still holds a little flour in every line."},
    [MOUSE_LEAF] = {MINCE, "A spoon", "There's a mouse standing in a pie dish across from Sivren.",
                    "Mince heard all eleven bells. 'I counted. Left paw on the pipe. Each time, my "
                    "spoon slid UP it. We had to table the soup.'"},
    [MAP_LEAF] = {FROSTED_MAP, "In the ice",
                  "Look down in the Glass Abbey. Use the tap to let the window frost up.",
                  "A pipe runs from the houses to a wing, through a second fork and up to the "
                  "tower. Three cuts in the rose beside it."},
    [TEXT_LEAF] = {BATH_TAP, "In the glass",
                   "Bathe the window in warm water. Look for the copper tap past the map.",
                   "Old lettering in the lead. 'Lay the wing to light. Try fork two with water. "
                   "The little bell weighs what the tower takes back.'"}};

static const struct {
    int a, b, bit;
    const char *text;
} links[] = {{LEVY_LEAF, SEAL_LEAF, DEBT_FIRE,
              "That thumb could never have survived one fire. The clerk put down eleven. What else "
              "makes a bell ring?"},
             {KEEPER_LEAF, MOUSE_LEAF, DEBT_PEAL,
              "Both witnesses can be right. A sound came down the pipe. Something ran up it. "
              "Sivren's rope had nothing to do with either."},
             {MAP_LEAF, TEXT_LEAF, DEBT_PIPE,
              "The word 'back' lies across the long pipe on the map. The bell below the window "
              "measures something going UP to the tower."}};
int debtMatch(int a, int b) {
    for (int i = 0; i < COUNT(links); ++i)
        if ((links[i].a == a && links[i].b == b) || (links[i].b == a && links[i].a == b))
            return links[i].bit;
    return 0;
}

bool debtEvidence(unsigned k) {
    for (int i = 0; i < COUNT(links); ++i) {
        unsigned need = (CASE_NOTE << links[i].a) | (CASE_NOTE << links[i].b);
        if ((k & links[i].bit) && (k & need) != need)
            return false;
    }
    return !(k & DEBT_THEORY) || __builtin_popcount(k & DEBT_LINKS) >= 2;
}

void debtFile(Game *g, bool book) {
    if (!(g->p.debt & CASE_BEGUN))
        return;
    g->file = (FileView){.mode = FILE_NOTES, .kind = DEBT_FILE, .first = -1, .fromBook = book};
    g->page = CASE_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
enum { PAPER_HINT, MORE_LINKS, TEST_THE_BELL, A_FREE_FIRE, KILN_LIT, STRUCK_OUT };
void debtInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned h = c.hit, k = g->p.debt;
    if (f->mode == FILE_NOTES || f->mode == FILE_PAIR) {
        if (h & Y)
            f->text = PAPER_HINT;
        else if (k & BILL_STRUCK)
            f->text = STRUCK_OUT;
        else if (k & DEBT_THEORY)
            f->text = TEST_THE_BELL;
        else if (__builtin_popcount(k & DEBT_LINKS) < 2)
            f->text = MORE_LINKS;
        else {
            f->point = 0;
            fileTurn(g, FILE_NAME);
            return;
        }
        fileTurn(g, FILE_SHOW);
    } else if (f->mode == FILE_NAME) {
        int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
        if (d) {
            f->point = (f->point + d + 3) % 3;
            g->sound = RUSTLE;
        }
        if (h & (B | SELECT))
            fileTurn(g, FILE_NOTES);
        else if (h & A) {
            f->text = f->point == 0 ? A_FREE_FIRE : f->point == 1 ? TEST_THE_BELL : KILN_LIT;
            fileTurn(g, FILE_SHOW);
            if (f->point == 1 && !(k & DEBT_THEORY)) {
                g->p.debt |= DEBT_THEORY;
                g->save = 1;
                g->sound = CHIME;
            }
        }
    } else if (h & (B | SELECT | A)) {
        fileTurn(g, FILE_NOTES);
        f->first = -1;
    }
}
const char *debtText(const Game *g) {
    const FileView *f = &g->file;
    if (f->mode == FILE_NAME)
        return "Whenever that bell sounded, what was there to count? Heat given away, heat taken "
               "back, or a fire at the kiln?";
    if (f->mode == FILE_PROOF)
        for (int i = 0; i < COUNT(links); ++i)
            if (f->text == links[i].bit)
                return links[i].text;
    switch (f->text) {
    case PAPER_HINT:
        return "A pins a note. A on a second one tries the pair. A on a blank sets the needle. "
               "Match the bill to the kiln, the two witnesses or the two faces of the glass.";
    case MORE_LINKS:
        return "Pin two pairs of notes. Four good clues are enough. The light in the Glass Abbey "
               "is different when the window is warm.";
    case TEST_THE_BELL:
        return g->p.debt & WEIGHED_DROP
                   ? "The drop went up and the bell rang. They charged us for the very heat they "
                     "took away. Bring the test to the bench in Kiln Yard."
                   : "A return. But how to prove it? Pass a drop of water through the weighing "
                     "bell under the Glass Abbey. Which way does it go when the bell rings?";
    case A_FREE_FIRE:
        return "That would send warmth down to the yard. Why should smoke climb towards the tower "
               "just when the houses go cold?";
    case KILN_LIT:
        return "A fire has to leave a mark. Look for one on the kiln door. Remember the strip of "
               "paper in the wood.";
    case STRUCK_OUT:
        return g->p.debt & ALL_THE_NAMES
                   ? "A line through every name. Sivren's boy asked to read his own."
                   : "One stroke through the total. The hearing was over before the little boy "
                     "woke up.";
    default:
        return "Two true things. We need a pair that explains something. Try the two witnesses, or "
               "one thing in two different lights.";
    }
}
