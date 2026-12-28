#include "game.h"

static const Chapter hammerPages[] = {
    {1,
     {0, SMITH, "Ask for the bent pins"},
     "Talla has shut off one of the practice treads at Owlhold. She needs somebody to listen.",
     "At Talla's forge in Brindlewick, press Y for the bench. Ask about the hammer."},
    {1,
     {0, HAMMER_TREAD, "The second hammer"},
     "One hammer in the west yard. Two blows. Find out what comes back up under your feet.",
     "Enter the west yard at Owlhold. Look past the forge on the left, by the brass rail."},
    {1,
     {0, HAMMER_TREAD, "A blow from below"},
     "A broken return spring. Catch three blows, or take the inspection walk to free it by hand.",
     "The pin is under the middle board. Tread lightly or let the dog sit on the brake."},
    {1,
     {0, SMITH, "Take back the spring"},
     "Look at that curled bit on the end. Somebody has been practising on this floor a very long "
     "time.",
     "Show the spring to Talla at her bench. Ask for the forge and press Y."},
    {0,
     {0, -1, "The other end of the spring"},
     "A little bit of Dot's boot was still in there. Talla made her a new heel and gave her the "
     "day off.",
     "You can go back and train with the hammer. Or try the other way under the floor."}};
bool hammerOpen(const Save *p) {
    return (p->flags & ARMED) && yardOpen(p);
}
const Chapter *hammerChapter(const Save *p) {
    // Dot can send an unarmed traveler to the forge. The bench and tread
    // still require the kit. A posted invitation never grants equipment.
    static const Chapter kit = {
        1,
        {0, SMITH, "Meet Talla at the forge"},
        "Dot wants me to listen to the floor. Talla has a few things for me to take along.",
        "Visit Talla in Brindlewick. Press A for a free sword, bow and staff. No fight required."};
    if (!(p->flags & ARMED))
        return &kit;
    unsigned k = p->hammer;
    return hammerPages + (k & HAMMER_HOME    ? 4
                          : k & MEND_HAMMER  ? 3
                          : k & HEARD_HAMMER ? 2
                          : k & TALLA_SENT   ? 1
                                             : 0);
}
const Task *hammerTask(const Save *p, int quest) {
    if (quest != Q_HAMMER || !yardOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &hammerChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}
const char *hammerHint(const Save *p, int quest) {
    return quest == Q_HAMMER && yardOpen(p) ? hammerChapter(p)->hint : NULL;
}
const char *hammerAsk(Game *g, int site) {
    unsigned k = g->p.hammer;
    if (!(k & HAMMER_HOME))
        return NULL;
    if (site == DOT && !(k & DOT_READ)) {
        g->p.hammer |= DOT_READ;
        g->save = 1;
        return "A whole day. I went where I'd never had time to go before. Halfway up a tree with "
               "a book.";
    }
    if (site == SMITH && !(k & TALLA_READ)) {
        g->p.hammer |= TALLA_READ;
        g->save = 1;
        return k & BRAKED_HAMMER ? "I used to lift that floor with two horses. You did it with one "
                                   "brake. Might you come and look at my gate?"
                                 : "I asked Dot what it sounded like when you caught it. 'Like the "
                                   "end of the rain,' she said.";
    }
    return NULL;
}
void visitBench(Game *g, int mode) {
    g->bench = (Workshop){.prev = g->page,
                          .mode = mode,
                          .choice = g->p.hammer & LIMB_MASK,
                          .row = (mode == BENCH_CARD && !hammerOpen(&g->p)) ? 1 : 0};
    g->page = WORKSHOP;
    g->notice = 0;
    g->sound = RUSTLE;
}
const char *hammerVisit(Game *g) {
    Save *p = &g->p;
    if (p->area != DRILL_YARD || !hammerOpen(p) || !(p->trials & YARD_ENTERED))
        return NULL;
    if (!(p->hammer & HEARD_HAMMER)) {
        p->hammer |= HEARD_HAMMER;
        leadQuest(g, Q_HAMMER);
        g->save = 1;
    }
    visitBench(g, FLOOR_CHOICE);
    return NULL;
}
static void changePage(Workshop *b, int mode, int row) {
    b->mode = mode;
    b->row = row;
    b->age = b->until = b->note = 0;
}
static void packUp(Game *g) {
    g->page = g->bench.prev;
    if (g->page == PORTRAIT_PAGE)
        foldPortrait(g);
    g->bench = (Workshop){0};
    g->sound = UI;
    g->notice = 0;
}
void workNote(Workshop *b, int note) {
    b->note = note;
    b->until = 110;
}
static void askSmith(Game *g) {
    Workshop *b = &g->bench;
    Save *p = &g->p;
    if (!hammerOpen(p)) {
        workNote(b, WORK_EARLY);
        return;
    }
    if (!(p->hammer & TALLA_SENT)) {
        p->hammer |= TALLA_SENT;
        leadQuest(g, Q_HAMMER);
        g->save = 1;
    }
    if (!(p->hammer & MEND_HAMMER)) {
        changePage(b, BENCH_TALE, 0);
    } else {
        b->claimed = !(p->hammer & HAMMER_HOME);
        changePage(b, BENCH_REPLY, 0);
        if (b->claimed) {
            p->hammer |= HAMMER_HOME;
            gainExperience(p, 75);
            train(g, CRAFT, 6);
            g->save = 1;
            g->sound = CHIME;
        }
    }
}
void treadEnd(Game *g, bool won) {
    Workshop *b = &g->bench;
    Save *p = &g->p;
    changePage(b, FLOOR_RESULT, 0);
    b->won = won;
    g->sound = won ? CHIME : WEIGHT;
    if (!won)
        return;
    unsigned old = p->hammer;
    b->claimed = !(old & MEND_HAMMER);
    p->hammer |= b->fighting ? CAUGHT_HAMMER : BRAKED_HAMMER;
    if (b->fighting && !b->hit)
        p->hammer |= CLEAN_HAMMER;
    if (old != p->hammer)
        g->save = 1;
}

static void rollInput(Game *g, int h, int d) {
    Workshop *b = &g->bench;
    if (b->mode != BENCH_ROLL) {
        if (h & B) {
            changePage(b, BENCH_ROLL, b->row);
        } else if (h & A) {
            int action = b->mode;
            bool ok = rememberKit(g, action);
            changePage(b, BENCH_ROLL, 0);
            workNote(b, !ok                    ? WORK_SAME
                        : action == BENCH_SWAP ? WORK_CHANGED
                        : action == BENCH_UNDO ? WORK_FORGOT
                                               : WORK_TIED);
        }
        return;
    }
    if (h & B) {
        if (b->prev == SHOP)
            changePage(b, BENCH_CARD, 2);
        else
            packUp(g);
    } else if (h & X) {
        b->page ^= 1;
        b->until = 0;
        g->sound = RUSTLE;
    } else if (d && g->p.spare) {
        b->row = (b->row + 3 + d) % 3;
        b->until = 0;
    } else if ((h & A) && !rollTrouble(g)) {
        if (b->row != 2 && g->p.spare == tieRoll(&g->p)) {
            workNote(b, WORK_SAME);
            return;
        }
        int mode = !g->p.spare || b->row == 1 ? BENCH_WRITE : b->row == 2 ? BENCH_UNDO : BENCH_SWAP;
        changePage(b, mode, b->row);
    }
}
static void sample(Game *g, Cmd c) {
    Workshop *b = &g->bench;
    if (c.hit & B) {
        changePage(b, BENCH_ORDER, 1);
        return;
    }
    int limb = b->choice == LIMBS ? (int)(g->p.hammer & LIMB_MASK) : b->choice;
    int ticks = NOCKED + pullTime(limb);
    if (b->arrow) {
        if (!--b->arrow)
            b->draw = 0;
    } else if (c.held & SHOT) {
        if (b->draw < ticks && ++b->draw == ticks)
            g->sound = CHIME;
    } else if (b->draw) {
        b->arrow = 55;
        g->sound = LOOSE;
    }
}

void workInput(Game *g, Cmd c) {
    Workshop *b = &g->bench;
    int h = c.hit;
    if (b->until)
        b->until--;
    if (b->age < 1000000)
        ++b->age;
    int d = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (b->mode >= FLOOR_FIGHT) {
        treadInput(g, c);
        return;
    }
    if (h & (START | SELECT)) {
        // Like Sunmarks, B retraces one page. The menu buttons put
        // everything away, including the forge behind the workbench.
        packUp(g);
        g->page = PLAY;
        return;
    }
    if (b->mode >= BENCH_ROLL && b->mode <= BENCH_UNDO) {
        rollInput(g, h, d);
        return;
    }
    switch (b->mode) {
    case BENCH_CARD:
        if (h & B)
            packUp(g);
        else if (d) {
            b->row = (b->row + 3 + d) % 3;
            b->until = 0;
        } else if (h & A) {
            if (!b->row)
                askSmith(g);
            else
                changePage(b, b->row == 1 ? BENCH_ORDER : BENCH_ROLL, 0);
        }
        break;
    case BENCH_TALE:
    case BENCH_REPLY:
        if (h & (A | B))
            changePage(b, BENCH_CARD, 0);
        break;
    case BENCH_ORDER:
        if (h & B)
            changePage(b, BENCH_CARD, 1);
        else if (d) {
            b->choice = (b->choice + LIMBS + 1 + d) % (LIMBS + 1);
            b->until = 0;
        } else if (h & X) {
            changePage(b, BENCH_TRY, 0);
            b->draw = b->arrow = 0;
        } else if (h & A) {
            if (bowOrder(&g->p, b->choice))
                workNote(b, WORK_SHORT);
            else
                changePage(b, BENCH_PAY, 0);
        }
        break;
    case BENCH_PAY:
        if (h & B)
            changePage(b, BENCH_ORDER, 0);
        else if (h & A) {
            bool ok = orderBow(g, b->choice);
            changePage(b, BENCH_ORDER, 0);
            workNote(b, ok ? WORK_DONE : WORK_SHORT);
        }
        break;
    case BENCH_TRY:
        sample(g, c);
        break;
    case FLOOR_CHOICE:
        if (h & B)
            packUp(g);
        else if (d)
            b->row ^= 1;
        else if (h & A)
            changePage(b, FLOOR_RULES, b->row);
        break;
    case FLOOR_RULES:
        if (h & B)
            changePage(b, FLOOR_CHOICE, b->row);
        else if (h & A)
            treadStart(g, b->row);
        break;
    }
}
