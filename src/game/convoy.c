#include "game.h"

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
     "Try the other way at each stop. A small star means you kept every drop."}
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
    if (g->p.convoy & DRIVER_CUP)
        return g->p.convoy & FINISHED_ON_GUARD
            ? "There's a nick in the ladle the shape of an oar. Your bowl has a little flag in it. Health, stamina and mana restored."
            : "The flags on the bowls are made of old maps. Yours shows the way to the mill. Health, stamina and mana restored.";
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
    e->clean = e->hurts == 0;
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

void escortStep(Game *g, Cmd c) {
    Escort *e = &g->escort;
    unsigned h = c.hit;
    if (e->blink && !--e->blink)
        e->message = CART_OK;
    if (e->mode == CART_WALK) {
        if (h & (START | SELECT))
            e->mode = CART_REST;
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
