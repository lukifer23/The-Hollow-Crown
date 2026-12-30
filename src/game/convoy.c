#include "game.h"
#include "roadtime.h"

// The night book counts the passengers. Dot has counted the hands on the reins.
static const Chapter supperPages[] = {
    {1, {0, SOUP_CART, "Find Dot's little cart"},
     "The wardens practise with a pot of soup. Dot says they're a bowl short. Look in Owlhold's west yard.",
     "Go through the west door past the stove. Look for a pot with a little flag on your right."},
    {1, {0, SOUP_CART, "Pass the first bend"},
     "Take the soup past the mill. Walk it under cover or guard it against the padded oar.",
     "At the cart, choose Shelter for a quiet crossing. Look one row ahead before you turn."},
    {1, {0, SOUP_CART, "Pass the wash house"},
     "The wash house has a blind turn. The wardens slow down here. Either way still counts.",
     "Find a way to the roof at the end. On guard, ignore the first dip of the oar."},
    {1, {0, SOUP_CART, "Bring the soup home"},
     "The last bit's up to the yard gate. Keep a little soup in the pot. Dot's saved one bowl.",
     "A shelter lane may lead to a dead end. In a bout move to meet the second swing."},
    {1, {0, HOLD_STOVE, "Set out the spare bowl"},
     "Back into Owlhold. Leave one serving by the stove for whoever comes in last.",
     "Leave by the south door. Go to the stove on the west wall and press A."},
    {0, {0, -1, "One more for the driver"},
     "A bowl with a flag stays warm for the last person in. It might be me some night.",
     "At the cart, X shares a shift with Brock by day or Dot by night. A star means you kept every drop."}
};

const char *stopName(int leg) {
    static const char *const stops[] = {"The mill", "Wash house", "Yard gate"};
    return stops[leg];
}
bool validConvoy(const Save *p) {
    unsigned k = p->convoy;
    if (!k)
        return true;
    if (k & ~DRIVER_MASK)
        return false;
    int n = watchStop(k);
    if (crossingMarks(k) != (1 << n) - 1)
        return false;
    if ((k & DRIVER_NOTE) && (!yardOpen(p) || !(p->trials & YARD_ENTERED)))
        return false;
    if (n && !(k & DRIVER_NOTE))
        return false;
    if ((k & DRIVER_CUP) && n != WATCH_LEGS)
        return false;
    if ((k & FINISHED_ON_GUARD) && !(k & (RED_ROAD << 2)))
        return false;
    if (n == WATCH_LEGS && !(k & FINISHED_ON_GUARD) && !(k & (BLUE_ROAD << 2)))
        return false;
    if (((k / BLUE_SMOOTH) & 7 & ~(k / BLUE_ROAD)) || ((k / RED_SMOOTH) & 7 & ~(k / RED_ROAD)))
        return false;
    int count = 0;
    for (int i = 0; i < SKILL_COUNT; ++i)
        if (k & (CART_SKILL << i)) {
            if (++count > 2 || !trainedFor(p, i))
                return false;
        }
    return watchTitle(p, distinction(p)) != NULL;
}

const Chapter *driverChapter(const Save *p) {
    return supperPages + (!(p->convoy & DRIVER_NOTE) ? 0 :
                          p->convoy & DRIVER_CUP ? 5 : 1 + watchStop(p->convoy));
}
const Task *driverTask(const Save *p, int quest) {
    if (quest != Q_DRIVER || !yardOpen(p) || (p->convoy & DRIVER_CUP))
        return NULL;
    const Task *t = &driverChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *driverHint(const Save *p, int quest) {
    return quest == Q_DRIVER && yardOpen(p) ? driverChapter(p)->hint : NULL;
}

// Leave the ordinary hot meal alone. This extra setting is made only once.
const char *driverAsk(Game *g, int site) {
    Save *p = &g->p;
    if (site != HOLD_STOVE || !nextBowl(p->convoy))
        return NULL;
    p->convoy |= DRIVER_CUP;
    p->hp = g->mana = g->energy = 100;
    int before = p->xp;
    gainExperience(p, 80);
    g->save = 1;
    g->sound = CHIME;
    if (p->xp - before < 80)
        return "Dot sets one bowl by the fire. FOR WHOEVER DROVE. 'The driver always eats last.' Restored. XP full.";
    return p->hold & TURNED_PAGE
        ? "Seven children in the night book. Dot counts out eight bowls. The last bears a little flag. FOR WHOEVER DROVE. Restored. 80 XP."
        : "Everyone eats. One bowl left. Dot puts a flag in it. FOR WHOEVER DROVE. 'They've still got to see to the horses.' Restored. 80 XP.";
}

const char *driverSupper(Game *g) {
    if (g->p.convoy & DRIVER_CUP) {
        bool dot = reliefWarden(&g->p) == DOT;
        if (g->p.convoy & FINISHED_ON_GUARD)
            return dot
                ? "Dot left a note. 'I know who put the oar-shaped nick in the ladle. Me.' Health, stamina and mana restored."
                : "Brock left a note. 'See the nick in the ladle? Just the size of Dot's oar.' Health, stamina and mana restored.";
        return dot
            ? "Dot made your flag from an old map. 'Mind the turn,' it says beside the mill. Health, stamina and mana restored."
            : "Brock left a map on a little flag in your bowl. The road to the mill is still dry. Health, stamina and mana restored.";
    }
    return "Potato soup under a big stone owl. Dot has stuck a flag in yours. Health, stamina and mana restored.";
}

static void board(Game *g) {
    int leg = watchStop(g->p.convoy);
    g->escort = (Escort){.mode = CART_BOARD, .leg = leg == WATCH_LEGS ? 0 : leg};
    g->sound = RUSTLE;
}
void openCart(Game *g) {
    g->page = ESCORT_PAGE;
    g->notice = 0;
    board(g);
    if (!(g->p.convoy & DRIVER_NOTE)) {
        g->p.convoy |= DRIVER_NOTE;
        leadQuest(g, Q_DRIVER);
        g->escort.mode = CART_WELCOME;
        g->save = 1;
    }
}
void cartNote(Game *g, int message) {
    g->escort.message = message;
    g->escort.blink = 135;
}
void landSupper(Game *g, bool won) {
    Escort *e = &g->escort;
    e->mode = CART_RESULT;
    e->won = won;
    if (!won) {
        g->sound = WOOD_LOW;
        return;
    }
    unsigned *k = &g->p.convoy;
    unsigned before = *k;
    e->first = watchStop(before) == e->leg;
    e->clean = e->hurts == 0 && !e->relief.refilled;
    *k |= (e->armed ? RED_ROAD : BLUE_ROAD) << e->leg;
    if (e->clean)
        *k |= (e->armed ? RED_SMOOTH : BLUE_SMOOTH) << e->leg;
    if (e->first) {
        if (e->armed && e->leg == WATCH_LEGS - 1)
            *k |= FINISHED_ON_GUARD;
        int beforeXP = g->p.xp;
        gainExperience(&g->p, 30);
        e->award = g->p.xp - beforeXP;
    }
    e->claimed = before != *k;
    if (e->claimed)
        g->save = 1;
    g->sound = CHIME;
}

// Brock keeps the day watch. Dot takes the lantern at six. The
// clock is stopped during the drill, including the handover and pause.
int reliefWarden(const Save *p) {
    return roadNight(localMinute(p)) ? DOT : BROCK;
}
int reliefSide(const Game *g) {
    int side = reliefWarden(&g->p) == DOT ? 1 : -1;
    return g->escort.leg == 1 ? -side : side;
}
int reliefLimit(const Game *g) {
    return g->opt.mode == 0 ? 240 : g->opt.mode == 1 ? 180 : 144;
}
void meetRelief(Game *g) {
    Escort *e = &g->escort;
    if (e->relief.together && e->turn == watchTurns(e->leg) / 2) {
        e->relief.time = 1;
        e->message = e->blink = e->guard = e->press = 0;
        g->sound = TONE_MIDDLE;
    }
}
void changeWatch(Game *g, Cmd c) {
    Escort *e = &g->escort;
    CartRelief *r = &e->relief;
    int to = r->side * HANDLE_REACH;
    r->step += (r->step < to) - (r->step > to);
    if (r->reach) {
        if (++r->reach > RELIEF_TICKS) {
            r->time = r->reach = 0;
            if (e->hurts >= 3)
                landSupper(g, false);
        }
        return;
    }
    if (!e->armed && (c.hit & B)) {
        underCover(g, B);
        return;
    }
    int dir = !!(c.hit & RIGHT) - !!(c.hit & LEFT);
    if (dir && r->side != dir) {
        r->side = dir;
        g->sound = UI;
    }
    // Both wardens arrive from the path rather than standing on a
    // wheel track. Taking a handle never spends a boat or moves the cart.
    int partner = reliefSide(g);
    bool ready = e->armed ? r->side == -partner && (c.held & L)
                          : r->side == partner && c.hit == A;
    if (ready) {
        r->reach = 1;
        if (e->hurts) {
            e->hurts--;
            r->refilled = true;
        }
        g->sound = CHIME;
    } else if (e->armed && r->time >= reliefLimit(g)) {
        r->slipped = true;
        r->reach = 1;
        ++e->hurts;
        g->sound = SPLASH;
    } else if (e->armed)
        ++r->time;
    else if (c.hit == A)
        g->sound = WOOD_LOW;
}

void escortStep(Game *g, Cmd c) {
    Escort *e = &g->escort;
    unsigned h = c.hit;
    if (e->blink && !--e->blink)
        e->message = CART_OK;
    if (e->mode == CART_WALK) {
        if (h & (START | SELECT))
            e->mode = CART_REST;
        else if (e->relief.time)
            changeWatch(g, c);
        else
            steerCart(g, c);
        return;
    }
    if (!h)
        return;
    g->sound = UI;
    if (e->mode >= CART_LEAVES) {
        lessonInput(g, h);
        return;
    }
    if (e->mode == CART_REST) {
        if (h & B)
            board(g);
        else if (h == A || h == START)
            e->mode = CART_WALK;
        return;
    }
    if (h & (B | START | SELECT)) {
        if (e->mode == CART_BOARD || e->mode == CART_WELCOME)
            g->page = PLAY;
        else
            board(g);
        return;
    }
    if (e->mode == CART_WELCOME) {
        if (h == A)
            board(g);
    } else if (e->mode == CART_BOARD) {
        int count = watchStop(g->p.convoy);
        if (count < WATCH_LEGS)
            ++count;
        if (h & (UP | DOWN))
            e->leg = (e->leg + count + ((h & DOWN) ? 1 : -1)) % count;
        else if (h & (RIGHT | LEFT))
            e->choice = (e->choice + 3 + ((h & RIGHT) ? 1 : -1)) % 3;
        else if (h == X && e->choice != 2 && (g->p.convoy & DRIVER_CUP))
            e->relief.together = !e->relief.together;
        else if (h == A) {
            if (e->choice == 2) {
                openNotebook(g, 0);
                return;
            }
            e->armed = e->choice == 1;
            e->mode = CART_RULES;
        }
    } else if (e->mode == CART_RULES) {
        if (h == A)
            loadSupper(g);
    } else if (e->mode == CART_RESULT && h == A) {
        if (e->won)
            board(g);
        else
            loadSupper(g);
    }
}
