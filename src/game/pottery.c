#include "game.h"

// The sketch, the mugs and the kiln can be found in any order. Do not
// give someone who inspected the boat in an earlier build a new job.
bool potKnown(const Save *p) {
    return p->borrowers || seenPlace(p, SHELL_KILN) || sketched(p, KETTLE_CRAB);
}
bool validPottery(const Save *p) {
    unsigned b = p->borrowers;
    if (!b)
        return (p->tracked != Q_POTS || hasLead(p, Q_POTS)) || potKnown(p);
    if ((b & ~POT_BITS) || !(b & POT_TRACK) || !seenPlace(p, HALF_HULL))
        return false;
    if (b == POT_TRACK)
        return true;
    if (!(b & POT_TAPPED) || !sketched(p, KETTLE_CRAB))
        return false;
    if (!potGlaze(p))
        return !(b & (SWAP_MASK | HULL_LIT));
    return seenPlace(p, SHELL_KILN) && (!(b & HULL_LIT) || tradedPots(p) == 3);
}

int potteryLead(const Save *p) {
    return (p->borrowers & POT_TAPPED) && !potGlaze(p) ? SHELL_KILN : HALF_HULL;
}

const Chapter *potsChapter(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, CRAB_TARGET, "Sketch a kettle crab"},
         "Six tiny tracks side by side. They end in the round print of a teapot. Maybe the pot has "
         "legs.",
         "Look in the salt pools by the broken boat west of Saltwake. On foot, face a crab from a "
         "few steps away. Stand still and hold L1."},
        {2,
         {0, POT_TARGET, "Follow the clink"},
         "Two taps mean supper for a kettle crab. I can hear the clink of china coming from the "
         "broken boat west of Saltwake.",
         "West of Saltwake a boat lies high in the salt. Press A to look at the cups. Press Y, "
         "then tap A twice. Take your time."},
        {3,
         {0, POT_TARGET, "Shape a bigger house"},
         "Three crabs and no room to grow. The biggest can't get its knees in. A potter left a "
         "drawing of a house with a hole underneath.",
         "At the kiln southwest of the boat press A, then Y. Match the drawing. Give it room to "
         "tuck its legs inside."},
        {4,
         {0, POT_TARGET, "Pass the pots along"},
         "One new house between three crabs. Each needs a pot one size bigger. What could I do "
         "with the old ones?",
         "Go back to the boat. Press A then Y. Start with the biggest crab and offer its old pot "
         "to the next in line."},
        {5,
         {0, POT_TARGET, "Light the little cup"},
         "They've all moved in! The cup the little one left behind fits on a hook above the two "
         "mugs.",
         "Visit the old boat again. Press A then Y to hang the tiny cup with a light in it."},
        {0,
         {0, -1, "Three houses at supper"},
         "The crabs eat under a lamp that used to be a house. There's a light for my own table "
         "too.",
         "Look for the glow over the broken boat after dark. Back in Brindlewick, check the room "
         "book at the cottage loom."}};
    if (!sketched(p, KETTLE_CRAB))
        return &pages[0];
    if (!(p->borrowers & POT_TAPPED))
        return &pages[1];
    return &pages[!potGlaze(p) ? 2 : tradedPots(p) < 3 ? 3 : p->borrowers & HULL_LIT ? 5 : 4];
}

// Left, centre, right as seen from the rail. Old Bell takes size four,
// then Button takes three, then Pin takes two. Never consume a rejected
// pot, and never serialize a partial throw of wet clay.
const char *potName(int i) {
    static const char *const name[] = {"Button", "Pin", "Old Bell"};
    return name[i];
}
const char *glazeName(int i) {
    static const char *const name[] = {"Clay", "Kingfisher", "Honey", "Plum"};
    return name[i];
}
int nextBorrower(const Save *p) {
    static const int next[] = {2, 0, 1, -1};
    return next[tradedPots(p)];
}
int roomFor(const Save *p, int i) {
    static const int want[] = {3, 2, 4};
    int n = want[i];
    return n - (n <= 4 - tradedPots(p));
}
const int clayForm[3] = {3, 4, 2};

static void backToWalk(Game *g, const char *line) {
    g->page = PLAY;
    note(g, line);
}

void inspectPots(Game *g) {
    Save *p = &g->p;
    int mark = g->inspected;
    if ((mark != HALF_HULL && mark != SHELL_KILN) || !seenPlace(p, mark))
        return;
    if (mark == HALF_HULL && !(p->borrowers & POT_TRACK)) {
        p->borrowers |= POT_TRACK;
        g->save = 1;
    }
    leadQuest(g, Q_POTS);
    if (!(p->borrowers & HULL_LIT) && (!sketched(p, KETTLE_CRAB) || mark != potteryLead(p))) {
        trackQuest(g, Q_POTS);
        g->save = 1;
        backToWalk(g, potsChapter(p)->task.goal);
        return;
    }
    dismount(g);
    g->clay = (Pottery){.size = {2, 2, 3}, .glaze = 1};
    Pottery *c = &g->clay;
    c->hints = mark == SHELL_KILN && g->opt.mode == 0;
    c->mode = mark == SHELL_KILN             ? THROW_POT
              : !(p->borrowers & POT_TAPPED) ? KNOCK_TWICE
              : tradedPots(p) < 3            ? SHARE_POTS
                                             : LIGHT_FEAST;
    if (p->borrowers & HULL_LIT) {
        if (mark == SHELL_KILN) {
            c->glaze = potGlaze(p);
            memcpy(c->size, clayForm, sizeof clayForm);
        }
        c->step = 1;
    }
    g->page = POTTERY;
    g->notice = 0;
    g->sound = UI;
}

static void firePot(Game *g, unsigned h) {
    Pottery *c = &g->clay;
    int d = !!(h & RIGHT) - !!(h & LEFT);
    if (h & (UP | DOWN))
        c->row = (c->row + ((h & UP) ? 2 : 1)) % 3;
    if (h & (L | R))
        c->glaze = 1 + (c->glaze + ((h & R) ? 0 : 1)) % 3;
    if (d) {
        int *size = c->size + c->row;
        *size = (int)clamp(*size + d, 1, 4);
        g->sound = TONE_LOW + *size - 1;
    }
    if (h & (LEFT | RIGHT | UP | DOWN))
        c->message = 0;
    if (!(h & A))
        return;
    for (int i = 0; i < 3; i++) {
        if (c->size[i] != clayForm[i]) {
            c->row = i;
            c->message = 1;
            c->flash = 30;
            g->sound = RUSTLE;
            return;
        }
    }
    c->step = 1;
    c->message = 0;
    g->p.borrowers |= c->glaze << GLAZE_SHIFT;
    g->sound = TRUE_NOTE;
    train(g, CRAFT, 8);
    g->save = 1;
}

static void sharePot(Game *g, unsigned h) {
    Pottery *c = &g->clay;
    int d = !!(h & RIGHT) - !!(h & LEFT);
    if (d) {
        c->row = (c->row + d + 3) % 3;
        c->message = 0;
    }
    if (!(h & A))
        return;
    if (c->row != nextBorrower(&g->p)) {
        c->message = 2;
        c->flash = 30;
        g->sound = RUSTLE;
        return;
    }
    g->p.borrowers += 1 << SWAP_SHIFT;
    c->step = 1;
    c->message = 0;
    c->flash = 66;
    g->sound = TONE_LOW + tradedPots(&g->p);
    g->save = 1;
}

void potInput(Game *g, unsigned h) {
    Save *p = &g->p;
    Pottery *c = &g->clay;
    if (c->flash)
        --c->flash;
    if (h & (B | START)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (!h)
        return;
    g->sound = UI;
    if (c->step && (c->mode != KNOCK_TWICE || c->step >= 2)) {
        if (!(h & A))
            return;
        if (c->mode == SHARE_POTS) {
            c->step = 0;
            c->flash = 0;
            if (tradedPots(p) == 3)
                c->mode = LIGHT_FEAST;
        } else {
            backToWalk(g, potsChapter(p)->task.goal);
        }
        return;
    }
    if (h & Y)
        c->hints = !c->hints;
    switch (c->mode) {
    case KNOCK_TWICE:
        if (h & A) {
            c->flash = 30;
            g->sound = TONE_TOP;
            if (++c->step == 2) {
                p->borrowers |= POT_TAPPED;
                g->sound = KETTLE_CALL;
                g->wild.range = 0;
                g->save = 1;
            }
        }
        break;
    case THROW_POT:
        firePot(g, h);
        break;
    case SHARE_POTS:
        sharePot(g, h);
        break;
    case LIGHT_FEAST:
        if ((h & A) && !(p->borrowers & HULL_LIT)) {
            p->borrowers |= HULL_LIT;
            gainExperience(p, 30);
            g->sound = TRUE_NOTE;
            g->save = 1;
            c->flash = 60;
            c->step = 1;
        }
        break;
    }
}

const char *potHint(const Game *g) {
    const Save *p = &g->p;
    if (p->borrowers & HULL_LIT)
        return g->inspected == HALF_HULL ? "Stay for supper" : "See the pattern";
    if (!sketched(p, KETTLE_CRAB))
        return "Follow tracks";
    if (g->inspected != potteryLead(p))
        return g->inspected == HALF_HULL ? "Find kiln" : "Find boat";
    if (g->inspected == SHELL_KILN)
        return "Turn the wheel";
    return !(p->borrowers & POT_TAPPED) ? "Tap the mug"
           : tradedPots(p) == 3         ? "Hang lamp"
                                        : "Trade pots";
}
