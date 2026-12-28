#include "game.h"

// Glass Abbey. The route over the choir is always open. The rose lets
// someone who reads the floor go straight to the well. Only the static
// arrangements survive a crossing. Never restore an unfinished hearing.
bool debtOpen(const Save *p) {
    return (p->bellows & GREY_RETURN) != 0;
}
int pipeSetting(unsigned k, int step) {
    return (int)((k / (unsigned)step) & 3u);
}
enum {
    WITNESS = CASE_NOTE << KEEPER_LEAF,
    SECRETARY = CASE_NOTE << MOUSE_LEAF,
    PRINT = CASE_NOTE << SEAL_LEAF,
    ACCOUNT = CASE_NOTE << LEVY_LEAF,
    COLD_MAP = CASE_NOTE << MAP_LEAF,
    LETTERING = CASE_NOTE << TEXT_LEAF,
    BOTH_FACES = COLD_MAP | LETTERING,
    ROSE_BITS = 3 * ROSE_STEP,
    PRISM_BITS = 3 * PRISM_STEP,
    GUTTER_BITS = 3 * GUTTER_STEP
};
bool validDebt(const Save *p) {
    unsigned k = p->debt;
    if (!k)
        return !inAbbey(p->area);
    if (!debtOpen(p) || !(k & CASE_BEGUN) || (k & ~(unsigned)DEBT_BITS) || !debtEvidence(k))
        return false;
    if ((p->area == GLASS_ABBEY && !(k & ENTERED_NAVE)) ||
        (p->area == CHOIR_LOFT && !(k & UP_TO_PRISM)) ||
        (p->area == SOUNDING_WELL && !(k & AT_THE_WELL)))
        return false;
    if ((k & (BOTH_FACES | UP_TO_PRISM | AT_THE_WELL | ROSE_BITS | PANE_CLEAR | PRISM_BITS |
              ROSE_UNLATCHED)) &&
        !(k & ENTERED_NAVE))
        return false;
    if ((k & PANE_CLEAR) && !(k & LETTERING))
        return false;
    if (!!(k & ROSE_UNLATCHED) != (pipeSetting(k, ROSE_STEP) == 3))
        return false;
    if ((k & AT_THE_WELL) && !(k & (UP_TO_PRISM | ROSE_UNLATCHED)))
        return false;
    if ((k & PRISM_BITS) && !(k & (UP_TO_PRISM | ROSE_UNLATCHED)))
        return false;
    if ((k & (GUTTER_BITS | WEIGHED_DROP)) && !(k & AT_THE_WELL))
        return false;
    if ((k & BILL_STRUCK) && (k & (WEIGHED_DROP | DEBT_THEORY)) != (WEIGHED_DROP | DEBT_THEORY))
        return false;
    if ((k & (ALL_THE_NAMES | TITLE_ROLL | MOUSE_SUPPER)) && !(k & BILL_STRUCK))
        return false;
    if ((k & TITLE_ROLL) && !(k & SECRETARY))
        return false;
    return !(k & MOUSE_SUPPER) || (k & TITLE_ROLL);
}

enum Finding {
    BLUE_DOOR,
    A_FATHER,
    PAY_BOOK,
    THUMB,
    PIE_DISH,
    COMPARE,
    ENTER_GLASS,
    REFLECT,
    SPLIT,
    SOUND,
    PROPOSE,
    APPEAL,
    CALL_NAMES,
    CALL_SUM
};
static const Chapter inquiry[] = {
    {1,
     {0, KILN_GATE, "Opposite the bakery"},
     "Eleven days without a fire. Someone still means to collect the money.",
     "In Ashbank, look for the blue door facing Winnow's shop. It opens into Kiln Yard."},
    {1,
     {0, SIVREN, "A rope in his hand"},
     "The bellkeeper has tied his rope in a knot. What did he hear?",
     "In Kiln Yard, talk to Sivren on the left. The witnesses and the things they saw go in my "
     "casebook."},
    {1,
     {0, ACCOUNT_BOOK, "The clerk's hand"},
     "There is a bill in the yard with a child's name on it.",
     "Look in the book beyond the hearing bench. Try matching two things in my notes with A."},
    {1,
     {0, SEALED_KILN, "A cold mouth"},
     "They say the kiln burned for eleven nights. How hot was it?",
     "Study the door of the kiln on the right. Match the mark to the bill."},
    {1,
     {0, MINCE, "The mouse in the pie"},
     "A small voice insists on being heard. Several small voices, actually.",
     "Ask Mince. Look by the pie dish on the other side of the yard from Sivren. Try matching "
     "their accounts."},
    {1,
     {0, DEBT_BENCH, "What fits?"},
     "Two pairs of notes ought to be enough. Or I could look through the glass in the Abbey.",
     "Y on this story opens my notes. A tries a pair. Match the two witnesses, the bill and the "
     "wax or both faces of the window."},
    {1,
     {0, ABBEY_STAIR, "The Glass Abbey"},
     "There's another bell under the Abbey, old enough to remember the first furnaces.",
     "Through the arch at the far end of Kiln Yard. See what comes through the window."},
    {1,
     {0, LEAD_PRISM, "Light down the shaft"},
     "The bell has a glass eye. It needs light from the window to see which way a drop runs.",
     "Read the letters in the warm glass. Turn the prism above the window to the wing. Or read the "
     "map for a shorter way."},
    {1,
     {0, FORK_SLUICE, "A fork in the pipe"},
     "Light reaches the bell. How do I send it a single drop of water?",
     "Down to the well. Turn the wheel on the left to fork two. The bell is on the far wall."},
    {1,
     {0, WEIGHING_BELL, "The weighing bell"},
     "A tiny bead hangs in a cage of gold wire. Now I can try it.",
     "Touch the bell, then release a drop. Watch the thread in the glass."},
    {1,
     {0, DEBT_BENCH, "Whose fire?"},
     "The charge is one bell for every fire lit at the kiln. I have a different idea.",
     "Open my notes with Y on this story or at the bench in the yard. X tries a theory. I can "
     "change my mind."},
    {1,
     {0, DEBT_BENCH, "A hearing"},
     "I know which way it went. There are people in the yard still waiting to learn what they owe.",
     "Return to the hearing bench in Kiln Yard. Choose how to read out the decision."},
    {0,
     {0, -1, "Here"},
     "Every name crossed out. A boy in a wool coat read out his own and stayed for the very last "
     "one.",
     "Mince has called a meeting of the oven mice. Visit her in Kiln Yard."},
    {0,
     {0, -1, "One long line"},
     "The clerk drew one long line through the sum. Sivren lifted his son without waking him.",
     "Mince has called a meeting of the oven mice. Visit her in Kiln Yard."}};

const Chapter *debtChapter(const Save *p) {
    unsigned k = p->debt;
    if (!(k & CASE_BEGUN))
        return inquiry + BLUE_DOOR;
    if (k & BILL_STRUCK)
        return inquiry + (k & ALL_THE_NAMES ? CALL_NAMES : CALL_SUM);
    if (!(k & DEBT_THEORY)) {
        if (__builtin_popcount(k & DEBT_LINKS) >= 2)
            return inquiry + PROPOSE;
        if (!!(k & WITNESS && k & SECRETARY) + !!(k & ACCOUNT && k & PRINT) +
                ((k & BOTH_FACES) == BOTH_FACES) >=
            2)
            return inquiry + COMPARE;
        return inquiry + (!(k & WITNESS)   ? A_FATHER
                          : !(k & ACCOUNT) ? PAY_BOOK
                          : !(k & PRINT)   ? THUMB
                                           : PIE_DISH);
    }
    if (k & WEIGHED_DROP)
        return inquiry + APPEAL;
    if (!(k & ENTERED_NAVE))
        return inquiry + ENTER_GLASS;
    return inquiry + (pipeSetting(k, PRISM_STEP) != 1    ? REFLECT
                      : pipeSetting(k, GUTTER_STEP) != 2 ? SPLIT
                                                         : SOUND);
}
const Task *debtTask(const Save *p, int q) {
    if (q != Q_DEBT || !debtOpen(p) || completed(p, q))
        return NULL;
    static const Task rose = {0, ROSE_DOWN, "Short stair to the well"},
                      home = {0, ROSE_UP, "Short stair to the nave"};
    static const Task beam = {0, WELL_BEAM, "Lend it Glow"};
    const Task *t = &debtChapter(p)->task;
    int a = p->area, to = sites[t->site].area;
    if (a == to)
        return t;
    if (a == SOUNDING_WELL && to == CHOIR_LOFT && (p->deep & KNOWS_GLOW))
        return &beam;
    if (p->debt & ROSE_UNLATCHED) {
        if (a == GLASS_ABBEY && to == SOUNDING_WELL)
            return &rose;
        if (a == SOUNDING_WELL && to != CHOIR_LOFT)
            return &home;
    }
    return roadTo(a, to);
}
const char *debtHint(const Save *p, int q) {
    return q == Q_DEBT && debtOpen(p) ? debtChapter(p)->hint : NULL;
}
const char *debtAsk(Game *g, int i) {
    unsigned k = g->p.debt;
    if (!(k & BILL_STRUCK))
        return NULL;
    if (i == WINNOW && g->p.hp >= 100 && (k & TITLE_ROLL) && !(k & MOUSE_SUPPER)) {
        g->p.debt |= MOUSE_SUPPER;
        g->save = 1;
        return "An open pie from the oven mice. There's still an argument over whether it counts. "
               "I've put a lid on it for the boy. There's enough for you, too.";
    }
    if (i == WINNOW && g->p.hp >= 100 && (k & MOUSE_SUPPER) && !(g->p.palace & FAMILY_FIRE))
        return "The little one ate all his pie. First the lid. Then he turned it over and had a "
               "second lid. Clever boy.";
    if (i == SENNET)
        return k & ALL_THE_NAMES ? "It took us till dark. The last man in the queue went back down "
                                   "it afterwards, putting his arm round everybody."
                                 : "The clerk came out with his hand all over ink. Kept turning it "
                                   "over as if he couldn't believe how quick it had been.";
    return NULL;
}

static void record(Game *g, unsigned bit, int xp) {
    if ((g->p.debt & bit) == bit)
        return;
    g->p.debt |= bit;
    gainExperience(&g->p, xp);
    g->save = 1;
}
static void page(Game *g, int i, int mode, int row) {
    g->abbey = (Abbey){.site = i, .mode = mode, .row = row};
    g->page = ABBEY_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
// Keep the clue as soon as it is seen. Comparing it is optional.
static void debtNote(Game *g, int row) {
    unsigned bit = CASE_NOTE << row;
    page(g, debtNotes[row].site, ABBEY_EVIDENCE, row);
    if (!(g->p.debt & bit)) {
        record(g, bit, 0);
        g->sound = CHIME;
    }
}
static void descend(Game *g, int area, float x, float z) {
    enter(g, area, x, z);
    g->face = g->p.yaw = PI;
}
static void align(Game *g, int step, int where) {
    unsigned *k = &g->p.debt;
    if (pipeSetting(*k, step) == where)
        return;
    *k = (*k & ~(3u * step)) | (unsigned)where * step;
    g->save = 1;
}
const char *abbeyVisit(Game *g, int i) {
    Save *p = &g->p;
    unsigned k = p->debt;
    if (i < KILN_GATE || i > ROSE_UP || sites[i].area != p->area)
        return NULL;
    if (!debtOpen(p))
        return i == KILN_GATE ? "The bench is shut. 'Waiting on the post.' A red thread leads from "
                                "Sennet's road up into the wood."
                              : NULL;
    switch (i) {
    case KILN_GATE:
        enter(g, KILN_YARD, 0, -8.96f);
        record(g, CASE_BEGUN, 0);
        if (!k)
            leadQuest(g, Q_DEBT);
        note(g, k & BILL_STRUCK ? "Kiln Yard  /  No debts here"
                                : "Kiln Yard  /  Y on the story for notes");
        break;
    case YARD_LANE:
        enter(g, ASHBANK, 4.12f, 0);
        g->p.yaw = g->face = -PI * .5f;
        if (!g->pin && g->p.tracked == Q_WINTER && (g->p.palace & FAMILY_FIRE) &&
            !(g->p.palace & DAWN_PLATE))
            note(g, "Winnow   /   Stool by the striped awning");
        break;
    case SIVREN:
        if ((k & (BILL_STRUCK | WITNESS)) == (BILL_STRUCK | WITNESS))
            return k & ALL_THE_NAMES ? "He got it out on the third try. 'Here.' Had to stand on my "
                                       "boots to see over the desk."
                                     : "Upstairs now. Still asleep. He need never know there was a "
                                       "price written against him.";
        record(g, WITNESS, 0);
        return k & WITNESS ? "Eleven nights. You can put that in your book. If a bell rang here "
                             "it wasn't on my rope."
                           : "My boy had the fever. I tied up the tongue so the bell couldn't wake "
                             "him. Slept on the rope myself for eleven nights. Feel the knot.";
    case MINCE:
        if ((k & (BILL_STRUCK | SECRETARY)) == (BILL_STRUCK | SECRETARY)) {
            if (k & MOUSE_SUPPER)
                return "By a show of paws, we find the crust on the bottom to be a second lid. "
                       "This ends the dispute. It also ends the pie.";
            if (k & TITLE_ROLL)
                return "The pie is under a clean cloth. Winnow has room by her stove. Give the "
                       "word to put our supper in.";
            page(g, i, ABBEY_MEAL, 0);
            break;
        }
        record(g, SECRETARY, 0);
        return k & SECRETARY ? "My testimony stands. The spoon went UP the pipe at every bell. "
                               "Now where did I put the minutes?"
                             : "Eleven bells. I counted. Left paw on the pipe. At every bell my "
                               "spoon slid UP it. We had to table the soup.";
    case SEALED_KILN:
        debtNote(g, SEAL_LEAF);
        break;
    case ACCOUNT_BOOK:
        debtNote(g, LEVY_LEAF);
        break;
    case DEBT_BENCH:
        if (k & BILL_STRUCK)
            page(g, i, ABBEY_REPLY, 0);
        else if ((k & (DEBT_THEORY | WEIGHED_DROP)) == (DEBT_THEORY | WEIGHED_DROP))
            page(g, i, ABBEY_APPEAL, 0);
        else if (k & DEBT_THEORY)
            return "The clerk wipes the nib of his pen. 'A theory. Very good. Will you show me the "
                   "drop? The old bell is under the Abbey.'";
        else
            debtFile(g, false);
        break;
    case ABBEY_STAIR:
        enter(g, GLASS_ABBEY, 0, -8.18f);
        record(g, ENTERED_NAVE, 0);
        break;
    case ABBEY_STREET:
        descend(g, KILN_YARD, 0, 9.14f);
        break;
    case FROSTED_MAP:
        if (k & PANE_CLEAR)
            return "The map has melted away. A thin hand shows through the glass. Turn off the "
                   "warm tap to let the map form again.";
        debtNote(g, MAP_LEAF);
        break;
    case BATH_TAP:
        if (k & PANE_CLEAR) {
            p->debt &= ~PANE_CLEAR;
            g->save = 1;
            g->sound = CHIME;
            note(g, "Frost draws a map on the floor");
        } else {
            record(g, PANE_CLEAR, 0);
            debtNote(g, TEXT_LEAF);
        }
        break;
    case ROSE_LOCK:
        if (k & ROSE_UNLATCHED)
            return "Three cuts meet. The service stair on the right leads straight to the well.";
        page(g, i, ABBEY_ROSE, pipeSetting(k, ROSE_STEP));
        break;
    case ROSE_DOWN:
        if (!(k & ROSE_UNLATCHED))
            return "A shut stair. A small rose in the lead above it. Look for another on the "
                   "floor.";
        enter(g, SOUNDING_WELL, -5.02f, -5.42f);
        record(g, AT_THE_WELL, 0);
        break;
    case ROSE_UP:
        if (!(k & ROSE_UNLATCHED))
            return "Locked from the window side. The other stair still leads up to the prism.";
        descend(g, GLASS_ABBEY, 6.04f, -.13f);
        break;
    case WINDOW_STAIR:
        enter(g, CHOIR_LOFT, -5.03f, -5.80f);
        record(g, UP_TO_PRISM, 0);
        break;
    case LOFT_RETURN:
        descend(g, GLASS_ABBEY, 4.99f, 6.78f);
        break;
    case WET_STAIR:
        enter(g, SOUNDING_WELL, 0, -7.03f);
        record(g, AT_THE_WELL, 0);
        break;
    case CISTERN_STAIR:
        enter(g, CHOIR_LOFT, 5.01f, -5.80f);
        record(g, UP_TO_PRISM, 0);
        break;
    case LEAD_PRISM:
        page(g, i, ABBEY_PRISM, pipeSetting(k, PRISM_STEP));
        break;
    case FORK_SLUICE:
        page(g, i, ABBEY_GATE, pipeSetting(k, GUTTER_STEP));
        break;
    case WELL_BEAM:
        if (!(p->deep & KNOWS_GLOW))
            return "A little lens for Tuck's Glow. There's a hand prism up the long stair, too.";
        align(g, PRISM_STEP, 1);
        note(g, "Glow   /   Light through the wing");
        g->sound = CHIME;
        break;
    case WEIGHING_BELL:
        page(g, i,
             pipeSetting(k, PRISM_STEP) == 1 && pipeSetting(k, GUTTER_STEP) == 2 ? ABBEY_PROOF
                                                                                 : ABBEY_WRONG,
             0);
        break;
    }
    return NULL;
}
void abbeyInput(Game *g, Cmd c) {
    Abbey *w = &g->abbey;
    unsigned h = c.hit;
    if (w->age < 3600)
        ++w->age;
    if (h & (B | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (w->mode == ABBEY_EVIDENCE) {
        if (h & A) {
            debtFile(g, false);
            g->file.row = w->row;
        }
        return;
    }
    if (h & Y) {
        w->advice = !w->advice;
        g->sound = RUSTLE;
        return;
    }
    int n = w->mode == ABBEY_APPEAL ? 2 : w->mode >= ABBEY_PRISM && w->mode <= ABBEY_ROSE ? 4 : 1;
    int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (n > 1 && d) {
        w->row = (w->row + n + d) % n;
        g->sound = RUSTLE;
        w->advice = false;
    }
    if (!(h & A))
        return;
    unsigned k = g->p.debt;
    g->page = PLAY;
    g->sound = UI;
    switch (w->mode) {
    case ABBEY_ROSE:
        align(g, ROSE_STEP, w->row);
        if (w->row == 3) {
            record(g, ROSE_UNLATCHED, 0);
            align(g, PRISM_STEP, 1);
            g->sound = DEEP_BELL;
            note(g, "Light to the wing   /   Short stair open");
        } else
            note(g, "The cuts miss   /   Try the frozen map");
        break;
    case ABBEY_PRISM:
        align(g, PRISM_STEP, w->row);
        note(g, w->row == 1 ? "The wing shines all the way down" : "No light through the wing");
        g->sound = w->row == 1 ? CHIME : RUSTLE;
        break;
    case ABBEY_GATE:
        align(g, GUTTER_STEP, w->row);
        note(g, w->row == 2 ? "A bead of water in the fork" : "The middle pipe is dry");
        g->sound = w->row == 2 ? CHIME : RUSTLE;
        break;
    case ABBEY_PROOF:
        if (!w->row) {
            record(g, WEIGHED_DROP, 45);
            page(g, WEIGHING_BELL, ABBEY_PROOF, 1);
            g->sound = DEEP_BELL;
        }
        break;
    case ABBEY_APPEAL:
        if (!(k & BILL_STRUCK) &&
            (k & (WEIGHED_DROP | DEBT_THEORY)) == (WEIGHED_DROP | DEBT_THEORY)) {
            record(g, BILL_STRUCK | (w->row ? 0 : ALL_THE_NAMES), 90);
            page(g, DEBT_BENCH, ABBEY_REPLY, 0);
            g->sound = TRUE_NOTE;
        }
        break;
    case ABBEY_MEAL:
        record(g, TITLE_ROLL, 0);
        note(g, "A pie for the boy   /   Ask Winnow to bake it");
        g->sound = CHIME;
        break;
    }
}
