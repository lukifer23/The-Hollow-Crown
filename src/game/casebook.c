#include "game.h"
#include "progress.h"

// Writing the two halves on separate pages matters. A witness can be
// honest about one of them and quite wrong about the other.
const CaseNote riverNotes[RIVER_NOTES] = {
    [DACE_SAID] = {DACE, "Dace's pocket", "Ask the painter west of the bridge.",
        "Dace says she fell in with the only key in her pocket. 'I lost it in the water. Never came back across.'"},
    [DILLY_SAID] = {DILLY, "Dilly's order", "Talk to Dilly in the Sugar Mouse.",
        "Dilly made a copy of the key. 'To eat! I've got a very good mold. Look under the tray outside.'"},
    [MENDED_BOOT] = {FATHOM, "A repair", "Ask the angler on the riverbank, or try Dace's footwork.",
        "The left heel of Dace's boot has a brass patch shaped like a crescent. The points face the toe."},
    [WET_TRACK] = {WET_STEPS, "Wet footprints", "Look down at the village end of the bridge.",
        "One wet pair comes back over the bridge. Little moons on the left, points towards the village. They stop at the case."},
    [PAPER_SUN] = {DRY_KEY, "The dry key", "Try the sill under Tor's window by the green.",
        "A brass key under Tor's window. The paper seal reads ONLY KEY. Cobb's little ink sun is sharp on every ray."},
    [SUGAR_KEY] = {SWEET_TRAY, "A second key", "Check the striped tray beside the Sugar Mouse.",
        "A red key on a stick. The teeth look right, but a drop of rain has melted two of them together."}
};
static const Chapter start = {1, {0, RIVER_CASE, "Look in the glass case"},
    "Cobb's little clockwork river has gone missing. They'd only just taught the fish to swim upstream.",
    "The empty case is beside the bridge on the village bank, by the blue awning."};
static const Chapter search[] = {
    {1, {0, DACE, "Talk to Dace"},
     "Who held the only key? I've got a casebook to write things down in. I can ask people or look for myself.",
     "Find the bridge painter by the practice swords. A good place to start is the key in her pocket."},
    {1, {0, WET_STEPS, "Check the bridge"},
     "Cobb's river was in a glass case. The glass is whole. Somebody unlocked it and took the river out.",
     "The damp marks run over the bridge. Examine them from the village end."},
    {1, {0, DRY_KEY, "Look under the window"},
     "Cobb drew a sun on the only key. It's in washing ink. One drop of water and the rays will run.",
     "Look along the windowsills beside the green. Tor draws the things he sees there."},
    {1, {0, FATHOM, "Ask about the boots"},
     "Somebody knows a good deal about boots. I'd like to hear about one particular heel.",
     "Fathom sits by the water. Or ask Dace to show you the bridge step. Practice is optional."}
};
static const Chapter compare = {1, {0, RIVER_CASE, "Compare the notes"},
    "A boot can say where it's been. Can a key? My notes are in the casebook. I can compare any two.",
    "Pair what Dace said with something dry. Then look for two crescents. The sugar key is another matter."};
static const Chapter gather = {1, {0, RIVER_CASE, "Call everyone together"},
    "I can show who came back over the bridge. I can show which part of the story doesn't hold water.",
    "Go to the glass case. Open the casebook and call everyone over. A wrong guess gives you another look."};
static const Chapter choose = {1, {0, RIVER_CASE, "Make a place for it"},
    "Tor drew the little river. Dace took it round to him so he could wind it just once. He made a change.",
    "Join the others at the glass case. Help Cobb find a place where Tor can see it too."};
static const Chapter over[] = {
    {0, {0, -1, "Under the window"}, "Cobb fixed the river under Tor's window. Now they all stop halfway over to look down.",
     "Go and wind the key under Tor's window. Dace still teaches footwork at the bridge."},
    {0, {0, -1, "First stop, Tor's"}, "We put the little river on wheels. Its first stop every morning is Tor's window.",
     "Wind the key by the bridge. Ask Dace for a bout or read the notes again."}
};

bool riverOpen(const Save *p) {
    return (p->flags & DEED) != 0;
}
bool riverHas(const Save *p, int i) {
    return (unsigned)i < RIVER_NOTES && (p->riverCase & (CASE_NOTE << i));
}
typedef struct {
    int a, b, bit;
    const char *result;
} Pair;
static const Pair pairs[] = {
    {DACE_SAID, PAPER_SUN, CASE_KEY, "The rays would have run. The only key never went in the water. Somebody kept it dry."},
    {MENDED_BOOT, WET_TRACK, CASE_ROUTE, "The same heel, on the same side. Dace came back over the bridge and went straight to the case."},
    {DILLY_SAID, SUGAR_KEY, CASE_SWEET, "The key on the stick really is sugar. The mold is for sweets. We can tell Dilly we believe her."}
};
int riverMatch(int a, int b) {
    for (int i = 0; i < COUNT(pairs); ++i)
        if ((a == pairs[i].a && b == pairs[i].b) || (a == pairs[i].b && b == pairs[i].a))
            return pairs[i].bit;
    return 0;
}
bool validCasebook(const Save *p) {
    const unsigned k = p->riverCase;
    if (!k)
        return true;
    if (!riverOpen(p) || !(k & CASE_BEGUN) || (k & ~CASE_MASK))
        return false;
    for (int i = 0; i < COUNT(pairs); ++i)
        if ((k & pairs[i].bit) && !(riverHas(p, pairs[i].a) && riverHas(p, pairs[i].b)))
            return false;
    if ((k & (CASE_STEP | CASE_SPAR)) && !(riverHas(p, MENDED_BOOT) && riverHas(p, DACE_SAID)))
        return false;
    return (!(k & CASE_CLEAN) || (k & CASE_SPAR)) &&
           (!(k & CASE_TOLD) || (k & CASE_READY) == CASE_READY) &&
           (!(k & CASE_SOLVED) || (k & CASE_TOLD)) &&
           (!(k & (CASE_CART | CASE_TOR | CASE_SEEN)) || (k & CASE_SOLVED)) &&
           (!(k & CASE_BITE) || (k & CASE_SWEET));
}
const Chapter *caseChapter(const Save *p) {
    const unsigned k = p->riverCase;
    if (!k)
        return &start;
    if (k & CASE_SOLVED)
        return over + !!(k & CASE_CART);
    if (k & CASE_TOLD)
        return &choose;
    if ((k & CASE_READY) == CASE_READY)
        return &gather;
    const int order[] = {DACE_SAID, WET_TRACK, PAPER_SUN, MENDED_BOOT};
    for (int i = 0; i < COUNT(order); ++i)
        if (!riverHas(p, order[i]))
            return search + i;
    return &compare;
}
const Task *riverTask(const Save *p, int quest) {
    if (quest != Q_CASE || !riverOpen(p) || completed(p, Q_CASE))
        return NULL;
    return p->area == FIELD ? &caseChapter(p)->task : roadTo(p->area, FIELD);
}
const char *riverHint(const Save *p, int quest) {
    return quest == Q_CASE && riverOpen(p) ? caseChapter(p)->hint : NULL;
}
static void learn(Game *g, int i) {
    if (riverHas(&g->p, i))
        return;
    g->p.riverCase |= CASE_NOTE << i;
    g->save = 1;
    g->sound = RUSTLE;
}
const char *riverAsk(Game *g, int site) {
    Save *p = &g->p;
    if (!p->riverCase)
        return NULL;
    if (site == FATHOM && !riverHas(p, MENDED_BOOT)) {
        learn(g, MENDED_BOOT);
        return "I patched Dace's left boot with a brass moon. Points to the toe. Fish see it flash when she walks over.   /   In the casebook";
    }
    if (site == DILLY && !riverHas(p, DILLY_SAID)) {
        learn(g, DILLY_SAID);
        return "Yes, I copied the key. In barley sugar! The sample's on a stick outside. Good luck turning THAT in a lock.   /   In the casebook";
    }
    if (site == DILLY && (p->riverCase & CASE_SWEET) && !(p->riverCase & CASE_BITE)) {
        p->riverCase |= CASE_BITE;
        g->save = 1;
        g->sound = CHIME;
        return "You've worked it out! Here's one for you, with a little lock. Eat the lock first. Otherwise you'll have a job getting it open.";
    }
    if (site == TOR_SITE && (p->riverCase & CASE_SOLVED) && !(p->riverCase & CASE_TOR)) {
        p->riverCase |= CASE_TOR;
        g->save = 1;
        return p->riverCase & CASE_CART ?
          "I can hear them coming. First the squeak on the wheel. Then the little feet. Then Dace going SHHH, HE MIGHT BE ASLEEP." :
          "Come and stand on the other side. Now when I look down I can see you on both bridges.";
    }
    return NULL;
}
bool riverSite(const Save *p, int site) {
    return riverOpen(p) && (site == RIVER_CASE || site == DACE || p->riverCase);
}
void riverFile(Game *g, bool fromBook) {
    g->file = (FileView){.mode = FILE_NOTES, .first = -1, .fromBook = fromBook, .byBridge = !fromBook};
    g->page = CASE_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
const char *riverVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!riverSite(p, site))
        return NULL;
    if (site == RIVER_CASE) {
        riverFile(g, false);
        if (!p->riverCase) {
            g->file.mode = FILE_START;
            p->riverCase = CASE_BEGUN;
            leadQuest(g, Q_CASE);
            g->save = 1;
        } else if (p->riverCase & CASE_SOLVED)
            g->file.mode = p->riverCase & CASE_CART ? FILE_EXHIBIT : FILE_RETURN;
        else if (p->riverCase & CASE_TOLD)
            g->file.mode = FILE_REASON;
        return NULL;
    }
    if (site == DACE) {
        if (!p->riverCase)
            return "I look after the bridge. Fresh paint, a bit of sword practice. The case under the blue awning? You'd better have a look.";
        if (!riverHas(p, DACE_SAID)) {
            learn(g, DACE_SAID);
            return "At dawn I fell right in. Only key in my pocket. Lost it in the water. Never came back across.   /   In the casebook";
        }
        riverFile(g, false);
        g->file.byBridge = false;
        g->file.mode = FILE_PIER;
        return NULL;
    }
    if (site == DRY_KEY && (p->riverCase & CASE_SOLVED) && !(p->riverCase & CASE_CART)) {
        riverFile(g, false);
        g->file.mode = FILE_EXHIBIT;
        g->file.byBridge = false;
        return NULL;
    }
    int i = site == WET_STEPS ? WET_TRACK : site == DRY_KEY ? PAPER_SUN : SUGAR_KEY;
    // A player who wants another look at the shape of the heel should
    // still see it here. The journal keeps the notes wherever they go.
    learn(g, i);
    return i == WET_TRACK ? "Wet footprints from the bridge to the glass case. Half a moon on each left heel.   /   In the casebook" :
           i == PAPER_SUN ? "A brass key wrapped in paper. Cobb's sun is dry, every ray a fine line. On the back, ONLY KEY.   /   In the casebook" :
                            "One red key on a stick. Two teeth have melted into one.   /   In the casebook";
}

enum { FIRST_MARK, SECOND_MARK, WRONG_PAIR, WRONG_DILLY, WRONG_FATHOM, INVITE, NOT_READY, FROM_TOR };
bool torsDrawing(const Game *g) {
    const FileView *f = &g->file;
    return f->mode == FILE_RETURN || (f->mode == FILE_REASON && f->text == FROM_TOR);
}
const char *fileText(const Game *g) {
    const unsigned k = g->p.riverCase;
    const FileView *f = &g->file;
    switch (f->mode) {
    case FILE_START:
        return "My little river's gone. The glass isn't broken. I marked the only key with a paper sun in washing ink. One drop and it'll run. Please write down what you find.   - Cobb";
    case FILE_SHOW:
        switch (f->text) {
        case WRONG_PAIR: return "These two leave something out. What else could tell you about a boot, a sweet or a key that fell in the river?";
        case WRONG_DILLY: return k & CASE_SWEET ? "The red key melted. It wouldn't turn the lock. Try the account about the river." : "Dilly asks you to check her sample under the striped tray. What sort of key is it?";
        case WRONG_FATHOM: return "Fathom turns both heels up. Two whole fish, a head and a tail apiece. Whose boots left moons?";
        case INVITE: return "The wet footprints lead right up to the case. Take the two comparisons back to the bridge. Cobb will call everyone over.";
        case NOT_READY: return "Cobb will want two things. Who came back over the bridge? And what became of the only key? Match two notes for each answer.";
        default: return caseChapter(&g->p)->hint;
        }
    case FILE_PROOF:
        for (int i = 0; i < COUNT(pairs); ++i)
            if (f->text == pairs[i].bit)
                return pairs[i].result;
        break;
    case FILE_MEET:
        return "Cobb lifts the empty glass. Dilly brings a chair. Fathom stays standing. Dace takes the chair and tucks one foot under it. 'All right,' says Cobb. 'Show us.'";
    case FILE_NAME: return "One person came back over the bridge and kept the key dry. Who opened the glass case?";
    case FILE_REASON:
        return f->text == FROM_TOR ?
            "Tor has sent a drawing. 'They were always hurrying across. I filed a tooth off the wheel. Wind it now.' Halfway over, every little person stops to look at the river." :
            "'Tor did all the drawings,' says Dace. 'Everyone was coming to see it but him. I took it round so he could wind it first. Then I got scared. I'm sorry, Cobb.'";
    case FILE_END:
        return "'I wish you'd asked,' says Cobb. 'I'd have liked to see his face.' They get a piece of paper out. 'Where are we putting it tomorrow?'";
    case FILE_RETURN:
        return "On the shelf there's a drawing of a river, signed by Tor. 'For the real thing, follow the green to my window.'";
    case FILE_EXHIBIT: return k & CASE_CART ? "First stop every morning, Tor's house. Last stop, the bridge." : "It's under the window now. Look at the person in the middle.";
    case FILE_PIER:
        return k & CASE_SOLVED ? "Dace painted a thin line on the bridge. 'Fancy another go? I can lend you a padded sword.'":
            "Dace offers to teach you the bridge step. Mind her left boot. Or ask Fathom about it and keep both feet on the bank.";
    default: break;
    }
    return "";
}
void fileClose(Game *g) {
    g->page = g->file.fromBook ? BOOK : PLAY;
    g->file = (FileView){0};
    g->sound = RUSTLE;
}
void fileTurn(Game *g, int mode) {
    g->file.mode = mode;
    g->file.age = 0;
    g->sound = RUSTLE;
}
const CaseNote *cluesFor(enum CaseKind kind) {
    static const CaseNote *const clues[] = {riverNotes, minuteNotes, cupNotes, bearingNotes, slipNotes, debtNotes};
    _Static_assert(COUNT(clues) == CASE_KINDS, "one spread for each case");
    return clues[kind];
}
void fileInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned h = c.hit;
    unsigned *const pages[] = {&g->p.riverCase, &g->p.minuteCase, &g->p.thirdCup, &g->p.passage, &g->p.quay, &g->p.debt};
    static int (*const link[])(int, int) = {riverMatch, minuteMatch, cupMatch, bearingMatch, quayMatch, debtMatch};
    static void (*const turn[])(Game *, Cmd) = {NULL, minuteInput, cupInput, bearingInput, slipInput, debtInput};
    _Static_assert(COUNT(pages)==CASE_KINDS && COUNT(turn)==CASE_KINDS && COUNT(link)==CASE_KINDS,
                   "each file owns its evidence, comparisons and conclusions");
    unsigned *k = pages[f->kind];
    const CaseNote *clues = cluesFor(f->kind);
    int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (onPlank(g)) {
        plankInput(g, c);
        return;
    }
    if (f->mode == FILE_EXHIBIT)
        f->age = (f->age + 1) % 348;
    else if (f->age < 36000)
        ++f->age;
    if (turn[f->kind] && f->mode != FILE_NOTES && f->mode != FILE_PAIR) {
        turn[f->kind](g, c);
        return;
    }
    if (h & (B | SELECT)) {
        if (f->mode == FILE_PAIR) {
            f->row = f->first;
            fileTurn(g, FILE_NOTES);
        } else
            fileClose(g);
        return;
    }
    if (f->mode == FILE_NOTES || f->mode == FILE_PAIR) {
        if (d) {
            f->row = (f->row + d + RIVER_NOTES) % RIVER_NOTES;
            g->sound = RUSTLE;
        }
        if (turn[f->kind] && ((h & Y) || ((h & X) && f->mode == FILE_NOTES))) {
            turn[f->kind](g, c);
        } else if (h & Y) {
            f->text = FIRST_MARK;
            fileTurn(g, FILE_SHOW);
        } else if ((h & X) && f->mode == FILE_NOTES) {
            if (*k & CASE_SOLVED) {
                f->text = FROM_TOR;
                fileTurn(g, FILE_REASON);
            } else if ((*k & CASE_READY) != CASE_READY || !f->byBridge) {
                f->text = (*k & CASE_READY) == CASE_READY ? INVITE : NOT_READY;
                fileTurn(g, FILE_SHOW);
            } else {
                f->row = 0;
                f->text = SECOND_MARK;
                fileTurn(g, *k & CASE_TOLD ? FILE_REASON : FILE_MEET);
            }
        } else if ((h & A) && !(*k & (CASE_NOTE << f->row))) {
            int site = clues[f->row].site;
            fileClose(g);
            g->page = PLAY;
            followSpot(g, site);
            note(g, "Follow the needle to the next clue");
        } else if (h & A) {
            if (f->mode == FILE_NOTES) {
                f->first = f->row;
                fileTurn(g, FILE_PAIR);
                f->row = (f->row + 1) % RIVER_NOTES;
            } else if (f->first != f->row) {
                int pair = link[f->kind](f->first, f->row);
                f->text = pair ? pair : f->kind != RIVER_FILE ? -1 : WRONG_PAIR;
                fileTurn(g, pair ? FILE_PROOF : FILE_SHOW);
                if (pair && !(*k & pair)) {
                    *k |= pair;
                    g->save = 1;
                    g->sound = CHIME;
                }
            }
        }
        return;
    }
    if (f->mode == FILE_PIER) {
        if (h & A)
            plankBegin(g, true);
        else if (h & X)
            plankBegin(g, false);
        else if (h & Y)
            fileTurn(g, FILE_NOTES);
        return;
    }
    if ((f->mode == FILE_NAME || f->mode == FILE_END) && d) {
        int n = f->mode == FILE_END ? 2 : 3;
        f->row = (f->row + d + n) % n;
        g->sound = RUSTLE;
    }
    if (f->mode == FILE_EXHIBIT && (h & X)) {
        f->age = 0;
        g->sound = CHIME;
        if (!(*k & CASE_SEEN))
            *k |= CASE_SEEN, g->save = 1;
    }
    if (!(h & A))
        return;
    switch (f->mode) {
    case FILE_MEET:
        fileTurn(g, FILE_NAME);
        break;
    case FILE_NAME:
        if (f->row != 2) {
            f->text = f->row ? WRONG_FATHOM : WRONG_DILLY;
            fileTurn(g, FILE_SHOW);
        } else {
            f->text = SECOND_MARK;
            *k |= CASE_TOLD;
            g->save = 1;
            fileTurn(g, FILE_REASON);
        }
        break;
    case FILE_REASON:
        if (*k & CASE_SOLVED) {
            fileTurn(g, FILE_NOTES);
        } else if (f->text == FROM_TOR) {
            f->row = 0;
            fileTurn(g, FILE_END);
        } else {
            f->text = FROM_TOR;
            fileTurn(g, FILE_REASON);
        }
        break;
    case FILE_END:
        if (!(*k & CASE_SOLVED) && (*k & CASE_TOLD)) {
            *k |= CASE_SOLVED | (f->row ? CASE_CART : 0);
            gainExperience(&g->p, 100);
            train(g, EXPLORING, 8);
            g->save = 1;
        }
        fileTurn(g, *k & CASE_CART ? FILE_EXHIBIT : FILE_RETURN);
        g->sound = CHIME;
        break;
    default:
        f->row = (unsigned)f->row < RIVER_NOTES ? f->row : 0;
        fileTurn(g, FILE_NOTES);
        break;
    }
}
